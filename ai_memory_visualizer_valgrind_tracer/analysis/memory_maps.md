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

### 1.5 Program output (my run) and verification

```
stack_example: recursion and stack frames
[enter] depth=0
  &local_int=0x7ffca90b7d24  p_local=0x7ffca90b7d24  local_int=100
  local_buf=0x7ffca90b7d30  local_buf[0]=A
  &marker=0x7ffca90b7d74  marker=0
[enter] depth=1
  &local_int=0x7ffca90b7cf4  p_local=0x7ffca90b7cf4  local_int=101
  local_buf=0x7ffca90b7d00  local_buf[0]=B
  &marker=0x7ffca90b7d44  marker=10
[enter] depth=2
  &local_int=0x7ffca90b7cc4  p_local=0x7ffca90b7cc4  local_int=102
  local_buf=0x7ffca90b7cd0  local_buf[0]=C
  &marker=0x7ffca90b7d14  marker=20
[enter] depth=3
  &local_int=0x7ffca90b7c94  p_local=0x7ffca90b7c94  local_int=103
  local_buf=0x7ffca90b7ca0  local_buf[0]=D
  &marker=0x7ffca90b7ce4  marker=30
[exit] depth=3
  &local_int=0x7ffca90b7c94  p_local=0x7ffca90b7c94  local_int=103
  local_buf=0x7ffca90b7ca0  local_buf[0]=D
  &marker=0x7ffca90b7ce4  marker=30
[exit] depth=2
  &local_int=0x7ffca90b7cc4  p_local=0x7ffca90b7cc4  local_int=102
  local_buf=0x7ffca90b7cd0  local_buf[0]=C
  &marker=0x7ffca90b7d14  marker=20
[exit] depth=1
  &local_int=0x7ffca90b7cf4  p_local=0x7ffca90b7cf4  local_int=101
  local_buf=0x7ffca90b7d00  local_buf[0]=B
  &marker=0x7ffca90b7d44  marker=10
[exit] depth=0
  &local_int=0x7ffca90b7d24  p_local=0x7ffca90b7d24  local_int=100
  local_buf=0x7ffca90b7d30  local_buf[0]=A
  &marker=0x7ffca90b7d74  marker=0
```

What this output proves:

- **Stack grows downward:** `&marker` goes `...d74` (depth 0) → `...d44` (1) → `...d14` (2) → `...ce4` (3).
  Each deeper `walk_stack` frame is `0x30` = **48 bytes** lower.
- **Each call has its own `marker`:** four different addresses are alive at the same time at depth 3.
- **`dump_frame` is below its caller:** at depth 0, `&local_int` (`...d24`) is lower than `&marker` (`...d74`),
  because `dump_frame` is called from `walk_stack` and its frame is pushed below.
- **Same address, different object:** at each depth, "enter" and "exit" print the same `&local_int`.
  The "enter" `local_int` died when that call returned; the "exit" call created a new one in the same place.
- **Dead stack memory is reused:** `dump_frame("enter", 0)` used `local_buf` at `...d30`. It returned before
  `walk_stack(1)` was called, and `walk_stack(1)`'s `marker` is at `...d44`, inside the same region.
  The memory of a returned frame is immediately reused by the next call. Any pointer to it would be dangling.
- **`p_local == &local_int`** on every line: alias inside one frame, never escapes, never dangles.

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
| 11 | `b[3] = 1234` | | | | **use-after-free, invalid write of size