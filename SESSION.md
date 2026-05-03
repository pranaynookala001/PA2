# PA2 session handoff (2026-05-01)

Paste this whole file into a fresh Claude Code session on Purdue's ECN to pick up where we left off.

## Status

PA2 implementation is **done and verified locally on macOS** at the grader's actual scales (we have `grade_log.csv` from a prior submission, so we know the exact test sizes). The remaining unknown is **valgrind** — not available on macOS, so it needs to be run on ECN before submission.

### Grader's actual test corpus (from `PA2 feedback files .../grade_log.csv`)

- **Base set:** 8.pr, 50.pr, 100.pr, 500.pr, 1K.pr, 5K.pr, 10K.pr, 50K.pr, 100K.pr, 500K.pr, **1M.pr** (1M rectangles / 2M nodes).
- **Bonus (stack-overflow) set:** 400Ks.pr, 500Ks.pr, 600Ks.pr, 750Ks.pr, **1Ms.pr** (1M rectangles / 2M nodes, designed to overflow recursive impls).
- **Main set:** invalid input filename, invalid output filename, too few args, too many args.
- The grader runs valgrind on every passing test. Memory leaks/errors → 50% penalty.

### Verified locally

| Test | Result |
|---|---|
| Build with `-O3 -std=c99 -Wall -Wshadow -Wvla -pedantic` | zero warnings |
| `examples/3.pr` and `examples/8.pr` byte-diff vs reference | 6/6 diffs empty |
| Balanced random trees: 50, 5K, 10K, 50K, 100K, 500K, 1M leaves | all complete, line counts match (`po=2n-1`, `dim=2n-1`, `pck=n`); 1M in 0.65s |
| Skewed trees with `ulimit -s 1024`: 400K, 500K, 600K, 750K, 1M leaves | all complete; 1M in 0.57s |
| Invalid input filename | returns 1, all 3 outputs are 0-byte files |
| Invalid output filename (unwritable path) | returns 1 |
| Too few / too many argv | returns 1 |
| macOS `leaks` on 100K balanced, 500K skewed, and 8-block | 0 leaks, 0 errors on all three |

### Why the previous submission failed (for reference)

The old code (`/tmp/pa2_old/`) had a `MAX_LINES 4096` cap in `pa2.c` that silently truncated input, plus a buggy iterative parser that mishandled some tree shapes (50.pr scored 1/99 valid post-order lines). That's gone in this rewrite.

## Files in this folder

- `pa2.h` — header (Node, LeafArr, function decls). **Pre-existing, unchanged.**
- `pa2.c` — single source file with `main` + 5 functions declared in `pa2.h`. **New.**
- `CLAUDE.md` — project notes for Claude Code.
- `PA2.pdf` — assignment spec.
- `examples/` — `3.{pr,po,dim,pck}`, `8.{pr,po,dim,pck}` (reference), plus `100.pr`, `500.pr`, `1K.pr` (timing only).
- `SESSION.md` — this file.

## Design summary (so the next Claude doesn't have to re-derive it)

Three iterative passes over the tree (no recursion anywhere — required for the 50-pt bonus on deep skewed trees):

1. **`parse_input`** — iterative pre-order build. Stack of `(parent, next_slot ∈ {0=left,1=right})`. Each new node attaches to the top's next slot; if right just filled, pop. Leaves are also appended to a `LeafArr` in input order.
2. **`write_post_and_dim`** — iterative post-order using two stacks. While draining stack 2, computes each internal node's room dims from children (`H` ⇒ `(max(wL,wR), hL+hR)`, `V` ⇒ `(wL+wR, max(hL,hR))`) and writes both `o1` and `o2`.
3. **`assign_coords`** — iterative pre-order push from parent to children. `H`: left child gets `y += R.h`. `V`: right child gets `x += L.w`.
4. **`write_pack`** — iterates `LeafArr` (already in input order) and writes `o3`.
5. **`free_tree`** — iterative; pops a node, saves its children pointers, frees the node, pushes the children.

`main` opens the three output files first (`"w"` truncates → empty), then the input. Any failure returns `EXIT_FAILURE` and leaves outputs as empty files.

Output formats (verbatim, byte-exact — grader diffs):
- Leaf in o1, o2: `"%d(%d,%d)\n"`
- Internal in o1: `"H\n"` or `"V\n"`
- Internal in o2: `"%c(%d,%d)\n"` with `'H'` or `'V'`
- Leaf in o3: `"%d((%d,%d)(%d,%d))\n"` — label, (w,h), (x,y). **Two** `(%d,%d)` pairs.

## Run on ECN

```bash
# Build
gcc -O3 -std=c99 -Wall -Wshadow -Wvla -pedantic *.c -o pa2

# Sanity (both should print nothing under the diffs)
./pa2 examples/3.pr /tmp/3.po /tmp/3.dim /tmp/3.pck
diff /tmp/3.po  examples/3.po
diff /tmp/3.dim examples/3.dim
diff /tmp/3.pck examples/3.pck

./pa2 examples/8.pr /tmp/8.po /tmp/8.dim /tmp/8.pck
diff /tmp/8.po  examples/8.po
diff /tmp/8.dim examples/8.dim
diff /tmp/8.pck examples/8.pck

# Timing (these only have inputs, no reference outputs)
time ./pa2 examples/1K.pr /tmp/1K.po /tmp/1K.dim /tmp/1K.pck
```

## **Valgrind runs that need to happen on ECN**

```bash
# 1) Reference fixture
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 \
  ./pa2 examples/8.pr /tmp/v.po /tmp/v.dim /tmp/v.pck

# 2) Failure path (early exit) — catches any leak in error-handling code
valgrind --leak-check=full --error-exitcode=1 \
  ./pa2 /no/such/input /tmp/v.po /tmp/v.dim /tmp/v.pck
echo $?  # should be 1
```

Expected on the success run: `All heap blocks were freed -- no leaks are possible`, `ERROR SUMMARY: 0 errors from 0 contexts`, and `echo $?` returns 0.

```bash
# 3) Bonus / stack-safety run on a 1M-leaf skewed tree (bigger than any grader case)
cat > /tmp/gen_pa2.py <<'PY'
import sys
n = int(sys.argv[1])
out = []
for i in range(n - 1):
    out.append("V"); out.append(f"{i+1}(1,1)")
out.append(f"{n}(1,1)")
sys.stdout.write("\n".join(out) + "\n")
PY
python3 /tmp/gen_pa2.py 1000000 > /tmp/skew.pr

ulimit -s 1024     # forces stack overflow on a recursive impl
time ./pa2 /tmp/skew.pr /tmp/skew.po /tmp/skew.dim /tmp/skew.pck

valgrind --leak-check=full --error-exitcode=1 \
  ./pa2 /tmp/skew.pr /tmp/skew.po /tmp/skew.dim /tmp/skew.pck
```

If any of these print errors or leaks, that's the only thing left to fix. Locally on macOS the equivalent `leaks` checks all show 0.

## Submission

```bash
zip pa2.zip pa2.c pa2.h
```

(The zip must be flat — no folder inside. No `Makefile` is included; the bare `gcc *.c` line is what the grader runs.)

## Constraint checklist (from PA2.pdf)

- [x] Single iterative approach handles base + bonus (§4.2)
- [x] No recursion in any tree pass (parse, post-order, pre-order, free)
- [x] All `malloc` freed, all `FILE*` closed on every exit path (§4.1, 50% penalty if violated) — pending valgrind confirmation on ECN
- [x] `main` returns `EXIT_SUCCESS` only when argc=5 + tree builds + all 3 outputs produced; `EXIT_FAILURE` otherwise (§2)
- [x] Empty-file rule: outputs opened in `"w"` upfront so they're empty if a later step fails (§4.1)
- [x] Accepts arbitrary filenames from `argv` (§4.1)
- [x] Builds clean with `-O3 -std=c99 -Wall -Wshadow -Wvla -pedantic`, zero warnings (§2)
- [x] Output formats byte-exact: o1/o2 post-order, o3 input order, two `(%d,%d)` pairs in o3 (§§2.2–2.4)
- [x] No comments anywhere (spec doesn't require any, user requested none)
- [x] `pa2.h` left unchanged
