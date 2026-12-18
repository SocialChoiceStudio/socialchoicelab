# Stage 10 check of stage_02a_core_rng_preference.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 5

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S02a-001 | P0 | FIXED | none | Commit 01f5aba returns `Circle2d{center, a0}` (radius r/w); weights (2,2), (0.5,0.5), (3,3) now give vertices exactly on the IC in C++ and Python. |
| S02a-002 | P1 | CONFIRMED | P1 | `combine_seed` XORs master and run index before mixing; masters 1 and 2 with 100 runs share all 100 run seeds, and identical first draws were reproduced. |
| S02a-003 | P1 | CONFIRMED | P1 | `level_set_2d` still returns a 4-vertex Chebyshev square for Minkowski p >= 100, which Q2 forbids; today it agrees with the distance function only because both still use the cutoff. |
| S02a-004 | P1 | CONFIRMED | P1 | Gaussian IC through a point at distance 6.2 or more throws in 2D and returns 0 points in 1D, in C++, C API, Python and R; at 6.0 the radius is 6e-4 off. |
| S02a-005 | P1 | CONFIRMED | P1 | `level_set_1d` catches every `invalid_argument` and returns empty; negative sensitivity gives SCS_OK with 0 points via C API, Python and R, while 2D throws. |

### S02a-001 [P0] Equal non-unit salience weights give a circle of the wrong radius
- **Verdict:** FIXED
- **Severity after check:** none
- **Where it is now:** `include/socialchoicelab/preference/indifference/level_set.h:244-247` (moved from :231-239). The shape code is now the shared builder `detail::level_set_at_distance_2d` (:221-292), used by `level_set_2d` (:325-338) and by `geometry/winset.h:119`. The Euclidean equal-weights branch is `return Circle2d{center, a0};` with `a0 = r / w[0]`.
- **How I tried to refute it (that the fix works):**
  - Ran the finding's own input (Euclidean, weights (2,2), quadratic, ideal (0,0), sq (1,0)): `level_set_2d` returns a circle of radius 1, `ic_polygon_2d` vertex 0 is (1,0), largest vertex distance error 2.2e-16.
  - Two inputs of my own near it: weights (0.5,0.5) and (3,3) with sq (1,0) give radius 1 and errors below 5e-16; weights (2,2), linear loss, ideal (1,1), sq (0.3,-0.7) gives error 8.9e-16.
  - Checked that the public path uses the fixed code: Python `ic_polygon_2d` with weights (2,2) and (0.5,0.5) puts every vertex on the true IC (error 1.1e-16). The build in `$BUILD` is from cbeb486, after the fix.
  - The ellipse branch (weights (2, 2+1e-6)) still gives vertex (1,0), so the fix did not move the other branch.
- **Independent check:** `$S10/work/s02a_core_rng_preference/c1.cpp`, `$CXX_HELPER --capi --nomain c1.cpp c1 && ./c1`, output `c1.out`: `w=(2,2) d=2 circle_radius=1 v0=(1,0) maxdev=2.22e-16`, `w=(0.5,0.5) d=0.5 circle_radius=1 ...`. Python: `p1.py`, `p1.out`: `S02a-001 py ic_polygon_2d w=(2,2) max |r-1|: 1.11e-16`.
- **Differences from the report:** none at the time it was written. The report's lines are pre-fix.
- **Duplicates and related:** S02b-001 (the winset copy of the same branch, fixed in the same commit). S04a and S06b record that tests now catch it.
- **Note for the fix plan:** none; already fixed and tested.

### S02a-002 [P1] `reset_for_run` gives the same run seeds for nearby master seeds
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** `include/socialchoicelab/core/rng/stream_manager.h:261-269` (`combine_seed`), doc comment :254-255; called by `reset_for_run` (:137-138), `competition/experiment_runner.h:81` (`run_seed_for_index`) and :183 (the loop in `run_competition_experiment`). Lines unchanged from the report.
- **How I tried to refute it:**
  - Read the code: `h = master_seed; h ^= run_index; h *= kFnvPrime; h ^= (run_index >> 17); ...`. The master and run index meet by XOR before any mixing, so equal `m ^ r` and equal `r >> 17` give equal seeds. By hand, {1 ^ r : r < 100} and {2 ^ r : r < 100} are both {0..99}, so all 100 seeds coincide. The logic is unambiguous.
  - Checked reachability: `run_competition_experiment` calls `reset_for_run(config.master_seed, run)` for every run, so the seed sets go straight into experiments.
  - Checked it is not a harness effect: I computed seeds through the public `run_seed_for_index` and also drew a number from a stream after `reset_for_run`. Master 1 run 0 and master 2 run 3 give the same first draw.
  - Looked for an allowing document or owner decision: none. Q4 asks for portable draws and does not discuss seed derivation. The doc comment says "FNV-1a mixing" and "unrelated seeds", which the code does not deliver.
  - Severity: a silent statistical defect (two "independent" experiments are the same runs in another order), not a wrong number in one call; reach is any user who picks nearby seeds. P1 fits.
- **Independent check:** `c1.cpp` / `c1.out`: `run_seed(0,1)=4382745488206633816 run_seed(1,0)=4382745488206633816`; shared seeds `1 vs 2, 100 runs: 100`, `42 vs 43: 100`, `2026 vs 2027, 1000: 1000`, `100 vs 200, 1000: 976`, `1 vs 2, 10: 8`, `12345 vs 54321: 0`; my own pairs `7 vs 8, 50 runs: 48`, `1000 vs 1001, 64 runs: 64`; `master1 run0 draw 0.23809764538954356 ; master2 run3 draw 0.23809764538954356`.
- **Differences from the report:** the report's shared first draw value (0.0746...) differs from mine (0.2381...), because I used a different stream name and draw call. The equality is what matters and it holds. All table counts match.
- **Duplicates and related:** S04a-002 (no test can catch it) and S04d's note on `run_seed_for_index(0,1) == run_seed_for_index(1,0)` are effects; this finding states the cause.
- **Note for the fix plan:** change seeds together with the Q4 RNG algorithm-version bump and test regeneration, as the report says.

### S02a-003 [P1] `level_set_2d` has its own p >= 100 -> Chebyshev-square branch
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** `include/socialchoicelab/preference/indifference/level_set.h:276-284` inside the shared builder `detail::level_set_at_distance_2d`. Since 01f5aba this one branch also serves the winset (`geometry/winset.h:119`), so the `winset.h:163-169` branch that Q2's Implies list names no longer exists as separate code: it is this branch.
- **How I tried to refute it:**
  - Allowed? Q2 decides "exact Minkowski at every finite p >= 1" and says any p-dependent switch to Chebyshev is a defect, with ICs, winsets and distances using the same metric. The Implies list names `distance_functions.h` and the winset branch, and `level_set.h` only for sampling at :335-337. So for `level_set_2d` and `ic_polygon_2d` this is an additional instance, which the rubric says to report. It is not DECIDED, although fixing the Implies-listed winset item now removes it too.
  - Reachable? `level_set_2d` with Minkowski p = 100, 150 and 1000 returns `Polygon2d` (4 vertices); p = 99 returns `Superellipse2d`. The C API passes `order_p` through.
  - Really wrong? Exact Minkowski distance of (1,1) at p = 150 is 2^(1/150) = 1.004632, so the square's corner is 0.46% off the exact IC. Today, though, `minkowski_distance` still uses the same cutoff (`distance_functions.h:31, 167`) and returns 1 for (1,1) at p >= 100, so today the IC and the distance agree with each other; both disagree with Q2. The inconsistency the finding warns about appears once the distance cutoff is removed.
  - Severity: contradicts an owner answer, which the rubric says is usually P1. P1 fits.
- **Independent check:** `c1.cpp` / `c1.out`: `p=99 kind=Superellipse2d ... 1.00702605 exact=1.00702605`, `p=100 kind=Polygon2d library minkowski((0,0),(1,1))=1 exact=1.00695555`, `p=150 kind=Polygon2d ...=1 exact=1.00463167`, `p=1000 kind=Polygon2d ...=1 exact=1.00069339`.
- **Differences from the report:** the report's "0.46% off the true IC" is against exact Minkowski (the Q2 target), not against the library's own distance today, which also returns the square metric. The branch is now shared with the winset, so the report's "its own branch" no longer holds at cbeb486.
- **Duplicates and related:** Q2 Implies (winset branch, now the same code); S04a-003 and S04b-007 (no test of the branch) are effects; S04a-001 and S04e-019 concern the distance-side cutoff, the same Q2 decision. This finding states the cause for level sets.
- **Note for the fix plan:** remove the branch together with the `distance_functions.h` cutoff in one change, so IC, winset and distance never disagree.

### S02a-004 [P1] IC through a point round-trips through utility: Gaussian throws (2D) or returns nothing (1D)
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** `level_set.h:451-455` (`ic_polygon_2d` computes `distance_to_utility` then calls `level_set_2d`; moved from :403-407); Gaussian inversion `level_set.h:117-138` (unchanged); `src/c_api/scs_api.cpp:770-813` (`scs_ic_interval_1d`, distance, then utility, then `scs_level_set_1d`).
- **How I tried to refute it:**
  - Really wrong? The IC through sq is the iso-distance curve at d = dist(ideal, sq); for Gaussian (alpha = beta = 1) u = -(1 - e^(-d^2)). At d = 6.2, e^(-38.44) is about 2e-17, below half an ulp of 1, so u rounds to exactly -1 = -max_loss and the `level <= -cfg.max_loss` check throws. The level is mathematically reachable, so the throw is a precision artifact, not "no curve".
  - Allowed? `indifference_design.md:89, 126` allow an empty result or throw when the level is truly unreachable. That does not cover a curve through a given point, which always exists.
  - Reachable from public functions in both languages: Python `ic_polygon_2d(0,0,7,0, gaussian)` raises `SCSInvalidArgumentError`; R `ic_polygon_2d` errors with the same message; Python `ic_interval_1d(0,7,...)` returns `[]` and R returns length 0, with no error.
  - Precision loss before the cutoff: radius 6.00364 at d = 6 (6.1e-4), 6.06109 at d = 6.1 (6.4e-3), 5.00000038 at d = 5 (7.6e-8), and 0 at d = 1e-9 (relative error 1). These are wrong numbers on unusual input (Gaussian loss with beta * d^2 above about 25), which fits P1.
- **Independent check:** `c1.cpp` / `c1.out`: `sq x=6 radius=6.00363668 relerr=0.000606`, `sq x=6.1 radius=6.06108906 relerr=0.00638`, `sq x=6.2 THROWS: level_set: utility level at or below minimum for Gaussian`, `sq x=1e-09 radius=0 relerr=1`, `scs_ic_interval_1d ref=7 rc=0 n=0 err=''`. Bindings: `p1.out`, `r1.out` (lines quoted above).
- **Differences from the report:** none of substance. I added d = 6.1 (0.6% error), which shows the error grows sharply just before the throw.
- **Duplicates and related:** S04a-004 (no Gaussian IC test) is an effect. S03a notes the C API path is unchanged and did not re-report it.
- **Note for the fix plan:** build the IC from d directly with `level_set_at_distance_2d`, which now exists, so no loss inversion is needed.

### S02a-005 [P1] `level_set_1d` swallows invalid-argument errors and returns an empty set
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** `level_set.h:300-304` (`try { r = distance_from_utility_level(...); } catch (const std::invalid_argument&) { return {}; }`; moved from :189-194). `scs_level_set_1d` at `scs_api.cpp:726-768` passes the loss config through `to_cpp_loss_config` (:241-245) unvalidated.
- **How I tried to refute it:**
  - Allowed? `indifference_design.md:126` says `std::invalid_argument` "for invalid config", empty only when the level is unreachable. Swallowing config errors breaks that row.
  - Reachable? C++: linear sensitivity -1, level NaN, `loss_type` 42 and Gaussian `max_loss` -1 all return size 0 with no exception, while `level_set_2d` throws on sensitivity -1. C API: `scs_level_set_1d` with sensitivity -1 or `max_loss` -1 returns `SCS_OK`, `out_n = 0`, empty error. Python `level_set_1d(0,1,-1, linear sensitivity -1)` returns `[]` while `level_set_2d` raises; R `level_set_1d` returns length 0.
  - Two of the report's three inputs do not reach the core through the C API: a NaN level is rejected by `scs_level_set_1d` (non-finite check), and an unknown loss enum is mapped to QUADRATIC by `to_cpp_loss` (that half is S03a-002). Negative sensitivity and non-positive `max_loss` do reach it.
  - Through `scs_ic_interval_1d`, negative linear sensitivity is caught earlier by `scs_distance_to_utility` (rc 1, "linear_loss: sensitivity must be positive"), so that entry point is less exposed than the report's "Also affects" suggests.
  - Severity: an error swallowed at a public function, in both languages, with 1D and 2D disagreeing. The rubric's P1 example is "error swallowed". P1 fits.
- **Independent check:** `c1.cpp` / `c1.out`: `1d linear sens=-1: size 0, no throw`, `2d linear sens=-1 throws: level_set: LossConfig sensitivity must be positive and finite`, `1d level NaN: size 0`, `1d loss_type 42: size 0`, `1d gaussian max_loss=-1: size 0`, `scs_level_set_1d linear sens=-1: rc=0 (SCS_OK=0) n=0 err=''`, `scs_ic_interval_1d linear sens=-1: rc=1 ... 'linear_loss: sensitivity must be positive'`. `p1.out`: `S02a-005 py level_set_1d linear sens=-1: []`; `r1.out`: `S02a-005 R level_set_1d linear sens=-1: length 0`.
- **Differences from the report:** NaN level and `loss_type = 42` are reachable only from C++, not through the C API or bindings. `scs_ic_interval_1d` is protected for linear sensitivity by its earlier `scs_distance_to_utility` call.
- **Duplicates and related:** S03a-002 (C API does not validate the loss enum) is a related cause at the C API; S04a-005 and the S06b note (tests accept length 0) are effects. This finding states the core cause.
- **Note for the fix plan:** return "unreachable" as a value (for example `std::optional<double>`) and let config errors propagate, as the report suggests.
