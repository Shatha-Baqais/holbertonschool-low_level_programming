# Memory Maps

Programs analyzed: `programs/stack_example.c` and `programs/aliasing_example.c`.
Platform: Ubuntu (WSL2), x86-64, gcc with `-Wall -Wextra -Werror -pedantic -std=gnu89 -g`.

Notation: `S:` = stack, `H:` = heap, `R:` = read-only data (string literals).
Addresses are written symbolically (`H1`, `F_w0`, ...) because real values change between runs.

---

## 1. stack_example.c

### 1.1 Overview

`main` calls `walk_stack(0, 3)`. `walk_stack` recurses until `depth == 3`.
At each depth it calls `dump_frame("enter", depth)` before recursing and
`dump_frame("exit", depth)` after the recursive call returns.
No heap memory is used in this program.

### 1.2 Objects and their lifetimes

| Object | Where | Lifetime |
|---|---|---|
| `"stack_example: ..."`, `"enter"`, `"exit"` | R: (read-only data) | Whole program (static storage) |
| `walk_stack`: `depth`, `max_depth` (params), `marker` | S: frame of that call | From entry to return of that specific call |
| `dump_frame`: `label`, `depth` (params) | S: frame of that call | From entry to return of that call |
| `dump_frame`: `local_int` | S: dump_frame frame | Same as the dump_frame call |
| `dump_frame`: `local_buf[16]` | S: dump_frame frame | Same; only `[0]` and `[1]` are initialized, `[2]..[15]` are indeterminate |
| `dump_frame`: `p_local` | S: dump_frame frame | Same; it holds `&local_int` (alias of `local_int` inside the same frame) |

`label` is a pointer stored on the stack, but the characters it points to (`"enter"` / `"exit"`)
live in read-only data, not on the stack.

### 1.3 Step-by-step memory map

| Step | Event | Live stack frames (top = newest) | Notes |
|---|---|---|---|
| 1 | `main` starts | `main` | `main` has no local variables |
| 2 | call `walk_stack(0,3)` | `walk_stack d=0` / `main` | `marker = 0` |
| 3 | call `dump_frame("enter",0)` | `dump_frame d=0` / `walk_stack d=0` / `main` | `local_int = 100`, `local_buf = "A"`, `p_local = &local_int` |
| 4 | `dump_frame` returns | `walk_stack d=0` / `main` | `local_int`, `local_buf`, `p_local` are dead |
| 5 | call `walk_stack(1,3)` | `walk_stack d=1` / `walk_stack d=0` / `main` | new `marker = 10`, separate from depth 0's `marker` |
| 6 | enter/return `dump_frame("enter",1)` | same as step 5 (+ temporary dump_frame) | `local_int = 101`, `local_buf[0] = 'B'` |
| 7 | call `walk_stack(2,3)` | `walk_stack d=2` / `d=1` / `d=0` / `main` | `marker = 20` |
| 8 | enter/return `dump_frame("enter",2)` | | `local_int = 102`, `'C'` |
| 9 | call `walk_stack(3,3)` | `walk_stack d=3` / `d=2` / `d=1` / `d=0` / `main` | `marker = 30`; deepest point |
| 10 | `dump_frame("enter",3)` | `dump_frame d=3` on top of the 5 frames above | **6 frames alive at once** (maximum); `local_int = 103`, `'D'` |
| 11 | `depth < max_depth` is false: no more recursion | | |
| 12 | `dump_frame("exit",3)` | | new dump_frame call, new `local_int = 103` |
| 13 | `walk_stack d=3` returns | `d=2` / `d=1` / `d=0` / `main` | depth 3's `marker` is dead |
| 14 | `dump_frame("exit",2)`, then `walk_stack d=2` returns | `d=1` / `d=0` / `main` | |
| 15 | `dump_frame("exit",1)`, then `walk_stack d=1` returns | `d=0` / `main` | |
| 16 | `dump_frame("exit",0)`, then `walk_stack d=0` returns | `main` | |
| 17 | `main` returns 0 | (none) | program ends |

### 1.4 Key observations

- Each recursive call has its **own** `marker`. `&marker` is different at every depth.
- On x86-64 Linux the stack grows toward lower addresses, so `&marker` is expected to
  **decrease** as depth increases. (Verified against my own run, see 1.5.)
- At the same depth, the "enter" and "exit" calls of `dump_frame` are made from the same
  `walk_stack` frame, so `&local_int` usually prints the **same address** both times.
  This does **not** mean it is the same object: the first `local_int` died when the
  "enter" call returned, and a new one was created at the same location for "exit".
- `p_local` always equals `&local_int`. It never escapes the function, so it never dangles.
- `local_buf[2]` to `local_buf[15]` are never written: their content is indeterminate.

### 1.5 Program output (my run)

```
(paste the output of ./stack_example here)
```

---

## 2. aliasing_example.c

### 2.1 Overview

`make_numbers(5)` allocates an array of 5 ints on the heap and returns it.
`main` creates an alias `b = a`, frees the block through `a`, then reads and writes
through `b`. This is a use-after-free.

### 2.2 Step-by-step memory map

| Step | Line / event | Stack | Heap | Pointers / aliases | Lifetime notes |
|---|---|---|---|---|---|
| 1 | `main` starts | `main`: `a = NULL`, `b = NULL`, `n = 5` | empty | none | |
| 2 | call `make_numbers(5)` | `make_numbers`: `n = 5`, `i = 0`, `arr = NULL` / `main` | empty | | |
| 3 | `arr = malloc(5 * sizeof(int))` | `arr = H1` | `H1`: 20 bytes, **indeterminate** content | `arr -> H1` | block H1 is alive from here |
| 4 | loop fills array | `i` goes 0 to 5 | `H1 = {0, 11, 22, 33, 44}` | `arr -> H1` | |
| 5 | `return arr` | `make_numbers` frame destroyed | `H1` unchanged | value `H1` copied into `a` | `n`, `i`, `arr` are dead, but `H1` is still alive. Ownership passes to `main` (implicitly, no comment documents it) |
| 6 | `b = a` | `main`: `a = H1`, `b = H1` | `H1 = {0, 11, 22, 33, 44}` | **alias**: `a` and `b` point to the same 20 bytes | no copy of the data is made |
| 7 | `printf a[2], b[2]` | | | | both print `22` (same memory) |
| 8 | `free(a)` | `a = H1`, `b = H1` (values unchanged) | `H1` **freed**, returned to the allocator | `a` and `b` are **both dangling** | lifetime of H1 ends here |
| 9 | `printf b` with `%p` | | | `b` is dangling | **Also undefined behavior**: after `free()`, the pointer value itself is indeterminate. gcc 15 reports `pointer 'b' used after 'free'` on this line even though there is no dereference |
| 10 | `b[2]` read | | | | **use-after-free, invalid read of size 4**, 8 bytes inside the freed 20-byte block |
| 11 | `b[3] = 1234` | | | | **use-after-free, invalid write of size 4**, 12 bytes inside the freed block |
| 12 | `printf b[3]` | | | | **invalid read of size 4** again |
| 13 | `return 0` | `main` frame destroyed | nothing allocated | | no leak (block freed exactly once) |

### 2.3 Key observations

- `free(a)` does **not** change `a` or `b`. Both still contain `H1`.
  Both are dangling; `b` is not special just because it is the one used afterwards.
- The value read from `b[2]` after the free is **undefined**. With glibc on x86-64,
  `free()` stores allocator metadata (tcache "next" pointer and "key") in the first
  16 bytes of the freed chunk, which overlap `a[0]` to `a[3]`. So `b[2]` and `b[3]`
  are likely **not** the original values when the program runs normally.
- `b[3] = 1234` writes into allocator metadata of a freed chunk. It can corrupt the heap.
  Nothing crashes here only because no further `malloc`/`free` happens before exit.
- Expected Valgrind result: 3 errors (read `b[2]`, write `b[3]`, read `b[3]`), no leak.

### 2.4 Program output (my run)

```
(paste the output of ./aliasing_example here)
```

---

## 3. AI review: errors found and corrected

## 3. AI review: errors found and corrected

### Error 1: "printing a dangling pointer with %p is safe"

- **What the AI said:** In its first memory map of `aliasing_example.c`, step 9
  (`printf("after free(a): b=%p", (void *)b)`), the AI wrote:
  "prints the address only, no dereference", implying this line is harmless and only
  the later `b[2]` / `b[3]` accesses are errors.
- **Why it is wrong:** In C, once `free(a)` is called, the value stored in every pointer
  to that block (`a` and `b`) becomes indeterminate. Using that value at all, even just
  passing it to `printf` without dereferencing, is undefined behavior. The AI only
  considered dereferences as dangerous.
- **Correction:** Step 9 is also a use of a dangling pointer. The program has
  **4** uses of `b` after `free(a)`: lines 40, 42, 44 and 45. Valgrind reports only the
  3 that actually touch heap memory (lines 42, 44, 45), because reading the pointer
  value itself does not access the freed block, so Valgrind cannot see it.
- **How I verified it:** Compiling with the provided Makefile (gcc 15, `-Wall -Werror`)
  failed with `error: pointer 'b' used after 'free' [-Werror=use-after-free]` on
  **line 40** as well as lines 42, 44 and 45. To run the program without modifying the
  source, I compiled it with `-Wno-use-after-free`.