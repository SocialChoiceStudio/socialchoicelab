# Stage 05b: R C glue
Model / effort: Sonnet 5.5 / high   Commit: 95f1860   Files reviewed: 14 files, 3,031 lines, read in full: `r/src/` `competition.c` (763), `functions.c` (385), `geometry.c` (211), `init.c` (290), `profile.c` (237), `social.c` (148), `stream_manager.c` (159), `voronoi.c` (81), `voting_rules.c` (283), `winset.c` (311), `winset_1d.c` (43), `scs_r_helpers.h` (80), `Makevars` (27), `Makevars.win` (13). To judge what the R wrappers check before a `.Call`, I also read the `.Call` call sites in `r/R/` (`utils.R`, `functions.R`, `geometry.R`, `profile.R`, `stream_manager.R`, `competition.R`, `winset.R`, `voter_sampler.R`, parts of `social.R`, `competition_canvas.R`). The Python counterparts were run, not reviewed line by line (slices 5c and 5d own them).
Not read: nothing in the slice was skipped.

Scratch files are in `/private/tmp/claude-501/s/078774551274/scratchpad/stage5b/`. `repro.sh` lists the one-line demonstrations (each ran in its own process with the quiet crash handler); the longer scripts are `t21_seeds.R`, `t26_lsp.R`, `t30_comp_na.R`, `t36_misc.R`, `gct.R`, `gct2.R`, `leak_err.R`, `initcheck.py`, `py1.py` and `div0.c`. I installed my own copy of the package (built with `-g -O1`) in `stage5b/rlib5b` and left the shared `$SCR/stage5` copies untouched. R is 4.5.2 on macOS arm64, and `libscs_api` is the Release build from `$SCR/stage5/lib`.

## Summary
- Counts: 4 P0, 3 P1, 4 P2, 7 P3 (18 findings). Every P0 and P1 is confirmed by running code, except the x86-64 half of S05b-002, which I reproduced in a small C program rather than inside R.
- The most important point: the glue trusts the R layer completely, and the R layer checks almost nothing. The glue reads `REAL(x)[0]` from list elements that can be empty, divides by a weights length that can be zero, and hands raw vector pointers to the C API whose lengths come from other arguments. `make_loss_config(threshold = NULL)` followed by `distance_to_utility(1, lc)` kills R with a segfault (S05b-001). `calculate_distance(c(0, 0), c(3, 4), make_dist_config(weights = c(1, 1, 1)))` silently returns 5 after reading past the end of both vectors (S05b-003). `competition_run(..., competitor_headings = numeric(0))` segfaults (S05b-004).
- Seeds and 64-bit numbers are converted with a C cast from double (`(uint64_t)asReal(...)`), which is undefined behaviour for negative, NaN, infinite and huge values. On this machine seeds -1, -5, NaN, NA and -Inf all give the same stream as seed 0, and Inf, 2^64 and 1e30 all give the same stream. Python raises an error for all of them (S05b-006). `uniform_choice(3e9)` returns negative numbers in R (S05b-007).
- What holds: the `init.c` table is consistent (113 routines defined, declared, registered and used, with matching argument counts). `PROTECT` and `UNPROTECT` are balanced, and all 113 routines produced identical results under `gctorture(TRUE)`. Every handle is wrapped before any later error can occur, so the glue itself leaks nothing on error paths. The leak run found only the already-known C API leaks (S03a-001, S03b-007). Each index is shifted exactly once. Q18 (zero weights) holds through R.
- Output of the C API is handled correctly in every place I checked (return code checked before output is read, size-query then fill, copies made before the owner is freed). The defects are all on the input side.

## Contracts this layer provides
For Stage 6 and for later fix work. "Verified" means run in this stage.

**Registration (`init.c`)**
- 113 routines are defined in `r/src/*.c`, declared with `extern` in `init.c`, registered in `call_methods` and called from `r/R/` through `.Call("r_scs_...", ..., PACKAGE = "socialchoicelab")`. Names and argument counts match in all four places (verified by `initcheck.py`, which parses the C files and the R files). No registered routine is unused and no `.Call` names an unregistered routine. `R_useDynamicSymbols(dll, FALSE)` is set. There is no header shared by `init.c` and the `.c` files, so a signature change is not caught by the compiler (S05b-017).

**Arguments**
- The glue does no argument validation of its own, with three exceptions: `voronoi.c` and `winset_1d.c` check the type and size of their arguments, and every handle argument is checked for NULL by `get_extptr`. Everything else is passed to the C API as is. Lengths that the C API infers from another argument (positions from a count, weights from a voter count, `ideal` from `n_weights`) are never compared with the real length of the R vector (S05b-003, S05b-004).
- Config lists (`make_dist_config`, `make_loss_config`, the three competition configs) are read by position. Element type and length are not checked (S05b-001).
- Numbers: `asInteger` truncates toward zero and turns NA, NaN and out-of-range doubles into `INT_MIN` (R's `NA_integer_`) without telling the caller. `asLogical` turns NA into `INT_MIN`, which C treats as true. `asReal` turns NA into NaN. Casts from double to `uint64_t` and `int64_t` are undefined for out-of-range values (S05b-006, S05b-008).

**Return values**
- Return codes are checked with `scs_check` before any output is read. Output buffers are either `R_alloc` memory (freed by R when the `.Call` ends, also on error) or `PROTECT`ed R vectors.
- Indices: the glue adds 1 to every index it returns (`+1` or `++`), and the R wrapper subtracts 1 from every index it sends (`- 1L`). Verified per function below; none shifts twice or not at all. Two intentional 0-based outputs: `r_scs_uniform_choice` (documented 0-based in `stream_manager.R`) and `competitor_idx` in the Voronoi result (0-based for the JavaScript widget).
- "Not found" values: `condorcet_winner_2d` and `condorcet_winner_profile` return `NA_integer_`; `core_2d` returns `NA` for `x` and `y`; `winset_bbox_2d` returns `NULL`; `winset_interval_1d` returns `c(NaN, NaN)` for an empty winset (and also for some bad inputs, S05b-009).
- Matrices are returned column-major with the transposition done in the glue (`pairwise_matrix_2d`, `export_rankings`, polygon matrices).

**Index shifts, per function**

| Side | Functions |
|---|---|
| C adds 1 to the output | `copeland_winner_2d`, `condorcet_winner_2d`, `uncovered_set_2d`, `profile_get_ranking`, `profile_export_rankings`, `plurality/borda/antiplurality/scoring_rule_one_winner`, the six `*_all_winners`, `borda_ranking`, `rank_by_scores`, `pairwise_ranking_from_matrix`, `pareto_set`, `condorcet_winner_profile`, `winset_boundary_2d` (`path_starts`) |
| R subtracts 1 from the input | `Profile$get_ranking` (voter), `is_pareto_efficient`, `is_condorcet_consistent`, `is_majority_consistent` (alt), `CompetitionTrace$round_*` (round) |
| No shift (by design) | `uniform_choice` (0-based), Voronoi `competitor_idx` (0-based), scores and counts |

**Ownership**
- Every factory returns an external pointer with a C finalizer (`R_RegisterCFinalizerEx`, `onexit = FALSE`). The finalizer calls the C API destroy function and clears the pointer, so a second call is a no-op. `get_extptr` returns NULL for a cleared pointer, and every routine that takes a handle then raises "Handle is NULL or has already been destroyed". Use after destroy is a clear error, not a crash (verified for StreamManager and Winset).
- The only glue code that holds C memory across a possible `Rf_error` is `voronoi.c` (the heap struct); it frees it on the C API error path but not if an R allocation fails (S05b-015).
- Handles are not shared across threads and the glue has no mutable static state (only `static const` tables). Q9 is met at this layer.

**Errors**
- The C API message is passed to R unchanged with `Rf_error("%s", msg)`. No prefix is added. It is cut at 511 bytes by the 512-byte buffer. `winset_1d.c` is the exception: it adds a "scs_winset_interval_1d:" prefix (S05b-016). An empty message becomes "(no error message from C API)".
- Errors raised by R itself on a wrongly typed list element read like "REAL() can only be applied to a 'numeric', not a 'integer'". They are not end-user messages.

## Findings

### S05b-001 [P0, confirmed] Config builders read element 0 of list elements without checking length or type; an empty element crashes R
- **Where:** r/src/scs_r_helpers.h:47, :49–51 (`build_dist_config`), :67–71 (`build_loss_config`); r/src/competition.c:54–59, :67, :70, :73, :80, :83–85 (`build_competition_*_config`)
- **What:** Each builder reads `REAL(VECTOR_ELT(cfg, i))[0]` or `INTEGER(...)[0]` from a position in the list. The R constructors (`make_dist_config`, `make_loss_config`, `make_competition_step_config`, `make_competition_termination_config`) only wrap their arguments in `as.double()` and `as.integer()`, which keep a length of 0 (`as.double(NULL)` is `numeric(0)`). R returns the address 1 for the data of an empty vector, so the read faults. A list that has an element removed (`dc$n_weights <- NULL`) shifts every later element; the builder then reads past the end of the list and gets a garbage object.
- **Failure scenario:** `repro.sh` S05b-001a to -001d, each its own process, each exit 139 with a segfault at "address 0x1":
  - `lc <- make_loss_config(sensitivity = numeric(0)); distance_to_utility(1, lc)`
  - `lc <- make_loss_config(threshold = NULL); distance_to_utility(1, lc)` (a plausible mistake: passing `NULL` for "not set")
  - `dc <- make_dist_config(order_p = numeric(0)); calculate_distance(c(0,0), c(1,1), dc)`
  - `level_set_to_polygon(list("circle", numeric(0), 0, 1, 1, 2, NULL), 8L)`
  The list-shift case gave an R error ("REAL() can only be applied to a 'numeric', not a 'symbol'") on one run and an exit 139 on another, depending on what the heap held. The same builders are used by 30 of the 113 routines.
- **Suggested fix:** Check every element in the glue: `TYPEOF`, `XLENGTH == 1` and, for doubles, `R_finite` or a clear error. Do it once in a helper that all builders call, and give the R constructors the same checks so the user sees an end-user message.
- **Also affects:** Every routine that takes `dist_cfg`, `loss_cfg`, `engine_cfg` or a sampler config. Python is not affected in the same way (cffi struct fields), but Python's `LossConfig(sensitivity=None)` is accepted at construction (5c to check what happens at call time).

### S05b-002 [P0, confirmed (logic; reproduced on x86-64 in C, not in R)] `competition_run` divides by the number of weights, which can be zero
- **Where:** r/src/competition.c:146 and :480 (`const int n_voters = (int)(XLENGTH(voter_ideals) / dc.n_weights);`)
- **What:** `dc.n_weights` is the length of the weights vector from `make_dist_config`, and nothing stops it being 0 (`weights = numeric(0)`, or `n_dims = 0L`). The division is an integer division by zero.
- **Failure scenario:** On this machine (arm64) the division returns 0, so `competition_run(c(0.1, 0.9), c("sticker", "sticker"), runif(20), dist_config = make_dist_config(weights = numeric(0)))` ends with the clean C API error "n_competitors, n_voters, and n_dims must all be >= 1" (`repro.sh` S05b-002). On x86-64 the same division raises SIGFPE: `div0.c`, compiled for x86_64 and run under Rosetta, exits with 136, and on arm64 it exits with 0. R on Intel macOS, Linux x86-64 and Windows therefore dies. `competition_run_experiment` has the same line.
- **Suggested fix:** Check `dc.n_weights >= 1` and that `XLENGTH(voter_ideals)` is a multiple of `n_weights` before dividing, and raise an end-user error.
- **Also affects:** Not Python (it passes `n_dims` explicitly).

### S05b-003 [P0, confirmed] Lengths that the C API infers from another argument are never checked, so short vectors are read past the end
- **Where:** r/src/functions.c:41 (`calculate_distance`: `ideal` and `alt` read as `dc.n_weights` doubles); :379–382 (`weighted_majority_prefers_2d`: `weights` read as `n_voters` doubles); r/src/winset.c:55–57 (`weighted_winset_2d`: `weights` read as `n_voters` doubles); r/src/profile.c:83–85 (`profile_from_utility_matrix`: `utilities` read as `n_voters * n_alts` doubles); r/src/social.c:49–55 (`pairwise_ranking_from_matrix`: `INTEGER(mat)` read as `n_alts * n_alts`). The R wrappers (`functions.R`, `winset.R`, `profile.R`, `social.R`) do not compare lengths either.
- **What:** The C API takes one count and several pointers. The glue takes the count from one R argument and the pointers from others, and never checks that the vectors are long enough. The C API cannot check it either, because it only receives pointers.
- **Failure scenario:** All run in R 4.5.2 (`repro.sh` S05b-003a to -003e):
  - `calculate_distance(0, 3)` with the default 2D config returns 3 with no error (the second coordinate of each point is read from the memory after the vector). The same call with `make_dist_config(weights = c(1,1,1))` and 2-element points returns 5.
  - `weighted_majority_prefers_2d(c(0,0), c(1,0), c(0,0, 1,0, 5,0), weights = c(1))` returns TRUE, and with the correct `weights = c(1,1,1)` it returns FALSE.
  - With 2,000,000 voters and `weights = c(1)`, the C API scans past the vector until it meets a non-finite value and reports "weights: non-finite value at index 79504". That is a read of about 636 KB beyond a one-element vector. A different heap layout could crash instead.
  - `profile_from_utility_matrix(c(3,2,1,1,2), 2L, 3L)` builds a profile from 5 values where it needs 6, without any error.
  - `pairwise_ranking_from_matrix` accepted a 2 by 3 integer matrix and returned a ranking.
- **Suggested fix:** Compare `XLENGTH` with the required length in the glue (or in one shared check function) for every pointer that has an implied length, and raise an end-user error naming both lengths. The Python wrappers have the same gap (`calculate_distance([0.0], [3.0])` returned 3.0 in Python; 5c).
- **Also affects:** Python `_functions.py` (5c, 5d): confirmed for `calculate_distance`.

### S05b-004 [P0, confirmed] `competition_run` reads competitor positions and headings of unchecked length, and crashes on empty headings
- **Where:** r/src/competition.c:145–154 (`r_scs_competition_run`), :479–488 (`r_scs_competition_run_experiment`); r/R/competition.R `competition_run` and `competition_run_experiment` (no length checks)
- **What:** `n_competitors` comes from `length(strategy_kinds)` and `n_dims` from the number of weights. `competitor_positions` must then have `n_competitors * n_dims` doubles and `competitor_headings` (if not NULL) `n_competitors`, but neither is compared with the real length. `competitor_headings = numeric(0)` is not NULL, so the glue passes the address of an empty vector (address 1) to the C API.
- **Failure scenario:** `repro.sh` S05b-004a: `competition_run(c(0.1), c("sticker","sticker","sticker"), c(0.2,0.5,0.8), dist_config = make_dist_config(n_dims = 1L), stream_manager = sm)` returns a trace; the starting positions of competitors 2 and 3 are 2.4e-314 and 2.7e-314, which are bytes from the neighbouring heap objects. No error. S05b-004b: two Hunters with `competitor_headings = numeric(0)` exit with 139. `competition_run(..., voter_ideals = c(0.2, 0.5, 0.8, 0.3), dist_config = make_dist_config(n_dims = 2L))` silently drops nothing and reads 2 doubles beyond `competitor_positions`. A trace built from garbage starting positions would look like a valid result.
- **Suggested fix:** Check `XLENGTH(competitor_positions) == n_competitors * n_dims`, `XLENGTH(competitor_headings) == n_competitors` (or NULL), and `XLENGTH(voter_ideals) % n_dims == 0` in the glue, with end-user messages. Also validate in `competition.R`.
- **Also affects:** Python `competition_run` (5d to check; the cffi call takes lists).

### S05b-005 [P1, confirmed] `level_set_to_polygon` passes a hand-built level set to the C API unchecked, and reads past short vertex data
- **Where:** r/src/functions.c:168–218 (esp. :171–191); contract S03a-003
- **What:** The list from `level_set_2d` can be edited or built by hand, and `level_set_to_polygon(level_set, n_samples)` is an exported function. The glue copies `nrows(vmat)` into `ls.n_vertices` without limiting it to 4 and without checking that `vmat` is a matrix of doubles with 2 columns. For a plain vector, `nrows()` returns its length, and the glue then reads `src[nv + i]` beyond the end. `exponent_p` is copied without a check. S03a-003 reported the C API side; this is the R path that reaches it.
- **Failure scenario:** `t26_lsp.R`, in R 4.5.2:
  - A 6-row vertex matrix returns a 6-row polygon in which rows 5 and 6 are (0, 0), invented by the glue's `memset`, with no error.
  - `ls$vertices <- c(1,2,3,4)` (a vector) returns 4 rows whose y values are 3.4e-312, 2.7e-314 and similar: bytes read after the vector.
  - A superellipse with `exponent_p = -2` returns vertices `Inf`, `1.6e16`, `NaN`; `exponent_p = 0` returns four vertices at (0, 0). Both return without error.
  - `level_set_to_polygon(list("circle", 0, 0, 1, 1, 2), 8L)` succeeds although the list has 6 of the 7 elements (the glue reads element 7 past the end of the list).
- **Suggested fix:** In the glue, check that the argument is a list of length 7 with the expected element types, `n_vertices == 4` for a polygon, a finite `exponent_p >= 1` for a superellipse, and a numeric matrix with 2 columns. Prefer that `level_set_to_polygon` accepts only the object `level_set_2d` returned (a class tag), and add the C API check from S03a-003.
- **Also affects:** Python's dict path of `level_set_to_polygon` (5c).

### S05b-006 [P1, confirmed] Seeds and 64-bit numbers are converted with an undefined C cast, so bad seeds are silently turned into other seeds; Python rejects them
- **Where:** r/src/stream_manager.c:31 (`stream_manager_create`), :65 (`reset_all`), :76 (`reset_stream`), :88 (`skip`), :140 (`uniform_int`), :154 (`uniform_choice`); r/src/competition.c:488 (`master_seed`). Decision: Q4
- **What:** `(uint64_t)asReal(x)` and `(int64_t)asReal(x)` are undefined in C when the double is negative, NaN, infinite, or outside the range of the integer type. The R wrappers (`stream_manager.R`) pass the argument through `as.double()` and nothing else. A fractional value is silently truncated.
- **Failure scenario:** `t21_seeds.R` (first draw of `uniform_real("s")` after `StreamManager$new(seed)`), compared with Python's `StreamManager(seed)` in `py1.py`:

  | seed | R | Python |
  |---|---|---|
  | 0 | 0.2673574787 | 0.2673574787 |
  | -1, -5, -Inf, NaN, NA | 0.2673574787 (same as 0) | OverflowError or ValueError |
  | 1.5 | 0.8535213525 (same as 1) | 0.8535213525 (same as 1) |
  | Inf, 2^64, 1e30 | 0.4472205086 (all three identical) | OverflowError |
  | 2^63 | 0.3883404638 | 0.3883404638 |

  The same applies to `skip("s", -1)` and `skip("s", NaN)` (silent no-ops in R, errors in Python), `uniform_int("i", NaN, 5)` (returns a number in 0..5), and `uniform_int("i", 2^70, 2^71)` (returns 9.22e18 without error; Python raises OverflowError). These results are the behaviour of arm64 clang; the C standard allows anything, and on x86-64 the conversion of a negative double to `uint64_t` follows different hardware rules, so the same seed can give a different stream on another platform. That conflicts with Q4 (same seed, same draws on every platform).
- **Suggested fix:** Validate in the glue (or in the R methods): finite, whole-number, within `[0, 2^53]` for seeds (the documented exact range) and within `int64_t` for `uniform_int`, with an end-user message that states the value entered.
- **Also affects:** R/Python parity: Python raises an error for negative, NaN, infinite and over-range values but also truncates fractional seeds.

### S05b-007 [P1, confirmed] `uniform_choice` returns an `int` and wraps to negative numbers for n above 2^31
- **Where:** r/src/stream_manager.c:147–158 (`return ScalarInteger((int)out);`); r/R/stream_manager.R `uniform_choice` (documents "Integer scalar (0-based index)")
- **What:** `scs_uniform_choice` returns an `int64_t` in `[0, n)`. The glue narrows it to `int`. For `n` above 2^31 - 1 the value can exceed that range and becomes negative (or wraps), with no warning. The comment at line 157 says "the R wrapper translates to 1-based as needed", but the wrapper does not translate, and the result is documented as 0-based.
- **Failure scenario:** `repro.sh` S05b-007: 3,000 draws of `sm$uniform_choice("c", 3e9)` gave the range -2,146,653,155 to 2,147,427,156, and `any(x < 0)` is TRUE. In Python the same call returns values up to 2,985,887,034. Inputs that large are unusual (a choice among 3 billion items), so the reach is narrow, but the result is simply wrong.
- **Suggested fix:** Return a double (as `uniform_int` does) when `n` exceeds `INT_MAX`, or reject such `n` with an end-user error. Correct the comment.
- **Also affects:** none beyond R.

### S05b-008 [P2, confirmed] NA and non-whole numbers become `INT_MIN`, true, or a truncated value without notice
- **Where:** r/src/competition.c:66, :68, :71, :489 (`asLogical`), :69, :72, :79, :86 (`asInteger`); r/src/profile.c:18–19, :84, :96, :111; r/src/geometry.c:143 (`grid_res`); r/src/winset.c:44, :57, :71 and all other `asInteger` uses
- **What:** `asLogical(NA)` returns `NA_LOGICAL`, which equals `INT_MIN`. The value is stored in an `int` field of the C struct, where the C API treats any non-zero value as true. `asInteger(NA)` is `INT_MIN`, `asInteger(2.9)` is 2, and `asInteger(3e9)` is `INT_MIN` with an R warning. The glue passes all of these on.
- **Failure scenario:** `t30_comp_na.R`: `make_competition_termination_config(stop_on_convergence = NA)`, `= NULL` and `= "x"` all give a run that stops at round 1 as "converged", the same as `TRUE` (with `FALSE` it runs 20 rounds). `max_rounds = NA` reports "max_rounds must be non-negative" without saying that the input was `NA`. `max_rounds = 2.9` runs 2 rounds. In `t36_misc.R`: `winset_2d(..., n_samples = NA)` reports "num_samples must be >= 4 (got -2147483648)", `approval_scores_topk(prof, NA)` reports "(got k=-2147483648, ...)". `uncovered_set_boundary_2d(grid_resolution = NA)`, `= 2L` and `= -7L` all return the same 4-row polygon, because the C API clamps the resolution to 2 (S03b-011) and the glue turns NA into a negative number. `profile_from_utility_matrix(..., n_voters = 2.9, ...)` builds a profile with 2 voters.
- **Suggested fix:** Check `NA` and whole-number-ness in the glue (`R_finite`, `x == floor(x)`, `x` within `int` range) for every integer and logical argument, with a message that states the value entered. Treat NA as an error for logical flags.
- **Also affects:** R wrappers in `r/R/` (5a): they coerce with `as.integer()` before the call, which hides the same problem one layer earlier. Python is not affected for logicals (it uses `bool`).

### S05b-009 [P2, confirmed] `r_scs_winset_interval_1d` does not check finiteness, and a NaN or NA voter changes or erases the result
- **Where:** r/src/winset_1d.c:20–43; contract S03a-006 ("Stage 5 to confirm")
- **What:** The glue checks type, length and `n >= 1` and nothing else. The C API does not check finiteness (S03a-006), and the return value `c(NaN, NaN)` is also the documented "empty winset" marker. The glue's doc comment states that marker without mentioning that bad input produces it too.
- **Failure scenario:** `repro.sh` S05b-012 (`f(voters, seat)`): `f(c(0,2,3), 1)` gives `1 3`; `f(c(NaN,2,3), 1)` gives `1 3` (the NaN voter is ignored); `f(c(0,2,3,NA), 1)` gives `NaN NaN` (a trailing NA voter makes the winset look empty); `f(c(0,2,3), NaN)` gives `NaN NaN`. The routine is called by `animate_competition_canvas` (`competition_canvas.R:306`) on user-supplied voter positions.
- **Suggested fix:** Check `R_finite` for every voter and the seat in the glue, with an end-user message, and keep NaN for "empty" only in the output.
- **Also affects:** Python's direct call in `plots.py` (3a note), not run here.

### S05b-010 [P2, confirmed] Stream names are passed as raw bytes: the same name can give different streams, `NA` becomes "NA", and an empty name reads past the vector
- **Where:** r/src/stream_manager.c:53, :75, :87, :103 and the three other draw wrappers (`CHAR(STRING_ELT(name, 0))`); r/src/voting_rules.c:21, r/src/social.c:15 (`resolve_stream_name`, `resolve_sn`); r/src/profile.c:38, :97, :112, :128. Decision: Q4
- **What:** The glue uses `CHAR()` on the string element, which returns the bytes in whichever encoding the string is marked with. The C API hashes those bytes to derive the stream seed. `NA_character_` has the bytes "NA". `STRING_ELT(x, 0)` on a zero-length vector reads past the vector.
- **Failure scenario:** `repro.sh` S05b-011: `u <- "café"; l <- iconv(u, "UTF-8", "latin1")` are `identical()` in R (TRUE), yet `StreamManager$new(7)$uniform_real(u)` gives 0.02479123 and `uniform_real(l)` gives 0.2987675. Python always encodes UTF-8, so the stream name `"café"` gives the same draw as R's UTF-8 form. `uniform_real(NA_character_)` and `uniform_real("NA")` gave the identical value 0.1075486. `uniform_real(character(0))` and `uniform_real(NULL)` end with the R error "CHAR() can only be applied to a 'CHARSXP', not a 'NULL'", which reaches the user as an unrelated internal message (the read past the vector happened first). A registered name in one encoding is also not recognised in the other.
- **Suggested fix:** Convert with `translateCharUTF8()`, reject NA and length != 1 with an end-user message.
- **Also affects:** R/Python parity (Python always uses UTF-8).

### S05b-011 [P2, plausible] Handle helpers do not check the type of the SEXP; finalizers fail on NULL
- **Where:** r/src/scs_r_helpers.h:77–80 (`get_extptr`); r/src/winset.c:14–20, r/src/profile.c:50–56, r/src/stream_manager.c:16–22, r/src/competition.c:13–28 (finalizers)
- **What:** `get_extptr` checks only for `R_NilValue` and then calls `R_ExternalPtrAddr`. The classes `Profile`, `Winset`, `CompetitionTrace` and `CompetitionExperiment` are exported R6 classes with a public `new(ptr)` ("Internal. Use factory functions instead."), so a user or a bug can create one with any object. On R 4.5.2, `R_ExternalPtrAddr` rejects a wrong type: `Profile$new(1L)$dims()` gives "R_ExternalPtrAddr: argument of type INTSXP is not an external pointer". `DESCRIPTION` declares no minimum R version, and I did not run older versions; on a version without that check the address would be read from an integer vector. The finalizers call `R_ExternalPtrAddr` directly without the NULL guard, so `Profile$new(NULL)` raises "argument of type NILSXP" every time the object is garbage collected and again at exit (`t09`).
- **Failure scenario:** `p <- Profile$new(NULL); rm(p); gc()` prints "Error in .subset2(e, ".__enclos_env__")$private$finalize(): R_ExternalPtrAddr: argument of type NILSXP is not an external pointer". This is noise on R 4.5.2. A crash on older R versions is plausible but not shown.
- **Suggested fix:** In `get_extptr` and the finalizers check `TYPEOF(ptr) == EXTPTRSXP` and return NULL (or error clearly) otherwise. Declare the minimum R version that was tested.
- **Also affects:** none.

### S05b-012 [P3, confirmed] The trace strategy label table in C still lists `hunter_sticker`
- **Where:** r/src/competition.c:414–421. Decision: Q8
- **What:** `STRATEGY_LABELS` has five entries and the range check allows kinds 0 to 4. The Q8 "Implies" list names `r/R/competition.R:278` and the C API but not this table. Besides the removal, the table is an independent copy of the C enum order (`SCS_CompetitionStrategyKind`) and relies on `static_cast<int>` in the C API (S03c-005).
- **Failure scenario:** After the Q8 removal, kind 4 becomes `"unknown"`, or the labels shift if a kind is inserted, and nothing checks the table.
- **Suggested fix:** Remove the entry with Q8. Consider mapping through the enum constants so the compiler notices a change.
- **Also affects:** none.

### S05b-013 [P3, confirmed (logic)] The glue casts an `int` buffer to an enum pointer
- **Where:** r/src/competition.c:640–643 (`(SCS_CompetitionTerminationReason *)INTEGER(result)`)
- **What:** The C API writes enum values through this pointer. That is correct only if `sizeof` of the enum equals `sizeof(int)`, which C does not guarantee (S03h-002 notes that `-fshort-enums` changes enum sizes). The same assumption is made for `SCS_PairwiseResult` buffers in `functions.c`, but that type is `int32_t`, so it is safe.
- **Failure scenario:** A build with `-fshort-enums` would write 1 byte per entry into the integer vector, and the result would be wrong. No such build is used today.
- **Suggested fix:** Fill a local array of the enum type and copy the values, or add `_Static_assert(sizeof(SCS_CompetitionTerminationReason) == sizeof(int), ...)`.
- **Also affects:** none.

### S05b-014 [P3, confirmed (logic)] Counts are computed as `int` products and `(int)XLENGTH`
- **Where:** r/src/functions.c:360 (`n_alts * n_alts`), :304, :335, :352; r/src/profile.c:32 (`n_voters * n_dims`), :208 (`n_voters * n_alts`); r/src/competition.c:222, :692, :723, :751 (`num_runs * n_competitors * n_dims`); the `(int)(XLENGTH(x) / 2)` pattern in about 40 places
- **What:** All of these multiply or narrow in `int`, which is undefined on overflow, and pass the wrapped number to the C API as a buffer capacity (the same pattern as S03a-004, S03b-002, S03c-004). Where the buffer is allocated with `(size_t)` arithmetic (`R_alloc`), the buffer is large enough, so I found no memory error. Where it is allocated with the wrapped `int` (`profile.c:33` `Rf_allocVector(REALSXP, out_len)` and `competition.c:751`), a product that wraps to a small positive number would make the buffer too small. Odd-length coordinate vectors are silently shortened by `XLENGTH / 2` (`convex_hull_2d(c(0,0, 4,0, 4,4, 0,4, 9))` returned the square without error; `centroid_2d` and `winset_2d` likewise).
- **Failure scenario:** Reaching a wrap needs at least 2^32 elements, which is about 34 GB, so I did not run it. Odd-length input is demonstrated (`t36_misc.R`).
- **Suggested fix:** Compute sizes in `R_xlen_t` or `size_t`, reject sizes above `INT_MAX` with an end-user error, and reject odd-length coordinate vectors.
- **Also affects:** Python (cffi lengths) has the same silent drop for odd-length lists (`convex_hull_2d` returned the square).

### S05b-015 [P3, plausible] Voronoi glue trusts the length of `n_sites` and holds C memory across R allocations
- **Where:** r/src/voronoi.c:25 (`INTEGER(n_sites)[0]`), :45–79
- **What:** The routine checks `isInteger` but not the length of `n_sites`. After a successful C API call it allocates R objects while holding the malloc'd heap arrays. If an R allocation fails (`Rf_allocVector` raises an error), the heap arrays are not freed.
- **Failure scenario:** `.Call("r_scs_voronoi_cells_2d", c(0,0,1,1), integer(0), c(-1,-1,2,2))` exits with 139 (`t38`). The only caller (`competition_canvas.R:698`) always passes `as.integer(nrow(...))`, so this is not reachable through the public API. The leak needs R to run out of memory while building the result, which I did not try.
- **Suggested fix:** Check `XLENGTH(n_sites) == 1`. Copy the C results into R objects first and free the heap with `on.exit`-style cleanup (`R_UnwindProtect`) or copy before allocating.
- **Also affects:** none.

### S05b-016 [P3, confirmed] Error text from the glue is inconsistent
- **Where:** r/src/winset_1d.c:35–36 (prefix and its own buffer); r/src/voronoi.c:24, :27, :29 (names the internal routine, no values); r/src/scs_r_helpers.h:30–32 (`scs_check`)
- **What:** `scs_check` passes the C API message through unchanged, which is cut at 511 bytes. `winset_1d.c` instead formats "scs_winset_interval_1d: %s". The glue's own messages ("r_scs_voronoi_cells_2d: n_sites must be >= 1 and length(sites_xy) >= 2*n_sites.") name an internal routine and do not give the values entered. The "StreamManager handle is NULL or has already been destroyed." messages say what failed but not how to fix it.
- **Failure scenario:** `t34`: a 300-character stream name gives a message cut at 511 bytes with the closing quote and the hint lost. Combined with S05b-008, an `NA` count shows as -2147483648.
- **Suggested fix:** Decide one format; give glue-originated messages the function name the user called, the value and the fix. The prefix difference between R and Python is already in `docs/status/follow_up_queue.md` and is not reported again.
- **Also affects:** R and Python messages (already known).

### S05b-017 [P3, confirmed] Registration hygiene
- **Where:** r/R/competition_canvas.R:306 (the only `.Call` without `PACKAGE =`); r/src/init.c:17–148 (hand-written `extern` list), :287–290
- **What:** `.Call("r_scs_winset_interval_1d", ...)` omits `PACKAGE`, so R searches every loaded library for the name. The package uses string names although `useDynLib(.registration = TRUE)` creates native symbol objects, and `R_forceSymbols(dll, TRUE)` is not called. `init.c` declares each routine by hand, so the compiler cannot compare a declaration with its definition; today all 113 agree (`initcheck.py`).
- **Failure scenario:** Another package that registers a routine with the same name would be called instead. None is known.
- **Suggested fix:** Add `PACKAGE`, or switch to the native symbol objects and call `R_forceSymbols`; put the declarations in one header included by `init.c` and the `.c` files.
- **Also affects:** none.

### S05b-018 [P3, confirmed] Build embeds the library path and nothing compares versions at load
- **Where:** r/src/Makevars:25 (`-Wl,-rpath,$(SCS_LIB_PATH)`)
- **What:** `otool -l socialchoicelab.so` shows an absolute `LC_RPATH` to the build-time directory, and the library is found as `@rpath/libscs_api.dylib`. The package loads whatever library sits there, so moving the directory breaks the package, and rebuilding `libscs_api` at the old path changes the package silently. The load-time version check is Q11's known work and is not reported again. The GNU make syntax (K21) is also known.
- **Failure scenario:** Rebuild the library at the old path with a different API version and the installed R package loads it without a warning.
- **Suggested fix:** Covered by the Q11 version check; for the path, document that the installed package depends on that directory.
- **Also affects:** Python uses `SCS_LIB_PATH` at load time instead (5c).

## R/Python differences
Only functions whose glue is in this slice. "Same" means the content matched when I ran it.

| Function | R | Python | Finding ID, or why it is not a defect |
|---|---|---|---|
| `StreamManager(seed)`, `reset_all`, `reset_stream`, seed negative, NaN, infinite | silent change to another seed | `OverflowError` or `ValueError` | S05b-006 |
| Seed 1.5 | treated as 1 | treated as 1 | same behaviour (both truncate) |
| Seed 2^64 and above | silently one fixed seed | `OverflowError` | S05b-006 |
| `skip(name, -1)` and NaN | silent no-op | error | S05b-006 |
| `uniform_int(1.5, 3.9)` | draws from 1..3 | draws from 1..3 | same (both truncate) |
| `uniform_int(NaN, 5)` and range above 2^63 | draws from 0..5 and returns 9.2e18 | `ValueError`, `OverflowError` | S05b-006 |
| `uniform_choice(3e9)` | negative values | correct, up to 3e9 | S05b-007 |
| Stream name with a non-ASCII character | depends on the string's encoding mark | always UTF-8 | S05b-010 |
| `calculate_distance` with short vectors | reads past the end, returns a number | same (returned 3.0) | S05b-003 (5c to confirm the cause) |
| Config with an empty element | segfault | `LossConfig(sensitivity=None)` is accepted at construction; call-time behaviour not run | S05b-001 (5c) |
| `level_set_to_polygon` with a hand-built list | S05b-005 results | Python's dict path not run here | S05b-005 (5c) |
| `winset_interval_1d` with NaN | S05b-009 | `plots.py` call not run | S05b-009 |
| `convex_hull_2d` with odd length | drops last value | drops last value | S05b-014, same behaviour |
| Competition termination flag NA | true | not run | S05b-008 (5d) |
| Index results (`+1`/`-1`) | 1-based | 0-based | Not a defect (normal language style); `uniform_choice` and `competitor_idx` are 0-based in both |
| Error text | no prefix | adds a prefix | Already in `docs/status/follow_up_queue.md`; not reported again |

## Tool leads checked
- `Rf_error` longjmp leaves malloc or open handles → glue itself is clean. Every `Rf_error` in the glue happens before a handle exists or after it is wrapped; only `voronoi.c` holds C memory (S05b-015, out-of-memory case only). Leak run: `leak_err.R` (100 iterations of 16 error cases plus 100 iterations of create-and-drop for winsets, profiles, Voronoi and a competition) under `MallocStackLogging=1 leaks --atExit` reported 3,358 leaks, all from two known roots: winset factories (`scs_winset_2d`, `scs_weighted_winset_2d`, `scs_winset_with_veto_2d`) = known S03a-001, and profile constructors (`scs_profile_build_spatial`, `_impartial_culture`, `_uniform_spatial`, `_gaussian_spatial`) = known S03b-007. No stack contained a `socialchoicelab.so` or `r_scs_` frame; no other function leaked; the create-and-drop loops leaked nothing. Output: `leak_err.out`.
- `PROTECT` and `UNPROTECT` balance, objects used after an allocation → not a defect. I counted the calls in every function and ran `gct.R` (76 cases covering 109 of 113 routines, each compared with a non-torture run) and `gct2.R` (the other 4 routines: `reset_all`, `reset_stream`, `skip`, `winset_clone`) under `gctorture(TRUE)`: all results identical, no crash.
- `build_dist_config` trusts type and order (`scs_r_helpers.h:38–53`) → S05b-001. The position-only contract is also fragile in the other direction: nothing connects the list order in `make_dist_config` to the C reader except a comment.
- `init.c` names and argument counts against definitions and `.Call` uses → not a defect: 113 defined, 113 declared, 113 registered, 113 used, counts equal (`initcheck.py`). Minor hygiene in S05b-017.
- `level_set_to_polygon` in `functions.c` → S05b-005 (S03a-003 reached from R). No finiteness check before `scs_winset_interval_1d` → S05b-009 (S03a-006 reached from R, confirmed).
- R `NA_integer_` and `NA_real_` reaching the C API; `length()` above 32 bits → S05b-008, S05b-006 (NA to 0 seed), S05b-014 (lengths; not run, needs 34 GB).
- Error text passed through, replaced or cut → passed through unchanged, cut at 511 bytes, one routine adds a prefix: S05b-016. The R versus Python prefix difference is already known and not reported.
- Leaks from error paths under `leaks` → see the first lead; only known stacks.
- Owner decisions: Q4 (S05b-006, S05b-010; no `std::` distributions or `engine()` in the glue; the glue draws nothing itself); Q8 (S05b-012); Q9 (no mutable static state, handles not shared; the R6 `clone()` point is in Out-of-slice notes); Q10 (the glue passes no bounds to `scs_competition_run`; known work, not reported again); Q11 (no load-time version check: known, S05b-018 adds only the path); Q14 (no Yolk or Heart routine is registered or called in `r/src/`: confirmed by search; nothing to report); Q18 (verified through R: weights 0, -1, NaN, Inf are rejected by `winset_2d` with the C API message, and weight 0 still works for `calculate_distance`).

## Open questions
1. S05b-006: should R reject negative, NaN, infinite and fractional seeds, as Python rejects the first three (Python accepts a fractional seed such as 1.5 and truncates it)? Which range is the contract: 0 to 2^53, as the docstring says, or all of `uint64_t`?
2. S05b-001, S05b-003, S05b-004: where should argument validation live? The glue is the last line of defence because `.Call` is also used directly by `competition_canvas.R` and by the exported `new(ptr)` constructors, but the end-user messages are easier to write in the R wrappers (5a). A one-sided fix leaves the other open.
3. DESCRIPTION declares no minimum R version. Which R versions are supported? That decides how serious S05b-011 is (R 4.5.2 raises an error instead of crashing).
4. Is x86-64 a supported platform for R? S05b-002 crashes there and not on arm64.
5. `uniform_choice` returns a 0-based index while the rest of the R API is 1-based. It is documented, so I did not report it. Is it intended?

## Out-of-slice notes
- 5a (R code): `competition_run` accepts `"hunter_sticker"` but `competition_run_experiment` does not (`competition.R`, the two `switch` calls); Q8 removes it anyway.
- 5a: R6 classes are cloneable by default. `b <- sm$clone(); rm(sm); gc()` makes `b` fail with "StreamManager handle is NULL or has already been destroyed" because both objects share one external pointer and the finalizer of the first frees it (`t41`). The same applies to `Profile` and `Winset`. Setting `cloneable = FALSE` or a `clone` method would avoid it. Related to the `Winset$clone_winset` naming lead.
- 5a: `pairwise_ranking_from_matrix` accepted a non-square integer matrix (S05b-003).
- 5d (Python objects): `StreamManager.__init__` failing for a bad seed leaves an object without `_destroyed`, so `__del__` prints "AttributeError: 'StreamManager' object has no attribute '_destroyed'" (seen in `py1.py` for every rejected seed).
- Stage 7: `competition_canvas.R:306` calls `winset_interval_1d` on unvalidated voter positions (S05b-009); `animate_competition_canvas` with extreme positions reaches S03a-007 through `r_scs_voronoi_cells_2d` (exit 136 in `t37`, known).
- Stage 6: no R test passes an empty `NULL` config element, a short vector, an NA flag or a bad seed through the glue; the test files cover only well-formed input.
