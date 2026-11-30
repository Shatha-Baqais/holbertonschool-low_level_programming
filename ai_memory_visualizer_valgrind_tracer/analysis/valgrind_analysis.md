# Valgrind Analysis

Programs analyzed: `programs/heap_example.c` and `programs/aliasing_example.c`.
Platform: Ubuntu (WSL2), x86-64.

## 0. How the programs were run

```
gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g -Wno-use-after-free heap_example.c -o heap_example
gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g -Wno-use-after-free aliasing_example.c -o aliasing_example
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./heap_example
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./aliasing_example
```

`-g` keeps line numbers so Valgrind can map each error to a source line.
`-Wno-use-after-free` was needed only because gcc 15 already detects the bug in
`aliasing_example.c` at compile time; the source code was not modified.

Flags used:
- `--leak-check=full`: show details for every leaked block
- `--show-leak-kinds=all`: show definitely / indirectly / possibly lost and still reachable
- `--track-origins=yes`: show where uninitialized values come from

---

## 1. heap_example.c

### 1.1 Heap objects

| Object | Allocated in | Size | Owner (pointer that holds it) | Freed? |
|---|---|---|---|---|
| alice struct | `person_new` (`malloc(sizeof(Person))`) | 16 bytes (`char *` 8 + `int` 4 + 4 padding) | `alice` (in `main`) | yes, by `person_free_partial` |
| alice name `"Alice"` | `person_new` (`malloc(len + 1)`) | 6 bytes | `alice->name` (inside the alice struct) | **no** |
| bob struct | `person_new` | 16 bytes | `bob` | yes, `free(bob)` |
| bob name `"Bob"` | `person_new` | 4 bytes | `bob->name` | yes, `free(bob->name)` |

### 1.2 Raw Valgrind output (excerpt)

```
(paste the HEAP SUMMARY and LEAK SUMMARY part of your output here)
```

### 1.3 Issue 1: memory leak (definitely lost, 6 bytes)

- **Valgrind category:** `definitely lost`
- **Memory object:** the 6-byte block holding `"Alice"`, allocated by
  `p->name = malloc(len + 1)` in `person_new`, called from `main` for alice.
- **What happened (ownership chain):**
  1. The only pointer to the name block is `alice->name`, which lives **inside**
     the alice struct on the heap.
  2. `person_free_partial(alice)` calls `free(p)` only. It frees the struct but
     never calls `free(p->name)`.
  3. When the struct is freed, `alice->name` (the only reference to the name block)
     is destroyed with it. No pointer anywhere in the program still holds the
     address of the name block.
- **Precise classification:** leak due to **lost ownership**. The owner of the
  name block (the struct) was destroyed without first releasing what it owned.
- **Why "definitely" and not "indirectly" lost:** "indirectly lost" means the block
  is only reachable from *another leaked block*. Here the parent struct was not
  leaked, it was **freed**. So nothing points to the name block at all, and Valgrind
  reports it as **definitely lost**.
- **Why bob does not leak:** `main` frees `bob->name` first, then `bob`. The
  inner block is released while its only pointer is still valid.
- **Correct fix (not applied):** `person_free_partial` should call
  `free(p->name)` before `free(p)`.

### 1.4 Other checks

- No invalid reads or writes: every access to `alice` and `bob` happens before
  they are freed, and the name copy writes exactly `len + 1` bytes.
- No use of uninitialized memory: every field of each `Person` is set in
  `person_new` before it is read.

---

## 2. aliasing_example.c

### 2.1 Heap objects

| Object | Allocated in | Size | Pointers to it | Freed? |
|---|---|---|---|---|
| int array | `make_numbers` (`malloc(n * sizeof(int))`, n = 5) | 20 bytes | `a` and `b` (aliases) | yes, `free(a)` |

### 2.2 Raw Valgrind output (excerpt)

```
(paste the 3 error blocks and the ERROR SUMMARY here)
```

### 2.3 Issue 1: invalid read of size 4 (`b[2]`)

- **Valgrind category:** `Invalid read of size 4`, "Address ... is 8 bytes inside
  a block of size 20 free'd".
- **Memory object:** the 20-byte array from `make_numbers`.
- **Explanation:** `b = a` made `b` an alias of the same block. `free(a)` ended the
  lifetime of that block, so `b` became a dangling pointer. Reading `b[2]` reads
  the `int` at offset `2 * 4 = 8` bytes inside a freed block: **use-after-free**
  (CERT MEM30-C). Size 4 = `sizeof(int)`.
- **The three stack traces in the report:**
  1. where the invalid read happened (`main`, the `b[2]` line)
  2. where the block was freed (`free` called from `main`, the `free(a)` line)
  3. where the block was allocated (`malloc` called from `make_numbers`, called from `main`)

### 2.4 Issue 2: invalid write of size 4 (`b[3] = 1234`)

- **Valgrind category:** `Invalid write of size 4`, 12 bytes inside a block of size 20 free'd.
- **Explanation:** writes an `int` at offset `3 * 4 = 12` into the freed block.
  This is a **use-after-free write**: more dangerous than a read, because the
  allocator may reuse or store metadata in that memory, so the write can corrupt
  the heap.

### 2.5 Issue 3: invalid read of size 4 (`b[3]` in printf)

- Same freed block, offset 12. Reads back the value just written into freed memory.
  The value printed (1234) does **not** prove the memory is valid; it only shows
  nothing reused it yet.

### 2.6 What Valgrind does not report

- `printf("%p", (void *)b)` after `free(a)` is also undefined behavior (the pointer
  value is indeterminate), and gcc 15 flags it. Valgrind does not report it, because
  it only# Valgrind Analysis

Programs analyzed: `programs/heap_example.c` and `programs/aliasing_example.c`.
Platform: Ubuntu (WSL2), x86-64.

## 0. How the programs were run

```
gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g -Wno-use-after-free heap_example.c -o heap_example
gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g -Wno-use-after-free aliasing_example.c -o aliasing_example
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./heap_example
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./aliasing_example
```

`-g` keeps line numbers so Valgrind can map each error to a source line.
`-Wno-use-after-free` was needed only because gcc 15 already detects the bug in
`aliasing_example.c` at compile time; the source code was not modified.

Flags used:
- `--leak-check=full`: show details for every leaked block
- `--show-leak-kinds=all`: show definitely / indirectly / possibly lost and still reachable
- `--track-origins=yes`: show where uninitialized values come from

---

## 1. heap_example.c

### 1.1 Heap objects

| Object | Allocated in | Size | Owner (pointer that holds it) | Freed? |
|---|---|---|---|---|
| alice struct | `person_new` (`malloc(sizeof(Person))`) | 16 bytes (`char *` 8 + `int` 4 + 4 padding) | `alice` (in `main`) | yes, by `person_free_partial` |
| alice name `"Alice"` | `person_new` (`malloc(len + 1)`) | 6 bytes | `alice->name` (inside the alice struct) | **no** |
| bob struct | `person_new` | 16 bytes | `bob` | yes, `free(bob)` |
| bob name `"Bob"` | `person_new` | 4 bytes | `bob->name` | yes, `free(bob->name)` |

### 1.2 Raw Valgrind output (excerpt)

```
(paste the HEAP SUMMARY and LEAK SUMMARY part of your output here)
```

### 1.3 Issue 1: memory leak (definitely lost, 6 bytes)

- **Valgrind category:** `definitely lost`
- **Memory object:** the 6-byte block holding `"Alice"`, allocated by
  `p->name = malloc(len + 1)` in `person_new`, called from `main` for alice.
- **What happened (ownership chain):**
  1. The only pointer to the name block is `alice->name`, which lives **inside**
     the alice struct on the heap.
  2. `person_free_partial(alice)` calls `free(p)` only. It frees the struct but
     never calls `free(p->name)`.
  3. When the struct is freed, `alice->name` (the only reference to the name block)
     is destroyed with it. No pointer anywhere in the program still holds the
     address of the name block.
- **Precise classification:** leak due to **lost ownership**. The owner of the
  name block (the struct) was destroyed without first releasing what it owned.
- **Why "definitely" and not "indirectly" lost:** "indirectly lost" means the block
  is only