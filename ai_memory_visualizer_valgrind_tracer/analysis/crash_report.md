# Crash Report: crash_example.c

## 1. Description of the crash

- **Program:** `programs/crash_example.c`
- **Observed behavior:** the program prints its two header lines
  (`crash_example: ...` and `requesting n=0`) and is then terminated by the
  kernel with **signal 11 (SIGSEGV)**. Line 34 (`printf nums[0]`) and line 36
  (`free(nums)`) are never reached.
- **Faulting instruction:** line 32, `nums[0] = 42;`, in `main`.
- **Valgrind evidence:**

```
==46796== Invalid write of size 4
==46796==    at 0x400128A: main (crash_example.c:32)
==46796==  Address 0x0 is not stack'd, malloc'd or (recently) free'd
==46796==
==46796== Process terminating with default action of signal 11 (SIGSEGV)
==46796==  Access not within mapped region at address 0x0
==46796==    at 0x400128A: main (crash_example.c:32)
```

## 2. Root cause

`main` passes `n = 0` to `allocate_numbers`, which returns `NULL` on purpose
(line 9-10), and `main` **dereferences the returned pointer without checking
it for NULL** (line 32).

The segmentation fault is not the bug. The bug is the missing NULL check in
`main`. The SIGSEGV is only the observable effect of that bug.

- **Category of undefined behavior:** NULL pointer dereference
  (CERT C rule **EXP34-C**: *Do not dereference null pointers*).

## 3. Full causal chain (code to fault)

| Step | Line | What happens | Memory state |
|---|---|---|---|
| 1 | 24-25 | `nums = NULL`, `n = 0` | stack (main frame): `nums = 0x0`, `n = 0` |
| 2 | 30 | call `allocate_numbers(0)` | new stack frame: `n = 0`, `arr = NULL`, `i = 0` |
| 3 | 9-10 | `n <= 0` is true, function returns `NULL` immediately | **`malloc` is never called**: no heap block exists |
| 4 | 30 | return value `NULL` stored in `nums` | `allocate_numbers` frame destroyed; `nums = 0x0` |
| 5 | 32 | `nums[0] = 42` computes address `nums + 0 * sizeof(int) = 0x0` and writes 4 bytes there | write target: address `0x0` |
| 6 | 32 | the CPU tries to write to virtual address `0x0` | page 0 is **not mapped** in the process address space |
| 7 | - | the MMU raises a page fault; the kernel finds no valid mapping and sends **SIGSEGV** | process terminated |

## 4. Why this memory access is invalid

- `NULL` (`0x0`) is, by definition, a pointer that **does not point to any object**.
  Dereferencing it is undefined behavior in the C standard.
- On Linux, the first page(s) of the virtual address space (starting at 0) are
  deliberately left **unmapped** (and `vm.mmap_min_addr` prevents mapping them),
  so any read or write to address 0 is caught by the hardware.
  This is why this undefined behavior is turned into a crash, every time.
- Valgrind confirms it: `Address 0x0 is not stack'd, malloc'd or (recently) free'd`.
  The target address belongs to **neither** the stack **nor** the heap.
- `size 4` = `sizeof(int)`, and offset 0 because the index is `0`.

### Stack, heap, or both?

- **Stack:** `nums` itself is a local variable of `main`, stored on the stack.
  It is valid; its *value* (`NULL`) is the problem.
- **Heap:** **not involved**. `allocate_numbers` returns before calling `malloc`,
  so no heap block is ever created for `nums`.
- **The faulting address (`0x0`):** an unmapped region, neither stack nor heap.

### Why it is deterministic

`n` is hard-coded to `0` (line 25). The early-return path in `allocate_numbers`
is therefore taken on every run, `nums` is always `NULL`, and the write at line 32
always targets address `0x0`. The crash does not depend on timing, input, or
memory layout.

### Note on "still reachable: 1,024 bytes"

The `HEAP SUMMARY` shows 1 allocation of 1,024 bytes, still reachable at exit.
This block is **not** related to the crash and is not from `allocate_numbers`.
It is the internal output buffer that `stdio` allocates on the first `printf`.
It is never freed because the process is killed by SIGSEGV before normal exit.

## 5. Critique of AI-provided explanations

Prompt given to the AI: (write your exact prompt)

| # | AI claim (quoted) | Verdict | Why |
|---|---|---|---|
| 1 | (paste) | Correct / Partially correct / Incorrect / Speculative | (explain using the code and the Valgrind output) |
| 2 | (paste) | | |
| 3 | (paste) | | |

### AI fix suggestions

| # | AI suggested fix (quoted) | Verdict | Why |
|---|---|---|---|
| 1 | (paste) | | |
| 2 | (paste) | | |

## 6. Suggested fix (optional, not applied)

> **Suggested fix only. The provided code was not modified.**

Check the returned pointer before using it:

```c
nums = allocate_numbers(n);
if (nums == NULL)
{
	fprintf(stderr, "allocate_numbers failed or n <= 0\n");
	return (1);
}
nums[0] = 42;
```

Checking only the result of `malloc` inside `allocate_numbers` would **not** fix
this crash, because in this run the `NULL` comes from the `n <= 0` path, not from
a `malloc` failure. The check has to be in the caller (`main`).