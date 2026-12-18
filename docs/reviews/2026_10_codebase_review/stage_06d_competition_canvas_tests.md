# Stage 06d: competition canvas tests
Model / effort: Sonnet 5.5 / high   Commit: 5e7e355 (code unchanged since 95f1860)   Files reviewed: 10 test files, 1,855 lines, read in full: R `test_competition_canvas_{1d,ic,save_load,voronoi,winset}.R` (865 lines) and Python `test_competition_canvas_{1d,ic,save_load,voronoi,winset}.py` (990 lines). To judge the tests I also read `r/R/competition_canvas.R` (863 lines, in full) and `python/src/socialchoicelab/plots.py` lines 289-1265 (the competition canvas code, which is Stage 7 code), plus parts of `r/inst/htmlwidgets/competition_canvas.js` (lines 40-140, 1708-1740, 1940-1976, 2316-2416).
Not read: the rest of the JS file (Stage 7d), the rest of `plots.py` (Stage 7a and 7b), the C++ and C API sources (their findings are cited by ID).

Scratch folder: `/private/tmp/claude-501/s/078774551274/scratchpad/stage6d/`, called `$S6D` below. Every script that could crash installed the quiet crash handler first and ran in its own process. No test file or repository file was changed; all faults were injected into copies under `$S6D`.

## Summary
- **Counts:** 0 P0, 10 P1, 8 P2, 3 P3 (21 findings). All are confirmed by running code.
- **Most important (S06d-001, S06d-002):** all ten fixtures describe one static run (two stickers, one seat, fixed step, two rounds), so every animation frame is identical, and no assertion checks any coordinate, index or value in the payload. I injected 16 faults into the payload code (frames in reverse order, voters_x and voters_y swapped, wrong status quo for the winset, wrong radius for indifference curves, `winset_k` ignored, and so on). In both languages, 15 of the 16 pass the unchanged test files; the one that is caught is caught by a single test. Four control faults are caught. The payload is correct today (I checked about 20,000 indifference-curve vertices, 6,700 winset points and 4,500 Voronoi points against independent calculations), so the weakness is in the tests, not in the current output.
- **Cross-language use is untested and partly broken (S06d-007, S06d-008):** a Python-saved `.scsview` file with an empty 1D winset cannot be loaded in R (`NaN` is not valid JSON for jsonlite), and an R widget saved with the default size cannot be rendered after `load_competition_canvas()` (width is saved as `{}`). Neither language's tests load the other language's file, and no test uses the default size.
- **Owner decisions:** there is no test for Q13 (statistics-panel distances), Q7 (co-located competitors), Q5 (empty winset) or Q10 (bounds). I reproduced the Q13 and Q5 problems through the canvas. The shipped Voronoi test cannot see S02b-004 because its two sites lie on the x axis; with three sites the same assertion fails.
- **Earlier findings:** of 26 earlier P0/P1 findings in this area, 25 have no test that could catch them (23 have no test at all and 2 have a test that cannot catch them), and 1 (S02d-006) is relied on by all ten fixtures. The R and Python tests match one to one, except that R has one test with no Python counterpart (a non-widget error), Python has one with no R counterpart (a top-level import), and Python splits one R load test into two; I list the pairs whose inputs or strength differ.

## Method and evidence

1. **Same animation in both languages.** `$S6D/scen/scenarios.json` holds 28 scenarios (built by `make_scenarios.py` with a fixed NumPy seed, voters rounded to 4 decimals, no ties): the two repository fixtures; 1D and 2D runs with Hunter, Aggregator, Predator and Sticker competitors that move; two seats; Hare seat rule; Euclidean, Manhattan, Chebyshev, Minkowski p = 3, weighted Euclidean and weighted Manhattan runs; indifference curves with a quadratic loss and with a metric override; winsets with `k` = 7 and 11 and with a metric override; Voronoi with co-located competitors (Q7), with sites on a box diagonal and on box corners (S02b-004), and with one competitor; an empty 1D winset; static overlays. `run_py.py` and `run_r.R` build each animation, save it with `payload_path` (Python) or `save_competition_canvas()` (R), and `compare.py` compares the engine trace and every payload field.
2. **Result.** 23 scenarios ran in both languages and 5 (Voronoi with a non-Euclidean trace) raised the same error in both. For the 23: the engine traces are identical (positions, vote shares, seat totals), and the payloads are identical to a relative 1e-9 in about 60,000 numbers, except the differences listed in S06d-007 (NaN encoding), S06d-010 (zero rounds) and S06d-018 (`overlays_static` is `null` in Python and absent in R). The R file stores each number rounded to 15 significant digits and the Python file stores 17: for all 59,726 numbers the R value equals the Python value rounded to 15 digits (S06d-021).
3. **Independent check of payload values** (`verify_payload.py`, `verify_1d.py`; my own distance function with Convention B weights from `distance_functions.h`, not the library's). 2D indifference curves: 20,424 vertices, largest error `|dist(vertex, voter) - dist(seat, voter)|` is 8.9e-16 under Euclidean, Manhattan, Chebyshev, Minkowski p = 3, weighted Euclidean and weighted Manhattan. 2D winsets: 6,739 random points inside the payload polygons, 0 of which fail the majority test under the run's metric (k-majority and metric override included); points outside the polygons that are still majority winners are thin slivers at the boundary (as expected for inscribed polygons). Voronoi: 4,500 sample points with 0 mismatches against nearest-site, apart from the S02b-004 and Q7 cases (S06d-005). 1D: 231 indifference intervals exact; 34 winset intervals agree with a 40,001-point grid search for simple majority. So the payload content is right; what is missing is a test that would notice if it were not.
4. **Faults injected** (`mutations.py` lists them; `run_py_mut.py` and `r_one_mut.R` run the five canvas test files per language against a copy with one fault). `live_check.py` and `live_check_r.py` confirm that each fault changes the payload of at least one scenario in both languages, so none is inert.
5. **Coverage by the canvas tests alone** (`pycov.sh`, `rcov_canvas.R`): Python, 358 of 414 executable lines of `plots.py` 289-1265 (86.5%); R, 87.1% of `competition_canvas.R`. Lines never run by these tests are listed in S06d-015. The prepared full-suite coverage in `$SCR/stage6` leaves most of them uncovered as well.

## Contracts this layer provides
What the tests establish today (later stages may rely on these):
- 2D payloads carry per-frame overlays in `overlays_frames` (`indifference_curves`, `winsets`, `candidate_regions`, each entry with `candidate` and `curves` or `polygons` with `ring` and `hole`). 1D payloads use the older top-level keys `indifference_curves`, `ic_competitor_indices` and `winset_intervals_1d`. Tests assert that the legacy 2D keys are absent and that the 2D keys are present.
- Shapes: ring length equals `ic_num_samples` for smooth shapes and 4 for Manhattan; frames equal `n_rounds + 1`; one entry per seat holder; Voronoi has one entry per competitor when sites are on a horizontal line.
- Two numeric facts are asserted against hand calculation: 1D indifference interval [0, 1] for voter 0.5 and seat 0 under linear loss (R and Python), and 1D centroid and median equal `mean` and `median` of the voters. Euclidean ring vertices are equidistant from the voter (invariant, not the radius).
- Errors asserted: `ic_max_curves` and `winset_max` exceeded (limit 5 against 9 curves, limit 1 against 3 winsets), missing voters for 2D IC and winset, Voronoi on a non-Euclidean trace or override, unsupported 1D overlay (warning), missing file, wrong file format.
- The tests do not assert, and later stages must not assume the tests guarantee: the content of positions, vote shares, voters, axis limits, seat-holder indices, candidate indices, ring radius, winset position, hole flags, Voronoi cell geometry, behaviour under weights or non-Euclidean metrics beyond a vertex count, any behaviour of a competition that moves, or anything about the JavaScript.
- Payload contract observed by running both languages (not by tests): R and Python produce the same payload for every case I tried, except the items in S06d-007, S06d-009, S06d-010 and S06d-018 (and the rounding in S06d-021).

## Findings

### S06d-001 [P1, confirmed] All ten fixtures are one static run, so every frame is identical and time-ordered errors cannot show
- **Where:** fixtures R `test_competition_canvas_1d.R:9-22`, `_ic.R:6-21`, `_winset.R:6-21`, `_voronoi.R:4-19`, `_save_load.R:9-39`; Python `_1d.py:23-41`, `_ic.py:20-37`, `_winset.py:20-37`, `_voronoi.py:13-30`, `_save_load.py:16-48`.
- **What:** every fixture has two `sticker` competitors that never move, `seat_count = 1`, `seat_rule = "plurality_top_k"`, `kind = "fixed"` and `max_rounds = 2`, with 3 voters and no `StreamManager`. Competitor 0 holds the only seat in every round. The 3 frames of every payload therefore contain the same positions, the same vote shares and the same seat holder. No fixture contains an Aggregator, Hunter or Predator, a second seat holder, a seat holder that changes, a boundary policy other than the default, a termination rule, or a run longer than 2 rounds.
- **Failure scenario:** a fault in the order or content of frames cannot change any asserted value. M01 (positions listed in reverse order), M02 (vote shares reversed in time) and M16 (vote shares assigned to the wrong competitors) all pass the unchanged tests in both languages (table in S06d-002), and `live_check.py` shows that these faults change nothing in `t2d_fixture` and `t1d_fixture` while changing every moving scenario. Engine findings that appear in a moving run (S02d-001 Aggregator with no supporters moves towards the origin, S02d-002 `share_delta_proportional` never moves, S02d-003 `reflect` loops, S02d-004 false cycle) have nothing in this suite that could show them.
- **Suggested fix:** add one fixture per language where competitors move (an Aggregator and a Hunter with a `StreamManager`, 5 or more rounds, 2 seats, voters without ties) and whose per-frame positions, vote shares and seat holders are written out in the test from a hand calculation or a published case.
- **Also affects:** the same weakness exists for any future test of S02d-001 to S02d-004 through the canvas.

### S06d-002 [P1, confirmed] No assertion checks a coordinate, index or value in the payload: 15 of 16 injected faults pass in both languages
- **Where:** all of `test_competition_canvas_*`. The only value assertions are the two hand-calculated 1D cases, the 1D centroid and median, the Euclidean vertex-equidistance test (R `_ic.R:114-142`, Python `_ic.py:141-165`), `lo <= hi` for 1D winsets, and the 4-vertex count for Manhattan.
- **What:** the tests check that keys exist, that lists have an expected length, and that numbers are numeric. They do not check voters, positions, vote shares, axis limits, seat-holder indices, candidate indices, ring radius, winset position or hole flags. For example the winset tests find the first non-empty entry and assert that `ring` has at least 2 points.
- **Failure scenario:** each fault below was applied to a copy of the code (`$S6D/mut_py/<id>` for Python; the R functions are replaced in memory by `r_patch.R`) and the five test files were run unchanged. "Pass" means all 42 Python tests or all 41 R tests pass.

| Fault | Python | R | What no test checks |
|---|---|---|---|
| M01 frames in reverse order | pass | pass | order of frames |
| M02 vote shares reversed in time | pass | pass | vote shares |
| M03 `voters_x` and `voters_y` swapped | pass | pass | voter coordinates in the 2D payload |
| M04 `candidate` index + 1 for IC and winset | pass | pass | candidate index (range check `0 <= candidate < 2` still holds for seat 0) |
| M05 IC drawn through a point 1 unit from the voter instead of the seat holder | pass | pass | ring radius (vertices stay equidistant from the voter) |
| M06 winset computed at a status quo 5 units from the seat holder | pass | pass | winset position |
| M07 `winset_k` ignored in 2D | pass | pass | any use of `winset_k` |
| M08 winset always Euclidean | pass | pass | winset metric (S06d-003) |
| M09 IC default ignores the trace's metric | pass | pass | IC default metric (S06d-003) |
| M10 Voronoi clip box 10 times larger | pass | pass | cell geometry |
| M11 Voronoi cells labelled with the wrong competitor | pass | pass | cell label |
| M12 `seat_holder_indices` always empty | pass | pass | seat holders sent to the stats panel |
| M13 winset `hole` flags inverted | pass | pass | hole flags |
| M14 `xlim` and `ylim` swapped (2D) | pass | pass | 2D axis limits |
| M15 IC built from the neighbouring voter | caught by `euclidean_ic_polygon_vertices_are_equidistant_from_voter` | caught by the same-named R test | |
| M16 vote shares assigned to wrong competitors | pass | pass | vote shares |
| C01 control: 1D winset lo and hi swapped | caught (`lo_le_hi`) | caught | |
| C02 control: IC ring loses a vertex | caught (3 tests) | caught (3 tests) | |
| C03 control: 1D IC voter and seat swapped | caught (symmetric test) | caught | |
| C04 control: IC ignores an explicit `ic_dist_config` | caught (Manhattan test) | caught | |

- **Suggested fix:** add value assertions with expected numbers from hand calculation, for example: positions and vote shares of each frame of a small moving run; the ring radius equal to the voter-to-seat distance under the run's metric; a winset polygon whose area or vertices are computed by hand for a 3-voter case; Voronoi cell vertices for two or three sites. The independent checks in `verify_payload.py` can serve as the starting point.
- **Also affects:** Stage 11 test plan; the website payload builder (`simulation.py:_build_canvas_payload`) has no such tests either (out of slice).

### S06d-003 [P1, confirmed] No test shows that overlays follow the run's metric or weights; the regression test for the 2026-10-10 fix cannot detect its reversal
- **Where:** R `test_competition_canvas_voronoi.R:79-102`, Python `test_competition_canvas_voronoi.py:101-120` (named "defaults to the trace's own metric"); R `_ic.R:144-169`, Python `_ic.py:168-189` (Manhattan, 4 vertices); no winset test uses a non-Euclidean or weighted run. Commit `16ea4e8` changed the defaults of `ic_dist_config`, `winset_dist_config` and `voronoi_dist_config` to the trace's own configuration.
- **What:** the default-metric test runs a Manhattan trace with `compute_ic = TRUE` and asserts only that the payload contains `overlays_frames` (Python) or the key `indifference_curves` (R). Both would pass if the default were Euclidean. The Manhattan vertex test passes the metric explicitly, so it does not test the default. There is no test at all that a winset follows the trace's metric.
- **Failure scenario:** M09 (the default is no longer taken from the trace) and M08 (the winset always uses Euclidean distance) both pass every test in both languages, and both change the payload for a Manhattan trace (`live_check.py`). Under M08 a Manhattan run would show a Euclidean winset with no error. No test runs a Minkowski, Chebyshev or weighted run through IC or winset, so S02a-003 (p >= 100 switches to Chebyshev) and any weight-handling error are also unseen. My independent check shows the current output is right for all six metrics.
- **Suggested fix:** for a Manhattan and a weighted-Euclidean run, assert without passing any `*_dist_config` that each IC ring vertex has the run's distance to the voter equal to the seat holder's distance (with an expected vertex list written by hand for a one-voter case), and that points inside a winset polygon are majority winners under the run's metric.
- **Also affects:** Q13 rule "no stats or labels shown under a metric other than the run's".

### S06d-004 [P1, confirmed] Q13: the statistics panel computes Euclidean distances in the browser, and no payload field or test exists for it
- **Where:** `r/inst/htmlwidgets/competition_canvas.js:2320-2323` (`stDist`, 2D) and `:1953-1975` (1D uses `Math.abs`); no R or Python code or test mentions panel distances. Decision: Q13.
- **What:** Q13 requires the core to compute "Centroid dist." and "Median dist." under the run's `dist_config` and put them in the payload. Today the payload has no such field (`m1d_weighted` payload keys contain no `stat` or `dist`), so no R or Python test could check them. Stage 7 will report the JavaScript; I report that the tests cannot see it.
- **Failure scenario:** `q13_stats.py` applies the JavaScript formula (Euclidean distance on raw coordinates) to the payload of four runs and compares with `calculate_distance` under the run's configuration, frame 1, "All cands avg" for the centroid: weighted Euclidean (2, 1) shows 0.857 where the core gives 1.281; Manhattan 0.857 against 1.125; weighted Manhattan (3, 1) 0.857 against 2.125; Minkowski p = 3 0.857 against 0.790 (seat-holder average: 0.808 against 1.026, 0.984, 1.551, 0.766). In 1D with weight 4 the panel uses `|dx|` and ignores the weight. I did not run the JavaScript; the numbers come from the same formula. A copy of the JS whose `stDist` returns 0 passes all 42 Python canvas tests (J01).
- **Suggested fix:** when the payload gets the stats fields (Q13), add the Q13 tests in both languages: payload stats equal `calculate_distance` for a Manhattan and a weighted trace in 1D and 2D.
- **Also affects:** website payload builder (Q13 Implies).

### S06d-005 [P1, confirmed] The Voronoi fixture hides S02b-004, and no test covers co-located competitors (Q7)
- **Where:** R `test_competition_canvas_voronoi.R:4-19` and `:28-52`, Python `test_competition_canvas_voronoi.py:13-30` and `:51-75`. Decision: Q7. Earlier: S02b-004.
- **What:** the only Voronoi data is two sites at (0,0) and (2,0). The perpendicular bisector is the vertical line x = 1, which meets the box edges away from any corner or existing vertex, so the clipping bug of S02b-004 cannot occur. The assertion `len(entries) == n_competitors` is the right assertion and would catch the bug with other data.
- **Failure scenario:** `check_voronoi_3site_test.py` runs that same assertion on sites (0,0), (2,0), (0,2): it fails (1 of 3 cells in the payload; `verify_payload.py` finds 448 of 600 random points in no cell). `s02b004_three_sites` gives the same payload in R and Python. For two competitors at the same point (`q7_colocated`: sites (0.1,0.1), (0.1,0.1), (0.6,-0.5)), the payload holds two identical overlapping cells for competitors 0 and 1 (656 of 900 sample points lie in more than one cell), and competitor 1 gets 0.0 vote share in every round of that static run: both are the behaviour Q7 asks reviewers to report, and no test covers either. Q7 also asks that the cell be shared and marked as shared; when that is implemented there is no test to extend.
- **Suggested fix:** add Voronoi tests for sites on a box diagonal and at a symmetric three-site layout (expected cell vertices from hand calculation), and Q7's co-located case (one shared cell, marked shared).
- **Also affects:** S04d-001 (election-feedback test asserts the lowest-index voter tie).

### S06d-006 [P1, confirmed] Empty and near-empty winsets are never tested, and the canvas reproduces the Q5 false-empty cases
- **Where:** R `competition_canvas.R:671-672`, Python `plots.py:1082-1084` (uncovered by the canvas tests in both languages); R `test_competition_canvas_winset.R:86-125` and Python `test_competition_canvas_winset.py:117-152` search for "the first non-null entry". Decision: Q5.
- **What:** every winset in the fixtures is non-empty, so the branch that drops an empty winset from the payload is never run. The tests would also pass if all winsets were dropped after the first.
- **Failure scenario:** `q5_canvas.py` (Python) and the same loop in R: a Plott-symmetric 5-voter set (one voter at the status quo and two diametrically opposed pairs), seat holder at the status quo, one voter rotated by delta. With delta = 0.03 and the default `winset_num_samples = 64` the canvas shows no winset (it appears at 256 samples); at delta = 0.01 it appears only at 1,024; at delta = 0.003 it is absent even at 1,024. These are the numbers Q5 reports for the binding. Both languages agree. In 1D the empty case is a `NaN` interval (S06d-007).
- **Suggested fix:** add a canvas test with an exactly Plott-symmetric set (winset absent) and one with a small rotation (winset present at the default sample count once Q5 is implemented).
- **Also affects:** S05d-011, S05a-017 (docs claim exact emptiness).

### S06d-007 [P1, confirmed] A Python-saved file with an empty 1D winset cannot be loaded in R, and no test loads a file written by the other language
- **Where:** Python `plots.py:532` (`json.dumps(envelope)` writes bare `NaN`) and `:719` (`winset_intervals_1d` holds NaN for an empty winset); R `competition_canvas.R:822` (`jsonlite::read_json`); R `save_competition_canvas` (`:801`, `na = "string"` by default writes `"NaN"`). Tests: all save/load tests (R `_save_load.R`, Python `_save_load.py`).
- **What:** the docs say "R and Python packages can read each other's files". Each language's save/load tests use only its own files. A 1D payload with an empty winset holds `NaN` in `lo` and `hi`; Python writes the bare token `NaN`, which is not valid JSON, and R reads files with a strict parser.
- **Failure scenario:** `xload_r.R` loading the 23 Python-saved files: 22 load; `m1d_empty_winset` fails with "lexical error: invalid char in json text ... "lo": NaN". The reverse direction (`xload_py.py` loading the R-saved files) works, because R writes the string `"NaN"` and JavaScript `isNaN("NaN")` is true. The two languages therefore write a different encoding for the same value (`NaN` in Python, `"NaN"` in R). Any tool that follows the JSON standard (jq, `JSON.parse`) rejects the Python file. After the load in R the payload equals the Python payload for the other 22 files (compared exactly, 60,229 numbers, 0 differences).
- **Suggested fix:** write `null` for missing values in both languages (and read it back as NaN in the browser code), and add one cross-language test per direction that loads a file written by the other language, using a 1D empty-winset fixture.
- **Also affects:** website (if it writes `.scsview`).

### S06d-008 [P1, confirmed] An R widget saved with the default size cannot be rendered after `load_competition_canvas()`
- **Where:** R `competition_canvas.R:797-798` (`width = widget$width`, `height = widget$height`, both `NULL` by default) and `:830-831`; tests: R `_save_load.R:45-96` always pass `width = 900L, height = 400L` (or 800L).
- **What:** `jsonlite::write_json` writes a `NULL` as `{}`, so the file contains `"width":{},"height":{}`. On load the code tests `!is.null(width)` on the argument and then takes `envelope$width`, which is an empty list, not `NULL`. The documented behaviour ("`NULL` uses the values stored in the file, or package defaults when those are also `NULL`") fails.
- **Failure scenario:** `r_default_size_roundtrip.R`: `w <- animate_competition_canvas(tr, voters = V)`, `save_competition_canvas(w, f)`, `load_competition_canvas(f)`; the original widget renders (`htmltools::as.tags`), the loaded one fails with "missing value where TRUE/FALSE needed"; `load_competition_canvas(f, width = 900L, height = 400L)` renders. Python loading the same file gets 900 by 800 (its default for any dimension) while R's 1D default is 900 by 400.
- **Suggested fix:** treat an empty size as missing in `load_competition_canvas()` and write `null` (not `{}`) in `save_competition_canvas()`; add a test that saves and loads with the default size.
- **Also affects:** none in Python.

### S06d-009 [P1, confirmed] `voters` with a malformed shape is accepted by both languages and read differently; nothing checks it against the trace's voters
- **Where:** Python `plots.py:950-952`, R `competition_canvas.R:537` with `spatial_voting_canvas.R:10-17` (`.flat_to_xy`). No test passes a matrix, an odd-length vector or voters that differ from the trace's voters. Earlier: S05a-014, S05d-003 (coordinate arrays reshaped without checks), S05a-001 (a matrix read column by column).
- **What:** both functions take `voters` as a flat vector (Python also accepts an (n, 2) array), split it into x and y and never check the length or the number of columns. The two languages react differently, and the canvas does not compare `voters` with the voters the run used (the trace does not store them), so any other voters are drawn and used for indifference curves and winsets.
- **Failure scenario:** `check_voters_shape.py` and an R run: an odd flat length of 5 gives Python `voters_x` of 3 numbers and `voters_y` of 2 (unequal lengths), and R 2 and 2 (last number dropped). A (3, 3) matrix gives Python x = 0, 2, 4, 6, 8 and y = 1, 3, 5, 7 (no error), and R x = 0, 6, 4, 2 and y = 3, 1, 7, 5 (read column by column). In R an (n, 2) matrix, which Python accepts, is also read column by column. In 1D, voters (-9, -8, -7) with a trace run on (0, 2, 3) give the winset (-17, 1) with no error. Unlisted R/Python difference for the canvas, so P1.
- **Suggested fix:** check that the length is even (2D) and, for a matrix, that it has the right number of columns, and take the matrix row by row in R as in Python; consider storing the voters in the trace so that the canvas can check them (open question 1). Add tests for odd length, wrong column count and mismatched voters in both languages.
- **Also affects:** `competition_run` (same pattern, S05a-014, S05d-003).

### S06d-010 [P1, confirmed] A zero-round run gives different frames in R and Python
- **Where:** R `competition_canvas.R:165` and `:540` (`c(paste("Round", seq_len(n_rounds)), "Final")`); Python `plots.py:563` and `:944`. No test uses `max_rounds = 0`.
- **What:** `paste("Round", integer(0))` returns `"Round "` in R, so with zero rounds the R frame list is `"Round "` and `"Final"` while there is one set of positions and one set of vote shares. Python gives `["Final"]`.
- **Failure scenario:** `r_zero_rounds.R` (`max_rounds = 0L`, two stickers): R `rounds` = 'Round ', 'Final', `length(positions)` = 1, `length(vote_shares)` = 1; Python `rounds` = ['Final'], 1 and 1. The payload then has two frame labels for one frame of data; I did not run the player to see what it does with the extra label. Unlisted R/Python difference, so P1 (edge input).
- **Suggested fix:** build the labels with `sprintf` over `seq_len(n_rounds)` and test `max_rounds = 0` and 1 in both languages (`max_rounds = 1` works in both).
- **Also affects:** none.

### S06d-011 [P2, confirmed] The size limits are tested at one value; the boundary, 1D and bad values are not
- **Where:** R `_ic.R:77-90` and `_winset.R:71-84`; Python `_ic.py:109-118` and `_winset.py:105-114`.
- **What:** the tests use limits of 5 (9 curves needed) and 1 (3 winsets needed), far below the need. The check is `total > limit` in both languages, so a limit equal to the need passes (`check_limits.py`: `ic_max_curves = 9` with 9 curves is accepted, 8 is rejected; `winset_max = 3` accepted, 2 rejected), but no test pins that. The 1D path has no guard at all (`ic_max_curves = 0` and `winset_max = 0` are accepted in 1D, both languages); the docs do not say so (docstring and Rd also give the default as 2000 where the code default is 5000). `ic_max_curves = None` (Python) gives a raw `TypeError` and `NA` (R) gives "missing value where TRUE/FALSE needed". Negative and zero limits give the normal error. `compute_voronoi = TRUE` on a 1D trace is silently ignored (no warning) in both languages.
- **Failure scenario:** changing `>` to `>=` in either language passes all tests while rejecting a run that fits exactly.
- **Suggested fix:** test the equality boundary, a 1D call with a limit that would be exceeded, and `None` / `NA`; document that the limits do not apply to 1D.
- **Also affects:** the documentation default (Stage 7b).

### S06d-012 [P2, confirmed] `winset_k` is never tested, and it is ignored in 1D in both languages
- **Where:** no test passes `winset_k` or `winset_dist_config`; the 1D function receives neither (R `competition_canvas.R:154-159`, Python `plots.py:535-557`).
- **What:** in 1D, `compute_winset = TRUE` always draws the simple-majority interval, whatever `winset_k` is. The same is true of `winset_num_samples` and `winset_max` (accepted and ignored).
- **Failure scenario:** `check_1d_k.py` and an R run: nine voters, three competitors, `winset_k = 7` and `winset_k = 9` return the same interval as the default, (0.181, 0.7). A grid search gives (0.288, 0.7) for k = 7. In 2D, M07 (k ignored) passes all tests.
- **Suggested fix:** pass `k` to the 1D computation or raise an error when k is not simple; test `winset_k` in 1D and 2D in both languages.
- **Also affects:** Stage 7 (the code), documentation of `winset_k`.

### S06d-013 [P2, confirmed] Saved files: no version check, malformed files give raw errors that differ between languages, and no test covers them
- **Where:** R `competition_canvas.R:818-863`, Python `plots.py:1220-1265`; tests cover only a missing file and a wrong `format`.
- **What:** `version` is never read (`"2"`, a missing `version` and a payload with unknown keys all load). Legacy payloads (top-level `winsets`, `voronoi_cells`) load, and the JavaScript has code for them (`competition_canvas.js:43-110`), but no test or fixture file exists for an older file.
- **Failure scenario:** `xbad_py.py` and `xbad_r.R` over 15 files in `$S6D/out/badfiles/` (results are in `$S6D/out/badfiles/`, printed by the two scripts): a missing `payload` gives Python `KeyError: 'payload'` and R a widget with no data; a payload that is a list or a string gives Python `AttributeError` and R a widget (list) or "$ operator is invalid for atomic vectors" (string); a JSON list or `null` gives Python `AttributeError` and R "unexpected format ''"; a string width gives Python `ValueError: invalid literal for int()` and R loads; a truncated or empty file gives a parse error in both with different text. Inconsistent frame counts load without error. None of the messages says what was entered or how to fix it.
- **Suggested fix:** check `version` (error for a version the code does not know), validate that `payload` is an object with the keys the player needs, and test each case in both languages with the same message.
- **Also affects:** none.

### S06d-014 [P2, confirmed] Three Python assertions are vacuous, and some R and Python tests of the same name differ in strength
- **Where:** Python `test_competition_canvas_save_load.py:89-95` and `:102-118`, `test_competition_canvas_winset.py:164-167`; R `test_competition_canvas_winset.R:127-158`, `test_competition_canvas_1d.R:80-87`, `test_competition_canvas_voronoi.R:79-102`.
- **What:**
  - `test_load_competition_canvas_returns_html_1d` compares `payload["voters_x"]` with `json.loads(html[...].split("HTMLWidgets._init(")[0] or "{}").get("voters_x", payload["voters_x"])`. The split piece is the empty string, so the right side is `{}.get("voters_x", payload["voters_x"])`, which is `payload["voters_x"]`. The assertion compares a value with itself (I ran the expression).
  - `test_load_competition_canvas_payload_matches_original_1d` is named "matches original" but compares the file with constants (`n_dims == 1`, 3 voters, 3 rounds); the R tests of the same name compare the loaded widget with the original widget.
  - `test_winset_num_samples_affects_boundary_vertex_count` asserts `len16 is not None` where `len16` is `len(... or [])`, an integer, so it is always true. If no winset is found, both lengths are 0 and `0 >= 0` passes. The R test has `expect_false(is.na(...))`. Both assert only `len64 >= len16`, which holds when the counts are equal.
  - R `1D xlim covers all voter and competitor positions` checks only the voters (the competitor at 2.0 is outside the voters 1.8); the Python test checks both.
  - The "defaults to the trace's metric" tests (S06d-003) cannot tell Euclidean from Manhattan.
- **Failure scenario:** with winsets removed from the Python payload, `test_winset_num_samples_affects_boundary_vertex_count` still passes.
- **Suggested fix:** rewrite the three assertions to compare against the original payload and against strictly more vertices.
- **Also affects:** none.

### S06d-015 [P2, confirmed] Options and validation that no canvas test runs
- **Where:** coverage by the canvas tests alone (`$S6D/pycov.sh`, `$S6D/out/r_canvas_only_uncovered.csv`).
- **What:** lines never run by the ten files:
  - Python (`plots.py`): 293-316 (all 2D static overlays: centroid, marginal median, geometric mean, pareto set and their errors), 360, 383, 418, 520-521, 607, 611, 614 (1D IC without voters, default loss, sample count), 658, 687 (1D winset without voters), 875-877 (`competitor_names`), 881, 884, 898-900 (`trail`, `trail_length` errors and integer form), 912 (n_dims guard), 975, 979 (2D IC default distance and sample count below 3), 1029, 1033 (winset defaults, `winset_num_samples` below 4), 1083-1084 (empty winset), 1143-1144 (Voronoi error), 1156, 1162-1163 (empty cell), 1216 (2D `path`).
  - R (`competition_canvas.R`): 33-35, 43-67 (overlays), 72, 88, 92, 110, 134, 207, 209, 211, 291, 439, 459-464, 468, 471-472, 478-485, 497-498, 513, 566, 570, 627, 631, 672, 740.
  Not tested in either language: `seat_count` above 1 and several seat holders per frame, `seat_rule` Hare, `ic_loss_config` variants, `theme`, `title`, `dim_names` in 2D, `trail` values, `width` and `height` in 2D payloads, `competitor_names`, and the invalid-overlay error messages. The comment "a 3D guard test cannot be written without a mock" (R `_1d.R:248-252`, Python `_1d.py:276-280`) is right that a real 3D trace cannot be built (the engine rejects it: "competition currently supports only 1D or 2D bounds"), but a stub object with `dims()`, `dist_config()` and `strategy_kinds()` is enough in Python.
  My battery ran these options in both languages (`check_ov.py`, `check_ov.R`): the errors and messages for overlays, `trail`, `trail_length`, `competitor_names` and `theme` agree in meaning; the Python error types are `ValueError` and `TypeError`.
- **Failure scenario:** a typo in any of the listed branches is not noticed.
- **Suggested fix:** one test per validation branch and one multi-seat test in both languages (expected seat holders from hand calculation).
- **Also affects:** none.

### S06d-016 [P2, confirmed] Every fixture runs a competition without a `StreamManager`, which Q7 and S02d-006 say should be an error
- **Where:** all `competition_run()` calls in the ten files (for example R `_1d.R:9-22`, Python `_1d.py:34-41`). Decision: Q7. Earlier: S02d-006.
- **What:** Q7 requires `competition_run` to need a `StreamManager`. These fixtures never pass one and would fail after that change. They do not assert the old behaviour, but they depend on it.
- **Failure scenario:** after the Q7 change, all ten files fail at fixture construction; the Stage 11 plan must update them (and a test for the missing-manager error belongs in `test_competition.R` and `test_competition.py`, slice 6b).
- **Suggested fix:** create the manager inside one shared fixture helper per language so the change is made once.
- **Also affects:** the duplicated fixture helpers (S06d-020).

### S06d-017 [P2, confirmed] No test runs or parses the JavaScript
- **Where:** all ten files; R tests read only `w$x`; Python tests parse only the JSON payload out of the HTML.
- **What:** the player is a 2,473-line JavaScript file that nothing executes or syntax-checks in the test suites, and the only canvas payload consumer is that file.
- **Failure scenario:** `mut_py/J02_js_syntax_broken` (the JS file with a line of garbage appended) passes all 42 Python canvas tests. `node --check` rejects it (and accepts the original). J01 (S06d-004) shows that a wrong formula also passes.
- **Suggested fix:** add a CI step that runs `node --check` on each widget file, and a unit test, run with Node (no browser needed), of the pure functions such as `getCompetitionOverlayEntries`.
- **Also affects:** Stage 7c and 7d.

### S06d-018 [P2, confirmed] `overlays_static` is `null` in the Python 2D payload and absent in R
- **Where:** Python `plots.py:1198` (`"overlays_static": _serialise_overlays_static(overlays)` is `null` when empty), R `competition_canvas.R:739-741` (key omitted); 1D empty winset: `NaN` against `"NaN"` (S06d-007).
- **What:** in 10 of the 23 scenarios (all 2D scenarios without overlays) the Python payload has `"overlays_static": null` and the R payload has no `overlays_static` key. In 1D both languages omit the key. The JavaScript is likely to treat both as "no overlays", but I did not run it and no test shows it; the tests assert absence only for the legacy keys.
- **Failure scenario:** none today; a schema change would be done twice.
- **Suggested fix:** make both languages omit the key, and test the key set of an overlay-free payload in both.
- **Also affects:** `canvas_overlay_schema.md`.

### S06d-019 [P3, confirmed] R skips 39 of 41 canvas tests when the library cannot be called, and CI would not notice
- **Where:** R `skip_without_lib()` in every test except two of the save/load tests (`helper_lib.R:4-11`); Python has no skips.
- **What:** the skip applies only if `scs_version()` throws when the helper file loads (`.lib_available` is `FALSE`). The package loads `libscs_api` at `library(socialchoicelab)`, so an unavailable library normally fails the whole run before any test; the skip matters only if the library loads and then cannot be called. In that case `devtools::check(error_on = "error")` in `.github/workflows/ci.yml` reports skips as a note, not an error. In my run no test was skipped (41 run, 211 expectations, 0 failures; Python 42 tests, 0 skipped).
- **Failure scenario:** a broken but loadable library makes 39 R canvas tests report "skipped".
- **Suggested fix:** in CI, fail when `.lib_available` is false (an environment variable such as `SCS_REQUIRE_LIB=1`).
- **Also affects:** all R test files.

### S06d-020 [P3, confirmed] Fixtures are copied between files, and the R test files redefine the same helper
- **Where:** R `.ws_trace_2d` defined in both `_winset.R:6` and `_voronoi.R:4` ("Reuse the same 2D trace fixture" says the comment, but it is a copy); `_extract_payload` is copied into five Python files; the same 3 voters and 2 competitors appear 8 times per language.
- **What:** a change to the fixture (S06d-001, S06d-016) must be made in many places.
- **Failure scenario:** one copy is updated and another not.
- **Suggested fix:** move the fixtures and `_extract_payload` to `conftest.py` and `helper_canvas.R`.
- **Also affects:** none.

### S06d-021 [P3, confirmed] R saves numbers rounded to 15 significant digits; Python saves 17
- **Where:** R `competition_canvas.R:801` (`digits = NA`); Python `plots.py:532`.
- **What:** `digits = NA` writes 15 significant digits. All 59,726 numbers in my 23 scenarios differ by at most 5e-15 (relative) between the languages, and the R value equals the Python value rounded to 15 digits in every case. A file saved from R is therefore not a bit-exact record of the computed payload, while the docs say "without recomputing anything".
- **Failure scenario:** a user compares an R file with a Python file byte by byte, or a later test uses an exact comparison.
- **Suggested fix:** use `digits = I(17)`.
- **Also affects:** none.

## Findings map

Earlier P0/P1 findings in this slice's area (competition run and the overlays drawn from it). "Status" is one of: wrong-behaviour test, cannot catch, no test. Sources were checked against the two test sets in this slice only; tests in `test_competition.R` and `test_competition.py` (slice 6b) may cover some of the C API findings.

| Earlier finding | Severity | Status: wrong-behaviour test / cannot catch / no test | Test name or note |
|---|---|---|---|
| S02d-001 Aggregator with zero supporters moves to the origin | P1 | no test | no fixture contains an Aggregator (all ten fixtures use two stickers) |
| S02d-002 `share_delta_proportional` never moves anyone | P1 | no test | only `kind = "fixed"` is used |
| S02d-003 `reflect` boundary policy loops | P1 | no test | default boundary policy only |
| S02d-004 cycle signature keeps 6 digits | P1 | no test | no termination config; 2 rounds; stickers never move |
| S02d-005 two more `std::` distribution sites | P1 | no test | no `StreamManager`, no random draw anywhere in the ten files, so no draw-order change can show |
| S02d-006 core engine runs without a `StreamManager` | P1 | wrong-behaviour test | all ten fixtures call `competition_run` without one (S06d-016) |
| S02b-003 zero weight aborts the process in `winset_2d` | P0 | no test | Q18 now turns it into an error; I ran weights (0, 1) through the canvas: IC and winset raise an end-user error in both languages (class `SCSInvalidArgumentError` for IC and `SCSInternalError` for winset in Python); no canvas test |
| S02b-004 Voronoi cells dropped at a vertex | P1 | cannot catch | `_voronoi` fixture has two sites on the x axis; the same assertion fails on three sites (S06d-005) |
| S02a-003 `level_set_2d` p >= 100 gives Chebyshev | P1 | no test | no Minkowski run in any canvas test (S06d-003) |
| S02a-005 `level_set_1d` swallows invalid-argument errors | P1 | no test | through the canvas the 1D IC path rejects negative and NaN sensitivity with an error in both languages (`check_s02a005.py`), so the finding does not reach the canvas; no test of an invalid loss in 1D |
| S03a-006 `scs_winset_interval_1d` accepts NaN and Inf | P1 | no test | canvas voters (NaN, 2, 3) give the interval of (2, 3) with no error; a trailing NaN gives an empty interval (`check_nan_1d.py`); no test |
| S03c-001 experiment does not check positions, headings, voters for finiteness | P1 | no test | canvas fixtures use finite values only (belongs to 6b) |
| S03c-002 step and termination doubles unchecked | P1 | no test | fixtures use `fixed_step_size` 0.5 and 0.0 only |
| S03c-003 unknown seat rule, boundary, objective become defaults | P1 | no test | fixtures use valid names |
| S03c-004 `n_competitors * n_dims` overflow | P1 | no test | small sizes only |
| S03c-005 `strategy_kinds` null buffer | P1 | no test | the canvas calls `trace$strategy_kinds()` on every run with a valid buffer |
| S05a-002 zero-length config value segfaults R | P0 | no test | all configs have length 1 |
| S05a-004 vector lengths not compared with counts (competition_run) | P1 | no test | fixtures use consistent lengths |
| S05a-005 R competition default is 1D | P1 | cannot catch | every R fixture passes `make_dist_config(n_dims = ...)` explicitly, so a fix that rejects the default for 2D data is invisible |
| S05b-001 config builders read element 0 unchecked | P0 | no test | as S05a-002 |
| S05b-002 `competition_run` divides by zero weights | P0 | no test | no empty `weights` |
| S05b-003 inferred lengths never checked | P0 | no test | consistent lengths only |
| S05b-004 positions and headings of unchecked length | P0 | no test | headings never passed in the ten files |
| S05d-002 closed `StreamManager` treated as none | P1 | no test | no `StreamManager` in the ten files |
| S05d-003 coordinate arrays reshaped unchecked | P1 | no test | the canvas voter path has the same gap, with a different outcome in R (S06d-009) |
| S05d-004 `draw_voters` rejected by `competition_run` | P1 | no test | voters are hand-written arrays |

Owner decisions (not findings, listed because Stage 11 plans tests from them):

| Decision | Status | Note |
|---|---|---|
| Q5 exact winset emptiness | no test | S06d-006 shows the canvas reproducing the false-empty cases |
| Q7 ties between co-located competitors | no test | S06d-005 shows overlapping cells and zero votes for the second competitor |
| Q10 bounds used by a run recorded and readable | no test | the canvas takes axis limits from the data and has no bounds field |
| Q13 statistics from the core under the run's metric | no test | S06d-004 |

Count of earlier P0/P1 findings that no test could catch: **25 of 26**: 23 with no test, 2 with a test that cannot catch them (S02b-004 and S05a-005), and 1 (S02d-006) whose behaviour all ten fixtures rely on. The 4 owner decisions above also have no test.

## Tests in one language only

All other tests are in both languages with the same name. Pairs whose inputs or strength differ are listed too.

| Test | R | Python | Note |
|---|---|---|---|
| `save_competition_canvas` rejects a non-widget | yes (`_save_load.R:140-145`) | no | Python has no `save_competition_canvas`; it saves through the `payload_path` argument of `animate_competition_canvas` (API difference, slice 6a) |
| `load_competition_canvas` importable from the top level | no | yes (`_save_load.py:182-184`) | R exports are checked by the package tests |
| Load returns a widget whose payload equals the original (1D, 2D) | 2 tests compare loaded and original widget | 3 tests; none compares with the original (S06d-014) | R is stronger |
| Width and height override | 1D, 900x400 to 1200x500, checks `w$width` | 2D, 900x800 to 1200x600, checks the CSS text | different dimension and different check |
| Save writes a valid `.scsview` | checks the return value, `ylim` in 2D | checks `voters_y` in 2D | checks differ slightly |
| 1D xlim covers positions | voters only | voters and competitors | R weaker (S06d-014) |
| 1D "no winsets" | uses the default | passes `compute_winset = FALSE` | same intent |
| 1D positions are length-1 inner lists | length only | length and list type | Python stronger |
| IC missing voters / `ic_max_curves` error | message text only | `ValueError` and message | Python also pins the error class |
| Voronoi "IC defaults to the trace's metric" | also asserts `indifference_curves` in frame 1 | asserts only `overlays_frames` | R slightly stronger; both cannot tell the metric (S06d-003) |
| `winset_num_samples` | asserts no NA | `is not None`, always true | Python vacuous (S06d-014) |
| Voronoi non-Euclidean override raises | regex "Euclidean" | regex "Euclidean.*uniform" | Python more specific |
| Fixtures | `dist_config` built with `n_dims`; flat vectors | `DistanceConfig(salience_weights=...)`; arrays of shape (n, d) | same data |

Counts: R has 41 tests (15, 7, 8, 5, 6 in the five files), Python 42 (15, 7, 9, 5, 6). All 41 R tests and 42 Python tests pass (R: 211 expectations, none skipped).

Tests of the ten files that run under a second: yes (R 0.8 s, Python 0.2 s); determinism: no random draw, no seed needed, no clock or network use (the saved `created` time is never asserted); temporary files use `tempfile`, `NamedTemporaryFile` or `tmp_path` and are removed; one hard-coded path `/tmp/does_not_exist_xyz.scsview` (Python `_save_load.py:194`) is only read to check the error. I ran the Python files three times, once in reverse order, with the same result (42 passed).

## Open questions
1. Should the trace store the voters it ran with, so that `animate_competition_canvas()` can check or drop its own `voters` argument? Today the canvas draws and computes overlays from any voters it is given (S06d-009).
2. Should 1D winsets support `winset_k` and `winset_dist_config`, or should the 1D call reject them (S06d-012)?
3. How should a missing number be written in `.scsview` files: `null`, `"NaN"` or `NaN` (S06d-007)? The owner's rule against backward compatibility before opening suggests choosing one and changing both writers.
4. What should a run with zero rounds show: one frame ("Final") as Python does, or none (S06d-010)?
5. Should the saved file check `version`? If yes, which versions must still load, given the rule that backward compatibility is not kept before the project opens?

## Out-of-slice notes
- `r/R/functions.R:277-280`: R `convex_hull_2d()` takes a flat vector and reads an (n, 2) matrix column by column without an error (my first R battery run passed a matrix and got a 6-vertex hull where Python gives 5); Python accepts both forms. Same family as S05a-001.
- `r/R/competition_canvas.R:380` and `python/src/socialchoicelab/plots.py:806`: the docs give `ic_max_curves` default 2000; both code defaults are 5000.
- `r/R/competition_canvas.R:393-395`: documented `winset_k` is "simple" or a positive integer; Python's default is -1, and Python accepts -5 as simple majority (S03b-014) while R rejects it.
- Python 1D default height is 800 (`plots.py:736`) while R's 1D default is 400 (R sizing policy); a 1D animation saved in R and loaded in Python becomes 900 by 800 (S06d-008).
- `r/inst/htmlwidgets/competition_canvas.js:43-110`: branches that read the legacy 2D payload layout are backward-compatibility code; under the pre-open rule they are removal candidates unless the 1D path still needs them (the 1D payload still uses top-level keys).
- Website `_build_canvas_payload` (Q13 Implies) has no tests in this slice and is not covered by these files.
- Python `CompetitionTrace` supports `with` (`_competition.py:187-190`) and `__del__`, but has no `close()` method (calling it raises `AttributeError`), unlike `StreamManager` and `Winset`; the save/load tests leave their traces to the garbage collector.

## Scripts and outputs
All in `/private/tmp/claude-501/s/078774551274/scratchpad/stage6d/`: `scen/scenarios.json`, `scen/mutations.json`; `run_py.py`, `run_r.R`, `compare.py`, `out/py/`, `out/r/`; `xload_r.R`, `xload_py.py`, `xcheck.py`, `out/xload/`; `verify_payload.py`, `verify_1d.py`, `q13_stats.py`, `q5_canvas.py`, `check_*.py` and `check_*.R`; `mutations.py`, `run_py_mut.py`, `r_patch.R`, `r_one_mut.R`, `run_r_mut_tests.R`, `live_check.py`, `live_check_r.py`; `pycov.sh`, `rcov_canvas.R`, `out/r_canvas_only_uncovered.csv`.
