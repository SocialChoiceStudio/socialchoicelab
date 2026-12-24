# Findings ledger

Every finding of the October 2026 codebase review (Stages 0 to 9 and the Copilot findings), merged and assigned in Stage 11.
Built by script from the Stage 11 assignments (`stage_11_synthesis.md` explains the packages) and the report headings.

- **Rated:** the severity its reviewer gave. **Final:** the severity after the Stage 10 check and the Stage 11 merge.
- **Status:** `open` (a defect to fix); `merged` (the same defect as the finding under "Primary"); `decided` (real, and already listed as decided work under an answered owner question); `question` (waits for an owner answer); `wontfix` (code that an owner decision removes); `fixed` (already fixed in the code).
- **Package:** the fix package in `stage_11_synthesis.md`. **Blocked by:** unanswered owner questions.
- Q63, Q64 and Q65 were added to `owner_questions.md` after these assignments were made, so they do not appear under "Blocked by": Q63 bears on package F53, Q64 on S02d-007 in package F07, and Q65 on package F35. Q64 was answered on 2026-12-20 (option a) and carried out in F07.

## Counts

- Findings: 563. After merging: 539 separate findings (24 are repeats of another).
- Status: open 358, merged 24, decided 13, question 15, wontfix 11, fixed 142.
- Fix packages finished (updated 2026-12-24): F01 (PR #9), F02 (PR #13), F03 (PR #14), F04 (PR #16), F05 and F06 (PR #17), F07 (PR #18), F08 (f803d66, uploaded straight to `main`; no pull requests since 2026-12-21), F09 (726514d), F10 (f1ec6a8), F11 (5199573), F12 (6ead2dc), F13 (a49ae58), F14 (088f863), F15 (5698113), F16 (c626b62), F17 (3d7b3dc and 87aa844; Q38 and Q65 were answered with option (a) and carried out there for the computing functions), F18 (9eebc0e), F19 (85ef7c8; S05c-005 moved from F66 to F19 by owner decision), F20 (e6a7bc5), F21 (0508746; it also finished F35, because the plot functions now read a matrix of voters by rows). S02b-005 and S04c-002 moved from F42 to F04 when Q22 was answered, because F04 implemented the answer. Their findings are marked `fixed` below, with the commit in the Notes column. When a package is merged, update its findings here and this line in the same sitting.
- Final severity of the separate findings: P0 10, P1 90, P2 267, P3 168, none 4.

## By package

| Package | Title | Findings | P0 | P1 | P2 | P3 |
|---|---|---|---|---|---|---|
| F01 | Stop the crash when a stream name is mistyped | 2 | 1 | 0 | 1 | 0 |
| F02 | R and Python check the length of every vector before calling the library | 12 | 6 | 1 | 1 | 2 |
| F03 | R gives experiment positions and utility matrices in the right order | 2 | 2 | 0 | 0 | 0 |
| F04 | Replace the Yolk solver so it finds the real Yolk | 14 | 1 | 5 | 7 | 1 |
| F05 | Hare largest remainder gives exact ties their documented order | 5 | 0 | 2 | 1 | 1 |
| F06 | Nearby master seeds give independent replications | 3 | 0 | 2 | 1 | 0 |
| F07 | Competition engine: Aggregator, Reflect boundary and cycle detection | 13 | 0 | 6 | 5 | 2 |
| F08 | Voronoi cells are not dropped when a dividing line hits a corner | 5 | 0 | 2 | 3 | 0 |
| F09 | Indifference curves for Gaussian loss, and level sets that report bad settings | 11 | 0 | 4 | 4 | 3 |
| F10 | Duplicate alternatives and out-of-range indices | 6 | 0 | 3 | 2 | 0 |
| F11 | Level-set-to-polygon checks the level set it is given | 6 | 0 | 2 | 3 | 0 |
| F12 | The C API checks counts before multiplying them | 10 | 0 | 5 | 5 | 0 |
| F13 | The C API rejects unknown option values | 6 | 0 | 2 | 4 | 0 |
| F14 | Competition entry points check their inputs | 8 | 0 | 4 | 3 | 0 |
| F15 | Seeds and whole numbers in R and Python StreamManager | 8 | 0 | 2 | 4 | 0 |
| F16 | Competition run defaults work for 2D data in R and Python | 7 | 0 | 2 | 4 | 1 |
| F17 | Point arrays: reject odd lengths and wrong shapes | 6 | 0 | 1 | 3 | 1 |
| F18 | Profiles need at least one alternative; aggregation edge cases | 5 | 0 | 1 | 4 | 0 |
| F19 | R and Python use the same argument names, order and defaults | 9 | 0 | 6 | 0 | 2 |
| F20 | R plots draw a single voter or a single level | 3 | 0 | 2 | 0 | 0 |
| F21 | Plot functions check the voters they are given | 6 | 0 | 3 | 3 | 0 |
| F22 | Competition animation data is the same in R and Python, and saved files load in both | 10 | 0 | 4 | 5 | 1 |
| F23 | Competition animation: size limits that count voters, and faster building | 6 | 0 | 1 | 4 | 1 |
| F24 | 3D utility surface keeps its labels in place after a resize | 2 | 0 | 1 | 1 | 0 |
| F25 | Service layer counts a supermajority exactly | 3 | 0 | 1 | 2 | 0 |
| F26 | The Shiny app container builds, and app tests run automatically | 3 | 0 | 1 | 2 | 0 |
| F27 | Website shows validation errors in words | 5 | 0 | 1 | 1 | 3 |
| F28 | One default loss function in R and Python | 5 | 0 | 2 | 1 | 0 |
| F29 | Copeland ranking: one definition | 3 | 0 | 1 | 2 | 0 |
| F30 | Majority consistency: name or definition | 2 | 0 | 0 | 2 | 0 |
| F31 | Share-delta step size moves competitors | 2 | 0 | 2 | 0 | 0 |
| F32 | The last animation frame shows numbers that belong to it | 2 | 0 | 1 | 1 | 0 |
| F33 | Animation statistics panel: winset area and seat count | 2 | 0 | 2 | 0 | 0 |
| F34 | Names and titles cannot break or inject code into a saved page | 4 | 0 | 2 | 2 | 0 |
| F35 | A matrix of points means the same in R and Python | 2 | 0 | 2 | 0 | 0 |
| F36 | Layer functions and the figure they are given | 1 | 0 | 1 | 0 | 0 |
| F37 | C API error codes are consistent, with no leaks on failure | 14 | 0 | 0 | 10 | 2 |
| F38 | Python library errors are ValueError when the input is wrong | 2 | 0 | 0 | 2 | 0 |
| F39 | Tests cannot skip silently, and R and Python are compared automatically | 8 | 0 | 0 | 5 | 3 |
| F40 | Remove the Heart | 10 | 0 | 0 | 0 | 10 |
| F41 | Remove layer_yolk until the Yolk is bound | 1 | 0 | 0 | 0 | 1 |
| F42 | Yolk for an even number of voters and supermajorities; bind the Yolk | 2 | 0 | 0 | 0 | 2 |
| F43 | One version number for the whole project | 4 | 0 | 0 | 0 | 4 |
| F44 | Ties go to the lowest-index alternative by default, everywhere | 3 | 0 | 0 | 2 | 1 |
| F45 | Exact Minkowski distance at every order p | 14 | 0 | 3 | 7 | 4 |
| F46 | Random draws give the same numbers on every computer | 15 | 0 | 3 | 5 | 6 |
| F47 | A reproducibility page for users | 1 | 0 | 0 | 0 | 1 |
| F48 | Can a random number in a range equal its top value? | 1 | 0 | 0 | 0 | 1 |
| F49 | Weighted winsets use the weights exactly | 7 | 0 | 1 | 4 | 1 |
| F50 | Winset emptiness is decided exactly | 12 | 0 | 0 | 7 | 5 |
| F51 | Equally close competitors split voters at random; a run needs a StreamManager | 12 | 0 | 3 | 8 | 1 |
| F52 | Competitors at the same place share one Voronoi cell | 1 | 0 | 0 | 1 | 0 |
| F53 | Satisficing replaces hunter_sticker; Predator target becomes an option | 6 | 0 | 0 | 1 | 5 |
| F54 | Competition rules waiting for answers: seat ties, Predator self-tie, bounce, shared seeds, Hunter step | 3 | 0 | 0 | 1 | 2 |
| F55 | Competition space bounds: explicit, or relative to the data, and recorded | 1 | 0 | 0 | 1 | 0 |
| F56 | Thread-safety rule stated and checked | 2 | 0 | 0 | 2 | 0 |
| F57 | Indifference curves always come from the core; renderers-only rule file | 1 | 0 | 0 | 1 | 0 |
| F58 | Animation distance statistics come from the core | 1 | 0 | 0 | 0 | 0 |
| F59 | Utility-surface rings come from the core | 4 | 0 | 0 | 3 | 0 |
| F60 | Library gives front ends a service function and the scripts they need | 1 | 0 | 0 | 1 | 0 |
| F61 | Website becomes a thin front end over the installed library | 9 | 0 | 0 | 7 | 2 |
| F62 | C API stability promises take effect only when the project opens | 2 | 0 | 0 | 1 | 1 |
| F63 | One slim status file, and document names that follow the rule | 4 | 0 | 0 | 4 | 0 |
| F64 | Very large or very small numbers do not crash or mislead | 9 | 0 | 0 | 8 | 0 |
| F65 | Uncovered-set boundary: what to return for one or two corner points | 3 | 0 | 0 | 3 | 0 |
| F66 | The majority threshold k is checked the same way everywhere | 7 | 0 | 0 | 2 | 3 |
| F67 | Handles in R and Python: release, copying and closed objects | 10 | 0 | 0 | 3 | 7 |
| F68 | Error messages say what failed, what was entered and how to fix it | 6 | 0 | 0 | 0 | 6 |
| F69 | Plot functions: small fixes and cleanup | 8 | 0 | 0 | 3 | 5 |
| F70 | Static figure design choices waiting for answers | 8 | 0 | 0 | 3 | 3 |
| F71 | JavaScript widgets: zoom, play, ticks and clean-up | 12 | 0 | 0 | 6 | 6 |
| F72 | Competition animation design choices waiting for answers | 7 | 0 | 0 | 7 | 0 |
| F73 | Shiny app reports library errors and refuses empty downloads | 3 | 0 | 0 | 2 | 1 |
| F74 | Shiny app limits before any hosting | 1 | 0 | 0 | 1 | 0 |
| F75 | Supermajority wording in the app | 1 | 0 | 0 | 0 | 1 |
| F76 | Website limits before any hosting | 1 | 0 | 0 | 1 | 0 |
| F77 | Competition animation tests that check values | 7 | 0 | 3 | 3 | 1 |
| F78 | C++ geometry tests that check values (winsets, majority, hull, Copeland) | 10 | 0 | 0 | 8 | 2 |
| F79 | C++ geometry tests that check values (uncovered set, centrality, integration) | 6 | 0 | 0 | 4 | 2 |
| F80 | C++ aggregation and competition tests that check values | 7 | 0 | 0 | 6 | 1 |
| F81 | C API tests that check values (part 1) | 7 | 0 | 0 | 5 | 2 |
| F82 | C API tests that check values (part 2) | 9 | 0 | 0 | 7 | 2 |
| F83 | R and Python binding tests that check values | 10 | 0 | 0 | 7 | 3 |
| F84 | README and quick-start examples run as written | 7 | 0 | 0 | 3 | 4 |
| F85 | C API header and design document describe the real contract | 5 | 0 | 0 | 1 | 4 |
| F86 | Geometry and aggregation documents state only what is true | 6 | 0 | 0 | 1 | 5 |
| F87 | Architecture and development documents match the repository | 14 | 0 | 0 | 4 | 9 |
| F88 | Canvas overlay schema matches the code | 3 | 0 | 0 | 2 | 1 |
| F89 | Binding help pages and the Python API site | 6 | 0 | 0 | 1 | 5 |
| F90 | Demo scripts and notebook run correctly | 8 | 0 | 0 | 3 | 5 |
| F91 | Documents waiting for answers: old plans, milestone tags, README aims, branches, overlay names | 7 | 0 | 0 | 6 | 1 |
| F92 | Demos and the R vignette waiting for answers | 5 | 0 | 0 | 2 | 3 |
| F93 | Commit and push checks behave as documented | 9 | 0 | 0 | 1 | 8 |
| F94 | Packaging and ignore files | 7 | 0 | 0 | 1 | 6 |
| F95 | R help pages are regenerated and checked | 5 | 0 | 0 | 4 | 1 |
| F96 | Generated sites and stricter checks waiting for answers | 6 | 0 | 0 | 5 | 1 |

## All findings

| ID | Rated | Final | Status | Primary | Package | Blocked by | Stage 10 | Title | Report | Note |
|---|---|---|---|---|---|---|---|---|---|---|
| S00-001 | P2 | P2 | decided |  | F45 |  |  | DistanceSpeedTest.AccuracyCheck fails at Minkowski order 100 | `stage_00_baseline.md:22` | Q2 answer: a test bug; compare with exact Minkowski at 1e-12 relative. |
| S02a-001 | P0 | none | fixed |  | - |  | fixed | Equal non-unit salience weights give a circle of the wrong radius | `stage_02a_core_rng_preference.md:159` | Stage 10: fixed in 01f5aba (PR #1). |
| S02a-002 | P1 | P1 | fixed |  | F06 |  | confirmed | `reset_for_run` gives the same run seeds for nearby master seeds | `stage_02a_core_rng_preference.md:180` | Fixed in ade2c61 (PR #17), 2026-12-20. |
| S02a-003 | P1 | P1 | open |  | F45 |  | confirmed | `level_set_2d` has its own p ≥ 100 → Chebyshev-square branch | `stage_02a_core_rng_preference.md:212` |  |
| S02a-004 | P1 | P1 | fixed |  | F09 |  | confirmed | IC through a point round-trips through utility: Gaussian throws (2D) or returns nothing (1D) | `stage_02a_core_rng_preference.md:229` | Fixed in 726514d, 2026-12-21. |
| S02a-005 | P1 | P1 | fixed |  | F09 |  | confirmed | `level_set_1d` swallows invalid-argument errors and returns an empty set | `stage_02a_core_rng_preference.md:252` | Fixed in 726514d, 2026-12-21. |
| S02a-006 | P2 | P2 | open |  | F56 |  |  | Unused mutable global `StreamManager` singleton | `stage_02a_core_rng_preference.md:270` |  |
| S02a-007 | P2 | P2 | fixed |  | F09 |  |  | Gaussian loss and its inverse lose precision near d = 0 | `stage_02a_core_rng_preference.md:288` | Fixed in 726514d, 2026-12-21. |
| S02a-008 | P2 | P2 | open |  | F46 |  |  | `uniform_real` returns inf when max − min overflows | `stage_02a_core_rng_preference.md:306` |  |
| S02a-009 | P2 | P2 | open |  | F45 |  |  | Superellipse sampling gives inf at large p; `to_polygon` validates nothing | `stage_02a_core_rng_preference.md:319` | Q2 Implies asks for this check; the result (inf vertices, no validation) is new. |
| S02a-010 | P2 | P2 | fixed |  | F09 |  |  | Most `level_set.h` branches have no C++ tests (65% line coverage) | `stage_02a_core_rng_preference.md:341` | Fixed in 726514d, 2026-12-21. The Minkowski p <= 1 and p >= 100 branches and the `to_polygon` argument cases stay with F45 (S02a-003, S02a-009, S04a-003). |
| S02a-011 | P3 | P3 | open |  | F48 | Q20 |  | `uniform_real` documents [min, max) but can return max | `stage_02a_core_rng_preference.md:361` |  |
| S02a-012 | P3 | P3 | open |  | F46 |  |  | Unused distributions (`exponential`, `gamma`, `beta`, `discrete_choice`) have edge-case defects; remove rather than port | `stage_02a_core_rng_preference.md:377` |  |
| S02a-013 | P3 | P3 | open |  | F46 |  |  | `engine()` is public, `draw_count_` is not observable, and `PRNG` is copyable | `stage_02a_core_rng_preference.md:393` |  |
| S02a-014 | P3 | P3 | open |  | F46 |  |  | `skip(n)` discards raw engine outputs, not draws; the docs don't say so | `stage_02a_core_rng_preference.md:412` |  |
| S02a-015 | P3 | P3 | open |  | F45 |  |  | The p = 2 fast path is the one unscaled Minkowski path left after Q2 | `stage_02a_core_rng_preference.md:422` |  |
| S02a-016 | P3 | P3 | open |  | F68 |  |  | Core error messages omit the value entered | `stage_02a_core_rng_preference.md:434` |  |
| S02a-017 | P3 | P3 | fixed |  | F09 |  |  | Inaccurate comments in `loss_functions.h` | `stage_02a_core_rng_preference.md:446` | Fixed in 726514d, 2026-12-21. |
| S02a-018 | P3 | P3 | fixed |  | F09 |  |  | `distance_to_utility` / `normalize_utility` take four adjacent defaulted `T` parameters | `stage_02a_core_rng_preference.md:458` | Fixed in 726514d, 2026-12-21. |
| S02a-019 | P3 | P3 | fixed |  | F09 |  |  | `level_set.h` docs and validation order | `stage_02a_core_rng_preference.md:470` | Fixed in 726514d, 2026-12-21. |
| S02b-001 | P0 | none | fixed |  | - |  | fixed | Equal non-unit salience weights make every preferred-to polygon the wrong size | `stage_02b_geometry.md:109` | Stage 10: fixed in 01f5aba (PR #1). |
| S02b-002 | P0 | P0 | fixed |  | F04 |  | confirmed | `yolk_2d` never moves from the voter centroid | `stage_02b_geometry.md:138` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S02b-003 | P0 | none | fixed |  | - |  | fixed | Zero salience weight aborts the process in `winset_2d` | `stage_02b_geometry.md:174` | Stage 10: fixed in 01f5aba (PR #1). |
| S02b-004 | P1 | P1 | fixed |  | F08 |  | confirmed | Voronoi cells are dropped when a bisector passes through an existing vertex | `stage_02b_geometry.md:196` | Fixed in f803d66, 2026-12-21. |
| S02b-005 | P1 | P1 | fixed |  | F04 |  | confirmed | Yolk line family uses only one edge of each median band (even n, k-majority) | `stage_02b_geometry.md:220` | Moved from F42 to F04 after Q22 was answered (both band edges; simple majority only). Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S02b-006 | P1 | P1 | open |  | F49 |  | confirmed | `weighted_majority_prefers` lets exactly half the weight win, in both directions | `stage_02b_geometry.md:246` |  |
| S02b-007 | P2 | P2 | open |  | F52 | Q24 |  | Voronoi bisector built in double: nearly coincident sites lose their cell | `stage_02b_geometry.md:267` | Q7 shared cell; "same place" waits for Q24. |
| S02b-008 | P2 | P2 | open |  | F65 | Q25 |  | Uncovered-set boundary is not an outer bound, collapses to a point, and has no size limit | `stage_02b_geometry.md:284` | Outer-bound claim and size limit are fixable now; kept with the Q25 degenerate-shape part. |
| S02b-009 | P2 | P2 | fixed |  | F04 |  |  | `yolk_2d` cost is O(n²·10⁴) with no limit; `n_sample` is unvalidated | `stage_02b_geometry.md:315` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S02b-010 | P2 | P2 | open |  | F64 |  |  | `winset_2d` uses an absolute 1e-12 cut-off and silently drops non-simple polygons | `stage_02b_geometry.md:331` |  |
| S02b-011 | P2 | P2 | fixed |  | F04 |  |  | Duplicate voters give degenerate `0x + 0y + 0 = 0` quantile lines flagged "limiting" | `stage_02b_geometry.md:346` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S02b-012 | P2 | P2 | open |  | F86 |  |  | "Pareto set ⊆ convex hull (outer bound)" is false for Manhattan | `stage_02b_geometry.md:359` |  |
| S02b-013 | P3 | P3 | open |  | F86 |  |  | "The Copeland winner always lies in the uncovered set" fails when majority ties exist | `stage_02b_geometry.md:375` |  |
| S02b-014 | P3 | P3 | open |  | F50 |  |  | `core_2d` unanimity comment contradicts itself and the theory | `stage_02b_geometry.md:388` |  |
| S02b-015 | P3 | P3 | open |  | F66 |  |  | Uncovered-set grid default is 30 in C++ but 15 in the C API and both bindings | `stage_02b_geometry.md:401` |  |
| S02b-016 | P3 | P3 | fixed |  | F04 |  |  | The Yolk is described differently in each place, and none matches the code | `stage_02b_geometry.md:410` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S02b-017 | P3 | P3 | open |  | F42 | Q23 |  | Citations do not match the sources in `references/`, and two claims rest on them | `stage_02b_geometry.md:428` | Citations fixable now, but two claims rest on Q23; kept together. |
| S02b-018 | P3 | P3 | open |  | F86 |  |  | `geometry_design.md` documents API that does not exist | `stage_02b_geometry.md:450` |  |
| S02b-019 | P3 | P3 | wontfix |  | F40 |  |  | Heart leftovers to be removed (Q1) | `stage_02b_geometry.md:463` | Heart material removed under Q1. |
| S02b-020 | P3 | P3 | open |  | F66 |  |  | Small API hygiene items in majority/core | `stage_02b_geometry.md:472` | Composite: negative k, pairwise_matrix ignores k, duplicated has_condorcet_winner. |
| S02c-001 | P1 | P1 | fixed |  | F05 |  | confirmed | Hare largest remainder: floating-point remainders decide exact ties against the documented tie order | `stage_02c_aggregation.md:160` | Fixed in 3232d08 (PR #17), 2026-12-20. |
| S02c-002 | P1 | P1 | open |  | F29 | Q27 | confirmed | `pairwise_ranking` is documented as Copeland but computes a different score than the library's Copeland | `stage_02c_aggregation.md:185` |  |
| S02c-003 | P1 | P2 | open |  | F30 | Q28 | confirmed severity changed | `is_majority_consistent` uses a non-standard definition and states the logical relation backwards | `stage_02c_aggregation.md:216` |  |
| S02c-004 | P1 | P1 | fixed |  | F10 |  | confirmed | Condorcet and majority predicates accept out-of-range indices and return `true`; Python passes them through, R rejects them | `stage_02c_aggregation.md:250` | Fixed in f1ec6a8, 2026-12-21. R and Python check the index before calling the library, with the same sentence in each language's numbering; `is_pareto_efficient` uses the same sentence. |
| S02c-005 | P2 | P2 | fixed |  | F18 |  |  | `scoring_rule_*` is not anonymous: voter order changes the winner set for ordinary weights | `stage_02c_aggregation.md:274` | Fixed in 9eebc0e, 2026-12-22. Scores come from rank counts; ties use the project tolerance (owner decision, option b). |
| S02c-006 | P2 | P2 | fixed |  | F18 |  |  | `rank_by_scores` loops forever on a NaN score | `stage_02c_aggregation.md:297` | Fixed in 9eebc0e, 2026-12-22. |
| S02c-007 | P2 | P2 | fixed |  | F18 |  |  | Profiles with zero alternatives are accepted; downstream functions break their contracts or give internal errors | `stage_02c_aggregation.md:313` | Fixed in 9eebc0e, 2026-12-22. |
| S02c-008 | P2 | P2 | open |  | F51 |  |  | Profile-based Condorcet and plurality results disagree with the geometry layer when voters are equidistant, and this is not documented | `stage_02c_aggregation.md:331` | Q7 keeps index ties in profiles; document the difference from the geometry layer. |
| S02c-009 | P2 | P2 | fixed |  | F05 |  |  | Seat-allocation tests miss every error branch and every remainder tie | `stage_02c_aggregation.md:353` | Fixed in 3232d08 (PR #17), 2026-12-20. |
| S02c-010 | P3 | P3 | open |  | F44 |  |  | Two more places still call `kRandom` the default | `stage_02c_aggregation.md:372` |  |
| S02c-011 | P3 | P3 | open |  | F86 |  |  | Design doc claims every alternative in a Condorcet cycle is Pareto-efficient; false for four or more alternatives | `stage_02c_aggregation.md:384` |  |
| S02c-012 | P3 | P3 | open |  | F86 |  |  | `social_ranking.h` contract text does not match the code | `stage_02c_aggregation.md:400` |  |
| S02c-013 | P3 | P3 | fixed |  | F05 |  |  | `seat_allocation.h` has no documentation or citation, and the design doc does not cover it or `voter_sampler.h` | `stage_02c_aggregation.md:414` | Fixed in 3232d08 (PR #17), 2026-12-20. Source cited: Pukelsheim (2017), added to `references/REFERENCE_INDEX.md`. |
| S02d-001 | P1 | P1 | fixed |  | F07 |  | confirmed | Aggregator with zero supporters moves towards the coordinate origin | `stage_02d_competition.md:114` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-002 | P1 | P1 | open |  | F31 | Q32 | confirmed | `share_delta_proportional` step policy never moves anyone | `stage_02d_competition.md:133` |  |
| S02d-003 | P1 | P1 | fixed |  | F07 |  | confirmed | `kReflect` boundary policy loops forever for large or infinite steps | `stage_02d_competition.md:153` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-004 | P1 | P1 | fixed |  | F07 |  | confirmed | Cycle signature keeps only 6 significant digits, so runs stop early on false cycles | `stage_02d_competition.md:168` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-005 | P1 | P1 | open |  | F46 |  | confirmed | Two more `std::` distribution / `engine()` sites missed by Q4's Implies list | `stage_02d_competition.md:189` |  |
| S02d-006 | P1 | P2 | open |  | F51 |  | confirmed severity changed | Core engine runs without a `StreamManager`; jitter is then silently dropped | `stage_02d_competition.md:209` | Stage 10 P2: Q7 removes user paths; the core should reject a missing manager too. |
| S02d-007 | P2 | P2 | fixed |  | F07 |  |  | Aggregator takes fixed steps towards the centroid instead of moving to it, so it overshoots and never settles | `stage_02d_competition.md:229` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-008 | P2 | P2 | open |  | F32 | Q34 |  | "Final vote/seat shares" do not belong to the "final positions" | `stage_02d_competition.md:247` | Core cause of S07b-001; option (a) fixes it in the core. |
| S02d-009 | P2 | P2 | fixed |  | F07 |  |  | Each trace round stores the full profile, copies of every voter point, and unread fields | `stage_02d_competition.md:264` | Fixed in d0a9986 (PR #18), 2026-12-20. No new C API test was added for the smaller stored round: the check through the C API relies on the existing test `CApi_Competition.RunTraceAndExportRoundData` in `tests/unit/test_c_api.cpp`, which reads positions, vote shares, vote totals and seat totals from a stored round and the final vote and seat shares. The owner accepted this on 2026-12-21. That test does not call `scs_competition_trace_round_seat_shares`; no C API test does (noted in `stage_03c_rng_competition.md`, coverage summary). |
| S02d-010 | P2 | P2 | fixed |  | F07 |  |  | Step and termination validation accepts NaN and ±Inf | `stage_02d_competition.md:283` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-011 | P2 | P2 | open |  | F51 |  |  | `build_spatial_profile_nd` duplicates `build_spatial_profile` and has already drifted | `stage_02d_competition.md:301` | Deduplicate in F51, where Q7 rewrites election_feedback tie handling. |
| S02d-012 | P2 | P2 | question |  | F54 | Q26 |  | Seat ties in competition go to the lowest index | `stage_02d_competition.md:319` | Under Q26 option (c) only a document changes. |
| S02d-013 | P3 | P3 | fixed |  | F07 |  |  | A stationary state is reported as `kCycleDetected`; the signature ignores heading and memory | `stage_02d_competition.md:337` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S02d-014 | P3 | P3 | question |  | F54 | Q29 |  | A Predator tied for largest moves; L&S's tied largest party stands still | `stage_02d_competition.md:351` | Under Q29 option (a) behaviour is already L&S. |
| S02d-015 | P3 | P3 | open |  | F53 |  |  | Strategy definitions, their L&S divergences and the citations are not documented | `stage_02d_competition.md:366` |  |
| S02d-016 | P3 | P3 | open |  | F51 |  |  | `initialize_competitors` cannot be reached from any binding, and its stream use is undocumented | `stage_02d_competition.md:390` |  |
| S02d-017 | P3 | P3 | open |  | F53 |  |  | `StrategyRegistry::find(std::string_view)` is `noexcept` but allocates; registry pointers are non-owning | `stage_02d_competition.md:410` |  |
| S02d-018 | P3 | P3 | fixed |  | F07 |  |  | `seat_count` is not checked against the number of active competitors up front | `stage_02d_competition.md:423` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S03a-001 | P1 | P2 | open |  | F37 |  | confirmed severity changed | Winset factories leak the handle when the core throws | `stage_03a_helpers_geometry.md:103` |  |
| S03a-002 | P1 | P1 | fixed |  | F13 |  | confirmed | Unknown loss and distance enum values are silently replaced | `stage_03a_helpers_geometry.md:110` | Fixed in a49ae58, 2026-12-21. The loss and distance mappings throw for a number that names no option; loss number 3 (the removed threshold loss) is refused. |
| S03a-003 | P1 | P1 | fixed |  | F11 |  | confirmed | `scs_level_set_to_polygon` does not validate a caller-supplied polygon | `stage_03a_helpers_geometry.md:117` | Fixed in 5199573, 2026-12-21. A polygon must have exactly 4 finite vertices; the centre must be finite; a radius or semi-axis must be finite and not negative (0 is allowed, because `scs_level_set_2d` returns 0 at utility level 0); a superellipse exponent must be from 1 to 100 (`scs_level_set_2d` returns a polygon from 100 upward). |
| S03a-004 | P1 | P1 | fixed |  | F12 |  | confirmed | `scs_pairwise_matrix_2d` buffer check is bypassed when `n_alts * n_alts` overflows | `stage_03a_helpers_geometry.md:124` | Fixed in 6ead2dc, 2026-12-21. `check_count_product` refuses `n_alts * n_alts` above INT_MAX before the buffer check. |
| S03a-005 | P1 | P1 | fixed |  | F12 |  | confirmed | `scs_convex_hull_2d` computes `n_points * 2` before checking `n_points` (another SCP-003 instance) | `stage_03a_helpers_geometry.md:131` | Fixed in 6ead2dc, 2026-12-21. `check_count` is the first statement of `scs_convex_hull_2d`. |
| S03a-006 | P1 | P1 | fixed |  | F14 |  | confirmed | `scs_winset_interval_1d` does not reject NaN or Inf | `stage_03a_helpers_geometry.md:138` | Fixed in 088f863, 2026-12-21. Voters and seat must be finite; NaN in the result only means an empty winset. |
| S03a-007 | P2 | P2 | open |  | F64 |  |  | Finite but extreme coordinates still reach CGAL as Inf (SCP-001, wider than reported) | `stage_03a_helpers_geometry.md:145` |  |
| S03a-008 | P2 | P2 | open |  | F37 |  |  | `scs_winset_2d_export_boundary` reports every input error as internal | `stage_03a_helpers_geometry.md:158` |  |
| S03a-009 | P2 | P2 | fixed |  | F12 |  |  | Remaining `n * 2` length computations can overflow (SCP-003 pattern) | `stage_03a_helpers_geometry.md:165` | Fixed in 6ead2dc, 2026-12-21. Every count of (x, y) pairs is limited to INT_MAX / 2 by `check_count`. |
| S03a-010 | P2 | P2 | open |  | F37 |  |  | Allocations before `try` can let `std::bad_alloc` cross the C boundary | `stage_03a_helpers_geometry.md:172` |  |
| S03a-011 | P2 | P2 | fixed |  | F11 |  |  | A POLYGON level set reports centre (0, 0), contrary to the header | `stage_03a_helpers_geometry.md:179` | Fixed in 5199573, 2026-12-21. Owner decision: the real centre. A POLYGON level set reports the ideal point, as the other three types do. |
| S03a-012 | P3 | P3 | merged | S02b-020 | F66 |  |  | Any negative `k` is accepted as simple majority | `stage_03a_helpers_geometry.md:186` | C API view of resolve_k treating any negative k as simple majority (first bullet of S02b-020). |
| S03a-013 | P3 | P3 | open |  | F37 |  |  | `SCS_ERROR_OUT_OF_MEMORY` is never returned for a C++ allocation failure in this slice | `stage_03a_helpers_geometry.md:193` |  |
| S03a-014 | P3 | P3 | open |  | F68 |  |  | Many error messages do not meet the end-user rule | `stage_03a_helpers_geometry.md:200` |  |
| S03a-015 | P3 | P3 | open |  | F50 |  |  | Header still states exact emptiness for `scs_winset_is_empty` | `stage_03a_helpers_geometry.md:207` |  |
| S03b-001 | P0 | P0 | fixed |  | F01 |  | confirmed | Unregistered stream name throws through the C boundary and aborts the process | `stage_03b_geometry_aggregation.md:50` | Fixed in 9e9f164 (PR #9), 2026-12-19. |
| S03b-002 | P1 | P1 | fixed |  | F12 |  | confirmed | Array lengths are computed by multiplication before the counts are range-checked | `stage_03b_geometry_aggregation.md:58` | Fixed in 6ead2dc, 2026-12-21. `check_count` and `check_count_product` at the start of every entry point; buffer sizes that are products are worked out in 64 bits. The grid of the boundary functions is limited at the C API; the core line `uncovered_set.h` (`res * res`) is unchanged and can no longer be reached with a value that overflows. |
| S03b-003 | P1 | P1 | fixed |  | F10 |  | confirmed | Duplicate alternatives are reported as the same index | `stage_03b_geometry_aggregation.md:69` | Fixed in f1ec6a8, 2026-12-21. Each alternative keeps its own index (duplicates are accepted, not refused). `scs_heart_2d` still looks points up by coordinates; the Heart is removed in F40. |
| S03b-004 | P1 | P1 | fixed |  | F04 |  | confirmed | Yolk returns NaN with SCS_OK at large coordinates; `scs_core_2d` then rejects valid input with a misleading error | `stage_03b_geometry_aggregation.md:76` | Same step rule as S02b-002 gives NaN; separate symptom in core_2d, fixed together. Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S03b-005 | P1 | P1 | open |  | F46 |  | confirmed | Alternative coordinates drawn in compiler-dependent order | `stage_03b_geometry_aggregation.md:92` |  |
| S03b-006 | P1 | P1 | merged | S02c-004 | F10 |  | confirmed | Condorcet and majority predicates accept out-of-range indices (S02c-004 passes through the C API) | `stage_03b_geometry_aggregation.md:99` | C API passes the core predicate through unchanged. |
| S03b-007 | P2 | P2 | open |  | F37 |  |  | Profile handle leaks whenever a constructor's core call throws | `stage_03b_geometry_aggregation.md:106` |  |
| S03b-008 | P2 | P2 | fixed |  | F13 |  |  | `tie_break` values are not validated | `stage_03b_geometry_aggregation.md:113` | Fixed in a49ae58, 2026-12-21. `resolve_prng` refuses a tie-break value other than the two defined, with or without a tie. |
| S03b-009 | P2 | P2 | fixed |  | F12 |  |  | Negative and zero counts are not rejected at the boundary | `stage_03b_geometry_aggregation.md:120` | Fixed in 6ead2dc, 2026-12-21. Owner decision: a count of 0 is refused wherever at least 1 is needed. R and Python users get an error for no alternatives or no voters where they got NA or None, an empty profile or zeros. The core still accepts a profile with no alternatives (S02c-007, F18). |
| S03b-010 | P2 | P2 | fixed |  | F04 |  |  | `scs_yolk_2d` accepts any distance config, ignores it, and does not validate `num_samples` | `stage_03b_geometry_aggregation.md:131` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S03b-011 | P2 | P2 | open |  | F64 |  |  | `grid_resolution` is silently clamped and has no upper limit | `stage_03b_geometry_aggregation.md:138` |  |
| S03b-012 | P2 | P2 | open |  | F64 |  |  | Finite ranges whose width overflows produce non-finite voters with SCS_OK | `stage_03b_geometry_aggregation.md:145` |  |
| S03b-013 | P3 | P2 | merged | S03h-003 | F37 |  |  | "Buffer too small" uses two different error codes | `stage_03b_geometry_aggregation.md:152` | Slice-3b sites of the same two-code inconsistency; rated P3, takes P2. |
| S03b-014 | P3 | P3 | merged | S02b-020 | F66 |  |  | Any negative `k` means simple majority, unlike the header | `stage_03b_geometry_aggregation.md:159` | Slice-3b sites of the same resolve_k behaviour. |
| S03b-015 | P3 | P3 | open |  | F50 |  |  | `scs_core_2d` documents an exact result that it does not compute | `stage_03b_geometry_aggregation.md:166` |  |
| S03b-016 | P3 | P3 | open |  | F68 |  |  | Error messages often omit the argument, the value or the fix | `stage_03b_geometry_aggregation.md:173` |  |
| S03b-017 | P3 | P3 | wontfix |  | F40 |  |  | Heart C API to be removed | `stage_03b_geometry_aggregation.md:180` | Heart material removed under Q1. |
| S03c-001 | P1 | P1 | fixed |  | F14 |  | confirmed | `scs_competition_run_experiment` does not check positions, headings or voters for finiteness | `stage_03c_rng_competition.md:124` | Fixed in 088f863, 2026-12-21. The single run and the experiment share `validate_competition_points`. |
| S03c-002 | P1 | P1 | fixed |  | F14 |  | confirmed | Step and termination doubles are not checked for finiteness; `Inf` step with `reflect` hangs | `stage_03c_rng_competition.md:144` | C API side; the core validation is S02d-010 (F07). Fixed in 088f863, 2026-12-21. The core has refused these values since F07 (d0a9986), for the single run and the experiment; F14 adds the C API tests. The core checks the step values the selected step rule uses. |
| S03c-003 | P1 | P1 | fixed |  | F13 |  | confirmed | Unknown seat rule, boundary policy and objective values silently become defaults | `stage_03c_rng_competition.md:169` | Fixed in a49ae58, 2026-12-21. Seat rule, boundary policy and objective throw like their two siblings; all ten options use one message form. |
| S03c-004 | P1 | P1 | fixed |  | F12 |  | confirmed | `n_competitors * n_dims` and `n_voters * n_dims` overflow before any range check; the check is then skipped and the loops read out of bounds | `stage_03c_rng_competition.md:184` | Fixed in 6ead2dc, 2026-12-21. Counts and the products `n_competitors * n_dims`, `n_voters * n_dims` and `num_runs * n_competitors * n_dims` are checked before the first read. |
| S03c-005 | P1 | P1 | fixed |  | F14 |  | confirmed | `scs_competition_trace_strategy_kinds` dereferences a null output buffer and returns the wrong code for a short one | `stage_03c_rng_competition.md:207` | Fixed in 088f863, 2026-12-21. Null buffer is INVALID_ARGUMENT, short buffer is BUFFER_TOO_SMALL, kinds are mapped by `to_c_strategy_kind`. |
| S03c-006 | P2 | P2 | fixed |  | F07 |  |  | `signature_resolution` ≤ 0 or NaN is silently replaced by 1e-6 where the core would throw | `stage_03c_rng_competition.md:221` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S03c-007 | P2 | P2 | merged | S02a-008 | F46 |  |  | `scs_uniform_real` forwards ranges whose width overflows and returns `Inf` | `stage_03c_rng_competition.md:236` | C API forwards the PRNG width overflow; cause is prng.h. |
| S03c-008 | P2 | P2 | fixed |  | F12 |  |  | `scs_register_streams` with negative `n_names` reports `SCS_ERROR_INTERNAL` with the message `vector` | `stage_03c_rng_competition.md:247` | Fixed in 6ead2dc, 2026-12-21. `n_names` below 0 is INVALID_ARGUMENT with a message that names it; 0 still clears the list. |
| S03c-009 | P2 | P2 | fixed |  | F14 |  |  | `retain_traces` keeps every run's full trace with no way to read it | `stage_03c_rng_competition.md:256` | Fixed in 088f863, 2026-12-21. Owner decision: `retain_traces` is removed from the C API, R and Python. Reading per-run records is on the roadmap (`docs/status/ROADMAP.md`). The core option is unchanged. |
| S03c-010 | P2 | P2 | open |  | F37 |  |  | Trace accessors and pre-`try` validation can let `bad_alloc` escape `extern "C"` | `stage_03c_rng_competition.md:269` |  |
| S03c-011 | P3 | P3 | open |  | F68 |  |  | Several error messages do not say what was entered or how to fix it | `stage_03c_rng_competition.md:284` |  |
| S03h-001 | P1 | P1 | merged | S02b-006 | F49 |  | confirmed | Header calls 0.5 "simple weighted majority", which lets each side beat the other | `stage_03h_header_contract.md:75` | Header and 0.5 default for the same exact-half rule; header text changes in F49. |
| S03h-002 | P2 | P2 | fixed |  | F13 |  |  | Public C enums make bad values undefined behaviour and layout flag-dependent | `stage_03h_header_contract.md:82` | Fixed in a49ae58, 2026-12-21. The ten option types are `int32_t` with named constants; the header has no C enum. No structure changed size. |
| S03h-003 | P2 | P2 | open |  | F37 |  |  | Too-small buffers return two different error codes | `stage_03h_header_contract.md:89` |  |
| S03h-004 | P2 | P2 | merged | S03a-008 | F37 |  |  | `scs_winset_2d_export_boundary` reports bad input as an internal error | `stage_03h_header_contract.md:96` | Same line scs_api.cpp:1756, seen from the header contract. |
| S03h-005 | P2 | P2 | open |  | F85 |  |  | The competition API has almost no contract documentation | `stage_03h_header_contract.md:103` |  |
| S03h-006 | P2 | P2 | open |  | F50 |  |  | The header overclaims winset emptiness and core results | `stage_03h_header_contract.md:110` |  |
| S03h-007 | P2 | P2 | open |  | F56 |  |  | The header says nothing about thread safety | `stage_03h_header_contract.md:117` |  |
| S03h-008 | P2 | P2 | open |  | F37 |  |  | Size-query rule differs between functions and from the design doc | `stage_03h_header_contract.md:124` |  |
| S03h-009 | P3 | P3 | wontfix |  | F40 |  |  | Heart API still declared (to be removed) | `stage_03h_header_contract.md:131` | Heart material removed under Q1. |
| S03h-010 | P3 | P3 | open |  | F43 |  |  | `scs_api_version` comment treats the C API version as independent | `stage_03h_header_contract.md:138` |  |
| S03h-011 | P3 | P3 | open |  | F62 |  |  | More stability language presented as already in force | `stage_03h_header_contract.md:145` |  |
| S03h-012 | P3 | P3 | open |  | F85 |  |  | Stale or inaccurate header comments | `stage_03h_header_contract.md:152` |  |
| S03h-013 | P3 | P3 | open |  | F85 |  |  | `SCS_API` does not do what the docs say | `stage_03h_header_contract.md:165` |  |
| S03h-014 | P3 | P3 | open |  | F85 |  |  | Design doc does not match the header | `stage_03h_header_contract.md:172` |  |
| S03h-015 | P3 | P3 | open |  | F37 |  |  | Heap-export failure state undocumented and uneven | `stage_03h_header_contract.md:187` |  |
| S04a-001 | P1 | P1 | decided |  | F45 |  | confirmed | Two distance tests lock in the Chebyshev substitution at p >= 100 (Decision: Q2) | `stage_04a_core_preference_tests.md:38` | Q2 Implies rewrites test_distance_functions.cpp:275-300. |
| S04a-002 | P1 | P1 | fixed |  | F06 |  | confirmed | No test can catch `reset_for_run` seed collisions (S02a-002) | `stage_04a_core_preference_tests.md:48` | Fixed in ade2c61 (PR #17), 2026-12-20. |
| S04a-003 | P1 | P1 | open |  | F45 |  | confirmed | The p >= 100 → Chebyshev-square branch of `level_set_2d` has no test (S02a-003; Decision: Q2) | `stage_04a_core_preference_tests.md:55` |  |
| S04a-004 | P1 | P1 | fixed |  | F09 |  | confirmed | No test of a level set or IC with Gaussian or Threshold loss (S02a-004, S02a-007, S02a-019) | `stage_04a_core_preference_tests.md:62` | Fixed in 726514d, 2026-12-21. The threshold cases no longer apply: threshold loss was removed (Q19, Q21). |
| S04a-005 | P1 | P1 | fixed |  | F09 |  | confirmed | No test that `level_set_1d` rejects an invalid loss configuration (S02a-005) | `stage_04a_core_preference_tests.md:69` | Fixed in 726514d, 2026-12-21. |
| S04a-006 | P2 | P2 | decided |  | F45 |  |  | `AccuracyCheck` compares against a reference that copies the library's cutoff policy, at the wrong boundary, with a sub-ulp tolerance (S00-001; Decision: Q2) | `stage_04a_core_preference_tests.md:76` | Q2 Implies rewrites test_distance_speed.cpp:47-80, 162-181. |
| S04a-007 | P2 | P2 | open |  | F45 |  |  | A correctness test sits in a binary labelled `benchmark`, so CI never runs it | `stage_04a_core_preference_tests.md:87` | Move AccuracyCheck out of the benchmark binary when Q2 rewrites it. |
| S04a-008 | P2 | P2 | open |  | F46 |  |  | PRNG tests check ranges and averages only; five deliberate bugs survive | `stage_04a_core_preference_tests.md:96` |  |
| S04a-009 | P2 | P2 | fixed |  | F09 |  |  | Level-set tests miss 1D weights, polygon orientation and many branches | `stage_04a_core_preference_tests.md:113` | Fixed in 726514d, 2026-12-21. |
| S04a-010 | P2 | P2 | open |  | F64 |  |  | No tests for SCP-001 and SCP-002 | `stage_04a_core_preference_tests.md:124` |  |
| S04a-011 | P2 | P2 | fixed |  | F09 |  |  | Loss tests: `normalize_utility` has no value test; Gaussian expected values reuse the code's formula | `stage_04a_core_preference_tests.md:133` | Fixed in 726514d, 2026-12-21. |
| S04a-012 | P2 | P2 | fixed |  | F06 |  |  | StreamManager contracts without tests | `stage_04a_core_preference_tests.md:143` | Fixed in ade2c61 (PR #17), 2026-12-20. The weak `EXPECT_NE` assertions it mentions are S04a-015 (F46). |
| S04a-013 | P2 | P2 | open |  | F45 |  |  | Distance edge-case gaps, including the tests Q2 asks for (Decision: Q2) | `stage_04a_core_preference_tests.md:156` |  |
| S04a-014 | P3 | P3 | open |  | F46 |  |  | Tests that exercise code scheduled for removal | `stage_04a_core_preference_tests.md:169` |  |
| S04a-015 | P3 | P3 | open |  | F46 |  |  | Seed-dependent `EXPECT_NE` on small-range draws | `stage_04a_core_preference_tests.md:179` |  |
| S04a-016 | P3 | P3 | open |  | F45 |  |  | Hygiene: misleading names, tests of third-party code, unused results, duplicated tests | `stage_04a_core_preference_tests.md:186` | Test files rewritten under Q2; hygiene fixed in the same change. |
| S04a-017 | P3 | P3 | open |  | F68 |  |  | Error-message content is never asserted (S02a-016) | `stage_04a_core_preference_tests.md:199` |  |
| S04b-001 | P1 | P3 | open |  | F49 |  | partly | A test asserts that exactly half the weight wins in both directions | `stage_04b_geometry_i_tests.md:31` | Stage 10 PARTLY, P3: test uses explicit 0.5, which Q6 keeps as "at least". |
| S04b-002 | P1 | P2 | decided |  | F49 |  | confirmed severity changed | No test can catch the weighted-winset errors that Q6 decided against | `stage_04b_geometry_i_tests.md:38` | Q6 Implies lists the 1/1/2.004 near-quota test. |
| S04b-003 | P1 | P2 | fixed |  | F08 |  | confirmed severity changed | No Voronoi test could catch S02b-004 (cells dropped when a bisector hits a vertex) | `stage_04b_geometry_i_tests.md:45` | Fixed in f803d66, 2026-12-21. |
| S04b-004 | P1 | P2 | decided |  | F50 |  | confirmed severity changed | No test has a core that sampled polygons would miss (Q5 near-Plott cases) | `stage_04b_geometry_i_tests.md:52` | Q5 Implies lists the near-Plott tests. |
| S04b-005 | P2 | P2 | open |  | F78 |  |  | Winset Boolean-operation tests assert only emptiness; `winset_union` mutants survive | `stage_04b_geometry_i_tests.md:59` |  |
| S04b-006 | P2 | P2 | open |  | F78 |  |  | Winset tests are qualitative: no area or vertex values, conditional assertions, untested branches | `stage_04b_geometry_i_tests.md:66` |  |
| S04b-007 | P2 | P2 | open |  | F45 |  |  | Minkowski p ≥ 100 winset branch has no test (Q2) | `stage_04b_geometry_i_tests.md:73` |  |
| S04b-008 | P2 | P2 | open |  | F64 |  |  | No test for SCP-001 or S02b-010 (extreme magnitudes in `winset_2d`) | `stage_04b_geometry_i_tests.md:80` |  |
| S04b-009 | P2 | P2 | fixed |  | F08 |  |  | Voronoi tests use loose bounds, no vertex values, and miss the Q7 and S02b-007 inputs | `stage_04b_geometry_i_tests.md:87` | Fixed in f803d66, 2026-12-21. Co-located and nearly co-located site tests go in F52 (Q7, Q24, S02b-007). |
| S04b-010 | P2 | P2 | open |  | F78 |  |  | `test_majority.cpp`: a tautological assertion on the cycle test, and thin edge cases | `stage_04b_geometry_i_tests.md:94` |  |
| S04b-011 | P2 | P2 | open |  | F78 |  |  | `winset_1d` tests never put the seat left of the median; one assertion is vacuous | `stage_04b_geometry_i_tests.md:104` |  |
| S04b-012 | P2 | P2 | open |  | F78 |  |  | `core.h`: `core_2d` is tested only with k = -1 and loose tolerances | `stage_04b_geometry_i_tests.md:111` |  |
| S04b-013 | P2 | P2 | open |  | F78 |  |  | Convex-hull tests check counts, not vertices; the "Pareto" test checks nothing about Pareto | `stage_04b_geometry_i_tests.md:121` |  |
| S04b-014 | P2 | P2 | open |  | F29 | Q27 |  | Copeland tests use inequality assertions and have no tie, metric or k cases | `stage_04b_geometry_i_tests.md:128` | Tie, metric and k cases wait for the Q27 score definition. |
| S04b-015 | P2 | P2 | open |  | F78 |  |  | `test_geom2d.cpp` does not test the header's stated purpose (exactness near collinearity) | `stage_04b_geometry_i_tests.md:134` |  |
| S04b-016 | P2 | P2 | open |  | F78 |  |  | Q18 tests are partial | `stage_04b_geometry_i_tests.md:141` |  |
| S04b-017 | P3 | P3 | open |  | F66 |  |  | Tests lock in `pairwise_matrix` accepting and ignoring k | `stage_04b_geometry_i_tests.md:147` |  |
| S04b-018 | P3 | P3 | open |  | F78 |  |  | Misleading names, comments and duplicated fixtures | `stage_04b_geometry_i_tests.md:152` |  |
| S04b-019 | P3 | P3 | open |  | F78 |  |  | `weighted_majority_prefers` tests live in `test_copeland.cpp` | `stage_04b_geometry_i_tests.md:162` |  |
| S04c-001 | P1 | P1 | fixed |  | F04 |  | confirmed | No Yolk test can catch S02b-002 (solver never leaves the centroid) | `stage_04c_geometry_ii_tests.md:32` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04c-002 | P1 | P1 | fixed |  | F04 |  | confirmed | No test covers the even-n or supermajority line family (S02b-005) | `stage_04c_geometry_ii_tests.md:39` | Moved from F42 to F04 after Q22 was answered (both band edges; simple majority only). Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04c-003 | P2 | P2 | fixed |  | F04 |  |  | `Unanimity_ShiftsLineToOutermostVoter` is true for every k, so it cannot detect a wrongly handled k | `stage_04c_geometry_ii_tests.md:46` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04c-004 | P2 | P2 | fixed |  | F04 |  |  | Loose tolerances on the Yolk analytic tests; other Yolk assertions are vacuous | `stage_04c_geometry_ii_tests.md:53` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04c-005 | P2 | P2 | open |  | F79 |  |  | Vacuous and misnamed assertions in the integration tests | `stage_04c_geometry_ii_tests.md:60` |  |
| S04c-006 | P2 | P2 | open |  | F79 |  |  | `covers()` condition (2) is only tested where it fails or is vacuous | `stage_04c_geometry_ii_tests.md:72` |  |
| S04c-007 | P2 | P2 | open |  | F79 |  |  | No uncovered-set test uses a non-default `DistConfig` | `stage_04c_geometry_ii_tests.md:79` |  |
| S04c-008 | P2 | P2 | open |  | F65 | Q25 |  | Uncovered-set boundary: tests cannot detect a wrong set, degenerate hulls, resolution handling or the default | `stage_04c_geometry_ii_tests.md:86` |  |
| S04c-009 | P2 | P2 | fixed |  | F04 |  |  | Missing edge-case tests for `yolk_2d` and the quantile lines | `stage_04c_geometry_ii_tests.md:97` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04c-010 | P2 | P2 | open |  | F49 |  |  | The weighted-versus-unweighted majority test uses odd n only, so it cannot catch S02b-006 (Decision: Q6) | `stage_04c_geometry_ii_tests.md:110` |  |
| S04c-011 | P2 | P2 | open |  | F79 |  |  | `uncovered_set` and `covers` edge cases are untested | `stage_04c_geometry_ii_tests.md:117` |  |
| S04c-012 | P3 | P3 | wontfix |  | F40 |  |  | Heart tests to be removed (Q1) | `stage_04c_geometry_ii_tests.md:124` | Heart material removed under Q1. |
| S04c-013 | P3 | P3 | open |  | F79 |  |  | Centrality tests have no non-finite or extreme-magnitude cases | `stage_04c_geometry_ii_tests.md:131` |  |
| S04c-014 | P3 | P3 | open |  | F79 |  |  | Misleading names, comments and small duplicates | `stage_04c_geometry_ii_tests.md:138` |  |
| S04c-015 | P3 | P3 | open |  | F42 | Q23 |  | Tests repeat the wrong Yolk citation and treat "Yolk centre ∈ uncovered set" as a guarantee | `stage_04c_geometry_ii_tests.md:151` |  |
| S04c-016 | P3 | P3 | open |  | F50 |  |  | Condorcet and core expectations rely on sampled-polygon emptiness (Decision: Q5) | `stage_04c_geometry_ii_tests.md:158` |  |
| S04d-001 | P1 | P1 | open |  | F51 |  | confirmed | Election-feedback test asserts lowest-index voter tie, seat tie and leader tie, all of which Q7/Q26 change | `stage_04d_aggregation_competition_tests.md:84` | Voter and leader ties change under Q7; the seat-tie expectation waits for Q26 (F54). |
| S04d-002 | P1 | P1 | open |  | F51 |  | confirmed | Predator test asserts that the first of two jointly largest parties is the target | `stage_04d_aggregation_competition_tests.md:91` | Predator ties among others under Q7; a Predator tied with itself waits for Q29 (F54). |
| S04d-003 | P1 | P2 | open |  | F30 | Q28 | confirmed severity changed | Four tests encode `is_majority_consistent` as "is the Condorcet winner" (S02c-003); Q28 is open | `stage_04d_aggregation_competition_tests.md:98` |  |
| S04d-004 | P1 | P1 | fixed |  | F05 |  | confirmed | Hare tests use binary-exact quotients, so S02c-001 is invisible | `stage_04d_aggregation_competition_tests.md:109` | Fixed in 3232d08 (PR #17), 2026-12-20. |
| S04d-005 | P1 | P2 | open |  | F29 | Q27 | confirmed severity changed | `pairwise_ranking` is tested only on a profile where it agrees with Copeland (S02c-002) | `stage_04d_aggregation_competition_tests.md:116` |  |
| S04d-006 | P1 | P1 | fixed |  | F10 |  | confirmed | No test of out-of-range indices for the Condorcet and majority predicates (S02c-004) | `stage_04d_aggregation_competition_tests.md:123` | Fixed in f1ec6a8, 2026-12-21. |
| S04d-007 | P1 | P2 | decided |  | F46 |  | decided | Seeded tests cannot detect draw-order or portability changes (SCP-004, S02d-005, Q4) | `stage_04d_aggregation_competition_tests.md:130` | Stage 10: Q4 Implies lists profile_generators and golden-value tests. |
| S04d-008 | P1 | P1 | fixed |  | F07 |  | confirmed | No test for an Aggregator with no supporters (S02d-001) | `stage_04d_aggregation_competition_tests.md:137` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S04d-009 | P1 | P1 | open |  | F31 | Q32 | confirmed | Share-delta step test locks in the zero first step and nothing checks that anyone ever moves (S02d-002) | `stage_04d_aggregation_competition_tests.md:144` |  |
| S04d-010 | P1 | P1 | fixed |  | F07 |  | confirmed | Reflect boundary policy: one bounce at the upper bound is the only test (S02d-003) | `stage_04d_aggregation_competition_tests.md:151` | Hang and lower-bound tests go ahead; heading after a bounce waits for Q30 (F54). Fixed in d0a9986 (PR #18), 2026-12-20. |
| S04d-011 | P1 | P1 | fixed |  | F07 |  | confirmed | Signature test uses small magnitudes; cycle detection is tested only with a stationary state (S02d-004, S02d-013) | `stage_04d_aggregation_competition_tests.md:158` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S04d-012 | P1 | P2 | decided |  | F51 |  | decided | No test that a run without a `StreamManager` is rejected, or that jitter without one is an error (S02d-006) | `stage_04d_aggregation_competition_tests.md:165` | Stage 10: Q7 test list names the missing-StreamManager error. |
| S04d-013 | P2 | P2 | fixed |  | F18 |  |  | Test asserts that a profile with zero alternatives is accepted (S02c-007) | `stage_04d_aggregation_competition_tests.md:172` | Fixed in 9eebc0e, 2026-12-22. |
| S04d-014 | P2 | P2 | open |  | F80 |  |  | "Reproducible from a seed" tests in the engine and runner do not depend on the seed | `stage_04d_aggregation_competition_tests.md:179` |  |
| S04d-015 | P2 | P2 | open |  | F80 |  |  | Large parts of the strategy code are never executed or never checked for randomness | `stage_04d_aggregation_competition_tests.md:188` |  |
| S04d-016 | P2 | P2 | open |  | F80 |  |  | Several assertions are too weak to detect a wrong implementation | `stage_04d_aggregation_competition_tests.md:199` |  |
| S04d-017 | P2 | P2 | fixed |  | F07 |  |  | Termination and step/engine validation branches are untested (S02d-010) | `stage_04d_aggregation_competition_tests.md:217` | Fixed in d0a9986 (PR #18), 2026-12-20. |
| S04d-018 | P2 | P2 | merged | S02c-009 | F05 |  |  | Seat-allocation tests miss every error branch and pin lowest-index ties that Q26 has left open | `stage_04d_aggregation_competition_tests.md:224` | Same seat-allocation test gap; the pinned tie part waits for Q26. Primary S02c-009 fixed: fixed in 3232d08 (PR #17), 2026-12-20. The pinned tie tests are now marked "pending Q26"; the tie rule itself stays in F54. |
| S04d-019 | P2 | P2 | open |  | F53 |  |  | Registry test and Hunter fixtures depend on `hunter_sticker` and on `previous_round_metrics` (Q8) | `stage_04d_aggregation_competition_tests.md:231` |  |
| S04d-020 | P2 | P2 | open |  | F44 |  |  | No test of the default tie-break (Q3) | `stage_04d_aggregation_competition_tests.md:238` |  |
| S04d-021 | P2 | P2 | open |  | F80 |  |  | No engine test asserts a multi-round trajectory with hand-computed values | `stage_04d_aggregation_competition_tests.md:245` |  |
| S04d-022 | P2 | P2 | open |  | F80 |  |  | Distance configuration and dimension coverage is narrow | `stage_04d_aggregation_competition_tests.md:254` |  |
| S04d-023 | P2 | P2 | open |  | F80 |  |  | Other earlier P2 findings with no test that could fail | `stage_04d_aggregation_competition_tests.md:261` |  |
| S04d-024 | P3 | P3 | open |  | F80 |  |  | Naming, duplication and stale comments | `stage_04d_aggregation_competition_tests.md:268` |  |
| S04d-025 | P3 | P3 | open |  | F46 |  |  | Seeded sites in this slice that need Q4 golden-value tests (additional instances) | `stage_04d_aggregation_competition_tests.md:287` |  |
| S04d-026 | P3 | P3 | question |  | F54 | Q26 Q27 Q28 Q29 Q30 Q32 |  | Tests that pin behaviour awaiting an open owner question | `stage_04d_aggregation_competition_tests.md:294` |  |
| S04e-001 | P1 | P2 | fixed |  | F12 |  | confirmed severity changed | No test can catch the count-overflow bugs (S03a-004, S03a-005, SCP-003, S03c-004), and each would crash the binary | `stage_04e_c_api_tests_i.md:28` | Fixed in 6ead2dc, 2026-12-21. `CApi_Counts` tests in `tests/unit/test_c_api.cpp`; they run inside the normal test program because the calls can no longer crash. A sanitizer run is still S04e-017 (F96, Q57). |
| S04e-002 | P1 | P2 | open |  | F37 |  | confirmed severity changed | No test exercises the failing-factory leak path (S03a-001) | `stage_04e_c_api_tests_i.md:35` |  |
| S04e-003 | P1 | P2 | fixed |  | F13 |  | confirmed severity changed | No test passes an unknown enum value (S03a-002, S03c-003, S03h-002) | `stage_04e_c_api_tests_i.md:42` | Fixed in a49ae58, 2026-12-21. `CApi_Options` tests. A sanitizer run is still S04e-017 (F96, Q57). |
| S04e-004 | P1 | P2 | fixed |  | F14 |  | confirmed severity changed | No test covers non-finite or hostile values in the competition and 1D-winset entry points (S03c-001, S03c-002, S03a-006) | `stage_04e_c_api_tests_i.md:49` | Fixed in 088f863, 2026-12-21. `CApi_CompetitionInputs` and `CApi_WinsetInterval1d` tests. |
| S04e-005 | P1 | P2 | fixed |  | F11 |  | confirmed severity changed | `scs_level_set_to_polygon` and `scs_competition_trace_strategy_kinds` have no test for the inputs that break them (S03a-003, S03c-005) | `stage_04e_c_api_tests_i.md:56` | Level set half fixed in 5199573, 2026-12-21 (C API, R and Python tests). Strategy-kinds half tested in 088f863 (F14), 2026-12-21, for every trace reader. |
| S04e-006 | P1 | P2 | decided |  | F49 |  | decided | The weighted-majority tests use threshold 0.5 as "simple" and cannot catch S03h-001 (Q6) | `stage_04e_c_api_tests_i.md:63` | Stage 10: Q6 Implies lists the tests; ignored return codes are new. |
| S04e-007 | P2 | P2 | open |  | F81 |  |  | Convex-hull tests check vertex counts, not vertices | `stage_04e_c_api_tests_i.md:70` |  |
| S04e-008 | P2 | P2 | fixed |  | F08 |  |  | Voronoi tests check sizes, not geometry; coincident sites (Q7) untested and would fail today | `stage_04e_c_api_tests_i.md:76` | Coincident-site test goes in F52 (Q7, Q24). Fixed in f803d66, 2026-12-21. |
| S04e-009 | P2 | P2 | open |  | F81 |  |  | Winset query tests cannot detect wrong containment, bounding box or hole flags | `stage_04e_c_api_tests_i.md:82` |  |
| S04e-010 | P2 | P2 | open |  | F81 |  |  | Boolean, weighted and veto winset tests assert only `is_empty` | `stage_04e_c_api_tests_i.md:88` |  |
| S04e-011 | P2 | P2 | open |  | F81 |  |  | Distance and loss tests do not pin the metric, the weights or the loss families | `stage_04e_c_api_tests_i.md:94` |  |
| S04e-012 | P2 | P2 | open |  | F81 |  |  | Level-set and polygon tests check shape and size, not vertices or centre (S03a-011); ellipse and superellipse sampling never run | `stage_04e_c_api_tests_i.md:105` |  |
| S04e-013 | P2 | P2 | open |  | F46 |  |  | RNG tests ignore return codes and assert only ranges; no golden values (Q4) | `stage_04e_c_api_tests_i.md:111` |  |
| S04e-014 | P2 | P2 | open |  | F51 |  |  | Competition tests run with `mgr = NULL`, contradicting Q7 | `stage_04e_c_api_tests_i.md:117` |  |
| S04e-015 | P2 | P2 | open |  | F55 |  |  | Competition coverage is one static scenario; accessors, error paths and Q10 behaviour untested | `stage_04e_c_api_tests_i.md:123` |  |
| S04e-016 | P2 | P2 | open |  | F50 |  |  | No test for `scs_winset_2d_export_boundary` errors, invalid `k`, or the Q5 near-Plott cases | `stage_04e_c_api_tests_i.md:135` |  |
| S04e-017 | P2 | P2 | question |  | F96 | Q57 |  | CI runs `test_c_api` on Release only, with no sanitizer or leak check | `stage_04e_c_api_tests_i.md:141` |  |
| S04e-018 | P2 | P2 | open |  | F64 |  |  | Extreme magnitudes untested: SCP-001, SCP-002, S03a-007, S03a-009, S03c-007 | `stage_04e_c_api_tests_i.md:147` |  |
| S04e-019 | P3 | P3 | open |  | F45 |  |  | Q2 (exact Minkowski at p ≥ 100) has no test at the C API and would fail today | `stage_04e_c_api_tests_i.md:153` |  |
| S04e-020 | P3 | P3 | open |  | F81 |  |  | Misleading names, comments and dead code | `stage_04e_c_api_tests_i.md:159` |  |
| S04e-021 | P3 | P3 | open |  | F81 |  |  | Duplicated tests and helpers, scattered groups, message checks too weak | `stage_04e_c_api_tests_i.md:164` |  |
| S04f-001 | P1 | P1 | fixed |  | F04 |  | confirmed | Yolk tests cannot detect that the solver returns the centroid (S02b-002, P0) | `stage_04f_c_api_tests_ii.md:42` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04f-002 | P1 | P2 | fixed |  | F01 |  | confirmed severity changed | No test for the unregistered-stream abort (S03b-001, P0); no random tie-break success path anywhere in the range | `stage_04f_c_api_tests_ii.md:58` | Fixed in 9e9f164 (PR #9), 2026-12-19. |
| S04f-003 | P1 | P2 | fixed |  | F10 |  | confirmed severity changed | No test for duplicate alternatives in the uncovered set (S03b-003) | `stage_04f_c_api_tests_ii.md:65` | Fixed in f1ec6a8, 2026-12-21. |
| S04f-004 | P1 | P2 | fixed |  | F10 |  | confirmed severity changed | No test for out-of-range indices in the Condorcet predicates (S03b-006, S02c-004); the pair of tests cannot tell the two predicates apart | `stage_04f_c_api_tests_ii.md:72` | Fixed in f1ec6a8, 2026-12-21. The Felsenthal counter-example waits for Q28 and goes in F30. |
| S04f-005 | P1 | P2 | fixed |  | F12 |  | confirmed severity changed | No test of zero, negative or overflowing counts (S03b-002, S03b-009) | `stage_04f_c_api_tests_ii.md:79` | Fixed in 6ead2dc, 2026-12-21. `CApi_Counts` tests cover 0, negative and too-large counts for 45 function-and-count pairs. |
| S04f-006 | P1 | P2 | fixed |  | F04 |  | confirmed severity changed | No Yolk test at realistic coordinate scales (S03b-004) | `stage_04f_c_api_tests_ii.md:91` | Fixed in 9cd0f65 (PR #16), 2026-12-20. |
| S04f-007 | P1 | P2 | decided |  | F46 |  | confirmed severity changed | Seeded tests assert no values, so they cannot catch a change in draw order or algorithm (S03b-005, SCP-004, Q4) | `stage_04f_c_api_tests_ii.md:98` | Q4 Implies golden-value test; same reasoning Stage 10 gave for S04d-007. |
| S04f-008 | P2 | P2 | open |  | F65 | Q25 |  | Uncovered-set boundary tests accept a single-vertex result and never check a vertex | `stage_04f_c_api_tests_ii.md:105` |  |
| S04f-009 | P2 | P2 | open |  | F82 |  |  | Condorcet, core and Copeland tests miss every "not found" case and do not check score values | `stage_04f_c_api_tests_ii.md:112` |  |
| S04f-010 | P2 | P2 | open |  | F82 |  |  | Ranking tests all expect the identity permutation; tie-break tests mostly contain no tie | `stage_04f_c_api_tests_ii.md:119` |  |
| S04f-011 | P2 | P2 | open |  | F37 |  |  | The undersized-buffer paths, and the inconsistent error codes (S03b-013, S03h-003), are almost entirely untested | `stage_04f_c_api_tests_ii.md:126` |  |
| S04f-012 | P2 | P2 | fixed |  | F13 |  |  | Enum, `tie_break`, `grid_resolution` and `num_samples` validation is untested | `stage_04f_c_api_tests_ii.md:133` | Fixed in a49ae58, 2026-12-21. Option and tie-break tests are in `CApi_Options`. Of the other inputs in the title, the Yolk ones were fixed in F04 and `grid_resolution` below 2 is S03b-011 (F64). |
| S04f-013 | P2 | P2 | fixed |  | F14 |  |  | Non-finite and extreme-value tests skip most of the functions in the range | `stage_04f_c_api_tests_ii.md:140` | Fixed in 088f863, 2026-12-21. `CApi_NonFiniteInput` tests cover the listed functions with NaN and both infinities. The finite-but-extreme case is left for S03a-007 (F64), which is not fixed. |
| S04f-014 | P2 | P2 | open |  | F37 |  |  | Constructor failure paths never run, so the handle leak (S03b-007, S03a-001) cannot show up; constructor assertions are weak | `stage_04f_c_api_tests_ii.md:147` |  |
| S04f-015 | P2 | P2 | open |  | F82 |  |  | Voter-sampler tests are weak | `stage_04f_c_api_tests_ii.md:154` |  |
| S04f-016 | P2 | P2 | open |  | F82 |  |  | Q18 weight rejection is only partly tested | `stage_04f_c_api_tests_ii.md:161` |  |
| S04f-017 | P2 | P2 | open |  | F82 |  |  | Spatial approval: no equality-at-threshold or empty-result test | `stage_04f_c_api_tests_ii.md:168` |  |
| S04f-018 | P2 | P2 | open |  | F82 |  |  | The three centrality functions have no C API test | `stage_04f_c_api_tests_ii.md:175` |  |
| S04f-019 | P3 | P3 | open |  | F82 |  |  | The error-buffer contract is tested only through `scs_api_version` | `stage_04f_c_api_tests_ii.md:182` |  |
| S04f-020 | P2 | P2 | open |  | F82 |  |  | `CApi_Winset.UnionSelf_NonEmpty` checks too little for its stated property | `stage_04f_c_api_tests_ii.md:189` |  |
| S04f-021 | P3 | P3 | wontfix |  | F40 |  |  | Heart tests to be removed (Q1) | `stage_04f_c_api_tests_ii.md:196` | Heart material removed under Q1. |
| S04f-022 | P3 | P3 | open |  | F82 |  |  | Hygiene: misleading names and comments, duplicate tests, fragile setup | `stage_04f_c_api_tests_ii.md:203` |  |
| S05a-001 | P0 | P0 | fixed |  | F03 |  | confirmed | `profile_from_utility_matrix()` reads a matrix column by column | `stage_05a_r_code.md:40` | Fixed in f2240ea (PR #14), 2026-12-19. |
| S05a-002 | P0 | P0 | merged | S05b-001 | F02 |  | confirmed | A zero-length value in any config constructor segfaults R | `stage_05a_r_code.md:47` | Same crash: R constructors keep zero-length values, glue reads element 0. Validate in both. Primary S05b-001 fixed: fixed in ce03072 (PR #13), 2026-12-19. |
| S05a-003 | P0 | P1 | fixed |  | F02 |  | confirmed severity changed | `pairwise_ranking_from_matrix()` trusts `n_alts`, reads past the matrix, and crashes | `stage_05a_r_code.md:54` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05a-004 | P1 | P0 | merged | S05b-003 | F02 |  | confirmed | No R function compares a vector's length with the count it is paired with, so shorter vectors are read past their end | `stage_05a_r_code.md:61` | R-code view of the unchecked lengths; covers competition positions too (S05b-004). Takes P0. Primary S05b-003 fixed: fixed in ce03072 (PR #13), 2026-12-19. |
| S05a-005 | P1 | P1 | fixed |  | F16 |  | confirmed | Competition runs default to one dimension and silently ignore 2D data | `stage_05a_r_code.md:72` | Fixed in c626b62, 2026-12-22. The default dist_config is NULL: the number of dimensions is the number of position values per competitor (1 or 2), and a dist_config with weights must carry one per dimension. The silent 1D run was already an error since F02. |
| S05a-006 | P1 | P1 | merged | S05b-006 | F15 |  | confirmed | R turns seeds that Python rejects into other seeds | `stage_05a_r_code.md:79` | Same seed conversion; R wrapper passes as.double, glue casts. Fix in one place. |
| S05a-007 | P1 | P1 | fixed |  | F15 |  | confirmed | `uniform_choice`, `uniform_int` and `skip` convert numbers without a check | `stage_05a_r_code.md:92` | Fixed in 5698113, 2026-12-22. Whole numbers are checked in R and Python with one sentence; uniform_choice returns a double in R. |
| S05a-008 | P1 | P1 | open |  | F28 | Q62 | confirmed | The default loss function differs between R and Python | `stage_05a_r_code.md:99` |  |
| S05a-009 | P1 | P1 | fixed |  | F19 |  | confirmed | Argument names, argument order, return shapes and key names differ from Python | `stage_05a_r_code.md:106` | Fixed in 85ef7c8, 2026-12-23. Names, order and the listed return values (`core_2d`, the boundary names) are the same. Other return shapes that follow each language's habits are listed in `docs/status/follow_up_queue.md`. |
| S05a-010 | P1 | P1 | merged | S05b-005 | F11 |  | confirmed severity changed | `level_set_to_polygon()` trusts a hand-edited list and can crash or return filler vertices | `stage_05a_r_code.md:118` | R path of the same unchecked level-set list; Stage 10 rated P2, takes primary P1. |
| S05a-011 | P2 | P2 | open |  | F67 |  |  | Handle objects have no release method, and R6's shallow `clone()` is still exposed | `stage_05a_r_code.md:129` |  |
| S05a-012 | P2 | P2 | fixed |  | F15 |  |  | Stream-name checking depends on an allowlist that R does not record and that can be switched off by accident | `stage_05a_r_code.md:136` | Fixed in 5698113, 2026-12-22. An empty or NA list of names is refused in R and Python. The crash on a mistyped name was fixed by F01, so R keeps no list of its own. With no names registered any name is accepted: documented design, kept. |
| S05a-013 | P2 | P2 | fixed |  | F17 |  |  | Whole-number arguments are truncated, wrapped to `NA`, or accepted from strings and logicals | `stage_05a_r_code.md:143` | Fixed in 3d7b3dc, 2026-12-22. The competition settings were fixed in F02 and F16. |
| S05a-014 | P2 | P2 | fixed |  | F17 |  |  | Extra, odd-length and zero-length arguments are ignored or give raw R/C error text | `stage_05a_r_code.md:154` | Fixed in 3d7b3dc and 87aa844, 2026-12-22. Stream names were fixed in F15 and round numbers in F16. |
| S05a-015 | P2 | P2 | open |  | F51 |  |  | The jitter documentation is wrong in R, and Python has none; jitter has narrower effect than any doc says | `stage_05a_r_code.md:164` |  |
| S05a-016 | P2 | P2 | open |  | F66 |  |  | `k` is accepted by `pairwise_matrix_2d()` and has no effect | `stage_05a_r_code.md:171` |  |
| S05a-017 | P3 | P3 | open |  | F50 |  |  | R docs claim exact winset and core emptiness (Q5) | `stage_05a_r_code.md:178` |  |
| S05a-018 | P3 | P3 | open |  | F47 |  |  | R `StreamManager` docs promise full reproducibility (Q4) | `stage_05a_r_code.md:185` |  |
| S05a-019 | P3 | P3 | wontfix |  | F40 |  |  | Heart is still named in an R doc (Q1, to be removed) | `stage_05a_r_code.md:192` | Heart doc text removed under Q1; NAMESPACE item too. |
| S05a-020 | P3 | P3 | open |  | F89 |  |  | Other R doc claims that do not match behaviour | `stage_05a_r_code.md:199` |  |
| S05a-021 | P3 | P3 | open |  | F95 |  |  | `NAMESPACE` was edited by hand and does not match the roxygen tags | `stage_05a_r_code.md:211` |  |
| S05a-022 | P3 | P3 | open |  | F67 |  |  | `load_scenario()` validates by file existence and gives an empty error for `NULL` | `stage_05a_r_code.md:218` |  |
| S05b-001 | P0 | P0 | fixed |  | F02 |  | confirmed | Config builders read element 0 of list elements without checking length or type; an empty element crashes R | `stage_05b_r_c_glue.md:50` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05b-002 | P0 | P0 | fixed |  | F02 |  | confirmed | `competition_run` divides by the number of weights, which can be zero | `stage_05b_r_c_glue.md:62` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05b-003 | P0 | P0 | fixed |  | F02 |  | confirmed | Lengths that the C API infers from another argument are never checked, so short vectors are read past the end | `stage_05b_r_c_glue.md:69` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05b-004 | P0 | P0 | fixed |  | F02 |  | confirmed | `competition_run` reads competitor positions and headings of unchecked length, and crashes on empty headings | `stage_05b_r_c_glue.md:81` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05b-005 | P1 | P1 | fixed |  | F11 |  | confirmed | `level_set_to_polygon` passes a hand-built level set to the C API unchecked, and reads past short vertex data | `stage_05b_r_c_glue.md:88` | Fixed in 5199573, 2026-12-21. The R wrapper checks the list by name with `.check_level_set`; the glue refuses a list that is not 7 elements of the expected kinds. No class tag: the content is checked, so R and Python stay the same. |
| S05b-006 | P1 | P1 | fixed |  | F15 |  | confirmed | Seeds and 64-bit numbers are converted with an undefined C cast, so bad seeds are silently turned into other seeds; Python rejects them | `stage_05b_r_c_glue.md:99` | Fixed in 5698113, 2026-12-22. A seed is a whole number from 0 to 2^53 - 1 in R and Python (owner's decision); the glue checks the range before it converts. |
| S05b-007 | P1 | P1 | merged | S05a-007 | F15 |  | confirmed | `uniform_choice` returns an `int` and wraps to negative numbers for n above 2^31 | `stage_05b_r_c_glue.md:116` | uniform_choice part of S05a-007, which also covers uniform_int and skip. |
| S05b-008 | P2 | P2 | fixed |  | F16 |  |  | NA and non-whole numbers become `INT_MIN`, true, or a truncated value without notice | `stage_05b_r_c_glue.md:123` | Fixed in c626b62, 2026-12-22. Competition part fixed: num_runs and round numbers are read with scs_r_whole and checked in R with .check_whole; the settings constructors were fixed in F02. The whole numbers outside competition (for example winset_2d n_samples, approval_scores_topk k, draw_voters n) are carried by S05a-013 in F17. |
| S05b-009 | P2 | P1 | merged | S03a-006 | F14 |  |  | `r_scs_winset_interval_1d` does not check finiteness, and a NaN or NA voter changes or erases the result | `stage_05b_r_c_glue.md:130` | R effect of the C API gap; Stage 10 rated P2, takes primary P1. |
| S05b-010 | P2 | P2 | fixed |  | F15 |  |  | Stream names are passed as raw bytes: the same name can give different streams, `NA` becomes "NA", and an empty name reads past the vector | `stage_05b_r_c_glue.md:137` | Fixed in 5698113, 2026-12-22. One glue helper passes every stream name as UTF-8 and refuses NA, empty and length other than 1. |
| S05b-011 | P2 | P2 | open |  | F67 |  |  | Handle helpers do not check the type of the SEXP; finalizers fail on NULL | `stage_05b_r_c_glue.md:144` |  |
| S05b-012 | P3 | P3 | open |  | F53 |  |  | The trace strategy label table in C still lists `hunter_sticker` | `stage_05b_r_c_glue.md:151` |  |
| S05b-013 | P3 | P3 | open |  | F67 |  |  | The glue casts an `int` buffer to an enum pointer | `stage_05b_r_c_glue.md:158` |  |
| S05b-014 | P3 | P3 | fixed |  | F02 |  |  | Counts are computed as `int` products and `(int)XLENGTH` | `stage_05b_r_c_glue.md:165` | Fixed in ce03072 (PR #13), 2026-12-19. Counts are now checked against the int range; rejecting odd-length coordinate vectors is F17. |
| S05b-015 | P3 | P3 | fixed |  | F02 |  |  | Voronoi glue trusts the length of `n_sites` and holds C memory across R allocations | `stage_05b_r_c_glue.md:172` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05b-016 | P3 | P3 | open |  | F68 |  |  | Error text from the glue is inconsistent | `stage_05b_r_c_glue.md:179` |  |
| S05b-017 | P3 | P3 | open |  | F94 |  |  | Registration hygiene | `stage_05b_r_c_glue.md:186` |  |
| S05b-018 | P3 | P3 | open |  | F43 |  |  | Build embeds the library path and nothing compares versions at load | `stage_05b_r_c_glue.md:193` |  |
| S05c-001 | P0 | P0 | fixed |  | F02 |  | confirmed | `weighted_majority_prefers_2d` does not check that `weights` has one entry per voter; the C call reads past the array | `stage_05c_python_infra.md:42` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05c-002 | P1 | P1 | merged | S05a-008 | F28 | Q62 | confirmed | The default loss function and threshold differ between R and Python | `stage_05c_python_infra.md:49` | Python side of the same default-loss difference (coordinator note). |
| S05c-003 | P1 | P1 | fixed |  | F19 |  | confirmed | `uncovered_set_boundary_2d` takes `k` and `grid_resolution` in opposite order in R and Python | `stage_05c_python_infra.md:56` | Fixed in 85ef7c8, 2026-12-23. Python takes `grid_resolution` before `k`, as R and the C API do. |
| S05c-004 | P1 | P1 | fixed |  | F19 |  | confirmed | `load_scenario` returns `status_quo = None` in Python and `numeric(0)` in R for 31 of the 34 scenarios | `stage_05c_python_infra.md:63` | Fixed in 85ef7c8, 2026-12-23. R returns `NULL`; a test loads all 34 scenarios in both languages. |
| S05c-005 | P2 | P2 | fixed |  | F66 |  |  | `k` is accepted in more forms in Python than in R, and negative values other than -1 are silently simple majority | `stage_05c_python_infra.md:70` | Fixed in 85ef7c8 (F19), 2026-12-23, by owner decision: Python takes `"simple"` or a whole number of at least 1, with R's sentence. |
| S05c-006 | P2 | P1 | merged | S05d-003 | F17 |  |  | Array shape is not checked; wrong-width matrices, transposed matrices and odd lengths are read as coordinate pairs | `stage_05c_python_infra.md:77` | Same flatten-and-halve helper in _types.py; adds _functions and _geometry callers. Takes P1. |
| S05c-007 | P2 | P2 | fixed |  | F15 |  |  | Seeds: floats, strings and bools are accepted and truncated; invalid seeds raise raw Python errors | `stage_05c_python_infra.md:84` | Fixed in 5698113, 2026-12-22. Same seed rule as R; bool, str and fractions are refused with a message that names the argument and the value. |
| S05c-008 | P2 | P2 | fixed |  | F15 |  |  | `StreamManager(master_seed, "voters")` registers the one-letter names "v", "o", "t", ... | `stage_05c_python_infra.md:91` | Fixed in 5698113, 2026-12-22. A single string is one name; every element must be a non-empty string. |
| S05c-009 | P2 | P2 | fixed |  | F11 |  |  | `level_set_to_polygon` with a hand-built dict: missing keys become 0, and shapes the C API should reject are accepted | `stage_05c_python_infra.md:98` | Fixed in 5199573, 2026-12-21. Same checks and sentences as R, raised as `ValueError`. A missing key is an error; a radius of 0 is allowed (see S03a-003). |
| S05c-010 | P2 | P2 | open |  | F38 |  |  | C-validated errors are not `ValueError`, while binding-validated errors are | `stage_05c_python_infra.md:105` |  |
| S05c-011 | P2 | P2 | open |  | F67 |  |  | `copy.copy(StreamManager)` shares the C pointer; the original's destruction leaves the copy dangling | `stage_05c_python_infra.md:112` |  |
| S05c-012 | P3 | P3 | open |  | F67 |  |  | StreamManager lifecycle: a failed constructor prints `AttributeError` from `__del__`, and use after close gives an unhelpful message | `stage_05c_python_infra.md:119` |  |
| S05c-013 | P3 | P3 | open |  | F43 |  |  | Library loading: a corrupt or wrong-architecture library raises a raw `OSError`; `~` and relative paths | `stage_05c_python_infra.md:126` |  |
| S05c-014 | P3 | P3 | open |  | F67 |  |  | `load_scenario(name)`: names can walk out of the scenario folder; lookup is case-insensitive on macOS only | `stage_05c_python_infra.md:133` |  |
| S05c-015 | P3 | P3 | open |  | F89 |  |  | Docstrings that say something the code does not do | `stage_05c_python_infra.md:140` |  |
| S05c-016 | P3 | P3 | open |  | F67 |  |  | Dead code and copied constants | `stage_05c_python_infra.md:153` |  |
| S05d-001 | P0 | P0 | fixed |  | F02 |  | confirmed | `weighted_winset_2d` reads `weights` past its end when it is shorter than the number of voters | `stage_05d_python_objects.md:33` | Fixed in ce03072 (PR #13), 2026-12-19. |
| S05d-002 | P1 | P1 | open |  | F51 |  | confirmed | A closed `StreamManager` passed to `competition_run` is silently treated as "no manager" | `stage_05d_python_objects.md:43` | Closed manager must raise the Q7 missing-StreamManager error, as R does. |
| S05d-003 | P1 | P1 | fixed |  | F17 |  | confirmed | Coordinate arrays are reshaped without checking shape or parity of the length | `stage_05d_python_objects.md:50` | Fixed in 3d7b3dc, 2026-12-22. One points helper per language; an n by 2 matrix is read by rows (Q38, Q65). |
| S05d-004 | P1 | P1 | fixed |  | F16 |  | confirmed | `draw_voters` is documented as ready to pass to `competition_run`, but `competition_run` rejects it | `stage_05d_python_objects.md:62` | Fixed in c626b62, 2026-12-22. A flat vector is accepted; the output of draw_voters goes straight into competition_run. |
| S05d-005 | P1 | P1 | merged | S05a-009 | F19 |  | confirmed | Argument names, order and encodings differ between R and Python in about ten functions | `stage_05d_python_objects.md:69` | Python-side listing of the same R/Python signature differences. |
| S05d-006 | P2 | P2 | fixed |  | F16 |  |  | The default `dist_config` of `competition_run` only works for 1D data, so the default call fails for 2D | `stage_05d_python_objects.md:81` | Fixed in c626b62, 2026-12-22. The default is DistanceConfig() without weights, which takes one unit weight per dimension of the data. |
| S05d-007 | P2 | P2 | fixed |  | F16 |  |  | One-dimensional competition cannot be run with flat vectors in Python | `stage_05d_python_objects.md:88` | Fixed in c626b62, 2026-12-22. Flat vectors are accepted for 1D and 2D; the dimension is the number of position values per competitor. |
| S05d-008 | P2 | P2 | fixed |  | F16 |  |  | Competition config values are coerced, not validated, in Python | `stage_05d_python_objects.md:95` | Fixed in c626b62, 2026-12-22. Whole-number settings go through check_count and stop flags through check_flag (python/src/socialchoicelab/_checks.py); num_runs through check_whole. master_seed was fixed in F15. |
| S05d-009 | P2 | P2 | fixed |  | F17 |  |  | `pairwise_ranking_from_matrix` accepts values that are not pairwise results | `stage_05d_python_objects.md:107` | Fixed in 3d7b3dc, 2026-12-22. |
| S05d-010 | P2 | P2 | open |  | F38 |  |  | Factory failures raise bare `SCSError`; other failures raise subclasses, `ValueError`, `IndexError` or raw cffi errors | `stage_05d_python_objects.md:114` |  |
| S05d-011 | P2 | P2 | open |  | F50 |  |  | `Winset.is_empty` is documented as exact, but is the sampled-polygon test (Q5) | `stage_05d_python_objects.md:121` |  |
| S05d-012 | P3 | P3 | open |  | F67 |  |  | After a handle is closed, the error says "null pointer argument", not that the object is closed | `stage_05d_python_objects.md:128` |  |
| S05d-013 | P3 | P3 | open |  | F67 |  |  | `__del__` raises `AttributeError` if `__init__` raised | `stage_05d_python_objects.md:135` |  |
| S05d-014 | P3 | P3 | open |  | F89 |  |  | `Winset.boundary` documents the wrong return type | `stage_05d_python_objects.md:142` |  |
| S05d-015 | P3 | P3 | open |  | F89 |  |  | The Python competition API has no docstrings | `stage_05d_python_objects.md:149` |  |
| S05d-016 | P3 | P3 | fixed |  | F17 |  |  | Several bad inputs surface as cffi, NumPy or `AttributeError` messages | `stage_05d_python_objects.md:156` | Fixed in 3d7b3dc and 87aa844, 2026-12-22. |
| S05d-017 | P3 | P3 | fixed |  | F16 |  |  | Duplicated code and silent fallbacks in `_competition.py` | `stage_05d_python_objects.md:168` | Fixed in c626b62, 2026-12-22. One helper (_prepare_competition_args) serves both run functions; the experiment refuses hunter_sticker as R does; an unknown distance or strategy number is an error. The error-buffer size and _prof_ptr repeats in other modules are not touched. |
| S06a-001 | P1 | P1 | fixed |  | F19 |  | partly | Default values differ for three functions (level_set_1d, plot_utility_surface, animate_competition_canvas) | `stage_06a_signature_inventory.md:27` | Fixed in 85ef7c8, 2026-12-23. `level_set_1d` needs `weight` in both; `plot_utility_surface` is 700 by 580 in both. The size of the competition animation stays with Q46 (F72). |
| S06a-002 | P1 | P1 | fixed |  | F19 |  | partly | Positional argument order differs for weighted_winset_2d and winset_with_veto_2d (new), and for three functions already reported | `stage_06a_signature_inventory.md:34` | Fixed in 85ef7c8, 2026-12-23. |
| S06a-003 | P2 | P2 | question |  | F72 | Q46 |  | Functions, classes and arguments that exist in one language only | `stage_06a_signature_inventory.md:41` |  |
| S06a-004 | P3 | P3 | fixed |  | F19 |  |  | The same job has different function names | `stage_06a_signature_inventory.md:48` | Fixed in 85ef7c8, 2026-12-23. `copy()` in both; Python has the three `make_competition_*_config` functions. `stream_manager()` stays as R's shorthand and is a noted row in `signatures.tsv`. |
| S06b-001 | P0 | P0 | fixed |  | F03 |  | confirmed | R `run_final_positions()` returns the array in the wrong layout, and the R test asserts that layout | `stage_06b_behaviour_tests.md:30` | Fixed in f2240ea (PR #14), 2026-12-19. |
| S06b-002 | P1 | P1 | open |  | F28 | Q62 | confirmed | The default-loss tests in R and Python contradict each other | `stage_06b_behaviour_tests.md:37` |  |
| S06b-003 | P1 | P1 | fixed |  | F35 |  | confirmed | R tests never pass a matrix, and R reads matrices column by column | `stage_06b_behaviour_tests.md:44` | Fixed in 0508746 (F21), 2026-12-24: the plot functions read a matrix by rows and are tested with matrices. The computing functions read a matrix by rows and are tested with matrices since F17 (3d7b3dc). The plot functions remain. Q38 and Q65 were answered on 2026-12-22 (option a: accept and read by rows). |
| S06b-004 | P1 | P2 | fixed |  | F02 |  | confirmed severity changed | No test passes malformed input to the functions where Stage 5 found crashes or silent misreads | `stage_06b_behaviour_tests.md:51` | Fixed in ce03072 (PR #13), 2026-12-19. Covers the F02 cases; tests for bad seeds, NaN/Inf competition inputs and odd-length vectors come with F14, F15 and F17. |
| S06b-005 | P1 | P2 | open |  | F49 |  | confirmed severity changed | The weighted functions are never value-tested, and R never calls two of them | `stage_06b_behaviour_tests.md:58` |  |
| S06b-006 | P1 | P2 | open |  | F83 |  | confirmed severity changed | The slice's tests run a 1D sticker and a 2D hunter and nothing else of the competition engine | `stage_06b_behaviour_tests.md:65` |  |
| S06b-007 | P1 | P1 | fixed |  | F19 |  | confirmed | R and Python accept different spellings of string arguments | `stage_06b_behaviour_tests.md:72` | Fixed in 85ef7c8, 2026-12-23. Owner decision: exact lower case in both languages. |
| S06b-008 | P1 | P1 | fixed |  | F18 |  | confirmed | A zero-alternative profile works in Python and fails in R | `stage_06b_behaviour_tests.md:79` | Fixed in 9eebc0e, 2026-12-22. R and Python already gave the same refusal since F12 (6ead2dc) and F17 (3d7b3dc); F18 added the refusal in the core. |
| S06b-009 | P2 | P2 | open |  | F83 |  |  | For many public functions no assertion looks at the value, and some are never called | `stage_06b_behaviour_tests.md:86` |  |
| S06b-010 | P2 | P2 | open |  | F45 |  |  | Non-Euclidean distances, k-majority and thresholds are never value-tested | `stage_06b_behaviour_tests.md:98` |  |
| S06b-011 | P2 | P2 | open |  | F83 |  |  | The shared fixture makes every voter equidistant from two alternatives | `stage_06b_behaviour_tests.md:105` |  |
| S06b-012 | P2 | P2 | open |  | F83 |  |  | Several assertions pass whatever the function returns | `stage_06b_behaviour_tests.md:112` |  |
| S06b-013 | P2 | P2 | open |  | F39 |  |  | The R and Python suites test different things, and no test compares the two languages | `stage_06b_behaviour_tests.md:119` |  |
| S06b-014 | P2 | P2 | open |  | F51 |  |  | Some tests assert behaviour that owner decisions will change | `stage_06b_behaviour_tests.md:126` |  |
| S06b-015 | P3 | P3 | fixed |  | F19 |  |  | The error text for the same mistake differs between the languages | `stage_06b_behaviour_tests.md:133` | Fixed in 85ef7c8, 2026-12-23. The cases the finding names give the same sentence in both languages. The 305-case comparison was not run again. |
| S06b-016 | P3 | P3 | open |  | F39 |  |  | Skip guards in the R tests would hide a broken install, and CI would not notice | `stage_06b_behaviour_tests.md:140` |  |
| S06b-017 | P3 | P3 | open |  | F83 |  |  | Naming, duplication and dead code in the tests | `stage_06b_behaviour_tests.md:147` |  |
| S06c-001 | P1 | P1 | merged | S07a-001 | F20 |  | confirmed | R sends one-element vectors as bare values; Python sends arrays, and the browser code breaks in R | `stage_06c_static_plot_tests.md:30` | S07a-001 names the four R fields that cause it. S07a-001 was fixed in e6a7bc5, 2026-12-24, with `level_values` and the demo's `pts`. |
| S06c-002 | P1 | P1 | fixed |  | F21 |  | confirmed | Invalid input to the plot functions gives different results in R and Python, and no test covers any of it | `stage_06c_static_plot_tests.md:37` | Fixed in 0508746, 2026-12-24. Every row of the table is refused or drawn the same in both; `plot_bad_inputs.tsv` holds the sentences. |
| S06c-003 | P1 | P2 | open |  | F57 |  | confirmed severity changed | No test checks a polygon coordinate or a colour value; 23 of 24 deliberate breaks pass unchanged in each language | `stage_06c_static_plot_tests.md:59` | The Q13 local-circle test needs coordinate checks; the wider gap is covered here first. |
| S06c-004 | P2 | P2 | open |  | F83 |  |  | Palette tests check text format, not colour values, and nothing links the two languages | `stage_06c_static_plot_tests.md:88` |  |
| S06c-005 | P2 | P2 | open |  | F69 |  |  | `color_by_voter = TRUE` with `theme = "bw"` raises in both languages, and no test combines them | `stage_06c_static_plot_tests.md:95` |  |
| S06c-006 | P2 | P2 | open |  | F83 |  |  | The test fixtures make wrong answers look right | `stage_06c_static_plot_tests.md:102` |  |
| S06c-007 | P2 | P2 | open |  | F59 |  |  | The utility-surface "peak is at the ideal" test is a tautology, and no test can see a ring or the surface values | `stage_06c_static_plot_tests.md:114` |  |
| S06c-008 | P2 | P2 | open |  | F39 |  |  | The compound-API interactive tests check payload shape only, and Python turns any exception into a skip | `stage_06c_static_plot_tests.md:121` |  |
| S06c-009 | P2 | P2 | open |  | F39 |  |  | Skipped tests: 23 R tests and 1 Python test can skip silently, and CI would not notice | `stage_06c_static_plot_tests.md:128` |  |
| S06c-010 | P2 | P2 | open |  | F83 |  |  | Matching R and Python tests check different things, and some tests exist in one language only | `stage_06c_static_plot_tests.md:135` |  |
| S06c-011 | P3 | P3 | open |  | F69 |  |  | Harmless payload differences between R and Python | `stage_06c_static_plot_tests.md:149` |  |
| S06c-012 | P3 | P3 | open |  | F83 |  |  | Some tests promise more than they check | `stage_06c_static_plot_tests.md:156` |  |
| S06c-013 | P3 | P3 | open |  | F69 |  |  | `scl_theme_colors("voters", "bw")` does not return the colour voters are drawn with | `stage_06c_static_plot_tests.md:163` |  |
| S06c-014 | P3 | P3 | open |  | F83 |  |  | Test helper placement and a dead helper | `stage_06c_static_plot_tests.md:170` |  |
| S06d-001 | P1 | P1 | open |  | F77 |  | confirmed | All ten fixtures are one static run, so every frame is identical and time-ordered errors cannot show | `stage_06d_competition_canvas_tests.md:33` |  |
| S06d-002 | P1 | P1 | open |  | F77 |  | confirmed | No assertion checks a coordinate, index or value in the payload: 15 of 16 injected faults pass in both languages | `stage_06d_competition_canvas_tests.md:40` |  |
| S06d-003 | P1 | P1 | open |  | F77 |  | confirmed | No test shows that overlays follow the run's metric or weights; the regression test for the 2026-10-10 fix cannot detect its reversal | `stage_06d_competition_canvas_tests.md:71` |  |
| S06d-004 | P1 | none | decided |  | F58 |  | decided | Q13: the statistics panel computes Euclidean distances in the browser, and no payload field or test exists for it | `stage_06d_competition_canvas_tests.md:78` | Stage 10: wholly Q13 Implies (stats panel, payload fields, tests). |
| S06d-005 | P1 | P1 | fixed |  | F08 |  | confirmed | The Voronoi fixture hides S02b-004, and no test covers co-located competitors (Q7) | `stage_06d_competition_canvas_tests.md:85` | Co-located competitor test goes in F52 (Q7, Q24). Fixed in f803d66, 2026-12-21. |
| S06d-006 | P1 | P2 | open |  | F50 |  | partly | Empty and near-empty winsets are never tested, and the canvas reproduces the Q5 false-empty cases | `stage_06d_competition_canvas_tests.md:92` |  |
| S06d-007 | P1 | P1 | open |  | F22 |  | confirmed | A Python-saved file with an empty 1D winset cannot be loaded in R, and no test loads a file written by the other language | `stage_06d_competition_canvas_tests.md:99` |  |
| S06d-008 | P1 | P1 | open |  | F22 |  | confirmed | An R widget saved with the default size cannot be rendered after `load_competition_canvas()` | `stage_06d_competition_canvas_tests.md:106` |  |
| S06d-009 | P1 | P1 | fixed |  | F21 |  | confirmed | `voters` with a malformed shape is accepted by both languages and read differently; nothing checks it against the trace's voters | `stage_06d_competition_canvas_tests.md:113` | Fixed in 0508746, 2026-12-24. The animation checks the shape and the values of `voters`. It cannot compare them with the voters of the run, because the trace does not store them (`follow_up_queue.md`). |
| S06d-010 | P1 | P1 | open |  | F22 |  | confirmed | A zero-round run gives different frames in R and Python | `stage_06d_competition_canvas_tests.md:120` |  |
| S06d-011 | P2 | P2 | open |  | F23 |  |  | The size limits are tested at one value; the boundary, 1D and bad values are not | `stage_06d_competition_canvas_tests.md:127` |  |
| S06d-012 | P2 | P2 | open |  | F23 |  |  | `winset_k` is never tested, and it is ignored in 1D in both languages | `stage_06d_competition_canvas_tests.md:134` |  |
| S06d-013 | P2 | P2 | open |  | F22 |  |  | Saved files: no version check, malformed files give raw errors that differ between languages, and no test covers them | `stage_06d_competition_canvas_tests.md:141` |  |
| S06d-014 | P2 | P2 | open |  | F77 |  |  | Three Python assertions are vacuous, and some R and Python tests of the same name differ in strength | `stage_06d_competition_canvas_tests.md:148` |  |
| S06d-015 | P2 | P2 | open |  | F77 |  |  | Options and validation that no canvas test runs | `stage_06d_competition_canvas_tests.md:160` |  |
| S06d-016 | P2 | P2 | open |  | F51 |  |  | Every fixture runs a competition without a `StreamManager`, which Q7 and S02d-006 say should be an error | `stage_06d_competition_canvas_tests.md:171` |  |
| S06d-017 | P2 | P2 | open |  | F77 |  |  | No test runs or parses the JavaScript | `stage_06d_competition_canvas_tests.md:178` |  |
| S06d-018 | P2 | P2 | open |  | F22 |  |  | `overlays_static` is `null` in the Python 2D payload and absent in R | `stage_06d_competition_canvas_tests.md:185` |  |
| S06d-019 | P3 | P3 | open |  | F39 |  |  | R skips 39 of 41 canvas tests when the library cannot be called, and CI would not notice | `stage_06d_competition_canvas_tests.md:192` |  |
| S06d-020 | P3 | P3 | open |  | F77 |  |  | Fixtures are copied between files, and the R test files redefine the same helper | `stage_06d_competition_canvas_tests.md:199` |  |
| S06d-021 | P3 | P3 | open |  | F22 |  |  | R saves numbers rounded to 15 significant digits; Python saves 17 | `stage_06d_competition_canvas_tests.md:206` |  |
| S07a-001 | P1 | P1 | fixed |  | F20 |  | confirmed | Source of S06c-001: four R payload fields are plain vectors, and no single JSON setting fixes them | `stage_07a_static_plot_bindings.md:27` | Fixed in e6a7bc5, 2026-12-24. The four fields are marked with `I()`; no voters and no alternatives give empty name arrays; tests read the JSON. Fix with I() per field or one normalising step in JS (S07c-002). |
| S07a-002 | P1 | P1 | question |  | F36 | Q39 | confirmed | Python layer functions change the figure they are given; R returns a copy | `stage_07a_static_plot_bindings.md:35` | Under Q39 option (b) only a document changes. |
| S07a-003 | P1 | P1 | fixed |  | F35 |  | confirmed | A matrix of voters is read column by column in R (wrong voters, no error) and row by row in Python | `stage_07a_static_plot_bindings.md:42` | Fixed in 0508746 (F21), 2026-12-24: every plot function reads a matrix by rows. Q38 and Q65 were answered on 2026-12-22 (option a: accept and read by rows). |
| S07a-004 | P1 | P1 | open |  | F34 | Q37 | partly | Python page builders put user text into the HTML without escaping: a `</script>` in a title, name or label runs a second script | `stage_07a_static_plot_bindings.md:49` |  |
| S07a-005 | P1 | P1 | fixed |  | F21 |  | confirmed | A NaN voter gives different pictures: R draws it at x = 0, Python turns the whole x axis into NaN | `stage_07a_static_plot_bindings.md:57` | Fixed in 0508746, 2026-12-24. A non-finite voter, alternative or status quo is an error that names the value and its position. |
| S07a-006 | P2 | P2 | open |  | F34 | Q37 |  | A name or title containing `<!--<script>` breaks the page in both languages | `stage_07a_static_plot_bindings.md:64` |  |
| S07a-007 | P2 | P2 | fixed |  | F21 |  |  | Odd-length `voters`: Python sends arrays of different length, R drops the last number | `stage_07a_static_plot_bindings.md:70` | Fixed in 0508746, 2026-12-24. |
| S07a-008 | P2 | P2 | question |  | F70 | Q41 |  | The default axis range ignores the layers, uses an absolute minimum padding, and always includes the origin | `stage_07a_static_plot_bindings.md:76` |  |
| S07a-009 | P2 | P2 | open |  | F70 | Q40 |  | Winset holes are drawn by painting a fixed near-white colour over the figure | `stage_07a_static_plot_bindings.md:83` |  |
| S07a-010 | P2 | P2 | open |  | F69 |  |  | `layer_uncovered_set` has no `dist_config` or `k`, so its automatic boundary is always Euclidean with simple majority | `stage_07a_static_plot_bindings.md:90` |  |
| S07a-011 | P2 | P2 | open |  | F69 |  |  | R `save_plot` leaves a `<name>_files` folder (about 920 KB) next to every saved file | `stage_07a_static_plot_bindings.md:97` |  |
| S07a-012 | P2 | P2 | open |  | F70 | Q44 |  | R has argument aliases and value coercions that Python does not | `stage_07a_static_plot_bindings.md:104` |  |
| S07a-013 | P2 | P2 | open |  | F50 |  |  | An empty winset gives no signal, and "empty" is the polygon-level answer | `stage_07a_static_plot_bindings.md:110` |  |
| S07a-014 | P2 | P2 | open |  | F34 | Q37 |  | `_html_from_payload` fails on a null title, and the three page builders are copies that have drifted | `stage_07a_static_plot_bindings.md:117` | Rebuild the three page builders once, with the escaping. |
| S07a-015 | P3 | P3 | question |  | F70 | Q42 |  | Layers do not inherit the figure's theme; `color_by_voter` colours repeat and are not shown anywhere else | `stage_07a_static_plot_bindings.md:123` |  |
| S07a-016 | P3 | P3 | open |  | F69 |  |  | Dead parameters, a dead helper, and one wrong documentation sentence | `stage_07a_static_plot_bindings.md:129` |  |
| S07a-017 | P3 | P3 | open |  | F69 |  |  | `save_plot` differences between R and Python | `stage_07a_static_plot_bindings.md:134` |  |
| S07a-018 | P3 | P3 | open |  | F23 |  |  | No size guard on per-voter layers; R's layer loop is quadratic | `stage_07a_static_plot_bindings.md:139` |  |
| S07b-001 | P1 | P1 | open |  | F32 | Q34 | confirmed | The "Final" frame shows positions after the last move with vote shares and seats from before it | `stage_07b_competition_surface_bindings.md:34` |  |
| S07b-002 | P1 | P1 | open |  | F34 | Q37 | confirmed | Python writes names and titles into the competition and surface pages without escaping; R escapes | `stage_07b_competition_surface_bindings.md:42` |  |
| S07b-003 | P1 | P1 | open |  | F23 |  | confirmed | `winset_max` does not count voters, so the winset guard lets through runs that take minutes to hours; each winset is also built twice | `stage_07b_competition_surface_bindings.md:49` |  |
| S07b-004 | P2 | P2 | open |  | F23 |  |  | R spends 10 s to 100 s turning the indifference-curve payload into JSON; Python builds the same data in under a second | `stage_07b_competition_surface_bindings.md:56` |  |
| S07b-005 | P2 | P2 | open |  | F22 |  |  | A frame with no overlays is `{}` in Python and `[]` in R | `stage_07b_competition_surface_bindings.md:63` |  |
| S07b-006 | P2 | P2 | open |  | F72 | Q45 |  | `theme = "bw"` raises in the competition animation in both languages, though the documentation says the options match `plot_spatial_voting` | `stage_07b_competition_surface_bindings.md:70` |  |
| S07b-007 | P2 | P2 | open |  | F72 | Q45 |  | With more than 8 competitors two or more competitors get the same colour | `stage_07b_competition_surface_bindings.md:77` |  |
| S07b-008 | P2 | P2 | question |  | F72 | Q47 |  | 1D centroid and median markers are computed in the bindings, and give different values for zero voters | `stage_07b_competition_surface_bindings.md:84` | Under Q47 option (b) only the zero-voter difference remains. |
| S07b-009 | P2 | P2 | open |  | F59 |  |  | `ideal_u` is the largest utility on the grid, not the utility at the ideal point, so the ideal-point marker is wrong when the ideal is outside the window | `stage_07b_competition_surface_bindings.md:91` |  |
| S07b-010 | P2 | P2 | open |  | F59 |  |  | `plot_utility_surface` validates differently in R and Python, and a flat surface gives different ring levels | `stage_07b_competition_surface_bindings.md:98` |  |
| S07b-011 | P2 | P2 | fixed |  | F21 |  |  | Voters are not checked: a NaN voter makes Python's axis `NaN`, and an odd-length voter vector gives Python unequal x and y lists | `stage_07b_competition_surface_bindings.md:105` | Fixed in 0508746, 2026-12-24. |
| S07b-012 | P2 | P2 | merged | S07a-008 | F70 | Q41 |  | The axis range uses an absolute minimum padding and always includes the origin; the engine's bounds are neither used nor shown | `stage_07b_competition_surface_bindings.md:112` | Same axis formula; adds that competition axes ignore engine bounds (Q10). |
| S07b-013 | P2 | P2 | question |  | F72 | Q46 |  | The two bindings expose different functions and defaults for saving, loading and sizing | `stage_07b_competition_surface_bindings.md:119` |  |
| S07b-014 | P2 | P2 | open |  | F22 |  |  | Saved files: where S06d-007, -008, -013 and -021 come from, and what a fix has to cover | `stage_07b_competition_surface_bindings.md:126` | Cause statement for S06d-007, -008, -013, -021; kept as its own row. |
| S07b-015 | P3 | P3 | open |  | F53 |  |  | Name logic has drifted: `hunter_sticker`, more than 26 duplicates, duplicate user names | `stage_07b_competition_surface_bindings.md:133` |  |
| S07b-016 | P3 | P3 | open |  | F89 |  |  | Documentation does not match the code | `stage_07b_competition_surface_bindings.md:140` |  |
| S07b-017 | P3 | P3 | open |  | F69 |  |  | Dead code, unused parameters, repeated blocks, and the one `.Call` without `PACKAGE` | `stage_07b_competition_surface_bindings.md:146` |  |
| S07c-001 | P1 | P1 | open |  | F24 |  | confirmed | Surface widget: after a resize, all text labels are placed using the old width and height | `stage_07c_static_js.md:28` |  |
| S07c-002 | P1 | P1 | fixed |  | F20 |  | confirmed | Browser side of S06c-001: five payload fields are treated as arrays; one normalising step covers all of them | `stage_07c_static_js.md:35` | Fixed in e6a7bc5, 2026-12-24. `ScsCanvasCore.asArray` and `arrayFields` are applied in `setData`; the surface widget does the same for `level_values`. The two functions are tested under node; the lines that call them are not run by a test. |
| S07c-003 | P2 | P2 | merged | S07a-009 | F70 | Q40 |  | Winset holes are painted over as opaque off-white polygons, not cut out | `stage_07c_static_js.md:47` | Browser side of the same painted hole; Q40 names both. |
| S07c-004 | P2 | P2 | open |  | F71 |  |  | Grid lines are at quarters of the axis, tick marks and labels at fifths | `stage_07c_static_js.md:54` |  |
| S07c-005 | P2 | P2 | open |  | F71 |  |  | Axis tick labels: values collapse to the same text, small negatives print as "-0", and large values print wrongly | `stage_07c_static_js.md:61` |  |
| S07c-006 | P2 | P2 | open |  | F71 |  |  | The heatmap is recomputed on every setData and every resize, even when it is hidden | `stage_07c_static_js.md:71` |  |
| S07c-007 | P2 | P2 | fixed |  | F21 |  |  | A coordinate sent as `null` is drawn at 0 | `stage_07c_static_js.md:78` | Fixed in 0508746, 2026-12-24. The spatial voting widget leaves out points that are not finite (`dropNonFinitePoints`). A non-finite value inside the utility surface grid is still drawn at height 0 (`follow_up_queue.md`). |
| S07c-008 | P2 | P2 | open |  | F24 |  |  | Surface widget: any exception inside `renderValue` leaves a blank widget with no message; no WebGL gives the same | `stage_07c_static_js.md:85` |  |
| S07c-009 | P2 | P2 | question |  | F72 | Q48 |  | The control rows and the legend are sized from fixed numbers, so extra rows are cut off | `stage_07c_static_js.md:92` | Owner to look at a real page first. |
| S07c-010 | P3 | P3 | open |  | F71 |  |  | Listeners, tooltip elements and the surface animation loop are never released | `stage_07c_static_js.md:99` |  |
| S07c-011 | P3 | P2 | merged | S07b-009 | F59 |  |  | Surface widget: the ideal-point marker is drawn at the grid maximum, not on the surface | `stage_07c_static_js.md:106` | Browser side of ideal_u; rated P3, takes P2. |
| S07c-012 | P3 | P3 | open |  | F70 | Q43 |  | Legend, tooltip and toggle names are fixed in the widget; the layer `name` argument is not sent; unknown colours turn black | `stage_07c_static_js.md:113` |  |
| S07c-013 | P3 | P3 | open |  | F71 |  |  | Dead and duplicated code | `stage_07c_static_js.md:120` |  |
| S07c-014 | P3 | P3 | question |  | F70 | Q41 |  | View and interaction limits: axis limits are stretched to a square, zoom is unlimited, a degenerate range gives NaN, surface rotation winds up | `stage_07c_static_js.md:127` |  |
| S07c-015 | P3 | P3 | wontfix |  | F41 |  |  | Yolk code: the Q14 line ranges are right, with six closing lines outside them | `stage_07c_static_js.md:139` | Yolk JS removed under Q14; includes the six closing lines. |
| S07c-016 | P3 | P3 | open |  | F71 |  |  | Documentation: the surface widget header does not say which index of `z` is x; the `.yaml` dependency version is never changed | `stage_07c_static_js.md:146` |  |
| S07d-001 | P1 | P1 | open |  | F33 | Q35 | confirmed | "Win Set / Area" adds the areas of all seat holders, so overlapping winsets are counted several times | `stage_07d_competition_js.md:25` |  |
| S07d-002 | P1 | P1 | open |  | F22 |  | confirmed | Empty 1D winset: R shows "0.0000", Python shows "empty", because `isNaN(null)` is false | `stage_07d_competition_js.md:32` |  |
| S07d-003 | P2 | P2 | open |  | F22 |  |  | JS trusts `rounds.length` as the frame count: an R zero-round payload freezes the widget with the button on "Pause" | `stage_07d_competition_js.md:39` |  |
| S07d-004 | P1 | P1 | open |  | F33 | Q36 | confirmed | The legend line "Seats: N" is the number of seat-holding competitors in frame 0, not the number of seats | `stage_07d_competition_js.md:46` |  |
| S07d-005 | P2 | P2 | open |  | F71 |  |  | Pressing Play after the animation has ended does nothing | `stage_07d_competition_js.md:53` |  |
| S07d-006 | P2 | P2 | open |  | F71 |  |  | In 1D, wheel zoom, drag-to-pan and double-click reset never work, but the screen says "dbl-click to reset" | `stage_07d_competition_js.md:59` |  |
| S07d-007 | P2 | P2 | question |  | F72 | Q48 |  | The controls bar keeps its 96 px height when the overlay row is shown, but the canvas is sized for 124 px | `stage_07d_competition_js.md:65` | Owner to look at a real page first. |
| S07d-008 | P2 | P2 | open |  | F23 |  |  | The KDE heatmap blocks the page for seconds with many voters, and its bandwidth is not tied to the voters | `stage_07d_competition_js.md:71` |  |
| S07d-009 | P2 | P2 | open |  | F88 |  |  | The schema document and the code disagree on overlay keys and on the 1D format | `stage_07d_competition_js.md:77` |  |
| S07d-010 | P3 | P3 | wontfix |  | F40 |  |  | Heart and Yolk remain in the schema document (to be removed) | `stage_07d_competition_js.md:84` | Heart entries removed under Q1; Yolk entries go in F41 (Q14). |
| S07d-011 | P2 | P2 | open |  | F71 |  |  | The JS does no input checking, so a missing required field gives a blank widget and a console error | `stage_07d_competition_js.md:88` |  |
| S07d-012 | P2 | P2 | decided |  | F60 |  |  | Legacy payload formats are still read in 2D, and no builder sends them | `stage_07d_competition_js.md:95` | Q15 Implies: the legacy branches can be removed without checking the website. |
| S07d-013 | P3 | P3 | open |  | F71 |  |  | Playback speed and trail settings are approximate or inconsistent between 1D and 2D | `stage_07d_competition_js.md:101` |  |
| S07d-014 | P3 | P3 | open |  | F71 |  |  | No limits on zoom, and listeners and animation outlive the widget | `stage_07d_competition_js.md:106` |  |
| S07d-015 | P3 | P3 | open |  | F71 |  |  | Small layout and documentation problems | `stage_07d_competition_js.md:111` |  |
| S08-001 | P1 | P1 | open |  | F26 |  | confirmed | `app/Dockerfile` cannot build: the build context lacks the test sources that `CMakeLists.txt` names | `stage_08_app_website.md:43` |  |
| S08-002 | P1 | P1 | open |  | F27 |  | confirmed | Website page shows "[object Object]" for every validation error | `stage_08_app_website.md:52` |  |
| S08-003 | P1 | P1 | open |  | F25 |  | confirmed | A supermajority fraction is turned into a voter count with floating-point rounding, so the winset is computed for one voter too many | `stage_08_app_website.md:61` |  |
| S08-004 | P1 | P2 | open |  | F74 | Q49 Q50 | confirmed severity changed | The Shiny app has no limit on voters; cost grows steeply and one visitor blocks all others | `stage_08_app_website.md:70` | Stage 10: P2 until Q49; P1 if strangers or invited users can reach the app. |
| S08-005 | P1 | P2 | open |  | F76 | Q49 Q50 | confirmed severity changed | The website has no limit on request size, name length or simultaneous runs | `stage_08_app_website.md:79` | Stage 10: P2 until Q49; P1 if strangers or invited users can reach the website. |
| S08-006 | P1 | P2 | decided |  | F50 |  | decided | "Winset empty: False" is shown, and a sliver is drawn, for a status quo that nobody can beat | `stage_08_app_website.md:88` | Stage 10: Q5 makes emptiness exact; the invisible sliver is new. |
| S08-007 | P2 | P2 | open |  | F73 |  |  | The Shiny app does not catch library errors: typed `nan`, `inf` or `1e999` give three raw error boxes and an empty download | `stage_08_app_website.md:97` |  |
| S08-008 | P2 | P2 | open |  | F61 |  |  | Website: library rejections become "unexpected server error" and the cause is not logged | `stage_08_app_website.md:105` |  |
| S08-009 | P2 | P2 | open |  | F27 |  |  | Website: `NaN` and infinity are accepted by the model; one case gives a plain-text 500 that the page cannot read | `stage_08_app_website.md:113` |  |
| S08-010 | P2 | P2 | open |  | F61 |  |  | Website: with the compiled library missing, the answer is 500, not the intended 503 | `stage_08_app_website.md:121` | The loader code goes under Q15; the 503 for a missing library must survive. |
| S08-011 | P2 | P2 | open |  | F73 |  |  | Shiny app: "Export HTML" downloads an empty file when the inputs are in error | `stage_08_app_website.md:129` |  |
| S08-012 | P2 | P2 | open |  | F25 |  |  | The service layer ignores misspelled keys and accepts strings and numbers as booleans | `stage_08_app_website.md:137` |  |
| S08-013 | P2 | P2 | open |  | F25 |  |  | The service layer reports `k` from its own formula, not the number the library used | `stage_08_app_website.md:145` |  |
| S08-014 | P2 | P2 | open |  | F61 |  |  | Website: the competition stream names are copied into the website, and the library offers no public list | `stage_08_app_website.md:152` |  |
| S08-015 | P2 | P2 | open |  | F61 |  |  | Website: option lists, defaults and modelling choices that belong to the library are fixed in the website | `stage_08_app_website.md:160` |  |
| S08-016 | P2 | P2 | open |  | F61 |  |  | Website: a second copy of the `HTMLWidgets` stand-in, and the page calls its underscore functions | `stage_08_app_website.md:168` |  |
| S08-017 | P2 | P2 | open |  | F61 |  |  | Website: the entered box is never checked against the competitors' start positions | `stage_08_app_website.md:175` | Q10 explicit bounds make the website box the engine box. |
| S08-018 | P2 | P2 | open |  | F61 |  |  | Website tests cannot see a broken page, and a missing library gives a green run | `stage_08_app_website.md:183` |  |
| S08-019 | P2 | P2 | open |  | F26 |  |  | App and service tests: nothing runs in CI for the app, and no test checks a number | `stage_08_app_website.md:191` |  |
| S08-020 | P2 | P2 | open |  | F26 |  |  | `Dockerfile` final image installs the development package for CGAL and runs as root; no `.dockerignore` | `stage_08_app_website.md:198` |  |
| S08-021 | P3 | P3 | open |  | F75 | Q51 |  | Library: the supermajority wording says "0.67 means a two-thirds majority", and the slider default turns it into unanimity at 3, 6 and 9 voters | `stage_08_app_website.md:206` |  |
| S08-022 | P3 | P3 | open |  | F27 |  |  | Website page: number boxes silently turn empty into 0, seeds above 2^53 are rounded, empty heading boxes give "no heading" | `stage_08_app_website.md:211` |  |
| S08-023 | P3 | P3 | open |  | F27 |  |  | Website: a request model that ignores unknown fields and accepts text for numbers | `stage_08_app_website.md:217` |  |
| S08-024 | P3 | P3 | open |  | F27 |  |  | Website: summary shows the raw code for the end of the run, and "Final vote shares" are the previous round's | `stage_08_app_website.md:224` | Code-to-words part now; the final-shares part follows Q34 (F32). |
| S08-025 | P3 | P3 | open |  | F61 |  |  | Website and app: interactive docs, `--reload`, fixed titles and the `fastapi` range | `stage_08_app_website.md:229` |  |
| S08-026 | P3 | P3 | open |  | F61 |  |  | Website `requirements.txt` and `README.md` do not match what is used or what the page does | `stage_08_app_website.md:234` |  |
| S08-027 | P3 | P3 | open |  | F73 |  |  | App: one bad scenario file stops the whole app from starting, and `render.download` is deprecated | `stage_08_app_website.md:239` |  |
| S08-028 | P3 | P3 | open |  | F87 |  |  | Documents state things this stage's code does not do | `stage_08_app_website.md:245` |  |
| S09a-001 | P1 | P2 | open |  | F91 | Q54 | confirmed severity changed | Root README claims simulations and rule properties the code does not have | `stage_09a_docs_status.md:30` | Review session kept P1; Stage 10 P2 kept: a wrong document or demo is P2 by the rubric table. |
| S09a-002 | P1 | P2 | open |  | F84 |  | confirmed severity changed | Python README example calls `majority_prefers_2d` with the wrong arguments | `stage_09a_docs_status.md:39` | Review session kept P1; Stage 10 P2 kept: a wrong document or demo is P2 by the rubric table. |
| S09a-003 | P1 | P2 | open |  | F84 |  | confirmed severity changed | Python README calls `scl.winset_is_empty`, which does not exist | `stage_09a_docs_status.md:48` | Review session kept P1; Stage 10 P2 kept: a wrong document or demo is P2 by the rubric table. |
| S09a-004 | P2 | P2 | open |  | F63 |  |  | Known Issues says `layer_yolk` was removed from example scripts; it still exists | `stage_09a_docs_status.md:57` |  |
| S09a-005 | P2 | P2 | open |  | F91 | Q53 |  | Six milestone tags named in MILESTONE_GATES do not exist in git | `stage_09a_docs_status.md:65` |  |
| S09a-006 | P2 | P2 | open |  | F63 |  |  | ROADMAP gives the overlay guard as both next and closed | `stage_09a_docs_status.md:73` |  |
| S09a-007 | P2 | P2 | open |  | F63 |  |  | ROADMAP links to a priority guide that is no longer in the repository | `stage_09a_docs_status.md:81` |  |
| S09a-008 | P2 | P2 | open |  | F91 | Q52 |  | The competition plan names functions, folders and files that do not exist | `stage_09a_docs_status.md:89` |  |
| S09a-009 | P2 | P2 | open |  | F87 |  |  | CONTRIBUTING links to a type-mapping document that was archived | `stage_09a_docs_status.md:97` |  |
| S09a-010 | P2 | P2 | open |  | F63 |  |  | Cpp-Core rule names an archived plan at its old path | `stage_09a_docs_status.md:105` |  |
| S09a-011 | P2 | P2 | decided |  | F62 |  |  | Backward-compatibility rule cites a deprecation policy that does not exist | `stage_09a_docs_status.md:113` | Q12 Implies: fix the pointers at No-Backward-Compat-Until-Open.mdc:19. |
| S09a-012 | P3 | P3 | open |  | F84 |  |  | Root and R README tells the user to open a file that git does not track | `stage_09a_docs_status.md:121` |  |
| S09a-013 | P3 | P3 | wontfix |  | F40 |  |  | Heart claims remain in status documents; Q1 says to report them as "to be removed" | `stage_09a_docs_status.md:129` | Heart material removed under Q1. |
| S09a-014 | P3 | P3 | open |  | F84 |  |  | CHANGELOG gives 2026-03-17 for 0.3.0; the tag is dated 2026-03-18 | `stage_09a_docs_status.md:137` |  |
| S09a-015 | P3 | P3 | open |  | F84 |  |  | CHANGELOG has no entry for a packaging fix that changes what the Python wheel contains | `stage_09a_docs_status.md:145` |  |
| S09a-016 | P3 | P3 | open |  | F43 |  |  | Python README shows an old C API version | `stage_09a_docs_status.md:153` |  |
| S09a-017 | P3 | P3 | open |  | F87 |  |  | Documentation index leaves out three architecture documents | `stage_09a_docs_status.md:161` |  |
| S09a-018 | P3 | P3 | open |  | F84 |  |  | Security policy gives no contact route | `stage_09a_docs_status.md:169` |  |
| S09b-001 | P1 | P2 | open |  | F96 | Q55 | confirmed severity changed | Pre-push hook deletes uncommitted files under `r/docs` and `docs/site` | `stage_09b_build_scripts.md:67` | Stage 10 P2; Q55 names it. Deletes only untracked files in generated folders. |
| S09b-002 | P2 | P2 | question |  | F96 | Q56 |  | `check-all.sh` prints "All checks passed" after skipping two checks | `stage_09b_build_scripts.md:90` |  |
| S09b-003 | P2 | P2 | open |  | F39 |  |  | CI path filter does not start the docs builds for docs-only changes | `stage_09b_build_scripts.md:106` |  |
| S09b-004 | P2 | P2 | open |  | F93 |  |  | Format gates compare the working tree with the index, so unrelated edits block commits | `stage_09b_build_scripts.md:119` |  |
| S09b-005 | P2 | P2 | question |  | F96 | Q57 |  | No gate builds with warnings or sanitizers | `stage_09b_build_scripts.md:138` |  |
| S09b-006 | P2 | P2 | open |  | F94 |  |  | `r/DESCRIPTION` does not declare the base packages the R code calls | `stage_09b_build_scripts.md:154` |  |
| S09b-007 | P2 | P2 | open |  | F95 |  |  | Nothing regenerates or compares the saved R help pages | `stage_09b_build_scripts.md:167` |  |
| S09b-008 | P3 | P3 | wontfix |  | F40 |  |  | Heart build targets remain (to be removed) (Decision: Q1) | `stage_09b_build_scripts.md:181` | Heart material removed under Q1. |
| S09b-009 | P3 | P3 | open |  | F94 |  |  | Install rules omit the C API library and header | `stage_09b_build_scripts.md:192` |  |
| S09b-010 | P3 | P3 | open |  | F93 |  |  | `.clang-tidy` says `pre-commit` runs clang-tidy; it does not | `stage_09b_build_scripts.md:204` |  |
| S09b-011 | P3 | P3 | open |  | F93 |  |  | Check skill says only `check-all.sh` builds the doc sites | `stage_09b_build_scripts.md:211` |  |
| S09b-012 | P3 | P3 | open |  | F94 |  |  | `python/MANIFEST.in` has no effect under the hatchling backend | `stage_09b_build_scripts.md:219` |  |
| S09b-013 | P3 | P3 | open |  | F94 |  |  | `r/.Rbuildignore` does not exclude `r/docs` or the top-level demo scripts | `stage_09b_build_scripts.md:229` |  |
| S09b-014 | P3 | P2 | merged | S09c-008 | F87 |  |  | GTest version in the developer guide does not match the pinned version | `stage_09b_build_scripts.md:243` | Same line DEVELOPMENT.md:169; rated P3, takes P2. |
| S09b-015 | P3 | P3 | open |  | F94 |  |  | `.gitignore` has a misplaced entry, a duplicate and a stray comment | `stage_09b_build_scripts.md:251` |  |
| S09b-016 | P3 | P3 | open |  | F94 |  |  | `*.json` ignore rule keeps `.cursor/hooks.json` out of git | `stage_09b_build_scripts.md:260` |  |
| S09b-017 | P3 | P3 | open |  | F96 | Q55 |  | Gates rewrite tracked generated docs; `end-of-session` then commits them | `stage_09b_build_scripts.md:273` |  |
| S09b-018 | P3 | P3 | open |  | F93 |  |  | `model-advisor.sh` logs the start of every prompt to a file | `stage_09b_build_scripts.md:283` |  |
| S09b-019 | P3 | P3 | open |  | F93 |  |  | `setup-build.sh` installs into whichever `pip3` is first on PATH | `stage_09b_build_scripts.md:291` |  |
| S09b-020 | P3 | P3 | open |  | F93 |  |  | `end-of-milestone.sh` exports a token that nothing uses | `stage_09b_build_scripts.md:299` |  |
| S09b-021 | P3 | P3 | open |  | F93 |  |  | CI versions are floating; the clang-format version is checked nowhere locally | `stage_09b_build_scripts.md:306` |  |
| S09b-022 | P3 | P3 | open |  | F93 |  |  | The `lint` target cannot fail unless `--strict` is passed (documented) | `stage_09b_build_scripts.md:317` |  |
| S09b-023 | P3 | P3 | open |  | F93 |  |  | `check-all.sh` does not handle a `build/` created on another machine | `stage_09b_build_scripts.md:325` |  |
| S09b-024 | P3 | P3 | open |  | F39 |  |  | Local and CI R and Python test commands differ | `stage_09b_build_scripts.md:334` |  |
| S09c-001 | P1 | P2 | open |  | F88 |  | confirmed severity changed | The R and Python overlay example calls functions that do not exist and passes a yolk overlay that both bindings reject | `stage_09c_docs_design.md:29` | Review session kept P1; Stage 10 P2 kept: a wrong document or demo is P2 by the rubric table. |
| S09c-002 | P2 | P2 | open |  | F91 | Q61 |  | The overlay key vocabulary and toggle table present keys the bindings reject as current | `stage_09c_docs_design.md:37` | Yolk and Heart keys go under Q1/Q14; uncovered_set and core keys wait for Q61. |
| S09c-003 | P2 | P2 | open |  | F44 |  |  | The Design Document gives `kRandom` as the tie-break default (Q3 changes this) | `stage_09c_docs_design.md:44` |  |
| S09c-004 | P2 | P2 | open |  | F87 |  |  | The Design Document calls built parts "planned, not yet built" | `stage_09c_docs_design.md:51` |  |
| S09c-005 | P2 | P2 | open |  | F87 |  |  | The Design Document names three binding files that are not in the repository | `stage_09c_docs_design.md:58` |  |
| S09c-006 | P2 | P2 | open |  | F91 | Q52 |  | The rendering evaluation says the migration is done and also that the decision is still open | `stage_09c_docs_design.md:65` |  |
| S09c-007 | P2 | P2 | open |  | F91 | Q53 |  | The Git reference tells the reader to create phase tags that do not exist | `stage_09c_docs_design.md:72` |  |
| S09c-008 | P2 | P2 | open |  | F87 |  |  | The developer guide gives the wrong GoogleTest version | `stage_09c_docs_design.md:79` |  |
| S09c-009 | P3 | P3 | open |  | F85 |  |  | Three documents describe the C API and geometry exposure as partial or future, though the header declares them | `stage_09c_docs_design.md:86` |  |
| S09c-010 | P3 | P3 | open |  | F87 |  |  | Four links point to plan files that have moved to `docs/status/archive/` | `stage_09c_docs_design.md:93` |  |
| S09c-011 | P3 | P3 | open |  | F87 |  |  | The visualization spec says level-set polygons repeat the first vertex, as the core export does; the core does not | `stage_09c_docs_design.md:100` |  |
| S09c-012 | P3 | P3 | wontfix |  | F40 |  |  | The visualization spec still lists a Heart layer, though the Heart is withdrawn | `stage_09c_docs_design.md:107` | Heart material removed under Q1. |
| S09c-013 | P3 | P3 | open |  | F88 |  |  | The overlay implementation order still lists as planned a step already done | `stage_09c_docs_design.md:114` |  |
| S09c-014 | P3 | P3 | open |  | F87 |  |  | The rendering evaluation's "current Plotly API" examples use removed functions | `stage_09c_docs_design.md:121` |  |
| S09c-015 | P3 | P3 | open |  | F86 |  |  | Two citations for the same algorithm differ between the geometry design and the code | `stage_09c_docs_design.md:128` |  |
| S09c-016 | P3 | P3 | open |  | F91 | Q60 |  | The developer guide recommends WIP branches; the Git reference says not to branch | `stage_09c_docs_design.md:135` |  |
| S09c-017 | P3 | P3 | open |  | F87 |  |  | The stream-name list is "standard" in one document and "suggested" in another | `stage_09c_docs_design.md:142` |  |
| S09c-018 | P3 | P3 | open |  | F45 |  |  | A style example uses a constant that Q2 removes | `stage_09c_docs_design.md:149` |  |
| S09c-019 | P3 | P3 | open |  | F87 |  |  | The developer guide's project tree lists a folder that does not exist and omits three folders | `stage_09c_docs_design.md:156` |  |
| S09c-020 | P3 | P3 | open |  | F87 |  |  | A table cell in the setup checklist has an unclosed code span | `stage_09c_docs_design.md:163` |  |
| S09c-021 | P3 | P3 | open |  | F87 |  |  | A link in the non-technical MVP design is an absolute path into the owner's home folder | `stage_09c_docs_design.md:170` |  |
| S09d-001 | P1 | P2 | open |  | F90 |  | confirmed severity changed | The R development script runs `devtools::document()` and `devtools::install()` when sourced | `stage_09d_demos_generated.md:34` |  |
| S09d-002 | P1 | P2 | open |  | F84 |  | confirmed | The Python API quick start calls `winset_2d` with keyword names that do not exist | `stage_09d_demos_generated.md:42` | Stage 10 kept P1; P2 like S09a-002/003, also failing examples in a document. |
| S09d-003 | P1 | P2 | open |  | F28 | Q62 | confirmed severity changed | The Python development script labels quadratic-loss output as "linear loss" | `stage_09d_demos_generated.md:50` |  |
| S09d-004 | P1 | P2 | open |  | F90 |  | confirmed severity changed | The R three-candidate demo gives the voters a uniform range on [-0.75, 1.0] instead of [-0.75, 0.75] | `stage_09d_demos_generated.md:58` | Review session kept P1; Stage 10 P2 kept: a wrong document or demo is P2 by the rubric table. |
| S09d-005 | P1 | P2 | open |  | F90 |  | confirmed severity changed | The R load demo reads a 2D file that the R save demo never writes | `stage_09d_demos_generated.md:66` |  |
| S09d-006 | P1 | P1 | merged | S05a-008 | F28 | Q62 | confirmed | The R and Python loss-function defaults differ (package code; listed because the demos expose it) | `stage_09d_demos_generated.md:74` | Repeats S05a-008 (named in Stage 10 notes). |
| S09d-007 | P1 | P2 | open |  | F92 | Q59 | confirmed severity changed | The vignette says `condorcet_winner_profile` returns NULL when there is no winner; it returns NA | `stage_09d_demos_generated.md:82` |  |
| S09d-008 | P1 | P3 | open |  | F90 |  | partly | Six R demos fail their own load step when run in RStudio the way their headers say | `stage_09d_demos_generated.md:90` |  |
| S09d-009 | P2 | P2 | open |  | F95 |  |  | The saved R help pages disagree with the roxygen source (four pages) | `stage_09d_demos_generated.md:98` |  |
| S09d-010 | P2 | P2 | open |  | F95 |  |  | A roxygen run garbles the `make_dist_config` help text | `stage_09d_demos_generated.md:109` |  |
| S09d-011 | P2 | P2 | open |  | F95 |  |  | `plot_utility_surface.Rd` is hand-maintained, and roxygen skips it | `stage_09d_demos_generated.md:116` |  |
| S09d-012 | P2 | P2 | open |  | F96 | Q55 |  | The built R site is out of date, and nothing refreshes it | `stage_09d_demos_generated.md:123` |  |
| S09d-013 | P2 | P2 | open |  | F92 | Q59 |  | The R vignette source is excluded from the package, and the package has no `vignettes/` folder | `stage_09d_demos_generated.md:131` |  |
| S09d-014 | P2 | P2 | open |  | F89 |  |  | The Python API site has no page for many public functions, including the whole competition API | `stage_09d_demos_generated.md:138` |  |
| S09d-015 | P2 | P2 | open |  | F39 |  |  | Two copies of the notebook, five JS files and 34 scenario files, with nothing keeping them equal | `stage_09d_demos_generated.md:145` |  |
| S09d-016 | P3 | P3 | open |  | F90 |  |  | Stale comments and counts in the competition demos | `stage_09d_demos_generated.md:152` |  |
| S09d-017 | P3 | P3 | open |  | F92 | Q58 |  | The R and Python twin demos run different scenarios, though their headers call them parallel or "same model" | `stage_09d_demos_generated.md:163` |  |
| S09d-018 | P3 | P3 | open |  | F90 |  |  | The notebook writes an untracked preview file into its working folder | `stage_09d_demos_generated.md:174` |  |
| S09d-019 | P3 | P3 | open |  | F92 | Q59 |  | The vignette says the package ships 33 scenarios; it ships 34 | `stage_09d_demos_generated.md:180` |  |
| S09d-020 | P3 | P3 | open |  | F92 | Q58 |  | The demos assume the owner's Mac and open browser windows by default | `stage_09d_demos_generated.md:184` |  |
| S09d-021 | P3 | P3 | open |  | F90 |  |  | Dead commented-out code and a duplicate section number in the demos | `stage_09d_demos_generated.md:193` |  |
| S09d-022 | P3 | P3 | open |  | F90 |  |  | The Python development script uses one alternative, so its pairwise and winner outputs are trivial | `stage_09d_demos_generated.md:197` |  |
| S09d-023 | P3 | P3 | open |  | F53 |  |  | Four demo lines use `hunter_sticker`, which Q8 removes | `stage_09d_demos_generated.md:202` |  |
| SCP-001 | P2 | P2 | merged | S03a-007 | F64 |  |  | Finite semi-axes can still produce infinite vertices | `copilot_findings.md:12` | S03a-007 is the same overflow, shown wider (Manhattan, Chebyshev, Voronoi). |
| SCP-002 | P2 | P2 | open |  | F64 |  |  | Equal-weights test treats very small unequal weights as equal | `copilot_findings.md:24` |  |
| SCP-003 | P1 | P1 | fixed |  | F12 |  | confirmed | Voronoi input check overflows on huge site counts | `copilot_findings.md:37` | Fixed in 6ead2dc, 2026-12-21. `validate_voronoi_inputs` calls the shared helper `check_count` before `n_sites * 2`. |
| SCP-004 | P1 | P1 | open |  | F46 |  | confirmed | Random voter coordinates are drawn in compiler-dependent order | `copilot_findings.md:52` |  |
