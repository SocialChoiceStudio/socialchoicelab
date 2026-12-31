# Changelog

All notable changes to SocialChoiceLab are documented in this file. The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

#### C API — composite geometry helpers

- **`scs_level_set_polygon_2d`:** one-call sample of a 2D level set at a given utility as a closed polygon (same numerics as `scs_level_set_2d` + `scs_level_set_to_polygon`). R `level_set_polygon_2d()` / Python `level_set_polygon_2d`.
- **`scs_ic_interval_1d`:** one-call 1D indifference interval (distance → utility → `level_set_1d`) for a single salience weight; tests in `test_c_api.cpp` match the multi-call sequence.
- **`scs_winset_2d_export_boundary`:** export closed winset boundary polylines for plotting.
- **`scs_uncovered_set_boundary_2d_heap`:** heap-backed allocation path for continuous uncovered-set boundary export (complements the stack-bounded `scs_uncovered_set_boundary_2d`).
- **`scs_voronoi_cells_2d_heap`:** heap-backed 2D Voronoi diagram over sites (complements `scs_voronoi_cells_2d`).
- **`scs_competition_trace_dist_config`:** reports the `DistanceConfig` actually used to produce a `CompetitionTrace` (now stored on the trace at construction time). `animate_competition_canvas()` (R and Python) uses this to default overlay distance configs to the trace's own metric and to reject Euclidean-only overlays (Voronoi candidate regions) when the trace ran under a non-Euclidean metric, closing the non-Euclidean overlay guard gap tracked in `docs/status/ROADMAP.md` § Non-Euclidean geometry.

#### R and Python bindings

- **`level_set_polygon_2d`** (R and Python): wraps `scs_level_set_polygon_2d`; tests in `test_functions.R` and `test_b5.py`.
- **`ic_interval_1d`** (R and Python) and canvas / competition plot wiring using the above C entry points where they replace previous multi-`.Call` / multi-`cffi` chains; interactive compound demos and tests under `compound_api_*` / `test_functions.R` / Python tests.

#### 3D utility surface visualization

- **`plot_utility_surface()`** (R and Python): renders a voter's utility function as an interactive 3D surface (Three.js / WebGL) over 2D policy space. The surface peaks at the voter's ideal point; horizontal slices at fixed utility levels correspond to the 2D indifference curves from `ic_polygon_2d` / `level_set_polygon_2d`. Accepts any `dist_config` / `loss_config` combination; data computed on an N×N grid via the existing C API (`calculate_distance` + `distance_to_utility`). Mouse-drag rotation.
- **`save_utility_surface()`** (Python): writes a self-contained HTML file for the 3D surface widget (mirrors `save_plot()` for static spatial figures).
- Three.js r0.148.0 bundled locally under `r/inst/htmlwidgets/lib/three/` (R) and `python/src/socialchoicelab/` (Python) — no new package-level dependency in either language.

### Changed

- **`is_majority_consistent` tests the majority criterion** (R, Python, C API `scs_is_selected_by_majority_consistent_rules`): an alternative ranked first by more than half of the voters must win (Felsenthal 2012, section 3.2.1.3). When some alternative is ranked first by more than half of the voters, the result is true only for that alternative; when none is, the result is true for every alternative. Before, the function was true only for the Condorcet winner, and its help text called the property stronger than Condorcet consistency; the majority criterion is the weaker of the two. Use `condorcet_winner_profile()` to ask which alternative is the Condorcet winner.
#### Static spatial plots (R and Python) — canvas migration

- **Renderer:** `plot_spatial_voting()` and all `layer_*()` now build a **canvas**
  payload (`spatial_voting_canvas` htmlwidget in R; `dict` in Python) using shared
  JS (`scs_canvas_core.js`, `spatial_voting_canvas.js`). **Plotly** removed from
  package dependencies; **`finalize_plot()`** removed.
- **`save_plot()`:** writes **HTML** for static figures; **PNG/SVG** raise a clear
  error (use HTML + browser print/screenshot).
- **`dist_config`:** `layer_ic()`, `layer_preferred_regions()`, and `layer_winset()`
  (auto-compute) still accept `DistanceConfig` / `dist_config` for non-Euclidean
  metrics where the core supports them.
- **Polygon stroke:** level-set polygons remain explicitly closed so strokes match fills.
- **Centroid / marginal median:** symbols and colours aligned with the competition canvas.
- **Status quo:** no on-plot `"SQ"` text; legend and hover only.
- **Removed:** `animate_competition_trajectories`, `plot_competition_trajectories`
  (R and Python) and their tests — use `animate_competition_canvas` for animation.

### Fixed

#### Voronoi regions: every site gets its region when a dividing line hits a corner (review package F08)

- **What was wrong:** `voronoi_cells_2d` builds each site's region by cutting the box along the line that divides that site from each other site. When a dividing line passed exactly through a corner of the region (a box corner, or a corner made by an earlier cut), the cut added that corner a second time. The region then failed the check for a valid outline and was returned empty. Sites (0,0) and (1,1) in the box from -1 to 2 gave two empty regions; sites (0,0), (2,0) and (0,2) in the box from -1 to 3 gave a region for the first site only. Layouts that are symmetric or on whole numbers were hit most.
- **What changed:** the cut (`clip_polygon_by_halfplane` in `voronoi_2d.h`) keeps a corner that lies on the dividing line and adds it once. A crossing point is computed only for an edge whose two ends are strictly on opposite sides of the line.
- **What users see:** `animate_competition_canvas(..., compute_voronoi = TRUE)` in R and Python, and `scs_voronoi_cells_2d` / `scs_voronoi_cells_2d_heap` in the C API, now return a region for every competitor in these layouts. Layouts where no dividing line passes through a corner give the same regions as before. The website does not use Voronoi regions. Competitors at exactly the same place are not changed here (package F52).
- **Tests:** C++: exact corners for two sites, one site, a line through two box corners, a line through an earlier corner and a box corner, sites on the box corners, a 2 by 2 grid, three sites on a line, five irregular sites, and a site outside the box; every case checks that the regions add up to the box area, that each region contains its site and that no corner repeats. C API: exact corners for the same layouts through the two-step and heap exports. R and Python: a canvas test with competitors at (0,0), (2,0) and (0,2) that checks each competitor's region corners and the total area. Findings: S02b-004, S04b-003, S04b-009, S04e-008, S06d-005.

#### Competition engine: Aggregator, Reflect boundary, cycle detection, input checks (review package F07)

- **Aggregator follows the published rule.** An Aggregator now sets its position at the average of its current supporters' ideal points, in one move. This is the definition in Laver (2005), Fowler & Laver (2008, p. 70) and Laver & Sergenti (2012, ch. 3, p. 28). Before, it turned towards that average and moved by the run's step size, so it overshot and could swing back and forth for ever (one Aggregator at 0 with voters at 0.2, 0.3 and 0.4 and a step of 1 went 0, 1, 0, 1, ...). The step size no longer applies to Aggregators, and an Aggregator makes no step-size draw.
- **Aggregator with no supporters stays put.** Before, it walked towards the point (0, 0), because the average of an empty supporter list was computed as zero. Laver & Sergenti's Ch5 NetLogo model keeps such a party where it is.
- **Reflect boundary no longer hangs.** The bounce was computed one bounce at a time, so a step of 1e9 took over a second per move and a step of 1e17 never finished. A move that stays inside the box or bounces once uses the same arithmetic as before; a longer move is folded with a direct formula. The direction after a bounce is not changed (owner question Q30, package F54).
- **No more false cycles.** The fingerprint used to spot a repeated state kept only 6 significant digits, so 500.0001 and 500.0004 looked the same at a resolution of 1e-6 and the run stopped with "cycle detected". The fingerprint now holds each coordinate as a whole number of resolution units, in full. Positions that round to minus zero and plus zero now count as the same state. The fingerprint covers positions only.
- **A run where nobody moves is "converged", not a cycle.** With only the cycle stop on, a run where nobody moved stopped with the reason "cycle detected". It now reports "converged". "Cycle detected" means a return to positions held two or more rounds earlier. The run stops at the same round as before.
- **Bad step and stopping values are rejected when the run starts.** NaN and infinite values passed every check on step sizes and stopping thresholds. They are now errors that name the setting, the value entered and the valid range. The C API no longer replaces a zero, negative or NaN `signature_resolution` with 1e-6: the value is passed through and rejected. `signature_resolution` must be greater than zero even when the cycle stop is off.
- **Seat count is checked before the first round.** `seat_count` must be 1 or greater, and with the plurality top-k rule it must not exceed the number of active competitors. The message gives both numbers. Before, a seat count of 0 was accepted and made every seat share 0.
- **Stored rounds are much smaller.** Each stored round kept every voter's full ranking and a copy of every supporter's point, which nothing read: about 282 MB for one run at the website's limits, against about 0.24 MB of data that is read. A stored round now keeps the per-competitor votes, seats and shares only. The full election detail is available for the round being computed (`CompetitionRoundStepResult::feedback`). The unused `leader_ranking` list is removed.
- **What users see:** every run with an Aggregator takes a different path: Aggregators reach their supporters' average in one round and settle. Runs with the cycle stop on and large coordinates or small steps run longer, because they no longer stop on false cycles. Stationary runs under the cycle stop report "converged". Bad settings give an error at the start of the run. Results of runs without Aggregators, with valid settings and with steps no larger than the box are unchanged. Flag for the website: Aggregator paths and stop reasons change; long runs use less memory.
- **Tests:** Aggregator with no supporters in 1D, mirrored and 2D; Aggregator reaches the average and the run converges; reflect off the lower wall, several bounces, agreement with the bounce-by-bounce rule over 801 moves, and moves of 1e6, 1e9, 1e17 and 1e300; fingerprints at large magnitude and for minus zero; a true two-step cycle, the memory window and a run that must not stop; every bad step and stopping value with its message; seat count checks; the same behaviour through the C API, R and Python. Findings: S02d-001, S02d-003, S02d-004, S02d-007, S02d-009, S02d-010, S02d-013, S02d-018, S03c-006, S04d-008, S04d-010, S04d-011, S04d-017.

#### Nearby master seeds give different runs (review package F06)

- **What was wrong:** an experiment turns its master seed and each run number into one seed per run. The master seed and the run number were combined before either was mixed, so master seeds 1 and 2 with 100 runs produced the same 100 run seeds. Two experiments that looked independent were the same runs in a different order.
- **What changed:** `StreamManager::reset_for_run` now mixes the master seed first, adds the run number, and mixes again (`run_seed = F(F(master) + (run + 1) * 0x9E3779B97F4A7C15)`, the SplitMix64 sequence started from `F(master)`). Under one master seed two runs can never get the same seed.
- **What users see:** every experiment with several runs (`run_competition_experiment` in C++, `competition_run_experiment` in R and Python) gives different numbers once for the same master seed. A single competition run and a `StreamManager` built from a seed are not affected. Flag for the website: experiment results change once.
- **Tests:** master seeds 1 and 2, 42 and 43, 2026 and 2027 and others share no run seed over 100 and 1000 runs; fixed expected run seeds computed separately in Python; and the StreamManager promises that had no test (a stream's seed does not depend on creation order, fixed expected stream seeds, a reset keeps the registered names, a reset for a run reports the run's seed). Findings: S02a-002, S04a-002, S04a-012.

#### Hare largest remainder: exact ties follow the documented order (review package F05)

- **What was wrong:** the remainders were held as decimal numbers. When two remainders were exactly equal, rounding made one look larger, so the documented next rule (the competitor with more votes wins) was never applied. Votes `{0, 7, 35}` with 9 seats gave `{0, 2, 7}`; the documented order gives `{0, 1, 8}`.
- **What changed:** `hare_largest_remainder_allocation` computes the remainders in 64-bit whole numbers, so equal remainders compare as equal. Vote totals whose sum is larger than an `int` no longer overflow.
- **What users see:** at the sizes simulations use, seat counts change only where two remainders are exactly equal. With very large numbers the old arithmetic could also treat two remainders that are nearly, but not exactly, equal as a tie: votes `{1000000000, 1000000001}` with 2,000,000,000 seats gave `{999999999, 1000000001}` and now give the correct `{1000000000, 1000000000}`. Vote totals that add up to more than an `int` holds gave wrong results and are now handled. Competition runs that use the Hare rule can change in these cases, in R and in Python. Flag for the website: seat totals can change.
- **Documentation:** `seat_allocation.h` now states the tie rules and cites Pukelsheim (2017); `docs/architecture/aggregation_design.md` has new sections on seat allocation (8a) and voter samplers (8b). Error messages state the value entered and how to fix it.
- **Not changed:** the final step of the tie order (the competitor listed first wins) waits for owner question Q26.
- **Tests:** the two failing cases from the review; Pukelsheim's Bulgaria 2014 example; every three-competitor case with 0 to 40 votes and 1 to 12 seats, checked against the definition; every error message. Findings: S02c-001, S04d-004, S02c-009 (with S04d-018), S02c-013.

#### The Yolk is computed correctly (review package F04)

- **`yolk_2d` / `scs_yolk_2d`:** the old solver never left the voter mean, so its centre and
  radius were wrong for almost every input, and it returned NaN with `SCS_OK` near
  coordinates of 3e7. It is replaced by a checked method based on Tovey (1992): the exact
  distance to the farthest median line (Theorem 1), minimised by solving linear programs
  until a lower and an upper bound on the radius agree to 1e-12 of the voter spread. This
  is the true Yolk, not the LP yolk (Stone & Tovey 1992). For three voters it is the
  triangle's incircle; triangle (0,0), (4,0), (0,3) now gives centre (1,1) and radius 1
  (was (1.333, 1) and 1.333).
- **Even numbers of voters:** the Yolk now reaches both edges of each band of median lines
  (Tovey 1992; Koehler 1992), and when the centre is not unique the one closest to the voter
  mean is returned (owner decision Q22). Before, only one edge was used, so reflecting the
  voters could change the radius.
- **Errors instead of wrong answers:** `yolk_2d` rejects non-finite coordinates and any
  threshold other than simple majority (no source defines a supermajority Yolk);
  `scs_yolk_2d` also rejects non-Euclidean distance and unequal weights (owner decision Q14).
- **Breaking:** the `n_sample` argument of `yolk_2d` and the `num_samples` argument of
  `scs_yolk_2d` are removed; the new method does not sample directions. The Yolk is not in
  the R or Python bindings, so they are unchanged.
- **`core_2d`:** under simple majority it now starts from the true Yolk centre; under other
  thresholds it checks the voter ideal points only.
- **`quantile_lines_2d` and its variants:** pairs of identical voters no longer produce an
  empty `0x + 0y + 0 = 0` line.

#### Local checks test the right library and cover C++ changes

- **`scripts/check-all.sh`** stops with a message when `SCS_LIB_PATH` or `SCS_INCLUDE_PATH`
  is not the checkout's own `build/` or `include/`. Run from a git worktree with a shell
  profile that exports the main checkout's `build/`, it used to test the main checkout's
  library and could pass or fail for the wrong reason.
- **`scripts/pre-push.sh`** now runs the full check when a push changes `src/`, `include/`,
  `tests/`, `scripts/`, `CMakeLists.txt` or `lint.sh`, as well as `r/` and `python/`. It had
  skipped C++-only pushes since 2026-03-09. It sets the two variables to the checkout it
  runs in. Reinstall the hook after pulling this change:
  `cp scripts/pre-push.sh .git/hooks/pre-push && chmod +x .git/hooks/pre-push`.
- **Generated pages.** The R help pages and the R and Python documentation sites are
  regenerated and committed at version 0.3.0, so a check run no longer rewrites about a
  hundred tracked files.

#### R: experiment positions and utility matrices in the right order (review package F03)

Findings S05a-001 and S06b-001. Python was already correct; R now gives the same numbers.

- **`profile_from_utility_matrix` (R) read a matrix column by column.** R stores a matrix
  column by column and the C API reads voter by voter, so a utility matrix gave voters the
  wrong rankings (rows (1,2), (2,1), (1,5) ranked alternative 2 first for all three
  voters). A matrix is now read one row per voter, and its shape must be `n_voters` by
  `n_alts`. A flat vector keeps its meaning: voter 1's utilities first.
- **`CompetitionExperiment$run_final_positions()` (R) returned the wrong layout.** The
  array had the documented dimensions (run x competitor x dimension) but the values were
  in C order, so a slice such as `positions[2, , ]` was not run 2. The glue now moves each
  value to its R position, as it already did for vote shares and seat shares.
- **Tests.** The R test that expected the wrong layout is corrected. New tests with the
  same values in R and Python: a 2-run, 3-competitor, 2D experiment, and a tie-free 3 by 2
  utility matrix.

#### R and Python check vector lengths before calling the library (review package F02)

Findings S05b-001 to S05b-004, S05c-001, S05d-001, S05a-003, S06b-004, S05b-014, S05b-015.

- **A vector shorter than the count it is paired with was read past its end.** The C API
  takes a count and a pointer and cannot see how long the vector really is. R and Python
  now compare the lengths first and stop with a message that says what was entered and
  how to fix it:
  - `weighted_majority_prefers_2d` and `weighted_winset_2d` (R and Python): `weights` must
    have exactly one value per voter. A shorter vector used to give an answer computed
    from the memory after it; a longer one was silently cut.
  - `calculate_distance` (R): `ideal` and `alt` must each have one coordinate per weight
    in `dist_config`. `calculate_distance(0, 3)` used to return 3 with the default
    two-dimensional configuration.
  - `profile_from_utility_matrix` (R): `utilities` must have `n_voters * n_alts` values.
    Python already checked this; its message now has the same text as R.
  - `competition_run` and `competition_run_experiment` (R): `competitor_positions` and
    `competitor_headings` must match the number of strategy kinds times the number of
    dimensions, `voter_ideals` must hold whole voters, and a distance configuration with
    no weights no longer divides by zero.
- **An empty or missing setting crashed R.** `make_dist_config`, `make_loss_config`,
  `make_competition_step_config`, `make_competition_termination_config` and
  `make_competition_engine_config` now require each value to be a single number (or a
  single `TRUE`/`FALSE`); `NULL`, `NA` and `numeric(0)` are errors. The R glue checks
  every element of a settings list again before reading it, so a list edited by hand
  gives an error and not a crash. Python's `DistanceConfig`, `LossConfig`,
  `CompetitionStepConfig` and `CompetitionTerminationConfig` give the same message for
  `None`, a list or NaN when they are used (they raised a bare `TypeError` before).
  Infinite values are still passed to the library, which rejects them where they are not
  allowed.
- **`pairwise_ranking_from_matrix` (R): the `n_alts` argument is removed.** The size now
  comes from the matrix, as in Python; `n_alts` larger than the matrix made the library
  read past it. The matrix must be square. R and Python both reject entries other than
  -1, 0 and 1 (they were cast to the C enum unchecked).
- **R glue.** Counts and buffer sizes are checked against the `int` range before they are
  passed to the C API. The Voronoi routine checks the length of `n_sites` and frees its C
  memory if R fails while building the result.
- **Tests.** `r/tests/testthat/test_malformed_input.R` and
  `python/tests/test_malformed_input.py` cover the same cases in both languages.

#### Unregistered stream name in a random tie-break (review findings S03b-001, S04f-002)

- **A stream name that is not registered aborted R or Python.** With
  `tie_break = "random"` and a `StreamManager` that has registered names, a name outside
  that set threw a C++ exception through the C API and killed the process (exit 134), even
  when there was no tie. This affected `plurality_one_winner`, `borda_one_winner`,
  `borda_ranking`, `antiplurality_one_winner`, `scoring_rule_one_winner`, `rank_by_scores`
  and `pairwise_ranking_from_matrix` in R and Python (`scs_plurality_one_winner`,
  `scs_borda_one_winner`, `scs_borda_ranking`, `scs_antiplurality_one_winner`,
  `scs_scoring_rule_one_winner`, `scs_rank_by_scores` and
  `scs_pairwise_ranking_from_matrix` in the C API). They now return
  `SCS_ERROR_INVALID_ARGUMENT` with a message that names the stream and says to register
  it or use a registered name; R stops with that error and Python raises
  `SCSInvalidArgumentError`.
- **Tests.** New tests in `test_c_api.cpp`, `test_tie_break_streams.R` and
  `test_tie_break_streams.py` run all seven functions with a real `StreamManager`: an
  unregistered name gives the error, and a registered name breaks a real tie, picks one of
  the tied alternatives, and repeats with the same seed.
- **Docs.** The R and Python help for `StreamManager` `register` now says that registered
  names apply to every function that takes a stream name, that any other name gives an
  error, and that any name is accepted when none are registered.

#### Unregistered stream name: the error now says how to fix it

- **The message named the stream but gave no fix.** `StreamManager::get_stream` and
  `reset_stream` said `stream name not in registered set (typo?): "typo"`. They now say
  `StreamManager: the stream name "typo" is not registered. Register the name on the
  StreamManager first, or pass a stream name that is already registered.` This reaches
  R and Python through the draw methods, `reset_stream`, the profile generators and
  `draw_voters`.
- **Tests.** `test_prng.cpp` and `test_c_api.cpp` check the new message from the core
  and from the C API; `test_stream_name_errors.R` and `test_stream_name_errors.py` check
  it from R and Python.

#### Python could freeze when it cleaned up a library object

- **Garbage collection could freeze Python forever.** cffi looks up a C function the
  first time it is used, while holding a lock that the same thread cannot take twice.
  `StreamManager`, `Profile`, `Winset`, `CompetitionTrace` and `CompetitionExperiment`
  used their `*_destroy` function for the first time in `__del__`. When garbage
  collection ran one of those `__del__` methods during another cffi lookup, Python waited
  on the lock forever. The loader now looks up the five destroy functions at import.
  Objects closed with `with` were not affected. R is not affected: its clean-up runs in C.
- **Tests.** `test_cleanup_no_freeze.py` runs in a separate Python process with a time
  limit: it holds cffi's lock and drops the last reference to a `StreamManager` and a
  `Profile`, and it checks that all five destroy functions are looked up at import. All
  three tests failed before the fix (both objects froze Python).

#### Salience weights in 2D shapes (review findings S02a-001, S02b-001, S02b-003)

- **Equal non-unit weights gave shapes of the wrong size.** With Euclidean distance and
  equal weights (w, w), `level_set_2d` and the winset preferred-to sets built a circle of
  radius r (the weighted distance) instead of r / w, so weights (2, 2) gave curves twice the
  true size and (0.5, 0.5) half. This affected `level_set_2d`, `ic_polygon_2d`,
  `level_set_polygon_2d`, every winset function, `core_2d` and the IC / preferred-region /
  winset plot layers in R and Python. Both copies of the shape logic are replaced by one
  builder, `level_set_at_distance_2d`, used by `level_set_2d` and the winset code.
- **A zero salience weight aborted R or Python.** A weight of 0 made the winset code build
  polygons with Inf/NaN vertices, and CGAL/GMP killed the process (SIGFPE). Functions that
  build a bounded 2D shape (`level_set_2d`, `ic_polygon_2d`, `winset_2d` and its weighted,
  veto and petal variants, `core_2d`, `uncovered_set_boundary_2d`, `heart_boundary_2d`) now
  reject a weight that is not finite and > 0 with an error that names the weight. A weight
  of 0 still turns a dimension off in distance-only functions (Convention B). Shapes whose
  semi-axes r / w overflow are rejected too.
- **NaN/Inf input aborted R or Python in Voronoi and winset point queries.**
  `scs_voronoi_cells_2d`, `scs_voronoi_cells_2d_size`, `scs_voronoi_cells_2d_heap` and
  `scs_winset_contains_point_2d` now return `SCS_ERROR_INVALID_ARGUMENT` for non-finite
  sites, bounding-box limits or query points instead of passing them to CGAL.

#### Non-Euclidean overlay guard on `animate_competition_canvas()`

- `ic_dist_config`, `winset_dist_config`, and `voronoi_dist_config` now default to the
  distance configuration the trace was actually run under (`scs_competition_trace_dist_config`),
  instead of silently defaulting to Euclidean regardless of the trace's real metric.
- `compute_voronoi=TRUE`/`True` now raises a clear error whenever the trace's own metric is
  not Euclidean with uniform salience, even if the caller passed a Euclidean
  `voronoi_dist_config` — Voronoi candidate regions are only valid relative to the metric the
  competition actually ran under. Closes the "non-Euclidean overlay guard" follow-up item.

#### Application service layer (Python, nontechnical-user-release)

- **`run_spatial_voting_mvp()`** (Python): single serializable entry point for the
  "explore a spatial voting scenario and export a figure" MVP workflow — loads a
  bundled scenario or manually entered voters, computes a majority or supermajority
  winset, and optionally draws Pareto set / indifference curve / preferred-region
  overlays. Request and response are plain JSON-serializable dicts for a hosted web
  front end. Python-only by design: see
  `docs/architecture/application_service_layer.md` for why this does not require an
  R-side port. Tests in `test_service.py`.

#### Hosted Shiny for Python MVP app (nontechnical-user-release)

- **`app/app.py`**: a Shiny for Python app implementing the single
  nontechnical-user workflow ("explore a spatial voting scenario and export
  a figure") via `run_spatial_voting_mvp()` and
  `plots.render_spatial_voting_html()`. Verified end to end with a real
  browser: scenario selection, manual voter entry, majority/supermajority
  rules, Pareto/IC overlays, error handling, and HTML export all work. Not
  yet deployed to a public host or user-tested; see
  `docs/architecture/hosted_mvp_design.md`.
- **`plots.render_spatial_voting_html()`** (Python): returns the same
  self-contained HTML `save_plot()` writes to disk, as an in-memory string,
  for embedding in a running process. `save_plot()` now calls this
  internally instead of duplicating the HTML-building logic. Tests in
  `test_plots.py`.
- `app/Dockerfile`, `app/requirements.txt`, `app/tests/test_app.py`: local
  container build and smoke tests for the app layer.

#### Malformed bundled scenario data

- Two bundled scenarios, `fiorina_plott_a_p_s_r1978_series1` and
  `fiorina_plott_a_p_s_r1978_series3`, shipped with scalar fields (`n_voters`,
  `n_dimensions`, `decision_rule`, `name`, `description`, `source`) and every
  voter coordinate wrapped in singleton arrays (an un-auto-unboxed jsonlite
  export), crashing `load_scenario()` in both R (`"argument is not a
  matrix"`) and Python (`TypeError`) instead of loading. Found via live
  testing of the hosted MVP app. Fixed both the Python (`python/src/socialchoicelab/data/scenarios/`)
  and R (`r/inst/extdata/scenarios/`) copies of these files; both now load
  cleanly like the other 32 bundled scenarios. Added a regression test in
  both languages that loads every bundled scenario.

#### Package version metadata

- R `DESCRIPTION` and Python `pyproject.toml`/`__version__` were still reading `0.2.0`
  after the `v0.3.0` tag was cut. Bumped both to `0.3.0` to match the tag so installed
  package metadata reports the version actually released.

---

## [0.3.0] — 2026-03-17

### Added

#### Candidate competition engine (Layer 7)
- Multi-candidate spatial competition engine with synchronous round updates and full trace recording.
- Competitor strategies: Sticker, Hunter, Aggregator, Predator — as introduced by Laver (2005) and extended by Laver & Sergenti (2011).
- Step-size and boundary policies: fixed step, random step, project-to-bounds, stay-put, reflect.
- Electoral evaluation: plurality support assignment with distance-tie breaking; plurality top-k and Hare largest remainder seat conversion.
- Convergence and cycle diagnostics: position-epsilon convergence, rounded-signature cycle detection, no-improvement windows.
- Experiment runner: serial, per-run deterministic via `StreamManager::reset_for_run`; per-run summaries and optional full traces; labeled scenario sweeps.

#### Competition C API (stable at `v0.3.0`)
- Full `scs_competition_*` surface: handle lifecycle, experiment config, voter setup, single-run execution, trace export (positions, seats, votes, strategy kinds).
- Experiment runner C API: batch runs with per-run summaries and optional trace export.

#### R and Python bindings — competition layer
- `CompetitionExperiment`, `CompetitionTrace`, `make_competition_step_config` in both R and Python with full API parity.
- `animate_competition_canvas`: canvas-based animated player with trail modes, fade control, and layout polish. Supersedes the former frame-based `animate_competition_trajectories` helper (**removed** in the static canvas migration; see `[Unreleased]`).
- Voter sampling: `make_voter_sampler` and `draw_voters` in R and Python.

#### Documentation
- `docs/architecture/competition_design.md`: verified citations (Laver 2005, Laver & Sergenti 2011), stream map, and updated status.
- Competition C API declared stable in `docs/architecture/c_api_design.md`.

---

## [0.2.0] — 2026-03-08

### Added

#### Centrality measures — 2026-03-08
- `scs_marginal_median_2d`: coordinate-wise median of voter ideal points (issue-by-issue median voter; Black 1948). Exposed in C API, R (`.Call()`), and Python (`cffi`).
- `scs_centroid_2d`: coordinate-wise arithmetic mean (barycenter / centre of mass). Exposed in C API, R, and Python.
- `scs_geometric_mean_2d`: coordinate-wise geometric mean (`exp(mean(log(xᵢ)))`). Requires strictly positive coordinates; returns `SCS_ERROR_INVALID_ARGUMENT` with a descriptive message for non-positive inputs (e.g., NOMINATE-scale data). Exposed in C API, R, and Python.
- `layer_centroid()`: Plotly diamond marker layer for the centroid, in R and Python.
- `layer_marginal_median()`: Plotly cross marker layer for the marginal median, in R and Python.
- 27 new tests across C++ (`test_centrality.cpp`), R (`test_geometry.R`), and Python (`test_b5.py`, `test_plots.py`).

#### User-facing documentation — 2026-03-08
- `r/inst/doc/spatial_voting.html`: pre-rendered R vignette covering voter ideal points, StreamManager, majority preference, winsets, Copeland/Condorcet, centrality, ordinal profiles, voting rules, built-in scenarios, and the full visualization layer. All code shown with `eval = FALSE` (no compiled library needed for rendering).
- `python/README.md`: expanded to a full getting-started guide with a quick-start code block covering all major API areas and a module reference table.
- 5 new Roxygen man pages: `centroid_2d.Rd`, `geometric_mean_2d.Rd`, `marginal_median_2d.Rd`, `layer_centroid.Rd`, `layer_marginal_median.Rd`.

#### Visualization layer (C10–C13) — 2026-03-07/08
- `plot_spatial_voting()`: base interactive Plotly figure for voter ideal points and alternatives; auto-computes 12%-padded axis ranges; `xlim`/`ylim` override.
- `layer_winset()`, `layer_uncovered_set()`: accept either a pre-computed object or `voters` + `sq` for auto-compute.
- `layer_ic()`: individual voter indifference curves (circles centred at ideal points, radius = distance to SQ); `color_by_voter` flag; dotted-dash style.
- `layer_preferred_regions()`: filled voter-preferred-to-SQ circles; `color_by_voter` flag.
- `layer_convex_hull()`, `layer_yolk()` (approximate; see Known Issues): geometry layers.
- `save_plot()`: HTML export (`htmlwidgets::saveWidget()` / `fig.write_html()`); image export via `plotly::save_image()` / `fig.write_image()`.
- `finalize_plot()`: applies `zorder`-based layer stacking and legend layout.
- `scl_palette(name, n, alpha)`: colorblind-safe palette utility. Available themes: `dark2`, `set2`, `okabe_ito`, `paired`, `bw`.
- `scl_theme_colors(layer_type, theme)`: canonical color for a named layer type from the active theme.
- All `layer_*()` functions accept a `theme=` argument (default `"dark2"`).
- Full test coverage in `test_plots.R`, `test_palette.R` (R) and `test_plots.py`, `test_palette.py` (Python).

#### Built-in scenarios (C13.A) — 2026-03-07
- 33 canonical spatial voting scenarios in JSON, bundled in R (`inst/extdata/scenarios/`) and Python (`src/socialchoicelab/data/scenarios/`).
- `load_scenario(name)` and `list_scenarios()` in both languages.

#### R and Python bindings (B0–B9) — 2026-03-07
- Full R package (`r/`) with `.Call()` → C ABI bindings for all geometry, aggregation, profile, voting rules, social rankings, and visualization functions. No C++ compilation in the package; links against pre-built `libscs_api`.
- Full Python package (`python/`) with `cffi` ABI-mode bindings for the same surface. `_loader.py` discovers `libscs_api` via `SCS_LIB_PATH`.
- R exception hierarchy: `SCSError`, `SCSInvalidArgumentError`, `SCSBufferError`, `SCSInternalError`, `SCSOutOfMemoryError`.
- Python exception hierarchy mirrors R.
- CI: single `.github/workflows/ci.yml` with separate jobs for C++ (Ubuntu + macOS), R, and Python.

#### C API extensions (C1–C9) — 2026-03-05/07
- **C1** — Majority / pairwise: `scs_majority_prefers_2d`, `scs_pairwise_matrix_2d`, `scs_weighted_majority_prefers_2d`.
- **C2** — Winset opaque handle: `SCS_Winset*` lifecycle (create/destroy/clone), `scs_winset_is_empty`, `scs_winset_contains_point_2d`, `scs_winset_bbox_2d`, `scs_winset_boundary_size_2d`, `scs_winset_sample_boundary_2d`, boolean ops (union/intersection/difference/symmetric_difference).
- **C3** — Yolk: `SCS_Yolk2d` POD struct, `scs_yolk_2d` (LP-yolk approximation; labelled as such).
- **C4** — Geometry: Copeland scores/winner, Condorcet winner (finite), core detection, discrete/continuous uncovered set and Heart.
- **C5** — Profile opaque handle: `SCS_Profile*` lifecycle, `scs_profile_build_spatial`, `scs_profile_from_utility_matrix`, `scs_profile_impartial_culture`, `scs_profile_uniform_spatial`, `scs_profile_gaussian_spatial`.
- **C6** — Voting rules: plurality, Borda, anti-plurality, approval (spatial + top-k), generic scoring rule; all with scores, all-winners, and one-winner variants.
- **C7** — Social rankings: `scs_rank_by_scores`, `scs_pairwise_ranking`, `scs_pareto_set`, `scs_has_condorcet_winner_profile`, `scs_condorcet_winner_profile`, `scs_is_condorcet_consistent`, `scs_is_majority_consistent`, `scs_is_selected_by_majority_consistent_rules`.
- **C8** — Non-finite input validation: all double inputs validated for finiteness at the C API boundary; `SCS_ERROR_INVALID_ARGUMENT` + message on NaN/Inf.
- **C9** — Docs: `docs/architecture/c_api_design.md` updated with all types, lifecycle contracts, function signatures, mapping table, and usage examples.
- Version constants `SCS_API_VERSION_MAJOR/MINOR/PATCH` (0.1.0) and `scs_api_version()`.

#### Profiles & Aggregation (Layers 4–5) — 2026-03-06
- `Profile` struct (`n_voters`, `n_alts`, `rankings`): 0-indexed preference rankings over alternatives, most preferred first.
- `build_spatial_profile`, `profile_from_utility_matrix`, `is_well_formed`.
- Synthetic generators: `uniform_spatial_profile`, `gaussian_spatial_profile`, `impartial_culture` (Fisher-Yates).
- `TieBreak` enum (`kRandom`, `kSmallestIndex`).
- Positional voting rules: plurality, Borda (+ `borda_ranking`), anti-plurality, generic scoring rule; each with `*_scores`, `*_all_winners`, `*_one_winner`.
- Approval voting: `approval_scores_spatial` / `approval_scores_topk` and corresponding winner functions.
- `rank_by_scores`, `pairwise_ranking`, `pareto_set`, Condorcet/majority consistency checks.
- 100 unit and integration tests; `docs/architecture/aggregation_design.md`.

#### Geometry Layer 3 — 2026-03-05/06
- CGAL EPEC/EPIC kernel integration; exact 2D type layer (`Point2E`, `Segment2E`, `Polygon2E`).
- `convex_hull_2d`, majority preference, pairwise matrix, weighted majority.
- Winset (continuous exact), weighted winset, veto-player winset, boolean winset ops.
- Yolk and yolk radius (LP-yolk approximation via directional sampling + subgradient descent).
- Covering relation, discrete uncovered set, continuous uncovered set boundary.
- Condorcet winner (finite), spatial core detection, Copeland scores/winner.
- Heart (finite, iterated fixed-point) and Heart boundary (continuous, grid approximation).
- 250+ unit and integration tests; `docs/architecture/geometry_design.md`.

#### c_api minimal — 2026-03-05
- `include/scs_api.h` and `src/c_api/scs_api.cpp`: initial C ABI surface for distance, loss, utility, level sets, convex hull, and `SCS_StreamManager`.
- 35 GTest cases; `docs/architecture/c_api_design.md`.

### Changed

#### 2026-03-08
- **Citations corrected** in `aggregation_design.md`: Borda standard year is 1784; Fishburn (1977) claim made conservative (Condorcet winner → also Borda winner for 3 alternatives; converse does not hold); Guilbaud citation updated to English translation (Lazarsfeld & Henry (eds.), MIT Press, 1966, pp. 262–307).
- **C++ standard confirmed**: `CMAKE_CXX_STANDARD 20` retained; no action needed before tagging.
- `r/DESCRIPTION`: `htmlwidgets` added to Suggests; `VignetteBuilder: knitr` restored.
- `r/.Rbuildignore`: dev scripts and `doc/` excluded from built package tarball.

#### 2026-03-06/07
- ROADMAP updated to reflect completed milestones and deferred known issues (Yolk LP-approximation, Heart grid approximation).

### Known Issues (deferred post-0.2.0)

- **Yolk computation**: `yolk_2d` computes the LP-yolk (smallest circle through limiting median lines), which may differ from the true yolk (Stone & Tovey 1992). Labelled as approximate in `scs_api.h`. Candidate replacement: Gudmundsson & Wong (2019).
- **Heart boundary**: `heart_boundary_2d` is a grid + convex-hull approximation; the continuous Heart has no known exact algorithm. Labelled as approximate in API and docs.

---

When cutting a release, move `[Unreleased]` entries into a new `[Version]` section and add the release date.
