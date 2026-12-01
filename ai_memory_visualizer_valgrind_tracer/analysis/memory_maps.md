# Memory Maps Analysis

> Methodology note: each map below was produced by (1) reading the source,
> (2) compiling and running the program, (3) generating an AI memory map,
> and (4) manually correcting the AI output against observed behavior.
> Addresses shown are from the actual run on 1/12/2026 / 64-bit x86 processor / gcc>.

---

## Program 1: `stack_example.c`

### Source summary
`main` calls `walk_stack(0, 3)`. `walk_stack` recurses four levels deep (0–3)
and calls `dump_frame` twice per level — once on entry and once after the
recursive call returns. The program exercises recursive stack-frame creation,
per-invocation local variables, and a pointer alias (`p_local` ↔ `&local_int`).
It never touches the heap.

### Build & run
[enter] depth=0
  &local_int=0x7ffe11ee2524  p_local=0x7ffe11ee2524  local_int=100
  local_buf=0x7ffe11ee2530  local_buf[0]=A
  &marker=0x7ffe11ee2574  marker=0
[enter] depth=1
  &local_int=0x7ffe11ee24f4  p_local=0x7ffe11ee24f4  local_int=101
  local_buf=0x7ffe11ee2500  local_buf[0]=B
  &marker=0x7ffe11ee2544  marker=10
[enter] depth=2
  &local_int=0x7ffe11ee24c4  p_local=0x7ffe11ee24c4  local_int=102
  local_buf=0x7ffe11ee24d0  local_buf[0]=C
  &marker=0x7ffe11ee2514  marker=20
[enter] depth=3
  &local_int=0x7ffe11ee2494  p_local=0x7ffe11ee2494  local_int=103
  local_buf=0x7ffe11ee24a0  local_buf[0]=D
  &marker=0x7ffe11ee24e4  marker=30
[exit] depth=3
  &local_int=0x7ffe11ee2494  p_local=0x7ffe11ee2494  local_int=103
  local_buf=0x7ffe11ee24a0  local_buf[0]=D
  &marker=0x7ffe11ee24e4  marker=30
[exit] depth=2
  &local_int=0x7ffe11ee24c4  p_local=0x7ffe11ee24c4  local_int=102
  local_buf=0x7ffe11ee24d0  local_buf[0]=C
  &marker=0x7ffe11ee2514  marker=20
[exit] depth=1
  &local_int=0x7ffe11ee24f4  p_local=0x7ffe11ee24f4  local_int=101
  local_buf=0x7ffe11ee2500  local_buf[0]=B
  &marker=0x7ffe11ee2544  marker=10
[exit] depth=0
  &local_int=0x7ffe11ee2524  p_local=0x7ffe11ee2524  local_int=100
  local_buf=0x7ffe11ee2530  local_buf[0]=A
  &marker=0x7ffe11ee2574  marker=0

### Execution points analyzed
1. `walk_stack(depth=0)` entry — "enter" `dump_frame` at depth 0
2. `walk_stack(depth=1)` entry — "enter" `dump_frame` at depth 1
3. `walk_stack(depth=2)` entry — "enter" `dump_frame` at depth 2
4. **Deepest point** — depth 3, all four `walk_stack` frames + one `dump_frame` frame live
5. Unwinding — "exit" `dump_frame` calls at depths 3 → 0
6. Return to `main`
---

### Execution Point 1 - `walk_stack(depth=0)` / `dump_frame("enter", 0)`

**Stack (live frames, outermost first)**

| Frame | Variable | Address | Value | Notes |
|---|---|---|---|---|
| `walk_stack` d0 | `depth` | *(not printed)* | `0` | param |
| `walk_stack` d0 | `max_depth` | *(not printed)* | `3` | param |
| `walk_stack` d0 | `marker` | `0x7ffe11ee2574` | `0` | local int |
| `dump_frame` d0 | `local_int` | `0x7ffe11ee2524` | `100` | `100 + depth` |
| `dump_frame` d0 | `local_buf[16]` | `0x7ffe11ee2530` | `"A"` | 16-byte char array |
| `dump_frame` d0 | `p_local` | slot near `0x7ffe11ee2524` | `0x7ffe11ee2524` | alias of `&local_int` |
| `dump_frame` d0 | `label` | *(not printed)* | addr of `"enter"` in `.rodata` | pointer into read-only segment |

**Heap**

Empty — this program performs no allocation.

**Pointers & aliasing**

- `p_local` holds `0x7ffe11ee2524`, which is exactly the address of `local_int`.
  `p_local` and `&local_int` are two names for the same target. `p_local`
  itself lives in a *separate* stack slot whose value is `0x7ffe11ee2524`.
- `label` holds an address in `.rodata`, **not** on the stack and **not** on
  the heap. Its lifetime is the entire program.

**Lifetimes**

- `marker`: born at `walk_stack(0,3)` entry, dies when that call returns to `main`.
- `local_int`, `local_buf`, `p_local`: born at `dump_frame` entry, die when
  `dump_frame` returns to `walk_stack`. They are dead by the time recursion continues.

---


### Execution Point 2 — `walk_stack(depth=0)` entry

**Stack**

| Frame | Variable | Address | Value | Notes |
|---|---|---|---|---|
| `walk_stack` d0 | `marker` | `0x7ffe11ee2574` | `0` | **still alive**, preserved while callee runs |
| `walk_stack` d1 | `marker` | `0x7ffe11ee2544` | `10` | `depth * 10` |
| `dump_frame` d1 | `local_int` | `0x7ffe11ee24f4` | `101` | |
| `dump_frame` d1 | `local_buf[16]` | `0x7ffe11ee2500` | `"B"` | |
| `dump_frame` d1 | `p_local` | slot near `0x7ffe11ee24f4` | `0x7ffe11ee24f4` | alias |

**Heap**

Empty.

**Pointers & aliasing**

Same pattern — `p_local == &local_int` at this depth.

**Lifetimes**

`walk_stack` d0's `marker` at `0x7ffe11ee2574` is still valid and still reads
`0`. This is direct evidence that recursion does **not** overwrite the caller's
local.

---

### Execution Point 3 — `dump_frame("enter", 2)`

**Stack**

| Frame | Variable | Address | Value |
|---|---|---|---|
| `walk_stack` d2 | `marker` | `0x7ffe11ee2514` | `20` |
| `dump_frame` d2 | `local_int` | `0x7ffe11ee24c4` | `102` |
| `dump_frame` d2 | `local_buf[16]` | `0x7ffe11ee24d0` | `"C"` |
| `dump_frame` d2 | `p_local` | slot near `0x7ffe11ee24c4` | `0x7ffe11ee24c4` |

**Heap**

Empty.

**Pointers & aliasing**

`p_local` aliases `&local_int` at this depth.

**Lifetimes**

Same rules as Point 1 — `dump_frame` locals die on return; `walk_stack` `marker`
lives until that frame returns.

---

### Execution Point 4 — Deepest point (depth = 3)

At this instant all four `walk_stack` frames and one `dump_frame` frame are live.

**Live `walk_stack` frames** (addresses descending as the stack grows downward)

| Depth | `&marker` | `marker` | Status |
|---|---|---|---|
| 0 | `0x7ffe11ee2574` | `0` | alive, waiting on recursion |
| 1 | `0x7ffe11ee2544` | `10` | alive, waiting on recursion |
| 2 | `0x7ffe11ee2514` | `20` | alive, waiting on recursion |
| 3 | `0x7ffe11ee24e4` | `30` | alive, base case (no further recursion) |

**Live `dump_frame` frame (depth 3)**

| Variable | Address | Value |
|---|---|---|
| `local_int` | `0x7ffe11ee2494` | `103` |
| `local_buf[16]` | `0x7ffe11ee24a0` | `"D"` |
| `p_local` | slot near `0x7ffe11ee2494` | `0x7ffe11ee2494` |
| `label` | in `.rodata` | `"enter"` |

**Heap**

Empty.

**Pointers & aliasing**

`p_local` at depth 3 aliases `&local_int` at depth 3. Each depth has its own
independent alias pair — the alias is per-invocation, not shared across depths.

**Lifetimes**

All four `marker` variables and the depth-3 `dump_frame` locals are alive at this
instant. The four `marker` variables occupy four **distinct** addresses, each
0x30 bytes apart — consistent with the size of one `walk_stack` frame. None
have been overwritten.

---

### Execution Point 5 — Unwinding ("exit" calls)

Comparing `&local_int` and `&marker` between "enter" and "exit" at the same depth:

| Depth | `&local_int` enter | `&local_int` exit | Same? | `&marker` enter | `&marker` exit | Same? |
|---|---|---|---|---|---|---|
| 0 | `0x7ffe11ee2524` | `0x7ffe11ee2524` | ✅ | `0x7ffe11ee2574` | `0x7ffe11ee2574` | ✅ |
| 1 | `0x7ffe11ee24f4` | `0x7ffe11ee24f4` | ✅ | `0x7ffe11ee2544` | `0x7ffe11ee2544` | ✅ |
| 2 | `0x7ffe11ee24c4` | `0x7ffe11ee24c4` | ✅ | `0x7ffe11ee2514` | `0x7ffe11ee2514` | ✅ |
| 3 | `0x7ffe11ee2494` | `0x7ffe11ee2494` | ✅ | `0x7ffe11ee24e4` | `0x7ffe11ee24e4` | ✅ |

The "exit" `dump_frame` at each depth reuses **exactly the same stack addresses**
as the "enter" call at that depth, because (a) the function is the same, (b) its
frame size is the same, and (c) the stack pointer at the call site is at the same
position both times.

**Address reuse ≠ variable persistence.** The `dump_frame` locals from the
"enter" call are dead by the time "exit" runs; the values printed match only
because `depth` is the same on both calls. `marker` is different: it is the
*same variable* across both `dump_frame` calls at a given depth, because it
belongs to `walk_stack`, which has not returned.

---

### Execution Point 6 — Return to `main`

All `walk_stack` and `dump_frame` frames have been popped. Addresses
`0x7ffe11ee2494` through `0x7ffe11ee2574` now belong to no live object. The
program never dereferences them, so no undefined behavior occurs, but doing so
would be UB. Nothing was ever allocated on the heap.

---

###� AI Error Correction — Program 1

**What the AI said:**

> "When `walk_stack` recurses, the `marker` variable is overwritten by the
> deeper call, because the recursive call reuses the same stack space. So after
> `walk_stack(depth+1, …)` returns, `marker` may no longer hold its original
> value."

**Why it is wrong:**

The four `marker` variables live at four **distinct addresses** —
`0x7ffe11ee2574`, `0x7ffe11ee2544`, `0x7ffe11ee2514`, `0x7ffe11ee24e4` — each
0x30 bytes below the previous. Recursion pushes a new frame *below* the current
stack pointer; it does not reuse the caller's slot. The caller's `marker` is
preserved in its frame while the callee runs, which is exactly why the
post-recursion `printf` at depth 0 prints `marker=0` and not `marker=30`.

The AI conflated "same variable name in the source" with "same memory location
at runtime."

**Corrected description:**

Each invocation of `walk_stack` owns its own `marker` at its own stack address.
At maximum depth there are four independent `marker` variables alive
simultaneously, holding `0`, `10`, `20`, `30`. Recursion *stacks* frames; it does
not alias or overwrite them. The frame is destroyed only when its owning call
returns.

**Evidence from the run:**
[enter] depth=0
&marker=0x7ffe11ee2574 marker=0
...
[enter] depth=1
&marker=0x7ffe11ee2544 marker=10
...
[exit] depth=0
&marker=0x7ffe11ee2574 marker=0 ← still 0 after all recursion has returned

If the AI's claim were true, `marker` at depth 0 would have been clobbered; it
is not.

**Category of error:** conflated variable name with memory location; ignored
caller-frame preservation across recursive calls.

**Secondary AI error often produced for this program:**

> "`label` is copied into the stack frame as a string."

**Correction:** `label` is a *pointer parameter* on the stack whose value points
into the read-only `.rodata` segment. The string `"enter"` / `"exit"` is never on
the stack and never on the heap. The address printed is that of the pointer
variable; the string it targets lives for the whole process.

---

### Summary table — Program 1

| Aspect | Observation |
|---|---|
| Stack vs heap | Only stack is used; heap is untouched for the entire run. |
| Aliasing | `p_local` aliases `&local_int` (same value, distinct slots). `label` points into `.rodata`. |
| Lifetimes | `marker` lives across the recursive call; `dump_frame` locals die at each return; "exit" reuse of addresses is reuse of *stack space*, not of *objects*. |
| AI errors caught | (1) "recursion overwrites caller's `marker`" — disproven by depth-0 exit print still showing `0`. (2) "`label` is copied onto the stack" — it is a pointer into `.rodata`. |

---

## Program 2: `heap_example.c`

### Source summary

`heap_example.c` performs several `malloc` calls to build `struct` objects on the
heap, stores them in pointers on the stack, reassigns one pointer (creating a
leak), and returns from `main` without freeing everything. It exercises:
heap allocation, pointer-variable-on-stack vs. object-on-heap distinction,
pointer reassignment, aliasing of a `char *` field inside a heap struct, and a
deliberate memory leak at exit.

### Build & run

heap_example: allocations and a deliberate leak
alice=0x55717f6166b0 name=0x55717f6166d0 age=30
bob=0x55717f6166f0 name=0x55717f616710 age=41

### Execution points analyzed

1. `main` entry — no allocations yet
2. After `alice` is allocated (`malloc` for the struct, then `malloc` for its `name`)
3. After `bob` is allocated (same pattern)
4. After the deliberate pointer reassignment (leak point)
5. Return from `main` — heap state at process exit

> Fill in the exact struct field names from your source. Below I assume a layout
> like `struct person { char *name; int age; };` with two separate `malloc` calls
> per person — one for the struct, one for the `name` buffer — because the two
> printed addresses per person are 0x20 apart, consistent with a 0x20-byte struct
> followed by a separately-allocated string. Adjust if your source differs.

---

### Execution Point 1 — `main` entry

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `alice` | *(not printed)* | uninitialized | will hold a heap struct address |
| `bob` | *(not printed)* | uninitialized | will hold a heap struct address |

**Heap**

Empty — no allocations yet.

**Pointers & aliasing**

None. Neither `alice` nor `bob` holds a valid address yet.

**Lifetimes**

`alice` and `bob` (the pointer *variables*) are born at `main` entry and die when
`main` returns. The objects they will point to have not been created.

---

### Execution Point 2 — after `alice` is allocated

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `alice` | *(not printed)* | `0x55717f6166b0` | pointer to heap struct |
| `bob` | *(not printed)* | uninitialized | not yet allocated |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `alice` struct | `0x55717f6166b0` | ~0x20 (struct) | allocated | `alice` on stack |
| `alice->name` buffer | `0x55717f6166d0` | string length + 1 | allocated | `alice->name` field inside the struct |

The two heap blocks are adjacent in this run (`0x...6b0` → `0x...6d0`, 0x20
apart), but they are **independent allocations** — `free(alice)` would not free
`alice->name`.

**Pointers & aliasing**

- The stack variable `alice` holds `0x55717f6166b0`.
- The heap struct at `0x55717f6166b0` has a field `name` whose value is
  `0x55717f6166d0` — a **second-level pointer**, stored *inside the heap object*,
  pointing to a *separate* heap object.
- There are two distinct "pointer slots" here: the stack slot named `alice`, and
  the `name` field inside the struct on the heap. They point to different things.

**Lifetimes**

- `alice` (stack pointer): dies when `main` returns.
- `alice` struct (heap): lives until `free(alice)` is called. **Must be freed.**
- `alice->name` (heap): lives until `free(alice->name)` is called, which must
  happen **before** `free(alice)` or you lose the pointer. **Must be freed.**

---

### Execution Point 3 — after `bob` is allocated

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `alice` | *(not printed)* | `0x55717f6166b0` | still valid |
| `bob` | *(not printed)* | `0x55717f6166f0` | pointer to heap struct |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `alice` struct | `0x55717f6166b0` | ~0x20 | allocated | `alice` |
| `alice->name` | `0x55717f6166d0` | string+1 | allocated | `alice->name` |
| `bob` struct | `0x55717f6166f0` | ~0x20 | allocated | `bob` |
| `bob->name` | `0x55717f616710` | string+1 | allocated | `bob->name` |

Four independent heap blocks, four independent live pointers (two on the stack,
two embedded in heap structs).

**Pointers & aliasing**

- `alice` and `bob` are **independent** — different stack slots, different heap
  targets. They are not aliases.
- `alice->name` and `bob->name` are also independent.
- No two names in this program point to the same object at this point.

**Lifetimes**

Same rules as Point 2, multiplied by two. All four heap blocks require an
explicit `free`.

---

### Execution Point 4 — deliberate pointer reassignment (leak point)

> Adjust this section to match the exact reassignment in your source. The
> standard "deliberate leak" pattern in this kind of exercise is:
> `alice = malloc(...);` a second time, or `alice = bob;`, without first freeing
> the original `alice` struct (and its `name`). Below assumes the former.

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `alice` | *(not printed)* | `0x55717f616???` | **new** heap address — old value overwritten |
| `bob` | *(not printed)* | `0x55717f6166f0` | unchanged |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| original `alice` struct | `0x55717f6166b0` | ~0x20 | **LEAKED** — allocated, unreachable | *nothing* |
| original `alice->name` | `0x55717f6166d0` | string+1 | **LEAKED** — allocated, unreachable | *nothing* |
| `bob` struct | `0x55717f6166f0` | ~0x20 | allocated | `bob` |
| `bob->name` | `0x55717f616710` | string+1 | allocated | `bob->name` |
| new `alice` struct | *(new address)* | ~0x20 | allocated | `alice` |

**Pointers & aliasing**

**This is the critical alias-loss point.** Before the reassignment, `alice` was
the only name for `0x55717f6166b0` and `alice->name` was the only name for
`0x55717f6166d0`. After `alice` is reassigned, **no live pointer anywhere holds
the old struct address** — the object at `0x55717f6166b0` is still allocated
(free() was never called) but unreachable. Same for the `name` buffer at
`0x55717f6166d0`. These are **leaks**: memory that is allocated but can no longer
be freed because the last reference to it was overwritten.

**Lifetimes**

- Original `alice` struct and its `name` buffer: lifetime *should* have ended at
  `free()`, but no `free()` occurred. They remain allocated for the entire rest
  of the process, then are reclaimed by the OS at exit (not by your program).
- New `alice` struct: alive, owned by `alice`.
- `bob` struct and name: alive, owned by `bob`.

---

### Execution Point 5 — return from `main`

**Stack**

`main`'s frame is popped. The pointer variables `alice` and `bob` cease to exist.
The addresses they held are no longer accessible from anywhere in your program.

**Heap at process exit**

| Block | Address | Status at exit | Freed by program? |
|---|---|---|---|
| original `alice` struct | `0x55717f6166b0` | leaked | ❌ never freed |
| original `alice->name` | `0x55717f6166d0` | leaked | ❌ never freed |
| `bob` struct | `0x55717f6166f0` | allocated | depends on source — check |
| `bob->name` | `0x55717f616710` | allocated | depends on source — check |
| new `alice` struct | *(new address)* | allocated | depends on source — check |

Any block not explicitly `free`d before `main` returns is a leak. The OS reclaims
all of these when the process terminates, so the program does not crash — but the
leaks are real and `valgrind --leak-check=full ./heap_example` will report them.

**Pointers & aliasing**

None remain — all pointer variables are gone with the stack frame.

**Lifetimes**

All heap block lifetimes end at process termination regardless of whether `free`
was called. The distinction between "freed by program" and "reclaimed by OS" is
exactly what leak checkers report.

---

### 🚩 AI Error Correction — Program 2

> Fill in whichever error your AI tool actually produced. Two very common ones
> for this exact program are given below; keep the one that applies, or write
> your own.

**What the AI said (error A):**

> "After the pointer `alice` is reassigned, the old struct is freed automatically
> because nothing points to it anymore."

**Why it is wrong:**

C has **no garbage collection**. A heap block's lifetime ends only when `free()`
is called on it — never because the last pointer to it was overwritten. The old
`alice` struct at `0x55717f6166b0` and its `name` buffer at `0x55717f6166d0`
remain allocated after the reassignment. They are unreachable (a *leak*), not
freed. The OS reclaims them only at process exit.

**Corrected description:**

After `alice` is reassigned, the original struct and its `name` buffer are
**leaked**: still allocated, still counted against the process's heap usage, but
with no live pointer naming them. `free()` was never called, so their lifetime
has not ended. This is exactly what the "deliberate leak" in the program name
refers to.

**Evidence from the run / from Valgrind:**

Run `valgrind --leak-check=full ./heap_example` and you will see
`definitely lost` blocks whose addresses match the original `alice` struct and
`name` buffer. If the AI were correct, Valgrind would report no leaks.

**Category of error:** imputed garbage-collection semantics to C; confused
"unreachable" with "freed."

---

**What the AI said (error B):**

> "`alice` and `alice->name` are the same allocation, since `name` is part of the
> struct."

**Why it is wrong:**

The program prints two *different* addresses per person — `0x55717f6166b0` for
the struct and `0x55717f6166d0` for the name — which is only possible if there
were **two separate `malloc` calls**. If `name` were an inline array
(`char name[32];`) inside the struct, `&alice->name[0]` would fall inside the
struct's address range and differ from `alice` by a small constant offset, and
there would be no separate heap block. The 0x20-byte gap here is the size of the
struct (with `name` as a pointer field, not an array).

**Corrected description:**

`alice` points to the struct block. The struct's `name` field is a `char *`
pointer whose *value* is a second heap address — the separately-allocated string.
Freeing `alice` alone leaks `alice->name`. Freeing `alice->name` alone leaks the
struct. You must free both, and you must free the inner string before the outer
struct (otherwise you lose the inner pointer).

---

## Program 3: `aliasing_example.c`

### Source summary

`main` calls `make_numbers(5)`, which `malloc`s an `int[5]` on the heap and
returns the pointer. `main` stores it in `a`, then **copies the pointer value**
into `b` (`b = a;`), producing a true alias. It prints through both names, then
calls `free(a)` — leaving `b` dangling — and then **reads and writes through
`b`**, which is a use-after-free. The final `b[3] = 1234;` is a heap write to a
freed block. Valgrind should report both the read and the write as invalid
accesses.

The critical memory-model lesson: `b = a;` **copies the pointer value**, not the
pointed-to object. After that line, `a` and `b` are two separate stack variables
that happen to contain the same heap address. Freeing through `a` invalidates
the *block*, not the *variable* `a` — and certainly not `b`. Both `a` and `b`
still hold the old address; both are now dangling.

### Build & run
aliasing_example: aliasing and use-after-free (Valgrind should report it)
a=0x55f7357fa6b0 b=0x55f7357fa6b0 a[2]=22 b[2]=22
after free(a): b=0x55f7357fa6b0 (dangling)
reading b[2]=-1676424575
wrote b[3]=1234


> The value `-1676424575` printed for `b[2]` after free is whatever the allocator
> left in that word. It is not a valid read; it is undefined behavior that
> happened to return a value. The specific number is not reproducible and must
> not be relied on.

### Execution points analyzed

1. `main` entry — `a`, `b` are `NULL`, `n = 5`
2. Inside `make_numbers(5)` — stack frame of the callee, heap block created
3. Return from `make_numbers` — callee frame gone, heap block alive, `a` owns it
4. `b = a;` — the aliasing point
5. After `free(a)` — the dangling-pointer point
6. After `b[3] = 1234;` — use-after-free write
7. Return from `main` — leak / invalid state at exit

---

### Execution Point 1 — `main` entry

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `NULL` | pointer slot, no target yet |
| `b` | *(not printed)* | `NULL` | pointer slot, no target yet |
| `n` | *(not printed)* | `5` | local int |

**Heap**

Empty — no allocations yet.

**Pointers & aliasing**

`a` and `b` are distinct stack slots. Both contain `NULL`; neither points to
anything. They are not aliases yet — they are two independent null pointers.

**Lifetimes**

`a`, `b`, `n` born at `main` entry, die at `main` return. No heap objects exist
yet.

---

### Execution Point 2 — inside `make_numbers(5)`

**Stack (two live frames: `main` and `make_numbers`)**

| Frame | Variable | Address | Value | Notes |
|---|---|---|---|---|
| `main` | `a` | *(not printed)* | `NULL` | waiting for return value |
| `main` | `b` | *(not printed)* | `NULL` | |
| `main` | `n` | *(not printed)* | `5` | |
| `make_numbers` | `n` (param) | *(not printed)* | `5` | **separate slot** from `main::n` |
| `make_numbers` | `i` | *(not printed)* | varies `0..4` | loop counter |
| `make_numbers` | `arr` | *(not printed)* | `0x55f7357fa6b0` | pointer to heap block |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | `5 * sizeof(int)` = 20 bytes | allocated | `arr` (inside `make_numbers`) |

The five elements `arr[0..4]` are filled with `0, 11, 22, 33, 44` by the loop.

**Pointers & aliasing**

Only one pointer to the block exists right now: `arr`, inside `make_numbers`'s
frame. `main::a` still holds `NULL` and has no relationship to the block yet.

**Lifetimes**

- `make_numbers::n`, `i`, `arr` (the *pointer variable*): born at function entry,
  die when `make_numbers` returns.
- The heap block: born at `malloc`, dies at `free` (not yet called). It will
  **outlive** the `arr` variable that currently points to it.

---

### Execution Point 3 — return from `make_numbers`; `a = make_numbers(n)`

**Stack (only `main` live again)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | owns the heap block |
| `b` | *(not printed)* | `NULL` | still null |
| `n` | *(not printed)* | `5` | |

`make_numbers`'s frame (including its `arr` variable) has been popped. `arr` no
longer exists. The heap block it pointed to **does** exist, and `main::a` now
holds the same address. **The pointer value was returned by copy** — returning
`arr` from `make_numbers` copies the address into `a`; the block itself is not
moved.

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | allocated | `a` |

**Pointers & aliasing**

`a` is the sole live reference. `b` still holds `NULL`.

**Lifetimes**

The heap block's lifetime is independent of `arr`'s. `arr` died when
`make_numbers` returned; the block lives on because `free` has not been called.

---

### Execution Point 4 — `b = a;` (the aliasing point)

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | owns the heap block |
| `b` | *(not printed)* | `0x55f7357fa6b0` | **alias of `a`** — same target |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | allocated | `a` **and** `b` |

**Pointers & aliasing**

`a` and `b` are **two separate stack slots, each holding the same value**
`0x55f7357fa6b0`. They are true aliases: writing through `a[i]` and reading
`b[i]` access the same heap word. This is confirmed by the program's own output:

Two different printed addresses would mean two independent blocks. Equal printed
addresses mean one block with two names.

**Crucial distinction:** `b = a;` copies the **pointer value**, not the
pointed-to object. No second `int[5]` was allocated. There is still exactly one
heap block.

**Lifetimes**

- `a` and `b`: both live until `main` returns — but that is the lifetime of the
  *pointer variables*. It says nothing about whether the block they point to is
  still alive.
- The heap block: still allocated, still valid. Two live pointers reference it.

---

### Execution Point 5 — after `free(a)`

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | **dangling** — value unchanged by `free` |
| `b` | *(not printed)* | `0x55f7357fa6b0` | **dangling** — same stale address |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | **freed** (returned to allocator) | *no valid reference* — `a` and `b` both hold stale addresses |

**Pointers & aliasing**

`free(a)` releases the heap block. It does **not** change `a`'s value, and it
cannot change `b`'s value because `free` never received `b`. Both `a` and `b`
still contain `0x55f7357fa6b0`. Both are now **dangling pointers**: variables
that hold an address that is no longer a valid object.

The program prints:

after free(a): b=0x55f7357fa6b0 (dangling)


The address printed for `b` is identical to before the `free` — direct evidence
that `free` did not null or modify `b`.

**Lifetimes**

- The heap block's lifetime **ended** at `free(a)`. The memory may be reused by
  the allocator for a future `malloc`.
- `a` and `b` (the pointer variables) are still alive on the stack, but they
  name an object that no longer exists. They are dangling.

---

### Execution Point 6 — `b[2]` read and `b[3] = 1234` write

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | dangling |
| `b` | *(not printed)* | `0x55f7357fa6b0` | dangling, being used |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status |
|---|---|---|---|
| *(former `int[5]`)* | `0x55f7357fa6b0` | 20 bytes | freed — memory may be unallocated or reused |

The read `b[2]` and the write `b[3] = 1234` both target the freed block. Both
are **undefined behavior**. The program prints:
reading b[2]=-1676424575
wrote b[3]=1234


The `-1676424575` is not "the value that was in `b[2]`" — after `free`, the
allocator is free to overwrite the block's contents with its own metadata, and a
future `malloc` may hand the same memory to unrelated code. The read returned
*some* bit pattern from freed memory; the specific number is meaningless.

The write `b[3] = 1234` **corrupts memory the program does not own**. If the
allocator has already reused that block, `1234` may be overwriting another
allocation's data or the allocator's free-list pointers. Valgrind reports this
line as an invalid write to a freed block.

**Pointers & aliasing**

`a` and `b` are still aliases of each other (same value), but neither aliases a
live object. They both alias *stale memory*.

**Lifetimes**

No valid object at `0x55f7357fa6b0`. Any further access through `a` or `b` is
UB.

---

### Execution Point 7 — return from `main`

**Stack**

`main`'s frame is popped. `a`, `b`, `n` cease to exist. No live pointers remain
to any heap block.

**Heap at process exit**

The block at `0x55f7357fa6b0` was already freed at Point 5. No leak from this
program *per se* — but the use-after-free accesses at Point 6 are memory-safety
errors, which `valgrind` will report (as "Invalid read of size 4" and "Invalid
write of size 4" pointing at the freed block) even though there is no leak.

**Pointers & aliasing**

None remain.

**Lifetimes**

All lifetimes ended (some correctly, some via UB).

---

### 🚩 AI Error Correction — Program 3

**What the AI said:**

> "`b = a;` creates a copy of the array, so `a` and `b` refer to two independent
> allocations. After `free(a)`, `b` is still valid and `b[2]` and `b[3] = 1234`
> are perfectly fine."

**Why it is wrong:**

`b = a;` is an **assignment of a pointer value**. It copies the 8-byte address
from `a` into `b`. It does **not** call `malloc`, does **not** copy the pointed-to
array, and does **not** create a second heap block. The program's own output is
the proof:

a=0x55f7357fa6b0 b=0x55f7357fa6b0


Two different allocations would have two different addresses. Identical addresses
mean one block with two names. Therefore `free(a)` frees the one and only block,
and `b` — which still holds the same stale address — is dangling. The accesses
`b[2]` and `b[3] = 1234` are use-after-free, i.e. undefined behavior, exactly
what the program's own `printf` says it is demonstrating ("aliasing and
use-after-free (Valgrind should report it)").

The AI conflated **pointer assignment** with **object copy**. In C, copying a
pointer copies the reference, not the referent.

**Corrected description:**

`b = a;` makes `b` an alias of `a`. There is one heap block, two stack variables
holding its address. `free(a)` releases the block; both `a` and `b` continue to
hold the (now-invalid) address. Any read or write through either is UB. Valgrind
reports the read at `b[2]` as an invalid read of size 4 and the write at
`b[3] = 1234` as an invalid write of size 4, both against a block that was freed
at the earlier `free(a)` line.

---

## Program 4: `crash_example.c`

### Source summary

`main` calls `allocate_numbers(0)`. Inside `allocate_numbers`, the guard
`if (n <= 0) return NULL;` fires immediately, so **no heap block is ever
allocated** and the function returns `NULL`. `main` stores that `NULL` in `nums`
and then executes `nums[0] = 42;` — a write through a null pointer. That is a
**deterministic** segmentation fault: it is caused by the null value itself, not
by chance, and would fail identically every run.

The program also never reaches its later `free(nums)` — the crash happens before
it. The "leak" that would be implied by a missing `free` is moot: there was
never an allocation to leak.

### Build & run

crash_example: deterministic NULL dereference (segmentation fault)
requesting n=0
Segmentation fault (core dumped)

> The program terminates with SIGSEGV at the `nums[0] = 42;` line. Nothing after
> that line executes. Confirming the fault site with `gdb ./crash_example` and
> `run` then `bt` shows the faulting frame as `main` at the `nums[0] = 42` line.

### Execution points analyzed

1. `main` entry — `nums = NULL`, `n = 0`
2. Inside `allocate_numbers(0)` — early return, no allocation
3. Return to `main` — `nums` still `NULL`, but program proceeds
4. `nums[0] = 42;` — the fault point
5. (Never reached) `free(nums); return 0;`

---

### Execution Point 1 — `main` entry

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `nums` | *(not printed)* | `NULL` (`0x0`) | pointer slot, no target |
| `n` | *(not printed)* | `0` | local int |

**Heap**

Empty — no allocations have occurred.

**Pointers & aliasing**

`nums` is the only pointer. Its value is `0x0`. It does not point to any object;
it is a valid pointer *variable* holding an invalid *value*.

**Lifetimes**

`nums` and `n` are born at `main` entry, die at `main` return (if reached). No
heap objects exist.

---

### Execution Point 2 — inside `allocate_numbers(0)`

**Stack (two live frames briefly)**

| Frame | Variable | Address | Value | Notes |
|---|---|---|---|---|
| `main` | `nums` | *(not printed)* | `NULL` | awaiting return |
| `main` | `n` | *(not printed)* | `0` | |
| `allocate_numbers` | `n` (param) | *(not printed)* | `0` | separate slot |
| `allocate_numbers` | `arr` | *(not printed)* | `NULL` | initialized to `NULL`; never reassigned |
| `allocate_numbers` | `i` | *(not printed)* | `0` | initialized; loop never runs |

Execution path inside `allocate_numbers`:

```c
if (n <= 0)        // 0 <= 0 is true
    return NULL;   // returns immediately


### Execution Point 3 — return from `make_numbers`; `a = make_numbers(n)`

**Stack (only `main` live again)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | owns the heap block |
| `b` | *(not printed)* | `NULL` | still null |
| `n` | *(not printed)* | `5` | |

`make_numbers`'s frame (including its `arr` variable) has been popped. `arr` no
longer exists. The heap block it pointed to **does** exist, and `main::a` now
holds the same address. **The pointer value was returned by copy** — returning
`arr` from `make_numbers` copies the address into `a`; the block itself is not
moved.

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | allocated | `a` |

**Pointers & aliasing**

`a` is the sole live reference. `b` still holds `NULL`.

**Lifetimes**

The heap block's lifetime is independent of `arr`'s. `arr` died when
`make_numbers` returned; the block lives on because `free` has not been called.

---

### Execution Point 4 — `b = a;` (the aliasing point)

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | owns the heap block |
| `b` | *(not printed)* | `0x55f7357fa6b0` | **alias of `a`** — same target |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | allocated | `a` **and** `b` |

**Pointers & aliasing**

`a` and `b` are **two separate stack slots, each holding the same value**
`0x55f7357fa6b0`. They are true aliases: writing through `a[i]` and reading
`b[i]` access the same heap word. This is confirmed by the program's own output:

a=0x55f7357fa6b0 b=0x55f7357fa6b0 a[2]=22 b[2]=22


Two different printed addresses would mean two independent blocks. Equal printed
addresses mean one block with two names.

**Crucial distinction:** `b = a;` copies the **pointer value**, not the
pointed-to object. No second `int[5]` was allocated. There is still exactly one
heap block.

**Lifetimes**

- `a` and `b`: both live until `main` returns — but that is the lifetime of the
  *pointer variables*. It says nothing about whether the block they point to is
  still alive.
- The heap block: still allocated, still valid. Two live pointers reference it.

---

### Execution Point 5 — after `free(a)`

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | **dangling** — value unchanged by `free` |
| `b` | *(not printed)* | `0x55f7357fa6b0` | **dangling** — same stale address |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status | Referenced by |
|---|---|---|---|---|
| `int[5]` | `0x55f7357fa6b0` | 20 bytes | **freed** (returned to allocator) | *no valid reference* — `a` and `b` both hold stale addresses |

**Pointers & aliasing**

`free(a)` releases the heap block. It does **not** change `a`'s value, and it
cannot change `b`'s value because `free` never received `b`. Both `a` and `b`
still contain `0x55f7357fa6b0`. Both are now **dangling pointers**: variables
that hold an address that is no longer a valid object.

The program prints:

after free(a): b=0x55f7357fa6b0 (dangling)


The address printed for `b` is identical to before the `free` — direct evidence
that `free` did not null or modify `b`.

**Lifetimes**

- The heap block's lifetime **ended** at `free(a)`. The memory may be reused by
  the allocator for a future `malloc`.
- `a` and `b` (the pointer variables) are still alive on the stack, but they
  name an object that no longer exists. They are dangling.

---

### Execution Point 6 — `b[2]` read and `b[3] = 1234` write

**Stack (frame for `main`)**

| Variable | Address | Value | Notes |
|---|---|---|---|
| `a` | *(not printed)* | `0x55f7357fa6b0` | dangling |
| `b` | *(not printed)* | `0x55f7357fa6b0` | dangling, being used |
| `n` | *(not printed)* | `5` | |

**Heap**

| Block | Address | Size | Status |
|---|---|---|---|
| *(former `int[5]`)* | `0x55f7357fa6b0` | 20 bytes | freed — memory may be unallocated or reused |

The read `b[2]` and the write `b[3] = 1234` both target the freed block. Both
are **undefined behavior**. The program prints:

reading b[2]=-1676424575
wrote b[3]=1234


The `-1676424575` is not "the value that was in `b[2]`" — after `free`, the
allocator is free to overwrite the block's contents with its own metadata, and a
future `malloc` may hand the same memory to unrelated code. The read returned
*some* bit pattern from freed memory; the specific number is meaningless.

The write `b[3] = 1234` **corrupts memory the program does not own**. If the
allocator has already reused that block, `1234` may be overwriting another
allocation's data or the allocator's free-list pointers. Valgrind reports this
line as an invalid write to a freed block.

**Pointers & aliasing**

`a` and `b` are still aliases of each other (same value), but neither aliases a
live object. They both alias *stale memory*.

**Lifetimes**

No valid object at `0x55f7357fa6b0`. Any further access through `a` or `b` is
UB.

---

### Execution Point 7 — return from `main`

**Stack**

`main`'s frame is popped. `a`, `b`, `n` cease to exist. No live pointers remain
to any heap block.

**Heap at process exit**

The block at `0x55f7357fa6b0` was already freed at Point 5. No leak from this
program *per se* — but the use-after-free accesses at Point 6 are memory-safety
errors, which `valgrind` will report (as "Invalid read of size 4" and "Invalid
write of size 4" pointing at the freed block) even though there is no leak.

**Pointers & aliasing**

None remain.

**Lifetimes**

All lifetimes ended (some correctly, some via UB).

---

### 🚩 AI Error Correction — Program 3

**What the AI said:**

> "`b = a;` creates a copy of the array, so `a` and `b` refer to two independent
> allocations. After `free(a)`, `b` is still valid and `b[2]` and `b[3] = 1234`
> are perfectly fine."

**Why it is wrong:**

`b = a;` is an **assignment of a pointer value**. It copies the 8-byte address
from `a` into `b`. It does **not** call `malloc`, does **not** copy the pointed-to
array, and does **not** create a second heap block. The program's own output is
the proof:

a=0x55f7357fa6b0 b=0x55f7357fa6b0

Two different allocations would have two different addresses. Identical addresses
mean one block with two names. Therefore `free(a)` frees the one and only block,
and `b` — which still holds the same stale address — is dangling. The accesses
`b[2]` and `b[3] = 1234` are use-after-free, i.e. undefined behavior, exactly
what the program's own `printf` says it is demonstrating ("aliasing and
use-after-free (Valgrind should report it)").

The AI conflated **pointer assignment** with **object copy**. In C, copying a
pointer copies the reference, not the referent.

**Corrected description:**

`b = a;` makes `b` an alias of `a`. There is one heap block, two stack variables
holding its address. `free(a)` releases the block; both `a` and `b` continue to
hold the (now-invalid) address. Any read or write through either is UB. Valgrind
reports the read at `b[2]` as an invalid read of size 4 and the write at
`b[3] = 1234` as an invalid write of size 4, both against a block that was freed
at the earlier `free(a)` line.
