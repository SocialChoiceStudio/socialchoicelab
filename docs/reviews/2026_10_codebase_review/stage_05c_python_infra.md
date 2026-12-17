# Stage 05c: Python infrastructure
Model / effort: Sonnet 5.5 / high   Commit: 95f1860   Files reviewed: 9 files, 2,889 lines (`python/src/socialchoicelab/` `_loader.py` 875, `_error.py` 79, `_types.py` 258, `_stream_manager.py` 292, `_functions.py` 661, `_geometry.py` 428, `__init__.py` 142, `scenarios.py` 116; `python/pyproject.toml` 38). Every line read.
Not read (if any): nothing in the slice. The R counterparts (`r/R/utils.R`, `functions.R` 1-431, `geometry.R`, `stream_manager.R`, `scenarios.R`, and `r/src/stream_manager.c`, `functions.c` for the calls compared) were read only as far as needed for comparison.

Scratch folder (called `SCR5C` below): `/private/tmp/claude-501/s/078774551274/scratchpad/stage5c/`. All demonstrations ran against the shared `$SCR/stage5` copies (Python 3.11.9, NumPy 2.4.2, cffi 2.0.0). Scripts that could crash were run in their own process.

## Summary
- **Counts:** 1 P0, 3 P1, 7 P2, 5 P3 (16 findings). All confirmed by running code.
- **Most important (S05c-001, P0):** `weighted_majority_prefers_2d` passes the weights array to the C API without checking that it has one entry per voter. The C function has no length argument, so it reads past the end of the array. With a guard page behind a one-element weights array the Python process dies with a bus error (exit 138); with ordinary heap memory it returns an answer computed from whatever bytes follow. R has the same flaw.
- **R and Python give different numbers for the same default call (P1):** `distance_to_utility(2)` is -4 in Python (quadratic) and -2 in R (linear); the default threshold-loss radius is 1 in Python and 0 in R (S05c-002). `uncovered_set_boundary_2d(v, cfg, 3)` means `k = 3` in Python and `grid_resolution = 3` in R (S05c-003). `load_scenario` returns `status_quo = None` in Python and `numeric(0)` in R for 31 of the 34 scenarios (S05c-004).
- **The cdef matches the header.** A script comparing every function signature, struct field and offset, enum value and struct size found exactly the differences Stage 3h listed (four unbound functions, the missing `HUNTER_STICKER`, integer spellings) and nothing else (`SCR5C/cdef_compare.py`, `cdef_compare.out`).
- **What holds:** weights, exponents and loss parameters are all checked, by the C API or the core, with usable messages (Q18 messages are good); the C memory behind a distance config stays alive in every caller; the failing-path loop of 6,300 iterations over this slice's calls showed no growth in memory (`SCR5C/rss.py`); R and Python StreamManagers produce the same draws (max relative difference 1e-15, `SCR5C/sm_par.*`).

## Contracts this layer provides
For Stage 6 to 8. Python module `socialchoicelab`, files above.

**Loading**
- `import socialchoicelab` loads `libscs_api` eagerly through `_loader` and raises `ImportError` if it cannot. Search order: (1) `SCS_LIB_PATH` if set and non-empty, as a **directory** that must contain `libscs_api.dylib` (macOS), `libscs_api.so` (Linux) or `scs_api.dll`; if it is set but the file is not there, there is **no fallback** and the import fails; (2) the system loader path through `dlopen` of the bare name. `~` is not expanded and a relative path is relative to the current directory at import time.
- No version or symbol check at load (Q11 adds the version check). A library that lacks a function imports fine and fails on first use with `AttributeError` (demonstrated with a stub library).
- The cdef is a hand copy. It equals the header except for the four unbound functions (Yolk, Heart x3), `SCS_COMPETITION_STRATEGY_HUNTER_STICKER`, and `int`/`unsigned long long`/`long long` instead of `int32_t`/`uint64_t`/`int64_t` (all the same width). Struct layouts and sizes are identical. Constants from `#define`s (`SCS_ERROR_*`, `SCS_MAJORITY_SIMPLE`, tie-break and pairwise values, default sample counts) are copied by hand into the Python modules; the ones in this slice match.

**Errors**
- Every C call is checked through `_check(rc, err_buf)`. `1` raises `SCSInvalidArgumentError`, `2` `SCSInternalError`, `3` `SCSBufferTooSmallError`, `4` `SCSOutOfMemoryError`, any other value `SCSError`. All derive from `SCSError(RuntimeError)`. The message is the C API text, unchanged and without prefix. The error buffer is read only after a failure.
- Mistakes the binding catches itself (unknown `distance_type` or `loss_type` string, unknown level-set `type`, mismatched point lengths in `calculate_distance`, unknown scenario name) raise `ValueError`. Everything else the C API rejects raises an `SCSError`, which is **not** a `ValueError` (S05c-010). Type problems in arguments (`None`, a string for a number, a scalar for a list) raise Python's own `TypeError`, `ValueError` or `AttributeError` with Python's wording.
- Python-sized buffers mean the buffer-too-small codes (S03h-003) and the `n_alts * n_alts` overflow (S03a-004) cannot be reached from this slice: cffi rejects an `int` argument above 2^31-1 with `OverflowError` before the call.

**Inputs**
- Arrays: any array-like is converted with `np.asarray(..., dtype=float64).ravel()`, so the shape is discarded. Row-major `(n, 2)`, Fortran order, non-contiguous, read-only, integer, bool and list inputs all work. A wrong shape is **not** detected (S05c-006). Counts are `len(flat) // 2`, so an odd trailing value is dropped silently.
- Indices returned are 0-based. `condorcet_winner_2d` returns `None` when there is none; `core_2d` returns `None` or `{"x", "y"}`.
- `k`: `-1` means simple majority. Any other negative integer also means simple majority (S03a-012 passes through); `0` and values above n are rejected by the core (S05c-005).
- A `DistanceConfig` with `salience_weights=None` becomes unit weights of the length the function needs (2, or 1 in `ic_interval_1d`, or `len(ideal_point)` in `calculate_distance`). Weights and `order_p` are validated by the C API and core, not by Python.

**Ownership and lifetime**
- `StreamManager` owns one `SCS_StreamManager*`, freed by `__exit__` or `__del__`, once per object. After close the pointer is NULL and calls fail with `SCSInvalidArgumentError`. `copy.copy` shares the pointer and breaks this (S05c-011). Not safe for use from two threads at once (Q9; the class docstring does not say so, known from Q9 Implies).
- Config structs and the weights buffer behind them are kept alive by local variables in every caller (`cfg, ka = _to_cffi_dist(...)`); checked at all 26 call sites in the package.
- Returned arrays are copies (`np.frombuffer(...).copy()` or arrays Python allocated); heap results from C are freed in a `finally` (`uncovered_set_boundary_2d`).

**Seeds** (S05c-007): ints from 0 to 2^64-1 are exact; other values are converted with `int()`.

## Findings

### S05c-001 [P0, confirmed] `weighted_majority_prefers_2d` does not check that `weights` has one entry per voter; the C call reads past the array
- **Where:** python/src/socialchoicelab/_functions.py:597-609 (`w_buf, w_arr = _c_double_array(weights)` and the call); C signature at include/scs_api.h (`scs_weighted_majority_prefers_2d`, no `n_weights` argument); python/src/socialchoicelab/_loader.py:303-307
- **What:** The C function takes `n_voters` and a `weights` pointer, and trusts that the pointer holds `n_voters` doubles. Python computes `n_voters` from the voter array and never compares it with `len(weights)`. A shorter weights array makes the function read memory after the array; a longer one is silently ignored.
- **Failure scenario:** five voters on a line at x = 0..4, A = (0,0), B = (4,0), threshold 0.5. With `weights = ones(5)` the answer is `False` (`SCR5C/wmaj_test.py`). With `ones(2)` and `ones(4)` it returns `True`, computed from the bytes after the array (any positive tiny value there is enough). With `ones(0)`, `ones(1)` and `ones(3)` it fails with "all weights must be positive (weight[k] = 0.000000)", where k is past the array. `SCR5C/wmaj_segv.py` places a one-element weights array at the end of a mapped page followed by a protected page: the process dies, exit code 138 (SIGBUS). So an input that is easy to mistype (one weight per party instead of per voter) can crash Python or return a wrong answer.
- **Suggested fix:** In Python, raise an end-user error when `len(weights) != n_voters`, naming both numbers. Better, give the C function an `n_weights` argument so the check lives in one place. Add a test with a short and a long array.
- **Also affects:** R `weighted_majority_prefers_2d` has the same flaw: r/R/functions.R:370 passes `as.double(weights)` and r/src/functions.c:372-385 calls the C function with `n_voters` taken from the voter vector only. R with one weight and five voters returned `TRUE` (`SCR5C/wmaj_r.R`). Slice 5a or 5b should cite this ID. Related, not duplicate: S03h-001 (the 0.5 default, Q6).

### S05c-002 [P1, confirmed] The default loss function and threshold differ between R and Python
- **Where:** python/src/socialchoicelab/_types.py:98-102 (`LossConfig` defaults: `"quadratic"`, `threshold = 1.0`), :148-154 (`make_loss_config`), and every `loss_config=None` default in _functions.py (:123-125, :154-156, :195-197, :221-222, :279-280, :377-378, :457-458); r/R/utils.R:87-91 (`make_loss_config`: `"linear"`, `threshold = 0.0`), r/R/functions.R:66 and the other `loss_config = make_loss_config()` defaults
- **What:** The same call with no loss argument uses a different loss in each language. Both are documented as their own default, so each looks right on its own; together they break the parity rule. The threshold default also differs (a threshold of 0 means no indifference zone).
- **Failure scenario:** `SCR5C/defaults_parity.py` and `defaults_parity.R`: `distance_to_utility(2)` gives -4.0 in Python and -2 in R; `normalize_utility(-1, 4)` gives 0.9375 and 0.75; `level_set_2d(0, 0, -4)` has radius 2.0 in Python and 4 in R; `level_set_1d(0, 1, -4)` returns (-2, 2) and (-4, 4). `make_loss_config("threshold")$threshold` is 1.0 and 0. A replication in the other language silently gives different utilities and level sets. Indifference curves through a point are not affected for monotone losses, which hides the difference in the plots.
- **Suggested fix:** Pick one default for both and document it (open question 1). Make the threshold default the same.
- **Also affects:** R `make_loss_config`, `distance_to_utility`, `normalize_utility`, `level_set_*`; Python `_competition.py` and `_profile.py` defaults were not checked here (slice 5d).

### S05c-003 [P1, confirmed] `uncovered_set_boundary_2d` takes `k` and `grid_resolution` in opposite order in R and Python
- **Where:** python/src/socialchoicelab/_geometry.py:303-308 (`voter_ideals_xy, dist_config, k, grid_resolution`); r/R/geometry.R:187-190 (`voter_ideals, dist_config, grid_resolution, k`)
- **What:** The two trailing parameters are swapped, and both are integers, so a positional call is accepted by both languages and means different things. (Stage 1 listed this as a lead; confirmed here.)
- **Failure scenario:** `SCR5C/argorder.py` and `argorder.R` with five voters: the call `(v, cfg, 3)` returns a 6 x 2 boundary in Python (k = 3, grid 15) and 1 x 2 in R (grid 3, simple majority). The call `(v, cfg, 20)` raises "majority: k must be in [1, n] (got k=20, n=5)" in Python and returns 13 x 2 in R.
- **Suggested fix:** Use one order. The C API order is `grid_resolution, k`; make Python match R and the C API, and consider making both parameters keyword-only.
- **Also affects:** Stage 6 inventory; any example or doc that calls it positionally.

### S05c-004 [P1, confirmed] `load_scenario` returns `status_quo = None` in Python and `numeric(0)` in R for 31 of the 34 scenarios
- **Where:** python/src/socialchoicelab/scenarios.py:98-102; r/R/scenarios.R:87 (`if (!is.null(raw$status_quo)) as.numeric(raw$status_quo) else NULL`); the JSON files hold `"status_quo": {}` (for example square_four.json:20)
- **What:** For an empty JSON object Python's check (`isinstance(sq, list) and len(sq) > 0`) gives `None`. In R, `jsonlite` returns an empty named list, which is not `NULL`, so `as.numeric` gives `numeric(0)`. R's own documentation says "or `NULL`" (scenarios.R:58). Code that follows the documentation (`if (is.null(sc$status_quo))`) takes the wrong branch in R.
- **Failure scenario:** `SCR5C/scen.py` and `scen.R` load all 34 scenarios in both languages and compare every field: names, descriptions, sources, counts, space, decision rule, dim names, voters (flattened identically), voter names are identical; only `status_quo` differs, in 31 scenarios (`None` against `[]`). Direct check: R `is.null(load_scenario("square_four")$status_quo)` is `FALSE`, length 0.
- **Suggested fix:** Return `NULL` in R when the value is empty, and add a parity test that compares all fields for all scenarios.
- **Also affects:** R `load_scenario`; the existing tests allow either value (`test_scenarios.R:89`, `test_scenarios.py:105`).

### S05c-005 [P2, confirmed] `k` is accepted in more forms in Python than in R, and negative values other than -1 are silently simple majority
- **Where:** python/src/socialchoicelab/_functions.py:547-556 (`int(k)`) and the same `int(k)` in all of _geometry.py; r/R/utils.R:262-268 (`.resolve_k`: accepts `"simple"` or a positive integer, rejects everything else)
- **What:** Python passes `int(k)` straight on. The C API treats any negative value as simple majority (S03a-012, S03b-014, known). The binding adds: floats are truncated (`k=2.9` becomes 2), `True` becomes 1, and the string `"simple"`, which R accepts, raises `ValueError: invalid literal for int() with base 10: 'simple'`, a message that names neither the argument nor the allowed values.
- **Failure scenario:** `SCR5C/shape_test.py` with three voters: `k=-2`, `k=-5` and `k=-1` give the same answer with no error; R `.resolve_k(-5)` stops with "k must be \"simple\" or a positive integer". `k=2.9` returns the result for `k=2`.
- **Suggested fix:** In Python accept `"simple"` and `-1`, reject other values below 1 and non-whole numbers with an end-user message, as R does.
- **Also affects:** every function with a `k` argument in the package, including the 5d modules.

### S05c-006 [P2, confirmed] Array shape is not checked; wrong-width matrices, transposed matrices and odd lengths are read as coordinate pairs
- **Where:** python/src/socialchoicelab/_types.py:247-251 (`_c_double_array`), and each caller's `len(arr) // 2` (for example _functions.py:506, :549, :648-649; _geometry.py:70-71, :111-112, :328, :364)
- **What:** Everything is flattened with `ravel()` and the count is `len // 2`. The rubric asks for flat-versus-matrix shape checks.
- **Failure scenario:** `SCR5C/shape_test.py`: `convex_hull_2d` of a 4 x 3 matrix `[[0,0,9],[4,0,9],[4,4,9],[0,4,9]]` returns a hull of six "points" built from mixed columns, with no error; a 2 x 5 matrix (x row, y row) gives a hull of the interleaved values; nine values give a hull of four points and the ninth is dropped; `pairwise_matrix_2d` of a 1 x 2 x 2 array returns a 2 x 2 matrix. `calculate_distance(np.zeros((2,3)), np.ones((2,3)))` treats the input as six dimensions and returns 2.449. Every function in `_functions.py` and `_geometry.py` that takes points behaves this way.
- **Suggested fix:** One shared helper that accepts a flat vector of even length or a 2D array with 2 columns and raises an error naming the shape it got. Keep dimension-free inputs (`calculate_distance`) separate and require 1D.
- **Also affects:** 5d helpers `_as_position_array`; R `as.double` on a matrix flattens column-major, so R users passing a matrix would hit a different version of this (not run; Stage 6).

### S05c-007 [P2, confirmed] Seeds: floats, strings and bools are accepted and truncated; invalid seeds raise raw Python errors
- **Where:** python/src/socialchoicelab/_stream_manager.py:44-46, :110, :129, :150 (`int(master_seed)`, `int(seed)`, `int(n)`)
- **What:** `int()` accepts a float (dropping the fraction), a numeric string and a bool. A float above 2^53 has already been rounded before it reaches `int()`. Out-of-range values (negative, 2^64 or more) fail inside cffi with `OverflowError: can't convert negative number to unsigned` or `int too big to convert`; NaN gives `ValueError`; `None` gives `TypeError`. None of these names the argument or the valid range.
- **Failure scenario:** `SCR5C/seed_test.py`. Seed 42, 42.0, 42.9 and "42" all give the first draw 910839920; `float(2**53 + 1)` equals seed 2**53 (not 2**53 + 1); `True` equals 1; `StreamManager(1, ...).skip("s", 2.5)` skips 2. Seeds -1, -1.0, 2**64, 1e30, inf raise `OverflowError`, nan `ValueError`, None `TypeError`. 2**64 - 1 is accepted and exact. R (`SCR5C/seed_test.R`) behaves differently again: -1, NaN, NA, NULL map to seed 0 and 2^64, 1e30, Inf map to 2^64 - 1, with no error (the cast in r/src/stream_manager.c:31 and :65). R and Python agree for 42 (910839920) and for 2^64 - 1.
- **Suggested fix:** One rule in both languages: a whole number from 0 to 2^64 - 1 (bool and str rejected), and an end-user message naming the argument, the value and the range. State the rule on the reproducibility page (Q4).
- **Also affects:** R `StreamManager` (silent saturation, for slice 5a/5b); Python `competition_run_experiment(master_seed)` (5d). Related: Q4 (recording seeds with results).

### S05c-008 [P2, confirmed] `StreamManager(master_seed, "voters")` registers the one-letter names "v", "o", "t", ...
- **Where:** python/src/socialchoicelab/_stream_manager.py:90 (`[s.encode() for s in stream_names]`)
- **What:** A bare string is iterable, so each character becomes a stream name. The call succeeds. R's documentation uses exactly this form (`StreamManager$new(master_seed = 42, stream_names = "sim")`, r/R/stream_manager.R:9), and R's `as.character` accepts it.
- **Failure scenario:** `SCR5C/sm_test.py`: after `StreamManager(1, "voters")`, a draw from "voters" fails with `stream name not in registered set (typo?): "voters"`, which gives the user no way to see that "v" was registered, and a draw from "v" works. `register("ab")` followed by a draw from "ab" fails the same way. `register(None)` raises `TypeError: 'NoneType' object is not iterable`; `register([None])` and `register([1, 2])` raise `AttributeError: ... has no attribute 'encode'`.
- **Suggested fix:** Accept a single `str` by wrapping it in a list (matches R), and check that every element is a `str` with an end-user message.
- **Also affects:** `StreamManager.register` callers in 5d/Stage 8 that build lists from a string.

### S05c-009 [P2, confirmed] `level_set_to_polygon` with a hand-built dict: missing keys become 0, and shapes the C API should reject are accepted
- **Where:** python/src/socialchoicelab/_functions.py:328-347
- **What:** Binding-side additions to S03a-003 (known; its `exponent_p` part also reaches Python). Missing `param0`, `param1`, `center_*` default to 0.0 silently; a negative radius is accepted; a polygon with 2 or 3 vertices is accepted (the header says always 4); 5 or more vertices raise `IndexError: index too large for cdata 'double[8]'`; ragged or non-dict input raises raw `IndexError`/`AttributeError`.
- **Failure scenario:** `SCR5C/lsp_test.py` with 8 samples: `{"type": "circle"}` returns eight copies of (0, 0); `{"type": "ellipse", "param0": 2.0}` returns a flat ellipse on the x axis; `{"type": "circle", "param0": -3.0}` returns a radius-3 circle; a polygon with 3 vertices returns 3 points; `exponent_p` 0, -2, 5000 return `inf`/`nan` vertices with no error (the S03a-003 part); a 5-vertex polygon raises `IndexError`. A user who writes `{"type": "circle", "radius": 2}` gets a radius-0 polygon and no message.
- **Suggested fix:** Require the keys each type needs, with an end-user error naming the missing key; require `param0 > 0`, `exponent_p >= 1`, and exactly 4 polygon vertices.
- **Also affects:** R `level_set_to_polygon` (S03a-003 states it).

### S05c-010 [P2, confirmed] C-validated errors are not `ValueError`, while binding-validated errors are
- **Where:** python/src/socialchoicelab/_error.py:20-45 (`SCSError(RuntimeError)`); python/src/socialchoicelab/_types.py:140-144, :175-179, _functions.py:330-332, scenarios.py:85-88 (`ValueError`)
- **What:** A bad `distance_type` string raises `ValueError`; a bad weight, exponent, `k` or sample count raises `SCSInvalidArgumentError`, which is a `RuntimeError`. `except ValueError` catches the first group and not the second. The docstring of `geometric_mean_2d` (_geometry.py:414-417) says it "raises `ValueError`"; it raises `SCSInvalidArgumentError` (`SCR5C/shape_test.py`: not a ValueError; MRO ends `SCSError, RuntimeError`).
- **Failure scenario:** a script that wraps parameter sweeps in `try: ... except ValueError:` stops on the first zero weight or bad `k`. The service layer is documented to raise `ValueError` for validation errors (Stage 1, invariant 42), and `plots.py` has a catch-all `except Exception` (plots.py:520); how Stage 8 handles `SCSError` was not checked.
- **Suggested fix:** Make `SCSInvalidArgumentError` also inherit from `ValueError` (`class SCSInvalidArgumentError(SCSError, ValueError)`), and correct the docstring.
- **Also affects:** Stage 8 error handling; R has one error class.

### S05c-011 [P2, confirmed] `copy.copy(StreamManager)` shares the C pointer; the original's destruction leaves the copy dangling
- **Where:** python/src/socialchoicelab/_stream_manager.py:57-70 (`__del__`, `_destroy`)
- **What:** The class has no `__copy__`, so `copy.copy` duplicates the attributes, including `_ptr`. Each object has its own `_destroyed` flag, so both call `scs_stream_manager_destroy` on the same pointer. `pickle` is blocked by cffi (`TypeError: cannot pickle '_cffi_backend._CDataBase'`), `deepcopy` was not tried.
- **Failure scenario:** `SCR5C/sm_copy.py`: copy, delete the original, then draw from the copy: exit 139 (segmentation fault). With `MallocErrorAbort=1` the copy's `__del__` reports a double free and the run aborts (exit 134, `sm_copy2.py`). Reachable by any user who copies a settings object that holds a StreamManager. (Demonstrated once each; not repeated after the coordinator's request.)
- **Suggested fix:** Define `__copy__` and `__deepcopy__` to raise `TypeError("StreamManager cannot be copied; create a new one with the same seed")`.
- **Also affects:** every handle class with the same `__del__` pattern (`Winset`, `Profile`, `CompetitionTrace`, `CompetitionExperiment`; slice 5d should check).

### S05c-012 [P3, confirmed] StreamManager lifecycle: a failed constructor prints `AttributeError` from `__del__`, and use after close gives an unhelpful message
- **Where:** python/src/socialchoicelab/_stream_manager.py:44-55 (`_destroyed` is set only after `scs_stream_manager_create` succeeds), :57-70
- **What:** If the constructor raises before `self._destroyed = True` is set (a bad seed, or a failed create), Python still calls `__del__`, which reads `self._destroyed` and fails.
- **Failure scenario:** `SCR5C/seed_test.py` prints seven copies of "Exception ignored in: ... AttributeError: 'StreamManager' object has no attribute '_destroyed'" for the invalid seeds (-1, -1.0, 2**64, 1e30, nan, inf, None). With the stub library, `StreamManager(1)` does the same. After `__exit__`, `sm.uniform_real("a")` raises "scs_uniform_real: null pointer argument" and `register` raises "scs_register_streams: mgr is null"; neither says the StreamManager was closed. A closed object cannot be re-entered with `with`.
- **Suggested fix:** Set `_ptr = _ffi.NULL; _destroyed = True` first in `__init__`, and check for a closed object in a shared method with the message "StreamManager has been closed; create a new one".
- **Also affects:** same pattern in the 5d handle classes.

### S05c-013 [P3, confirmed] Library loading: a corrupt or wrong-architecture library raises a raw `OSError`; `~` and relative paths
- **Where:** python/src/socialchoicelab/_loader.py:39-51, :871-875
- **What:** Only `ImportError` is caught around the load. If `SCS_LIB_PATH` holds a file that is not a loadable library, cffi raises `OSError: cannot load library ... slice is not valid mach-o file`, not the `ImportError` with the fix text. `SCS_LIB_PATH='~/x'` is not expanded. A relative path is resolved against the current directory when the package is imported, so the same setting works from one folder and not from another. If the variable points to the library file instead of its folder, the message says no library was found "there", without saying a directory is expected.
- **Failure scenario:** `SCR5C/fakelib/libscs_api.dylib` containing text: `import socialchoicelab` ends in `OSError` with a 600-character dlopen message and no hint about `SCS_LIB_PATH`. `SCS_LIB_PATH=<path to libscs_api.dylib>` gives "none of ['libscs_api.dylib'] were found there".
- **Suggested fix:** Catch `OSError` in the load and re-raise an `ImportError` that names the path, the cause and the fix; expand `~` and resolve relative paths; accept a file path as well as a folder.
- **Also affects:** none. The missing version check is Q11's Implies (a stale library imports and fails later with `AttributeError`, demonstrated with a stub in `SCR5C/stub/`).

### S05c-014 [P3, confirmed] `load_scenario(name)`: names can walk out of the scenario folder; lookup is case-insensitive on macOS only
- **Where:** python/src/socialchoicelab/scenarios.py:82; r/R/scenarios.R:73 (same behaviour)
- **What:** The name is joined into a path without checking it. A name containing `../` that leads to another existing file with a `.json` extension is opened.
- **Failure scenario:** `SCR5C/scen.py` and `scen.R`: `load_scenario("../scenarios/laing_olmsted_bear")` loads in both languages. `"LAING_OLMSTED_BEAR"` loads on this macOS (case-insensitive file system) and would raise "Unknown scenario" on Linux. A file elsewhere with a different JSON layout would raise `KeyError`. Low risk for a library; matters if a service passes user text to it.
- **Suggested fix:** Compare the name against `list_scenarios()` instead of testing the file system.
- **Also affects:** R `load_scenario`.

### S05c-015 [P3, confirmed] Docstrings that say something the code does not do
- **Where and what:**
  - python/src/socialchoicelab/_functions.py:137, :153 (`normalize_utility` "Normalized utility in [0, 1]"): not clamped; `normalize_utility(-30, 5)` returns -0.2 (header version is S03h-012; the Python docstring is an additional instance).
  - python/src/socialchoicelab/_stream_manager.py:135-147 (`skip`: "Discard n values"): the C API discards n raw engine outputs, not n draws (S03h-012 covers the header comment; this is the Python docstring).
  - python/src/socialchoicelab/_stream_manager.py:36-38 (`master_seed`: "Values up to 2**53 are represented exactly as uint64_t"): Python ints are exact up to 2^64 - 1; the 2^53 limit applies to floats and to R.
  - python/src/socialchoicelab/_geometry.py:414-417 (`geometric_mean_2d`: "raises ValueError"): see S05c-010.
  - python/src/socialchoicelab/_types.py:67-68 (`DistanceConfig`: "uncovered-set and Heart boundaries"): Heart is to be removed (Q1); remove the mention. The same text is in r/R/utils.R:18.
  - python/src/socialchoicelab/_types.py:247-248 (`_c_double_array` "(cffi double[], n_elements)"): it returns `(pointer, array)`.
  - python/src/socialchoicelab/_functions.py:111-121 (`distance_to_utility`: "Non-negative distance"): `distance_to_utility(-1.0)` returns -1.0 with no error.
- **Failure scenario:** a user relies on a documented range, exception type or seed limit that the code does not enforce or provide.
- **Suggested fix:** Correct each sentence.
- **Also affects:** R Rd text for the shared items.

### S05c-016 [P3, confirmed] Dead code and copied constants
- **Where:** python/src/socialchoicelab/_types.py:43-48 (`_DIST_TYPE_MAP` is never used); the 512-byte buffer size is defined separately in _error.py:17, _types.py:37, _stream_manager.py:24, _profile.py:31 and as `_ERR` in _functions.py:38 and _geometry.py:27 (the comment at _types.py:34 says "must match _error.py"); _types.py:254-258 (`_c_int_array`)
- **What:** `_c_int_array` converts with `np.asarray(arr, dtype=np.int32)`, which truncates floats, saturates `np.array([1e10])` to 2147483647 and wraps `np.array([2**40])` to 0 with at most a `RuntimeWarning` (`SCR5C/cint_test.py`). It is called only with ints it built itself (`_competition.py:159`), so nothing reaches it today.
- **Failure scenario:** a later caller passes user integers and gets silently altered values.
- **Suggested fix:** Delete `_DIST_TYPE_MAP`; import the buffer size from `_error.py`; make `_c_int_array` reject non-integral and out-of-range values.
- **Also affects:** none.

## R/Python differences
Only differences found while reading this slice; Stage 6 does the full inventory. "Style" means the content matches.

| Function | R | Python | Finding ID, or why it is not a defect |
|---|---|---|---|
| `make_loss_config` / `LossConfig` defaults | `"linear"`, threshold 0 | `"quadratic"`, threshold 1 | S05c-002 |
| `uncovered_set_boundary_2d` trailing arguments | `grid_resolution, k` | `k, grid_resolution` | S05c-003 |
| `load_scenario` `status_quo` when absent | `numeric(0)` (documented as `NULL`) | `None` | S05c-004 |
| `k` argument | `"simple"` or positive integer; rejects others | `-1` or any int; negatives other than -1 mean simple; `"simple"` fails | S05c-005 |
| `weighted_majority_prefers_2d` weights length | unchecked | unchecked | S05c-001 (same flaw in both) |
| `StreamManager(seed, "name")` bare string | accepted | registers one-letter names | S05c-008 |
| Invalid seeds (-1, NaN, 2^64, 1e30) | silently 0 or 2^64-1 | `OverflowError`/`ValueError`/`TypeError` | S05c-007 |
| Argument names: `calculate_distance` | `ideal`, `alt` | `ideal_point`, `alt_point` | Naming; Stage 6 |
| Argument names: sample count | `n_samples` | `num_samples` | Naming; Stage 6 |
| Argument names: `StreamManager.normal` / `bernoulli` | `sd`, `prob` | `stddev`, `probability` | Naming; Stage 6 |
| `majority_prefers_2d` points | `a`, `b` (vectors) | `point_a_x, point_a_y, point_b_x, point_b_y` | Naming; Stage 6 |
| `level_set_1d` `weight` | default 1.0, in second position | required, no default | Not a defect for content; defaults differ (Stage 6) |
| `level_set_to_polygon` argument | `level_set` (list from `level_set_2d`) | dict, missing keys default to 0 | S05c-009 |
| `distance_type` / `loss_type` text | case-sensitive | case-insensitive | Not a defect |
| `pairwise_matrix_2d`, `copeland_scores_2d` result | has `alt1`, `alt2`... names | no names | Style |
| `condorcet_winner_2d` none found | `NA` (and `found = FALSE` for `core_2d`) | `None` | Style (R lines checked in `SCR5C/ret.R`) |
| Alternative indices | 1-based | 0-based | By design (Stage 1, invariant 5): every value is shifted by exactly one between the two (checked on `condorcet_winner_2d`, `copeland_winner_2d`, `uncovered_set_2d`) |
| `scs_version` | named list | dict | Style; both report 0.2.0 (Q11) |
| Draws from `StreamManager` for the same seed | same | same | Not a defect: 24 draws (uniform, normal, bernoulli, integer, choice, skip, reset) agree to 1e-15 |
| Return of `StreamManager.uniform_int` | double (R) | int | By design, documented in R |
| `weighted_majority_prefers_2d` threshold default 0.5 | 0.5 | 0.5 | Same; both hit S03h-001 (Q6) |
| Version load check (Q11) | absent | absent | Known (Q11 Implies) |

## Tool leads checked
- **Compare the cdef with the header, all of it:** confirmed with `SCR5C/cdef_compare.py` (output `cdef_compare.out`): 124 header functions against 120 in the cdef; the four missing are `scs_yolk_2d` and the three `scs_heart_*` (Q14, Q1); 15 signature differences, all integer spellings (`int` for `int32_t`, `unsigned long long` for `uint64_t`, `long long` for `int64_t`), the same width; all 10 enums compared, one differs (`SCS_CompetitionStrategyKind` lacks `HUNTER_STICKER` = 4, Q8 removes it); all struct fields, offsets and sizes match; `SCS_Yolk2d` is in the cdef and unused (Q14 Implies, known). No other difference.
- **Library search:** → S05c-013 (message text and exception type); the order of places is as documented; no fallback after a wrong `SCS_LIB_PATH` is deliberate and the message is clear for the common case; stale library without version check → already known (Q11 Implies).
- **`DistanceConfig` and `LossConfig` weights, exponents, lengths:** → not a defect in this slice. The docstring does not say "strictly positive" for distances (it says "at least 0", and "greater than 0" for 2D shapes, `_types.py:62-69`), and the C API and core check every value: negative or non-finite weights, wrong length, `order_p` below 1 or not finite, each loss parameter (`SCR5C/cfg_test.py`, `errmap.py`). Messages for zero weights in 2D shapes follow Q18 and name the entered weights. Minor items: `order_p` is not validated for non-Minkowski types (harmless); a non-string `distance_type` raises `AttributeError` (`DistanceConfig(distance_type=None)`); `make_dist_config` and `make_loss_config` do not check numbers, so errors appear at the call. The C memory behind a config stays alive: all 26 call sites in the package keep `ka` in a local until the call returns. Distances that overflow or underflow with extreme weights (weights 1e300 give `inf`, 1e-300 give 0.0, both `SCS_OK`) belong to Q2's scaling work, not this layer.
- **`StreamManager` float seed (Stage 1 §10):** → S05c-007, including negative, above 2^53 and at or above 2^64, with the R behaviour.
- **Dict path of `level_set_to_polygon`:** → S05c-009 (S03a-003 already known).
- **`uncovered_set_boundary_2d` argument order against R:** → S05c-003.
- **`_error.py` code mapping given S03a/S03b/S03h:** → mapping is a straight table (see Contracts). The inconsistent buffer codes (S03h-003, S03b-013) and `INTERNAL` for user input (S03a-008, S03h-004: `scs_winset_2d_export_boundary`) cannot occur in this slice because Python sizes its own buffers and none of its functions calls the export; I swept 30 bad-input calls in the slice and none returned code 2. The overlays in plots.py that call the export are Stage 7. The class hierarchy is S05c-010.
- **`scenarios.py` identical to R:** → S05c-004 (the only field difference), S05c-014 (name handling). Result fields, list of names (34), voters and error texts for unknown names match (`SCR5C/scen_py.json`, `scen_r.json`). The JSON folders are identical apart from Python's extra `__init__.py` (`diff -rq`).

## Open questions
1. **Default loss (S05c-002):** which default should both languages use, linear or quadratic, and which threshold default? The code and docs of each language agree internally, so the owner has to decide.
2. **`status_quo` (S05c-004):** should "no status quo" be `NULL`/`None` in both languages (the R documentation says so)?
3. **Exceptions (S05c-010):** should `SCSInvalidArgumentError` also be a `ValueError`?
4. **Seeds (S05c-007):** should floats such as 42.0 be accepted as seeds at all, or only whole numbers of integer type? Should bool and numeric strings be rejected?
5. **`weighted_majority_prefers_2d` (S05c-001):** should the C function gain an `n_weights` argument (Q12 allows the change before opening)?
6. Is Windows supported (S03h-013 asks)? `_loader.py:32-33` names `scs_api.dll` and never calls `os.add_dll_directory`; not testable here.

## Out-of-slice notes
- 5a/5b: R `weighted_majority_prefers_2d` has the same missing length check (S05c-001). R `StreamManager` seeds saturate silently (`r/src/stream_manager.c:31, :65`). R `load_scenario` returns `numeric(0)` against its own documentation (`scenarios.R:58`, `:87`). R `make_loss_config` default differs (S05c-002).
- 5d: the `__del__` and shared-pointer pattern (S05c-011, S05c-012) probably repeats in `_winset.py`, `_profile.py`, `_competition.py`, `_social.py`; `_c_int_array` and `_to_cffi_dist` are used there (checked: keepalive is held at every call site in the package, including `plots.py:1059`).
- Stage 7: `python/pyproject.toml` bundles no `libscs_api`, so a plain `pip install` of the wheel cannot import without `SCS_LIB_PATH` or a system copy; the packaging story for users is a Stage 9 question. `plots.py:520` has a catch-all `except Exception`.
- Stage 9: `__init__.py:142` and `pyproject.toml:7` both hold "0.3.0" by hand; Q11's check-all comparison should include both (known).
