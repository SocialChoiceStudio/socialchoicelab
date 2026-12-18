# Stage 06c: static plot tests (R and Python)
Model / effort: Sonnet 5.5 / high   Commit: 5e7e355 (code unchanged since 95f1860)   Files reviewed: 7 test files, 1,811 lines, read in full: R `test_plots.R` (488), `test_palette.R` (153), `compound_api_interactive_common.R` (292), `test_compound_api_interactive.R` (28); Python `test_plots.py` (599), `test_palette.py` (205), `test_compound_api_interactive.py` (46). I also read `r/tests/testthat/helper_lib.R` (13), the R and Python palette files in full, and the static-plot functions in `r/R/spatial_voting_canvas.R` and `python/src/socialchoicelab/plots.py` (lines 60-290 and 1260-1790) only as far as needed to judge the tests, plus `python/compound_api_interactive_common.py` (307).
Not read: the competition-canvas code in `plots.py` and `competition_canvas.R` (slice 6d and Stage 7), the JavaScript files other than the lines cited, and `r/tests/testthat/test_functions.R` except its four `plot_utility_surface` tests (lines 251-305, slice 6b's file), which I ran as the partner of Python's utility-surface tests.

Scratch scripts and outputs are in `/private/tmp/claude-501/s/078774551274/scratchpad/stage6c/` (called `$S6C` below). Every R and Python process that could crash installed the quiet handler first; none crashed. Nothing in the repository was changed.

## Summary
- **Counts:** 0 P0, 3 P1, 7 P2, 4 P3 (14 findings). All are confirmed by running code, except where a finding says "plausible".
- **Most important (S06c-003, P1):** no test in these files checks a single x or y value of an indifference curve, preferred region, winset, hull or uncovered-set polygon, and no test checks a palette colour value. I broke the code in 25 ways in each language (swapped coordinates, wrong radius, shifted polygons, wrong colours, wrong contour levels) and ran the unchanged tests. Of the 24 breaks that are not control cases, **23 passed in Python and 23 passed in R**. This is the table Stage 11 needs: the local Euclidean circle (Q13), the p >= 100 square (S02a-003) and a wrong contour ring would all go unnoticed.
- **R and Python send different data to the browser (S06c-001, P1):** I built 126 figures and utility surfaces in both languages and compared the JSON the browser receives. They agree to 1e-9 in every coordinate and colour, except that R sends a bare number or string where Python sends an array whenever a vector has one element. With one voter, R's voter is not drawn; `plot_utility_surface(n_levels = 1L)` in R throws a JavaScript error; the 1D interval at the ideal point is not drawn in the R interactive demo. No test uses one voter, one alternative or one level.
- **Palette values are identical in both languages** (269 palette and theme entries compared: equal, except the invalid layer type below). Nothing in either test suite ties the two together (S06c-004). `scl_theme_colors()` with an unknown layer type fails in R with "subscript out of bounds" and returns a colour in Python (S06c-002). `color_by_voter = TRUE` with `theme = "bw"` fails in both languages (S06c-005).
- **Skipped tests:** 23 R tests in these files skip silently when `scs_version()` fails; the Python compound-API test turns any exception, including a `TypeError` from a renamed argument, into a skip (demonstrated). CI runs neither with a skip check (S06c-009).
- **Earlier P0/P1 findings in this area:** 12 placed in the Findings map. **9 have no test that could catch them**, 1 is asserted by a test (the Yolk layer, already known under Q14), and 2 belong to slice 6d.

## Contracts this layer provides
For later stages. "Verified" means run in `$S6C`.

**What a static figure is.** Python returns a `dict` (keys without a leading underscore are the JSON payload; `_width` and `_height` are Python-only). R returns an `htmlwidget` whose `$x` is the payload. For all 126 figure and surface cases built (`build_py.py`, `build_r.R`, compared by `compare.py`) the two payloads have the same keys and the same numbers to 1e-9, with the exceptions listed in S06c-001, S06c-002, S06c-005 and S06c-011.

**Shapes.** Every polygon layer is a flat `[x0, y0, x1, y1, ...]` array whose last vertex repeats the first. `layer_ic` and `layer_preferred_regions` give one polygon per voter: 65 points without `dist_config` (local circle, Q13) and with a Euclidean config, 5 points for Manhattan and Chebyshev, 5 points for Minkowski p >= 100 (S02a-003), 65 points for other Minkowski orders. The local circle and the core's Euclidean polygon agree to 3.3e-16 (verified, voters at distinct points). A layer function given an empty polygon (empty hull, empty uncovered boundary, empty winset) returns the figure unchanged.

**Palette.** `scl_palette(name, n, alpha)` cycles the palette; `"auto"` picks `okabe_ito` for n <= 7, `dark2` for n = 8 and `paired` above. Colours are `rgba(r,g,b,a)` with the alpha printed with `%.3g`. `scl_theme_colors(layer_type, theme)` takes the palette slot of the layer type (winset 0, yolk 1, uncovered_set 2, convex_hull 3, voters 4, alternatives 5) and the alphas listed in `palette.py:102-109`. The `bw` theme returns grey `rgba(200,200,200,fill)` and `rgba(30,30,30,line)`. All of this is the same in both languages (verified).

**Test infrastructure.** R tests that need the library start with `skip_without_lib()` (`helper_lib.R:10`), which skips when `scs_version()` errors. Python tests have no skip helper. Neither language's tests use random numbers, the clock, the network or the screen; they use `tempfile` and clean up. `save_plot` in R needs pandoc (`selfcontained = TRUE`); it is installed here (`/opt/homebrew/bin/pandoc`) and the test has no pandoc check.

**Owner decisions.** No test in these files contradicts Q5, Q13 or Q14. The tests Q13 requires for this slice do not exist (see the Findings map note). The Yolk tests are known (Q14) and are not reported again.

## Findings

### S06c-001 [P1, confirmed] R sends one-element vectors as bare values; Python sends arrays, and the browser code breaks in R
- **Where:** r/R/spatial_voting_canvas.R:167-183 (`voters_x`, `voters_y`, `voter_names`, `alternative_names`); r/R/functions.R:485 (`level_values`); r/tests/testthat/compound_api_interactive_common.R:84-85 and r/compound_api_interactive_demo.R:56-60 (`pts`). Browser code: r/inst/htmlwidgets/spatial_voting_canvas.js:522-526, 1222-1241; r/inst/htmlwidgets/utility_surface_canvas.js:153; python/compound_api_interactive_shell.html:160-170. The Python copies of `spatial_voting_canvas.js` and `utility_surface_canvas.js` are byte-identical to the R files (`cmp`).
- **What:** htmlwidgets writes a length-1 R vector as a scalar (`"voters_x":0.3`), as seen in the real widget HTML from `htmltools::renderTags` (`$S6C/r_onevoter.R`, `$S6C/r_us1.R`). Python's lists always become arrays. The JavaScript tests `.length` and calls `.forEach`, which a number does not have.
- **Failure scenario:** (a) `plot_spatial_voting(c(0.3, 0.4))` in R: `voters_x` is `0.3`; the draw loop `for (vi = 0; vi < vx.length; ...)` runs zero times, so the voter is not drawn (confirmed in the payload; the drawing outcome follows from the loop and was not run in a browser). (b) `plot_utility_surface(0, 0, n_levels = 1L)` in R: `"level_values":-9.99...` and `d.level_values.forEach` throws `TypeError: d.level_values.forEach is not a function` (run with `node`). (c) One alternative with `show_labels = TRUE`: `alternative_names` is the string `"Alt 1"` and `an[0]` is `"A"`. (d) `compare_compound.py`: in the R interactive payload the 1D interval at the ideal point is `"pts":0` (Python `[0.0]`), so the `pts.length === 1` branch of the demo page is never reached. Python gives the right data in all four cases.
- **Suggested fix:** Mark these fields as arrays when building the R payload (for example `I()` or `as.list()` on `voters_x`, `voters_y`, `voter_names`, `alternative_names`, `level_values`, `pts`), or serialise with `auto_unbox = FALSE` for those fields. Add R and Python tests that compare the serialised JSON of one-voter, one-alternative and one-level figures.
- **Also affects:** the R competition canvas (slice 6d should check one-competitor and one-round payloads); `test_palette.R` and `test_plots.R` check R lists, never the JSON, so they cannot see this.

### S06c-002 [P1, confirmed] Invalid input to the plot functions gives different results in R and Python, and no test covers any of it
- **Where:** r/R/spatial_voting_canvas.R:135-200 and r/R/palette.R:145, 153; python/src/socialchoicelab/plots.py:172-286, 1268-1500 and palette.py:167-184. P1 because the Stage 6 rule makes an unlisted R/Python behaviour difference P1; each instance alone is low impact on valid use.
- **What:** `$S6C/edge_py.py` and `edge_r.R` ran 33 odd inputs through Python and 32 through R (the 33rd, an upper-case file extension, is Python only) (`edge_py_out.txt`, `edge_r_out.txt`). Differences:

| Input | R | Python |
|---|---|---|
| `scl_theme_colors("winnset", "dark2")` (unknown layer type), `.layer_fill_color` | error `subscript out of bounds` (`palette.R:145`, a named integer vector indexed with `[[`) | returns a colour (teal slot 0, alphas 0.18 and 0.65, `palette.py:169-173`) |
| `plot_spatial_voting(voters = empty)` | widget with `xlim` of length 0 | `TypeError: 'NoneType' object is not subscriptable` |
| `sq` of length 1 (also `layer_ic`) | silent `NA`: `sq: [1, null]`, five curves whose coordinates are all `NA` | `IndexError` |
| `dim_names` of length 1 | silent `NA` second name | `IndexError` |
| odd-length `alternatives` | last number silently dropped | raw NumPy `ValueError` |
| hull matrix with three columns | raw error `no 'dimnames' attribute for array` | first two columns used silently |
| `scl_palette("dark2", -1)` | error `argument must be coercible to non-negative integer` | `[]` |
| `title = NULL` / `None` | `null` | the string `"None"` (`plots.py:274`) |
| `animate_competition_canvas(list(a = 1))` | `Expected a CompetitionTrace object, got list.` | `AttributeError: 'dict' object has no attribute 'dims'` |
| `scl_palette(alpha = NaN)` | `rgba(...,NaN)` | `rgba(...,nan)` |

  Behaviour that is the same in both and also unchecked: odd-length voters (last number dropped), voter or alternative names of the wrong length, `sq` of length 3, reversed `xlim`, NaN voters, negative `width`, alpha outside 0-1.
- **Failure scenario:** A script ported from R to Python (or back) with a typo in a layer type, or an `sq` of the wrong length, either draws a plot with missing shapes or stops with an unrelated message.
- **Suggested fix:** Validate in both languages with one end-user message ("what failed, what was entered, how to fix") and add one shared test table of bad inputs.
- **Also affects:** S05a-004, S05d-003 and S05c-006 are the same family in the non-plot functions.

### S06c-003 [P1, confirmed] No test checks a polygon coordinate or a colour value; 23 of 24 deliberate breaks pass unchanged in each language
- **Where:** `r/tests/testthat/test_plots.R:190-400`, `python/tests/test_plots.py:242-432` (layers); `test_palette.R`, `test_palette.py` (colours).
- **What:** The tests for `layer_ic`, `layer_preferred_regions`, `layer_winset`, `layer_convex_hull` and `layer_uncovered_set` check that a key exists, or count the polygons. The only numeric checks in `test_plots` are `sq`, explicit `xlim`/`ylim`, width and height, that the default range includes the origin, the centroid, the marginal median (and the Yolk radius, Q14); six in each language. I broke the code one way at a time in a scratch copy and ran the unchanged tests:
  - **Python:** `$S6C/mut_py.py`, results in `mut_py_results.json`: 25 breaks, 94 tests each. R: `$S6C/mut_r.R`, results in `mut_r_results.txt`: 25 breaks, 129 to 141 expectations each.
  - **Caught (2 of 25, in each language):** the control `layer_centroid` x and y swapped (caught by `layer_centroid position matches mean`, which uses asymmetric voters), and the hole and outer fill colours swapped in `layer_winset` (caught by the explicit-fill test). That is 1 non-control break caught out of 24.
  - **Not caught (23 in each language):**

| Break | Python | R |
|---|---|---|
| `layer_ic` without `dist_config`: radius times 1.5 (the Q13 local circle) | PM01 passes | RM01 passes |
| `layer_preferred_regions` without `dist_config`: radius times 0.5 | PM02 | RM02 |
| `layer_ic` and `layer_preferred_regions` with `dist_config`: polygon x and y swapped (a wrong contour ring) | PM03 | RM03 |
| `layer_ic` with `dist_config`: ring not closed | PM12 | RM12 |
| `layer_winset`: every x shifted by 1 | PM04 | RM04 |
| `layer_convex_hull`: x doubled | PM05 | RM05 |
| `layer_uncovered_set`: x shifted by 1 | PM06 | RM06 |
| `plot_spatial_voting`: `voters_x` and `voters_y` swapped | PM07 | RM07 |
| `plot_spatial_voting`: `sq` x and y swapped | PM08 | RM08 |
| `plot_spatial_voting`: `xlim` and `ylim` swapped | PM09 | RM09 |
| `layer_marginal_median`: always the origin | PM10 | RM10 |
| `layer_ic(color_by_voter = TRUE)`: palette always `dark2`, ignoring theme and `palette` | PM14 | RM14 |
| `plot_utility_surface`: surface transposed, wrong ring levels, ideal x and y swapped | PM15, PM16, PM17 | RM15, RM16, RM17 |
| palette: two `dark2` slots swapped; winset fill alpha 0.28 to 0.5; one `okabe_ito` hex off by one; winset given the voters slot; `auto` boundary moved from 8 to 7; alpha printed with 2 digits; green and blue channels swapped; 8th `dark2` hex changed | PM18 to PM25 | RM18 to RM25 |

  Several of these are the actual defects the review is looking for: PM01/RM01 are what the Q13 refactor could break, and PM03/RM03 is a wrong contour ring.
- **Failure scenario:** The Q13 change removes the local circle, S02a-003 is fixed, or someone edits `_LAYER_SLOTS`; every test stays green while the picture is wrong.
- **Suggested fix:** Assert coordinates for one asymmetric voter set: for `ic_polygon_2d`, check that each vertex is at the same distance (under the config) from the voter as the status quo is, and that the first and last vertex are equal; for winset and hull, compare with a hand-computed polygon; for the palette, compare with a golden JSON of hex-to-rgba values shared by both languages (S06c-004). Add the Q13 test that `layer_ic` without `dist_config` equals the explicit Euclidean config to 1e-12.
- **Also affects:** Stage 11 test plan.

### S06c-004 [P2, confirmed] Palette tests check text format, not colour values, and nothing links the two languages
- **Where:** r/tests/testthat/test_palette.R:7-107; python/tests/test_palette.py:22-113.
- **What:** Both files test the shape (`^rgba\(`), the count, the cycle, that `auto` equals a named palette, that fill alpha is below line alpha, that unknown names fail, and the `bw` grey prefix. No test checks one hex value, one slot, one alpha, or that R and Python return the same string. I compared 269 palette and theme entries across languages (`compare.py`, every named palette and `auto`, nine values of n between 1 and 20, five alphas, six layer types, five themes, the 1D candidate colours and the overlay colours): all identical. The suites would not notice if they stopped being identical (breaks PM18 to PM25 and RM18 to RM25 above).
- **Failure scenario:** One side's `okabe_ito` is edited by one digit; both suites pass, and the same figure has two colours in R and Python.
- **Suggested fix:** Put the 269-entry table (or a smaller subset including the `bw` theme and n = 8, 9) in one JSON file under `docs/` or `tests/data/`, read by both test suites.
- **Also affects:** R `.candidate_colors_1d` branch for more than 7 competitors is untested in R (covr: `palette.R:125`).

### S06c-005 [P2, confirmed] `color_by_voter = TRUE` with `theme = "bw"` raises in both languages, and no test combines them
- **Where:** r/R/spatial_voting_canvas.R:239-247, 307-311; python/src/socialchoicelab/plots.py:1290-1296, 1351-1355.
- **What:** `pal_name` is the theme name when `palette = "auto"`, and `scl_palette("bw")` is not a palette. `bw` is a valid theme everywhere else. `$S6C/build_py.py` and `build_r.R` (cases `ic_cbv_theme_bw`, `pref_cbv_theme_bw`): R `scl_palette: unknown palette 'bw'. Available: dark2, set2, okabe_ito, paired.`; Python the same text with a different list order. The message names a palette the user never typed.
- **Failure scenario:** `layer_ic(fig, voters, sq, color_by_voter = TRUE, theme = "bw")` stops. The tests that use `bw` (`test_full_composition_with_bw_theme`, `plot_spatial_voting ... bw theme`) never set `color_by_voter`; the tests that set it never use `bw`.
- **Suggested fix:** Decide what per-voter colours mean in a black-and-white theme (a grey ramp, or a clear error that says to pass `palette=`), then add a theme-by-option test table covering all 5 themes by `color_by_voter`.
- **Also affects:** code in Stage 7; both languages.

### S06c-006 [P2, confirmed] The test fixtures make wrong answers look right
- **Where:** r/tests/testthat/test_plots.R:3-5 and python/tests/test_plots.py:18-20 (`VOTERS`, `ALTS`, `SQ`); test_plots lines 55-66 (R), 78-81 (Python); R 481-488, Python 545-551.
- **What:** Five things in the data:
  1. `SQ = (0, 0)` is also the ideal point of voter 2 and alternative 1. That voter's indifference curve is 65 copies of one point, and its preferred region is empty (`$S6C` `ic_*_sq` cases: 1 distinct point in both languages). Tests count curves and never see it. The Chebyshev winset on this fixture is empty (0 paths), so the "Chebyshev winset" tests (R:293, Python:326) assert only that the call does not fail, and the comment says so.
  2. `SQ = (0, 0)` is the same in x and y, so a swapped `sq` passes (PM08, RM08).
  3. The explicit-limits test uses `[-2, 2]` for both axes, so swapped limits pass (PM09, RM09). The default-range test checks only that the origin is inside.
  4. The marginal-median fixture has y = 0 for all three voters and median (0, 0): a function that always returns the origin passes (PM10, RM10).
  5. The utility surface is tested with the ideal at (0, 0) and equal limits, for a Euclidean metric: transposing the surface or swapping the ideal passes (PM15, PM17, RM15, RM17). The centroid test uses asymmetric voters and does catch a swap (control PM11, RM11).
- **Failure scenario:** As in the breaks above.
- **Suggested fix:** Use a status quo that is not a voter and has unequal coordinates, limits of different width, a median that is not the origin, and a surface with the ideal off the diagonal. Keep one symmetric case on purpose.
- **Also affects:** none.

### S06c-007 [P2, confirmed] The utility-surface "peak is at the ideal" test is a tautology, and no test can see a ring or the surface values
- **Where:** python/tests/test_plots.py:575-577 and r/tests/testthat/test_functions.R:283-293; python/src/socialchoicelab/plots.py:1745 (`"ideal_u": float(max_u)`) and r/R/functions.R:470 (`ideal_u <- max_u`).
- **What:** The payload sets `ideal_u` equal to `max_u` by construction, so `ideal_u == max_u` holds for any `z`. The other tests check lengths (`xvals`, `yvals`, `z`, `level_values`) and finiteness. No test checks any `z` value, any ring level, or the ring drawn by `utility_surface_canvas.js` (marching squares, Q13); there are no JavaScript tests in the repository. Q13 requires rings from `level_set_polygon_2d`; the required test (Manhattan rings have exactly 4 corners and equal `level_set_polygon_2d`) does not exist.
- **Failure scenario:** PM15 to PM17, RM15 to RM17: a transposed surface, wrong ring levels, or a swapped ideal pass. `plot_utility_surface(loss_config = make_loss_config("threshold"))` gives `min_u` -2.83 in R and -1.83 in Python (S05a-008, `$S6C/thr.py`, `thr.R`); no test builds that surface.
- **Suggested fix:** Compute `z` at three grid points by hand (for example the ideal point, one point at distance 1, one off-diagonal point) and check `ideal_u` against the surface value at the ideal grid point, not against the maximum.
- **Also affects:** Stage 7, Q13.

### S06c-008 [P2, confirmed] The compound-API interactive tests check payload shape only, and Python turns any exception into a skip
- **Where:** r/tests/testthat/test_compound_api_interactive.R:19-28, compound_api_interactive_common.R:142-282; python/tests/test_compound_api_interactive.py:34-46, python/compound_api_interactive_common.py:195-282.
- **What:** `validate_interactive_payload` checks counts (97 IC frames, 48 winset frames, 15 uncovered frames, 36 Voronoi frames, 3 cells each), that interval endpoints are sorted, and that at least one winset frame is non-empty. It never looks at a coordinate. R and Python build the same payload (`$S6C/compare_compound_out.txt`: all numbers equal to 1e-9; the only data difference is S06c-001's `pts`), and the tests compare neither with each other nor with a known value. Breaks that pass: intervals doubled (CM01, CR01), orbit radius 0.82 changed to 0.2 (CM02, CR02), uncovered boundary tripled (CM04, CR04). A call that raises: R reports an error (CR03, `errors=1`); Python reports **skipped**, because the test is `try: build_payload() except Exception as e: pytest.skip(...)` (CM03, `93 passed, 1 skipped`).
- **Failure scenario:** Renaming an argument of `ic_interval_1d` makes the R suite fail and the Python suite pass with one skip, which CI does not report (S06c-009).
- **Suggested fix:** Catch only an import or library-load error in the skip, and compare the R and Python payload checksums (or a few values) with a stored reference.
- **Also affects:** the helper files are demo code: R's is in `r/tests/testthat/`, Python's in `python/`; the R test sources a file that is not a test.

### S06c-009 [P2, confirmed] Skipped tests: 23 R tests and 1 Python test can skip silently, and CI would not notice
- **Where:** r/tests/testthat/helper_lib.R:5-12 (21 uses in `test_plots.R`, 1 in `test_palette.R`, 1 in `test_compound_api_interactive.R`); python/tests/test_compound_api_interactive.py:37-38; .github/workflows/ci.yml:153-156 and 197-198.
- **What:** R: if `scs_version()` fails, every test marked `skip_without_lib()` skips; with `.lib_available` forced to FALSE (`CR05`) 23 tests skipped and none failed. The tests that need no library keep passing, so the suite looks healthy. Python: only the compound test skips, on any exception (S06c-008). CI runs `devtools::check(error_on='error')` and `pytest python/tests/ --tb=short`; neither counts skips. In practice R fails earlier at `library()` if the library cannot load, so the R skip applies only to a library that loads and then fails on its first call.
- **Failure scenario:** A broken or mismatched `libscs_api` that loads but errors on call leaves 23 R plot tests skipped and CI green.
- **Suggested fix:** In CI set an environment variable that makes `skip_without_lib()` an error, and run `pytest -rs --strict-markers` with a check that the skip count is zero.
- **Also affects:** the same pattern exists in other R test files (slice 6b and 6d).

### S06c-010 [P2, confirmed] Matching R and Python tests check different things, and some tests exist in one language only
- **Where:** see "Tests in one language only" and the list below.
- **What:** Pairs whose assertions differ:
  - `animate_competition_canvas`: R checks the exact list of 15 payload names, the lengths and the trail value (`test_plots.R:104-113`); Python checks substrings of the HTML (`"voters_x" in html`, `ScsCanvasCore or scs_canvas_core`). The R test pins R's key list, so it would fail if R added the `overlays_static` key that Python sends (S06c-011); no Python test pins Python's key list, so a renamed or dropped key passes.
  - Validation: Python tests invalid `trail`, invalid `trail_length` and wrong `competitor_names`; R has the same checks in code (`$S6C/anim_err.R`) and no test. R tests a non-trace argument; Python has no test and raises a raw `AttributeError`.
  - `layer_ic(color_by_voter = TRUE)`: R counts curves; Python also checks at least two distinct line colours (`test_plots.py:362`).
  - Composition: R asserts two of the six layers (`test_plots.R:446-447`); Python asserts all six.
  - `scl_palette` cycle: Python also asserts the first two colours differ; R asserts only that slot 1 equals slot 8 (`test_palette.R:35`), which a constant palette would pass.
  - Compound payload: Python compares scenario, id and result of each check between build and re-validation; R compares only the number of checks.
  - Python-only functions `render_spatial_voting_html` and `save_utility_surface` have tests; the R equivalent (`htmlwidgets::saveWidget`) has none.
- **Failure scenario:** A defect fixed or introduced in one language is found by one suite and not the other.
- **Suggested fix:** Put the shared assertions in a table of cases that both suites read (S06c-004, S06c-002), and keep language-specific tests only where the API differs.
- **Also affects:** none.

### S06c-011 [P3, confirmed] Harmless payload differences between R and Python
- **Where:** r/R/spatial_voting_canvas.R:154 and 182; python/src/socialchoicelab/plots.py:269 and the animation payload.
- **What:** With no alternatives R sends `"alternative_names":"Alt "` (`paste0("Alt ", seq_len(0))` returns `"Alt "`) and Python sends `[]`; R sends `"layers":[]` for an empty figure and Python `{}`; Python's animation payload has `"overlays_static": null` and R omits the key (`$S6C/anim_r.R`, `anim_py.py`). The browser code ignores all three. They are listed because the test comparison in S06c-001 and S06c-010 would otherwise report them.
- **Failure scenario:** none on current code.
- **Suggested fix:** Return `character(0)` for no alternatives; send the same empty container.
- **Also affects:** none.

### S06c-012 [P3, confirmed] Some tests promise more than they check
- **Where:** python/tests/test_plots.py:84-87 (`auto_range_set` checks `lo <= hi`), :126-129 (`ScsCanvasCore in html or scs_canvas_core in html.lower()`), :326-331 and r/tests/testthat/test_plots.R:293-300 (Chebyshev winset; passes whatever it returns, see S06c-006), python/tests/test_plots.py:372-376 and r/tests/testthat/test_plots.R:340-345 (`layer_ic with custom voter_names`: the argument is read and never used in `layer_ic`, `layer_preferred_regions` in either language, so the test passes for any value); python/tests/test_palette.py:52-55 (`alpha_one_omits_trailing_zero`: the pattern also matches `1.0`); r/tests/testthat/test_plots.R:156 (`layer stack keys exist`, repeats two other tests).
- **What:** The names of these tests describe a check that is not made.
- **Failure scenario:** A reader assumes behaviour is covered when it is not. `name` and `line_width` are ignored by the layer functions too (the R docs say so); the `voter_names` argument has no documentation of being ignored.
- **Suggested fix:** Delete the tests or give them an assertion that can fail; remove or document the unused arguments.
- **Also affects:** none.

### S06c-013 [P3, confirmed] `scl_theme_colors("voters", "bw")` does not return the colour voters are drawn with
- **Where:** r/R/palette.R:143-146 and 157-162; python/src/socialchoicelab/palette.py:170-172 and 187-192.
- **What:** In the `bw` theme `scl_theme_colors("voters")` returns `rgba(200,200,200,0.85)` and `rgba(30,30,30,1)` while the plot's voter dots use `voter_fill = rgba(30,30,30,0.85)`. The documentation says the function returns what the `layer_*` functions will use; no `layer_*` function draws voters. The test "works for all layer types" checks only the format.
- **Failure scenario:** A user who matches custom drawing to `scl_theme_colors("voters", "bw")` gets light grey dots on a dark-grey plot.
- **Suggested fix:** Return `voter_fill` for the `voters` and `alternatives` types in `bw`, or drop those two types from the documented list.
- **Also affects:** both languages.

### S06c-014 [P3, confirmed] Test helper placement and a dead helper
- **Where:** r/tests/testthat/compound_api_interactive_common.R (292 lines, loaded by `sys.source`); python/compound_api_interactive_common.py (307 lines, reached by `sys.path.insert` in the test); r/R/spatial_voting_canvas.R:85-87 (`.matrix_to_flat_xy`).
- **What:** The demo's payload builder lives in the R test directory but in the Python project root, so the two tests load their helper differently. `.matrix_to_flat_xy` is defined and used nowhere.
- **Failure scenario:** none.
- **Suggested fix:** Move both helpers next to each other (for example `tests/helpers/` in each package, or the demo directory), and remove the unused R function.
- **Also affects:** none.

## Findings map
Earlier P0 and P1 findings in the area of these tests (the polygon and palette code behind the static plots, and the compound payload). "Would it catch it?" is for the tests in this slice.

| Earlier finding | Severity | Status: wrong-behaviour test / cannot catch / no test | Test name or note |
|---|---|---|---|
| S02b-001 equal non-unit salience weights make shapes the wrong size | P0 | no test | Fixed by PR #1 at this commit: `layer_ic` with weights (2,2) has radius 1.0 and `layer_winset` area 3.1365 in both languages (`$S6C/w22.py`, `w22.R`, `w22b.py`). No plot test uses equal non-unit weights, so a regression would pass. |
| S02b-003 zero weight aborts `winset_2d` | P0 | no test | Now an end-user error in both languages (`edge_*_out.txt`, E29). No plot test passes a zero weight. |
| S02a-003 p >= 100 draws the Chebyshev square (Q2) | P1 | no test | `layer_ic` with Minkowski p = 100 returns 5 vertices with corner radius 1.414; p = 99 returns 65 vertices, max radius 1.404 (`w22.py`, `w22.R`). The plot tests use p = 3 only (`test_plots.R:305`, `test_plots.py:336`). |
| S02b-002 `yolk_2d` returns the centroid (Q14) | P0 | wrong-behaviour test | R: `layer_yolk updates payload`, `layer_yolk with custom fill and line colors works`; Python: `test_layer_yolk`, `test_layer_yolk_custom_colors`, `test_layer_yolk_explicit_colors_override_theme`. They assert a circle the caller types in. Known (Q14); also the composition tests (`test_plots.R:444`, `test_plots.py:504`, `test_palette.py:200`), the "different layer types get different colours" tests and the `bw` tests that use `"yolk"` as one of four layer types will need rewriting. Not reported again. |
| S05a-008 and S05c-002 default loss function differs | P1 | no test | `plot_utility_surface(0, 0, loss_config = make_loss_config("threshold"))`: R `min_u` -2.83, Python -1.83 (`thr.R`, `thr.py`). The plot tests use quadratic and linear only; `layer_ic` ignores the user's loss. |
| S05a-009 argument names and order differ | P1 | cannot catch | The plot and palette functions have the same names in both languages (R adds `fill_colour` spellings on purpose), and every test calls them with matching arguments. The functions that differ (`winset_2d`, `ic_polygon_2d`, `uncovered_set_boundary_2d`) are called with per-language signatures, so a rename cannot show up here. |
| S05c-003 `k` and `grid_resolution` order | P1 | cannot catch | Every call in these files passes `grid_resolution` (and `k`) by keyword: `test_plots.R:234, 437`, `test_plots.py:262, 497`, both compound helpers. A positional call would break in one language only. |
| S05a-004 R functions do not check lengths | P1 | no test | `layer_ic(sq = c(0.1))` gives five curves whose coordinates are all NA in R (`edge_r_out.txt`, E10). No test passes a wrong length. See S06c-002. |
| S05d-003 coordinate arrays reshaped without checking | P1 | no test | `plot_spatial_voting` with odd-length alternatives gives a raw NumPy error in Python and a silent truncation in R (E12). No test. |
| S02b-004 Voronoi cells dropped at a vertex | P1 | see slice 6d | Not in these files. |
| S03a-006 `winset_interval_1d` accepts NaN | P1 | see slice 6d | Not in these files. |
| Q13 tests (decided work, not a finding) | n/a | no test | The three tests Q13 requires for this slice do not exist: `layer_ic` and `layer_preferred_regions` without `dist_config` equal to the explicit Euclidean config; Manhattan utility-surface rings with exactly 4 corners; (stats panel: slice 6d). The first would pass today (local circle equals core polygon to 3.3e-16) and is a regression guard for the removal. |

**Count of earlier P0/P1 findings that no test in these files could catch:** 9 (S02b-001, S02b-003, S02a-003, S05a-008, S05c-002, S05a-009, S05c-003, S05a-004, S05d-003). 1 more is asserted by a test (S02b-002, known). 2 are deferred to slice 6d.

## Tests in one language only
Counts: R `test_plots.R` 53 tests, Python `test_plots.py` 64; R `test_palette.R` 20, Python `test_palette.py` 27; R and Python compound tests 3 each. "Pair" means the tests have the same job; the pairs whose assertions differ are in S06c-010.

| Test | R | Python | Note |
|---|---|---|---|
| `animate_competition_canvas` rejects a non-trace | `test_plots.R:125` | none | Python raises a raw `AttributeError` (S06c-002) |
| `animate_competition_canvas` invalid `trail` | none | `test_plots.py:172` | R validates it in code (`anim_err.R`), untested |
| `animate_competition_canvas` invalid `trail_length` | none | `test_plots.py:178` | same |
| `animate_competition_canvas` wrong `competitor_names` length | none | `test_plots.py:184` | same |
| `animate_competition_canvas` returns HTML string, includes core JS, embeds JSON, writes file | none (R returns a widget; payload test `test_plots.R:97`) | `test_plots.py:118-151` | language difference in the API; assertions differ (S06c-010) |
| layer stack keys after hull and winset | `test_plots.R:156` | none | repeats other tests |
| `layer_convex_hull` with a hand-built hull | `test_plots.R:190` | none | Python builds the hull from `convex_hull_2d` |
| `plot_spatial_voting` auto range set | none | `test_plots.py:84` | weak (S06c-012) |
| `layer_ic` with `color_by_voter` gives distinct colours | none (count only) | `test_plots.py:359` | stronger in Python |
| `render_spatial_voting_html` (two tests) | none | `test_plots.py:455, 470` | function exists in Python only (slice 6a) |
| `save_plot` with extension check | R: 3 tests | Python: 5 tests | R element id is `spatial_voting_canvas`, Python's `spatial-voting-canvas` |
| `plot_utility_surface` (returns payload, fields, peak, Manhattan) | `test_functions.R:254-305` (slice 6b file) | `test_plots.py:559-590` | same four checks; both tautology (S06c-007) |
| `save_utility_surface` | none | `test_plots.py:592` | R uses `htmlwidgets::saveWidget` untested |
| `scl_palette` alpha one | none | `test_palette.py:52` | weak (S06c-012) |
| `scl_palette` / `scl_theme_colors` re-exported from `plots` | none (not applicable) | `test_palette.py:121, 126` | Python module layout |
| `plot_spatial_voting` with theme `set2` | only inside `test_palette.R:147` | `test_palette.py:149` | |
| `layer_preferred_regions` `color_by_voter` with a palette | none | `test_palette.py:185` | |
| full composition with `bw` theme | none | `test_palette.py:192` | includes `layer_yolk` (Q14) |
| `layer_yolk` explicit colours override theme | none | `test_palette.py:164` | known, Q14 |
| `scl_theme_colors` returns a named list with `fill`, `line` | `test_palette.R:58` | tuple test `test_palette.py:73` | language difference |
| `layer_ic` `color_by_voter` uses palette / auto palette uses theme | `test_palette.R:139, 147` | `test_palette.py:173, 179` | pair; R and Python check count only |
| compound API: build then re-validate | `test_compound_api_interactive.R:19` | `test_compound_api_interactive.py:34` | pair with different strength and skip rule (S06c-008) |

Pairs I checked and found equivalent in input and expected value: the nine `plot_spatial_voting` tests, the seven winset tests, the five `layer_preferred_regions` tests, `layer_centroid` (2) and `layer_marginal_median` (2), the first eight `scl_palette` tests, and the `scl_theme_colors` tests for unknown theme, all themes, all layer types and distinct colours.

## Edge cases from the rubric
| Case | Tested in R | Tested in Python |
|---|---|---|
| Empty input (no voters, empty hull, empty uncovered set, empty winset) | hull, uncovered set, winset: yes; voters: no | same |
| One voter, one alternative, one level | no | no (S06c-001) |
| Ties and symmetric points | only by accident (fixture), see S06c-006 | same |
| Duplicate points | voter at the status quo, by accident only | same |
| Collinear points | marginal median fixture only | same |
| NaN or infinite | no | no |
| Wrong-length vectors, odd-length arrays | no | no (S06c-002) |
| Non-Euclidean metrics | Manhattan, Chebyshev, Minkowski 3 (count only) | same |
| p >= 100, equal non-unit weights, zero weights | no | no |
| Every theme | `plot_spatial_voting` for dark2, bw, and set2 (inside one `layer_ic` test); `scl_theme_colors` all five | dark2, bw, set2; `scl_theme_colors` all five; neither tests `okabe_ito` or `paired` as a plot theme |
| Every theme with every layer | no | `bw` composition only |

## Coverage
From `$SCR6/py_coverage.txt` and `r_uncovered_lines.csv`, for code in this slice that matters and is not reached by any test:
- Python `plots.py:161, 163` (`_assert_spatial_payload` type errors), `1608` (missing JS file), `1776, 1782` (`save_utility_surface` errors); `palette.py:213, 220, 227` (the `bw` overlay colours for centroid, marginal median, triangle stroke: `layer_centroid` and `layer_marginal_median` are never run with `theme = "bw"`).
- R `.assert_spatial_canvas` error branches (`spatial_voting_canvas.R:67-73`), `layer_ic` with `color_by_voter` and `fill_color` (`:244`), `save_plot` with `width` or `height` and the missing-package branch (`:594-602`), `.matrix_to_flat_xy` (dead), `.candidate_colors_1d` for more than 7 competitors (`palette.R:125`), `.centroid_overlay_color`, `.marginal_median_overlay_color`, `.overlay_triangle_stroke` (lines 178, 182, 186: covr shows zero hits, although `layer_centroid` tests call them; I read this as a covr limit for one-line function bodies, not as missing tests).

## Open questions
1. S06c-002: for invalid input to plot and palette functions, should both languages raise one end-user error, and should an unknown layer type in `scl_theme_colors` be an error (R today) or a default colour (Python today)? I did not choose.
2. S06c-005: what should `color_by_voter = TRUE` do in the `bw` theme: a grey ramp, or an error that says to pass `palette=`?
3. S06c-004 and S06c-010: do you want one shared data file (golden JSON) that the R and Python tests both read? This changes where test data lives, so it needs your decision before Stage 11.
4. S06c-013: should `scl_theme_colors("voters", "bw")` return the colour the voter dots use?

## Out-of-slice notes
- Stage 7: R and Python animation code also has the local Euclidean circle (`python/src/socialchoicelab/plots.py:610, 974`; Q13, slice 6d); S06c-001 probably also applies to `competitor_names`, `rounds` and `vote_shares` for one competitor or one round in the R competition canvas.
- Stage 7: `plot_spatial_voting(title = None)` writes the string `"None"` (`plots.py:274`); R `save_plot` reports an empty extension as `'.'`, Python as `''`.
- Stage 7: R `layer_ic` and `layer_preferred_regions` read `voter_names`, `name` and `line_width` and never use them (the R documentation says `name` and `line_width` are ignored; `voter_names` has no such note).
- Slice 6b: the four `plot_utility_surface` tests in `test_functions.R` are the R half of Python's; their findings are S06c-007.
