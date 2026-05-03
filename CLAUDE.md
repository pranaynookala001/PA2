# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository status

This directory currently contains only the assignment spec (`PA2.pdf`) and the provided test fixtures (`examples/`). No source code exists yet — any work in this repo is implementing ECE36800 Programming Assignment #2 from scratch. Source files (`.c`, `.h`, optional `Makefile`) belong at the repo root, not in a subdirectory (the grader unzips a flat `pa2.zip`).

## Build & run

The grader compiles with exactly this command, so the source must build cleanly under it:

```
gcc -O3 -std=c99 -Wall -Wshadow -Wvla -pedantic *.c -o pa2
```

If a `Makefile` is provided, `make pa2` must produce the same `pa2` executable. Invocation:

```
./pa2 in_file out_file1 out_file2 out_file3
```

`main` must return `EXIT_SUCCESS` only when argc is correct, the tree is built successfully, and all three output files are produced; otherwise `EXIT_FAILURE`. If a particular output cannot be computed, leave that file empty rather than skipping it — the grader scores each output file independently (30/30/40 points).

Quick smoke test against the provided fixtures (replace `<n>` with `3` or `8`):

```
./pa2 examples/<n>.pr /tmp/out.po /tmp/out.dim /tmp/out.pck
diff /tmp/out.po  examples/<n>.po
diff /tmp/out.dim examples/<n>.dim
diff /tmp/out.pck examples/<n>.pck
```

`examples/100.pr`, `500.pr`, `1K.pr` are larger inputs with no reference outputs — use them for timing only.

## Problem & I/O formats

Input is the **pre-order** traversal of a strictly binary tree (every node has 0 or 2 children). Leaves are blocks printed as `%d(%d,%d)\n` (label, width, height); internal nodes are a single `H` or `V` character on its own line. `H` means left child is *above* the cut, right child *below*; `V` means left is *to the left of* the cut, right is *to the right*.

Three outputs, all derived from the same tree:

1. **`out_file1`** — post-order traversal of the tree, leaves as `%d(%d,%d)\n`, internals as a single `H`/`V` line.
2. **`out_file2`** — post-order with each internal node printed as `%c(%d,%d)\n` giving the dimensions of its smallest enclosing room. Combine rule: `V` ⇒ `(w_l + w_r, max(h_l, h_r))`; `H` ⇒ `(max(w_l, w_r), h_l + h_r)`.
3. **`out_file3`** — one line per leaf, **in input (pre-order) order**, formatted `%d((%d,%d)(%d,%d))\n` = label, (w,h), (x,y) of the block's lower-left corner. Coordinates are assigned top-down: the root sits at `(0,0)`; for `H` the *left* child (above) gets y offset by `h_right`, for `V` the *right* child gets x offset by `w_left`. The block sits at the lower-left corner of its room.

Widths and heights fit in `int` per the spec.

## Architecture notes (when implementing)

The natural shape is three passes over the tree:
- **Build**: parse pre-order input into a node struct (kind, label, w, h, left, right).
- **Pass 1 (post-order)**: compute each internal node's room dimensions from its children. Output files 1 and 2 can be emitted during this pass.
- **Pass 2 (pre-order)**: push coordinates from parent to children using the rule above; emit output file 3.

Output 3 must follow input order, not traversal order — easiest is to record blocks into an array as they're parsed, then iterate that array after coordinates are assigned.

## Stack overflow / bonus (50 pts)

The bonus test set is specifically constructed to overflow the call stack of a naive recursive solution (think pathologically deep, skewed trees on the order of 10^5+ nodes). The spec is explicit that one implementation must satisfy *both* the time-complexity tests and the deep-tree tests — do not branch on input size.

Practical implication: **avoid recursion on the tree** in every traversal (parsing, post-order dim computation, pre-order coordinate push, free). Use an explicit heap-allocated stack/queue. The same applies to `free` — recursive `free_tree` will crash on the same inputs that crash the rest. Iterative post-order typically uses either a two-stack approach or a single stack with a "last visited" marker.

Memory hygiene matters: the spec applies a **50% penalty** for any leak or valgrind error. Close every `FILE*` and free every node, including on early-exit / error paths.

## Reference fixtures

`examples/3.*` and `examples/8.*` are the small worked examples from the spec; `8.*` exercises every dimension/coordinate combination rule and is the most useful regression fixture. The 8-block tree is illustrated on the last page of `PA2.pdf`.
