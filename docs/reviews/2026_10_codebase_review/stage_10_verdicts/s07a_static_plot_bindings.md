# Stage 10 check of stage_07a_static_plot_bindings.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 5

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S07a-001 | P1 | CONFIRMED | P1 | One voter or one alternative serialises as a bare value in R; the JavaScript loop never runs. |
| S07a-002 | P1 | CONFIRMED | P1 | Python layer functions return the same dict they were given; two variants share all layers. |
| S07a-003 | P1 | CONFIRMED | P1 | R reads an n x 2 matrix column by column (wrong voters); Python reads rows. |
| S07a-004 | P1 | PARTLY | P1 | A closing script tag in a title, name or label injects a script in Python pages; R is safe. The website claim is not supported. |
| S07a-005 | P1 | CONFIRMED | P1 | NaN voter: Python gives NaN axis limits; R draws it at x = 0. |

Work files: $S10/work/s07a_static_plot_bindings/ (r1.R, r2.R, p2.py, chk.js, page_*.html).

### S07a-001 [P1] Four R payload fields are plain vectors
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/spatial_voting_canvas.R:167-172; JavaScript loops at r/inst/htmlwidgets/spatial_voting_canvas.js:526 and :1225
- **How I tried to refute it:**
  - Looked for a JavaScript step that wraps a bare number in an array (isArray or concat): none in the file, and setData does not normalise.
  - Checked that `c(0.3, 0.4)` really means one voter: `.flat_to_xy` takes pairs, so yes.
  - Serialised with htmlwidgets:::toJSON2, the function the widget uses.
- **Independent check:** `Rscript r1.R`. Output: `"voters_x":0.3,`, `"voter_names":"V1",`, `"alternative_names":"Alt ",` (zero alternatives), and `"alternative_names":"Alt 1",` with one alternative. A bare number has no `.length`, so `vi < vx.length` is false and the voter is not drawn (by reading the JavaScript).
- **Differences from the report:** none
- **Duplicates and related:** S06c-001 (the symptom)
- **Note for the fix plan:** Wrap the fields in I() or normalise in setData.

### S07a-002 [P1] Python layer functions change the figure they are given
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py, every layer_* function (layer_ic, layer_centroid and others)
- **How I tried to refute it:**
  - Called layer_ic and layer_centroid on one base figure and compared identity.
  - Checked the layers on each result.
  - Looked for a copy step: none.
- **Independent check:** `$PY p2.py`. Output: `True True ['centroid', 'centroid_stroke', 'ic_curves'] ['centroid', 'centroid_stroke', 'ic_curves']`. Both results are the base dict and both carry all layers. The R side (value semantics) was not run by me; it follows from R copy-on-modify.
- **Differences from the report:** none
- **Duplicates and related:** none found
- **Note for the fix plan:** Copy the payload and its layers dict at the start of each layer function.

### S07a-003 [P1] A voter matrix is read column by column in R, row by row in Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/spatial_voting_canvas.R:10-17 (`.flat_to_xy`); python/src/socialchoicelab/plots.py (`np.asarray(v).ravel()`)
- **How I tried to refute it:**
  - The R documentation says "flat numeric vector", so the matrix input is outside the documented input. This lowers reach but nothing rejects it, and no error is raised.
  - Ran the same data in both languages.
- **Independent check:** R `matrix(c(0,1,2,3,4,5),3,2)` gives voters_x 0 2 4, voters_y 1 3 5 (r1.R). Python with the matrix [[0,3],[1,4],[2,5]] gives x 0,1,2 and y 3,4,5 (p2.py). The intended voters are (0,3), (1,4), (2,5), so R is wrong.
- **Differences from the report:** none
- **Duplicates and related:** S05a-001, S06b-003 (per report)
- **Note for the fix plan:** Reject inputs with dim() in R, or read by rows in both.

### S07a-004 [P1] Python page builders do not escape user text
- **Verdict:** PARTLY
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py:424-434, 456, 473-483, 505
- **How I tried to refute it:**
  - Built pages with a closing script tag in title, voter_names and dim_names, and parsed them with parse5 (HTML5 rules). Each gives 5 script elements, the last being `window.PWNED=1`. A normal page gives 4.
  - A title with a closing title tag followed by a script also gives 5 scripts, the injected one first.
  - Looked for use in the website: `grep` for render_spatial_voting_html, save_plot and _html_from in the website source (outside tests) found nothing. So the report's claim that "the website serves such pages to visitors" is not supported at 03d9c52.
- **Independent check:** `$NODE chk.js page_title.html page_voter_names.html page_dim_names.html page_title2.html page_ok.html`. Output: 5, 5, 5, 5, and 4 for the normal page.
- **Differences from the report:** The website claim is not supported. Reach is a script run on the user's own machine with their own data. P1 stays because the contract break is R versus Python (R escapes, Python does not).
- **Duplicates and related:** S07a-006 (comment-open sequence, same builders)
- **Note for the fix plan:** Escape `<` as \u003c after json.dumps and html.escape the title.

### S07a-005 [P1] NaN voter gives different pictures in R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py:91-99; r/R/spatial_voting_canvas.R:24-28
- **How I tried to refute it:**
  - Ran both languages on voters (0,0), (NaN,1), (1,1).
  - Serialised the R payload.
  - Read xToPx2d: `(x - viewXMin)` with x null becomes a number, so the voter lands at x = 0.
- **Independent check:** Python: `[nan, nan] [0.0, nan, 1.0]`. R: xlim `-0.5 1.5`, JSON `"voters_x":[0,null,1]`. I did not re-run the JavaScript harness; I accept the report's run for the rendering and checked the arithmetic by reading.
- **Differences from the report:** none
- **Duplicates and related:** S06c-002
- **Note for the fix plan:** Reject non-finite values in both languages.
