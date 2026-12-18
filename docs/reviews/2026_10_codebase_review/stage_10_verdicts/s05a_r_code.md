# Stage 10 check of stage_05a_r_code.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 10
Scripts and outputs: /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s05a_r_code/ (a1, a2, a3, b4, b6, c5, e1-e3, f; *.out)

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S05a-001 | P0 | CONFIRMED | P0 | Matrix read column by column; rows (1,2),(2,1),(1,5) give (2,1) for all three voters; flat row-major gives (1,2) for voter 2. |
| S05a-002 | P0 | CONFIRMED | P0 | NULL or numeric(0) in dist/loss config: exit 139 in all three cases run. |
| S05a-003 | P0 | CONFIRMED_SEVERITY_CHANGED | P1 | n_alts=30000 exits 139, n_alts=50 returns 50 values from stray memory, but needs an explicit wrong argument. |
| S05a-004 | P1 | CONFIRMED | P1 | Short weights and short positions are accepted silently (distance 3, 3 competitors from 2 numbers). |
| S05a-005 | P1 | CONFIRMED | P1 | Default dist_config gives n_dims 1 for 2D data, no error; n_dims=2L gives 2. |
| S05a-006 | P1 | CONFIRMED | P1 | Seeds 0, -1, NaN share one stream; Inf, 1e30, 2^64 share one; 1.5 equals 1; Python raises. |
| S05a-007 | P1 | CONFIRMED | P1 | uniform_choice(3e9) returns -1613413776; 2.7 truncates; NaN lower bound gives 0. |
| S05a-008 | P1 | CONFIRMED | P1 | R default loss is linear: distance_to_utility(2) is -2; Python gives -4.0. |
| S05a-009 | P1 | CONFIRMED | P1 | Differences are real (checked by reading and by the default-loss run); Stage 6 owns the inventory. |
| S05a-010 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Real, but only by hand-editing a list; segfault, filler rows and Inf/NaN reproduced. |

### S05a-001 [P0] profile_from_utility_matrix reads a matrix column by column
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/R/profile.R:127-132, r/src/profile.c:84-90
- **How I tried to refute it:** Built a 3x2 matrix with byrow=TRUE and no ties; expected result worked out by hand: (2,1),(1,2),(2,1). Compared with the same data passed as as.double(t(u)).
- **Independent check:** work/.../a1.R, a1.out. Matrix call: rankings (2 1),(2 1),(2 1). Flat transposed call: (2 1),(1 2),(2 1). The documented input type gives wrong results with no error, on ordinary input.
- **Differences from the report:** none
- **Duplicates and related:** S05b findings on the same glue; S02c/S03b mention the function only as a caller.
- **Note for the fix plan:** Transpose matrices and check dim().

### S05a-002 [P0] Zero-length value in a config constructor segfaults R
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/R/utils.R:36-59, :87-110; r/src/scs_r_helpers.h
- **How I tried to refute it:** Ran each case in its own R process with the quiet handler; checked whether a missing list element (NULL) can reach it, which it can.
- **Independent check:** a2.out: make_dist_config(order_p = NULL), make_loss_config(sensitivity = NULL) and numeric(0) all exit with code 139. Competition step config not run by me (same pattern, by reading).
- **Differences from the report:** none
- **Duplicates and related:** S05b-001 states the glue side of the same cause (this one is the R side).
- **Note for the fix plan:** Validate lengths in the constructors and in the glue.

### S05a-003 [P0] pairwise_ranking_from_matrix trusts n_alts
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P1
- **Where it is now:** r/R/social.R:62-74, r/src/social.c:44-65
- **How I tried to refute it:** Default n_alts = nrow(matrix) is correct, so ordinary calls are safe. Crash needs the user to pass a wrong n_alts, which is unusual input.
- **Independent check:** a3.R, a3.out: n_alts=50L returns 50 values built from memory past the 3x3 matrix; n_alts=2L returns "2 1"; n_alts=30000L exits 139.
- **Differences from the report:** the crash is real, but the rubric's "reachable input" is met only by an explicit bad argument; P1 fits better (same class as S05a-004).
- **Duplicates and related:** S05b-003 (same cause, lengths not checked).
- **Note for the fix plan:** Drop n_alts or check it against dim().

### S05a-004 [P1] No length checks between paired vectors
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/functions.R:45-49, r/R/winset.R, r/R/competition.R
- **How I tried to refute it:** Tried the reviewer's cases with correct signatures of my own.
- **Independent check:** b4.out, c5.out: calculate_distance with weights=1 returns 3 (should be 5 or an error); calculate_distance(c(0),c(3)) returns 3; competition_run with 2 position numbers and 3 strategies returns n_competitors 3. weighted_winset_2d with one weight returned a Winset. My weighted_majority_prefers_2d call returned FALSE without error. Garbage-read part is by reading.
- **Differences from the report:** none material
- **Duplicates and related:** S05b-003, S05b-004 (glue side).
- **Note for the fix plan:** One shared length helper.

### S05a-005 [P1] Competition defaults to one dimension
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/competition.R:269 and :314
- **How I tried to refute it:** Checked the docs and defaults; checked that the correct call exists.
- **Independent check:** c5.out: 2 competitors, 40 voter numbers, default config: n_dims 1, first-round positions -0.5, -0.5 (the second coordinates are read as a competitor). With n_dims=2L: n_dims 2. No error.
- **Differences from the report:** none (SIGFPE part not run, labelled plausible by the report).
- **Duplicates and related:** S05a-004 (shared cause: no length check).
- **Note for the fix plan:** Take n_dims explicitly.

### S05a-006 [P1] Seeds converted by an undefined cast
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/stream_manager.R:32-35, r/src/stream_manager.c:31
- **How I tried to refute it:** Compared against Python, which rejects the same seeds.
- **Independent check:** b6.out: seeds 0, -1, NaN all give 0.267357; Inf, 1e30, 2^64 give 0.447221; 1.5 equals 1; 2^53 equals 2^53+1. b6py.out: Python raises OverflowError or ValueError for -1, nan, inf, 2^64.
- **Differences from the report:** none
- **Duplicates and related:** S05b-006 (states the C cast cause); S05a-006 is the R-facing effect.
- **Note for the fix plan:** Validate seeds in R.

### S05a-007 [P1] uniform_choice, uniform_int, skip convert without check
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/stream_manager.R:78-133, r/src/stream_manager.c:117-158
- **How I tried to refute it:** Compared with Python.
- **Independent check:** b6.out: uniform_choice("s", 3e9) gives -1613413776 (Python gives 2681553520); uniform_choice(2.7) gives 0; uniform_int(NaN, 5) gives 5 (the report says 0 for a different draw; both ignore the NaN). skip(-1) not run.
- **Differences from the report:** the NaN example value differs per draw; the defect is the same.
- **Duplicates and related:** S05b-007.
- **Note for the fix plan:** Range-check integer arguments.

### S05a-008 [P1] Default loss differs between R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/utils.R:87-91 and python _types.py
- **How I tried to refute it:** Looked for an owner decision making this intended; none found among the cited items.
- **Independent check:** b6.out: R make_loss_config() is loss_type 0 (linear), threshold 0; distance_to_utility(2) = -2; level_set_1d(0.5,2,-1.5) = (-0.25, 1.25). b6py.out: Python -4.0 and (-0.112, 1.112).
- **Differences from the report:** none
- **Duplicates and related:** S05c, S05d, S06a/S06b mention the same default.
- **Note for the fix plan:** Owner picks one default.

### S05a-009 [P1] Argument names, order and return shapes differ
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** as listed in the report
- **How I tried to refute it:** Printed R signatures (c4.out: weighted_majority_prefers_2d takes points as vectors `a`, `b`; Python takes scalars, by the report) and checked the default-loss and n_alts differences above. The full inventory was not rechecked; Stage 6 owns it.
- **Independent check:** by reading args() output in c4.out and the other runs; not all 30-plus items rerun.
- **Differences from the report:** none found in the items I saw
- **Duplicates and related:** S06a (full inventory), S05d.
- **Note for the fix plan:** Handle through the Stage 6 inventory.

### S05a-010 [P1] level_set_to_polygon trusts a hand-edited list
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/R/functions.R:202-205, r/src/functions.c:168-196
- **How I tried to refute it:** A normal level_set_2d result is valid, so ordinary use is safe. The failures need the user to edit the list.
- **Independent check:** e3.R: ls$param0 <- numeric(0) exits 139. f.out: 6-row polygon returns rows 5 and 6 as (0,0); superellipse with exponent_p=-2 returns Inf and NaN. Unusual input, and the C API root cause is S03a-003.
- **Differences from the report:** none on facts; severity lower because the input is hand-built.
- **Duplicates and related:** S03a-003 (root cause), S05b.
- **Note for the fix plan:** Fix in the C API, then check types in R.
