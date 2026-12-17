# Stage 05a: R bindings, R code
Model / effort: Sonnet / high   Commit: 95f1860 (code unchanged since 2771655)   Files reviewed: 13 files, about 2,900 lines: `r/R/` `competition.R` (344), `functions.R` lines 1-431, `geometry.R` (261), `profile.R` (231), `scenarios.R` (102), `social.R` (229), `stream_manager.R` (135), `utils.R` (320), `voter_sampler.R` (100), `voting_rules.R` (392), `winset.R` (236), plus `r/DESCRIPTION` (26) and `r/NAMESPACE` (96).
Not read: nothing in the slice was skipped. I also read the matching `r/src/*.c` glue (slice 5b) wherever an R function's behaviour depends on it, and the Python function with the same job for every function listed in the R/Python table.

Scratch scripts and outputs are in `/private/tmp/claude-501/s/078774551274/scratchpad/stage5a/` (called `$S5A` below). Everything ran against the shared `$SCR/stage5` copies (R package 0.3.0 against `libscs_api` 0.2.0). Every script that could crash installed the quiet crash handler first. Existing tests (`testthat_baseline.txt`) pass; none of the findings below is covered by them.

## Summary
- **Counts:** 3 P0, 7 P1, 6 P2, 6 P3 (22 findings). All are confirmed by running R, except where a finding says "plausible".
- **Most important (S05a-001, P0):** `profile_from_utility_matrix()` documents matrix input, but `as.double(matrix)` flattens column by column and the C API reads row by row. A 3 voters by 2 alternatives matrix produces the wrong profile with no error. The existing test passes only because its data has ties. Python gives the right answer.
- **R crashes (S05a-002, S05a-003):** a zero-length value in any config constructor (`make_dist_config(order_p = NULL)`, `make_loss_config(sensitivity = NULL)`, `make_competition_step_config(fixed_step_size = NULL)`) segfaults R when the config is used. `pairwise_ranking_from_matrix(m, n_alts = 30000L)` also segfaults. The R layer checks no lengths, so a shorter vector is read past its end (S05a-004), and the default `dist_config` makes a 2D competition run silently one-dimensional (S05a-005).
- **R and Python give different answers for the same call:** seeds that Python rejects are silently turned into other seeds in R (S05a-006), `uniform_choice(n >= 2^31)` returns negative "indices" (S05a-007), the default loss function differs (`distance_to_utility(2)` is -2 in R and -4 in Python, S05a-008), and 30-plus argument names or positions differ (S05a-009).
- **What holds:** index shifts are correct in every function that returns or takes an index (R results minus 1 equal Python results, checked on a 139-value battery; seeded draws, profiles, winsets and a competition run all match Python). Q18 zero weights are rejected with a clear message by every shape function called from R. Enum integers in `utils.R` match `scs_api.h`. Double destroy of a handle is safe.
- **Known findings I did not repeat:** S03b-001 (typo stream name aborts R; confirmed once more in `$S5A/t06_abort.R`), S03c-002/-006 (non-finite step values), S03a-002 (unknown loss type becomes quadratic), S03b-003, S03h-001, S03c-009. Their R instances are listed under Tool leads.

## Contracts this layer provides
For later stages. "Verified" means run in `$S5A`.

**Index shifts (R is 1-based, C API 0-based).** Each index is shifted exactly once, on one side:

| Side | Functions |
|---|---|
| R code subtracts 1 (`-1L`) before the call | `Profile$get_ranking` (profile.R:55), `is_pareto_efficient`, `is_condorcet_consistent`, `is_majority_consistent` (social.R:116, 179, 205), `CompetitionTrace$round_positions`, `round_vote_shares`, `round_seat_shares`, `round_vote_totals`, `round_seat_totals` (competition.R:50, 71, 85, 99, 113). All of them range-check the 1-based value in R first. |
| C glue adds 1 (`++` or `+ 1`) to results | `Profile$get_ranking` and `$export`; `plurality_`, `borda_`, `antiplurality_`, `scoring_rule_`, `approval_` `*_all_winners*` and `*_one_winner`; `borda_ranking`; `rank_by_scores`; `pairwise_ranking_from_matrix`; `pareto_set`; `condorcet_winner_profile` (`NA_integer_` when none); `copeland_winner_2d`; `condorcet_winner_2d` (`NA_integer_`); `uncovered_set_2d`; `Winset$boundary()$path_starts` |
| No shift | `StreamManager$uniform_choice` returns a 0-based index (documented, and different from every other R index); `uniform_int` returns a value, not an index |

No function shifts twice or not at all. `$S5A/t18_battery.R` against `t18_battery.py` shows R minus 1 equals Python for all of them.

**Ownership.** Every handle class (`Profile`, `Winset`, `StreamManager`, `CompetitionTrace`, `CompetitionExperiment`) stores an external pointer with a C finalizer, plus an R6 `private$finalize()`. Both call a destroy that clears the pointer, so a second call is a no-op (verified). Use after destruction gives "handle is NULL or has already been destroyed", not a crash (verified through R6 `clone()`, S05a-011). Passing a non-pointer to `$new()` gives an R error (verified). No R object depends on another handle: a `Profile` or `Winset` does not need its `StreamManager` or its parent winset to stay alive.

**Errors.** `scs_check` turns a non-zero return into an R error with the C API text unchanged and without the R function name. R-level checks exist only for: unknown strings in the `make_*_config` switches, `k`, `tie_break` plus stream arguments, 1-based indices, and `make_voter_sampler`. Nothing checks the length, type or finiteness of numeric arguments (S05a-002, -004, -013, -014).

**Inputs.** Coordinates are flat vectors `[x0, y0, x1, y1, ...]`. The count of points is `floor(length / 2)` in the C glue, so an odd length silently drops the last number (S05a-014). Matrices are read column by column by `as.double()` and `as.integer()`; only `pairwise_ranking_from_matrix` and `pairwise_matrix_2d` transpose in C (S05a-001).

**Config lists.** `make_dist_config`, `make_loss_config` and the competition config constructors return plain lists whose element order and types are fixed by contract with `scs_r_helpers.h`. They check none of their values (S05a-002). A list edited by the user afterwards is trusted by the C glue (S05a-010).

**Randomness.** Same seed, same stream names and same call sequence give the same draws in R and Python (verified for uniform, normal, Bernoulli, integer, choice, voter sampler, the three profile generators, random tie-breaks, and competition Hunter streams). The R seed conversion is only valid for whole numbers from 0 to 2^53 (S05a-006).

## Findings

### S05a-001 [P0, confirmed] `profile_from_utility_matrix()` reads a matrix column by column
- **Where:** r/R/profile.R:111-112 (docs promise "Numeric matrix (n_voters x n_alts)"), :127-132 (`as.double(utilities)`); C glue r/src/profile.c:84-90 passes the vector straight to `scs_profile_from_utility_matrix`, which reads `utilities[v * n_alts + a]`.
- **What:** `as.double()` on an R matrix lists column 1 first. The C API wants row 1 first. Only a flat row-major vector works. Python flattens with `np.ravel()` (row order), so the same matrix works there.
- **Failure scenario:** `$S5A/t01b.R`. Utility matrix with rows (1,2), (2,1), (1,5): R gives rankings (2,1), (2,1), (2,1); the correct result is (2,1), (1,2), (2,1), which R gives only when the same data is passed as the flat vector `as.double(t(u))`. Python returns `[[1,0],[0,1],[1,0]]` (0-based, correct). The documented example in profile.R:122 gives the right answer only because voter 1's utilities (3,2,1) and voter 2's (2,1,3) produce the same ranking when misread (ties are broken by index); the test at r/tests/testthat/test_objects.R:119 uses that example.
- **Suggested fix:** Transpose a matrix before flattening (`as.double(t(utilities))` when `is.matrix()`), check `dim()` against `n_voters` and `n_alts`, and add a test with a 3 by 2 matrix without ties.
- **Also affects:** none in Python. Any R code or vignette that builds profiles from matrices.

### S05a-002 [P0, confirmed] A zero-length value in any config constructor segfaults R
- **Where:** r/R/utils.R:36-59 (`make_dist_config`: `order_p`, `weights`), :87-110 (`make_loss_config`: all four numbers), :124-147 (`make_competition_step_config`: all numbers), :161-180 (`make_competition_termination_config`); C side r/src/scs_r_helpers.h:44-53 and r/src/competition.c:57-84 (`REAL(...)[0]`).
- **What:** The constructors apply `as.double()` and nothing else. `as.double(NULL)` and `numeric(0)` are valid, give a zero-length vector, and the glue then reads element 0 of an empty vector.
- **Failure scenario:** `$S5A/t09_cfg.R` (each in its own process): `calculate_distance(c(0,0), c(3,4), make_dist_config(order_p = NULL))`, `distance_to_utility(1, make_loss_config(sensitivity = NULL))` and `distance_to_utility(1, make_loss_config(sensitivity = numeric(0)))` each end in `*** caught segfault *** address 0x1`. `$S5A/t11_comp.R step_null_run`: a competition run with `make_competition_step_config(fixed_step_size = NULL)` segfaults. A value read from a list that happens to be missing (`cfg$threshold`) gives `NULL` and reaches this. Python raises `TypeError` for the same inputs (`$S5A/t17_py_inputs.py`).
- **Suggested fix:** Check every numeric argument is a length-1 number (and finite where the C API needs it) in each constructor, with an end-user message naming the argument and the value. The glue should also check lengths (5b).
- **Also affects:** The same pattern in `build_dist_config` and the other glue builders is slice 5b's. Stage 2b out-of-slice note ("`make_dist_config` does not validate weights") is the weights half of this.

### S05a-003 [P0, confirmed] `pairwise_ranking_from_matrix()` trusts `n_alts`, reads past the matrix, and crashes
- **Where:** r/R/social.R:62-74 (`n_alts = nrow(matrix)`, passed as `as.integer(n_alts)`); r/src/social.c:44-65 reads `src[r + c * n_alts]` for `r, c < n_alts` without comparing with `length(mat)`.
- **What:** `n_alts` is an argument, and nothing compares it with the matrix. Python has no such argument and takes the size from the array shape.
- **Failure scenario:** `$S5A/t07_pw.R`. A 3 by 3 matrix with `n_alts = 50L` returns a 50-element ranking built from memory past the matrix, with no error (case `bign`). `n_alts = 30000L` ends in `*** caught segfault ***` (case `bign_huge`). `n_alts = 2L` silently uses a strided part of the matrix (case `smalln`). A vector instead of a matrix (`pairwise_ranking_from_matrix(c(0L,1L,-1L,0L))`) makes `nrow()` return `NULL` and fails with "cannot allocate memory block of size 16777216 Tb". Entries outside {-1, 0, 1} or `NA` are cast to the C enum without a check (cases `badvals`, `NAs`: both return a ranking).
- **Suggested fix:** Require a square numeric matrix, drop `n_alts` (or require it to equal `nrow` and `ncol`), and check that entries are -1, 0 or 1. Use end-user messages.
- **Also affects:** none in Python.

### S05a-004 [P1, confirmed] No R function compares a vector's length with the count it is paired with, so shorter vectors are read past their end
- **Where:** r/R/profile.R:127-132 (`utilities` against `n_voters * n_alts`); r/R/winset.R:183-198 and r/R/functions.R:370-379 (`weights` against the number of voters); r/R/competition.R:265-296 and :309-344 (positions and headings against `length(strategy_kinds)` and `n_dims`); r/R/functions.R:45-49 (`ideal` and `alt` against the number of weights).
- **What:** The glue takes counts from one argument and reads the other vectors at that count: `calculate_distance` uses `n_weights` as the dimension, `competition_run` uses `length(strategy_kinds)` and `n_weights`. Python checks each of these.
- **Failure scenario:**
  - `profile_from_utility_matrix(c(1,2,3), 2L, 3L)` returns a profile whose voter 2 is ranked from three numbers of heap memory (`$S5A/t02_len.R util_short_small`); with 1000 by 1000 it stops only because a read value was NaN. Python: "utilities has 3 elements but n_voters * n_alts = 6".
  - `weighted_winset_2d(c(0,0), v, c(1), 0.5)` with 3 voters runs and returns a winset; `weighted_majority_prefers_2d(..., weights = c(1))` returns `TRUE` (`$S5A/t16_winset.R w_short`, `wm_short`). With 1,000 voters and 2 weights the garbage weights hit a zero and the error names `weight[7]`, which the user never supplied.
  - `competition_run(c(0,0), rep("sticker", 3), voters, dist_config = make_dist_config(n_dims = 2L))` (positions needed: 6, given: 2) returns a trace with 3 competitors and 10 rounds, and with 5,000 competitors fails only on a NaN at index 9730 (`$S5A/t11_comp.R short_pos`, `short_pos_big`). A heading vector of length 1 for two Hunters runs (`short_heading`).
  - `calculate_distance(c(0,0), c(3,4), make_dist_config(weights = 1))` returns 3, silently dropping the second dimension, and `calculate_distance(c(0), c(3), make_dist_config())` reads a second coordinate that does not exist and returns 3 (`$S5A/t08_dist.R`). Python: "n_weights must equal n_dims".
- **Suggested fix:** One shared helper in `utils.R` that checks a numeric vector's length against its expected count and names both numbers in the error. Use it in every function above.
- **Also affects:** Python `weighted_winset_2d` and `weighted_majority_prefers_2d` have the same gap for `weights` (`$S5A/t17_py_inputs.py`: error mentions `weight[1] = 0.000000`, a garbage read). Slice 5d.

### S05a-005 [P1, confirmed] Competition runs default to one dimension and silently ignore 2D data
- **Where:** r/R/competition.R:269 and :314 (`dist_config = make_dist_config(n_dims = 1L)`); r/src/competition.c:134-156 (`n_dims = dc.n_weights`, `n_voters = length(voter_ideals) / n_weights`).
- **What:** In R the dimension of a competition run comes from the number of weights in `dist_config`, and the default has one weight. The docs (competition.R:251-255) describe positions as `n_competitors * n_dims` without saying that the default is 1D. Python reads the dimension from the array shape and stops with an error when the default config disagrees.
- **Failure scenario:** `$S5A/t11_comp.R default2d`: 2 competitors at (-0.5,-0.5) and (0.5,0.5), 20 voters in 2D as a flat vector of 40 numbers, default `dist_config`. R returns `n_dims = 1`, treats the voters as 40 voters on a line, takes only the first two position numbers, and ends with competitor 2 at -1.5. No error. With `dist_config = make_dist_config(n_dims = 2L)` the same call is correct. Python: "dist_cfg->n_weights must match n_dims for competition". A competition run with `make_dist_config(weights = numeric(0))` divides by zero in the glue; on this machine (arm64) it returns an error, on x86 an integer division by zero normally raises SIGFPE (plausible, not run).
- **Suggested fix:** Take `n_dims` as an explicit argument or infer it from a matrix, and error when `length(competitor_positions)` is not `n_competitors * n_dims` or when the config's weights disagree. Reject zero weights before the division.
- **Also affects:** R `competition_run_experiment`, same line.

### S05a-006 [P1, confirmed] R turns seeds that Python rejects into other seeds
- **Where:** r/R/stream_manager.R:32-35 (`as.double(master_seed)`), :58 (`reset_all`), :67-71 (`reset_stream`); r/R/competition.R:339 (`master_seed`); C glue r/src/stream_manager.c:31 and :72, :84 (`(uint64_t)asReal(...)`).
- **What:** A `double` converted to `uint64_t` is undefined when the value is negative, fractional-free but out of range, or NaN. On Apple clang arm64 it saturates. The result is a stream for a different seed, with no message. The docs promise exact values only up to 2^53.
- **Failure scenario:** `$S5A/t03_seeds.R`, first three draws of `uniform_real("s")`:
  - Seeds 0, -1, -2, `NaN`, `NA` and `numeric(0)` all give 0.267357, 0.358261, 0.457375 (the seed-0 stream).
  - Seeds `Inf`, 1e30 and 2^64 all give the stream of seed 2^64 - 1 (0.447221, ...).
  - 1.5 and 1.99 give the seed-1 stream; 2^53 and 2^53 + 1 give the same stream.
  - `"7"` and `TRUE` are accepted; `c(1, 2)` uses 1.
  - Python (`$S5A/t03_seeds.py`) raises `OverflowError` or `ValueError` for -1, NaN, Inf, 2^64 and 1e30, and keeps 2^53 + 1 distinct.
  - On x86-64 the conversion of a negative double is a different undefined result, so the "seed 0" answer would also differ across platforms (plausible, not run). This breaks the Q4 requirement that a recorded seed reproduces a study.
- **Suggested fix:** In R, require a finite whole number in [0, 2^53] and say so; for larger seeds accept a string and parse it. Make the same check in `reset_all`, `reset_stream`, `skip` and `master_seed`.
- **Also affects:** Python accepts floats (`int(master_seed)`), the lead for 5c.

### S05a-007 [P1, confirmed] `uniform_choice`, `uniform_int` and `skip` convert numbers without a check
- **Where:** r/R/stream_manager.R:78-83, :119-133; r/src/stream_manager.c:117-127 (`(int64_t)asReal`), :145-158 (`return ScalarInteger((int)out)`), :84 (`(uint64_t)asReal(n)`).
- **What:** `uniform_choice(n)` casts a result up to n - 1 to a 32-bit `int`, so for n above 2^31 the "index" wraps. `n = 2.7` is truncated to 2. `uniform_int` truncates the bounds (`NaN` becomes 0, 1e30 saturates). `skip(-1)` is converted to an unsigned count.
- **Failure scenario:** `$S5A/t03_seeds.R`: `uniform_choice("s", 3e9)` returned -1613413776, 1108405554, 1820541464; `uniform_choice("s", 2^40)` returned -601194515 and others (Python returns 2681553520 for 3e9). `uniform_choice("s", 2.7)` returns only 0 and 1. `uniform_int("s", 1.5, 3.5)` draws from 1..3. `uniform_int("s", NaN, 5)` returns 0. `skip("s", -1)` returned at once here (saturated to 0); on x86 the same conversion would normally give 2^64 - 1 skips, i.e. a hang (plausible, not run).
- **Suggested fix:** Check that every integer-like argument is a finite whole number in range; return a double when the result may exceed 2^31 - 1.
- **Also affects:** none in Python (it raises).

### S05a-008 [P1, confirmed] The default loss function differs between R and Python
- **Where:** r/R/utils.R:87-91 (`loss_type = "linear"`, `threshold = 0.0`); python/src/socialchoicelab/_types.py:98-102, :148-154 (`"quadratic"`, `threshold = 1.0`); every R function with `loss_config = make_loss_config()` against Python's `None` which becomes `LossConfig()` (`_functions.py:123`, `:154`, `:195`, ...).
- **What:** The same call without a loss argument uses a different loss in each language. The Python comment says its constructors "mirror R".
- **Failure scenario:** `$S5A/t05_loss_default.py` and `Rscript`: `distance_to_utility(2)` is -2 in R and -4.0 in Python; `level_set_1d(0.5, 2, -1.5)` returns (-0.25, 1.25) in R and (-0.112, 1.112) in Python (difference found in `t18_battery`). A script ported between languages changes results without any error. The `make_loss_config("threshold")` default threshold (0 against 1) also differs.
- **Suggested fix:** Choose one default and use it in both, with the same `threshold` default. See open question 1.
- **Also affects:** Python `LossConfig`, Stage 6.

### S05a-009 [P1, confirmed] Argument names, argument order, return shapes and key names differ from Python
- **Where:** see the R/Python table below; main sites: r/R/profile.R:184-188 and :219-223, r/R/stream_manager.R:99 and :109, r/R/competition.R:43-113, r/R/social.R:109, :172, :198, r/R/winset.R:146-236, r/R/functions.R:306-379, r/R/utils.R:36-39, r/R/voter_sampler.R:35-37.
- **What:** A script written for one language fails or silently does something else in the other:
  - `profile_uniform_spatial` and `profile_gaussian_spatial` take `(n_voters, n_alts, lo, hi, dist_config, stream_manager, stream_name)` in R and `(n_voters, n_alts, stream_manager, stream_name, lo, hi, dist_config)` in Python. A positional call puts a `StreamManager` into `lo`.
  - Keyword names differ: `sd` against `stddev` (`StreamManager$normal`, `make_voter_sampler`), `prob` against `probability`, `round` against `round_index`, `alt` against `alt_idx`, `n_samples` against `num_samples`, `weights` against `salience_weights`, `alts` against `alt_xy`, `voter_ideals` against `voter_ideals_xy`.
  - R takes a point as one vector (`a`, `b`, `status_quo`); Python takes scalars (`point_a_x`, `status_quo_x`, ...).
  - `core_2d` returns `list(found = FALSE, x = NA, y = NA)` when there is no core; Python returns `None` (`$S5A/t19_misc.py`). `Winset$boundary()` names its list `is_hole` in R and `path_is_hole` in Python. R `pairwise_ranking_from_matrix` has an `n_alts` argument (S05a-003); Python does not.
  - Stage 6 owns the full inventory; these are the ones found while comparing the 139 functions and methods in `$S5A/sigdiff.txt`.
- **Failure scenario:** `profile_uniform_spatial(10, 3, sm, "g")` in R sets `lo = sm` and fails with a type error. The same positional call is correct in Python. `sm.normal("s", sd = 2)` works in R and fails in Python (`TypeError`); `stddev = 2` does the opposite.
- **Suggested fix:** Pick one name and one order per parameter and apply it in both languages (the project rule is identical names and defaults).
- **Also affects:** Python, Stage 6.

### S05a-010 [P1, confirmed] `level_set_to_polygon()` trusts a hand-edited list and can crash or return filler vertices
- **Where:** r/R/functions.R:202-205; r/src/functions.c:159-196. Known: S03a-003 (C API does not validate a caller-supplied level set; its "Also affects" names R `level_set_to_polygon`).
- **What:** `level_set_2d()` returns a plain list that `level_set_to_polygon()` accepts back. The glue copies `nrows(vertices)` vertices into the C struct but stores at most 4, and reads each numeric element with `REAL(...)[0]`. What the binding adds to S03a-003 is that R users can edit the list, and that the three outcomes below are reachable.
- **Failure scenario:** `$S5A/t10_ls.R`:
  - A polygon level set whose `vertices` matrix has 6 rows returns 6 rows with `SCS_OK`: the first 4 are the originals, rows 5 and 6 are `(0, 0)`, not the supplied points (`poly6`).
  - `ls$param0 <- numeric(0)` segfaults (`param_len0`).
  - A superellipse with `exponent_p = -2` returns `Inf` and `NaN` vertices without an error; `exponent_p = 0` returns all zeros (`super_pneg`, `super_p0`).
  - A truncated list gives raw R text such as `REAL() can only be applied to a 'numeric', not a 'NULL'`.
- **Suggested fix:** Check class and types in R (or return a classed object and refuse other lists), require 4 vertices for a polygon, and require finite `exponent_p >= 1`. The C fix is S03a-003's.
- **Also affects:** Python's dict path (blocked by cffi for more than 4 vertices, `IndexError: index too large for cdata 'double[8]'`).

### S05a-011 [P2, confirmed] Handle objects have no release method, and R6's shallow `clone()` is still exposed
- **Where:** r/R/winset.R:22-118, r/R/profile.R:18-76, r/R/stream_manager.R:15-135, r/R/competition.R:7-247 (all `R6Class` without `cloneable = FALSE`).
- **What:** R6 adds a public `clone()` that copies the field `private$ptr` by reference. The classes define `clone_winset()` and `clone_profile()` for a real copy, and `StreamManager`, `CompetitionTrace`, `CompetitionExperiment` have no deep copy at all. Python names the real copy `clone()`, and also has `close()` and `with` support; R has no way to free a handle before garbage collection.
- **Failure scenario:** `$S5A/t04_r6.R clone_gc`: `ws2 <- ws$clone(); rm(ws); gc(); ws2$is_empty()` gives "Winset handle is NULL or has already been destroyed", because the first object's finalizer destroyed the shared handle. The same for `Profile` (`clone_profile`), and `StreamManager` (`clone_sm`). No crash. `names(Winset$public_methods)` lists both `clone` and `clone_winset`. In a long loop an R user can only wait for the collector.
- **Suggested fix:** Set `cloneable = FALSE` on all five classes, name the deep copies `clone()` as in Python, and add an explicit `close()`.
- **Also affects:** Python naming, Stage 6.

### S05a-012 [P2, confirmed] Stream-name checking depends on an allowlist that R does not record and that can be switched off by accident
- **Where:** r/R/stream_manager.R:32-42, :48-52 and the draw helpers in profile.R, voting_rules.R, social.R, voter_sampler.R; r/src/stream_manager.c:56-66.
- **What:** The R object keeps no list of the names it registered, so no R function can check a name before the C call (the abort in S03b-001 therefore cannot be avoided in R). Registration itself has three holes: with no names registered, every name works; an empty vector clears an existing allowlist; and `NA` is registered as the text "NA".
- **Failure scenario:** `$S5A/t21_docs.R`. `stream_manager(1)$uniform_real("zzz")` works (no allowlist). `s3 <- stream_manager(1, "a"); s3$register(character(0)); s3$uniform_real("anything")` works, so building the names programmatically from an empty vector removes the protection. `s4$register(c("a", NA)); s4$uniform_real("NA")` works. The docs say "Only registered names may be used with PRNG draw functions" (stream_manager.R:44-45) and "Register stream names before drawing from them" (:5), which is false in all three cases. The typo case (S03b-001) kills R: `$S5A/t06_abort.R`, exit 134.
- **Suggested fix:** Record registered names in a private field, check the name in R before every call that takes a stream name (profile generators, `draw_voters`, tie-breaks), reject `NA` and empty names, and make `register(character(0))` an error or an explicit "clear" method.
- **Also affects:** The same question for Python is lead 5d.

### S05a-013 [P2, confirmed] Whole-number arguments are truncated, wrapped to `NA`, or accepted from strings and logicals
- **Where:** r/R/utils.R:262-269 (`.resolve_k`), :231 and :236 (`as.integer(seat_count)`, `as.integer(max_rounds)`), :174 and :177 (`cycle_memory`, `no_improvement_window`), :171-176 (`as.logical(stop_on_convergence)`); r/R/winset.R, geometry.R, functions.R, profile.R (`as.integer(n_samples)`, `as.integer(grid_resolution)`, `as.integer(n_voters)`); r/R/utils.R:40-49, :92-101, :130-138, :205-229 (`switch` on the type string).
- **What:** `as.integer()` drops the fraction and turns values above 2^31 into `NA` with only a warning. `NA` then reaches C as -2147483648. `as.logical("no")` and `as.logical(NA)` are `NA`, which C treats as true. `switch()` with a number picks the n-th alternative.
- **Failure scenario:** `$S5A/t23_coerce.R`, `t09_cfg.R`, `t11_comp.R`:
  - `winset_2d(..., k = 2.9)` is the same as `k = 2`; `k = "2"` and `k = TRUE` are accepted as 2 and 1; `n_samples = 7.9` gives 7; `seat_count = 1.9` and `max_rounds = 2.7` run; `profile_impartial_culture(n_voters = 2.9)` makes 2 voters; `approval_scores_topk(k = 1.9)` uses 1.
  - `k = 1e10` fails with `not NA_integer_`, `n_samples = 3e9` with "num_samples must be >= 3 for smooth shapes", `n_voters = 3e9` with "got -2147483648". None shows the value the user typed.
  - `make_competition_termination_config(stop_on_convergence = NA)` stops the run after round 1 (`na_logical`); `"no"` gives `NA` too.
  - `make_dist_config(distance_type = 2)` returns 1L (manhattan), `distance_type = 0` returns `NULL` and fails later with `INTEGER() can only be applied to a 'integer', not a 'NULL'`; `make_loss_config(loss_type = 4)` returns 3L; `tie_break = 1` means `"random"` and `tie_break = 2` means `"smallest_index"`.
- **Suggested fix:** One helper for "whole number in range" (error with the entered value and the allowed range), one for logical flags (`isTRUE`/`isFALSE`, error on `NA`), and `match.arg()` or an `is.character()` check before each `switch`.
- **Also affects:** Python takes real integers, so it does not truncate; it rejects `k = -3` only in R (Python returns a winset, S03b-014).

### S05a-014 [P2, confirmed] Extra, odd-length and zero-length arguments are ignored or give raw R/C error text
- **Where:** r/R/winset.R:151-154, :189-193, :227-231 (`sq[1], sq[2]`), r/R/functions.R:309-312, :373-377 (`av[1], av[2]`), :50 `Winset$contains`, r/R/social.R:109-118, r/R/profile.R:47-57, r/R/competition.R:43-113 (`round`), r/R/voter_sampler.R:40-55, and every `as.character(stream_name)` (profile.R:158, :194, :229; voter_sampler.R:98; stream_manager.R:68-132).
- **What:** Vectors longer than expected use the first element; odd coordinate vectors lose the last number; `NULL` and `NA` fall through to C macros or base R conditions.
- **Failure scenario:** `$S5A/t16_winset.R`, `t02_len.R`, `t23_coerce.R`:
  - `winset_2d(c(0,0,99), v)` ignores the 99; `profile_build_spatial(c(0,0,1,1,5), ...)` makes 2 alternatives and drops the 5; `ws$contains(c(0.1,0.2), c(0.1,0.2))` tests only the first point; `winset_with_veto_2d(..., c(0.5,0.5,0.7))` ignores the 0.7.
  - `draw_voters(3L, s, sm, NULL)` fails with `CHAR() can only be applied to a 'CHARSXP', not a 'NULL'`; `make_voter_sampler("gaussian", sd = NULL)` with "missing value where TRUE/FALSE needed"; `Profile$get_ranking(NA)` and `is_pareto_efficient(prof, NA)` with the same text; `ws$contains(NA, 0)` with a message in C's `%f` format ("the point (nan, 0.000000)"); `is_pareto_efficient(1:3, 1L)` with "$ operator is invalid for atomic vectors".
  - These fail the end-user rule (what failed, what was entered, how to fix it).
- **Suggested fix:** Use the helper from S05a-004 and S05a-013, and call `.prof_ptr()` before `profile$dims()` in the three `is_*` functions.
- **Also affects:** none specific to Python.

### S05a-015 [P2, confirmed] The jitter documentation is wrong in R, and Python has none; jitter has narrower effect than any doc says
- **Where:** r/R/utils.R:120-121; python/src/socialchoicelab/_competition.py:76 (field without a description); include/socialchoicelab/competition/step_policy.h:41-48. Known: S02d-006 (wrong doc; "Python does not document jitter").
- **What:** R says jitter is "uniform noise magnitude added to each step". The code multiplies the step by `1 + U(-jitter, jitter)`, only for `kind = "fixed"`, only when a `StreamManager` was passed, and only for `jitter` in [0, 1]. Python has the same gap in a different form: no text at all.
- **Failure scenario:** `$S5A/t12_jitter.R` (aggregator, `fixed_step_size = 10`, `jitter = 0.5`): first moves with six seeds are 9.74, 7.53, 10.71, 14.15, 11.68, 12.00, within [5, 15] (multiplicative), where "added noise of magnitude 0.5" would stay within [9.5, 10.5]. Without a `StreamManager` the step is exactly 10; with `kind = "random_uniform"` and `jitter = 0.5` the step is exactly 10; `jitter = 2` is rejected with "jitter must be in [0, 1]".
- **Suggested fix:** Describe the multiplier, the `"fixed"`-only scope, the [0, 1] range and the need for a `StreamManager`, in both languages.
- **Also affects:** Python `CompetitionStepConfig`.

### S05a-016 [P2, confirmed] `k` is accepted by `pairwise_matrix_2d()` and has no effect
- **Where:** r/R/functions.R:326 (`@param k Majority threshold.`), :337-343; r/R/geometry.R (`k` arguments of `copeland_*`, which do use it).
- **What:** The C API validates `k` and then does not use it in the matrix (S03h-012; Stage 2b contract). The R doc presents it as a threshold.
- **Failure scenario:** `$S5A/t21_docs.R`: `identical(pairwise_matrix_2d(A, V), pairwise_matrix_2d(A, V, k = 7L))` is `TRUE` for 7 voters, while `majority_prefers_2d(c(0,0), c(1,1), V)` is `TRUE` and the same call with `k = 7L` is `FALSE`. A user passing `k = 5` to ask for a 5-of-7 matrix gets the simple-majority matrix.
- **Suggested fix:** Remove the argument or make the C API use it; until then say in the doc that `k` is ignored. Python has the same argument.
- **Also affects:** Python `pairwise_matrix_2d`.

### S05a-017 [P3, confirmed] R docs claim exact winset and core emptiness (Q5)
- **Where:** r/R/winset.R:40 (`Winset$is_empty`: "no policy beats the SQ"), :124-127 (`winset_2d`), r/R/geometry.R:117-118 and :123-125 (`core_2d`: "non-empty only when a Condorcet point exists", "`found` is `TRUE` if the core is non-empty"). Decision: Q5
- **What:** Emptiness comes from sampled polygons (Q5 shows false "empty" results near Plott symmetry). S03h-006 and S03b-015 say the R docs are a Stage 5 item.
- **Failure scenario:** Near-Plott voters (S03h-006: δ = 0.03, 64 samples) give `is_empty() == TRUE` and `core_2d()$found == TRUE`; the docs say the core is non-empty only if a Condorcet point exists.
- **Suggested fix:** Reword with the Q5 change; label boolean-operation emptiness approximate.
- **Also affects:** Python docstrings.

### S05a-018 [P3, confirmed] R `StreamManager` docs promise full reproducibility (Q4)
- **Where:** r/R/stream_manager.R:1-5 ("enabling full reproducibility"), :28-29 (seed "up to 2^53 are represented exactly"). Decision: Q4
- **What:** Q4 allows only the scoped promise (portable uniform, integer, Bernoulli, discrete and shuffle draws; last-bit differences for normal, gamma and beta). Q4's Implies list adds a link to a reproducibility page but does not list this sentence. The seed sentence is also wrong for values R converts without error (S05a-006).
- **Failure scenario:** A user reads "full reproducibility", records the seed, and gets last-bit differences on another platform.
- **Suggested fix:** Replace with the Q4 wording and the link; say seeds must be whole numbers up to 2^53.
- **Also affects:** Python `StreamManager` docs.

### S05a-019 [P3, confirmed] Heart is still named in an R doc (Q1, to be removed)
- **Where:** r/R/utils.R:17-19 ("uncovered-set and Heart boundaries") and `r/NAMESPACE:47` (`layer_yolk`, listed by Q14 Implies, Stage 7). Decision: Q1
- **What:** The text promises Heart boundaries that will not exist.
- **Failure scenario:** none beyond the stale text; listed once for removal.
- **Suggested fix:** Delete the words "and Heart boundaries".
- **Also affects:** none.

### S05a-020 [P3, confirmed] Other R doc claims that do not match behaviour
- **Where and what:**
  - r/R/stream_manager.R:74-76: `skip` "discards n values"; it discards raw engine outputs (after one `normal()` draw, `skip(1)` gives a different next value, `$S5A/t21_docs.R`; S03h-012).
  - r/R/functions.R:71, :76: `normalize_utility` "in [0, 1]"; `normalize_utility(-50, 1, make_loss_config("linear"))` returns -49 (S03h-012, Stage 3a contract).
  - r/R/voter_sampler.R:74-75: stream name "will be registered if not already present"; with an allowlist an unregistered name is an error (`$S5A/t14_voters.R`).
  - r/R/competition.R:117-129: "final" vote and seat shares are those of the last evaluated round, not of the final positions (S03c contract, S02d-008).
  - r/R/competition.R:142: the text `§` is written literally in a roxygen comment and prints as backslash-u-00a7 in the help page.
  - r/R/stream_manager.R:125-132: `uniform_choice` returns a 0-based index while every other index in R is 1-based (documented, but easy to misuse).
- **Failure scenario:** Each is a user reading the doc and expecting different results from the above.
- **Suggested fix:** Correct each line.
- **Also affects:** Python docstrings for the `skip` and `normalize_utility` claims.

### S05a-021 [P3, confirmed] `NAMESPACE` was edited by hand and does not match the roxygen tags
- **Where:** r/NAMESPACE:89 (`export(plot_utility_surface)` sits between `weighted_majority_prefers_2d` and `weighted_winset_2d`, which roxygen would sort); r/R/voter_sampler.R:9 (`@importFrom socialchoicelab draw_voters make_voter_sampler`, a package importing from itself); r/DESCRIPTION:5 (placeholder author name and `maintainer@socialchoicelab.example`).
- **What:** Re-running roxygen would reorder the export and add `importFrom(socialchoicelab, ...)` lines.
- **Failure scenario:** A regenerated `NAMESPACE` shows spurious diffs, and a self-import can trigger an R CMD check note.
- **Suggested fix:** Remove the stray tag and regenerate; set the real maintainer details before release.
- **Also affects:** none.

### S05a-022 [P3, confirmed] `load_scenario()` validates by file existence and gives an empty error for `NULL`
- **Where:** r/R/scenarios.R:71-80.
- **What:** The name is not checked against `list_scenarios()`. `paste0(name, ".json")` is passed to `system.file()` and `sprintf()` is given `name`.
- **Failure scenario:** `$S5A/t13_scen.R`: `load_scenario(NULL)` stops with an empty message (`sprintf` of `NULL` is `character(0)`). `load_scenario("../scenarios/laing_olmsted_bear")` and `load_scenario("LAING_OLMSTED_BEAR")` both load the scenario on macOS (a case-insensitive file system), and would fail on Linux. Python behaves the same for these two names (`$S5A/t13_scen.py`) and gives "Unknown scenario 'None'" for `None`. Scenario content from the two languages is identical for all 34 scenarios (`$S5A/t13_*`).
- **Suggested fix:** Check `name` is a length-1 string in `list_scenarios()`; fix the `NULL` case.
- **Also affects:** Python `scenarios.py`, slice 5c.

## R/Python differences

Columns are what I ran; "content" means same inputs gave the same numbers (`$S5A/t18_battery.R` against `t18_battery.py`, 139 values). The full signature comparison is `$S5A/sigdiff.txt`.

| Function | R | Python | Finding ID, or why it is not a defect |
|---|---|---|---|
| `make_loss_config`, all `loss_config` defaults | `"linear"`, threshold 0 | `"quadratic"`, threshold 1 | S05a-008 |
| `make_dist_config` | `(distance_type, weights, n_dims, order_p)` | `(distance_type, salience_weights, order_p)`; rejects `None` and empty weights at call time | S05a-009; crash on zero-length in R: S05a-002 |
| `make_voter_sampler` | `sd` | `stddev` | S05a-009 |
| `StreamManager$normal`, `$bernoulli` | `sd`, `prob` | `stddev`, `probability` | S05a-009 |
| `StreamManager` seeds, `reset_all`, `reset_stream`, `skip` | accepts negative, NaN, fractional, above 2^64 | raises `OverflowError` or `ValueError` | S05a-006 |
| `uniform_choice`, `uniform_int` | 32-bit wrap, truncation, `NaN` becomes 0 | exact or raises | S05a-007 |
| `StreamManager` close / context manager | none | `close()`, `with` | S05a-011 |
| `Winset$clone_winset`, `Profile$clone_profile` | deep copy under a different name; R6 `clone()` is shallow | `clone()` | S05a-011 |
| `profile_uniform_spatial`, `profile_gaussian_spatial` | `(n_voters, n_alts, lo/mean, hi/stddev, dist_config, stream_manager, stream_name)` | `(n_voters, n_alts, stream_manager, stream_name, lo/mean, hi/stddev, dist_config)` | S05a-009 |
| `profile_from_utility_matrix` | matrix read column-wise; no length check | row-wise; checks length | S05a-001, S05a-004 |
| `calculate_distance` | dimension from weights; no length check | dimension from `ideal_point`; checks | S05a-004 |
| `pairwise_ranking_from_matrix` | has `n_alts` (unchecked) | no `n_alts` | S05a-003 |
| `competition_run`, `competition_run_experiment` | flat vectors; dimension = number of weights; default 1 weight silently 1D | arrays; dimension from shape; default 1 weight errors on 2D | S05a-005 |
| `competition_run` strategy `"hunter_sticker"` | accepted by `competition_run`, rejected by `competition_run_experiment` | accepted by both (when dimensions are right) | Not a defect after Q8 removes it; listed because R is inconsistent today |
| `core_2d` when no core | `list(found = FALSE, x = NA, y = NA)` | `None` | S05a-009 |
| `Winset$boundary()` keys | `xy`, `path_starts` (1-based), `is_hole` | `xy`, `path_starts` (0-based), `path_is_hole` | S05a-009 (index base is language style) |
| `condorcet_winner_*` when none | `NA_integer_` | `None` | Not a defect (language style); content matches |
| `uncovered_set_boundary_2d` | `(voter_ideals, dist_config, grid_resolution, k)` | `(voter_ideals_xy, dist_config, k, grid_resolution)` | S05a-009 (Stage 1 lead) |
| `is_pareto_efficient`, `is_condorcet_consistent`, `is_majority_consistent` | keyword `alt`; range-checked in R | `alt_idx`; the two consistency functions are not checked (S02c-004, S03b-006) | S05a-009 for the name; range check is S02c-004 (known, slice 5d) |
| `majority_prefers_2d`, `weighted_majority_prefers_2d`, `winset_*` | points as vectors (`a`, `b`, `status_quo`) | scalars (`point_a_x`, `status_quo_x`, ...) | S05a-009 |
| `winset_2d`, `ic_polygon_2d`, `level_set_*` | `n_samples` | `num_samples` | S05a-009 |
| `weighted_winset_2d`, `weighted_majority_prefers_2d` weights shorter than voters | read past the end | read past the end | S05a-004 (same in both) |
| `winset_2d(k = -3)` | error "k must be ... positive integer" | returns a winset (S03b-014) | R is stricter; Python gap is S03a-012 |
| `CompetitionTrace$round_*` | `round` (1-based) | `round_index` (0-based) | S05a-009; index base is language style |
| `make_competition_step_config` jitter | doc wrong | no doc | S05a-015 |
| `load_scenario`, `list_scenarios` | same data and order; `NULL` gives empty message | same data; message names `None` | S05a-022 |
| `draw_voters`, seeded draws, three profile generators, random tie-breaks, competition runs, winsets, all geometry and voting rules | same numbers | same numbers | Content matches in the battery; no finding |

## Tool leads checked
- Index shifts split between R and C → no defect; per-function list under Contracts; verified by R minus 1 equals Python for every function in the battery.
- `make_dist_config` does not check weights → S05a-002 (zero-length segfault), S05a-004 (length against dimension), and `make_dist_config(weights = c(-1,1))`, `c(NA,1)` and `"a"` are rejected by the C API with a usable message (`$S5A/t08_dist.R`). Python's `make_dist_config` has the same missing weight check in the constructor but errors at call time.
- Jitter documentation wrong → S05a-015 (R wrong, Python absent). Same gap exists in Python as an absence of text.
- `level_set_to_polygon` passes a level set unchecked → S05a-010; known S03a-003.
- Step and termination values NaN or Inf → already known (S03c-002, S03c-006, S02d-010); R passes them unchecked (`$S5A/t11_comp.R nonfinite_step`, run finishes). The one R addition is `stop_on_convergence = NA` acting as true (S05a-013). I did not rerun the hang case.
- Numbers R truncates or turns into `NA` → S05a-006, -007, -013.
- `Winset$clone_winset` naming; finalizers and use after close → S05a-011; double destroy and destroyed-handle use verified safe (`$S5A/t04_r6.R`).
- Q3: R defaults are `"smallest_index"` everywhere, no `kRandom` default. The bias warning is on the Q3 Implies list; not repeated.
- Q4: seeded draws match Python; doc overclaim S05a-018; seed conversion S05a-006.
- Q6: R `weighted_winset_2d` default `threshold = 0.5` and the "meets or exceeds" doc (winset.R:163-165, :170) are in Q6's Implies; not repeated.
- Q7: `competition_run` accepts `stream_manager = NULL` (competition.R:271), in Q7's Implies; not repeated.
- Q8: `hunter_sticker` at competition.R:278, :281 is in Q8's Implies; not repeated. R accepts it in `competition_run` but not in `competition_run_experiment` (table).
- Q9: the one-thread-at-a-time warning is missing from all five R classes; in Q9's Implies; not repeated.
- Q10: `make_competition_engine_config` has no `bounds`; in Q10's Implies; not repeated.
- Q11: no load-time version check; R package 0.3.0 loads against library 0.2.0 without complaint (`scs_version()` returns 0.2.0); in Q11's Implies; not repeated.
- Q14: no Yolk or Heart binding in R (correct); Heart doc remnant S05a-019; `layer_yolk` is Stage 7.
- Q18: every shape function called from R rejects zero, negative or NaN weights with an end-user message; distance and Copeland accept zero (`$S5A/t22_q18.R`). Holds.
- S03b-001 (typo stream name aborts) → known; R reproduces it (exit 134) and cannot check first (S05a-012).
- S03b-003 duplicate alternatives in `uncovered_set_2d` → known; not tested in R.
- S03h-001 weighted majority at 0.5 → known (R default at functions.R:372).
- S03c-009 `retain_traces` → known; R doc at competition.R:305-306 matches the "keeps traces nobody can read" description.
- S03a-006 non-finite input to the 1D winset → belongs to `plots` and `winset_1d.c` (5b, Stage 7); no R function in this slice calls it.

## Open questions
1. Default loss (S05a-008): should the default be linear (R) or quadratic (Python), and should the default `threshold` be 0 or 1? I did not choose.
2. `StreamManager$uniform_choice` returns a 0-based index in R. Is that intended, or should R return 1-based like every other index?
3. Should the R `StreamManager` object record the registered stream names so that R can check a name before the call (S05a-012)? This would avoid S03b-001 in R; the cost is a field that must stay in sync with the C allowlist.
4. Should a numeric `k` or count with a fraction (2.9) be an error in R? Python cannot receive one for `k` (it takes integers).
5. `core_2d` with no core: should both languages return the same shape (a list with `found = FALSE`, or `None`/`NULL`)?
6. Should R drop the public `clone()` and take over Python's naming (`clone()` for the deep copy), and add `close()`?

## Out-of-slice notes
- r/src/scs_r_helpers.h:44-53 and r/src/competition.c:57-84 read `REAL(...)[0]` without a length check; the crash in S05a-002 originates there (5b). `build_competition_engine_config` also passes `asInteger()` of `NA` straight on.
- r/src/profile.c:84-90, r/src/winset.c:57-70, r/src/competition.c:134-156 compute counts from one argument and read others without a length check (5b, S05a-004).
- r/src/stream_manager.c:31, :72, :84, :117-127, :145-158: unchecked double-to-integer casts (5b, S05a-006, -007).
- r/src/competition.c:149-150: `XLENGTH(voter_ideals) / dc.n_weights` divides by zero when the weights vector is empty (5b; no signal on arm64).
- `r/tests/testthat/test_objects.R:119-125` tests `profile_from_utility_matrix` with data that has ties (Stage 6 should add a 3 by 2 matrix without ties). No test covers zero-length config values or `pairwise_ranking_from_matrix(n_alts = ...)`.
- R `plot_utility_surface` (functions.R:432 onward), the canvas files, and `palette.R` are Stage 7; not read.
- Python: `StreamManager.__del__` raises `AttributeError: 'StreamManager' object has no attribute '_destroyed'` when the constructor fails (seen in `$S5A/t03_seeds.py` output for `None`); `weighted_winset_2d` has no length check on weights (S05a-004); `make_voter_sampler` has no `sd` keyword. Slices 5c and 5d.
