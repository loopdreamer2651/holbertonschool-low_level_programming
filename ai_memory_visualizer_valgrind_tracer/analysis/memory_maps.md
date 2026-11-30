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
