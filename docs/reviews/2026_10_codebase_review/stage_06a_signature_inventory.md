# Stage 6a: signature inventory (R and Python public API)

Model / effort: Haiku 5.5, Stage 6a   Commit: 5e7e355 (code unchanged since 95f1860)
Files reviewed: `$SCR/stage6/r_signatures.csv` (139 rows), `$SCR/stage6/py_signatures.csv` (139 rows), `r/NAMESPACE` (90 export lines), `python/src/socialchoicelab/__init__.py`, plus the source lines needed to judge the flagged defaults (listed under each finding).
Not read: the function bodies in general. This slice compares signatures only; behaviour is slices 6b to 6d.

## Summary

- Every row of both signature files is in the table below: 139 R rows and 139 Python rows. The table has 146 rows: 133 matched pairs, 6 R-only rows and 7 Python-only rows. The Python `StreamManager` row is the target of two R rows (`stream_manager` and `StreamManager$initialize`), so it is counted once on the Python side and appears in two table rows.
- Of the 146 table rows, 74 are the same in both languages (the rest differ in a name, an argument, an order, a default or a function name). Spelling variants that R adds on purpose (`line_colour`, `fill_colour`) and `NULL` against `None` are not counted as differences.
- New findings: 4 (S06a-001 P1 defaults, S06a-002 P1 argument order, S06a-003 P2 one-language-only items, S06a-004 P3 function names). Stage 5 already reported the argument-name, loss-default and `k`-encoding differences (S05a-009, S05c-002, S05c-003, S05c-005, S05d-005), so they are cited, not counted again.
- The most important new point is that R and Python defaults differ for `level_set_1d` (`weight`), `plot_utility_surface` and `animate_competition_canvas` (`width`, `height`). A call that works in R with its defaults can fail in Python, or draw a different size.
- The Python `DistanceConfig`, `LossConfig`, `VoterSamplerConfig` classes and the R `save_competition_canvas` function have no counterpart in the other language. R's `$clone()` methods come from R6 and have no Python counterpart.
- Earlier P0/P1 findings that no test could catch: not counted in this slice (6a has no test table). Stage 6b to 6d produce that count.

## Method

- `$SCR/stage6a/build_table.py` matches the R rows to the Python rows by name (R `$` becomes Python `.`, R6 `initialize` becomes the Python class name, and a fixed map covers the renamed functions). It asserts that every row of both files is used.
- `$SCR/stage6a/compare.py` compares argument names, argument order and default values for each matched pair. It writes `$SCR/stage6a/rows.json`.
- `$SCR/stage6a/make_md.py` writes the table below. Each difference carries a tag: the Stage 5 ID where Stage 5 already reported it, or a new S06a ID.
- Checks: every NAMESPACE export (90 lines) has a row in the R signature file; every name exported from `socialchoicelab/__init__.py` has a row in the Python signature file, except the five exception classes (`SCSError`, `SCSInvalidArgumentError`, `SCSInternalError`, `SCSBufferTooSmallError`, `SCSOutOfMemoryError`), which `sigs.py` does not list. R has no exception classes of this kind, so this is a language-style difference and not a finding.
- Default values are compared after normalising R and Python spellings (`NULL` and `None`, `TRUE` and `True`, `1L` and `1`, `c(...)` and tuples). The script's default comparison is a first pass: I read each flagged default by hand and the notes in the table reflect that reading.
- No R or Python process was run in this slice. The signature files were read as prepared; the defaults that depend on a run (the `dist_config` question) are left to 6b.

## Findings

### S06a-001 [P1, confirmed] Default values differ for three functions (level_set_1d, plot_utility_surface, animate_competition_canvas)
- **Where:** R `r/R/functions.R:111` (`level_set_1d`, `weight = 1.0`), Python `python/src/socialchoicelab/_functions.py:171` (`level_set_1d`, `weight` has no default); R `r/R/functions.R:432` (`plot_utility_surface`, `width = NULL`, `height = NULL`), Python `python/src/socialchoicelab/plots.py:1655` (`width=700`, `height=580`); R `r/R/competition_canvas.R:415` (`animate_competition_canvas`, `width = NULL`, `height = NULL`), Python `python/src/socialchoicelab/plots.py:730` (`width=900`, `height=800`).
- **What:** `level_set_1d(ideal, utility_level)` runs in R with weight 1 and fails in Python with a missing-argument error. The two plot functions use automatic size in R and fixed sizes in Python, so the same call draws a different figure. The Stage 5 report left the `weight` default for Stage 6 (`stage_05c_python_infra.md`, table row for `level_set_1d`).
- **Failure scenario:** A script that calls `level_set_1d(0.5, 1, -1.5)` (three arguments, weight omitted) works in R and raises `TypeError` in Python. `plot_utility_surface` with no size gives a 700 by 580 figure in Python and an automatically sized figure in R. Source for the signatures: `py_signatures.csv` and `r_signatures.csv` rows of these three functions.
- **Suggested fix:** Give `weight` the same default in both languages (owner decision: 1 is the R value). Choose one size rule for the two plot functions and apply it in both languages.
- **Also affects:** the plot size is a 6c and 6d topic (plot data and canvas tests).

### S06a-002 [P1, confirmed] Positional argument order differs for weighted_winset_2d and winset_with_veto_2d (new), and for three functions already reported
- **Where:** R `r/R/winset.R:183` (`weighted_winset_2d`: `status_quo, voter_ideals, weights, threshold, dist_config, n_samples`), Python `python/src/socialchoicelab/_winset.py:315` (`weights, dist_config, threshold, num_samples`); R `r/R/winset.R:221` (`winset_with_veto_2d`: `..., veto_ideals, dist_config, k, n_samples`), Python `_winset.py:365` (`..., dist_config, veto_ideals_xy, k, num_samples`). Already reported: `profile_uniform_spatial` and `profile_gaussian_spatial` (`r/R/profile.R:184`, `:219`; S05a-009), `uncovered_set_boundary_2d` (S05c-003).
- **What:** A positional call put the same value into a different argument in each language.
- **Failure scenario:** `weighted_winset_2d(sq, V, w, 0.6, cfg)` in R sets `threshold = 0.6` and `dist_config = cfg`. In Python the same call binds `0.6` to `dist_config` and raises `AttributeError` (the example from S05d-005). `winset_with_veto_2d` has the same kind of mismatch; I did not run a positional call to it.
- **Suggested fix:** Use one argument order in both languages (S05a-009 asks for one order per parameter).
- **Also affects:** Stage 5 S05a-009 and S05d-005 cover the names of the same functions; this finding covers the positions only.

### S06a-003 [P2, confirmed] Functions, classes and arguments that exist in one language only
- **Where:** R only: `save_competition_canvas` (`r/R/competition_canvas.R:784`); the R6 `$clone()` methods of `CompetitionExperiment`, `CompetitionTrace`, `Profile`, `StreamManager` and `Winset` (generated by R6, so not written in the package). Python only: `save_utility_surface` (`python/src/socialchoicelab/plots.py:1758`), `render_spatial_voting_html` (`plots.py:1552`), `run_spatial_voting_mvp` (`python/src/socialchoicelab/service.py:199`), `new_err_buf` (`python/src/socialchoicelab/_error.py`, not exported from `__init__.py`), the classes `DistanceConfig` (`_types.py:54`), `LossConfig` (`_types.py:80`) and `VoterSamplerConfig` (`_profile.py:375`). Argument only in Python: `path` and `payload_path` of `animate_competition_canvas` (`plots.py:730`); R saves through a separate `save_competition_canvas(widget, path)`.
- **What:** R and Python offer different public surfaces. R has constructor functions (`make_dist_config`, `make_loss_config`, `make_voter_sampler`) where Python has classes too, and R has no save function for the Python `save_utility_surface`.
- **Failure scenario:** A Python script that builds `DistanceConfig(...)` as a typed object has no R object of that name to port to; the R equivalent is `make_dist_config(...)` which returns a list. The R6 `$clone()` methods are a separate issue: `stage_05b_r_c_glue.md` (notes section, the `sm$clone()` example) shows that a clone of `StreamManager`, `Profile` or `Winset` shares one external pointer with the original.
- **Suggested fix:** Decide for each item whether it is intended in one language only (owner); for the rest, add the counterpart. For the R6 clone methods, see the 5b note; a `cloneable = FALSE` or an explicit clone method fixes the shared pointer.
- **Also affects:** `run_spatial_voting_mvp` is the Python service layer for a nontechnical-user release (per the `__init__.py` comment); it may be intended to stay Python-only (open question 3).

### S06a-004 [P3, confirmed] The same job has different function names
- **Where:** `r/R/social.R:227` (`stream_manager`) against Python `StreamManager`; `r/R/profile.R:71` (`Profile$clone_profile`) and `r/R/winset.R:80` (`Winset$clone_winset`) against Python `Profile.clone` and `Winset.clone`; R `make_competition_engine_config`, `make_competition_step_config`, `make_competition_termination_config` against Python classes `CompetitionEngineConfig`, `CompetitionStepConfig`, `CompetitionTerminationConfig`. R6 `initialize` methods against Python class constructors are listed for completeness; they are the same constructor in each language and not a finding.
- **What:** The name of the same operation differs. The defaults of the three competition config constructors match in value (the `step_config` and `termination` defaults are constructed objects in R and `<factory>` in Python).
- **Failure scenario:** A script that calls `clone_winset()` in R has no Python method of that name; the Python call is `clone()`.
- **Suggested fix:** Use one name per job in both languages (the project rule on identical names). Naming is P3 unless a name hides a difference in behaviour.
- **Also affects:** none beyond the names.

## Not findings yet (open for 6b)

- **`dist_config` default written differently.** Most R functions default `dist_config` to `make_dist_config()` (for example `calculate_distance`, `winset_2d`, `profile_build_spatial`), and Python defaults to `None`. In Python `None` becomes `DistanceConfig()` with unit weights of the right length (`_functions.py:94` and the same pattern in the other functions). In R, `make_dist_config()` has `n_dims = 2`. The two agree for 2D calls and may disagree for 1D calls where R defaults to `n_dims = 1` (`ic_interval_1d`, `competition_run`). Not run here; 6b should check the 1D and 2D calls. The R canvas functions treat `dist_config = NULL` as a different path (`r/R/spatial_voting_canvas.R:261`, a local Euclidean circle; owner question Q13, 6c).

## Open questions for the owner

1. `level_set_1d`: should `weight` default to 1 in Python as it does in R (S06a-001)?
2. Plot size: should `plot_utility_surface` and `animate_competition_canvas` use the same default size in both languages, and which one (S06a-001)?
3. Is `run_spatial_voting_mvp` (and `render_spatial_voting_html`) meant to stay Python-only? Is `save_utility_surface` meant to have an R counterpart (S06a-003)?
4. `new_err_buf` is a public name in `_error.py` but is not exported from `__init__.py`. Is it internal?
5. Are the five Python exception classes listed in `__init__.py` meant to have an R counterpart? I treated them as language style, not as findings.

## Contracts this layer provides

Not applicable: 6a is an inventory of signatures and does not define new contracts.

## Findings map

Not applicable to 6a (see the brief: the findings map is for 6b to 6d).

## Tests in one language only

Not applicable to 6a (see the brief: 6b to 6d).

## Signature inventory

Rows are in the order of the R signature file, then the Python-only rows. "Tag" gives the Stage 5 ID (for example S05a-009) or the new ID of this slice. Defaults marked "open for 6b" are the `dist_config` case above.

| R name | Python name | R arguments | Python arguments | Difference | Tag |
|---|---|---|---|---|---|
| `animate_competition_canvas` | `animate_competition_canvas` | `trace`, `voters`, `competitor_names`, `title`, `theme`, `width`, `height`, `trail`, `trail_length`, `dim_names`, `overlays`, `compute_ic`, `ic_loss_config`, `ic_dist_config`, `ic_num_samples`, `ic_max_curves`, `compute_winset`, `winset_dist_config`, `winset_k`, `winset_num_samples`, `winset_max`, `compute_voronoi`, `voronoi_dist_config` | `trace`, `voters`, `competitor_names`, `title`, `theme`, `width`, `height`, `trail`, `trail_length`, `dim_names`, `overlays`, `path`, `compute_ic`, `ic_loss_config`, `ic_dist_config`, `ic_num_samples`, `ic_max_curves`, `compute_winset`, `winset_dist_config`, `winset_k`, `winset_num_samples`, `winset_max`, `compute_voronoi`, `voronoi_dist_config`, `payload_path` | Arguments only in Python: `path`, `payload_path`. Default `width`: R `NULL`, Python `900`. Default `height`: R `NULL`, Python `800`. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S06a-003, S06a-001, S05c-005 |
| `antiplurality_all_winners` | `antiplurality_all_winners` | `profile` | `profile` | Same. |  |
| `antiplurality_one_winner` | `antiplurality_one_winner` | `profile`, `tie_break`, `stream_manager`, `stream_name` | `profile`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `antiplurality_scores` | `antiplurality_scores` | `profile` | `profile` | Same. |  |
| `approval_all_winners_spatial` | `approval_all_winners_spatial` | `alts`, `voter_ideals`, `threshold`, `dist_config` | `alt_xy`, `voter_ideals_xy`, `threshold`, `dist_config` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009 |
| `approval_all_winners_topk` | `approval_all_winners_topk` | `profile`, `k` | `profile`, `k` | Same. |  |
| `approval_scores_spatial` | `approval_scores_spatial` | `alts`, `voter_ideals`, `threshold`, `dist_config` | `alt_xy`, `voter_ideals_xy`, `threshold`, `dist_config` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009 |
| `approval_scores_topk` | `approval_scores_topk` | `profile`, `k` | `profile`, `k` | Same. |  |
| `borda_all_winners` | `borda_all_winners` | `profile` | `profile` | Same. |  |
| `borda_one_winner` | `borda_one_winner` | `profile`, `tie_break`, `stream_manager`, `stream_name` | `profile`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `borda_ranking` | `borda_ranking` | `profile`, `tie_break`, `stream_manager`, `stream_name` | `profile`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `borda_scores` | `borda_scores` | `profile` | `profile` | Same. |  |
| `calculate_distance` | `calculate_distance` | `ideal`, `alt`, `dist_config` | `ideal_point`, `alt_point`, `dist_config` | Arguments only in R: `ideal`, `alt`. Arguments only in Python: `ideal_point`, `alt_point`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009 |
| `centroid_2d` | `centroid_2d` | `voter_ideals` | `voter_ideals_xy` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. | S05a-009 |
| `competition_run` | `competition_run` | `competitor_positions`, `strategy_kinds`, `voter_ideals`, `competitor_headings`, `dist_config`, `engine_config`, `stream_manager` | `competitor_positions`, `strategy_kinds`, `voter_ideals`, `competitor_headings`, `dist_config`, `engine_config`, `stream_manager` | Default `dist_config` written differently (R `make_dist_config(n_dims = 1L)`, Python `None`); effective default not compared here, open for 6b. Default `engine_config`: R `make_competition_engine_config()`, Python `None`. | S05a-005 |
| `competition_run_experiment` | `competition_run_experiment` | `competitor_positions`, `strategy_kinds`, `voter_ideals`, `competitor_headings`, `dist_config`, `engine_config`, `master_seed`, `num_runs`, `retain_traces` | `competitor_positions`, `strategy_kinds`, `voter_ideals`, `competitor_headings`, `dist_config`, `engine_config`, `master_seed`, `num_runs`, `retain_traces` | Default `dist_config` written differently (R `make_dist_config(n_dims = 1L)`, Python `None`); effective default not compared here, open for 6b. Default `engine_config`: R `make_competition_engine_config()`, Python `None`. | S05a-005 |
| `CompetitionExperiment.initialize` | `CompetitionExperiment` | `ptr` | `ptr` | Different function name (R `CompetitionExperiment.initialize`, Python `CompetitionExperiment`). | S06a-004 |
| `CompetitionExperiment.dims` | `CompetitionExperiment.dims` | (none) | (none) | Same. |  |
| `CompetitionExperiment.summary` | `CompetitionExperiment.summary` | (none) | (none) | Same. |  |
| `CompetitionExperiment.mean_final_vote_shares` | `CompetitionExperiment.mean_final_vote_shares` | (none) | (none) | Same. |  |
| `CompetitionExperiment.mean_final_seat_shares` | `CompetitionExperiment.mean_final_seat_shares` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_round_counts` | `CompetitionExperiment.run_round_counts` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_termination_reasons` | `CompetitionExperiment.run_termination_reasons` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_terminated_early_flags` | `CompetitionExperiment.run_terminated_early_flags` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_final_vote_shares` | `CompetitionExperiment.run_final_vote_shares` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_final_seat_shares` | `CompetitionExperiment.run_final_seat_shares` | (none) | (none) | Same. |  |
| `CompetitionExperiment.run_final_positions` | `CompetitionExperiment.run_final_positions` | (none) | (none) | Same. |  |
| `CompetitionTrace.initialize` | `CompetitionTrace` | `ptr` | `ptr` | Different function name (R `CompetitionTrace.initialize`, Python `CompetitionTrace`). | S06a-004 |
| `CompetitionTrace.dims` | `CompetitionTrace.dims` | (none) | (none) | Same. |  |
| `CompetitionTrace.termination` | `CompetitionTrace.termination` | (none) | (none) | Same. |  |
| `CompetitionTrace.round_positions` | `CompetitionTrace.round_positions` | `round` | `round_index` | Arguments only in R: `round`. Arguments only in Python: `round_index`. | S05a-009 |
| `CompetitionTrace.final_positions` | `CompetitionTrace.final_positions` | (none) | (none) | Same. |  |
| `CompetitionTrace.round_vote_shares` | `CompetitionTrace.round_vote_shares` | `round` | `round_index` | Arguments only in R: `round`. Arguments only in Python: `round_index`. | S05a-009 |
| `CompetitionTrace.round_seat_shares` | `CompetitionTrace.round_seat_shares` | `round` | `round_index` | Arguments only in R: `round`. Arguments only in Python: `round_index`. | S05a-009 |
| `CompetitionTrace.round_vote_totals` | `CompetitionTrace.round_vote_totals` | `round` | `round_index` | Arguments only in R: `round`. Arguments only in Python: `round_index`. | S05a-009 |
| `CompetitionTrace.round_seat_totals` | `CompetitionTrace.round_seat_totals` | `round` | `round_index` | Arguments only in R: `round`. Arguments only in Python: `round_index`. | S05a-009 |
| `CompetitionTrace.final_vote_shares` | `CompetitionTrace.final_vote_shares` | (none) | (none) | Same. |  |
| `CompetitionTrace.final_seat_shares` | `CompetitionTrace.final_seat_shares` | (none) | (none) | Same. |  |
| `CompetitionTrace.strategy_kinds` | `CompetitionTrace.strategy_kinds` | (none) | (none) | Same. |  |
| `CompetitionTrace.dist_config` | `CompetitionTrace.dist_config` | (none) | (none) | Same. |  |
| `condorcet_winner_2d` | `condorcet_winner_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `condorcet_winner_profile` | `condorcet_winner_profile` | `profile` | `profile` | Same. |  |
| `convex_hull_2d` | `convex_hull_2d` | `points` | `points` | Same. |  |
| `copeland_scores_2d` | `copeland_scores_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `copeland_winner_2d` | `copeland_winner_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `core_2d` | `core_2d` | `voter_ideals`, `dist_config`, `k` | `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `distance_to_utility` | `distance_to_utility` | `distance`, `loss_config` | `distance`, `loss_config` | Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). | S05c-002 |
| `draw_voters` | `draw_voters` | `n`, `sampler`, `stream_manager`, `stream_name`, `n_dims` | `n`, `sampler`, `stream_manager`, `stream_name`, `n_dims` | Same. |  |
| `geometric_mean_2d` | `geometric_mean_2d` | `voter_ideals` | `voter_ideals_xy` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. | S05a-009 |
| `has_condorcet_winner_2d` | `has_condorcet_winner_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `has_condorcet_winner_profile` | `has_condorcet_winner_profile` | `profile` | `profile` | Same. |  |
| `ic_interval_1d` | `ic_interval_1d` | `ideal`, `reference_x`, `loss_config`, `dist_config` | `ideal`, `reference_x`, `loss_config`, `dist_config` | Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). Default `dist_config` written differently (R `make_dist_config(n_dims = 1L)`, Python `None`); effective default not compared here, open for 6b. | S05c-002 |
| `ic_polygon_2d` | `ic_polygon_2d` | `ideal_x`, `ideal_y`, `sq_x`, `sq_y`, `loss_config`, `dist_config`, `n_samples` | `ideal_x`, `ideal_y`, `sq_x`, `sq_y`, `loss_config`, `dist_config`, `num_samples` | Arguments only in R: `n_samples`. Arguments only in Python: `num_samples`. Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009, S05c-002 |
| `is_condorcet_consistent` | `is_condorcet_consistent` | `profile`, `alt` | `profile`, `alt_idx` | Arguments only in R: `alt`. Arguments only in Python: `alt_idx`. | S05a-009 |
| `is_majority_consistent` | `is_majority_consistent` | `profile`, `alt` | `profile`, `alt_idx` | Arguments only in R: `alt`. Arguments only in Python: `alt_idx`. | S05a-009 |
| `is_pareto_efficient` | `is_pareto_efficient` | `profile`, `alt` | `profile`, `alt_idx` | Arguments only in R: `alt`. Arguments only in Python: `alt_idx`. | S05a-009 |
| `layer_centroid` | `layer_centroid` | `fig`, `voters`, `color`, `name`, `theme` | `fig`, `voters`, `color`, `name`, `theme` | Same. |  |
| `layer_convex_hull` | `layer_convex_hull` | `fig`, `hull_xy`, `fill_color`, `line_color`, `fill_colour`, `line_colour`, `name`, `theme` | `fig`, `hull_xy`, `fill_color`, `line_color`, `name`, `theme` | Same. |  |
| `layer_ic` | `layer_ic` | `fig`, `voters`, `sq`, `dist_config`, `color_by_voter`, `fill_color`, `line_color`, `line_colour`, `line_width`, `palette`, `voter_names`, `name`, `theme` | `fig`, `voters`, `sq`, `dist_config`, `color_by_voter`, `fill_color`, `line_color`, `line_width`, `palette`, `voter_names`, `name`, `theme` | Same. |  |
| `layer_marginal_median` | `layer_marginal_median` | `fig`, `voters`, `color`, `name`, `theme` | `fig`, `voters`, `color`, `name`, `theme` | Same. |  |
| `layer_preferred_regions` | `layer_preferred_regions` | `fig`, `voters`, `sq`, `dist_config`, `color_by_voter`, `fill_color`, `line_color`, `line_colour`, `palette`, `voter_names`, `name`, `theme` | `fig`, `voters`, `sq`, `dist_config`, `color_by_voter`, `fill_color`, `line_color`, `palette`, `voter_names`, `name`, `theme` | Same. |  |
| `layer_uncovered_set` | `layer_uncovered_set` | `fig`, `boundary_xy`, `fill_color`, `line_color`, `fill_colour`, `line_colour`, `name`, `voters`, `grid_resolution`, `theme` | `fig`, `boundary_xy`, `fill_color`, `line_color`, `name`, `voters`, `grid_resolution`, `theme` | Same. |  |
| `layer_winset` | `layer_winset` | `fig`, `winset`, `fill_color`, `line_color`, `fill_colour`, `line_colour`, `name`, `voters`, `sq`, `dist_config`, `theme` | `fig`, `winset`, `fill_color`, `line_color`, `name`, `voters`, `sq`, `dist_config`, `theme` | Same. |  |
| `layer_yolk` | `layer_yolk` | `fig`, `center_x`, `center_y`, `radius`, `fill_color`, `line_color`, `fill_colour`, `line_colour`, `name`, `theme` | `fig`, `center_x`, `center_y`, `radius`, `fill_color`, `line_color`, `name`, `theme` | Same. |  |
| `level_set_1d` | `level_set_1d` | `ideal`, `weight`, `utility_level`, `loss_config` | `ideal`, `weight`, `utility_level`, `loss_config` | Default `weight`: R `1`, Python has no default (required). Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). | S06a-001, S05c-002 |
| `level_set_2d` | `level_set_2d` | `ideal_x`, `ideal_y`, `utility_level`, `loss_config`, `dist_config` | `ideal_x`, `ideal_y`, `utility_level`, `loss_config`, `dist_config` | Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05c-002 |
| `level_set_polygon_2d` | `level_set_polygon_2d` | `ideal_x`, `ideal_y`, `utility_level`, `loss_config`, `dist_config`, `n_samples` | `ideal_x`, `ideal_y`, `utility_level`, `loss_config`, `dist_config`, `num_samples` | Arguments only in R: `n_samples`. Arguments only in Python: `num_samples`. Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009, S05c-002 |
| `level_set_to_polygon` | `level_set_to_polygon` | `level_set`, `n_samples` | `level_set`, `num_samples` | Arguments only in R: `n_samples`. Arguments only in Python: `num_samples`. | S05a-009 |
| `list_scenarios` | `list_scenarios` | (none) | (none) | Same. |  |
| `load_competition_canvas` | `load_competition_canvas` | `path`, `width`, `height` | `path`, `width`, `height` | Same. |  |
| `load_scenario` | `load_scenario` | `name` | `name` | Same. |  |
| `majority_prefers_2d` | `majority_prefers_2d` | `a`, `b`, `voter_ideals`, `dist_config`, `k` | `point_a_x`, `point_a_y`, `point_b_x`, `point_b_y`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `a`, `b`, `voter_ideals`. Arguments only in Python: `point_a_x`, `point_a_y`, `point_b_x`, `point_b_y`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `make_competition_engine_config` | `CompetitionEngineConfig` | `seat_count`, `seat_rule`, `step_config`, `boundary_policy`, `objective_kind`, `max_rounds`, `termination` | `seat_count`, `seat_rule`, `step_config`, `boundary_policy`, `objective_kind`, `max_rounds`, `termination` | Different function name (R `make_competition_engine_config`, Python `CompetitionEngineConfig`). Default `step_config`: R `make_competition_step_config()`, Python `<factory>`. Default `termination`: R `make_competition_termination_config()`, Python `<factory>`. | S06a-004 |
| `make_competition_step_config` | `CompetitionStepConfig` | `kind`, `fixed_step_size`, `min_step_size`, `max_step_size`, `proportionality_constant`, `jitter` | `kind`, `fixed_step_size`, `min_step_size`, `max_step_size`, `proportionality_constant`, `jitter` | Different function name (R `make_competition_step_config`, Python `CompetitionStepConfig`). | S06a-004 |
| `make_competition_termination_config` | `CompetitionTerminationConfig` | `stop_on_convergence`, `position_epsilon`, `stop_on_cycle`, `cycle_memory`, `signature_resolution`, `stop_on_no_improvement`, `no_improvement_window`, `objective_epsilon` | `stop_on_convergence`, `position_epsilon`, `stop_on_cycle`, `cycle_memory`, `signature_resolution`, `stop_on_no_improvement`, `no_improvement_window`, `objective_epsilon` | Different function name (R `make_competition_termination_config`, Python `CompetitionTerminationConfig`). | S06a-004 |
| `make_dist_config` | `make_dist_config` | `distance_type`, `weights`, `n_dims`, `order_p` | `distance_type`, `salience_weights`, `order_p` | Arguments only in R: `weights`, `n_dims`. Arguments only in Python: `salience_weights`. | S05a-009 |
| `make_loss_config` | `make_loss_config` | `loss_type`, `sensitivity`, `max_loss`, `steepness`, `threshold` | `loss_type`, `sensitivity`, `max_loss`, `steepness`, `threshold` | Default `loss_type`: R `"linear"`, Python `'quadratic'`. Default `threshold`: R `0`, Python `1.0`. | S05c-002 |
| `make_voter_sampler` | `make_voter_sampler` | `kind`, `mean`, `sd`, `lo`, `hi` | `kind`, `mean`, `stddev`, `lo`, `hi` | Arguments only in R: `sd`. Arguments only in Python: `stddev`. Default `kind`: R `c("gaussian", "uniform")`, Python has no default (required). | S05a-009, S05d-005 |
| `marginal_median_2d` | `marginal_median_2d` | `voter_ideals` | `voter_ideals_xy` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. | S05a-009 |
| `normalize_utility` | `normalize_utility` | `utility`, `max_distance`, `loss_config` | `utility`, `max_distance`, `loss_config` | Default `loss_config`: R `make_loss_config()`, Python `None` (Stage 5 S05c-002). | S05c-002 |
| `pairwise_matrix_2d` | `pairwise_matrix_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `pairwise_ranking_from_matrix` | `pairwise_ranking_from_matrix` | `matrix`, `n_alts`, `tie_break`, `stream_manager`, `stream_name` | `pairwise_matrix`, `tie_break`, `stream_manager`, `stream_name` | Arguments only in R: `matrix`, `n_alts`. Arguments only in Python: `pairwise_matrix`. | S05a-009 |
| `pareto_set` | `pareto_set` | `profile` | `profile` | Same. |  |
| `plot_spatial_voting` | `plot_spatial_voting` | `voters`, `alternatives`, `sq`, `voter_names`, `alt_names`, `dim_names`, `title`, `show_labels`, `layer_toggles`, `xlim`, `ylim`, `theme`, `width`, `height` | `voters`, `alternatives`, `sq`, `voter_names`, `alt_names`, `dim_names`, `title`, `show_labels`, `layer_toggles`, `xlim`, `ylim`, `theme`, `width`, `height` | Same. |  |
| `plot_utility_surface` | `plot_utility_surface` | `ideal_x`, `ideal_y`, `dist_config`, `loss_config`, `xlim`, `ylim`, `resolution`, `n_levels`, `axis_labels`, `title`, `width`, `height` | `ideal_x`, `ideal_y`, `dist_config`, `loss_config`, `xlim`, `ylim`, `resolution`, `n_levels`, `axis_labels`, `title`, `width`, `height` | Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `loss_config`: R `make_loss_config("quadratic")`, Python `None` (Stage 5 S05c-002). Default `xlim`: R `c(-3, 3)`, Python `(-3.0, 3.0)`. Default `ylim`: R `c(-3, 3)`, Python `(-3.0, 3.0)`. Default `width`: R `NULL`, Python `700`. Default `height`: R `NULL`, Python `580`. | S05c-002, S06a-001 |
| `plurality_all_winners` | `plurality_all_winners` | `profile` | `profile` | Same. |  |
| `plurality_one_winner` | `plurality_one_winner` | `profile`, `tie_break`, `stream_manager`, `stream_name` | `profile`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `plurality_scores` | `plurality_scores` | `profile` | `profile` | Same. |  |
| `Profile.initialize` | `Profile` | `ptr` | `ptr` | Different function name (R `Profile.initialize`, Python `Profile`). | S06a-004 |
| `Profile.dims` | `Profile.dims` | (none) | (none) | Same. |  |
| `Profile.get_ranking` | `Profile.get_ranking` | `voter` | `voter` | Same. |  |
| `Profile.export` | `Profile.export` | (none) | (none) | Same. |  |
| `Profile.clone_profile` | `Profile.clone` | (none) | (none) | Different function name (R `Profile.clone_profile`, Python `Profile.clone`). | S06a-004 |
| `profile_build_spatial` | `profile_build_spatial` | `alt_xy`, `voter_ideals`, `dist_config` | `alt_xy`, `voter_ideals_xy`, `dist_config` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009 |
| `profile_from_utility_matrix` | `profile_from_utility_matrix` | `utilities`, `n_voters`, `n_alts` | `utilities`, `n_voters`, `n_alts` | Same. |  |
| `profile_gaussian_spatial` | `profile_gaussian_spatial` | `n_voters`, `n_alts`, `mean`, `stddev`, `dist_config`, `stream_manager`, `stream_name` | `n_voters`, `n_alts`, `stream_manager`, `stream_name`, `mean`, `stddev`, `dist_config` | Argument order differs. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S06a-002 |
| `profile_impartial_culture` | `profile_impartial_culture` | `n_voters`, `n_alts`, `stream_manager`, `stream_name` | `n_voters`, `n_alts`, `stream_manager`, `stream_name` | Same. |  |
| `profile_uniform_spatial` | `profile_uniform_spatial` | `n_voters`, `n_alts`, `lo`, `hi`, `dist_config`, `stream_manager`, `stream_name` | `n_voters`, `n_alts`, `stream_manager`, `stream_name`, `lo`, `hi`, `dist_config` | Argument order differs. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S06a-002 |
| `rank_by_scores` | `rank_by_scores` | `scores`, `tie_break`, `stream_manager`, `stream_name` | `scores`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `save_plot` | `save_plot` | `fig`, `path`, `width`, `height` | `fig`, `path`, `width`, `height` | Same. |  |
| `scl_palette` | `scl_palette` | `name`, `n`, `alpha` | `name`, `n`, `alpha` | Same. |  |
| `scl_theme_colors` | `scl_theme_colors` | `layer_type`, `theme` | `layer_type`, `theme` | Same. |  |
| `scoring_rule_all_winners` | `scoring_rule_all_winners` | `profile`, `score_weights` | `profile`, `score_weights` | Same. |  |
| `scoring_rule_one_winner` | `scoring_rule_one_winner` | `profile`, `score_weights`, `tie_break`, `stream_manager`, `stream_name` | `profile`, `score_weights`, `tie_break`, `stream_manager`, `stream_name` | Same. |  |
| `scoring_rule_scores` | `scoring_rule_scores` | `profile`, `score_weights` | `profile`, `score_weights` | Same. |  |
| `scs_version` | `scs_version` | (none) | (none) | Same. |  |
| `stream_manager` | `StreamManager` | `master_seed`, `stream_names` | `master_seed`, `stream_names` | Different function name (R `stream_manager`, Python `StreamManager`). | S06a-004 |
| `StreamManager.initialize` | `StreamManager` | `master_seed`, `stream_names` | `master_seed`, `stream_names` | Different function name (R `StreamManager.initialize`, Python `StreamManager`). | S06a-004 |
| `StreamManager.register` | `StreamManager.register` | `stream_names` | `stream_names` | Same. |  |
| `StreamManager.reset_all` | `StreamManager.reset_all` | `master_seed` | `master_seed` | Same. |  |
| `StreamManager.reset_stream` | `StreamManager.reset_stream` | `stream_name`, `seed` | `stream_name`, `seed` | Same. |  |
| `StreamManager.skip` | `StreamManager.skip` | `stream_name`, `n` | `stream_name`, `n` | Same. |  |
| `StreamManager.uniform_real` | `StreamManager.uniform_real` | `stream_name`, `min`, `max` | `stream_name`, `min`, `max` | Same. |  |
| `StreamManager.normal` | `StreamManager.normal` | `stream_name`, `mean`, `sd` | `stream_name`, `mean`, `stddev` | Arguments only in R: `sd`. Arguments only in Python: `stddev`. | S05a-009 |
| `StreamManager.bernoulli` | `StreamManager.bernoulli` | `stream_name`, `prob` | `stream_name`, `probability` | Arguments only in R: `prob`. Arguments only in Python: `probability`. | S05a-009 |
| `StreamManager.uniform_int` | `StreamManager.uniform_int` | `stream_name`, `min`, `max` | `stream_name`, `min`, `max` | Same. |  |
| `StreamManager.uniform_choice` | `StreamManager.uniform_choice` | `stream_name`, `n` | `stream_name`, `n` | Same. |  |
| `uncovered_set_2d` | `uncovered_set_2d` | `alts`, `voter_ideals`, `dist_config`, `k` | `alt_xy`, `voter_ideals_xy`, `dist_config`, `k` | Arguments only in R: `alts`, `voter_ideals`. Arguments only in Python: `alt_xy`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `uncovered_set_boundary_2d` | `uncovered_set_boundary_2d` | `voter_ideals`, `dist_config`, `grid_resolution`, `k` | `voter_ideals_xy`, `dist_config`, `k`, `grid_resolution` | Arguments only in R: `voter_ideals`. Arguments only in Python: `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `weighted_majority_prefers_2d` | `weighted_majority_prefers_2d` | `a`, `b`, `voter_ideals`, `weights`, `dist_config`, `threshold` | `point_a_x`, `point_a_y`, `point_b_x`, `point_b_y`, `voter_ideals_xy`, `weights`, `dist_config`, `threshold` | Arguments only in R: `a`, `b`, `voter_ideals`. Arguments only in Python: `point_a_x`, `point_a_y`, `point_b_x`, `point_b_y`, `voter_ideals_xy`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S05a-009 |
| `weighted_winset_2d` | `weighted_winset_2d` | `status_quo`, `voter_ideals`, `weights`, `threshold`, `dist_config`, `n_samples` | `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `weights`, `dist_config`, `threshold`, `num_samples` | Argument order differs: R has `threshold` before `dist_config`, Python has `dist_config` before `threshold`. Arguments only in R: `status_quo`, `voter_ideals`, `n_samples`. Arguments only in Python: `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `num_samples`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. | S06a-002, S05a-009 |
| `Winset.initialize` | `Winset` | `ptr` | `ptr` | Different function name (R `Winset.initialize`, Python `Winset`). | S06a-004 |
| `Winset.is_empty` | `Winset.is_empty` | (none) | (none) | Same. |  |
| `Winset.contains` | `Winset.contains` | `x`, `y` | `x`, `y` | Same. |  |
| `Winset.bbox` | `Winset.bbox` | (none) | (none) | Same. |  |
| `Winset.boundary` | `Winset.boundary` | (none) | (none) | Same. |  |
| `Winset.clone_winset` | `Winset.clone` | (none) | (none) | Different function name (R `Winset.clone_winset`, Python `Winset.clone`). | S06a-004 |
| `Winset.union` | `Winset.union` | `other` | `other` | Same. |  |
| `Winset.intersection` | `Winset.intersection` | `other` | `other` | Same. |  |
| `Winset.difference` | `Winset.difference` | `other` | `other` | Same. |  |
| `Winset.symmetric_difference` | `Winset.symmetric_difference` | `other` | `other` | Same. |  |
| `winset_2d` | `winset_2d` | `status_quo`, `voter_ideals`, `dist_config`, `k`, `n_samples` | `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `dist_config`, `k`, `num_samples` | Arguments only in R: `status_quo`, `voter_ideals`, `n_samples`. Arguments only in Python: `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `num_samples`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S05a-009, S05c-005 |
| `winset_with_veto_2d` | `winset_with_veto_2d` | `status_quo`, `voter_ideals`, `veto_ideals`, `dist_config`, `k`, `n_samples` | `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `dist_config`, `veto_ideals_xy`, `k`, `num_samples` | Argument order differs: Python has `veto_ideals_xy` after `dist_config`, R has it before. Arguments only in R: `status_quo`, `voter_ideals`, `veto_ideals`, `n_samples`. Arguments only in Python: `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `veto_ideals_xy`, `num_samples`. Default `dist_config` written differently (R `make_dist_config()`, Python `None`); effective default not compared here, open for 6b. Default `k`: R `"simple"`, Python `-1` (encoding, Stage 5 S05c-005). | S06a-002, S05a-009, S05c-005 |
| `CompetitionExperiment.clone` | `(none)` | `deep` | (none) | Only in R. | S06a-003 |
| `CompetitionTrace.clone` | `(none)` | `deep` | (none) | Only in R. | S06a-003 |
| `Profile.clone` | `(none)` | `deep` | (none) | Only in R. | S06a-003 |
| `save_competition_canvas` | `(none)` | `widget`, `path` | (none) | Only in R. | S06a-003 |
| `StreamManager.clone` | `(none)` | `deep` | (none) | Only in R. | S06a-003 |
| `Winset.clone` | `(none)` | `deep` | (none) | Only in R. | S06a-003 |
| `(none)` | `DistanceConfig` | (none) | `distance_type`, `salience_weights`, `order_p` | Only in Python. | S06a-003 |
| `(none)` | `LossConfig` | (none) | `loss_type`, `sensitivity`, `max_loss`, `steepness`, `threshold` | Only in Python. | S06a-003 |
| `(none)` | `VoterSamplerConfig` | (none) | `kind`, `param1`, `param2` | Only in Python. | S06a-003 |
| `(none)` | `run_spatial_voting_mvp` | (none) | `request` | Only in Python. | S06a-003 |
| `(none)` | `save_utility_surface` | (none) | `fig`, `path`, `width`, `height` | Only in Python. | S06a-003 |
| `(none)` | `new_err_buf` | (none) | (none) | Only in Python. | S06a-003 |
| `(none)` | `render_spatial_voting_html` | (none) | `fig`, `width`, `height` | Only in Python. | S06a-003 |
