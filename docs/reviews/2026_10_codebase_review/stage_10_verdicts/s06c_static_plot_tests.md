# Stage 10 check of stage_06c_static_plot_tests.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 3

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S06c-001 | P1 | CONFIRMED | P1 | R writes one-element vectors as bare numbers; the JS then draws no voter and throws on one contour level |
| S06c-002 | P1 | CONFIRMED | P1 | R and Python disagree on bad input as listed; sampled rows reproduced |
| S06c-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Tests do not check coordinates or colours; a 1.5x circle radius passes all 64 Python tests. It is a test gap, not a code bug |

### S06c-001 [P1] R sends one-element vectors as bare values
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/spatial_voting_canvas.R:167-172 (payload list, no array marking); r/R/functions.R:485 (`level_values`); r/inst/htmlwidgets/spatial_voting_canvas.js:522-526 and 1222-1228; r/inst/htmlwidgets/utility_surface_canvas.js:153. Same lines as the report.
- **How I tried to refute it:**
  - Looked for a JS step that wraps scalars into arrays: `renderValue` passes `x` straight to `setData`; none found.
  - Checked the real serialisation with `htmltools::renderTags`, not only `toJSON`: it writes the scalar.
  - Checked that a one-voter figure is reachable from the public function `plot_spatial_voting(c(0.3, 0.4))`: yes.
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s06c_static_plot_tests/a.R` and `b.js`. Output: `"voters_x":0.3,`, `"level_values":-9.00258546394714,`, `"alternative_names":"Alt 1",`. Node: `d.level_values.forEach is not a function` and `loop iterations 0` for a numeric `vx`.
- **Differences from the report:** none. The browser drawing was not run, but the loop with `vx.length` undefined runs zero times, which is certain from the JavaScript.
- **Duplicates and related:** S07a-001 (source), S07c-002 (browser side).
- **Note for the fix plan:** wrap the five fields as arrays in R, with a one-voter and one-level JSON test.

### S06c-002 [P1] Invalid input gives different results in R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/palette.R:145; python/src/socialchoicelab/palette.py:167-184; plots.py:274; spatial_voting_canvas.R:135-200.
- **How I tried to refute it:**
  - Re-ran four table rows in both languages: unknown layer type in `scl_theme_colors` (R error `subscript out of bounds`; Python returns a colour), `scl_palette("dark2", -1)` (R error; Python `[]`), `title = None` (Python string `'None'`; R NA, written as null), empty voters (R widget with empty xlim; Python `TypeError`).
  - Looked for a documented contract that lists these as allowed differences: none seen in the report's contracts section.
- **Independent check:** `work/s06c_static_plot_tests/c.R`, `c.py`, `d.py`. Output lines as above. The `sq` of length 1 and odd-length alternatives rows were not re-run.
- **Differences from the report:** none found for the rows run. Impact is low (bad input only); P1 follows the report's Stage 6 rule that an unlisted R/Python difference is P1.
- **Duplicates and related:** S05a-004, S05d-003, S05c-006 (same family, per the report).
- **Note for the fix plan:** one shared bad-input table test and one message format in both languages.

### S06c-003 [P1] No test checks a polygon coordinate or a colour value
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** python/tests/test_plots.py, r/tests/testthat/test_plots.R, test_palette files; code at python/src/socialchoicelab/plots.py:1307-1309 (local circle).
- **How I tried to refute it:**
  - Made the break "IC circle radius times 1.5" in a copy of the Python package (this also changed the preferred-region circle at line 1368) and ran the unchanged `tests/test_plots.py`: 64 passed. That matches mutations PM01 and PM02.
  - Looked for a test that asserts the radius or a vertex: none caught it.
  - Severity: the finding is a missing test, with no wrong result in the code. The rubric puts an "untested branch" at P2.
- **Independent check:** `work/s06c_static_plot_tests/pycopy` (changed copy), command `PYTHONPATH=$PWD $PY -m pytest tests/test_plots.py -q`, output `64 passed`. I did not re-run the other 22 breaks or the R side, so the "23 of 24" count rests on the report.
- **Differences from the report:** severity only. The report's P1 reason is the cost of Q13 refactor risk; that makes it important for the Stage 11 test plan but it is not a defect in the shipped code.
- **Duplicates and related:** S06c-004, S06c-007.
- **Note for the fix plan:** add coordinate and golden-colour tests before the Q13 change.
