# Stage 05d: Python objects
Model / effort: Sonnet / high   Commit: 95f1860   Files reviewed: 5 files, 2,367 lines, every line

Files: `python/src/socialchoicelab/_competition.py` (671), `_profile.py` (485), `_social.py` (267), `_voting_rules.py` (523), `_winset.py` (421).
Also read for comparison: `_types.py`, `_error.py` and the top of `_stream_manager.py` (Stage 5c owns them), and the R functions with the same jobs in `r/R/voting_rules.R`, `social.R`, `profile.R`, `winset.R`, `competition.R`, `voter_sampler.R`, `utils.R`, plus the matching `.Call` glue in `r/src/` where needed to settle behaviour.
Not read: nothing in the slice was skipped. `pandas` is not installed in the review environment, so pandas input was not tested (NumPy arrays, lists, Fortran-ordered and sliced arrays were).
Scratch scripts and outputs: `/private/tmp/claude-501/s/078774551274/scratchpad/stage5d/` (the `t*.py` and `r*.R` scripts and their `.out` files). Crash-prone runs used the quiet crash handler.

## Summary
- 1 P0, 4 P1, 6 P2, 6 P3 (17 findings). No finding in this slice is a Q-decision defect except the `is_empty` docstring (Q5).
- **P0, `weighted_winset_2d` never checks that `weights` has one entry per voter** (S05d-001). The C API takes only the voter count, so a short weights vector is read past its end. Confirmed: a length-1 view into a longer array gave the same winset as the full 5 weights, and different from the all-ones winset. R has the same gap.
- **P1, a closed `StreamManager` is silently treated as "no manager" by `competition_run`** (S05d-002): random jitter is dropped and the call returns a normal trace. R raises an error for the same call.
- **P1, coordinate arrays are reshaped without checking their shape** (S05d-003): an odd-length vector, an `(n, 3)` array or a transposed `(2, n)` array is read as pairs and gives a plausible but wrong profile or winset. **P1, `draw_voters` output is documented as ready for `competition_run` but `competition_run` rejects it** (S05d-004). **P1, R and Python differ in argument names, order and encodings** for about ten functions (S05d-005).
- Known problems that Python reaches unchanged are listed under "Tool leads checked" and not re-reported: S03b-001 (all seven random tie-break functions in this slice abort the process on a mistyped stream name), S02c-004/S03b-006 (index range), S03c-002/-006 (NaN/Inf, an Inf step with `reflect` does not return), S03c-001, S03b-009.
- Handle lifetime is mostly sound: double close, shutdown and repeated create/destroy loops are clean and returned arrays are copies. The faults are in error text and constructor failure (S05d-012, S05d-013).

## Contracts this layer provides
For Stage 6 and later. "Checked" means the Python code checks it before the C call.
- **Handles.** `Winset`, `Profile`, `CompetitionTrace` and `CompetitionExperiment` hold one C pointer. `close` (`__exit__`), `__del__` and explicit `_destroy()` free it once; a second close is a no-op. After close the pointer is `NULL`, so every method reaches the C API with `NULL` and raises (`SCSInvalidArgumentError`, or bare `SCSError` for methods that return a new handle) with the text "null pointer argument". Nothing crashes. Handles do not keep any other handle alive, and none needs to: traces, experiments, profiles and boolean-operation results are independent copies (checked by destroying the inputs and using the results).
- **A closed `StreamManager` is not an error in `competition_run`**: `_handle()` returns `NULL`, which the C API reads as "no manager" (S05d-002). In the tie-break and generator functions a closed manager gives `INVALID_ARGUMENT`.
- **Returned arrays are copies.** Every accessor either fills a NumPy array it owns or does `np.frombuffer(...).copy()` or `.astype(...)` before the cffi buffer goes out of scope. No returned array points at memory the C library frees.
- **Input arrays** go through `np.asarray(x, dtype=float64).ravel()`. A float64 C-contiguous input is **not copied**: the C call reads the caller's own memory, and the helper's second return value keeps it alive for the call. Lists, integer, Fortran-ordered and sliced arrays are converted correctly. Nothing checks `ndim`, shape, or that the number of values is even.
- **Counts of points** are `len(array) // 2` (floor), so an odd trailing value is dropped without a message (S05d-003).
- **Indices are 0-based.** Index checks exist in `Profile.get_ranking` and the `CompetitionTrace.round_*` methods (Python `IndexError`), and in the C API for `is_pareto_efficient` and `approval_*_topk`. There is none for `is_condorcet_consistent` and `is_majority_consistent` (S02c-004).
- **Errors.** Calls that return a status code raise `SCSInvalidArgumentError`, `SCSInternalError` and so on, with the C text unchanged. Calls that return a handle (every factory, `clone`, boolean operations, `competition_run*`) raise bare `SCSError` with the prefix "`<c function> failed: `" (S05d-010). Argument problems found in Python raise `ValueError`, `IndexError` or `TypeError`.
- **Tie-break.** `tie_break` is `"smallest_index"` or `"random"` (case-insensitive) in every function that takes it; the default is `"smallest_index"` (Q3). `"random"` needs a `StreamManager` and a name. The name is **not** checked: a name missing from a manager's allowlist aborts the process (S03b-001, see the lead check).
- **Competition.** `competition_run` requires 2D arrays (or one flat array only if `n_dims` can be inferred, which it never can; S05d-007). `dist_config` defaults to one weight, which only works for 1D data (S05d-006). `stream_manager` is optional (known, Q7). Termination, step and engine settings are passed through with `int()`, `float()` and `bool()` coercion and no range checks (S05d-008).
- **Seeds** for `competition_run_experiment` go through `int(master_seed)`: exact up to 2**64-1, floats truncate, negatives and values over 2**64-1 raise a raw `OverflowError`.
- **Thread safety (Q9).** None of the five modules holds global mutable state. No docstring carries the one-thread-per-handle warning (already in Q9 "Implies"; not re-reported).

## Findings

### S05d-001 [P0, confirmed] `weighted_winset_2d` reads `weights` past its end when it is shorter than the number of voters
- **Where:** python/src/socialchoicelab/_winset.py:349-357 (`_c_double_array(weights)`; `n_voters` comes only from `voter_ideals_xy`)
- **What:** The C function `scs_weighted_winset_2d` has no weights-length argument; it reads `n_voters` doubles. Python never compares `len(weights)` with `n_voters`. A shorter vector is read beyond its end (a longer one is silently truncated).
- **Failure scenario:** 5 voters, `weights=[3.0]`.
  - With a bare list the C code reads whatever follows the 8-byte buffer. Observed errors that name garbage: "all weights must be positive (weight[1] = 0.000000)" and "weights: non-finite value at index 3".
  - With a view into a longer array the over-read is deterministic. `big = [3,1,1,1,1,1,1,1,1]`, `weighted_winset_2d(0.5, 0.5, v, big[:1])` returns the bounding box `(-0.707, -0.707, 0.707, 0.707)`, identical to `big[:5]` (weights 3,1,1,1,1) and different from all-ones `(-0.5, -0.5, 0.707, 0.707)`. The caller passed one weight and got a winset computed from four values they never passed. No error is raised. Script `t10_overread.py`, outputs `t09_weights.out`, `t10_overread.out`.
  - R's `weighted_winset_2d` has the same gap (`r/src/winset.c:49-59` takes `REAL(weights)` with no length check); with `weights = 3` and 5 voters the R call did not return within the 120 s limit (garbage weights made the voter expansion enormous; Q6).
- **Suggested fix:** Check `len(weights) == n_voters` in Python and R with an end-user message (what was entered, what is needed). Longer term, give the C function a weights-length argument so the C API can check it too. Q6 will replace this function; the check should go in whichever version survives.
- **Also affects:** R `weighted_winset_2d`; `scs_weighted_winset_2d` (C API signature), `scs_api.h`. Same pattern: any C function whose array length is implied by another argument.

### S05d-002 [P1, confirmed] A closed `StreamManager` passed to `competition_run` is silently treated as "no manager"
- **Where:** python/src/socialchoicelab/_competition.py:593; `_stream_manager.py:290` (`_handle()` returns `NULL` after close)
- **What:** `mgr = _ffi.NULL if stream_manager is None else stream_manager._handle()`. After the manager is closed (leaving a `with` block, or `_destroy()`), `_handle()` is `NULL`, which `scs_competition_run` accepts as "no manager". Random jitter is then dropped and no error is raised (known core behaviour, S02d-006, Q7). A Hunter fails with a message about a missing manager, which is misleading when the user did pass one.
- **Failure scenario:** `closed = StreamManager(3, names); closed._destroy()` (the same state as after a `with` block); `competition_run(..., engine_config with jitter=0.5, stream_manager=closed)` returns a trace equal to the `jitter=0.0` run with no manager (`np.array_equal` is True), and different from the same call with a live manager. A study that reuses a manager after its `with` block gets non-random runs with no signal. Script `t15_closed_sm.py`. R's `.sm_ptr_optional` plus the glue check raises "StreamManager handle is NULL or has already been destroyed." for the same call.
- **Suggested fix:** In Python, treat a non-`None` manager whose `_ptr` is `NULL` as an error with an end-user message ("this StreamManager is closed; create a new one"). Q7 will make a manager mandatory, which removes the silent path for good, but the closed-handle case still needs its own message.
- **Also affects:** none in the other four modules (the tie-break and generator functions pass `NULL` and get `INVALID_ARGUMENT`).

### S05d-003 [P1, confirmed] Coordinate arrays are reshaped without checking shape or parity of the length
- **Where:** `_profile.py:185-186` (`profile_build_spatial`), `_voting_rules.py:426-427, 469-470` (`approval_*_spatial`), `_winset.py:302, 351, 400, 408` (`winset_2d`, `weighted_winset_2d`, `winset_with_veto_2d`); `_profile.py:215-222` (`profile_from_utility_matrix`); `_types.py:260-263` (`_c_double_array`, flattens everything)
- **What:** Every function flattens its input and sets `n_points = len(flat) // 2`. It never looks at `ndim` or `shape`, and never checks that the length is even.
- **Failure scenario** (script `t07_profile.py`, `t13_misc.py`):
  - Odd length: `profile_build_spatial([0,0,2,0,-2], voters)` returns a profile with 2 alternatives; the fifth value is dropped. Same for `winset_2d`, `approval_scores_spatial` and `winset_with_veto_2d` (veto `[0,0,1]` equals `[0,0]`).
  - A three-column array (3D data) is read as pairs: `profile_build_spatial(np.zeros((2,3)), voters)` gives 3 alternatives; `winset_2d(0.5, 0.5, np.zeros((4,3)))` treats 12 numbers as 6 voters and returns a winset.
  - A transposed array: the correct `(n, 2)` array gives rankings `[[0,2,1],[0,1,2],[0,1,2]]`, the `(2, n)` array of the same points gives `[[1,2,0],[2,0,1],[0,2,1]]`, with no error.
  - `profile_from_utility_matrix(u, n_voters, n_alts)` ignores `u.shape`; an `(n_alts, n_voters)` array is accepted whenever the sizes match.
  - R truncates an odd-length vector the same way (confirmed for `profile_build_spatial`, `winset_2d`, `approval_scores_spatial`), so that part is shared. R is worse for matrices: `profile_build_spatial(matrix(c(0,0,2,0,-2,0), ncol = 2, byrow = TRUE), voters)` flattens the `(n, 2)` matrix column-major (`as.double`), so the points are read as `(x0, x1, x2, y0, y1, y2)` pairs, and returns rankings that differ from the flat-vector call (`r02.out`, first rows `[1 3 2]` flat vs `[2 3 1]` matrix). Python gives the correct result for an `(n, 2)` array. R's `profile_from_utility_matrix` with a matrix is handled correctly by the glue.
- **Suggested fix:** One shared helper that, for 2D input, requires an even flat length or a `(n, 2)` array and raises with the shape entered and the shape expected; for `profile_from_utility_matrix`, check `shape == (n_voters, n_alts)` when the input is 2D.
- **Also affects:** R (`as.double(...)` plus `length / 2`) for the odd-length case; Stage 6 should decide the accepted shapes for both languages.

### S05d-004 [P1, confirmed] `draw_voters` is documented as ready to pass to `competition_run`, but `competition_run` rejects it
- **Where:** python/src/socialchoicelab/_profile.py:459-462 (docstring); `_competition.py:162-175, 575` (`_as_position_array(voter_ideals)` with no `n_dims`)
- **What:** `draw_voters` returns a flat `[x0, y0, ...]` array and says it is "ready to pass as `voter_ideals` to `competition_run` or `profile_build_spatial`". `competition_run` calls `_as_position_array(voter_ideals)` without `n_dims`, and that function raises for any 1D input.
- **Failure scenario:** `V = draw_voters(20, make_voter_sampler("gaussian"), sm, "voters")`; `competition_run(P, ["sticker","sticker"], V, dist_config=D2)` raises `ValueError: Flat position arrays require an explicit n_dims.` There is no argument the caller can pass to supply `n_dims`. `V.reshape(-1, 2)` works. `profile_build_spatial` accepts the flat array. R's `draw_voters` output goes straight into `competition_run`. Script `t19_drawvoters_pipeline.py`.
- **Suggested fix:** Take `n_dims` from `dist_config` weights (as R does) or from the competitor array when the voter array is flat, and fix the docstring either way.
- **Also affects:** R/Python parity (S05d-007).

### S05d-005 [P1, confirmed] Argument names, order and encodings differ between R and Python in about ten functions
- **Where:** see the table "R/Python differences" below. The rubric lists a differing argument as P1; Stage 6 does the complete inventory.
- **What:** Same function name, different signature. Examples, all read from the code:
  - `winset_2d`: R `(status_quo, voter_ideals, dist_config, k="simple", n_samples)`; Python `(status_quo_x, status_quo_y, voter_ideals_xy, dist_config, k=-1, num_samples)`.
  - `weighted_winset_2d`: R `(status_quo, voter_ideals, weights, threshold, dist_config, n_samples)`; Python `(sq_x, sq_y, voter_ideals_xy, weights, dist_config, threshold, num_samples)`: `threshold` and `dist_config` are in the opposite order.
  - `profile_uniform_spatial` and `profile_gaussian_spatial`: R puts `lo, hi, dist_config` before `stream_manager, stream_name`; Python puts `stream_manager, stream_name` first.
  - `approval_scores_spatial`, `approval_all_winners_spatial`: R `alts, voter_ideals`; Python `alt_xy, voter_ideals_xy`. `profile_build_spatial`: R `voter_ideals`; Python `voter_ideals_xy`.
  - `pairwise_ranking_from_matrix`: R has an extra `n_alts` second argument.
- **Failure scenario:** A script ported between languages with positional arguments, for example `weighted_winset_2d(..., weights, 0.6, cfg)`, binds `0.6` to `dist_config` in Python and raises `AttributeError`; `k = "simple"` raises `ValueError: invalid literal for int()` in Python, and `k = -1` raises in R. A keyword call fails on every renamed argument.
- **Suggested fix:** Pick one signature per function (the project rule is behavioural identity) and apply it in both languages; keep the language-specific input type (R list vs Python dataclass) as the only difference.
- **Also affects:** R `winset.R`, `profile.R`, `voting_rules.R`, `social.R`, `voter_sampler.R`.

### S05d-006 [P2, confirmed] The default `dist_config` of `competition_run` only works for 1D data, so the default call fails for 2D
- **Where:** python/src/socialchoicelab/_competition.py:570-571, 627-628 (`DistanceConfig(salience_weights=[1.0])`)
- **What:** The default carries exactly one weight. `_to_cffi_dist(..., n_dims=2)` would build two unit weights if `salience_weights` were `None`, but the explicit `[1.0]` stops that.
- **Failure scenario:** `competition_run(P_2d, kinds, V_2d)` with no `dist_config` raises `scs_competition_run failed: dist_cfg->n_weights must match n_dims for competition`, which does not say that the default is for 1D or how to fix it. Script `t12_comp.py`. In R the same default (`make_dist_config(n_dims = 1L)`) does not fail: it silently runs a 1D simulation (see Out-of-slice notes).
- **Suggested fix:** Use `DistanceConfig()` (unit weights of the right length) as the default.
- **Also affects:** R `competition_run` and `competition_run_experiment` (worse, silent).

### S05d-007 [P2, confirmed] One-dimensional competition cannot be run with flat vectors in Python
- **Where:** python/src/socialchoicelab/_competition.py:162-170 (`_as_position_array`), 574-575, 631-632
- **What:** `competition_run` and `competition_run_experiment` call `_as_position_array` with `n_dims=None` for positions and voters; a 1D input always raises "Flat position arrays require an explicit n_dims." R accepts flat vectors and takes `n_dims` from the distance configuration.
- **Failure scenario:** `competition_run([0.1, 0.5], ["sticker","sticker"], voters_1d)` raises `ValueError`; the working form is `np.array([[0.1],[0.5]])`. The docstring-free API gives no hint of this. Script `t12_comp.py`.
- **Suggested fix:** Same as S05d-004: infer `n_dims` from `dist_config` when the arrays are flat.
- **Also affects:** R/Python parity.

### S05d-008 [P2, confirmed] Competition config values are coerced, not validated, in Python
- **Where:** python/src/socialchoicelab/_competition.py:102-149 (`_to_cffi_step_config`, `_to_cffi_term_config`, `_to_cffi_engine_config`), 661-663
- **What:** Fields go through `float()`, `int()` and `bool()`. The coercion hides wrong input and the C API checks only some ranges.
- **Failure scenario** (script `t12_comp.py`, `t14_exp.py`):
  - `stop_on_convergence="False"` is `True`: the run stops early as converged.
  - `seat_count=2.9` becomes 2; `num_runs=2.9` becomes 2; `max_rounds="5"` is accepted.
  - `seat_count=2**40` or `master_seed=-1` raises a raw `OverflowError: integer ... does not fit 'int'` / `can't convert negative number to unsigned`, with no argument name.
  - `master_seed=1.5` equals seed 1.
  - NaN and Inf in the step and termination fields pass straight through, which is the known S03c-002/S03c-006 (see the lead check). The binding is where a cheap check would catch them.
- **Suggested fix:** Validate field types and finiteness in one place (a `__post_init__` on each dataclass) with an end-user message naming the field, the value entered and the valid range.
- **Also affects:** R `make_competition_*_config` (`as.integer(2.9)` also truncates, `as.double(master_seed)` has the seed problems listed under Out-of-slice notes).

### S05d-009 [P2, confirmed] `pairwise_ranking_from_matrix` accepts values that are not pairwise results
- **Where:** python/src/socialchoicelab/_social.py:96-101 (`np.asarray(pairwise_matrix, dtype=np.int32)`)
- **What:** The matrix is documented as entries 1, 0, -1 (R doc), but any array convertible to `int32` is accepted. Floats truncate, `int64` values wrap, and the C API does not check the values.
- **Failure scenario:** `np.array([[0,.9,.9],[-.9,0,.9],[-.9,-.9,0]])` is turned into all zeros and ranks `[0 1 2]` (a full tie); `np.array([[0,7,7],[7,0,7],[7,7,0]])` ranks `[0 1 2]`; an `int64` entry `2**33+1` wraps to 1. Each returns a ranking with no error. Script `t08_social.py`. R's `as.integer(matrix)` is equally lenient.
- **Suggested fix:** Reject non-integer dtypes and values outside {-1, 0, 1} before the call, with the offending value and index in the message.
- **Also affects:** R `pairwise_ranking_from_matrix`.

### S05d-010 [P2, confirmed] Factory failures raise bare `SCSError`; other failures raise subclasses, `ValueError`, `IndexError` or raw cffi errors
- **Where:** python/src/socialchoicelab/_profile.py:191-194, 223-226, 261-264, 311-314, 361-364; `_winset.py:194-197, 309-312, 359-362, 418-421`; `_competition.py:609-612, 667-670`
- **What:** Calls that return a status code go through `_check` and raise `SCSInvalidArgumentError` (a subclass). Calls that return a handle raise `SCSError` itself, and with a doubled prefix ("scs_profile_build_spatial failed: build_spatial_profile: ..."; the prefix itself is already in `follow_up_queue.md`). The same bad argument therefore raises a different class depending on the function.
- **Failure scenario:** `try: ...; except SCSInvalidArgumentError:` catches `plurality_scores(bad)` but not `profile_build_spatial(bad)`, `winset_2d(bad)` or `competition_run(bad)`, which are the calls users make first. Also `get_ranking` and `round_*` raise `IndexError`, and unknown strategy and tie-break values raise `ValueError`, while the same kinds of mistake in other functions raise `SCS*Error`. Script `t07_profile.py`, `t13_misc.py`.
- **Suggested fix:** For handle-returning calls, map the failure to the same exception class as status-code calls (the C API returns only `NULL`, so this needs either the Stage 3 plan to return codes for factories or one shared Python helper that picks `SCSInvalidArgumentError` for argument failures). Decide one rule for `ValueError`/`IndexError` versus `SCS*Error`.
- **Also affects:** `_stream_manager.py`, `_geometry.py` (Stage 5c).

### S05d-011 [P2, confirmed (logic)] `Winset.is_empty` is documented as exact, but is the sampled-polygon test (Q5)
- **Where:** python/src/socialchoicelab/_winset.py:65-70
- **What:** The docstring says "Return `True` if no policy beats the status quo." The C result is polygon-level and can say empty when a thin winset exists (Q5 gives measured cases). The same claim appears in R's `Winset$is_empty` ("no policy beats the SQ"). Q5's "Implies" lists the C++ header, the C API and design docs, but not the R and Python docstrings.
- **Failure scenario:** A user reads `is_empty()` as "a Condorcet or core point exists here" and uses it to decide that a status quo is unbeatable. The doc gives no warning that the answer depends on `num_samples` and that the result of a boolean operation is always polygon-level. Decision: Q5.
- **Suggested fix:** Until the exact test exists, say "empty at the sampling resolution" in the docstring in both languages; update again when `is_empty` uses the exact test.
- **Also affects:** R `Winset$is_empty`, `r/man/Winset.Rd`.

### S05d-012 [P3, confirmed] After a handle is closed, the error says "null pointer argument", not that the object is closed
- **Where:** all five classes, for example `_winset.py:74`, `_profile.py:78`, `_competition.py:205`
- **What:** `_destroy` sets the pointer to `NULL` and each method passes it on. The C message is "scs_winset_is_empty: null argument" or "scs_profile_dims: null pointer argument", which does not say what was entered (a closed object) or how to fix it. R says "Profile handle is NULL or has already been destroyed." The exception class also differs: status-code methods raise `SCSInvalidArgumentError`, methods that return a handle (`clone`, `union`, ...) raise bare `SCSError`.
- **Failure scenario:** `with winset_2d(...) as ws: pass`; `ws.is_empty()` gives the message above. Script `t01_lifetime.py` covers 12 Profile methods, 7 Winset methods and 6 CompetitionTrace methods; none crashes.
- **Suggested fix:** In each class, check `self._ptr == NULL` in one `_require_open()` helper and raise a message such as "this Winset has been closed; create a new one".
- **Also affects:** none.

### S05d-013 [P3, confirmed] `__del__` raises `AttributeError` if `__init__` raised
- **Where:** python/src/socialchoicelab/_winset.py:40-59; `_profile.py:43-62`; `_competition.py:178-197, 406-425`
- **What:** `__init__` raises on a `NULL` pointer before `_destroyed` and `_ptr` are set. `__del__` then calls `_destroy`, which reads `self._destroyed` and fails.
- **Failure scenario:** `Winset(_ffi.NULL)` prints "Exception ignored in: <function Winset.__del__ ...> AttributeError: 'Winset' object has no attribute '_destroyed'" (all four classes; `t02_ctor.py`). The factories check for `NULL` first, so only direct construction (which the docstrings forbid) reaches it.
- **Suggested fix:** Set `_ptr = NULL` and `_destroyed = True` before the check, or drop the check since the factories already do it.
- **Also affects:** `StreamManager` is not affected (it sets the pointer first).

### S05d-014 [P3, confirmed] `Winset.boundary` documents the wrong return type
- **Where:** python/src/socialchoicelab/_winset.py:127-140
- **What:** The first line and the return annotation say "a 2D array of shape *(n_pts, 2)*" (`-> np.ndarray`); the function returns a dict with `xy`, `path_starts` and `path_is_hole`. The Returns section says dict. The R method returns `xy`, `path_starts` (1-based) and `is_hole` (logical); the key names differ (`path_is_hole` int32 vs `is_hole` logical).
- **Failure scenario:** A caller relying on the annotation does `ws.boundary()[:, 0]` and gets `TypeError`.
- **Suggested fix:** Fix the first line and annotation to `dict`. Key names go to Stage 6.
- **Also affects:** R/Python key name (S05d-005).

### S05d-015 [P3, confirmed] The Python competition API has no docstrings
- **Where:** python/src/socialchoicelab/_competition.py (all of `CompetitionStepConfig`, `CompetitionTerminationConfig`, `CompetitionEngineConfig`, `competition_run`, `competition_run_experiment`, and every method except `dist_config`)
- **What:** R documents each argument. In Python there is no statement of accepted strategy names, accepted step kinds, shapes, that `stream_manager` is needed for Hunters and jitter, or what `retain_traces` does. Q7's "Implies" asks for the `StreamManager` requirement to be documented; this finding is the wider gap.
- **Failure scenario:** `help(scl.competition_run)` is empty, so users find the shape rules (S05d-004, S05d-007) only by failing.
- **Suggested fix:** Port the roxygen text and add the shape rules.
- **Also affects:** none.

### S05d-016 [P3, confirmed] Several bad inputs surface as cffi, NumPy or `AttributeError` messages
- **Where:** `_voting_rules.py:44-60` (`_resolve_tb`), `_profile.py:469-485` (`draw_voters`), `_winset.py:193` (`union` and the other boolean operations), `_competition.py:593`
- **What:** The binding does not check argument types where the next line fails with an unrelated error.
- **Failure scenario** (scripts `t11_draw.py`, `t13_misc.py`, `t14_exp.py`):
  - `draw_voters(2, sampler, None, "s")` and `competition_run(..., stream_manager="x")`: `AttributeError: 'NoneType' object has no attribute '_handle'`. R says "Expected a StreamManager object, got NULL."
  - `plurality_one_winner(p, tie_break=None)`: `AttributeError ... 'lower'`.
  - `draw_voters(-3, ...)`: `ValueError: negative array length`. `draw_voters(2**31, ...)`: `OverflowError: integer 2147483648 does not fit 'int'`.
  - `ws.union(profile)`: `TypeError: initializer for ctype 'SCS_Winset *' must be a pointer to same type, not cdata 'SCS_Profile *'`; `ws.union(None)`: `AttributeError ... '_ptr'`.
  - Non-integer counts are truncated: `draw_voters(2.7)` draws 2 voters, `get_ranking(1.9)` returns voter 1 (R's `as.integer` truncates too).
- **Suggested fix:** One small `_require(obj, cls, name)` helper used at the top of each public function; integer arguments through a helper that rejects non-whole numbers and out-of-range values with the argument name.
- **Also affects:** R `.sm_ptr` already does this for `StreamManager`.

### S05d-017 [P3, confirmed] Duplicated code and silent fallbacks in `_competition.py`
- **Where:** `_competition.py:570-613` and `627-671` (about 25 identical lines), `:23, 62-66, 262`, `_social.py:28-29`, `_voting_rules.py:64-65`
- **What:**
  - `competition_run` and `competition_run_experiment` repeat the same input preparation; `_prof_ptr` is defined twice; the error-buffer size and the `_STRATEGY_*` and `_DIST_TYPE_STR` tables are repeated per module. Each copy has already drifted: the experiment path accepts `hunter_sticker` in Python but not in R.
  - `CompetitionTrace.dist_config` maps an unknown distance code to `"euclidean"` (`_competition.py:262`) and `strategy_kinds` maps an unknown code to `"unknown"`, which hides a version mismatch between Python and the C library instead of reporting it. Weights come back as `np.float64` list elements, not floats.
- **Failure scenario:** a fix to the shape rules (S05d-004, S05d-007) has to be made in two places and one will be missed.
- **Suggested fix:** One `_prepare_competition_args` helper; raise on an unknown code.
- **Also affects:** none.

## R/Python differences
Compared by reading both sources and running both where the result mattered (`r01.R`, `r02.R`, `r03.R`, `r04.R`; outputs `r02.out`, `r03.out`, `r04.out`). Language style (list vs dataclass, named vs plain vector, `NA` vs `None`, 1-based vs 0-based index) is not listed.

| Function | R | Python | Finding ID, or why it is not a defect |
|---|---|---|---|
| `profile_build_spatial` | `(alt_xy, voter_ideals, dist_config)`; odd length drops last value; an `(n, 2)` matrix is read column-major (wrong rankings) | `(alt_xy, voter_ideals_xy, dist_config)`; same truncation; an `(n, 2)` array is correct | S05d-005 (name), S05d-003 (shared truncation; R matrix case) |
| `profile_from_utility_matrix` | matrix or flat; glue handles row order; verified rankings identical to Python | `ravel()` row-major; shape ignored | Same results for valid input; shape check S05d-003 |
| `profile_uniform_spatial`, `profile_gaussian_spatial` | `(n_voters, n_alts, lo/mean, hi/stddev, dist_config, stream_manager, stream_name)` | `(n_voters, n_alts, stream_manager, stream_name, lo/mean, hi/stddev, dist_config)` | S05d-005 |
| `Profile` clone | `clone_profile()` | `clone()` | S05d-005 (naming, Stage 6) |
| `plurality_one_winner` etc., `rank_by_scores` | same arguments and default `"smallest_index"`; NaN scores rejected | same | Same. Both abort on a mistyped stream name (S03b-001) |
| `scoring_rule_*` | length and monotonic check in C | same | Same |
| `approval_*_spatial` | `(alts, voter_ideals, threshold, dist_config)` | `(alt_xy, voter_ideals_xy, threshold, dist_config)` | S05d-005 |
| `approval_*_topk` | `k` range checked in C; `as.integer(1.9)` is 1 | same, `int(1.9)` is 1 | Same |
| `pairwise_ranking_from_matrix` | `(matrix, n_alts, tie_break, ...)`; column-major handled in glue | `(pairwise_matrix, tie_break, ...)` | S05d-005 (extra arg); S05d-009 (lenient in both) |
| `is_pareto_efficient` | arg `alt`, range checked in R | arg `alt_idx`, range checked in C | Same result; name in S05d-005 |
| `is_condorcet_consistent`, `is_majority_consistent` | range checked in R | not checked | Known (S02c-004, S03b-006) |
| `winset_2d` | `(status_quo, voter_ideals, dist_config, k="simple", n_samples)`; `k < 1` rejected | `(status_quo_x, status_quo_y, voter_ideals_xy, dist_config, k=-1, num_samples)`; `k = -5` accepted as simple majority | S05d-005; negative `k` is known (S03a-012, S03b-014) |
| `weighted_winset_2d` | `(status_quo, voter_ideals, weights, threshold, dist_config, n_samples)` | `(sq_x, sq_y, voter_ideals_xy, weights, dist_config, threshold, num_samples)`; both default threshold 0.5 | S05d-005; both over-read short weights (S05d-001); threshold meaning is Q6 |
| `winset_with_veto_2d` | `(status_quo, voter_ideals, veto_ideals, dist_config, k, n_samples)` | `(sq_x, sq_y, voter_ideals_xy, dist_config, veto_ideals_xy, k, num_samples)` | S05d-005 |
| `Winset$boundary` | `xy`, `path_starts` (1-based), `is_hole` (logical) | `xy`, `path_starts` (0-based), `path_is_hole` (int32) | S05d-014 (doc), S05d-005 (key name) |
| `Winset` clone | `clone_winset()` | `clone()` | S05d-005 (naming, Stage 6) |
| `Winset` use after close | "Winset handle is NULL or has already been destroyed." | "null argument" | S05d-012 |
| `draw_voters`, `make_voter_sampler` | `sd`; values checked in R; `kind` defaults to `"gaussian"` | `stddev`, keyword-only; values checked in C; `kind` required | S05d-005 (names). Same results; both truncate `n = 2.7` |
| `competition_run` positions and voters | flat vectors; `n_dims` from `dist_config` | 2D arrays only | S05d-007, S05d-004 |
| `competition_run` default `dist_config` | `make_dist_config(n_dims = 1L)`: 2D data run as 1D without error | `[1.0]`: 2D data raises | S05d-006; R side in Out-of-slice notes |
| `competition_run` closed `StreamManager` | error | silently no manager | S05d-002 |
| `competition_run_experiment` strategy `hunter_sticker` | rejected | accepted | Known (Q8 removes it) |
| `competition_run_experiment` seed | `as.double`; `-1`, `NA`, `2^64` accepted; `2^53+1` equals `2^53` | `int()`; negative and over-range raise `OverflowError`; exact to 2**64-1 | Out-of-slice notes (R side, Q4) |
| trace `round_*` | 1-based `round`, range checked | 0-based `round_index`, range checked | Same apart from index base |
| Competition engine defaults (`seat_count`, `max_rounds`, step and termination fields) | as in `utils.R` | same values in the dataclasses | Same |
| `make_loss_config` / `LossConfig` defaults | `linear`, `threshold = 0.0` | `quadratic`, `threshold = 1.0` | Out-of-slice notes (Stage 5a/5c) |

## Tool leads checked
- **Handle lifetime (`__del__`, context managers, double close, use after close, constructor exceptions, shutdown)** → S05d-012 (error text), S05d-013 (constructor). Double close is a no-op; objects alive at interpreter exit (including a reference cycle) exit cleanly; boolean-operation results survive the destruction of both inputs; repeated create/destroy loops of profiles, traces, experiments and stream managers (2,000 iterations each) showed no growth, and winsets grew 2.5 KB per iteration over 1,025 iterations (allocator noise, not reported). Scripts `t01_lifetime.py`, `t02_ctor.py`, `t03_shutdown.py`, `t17_leak2.py`, `t18_leak3.py`.
- **`is_majority_consistent` and `is_condorcet_consistent` do not check the index range (S02c-004)** → already known (S02c-004, S03b-006); Python reach confirmed (`-1` and `99` return `True`; on a cyclic profile `is_condorcet_consistent(p, 99)` is `True`). No other function in this slice has the gap: `is_pareto_efficient` and `approval_*_topk` are checked by the C API, and `Profile.get_ranking` and `CompetitionTrace.round_*` are checked in Python (`t06_indices.py`).
- **`profile_build_spatial([], voters)`** → already known (S03b-009, S02c-007). Python returns a live profile with 0 alternatives. Downstream: `plurality_one_winner` raises "break_tie: tied set must not be empty.", `is_pareto_efficient(q, 0)` raises "Enter a value between 0 and -1", `pareto_set`, `plurality_all_winners`, `borda_ranking` and `scoring_rule_scores(q, [])` return empty arrays without error. Voter list empty raises a clear error. `profile_build_spatial(None, voters)` also yields 0 alternatives (`np.asarray(None, float)` has length 1, so `len // 2` is 0).
- **Mistyped stream name with `tie_break="random"` aborts Python (S03b-001, P0)** → already known (S03b-001). Every function in this slice that reaches it, each confirmed to exit with status 134 (`t04_abort.py`, `t04_abort.out`): `plurality_one_winner`, `borda_one_winner`, `borda_ranking`, `antiplurality_one_winner`, `scoring_rule_one_winner` (all `_voting_rules.py`), `rank_by_scores`, `pairwise_ranking_from_matrix` (`_social.py`). The abort happens even when no tie exists (`rank_by_scores([1,2,3], ...)`). The generators `profile_impartial_culture`, `profile_uniform_spatial`, `profile_gaussian_spatial` and `draw_voters` return a clean `INVALID_ARGUMENT` for the same typo. Could the binding check first? Yes: `stream_manager.skip(name, 0)` raises `SCSInvalidArgumentError` for a name missing from the allowlist and does not change the stream (the draws after `skip(name, 0)` equal the draws without it, with and without an allowlist; `t05_probe.py`). It is a stop-gap only; the fix belongs in the C API. Not a new finding.
- **Step and termination values that are NaN or Inf (S03c-002, S03c-006)** → already known; the Python binding adds no check. Confirmed through Python: `fixed_step_size=inf` with `boundary_policy="reflect"` did not return within 20 s; `fixed_step_size=nan` gives "alternative_point[0] is not finite"; `position_epsilon=nan` with `stop_on_convergence=True` runs all 40 rounds where `1e-9` stops after round 1; `signature_resolution=inf` gives a false cycle stop; `signature_resolution=-5` is silently replaced; `jitter=nan` is silently ignored. `competition_run_experiment` also passes NaN positions and an Inf voter through when `max_rounds=0` (S03c-001). The coercion problems the binding adds are in S05d-008.
- **`_as_position_array` and similar helpers (1D/2D, wrong shapes, integer arrays, non-contiguous arrays, pandas, lists)** → S05d-003, S05d-004, S05d-007. Lists, integer arrays, Fortran-ordered arrays and non-contiguous slices all give correct results (`t07_profile.py`); `(n, 3)`, transposed and odd-length inputs are silently misread; 1D arrays are rejected by `competition_run`. Pandas was not tested (not installed).
- **Buffers returned as NumPy arrays** → not a defect. Every accessor returns an array the binding owns (`.copy()`, `.astype`, or a `np.zeros` buffer passed to C). `CompetitionTrace.dist_config` copies the weights into a list. Input arrays are borrowed for the call and kept alive by the second return value of `_c_double_array`.
- **Defaults compared with R's (`k`, `threshold`, `tie_break`, stream names, counts)** → `tie_break` is `"smallest_index"` in both (Q3; the missing bias warning is in Q3's Implies); `k` is `"simple"` in R and `-1` in Python (S05d-005); `threshold` is 0.5 in both (Q6, known); `num_samples` or `n_samples` is 64 in both; `num_runs` 10, `master_seed` 1, `retain_traces` false, engine, step and termination defaults identical; `stream_name` has no default in either language.

## Open questions
1. **Accepted coordinate shapes.** Should Python and R accept only flat even-length vectors, or also `(n, 2)` arrays and matrices? The answer fixes S05d-003, S05d-004 and S05d-007 for both languages.
2. **Array lengths in the C API.** `scs_weighted_winset_2d` has no weights-length argument (S05d-001). Should the C API gain length arguments for every array whose length is implied by another argument, so the C layer can check them, or should every binding check? Q12 allows a breaking change before opening.
3. **Exception classes.** Should handle-returning calls raise the same subclass as status-code calls (S05d-010), and should argument mistakes found in Python be `ValueError` or `SCSInvalidArgumentError`?
4. **Closed `StreamManager`.** Should a closed manager always be an error (S05d-002), or is "no manager" a valid state that Q7 will remove anyway?

## Out-of-slice notes
- **Stage 5a (R):** `competition_run` and `competition_run_experiment` default `dist_config = make_dist_config(n_dims = 1L)`. With a 2D matrix of positions and the default config R runs a 1D simulation, takes only the first `n_competitors` values of the column-major matrix, and returns `n_dims = 1` with no error (`r03.R`, `r03.out`). Python raises for the same call (S05d-006).
- **Stage 5a/5b (R):** `competition_run_experiment(master_seed = ...)` converts with `(uint64_t)asReal(...)` (`r/src/competition.c:488`). Confirmed: `-1`, `NA` and `2^64` are accepted without error, and `2^53 + 1` gives the same results as `2^53` (`r04.R`). A cast of a negative or out-of-range double to `uint64_t` is undefined behaviour in C (Q4).
- **Stage 5a (R) / 5c:** `make_loss_config` defaults to `loss_type = "linear"`, `threshold = 0.0`; Python's `LossConfig` and `make_loss_config` default to `quadratic` and `threshold = 1.0` (`r/R/utils.R:87-91`, `_types.py:98-102, 149`).
- **Stage 5a (R):** `weighted_winset_2d` has the same missing weights-length check as S05d-001. R functions that take coordinates (`profile_build_spatial`, `winset_2d`, `approval_*_spatial`, and so on) use `as.double(x)`, which flattens a matrix column-major; a user who passes an `(n, 2)` matrix gets wrong results with no error (`r02.out`).
- **Stage 5b:** `r_scs_competition_run` takes `n_voters = length(voter_ideals) / n_weights` and never compares `length(competitor_positions)` with `n_competitors * n_dims` (`r/src/competition.c:145-147`); a short positions vector would be read past its end. Not run.
- **Stage 6:** the Python tests for `is_condorcet_consistent` and `is_majority_consistent` (`python/tests/test_b5.py:419-434`) only check the type and valid indices; none covers an out-of-range index or `weighted_winset_2d` with the wrong number of weights.
- **Stage 7:** nothing in these five modules touches plotting. `Winset.boundary()` is the data source for `layer_winset`, so S05d-014 (key names) matters there.
- **Stage 8 (`service.py`):** not read.
