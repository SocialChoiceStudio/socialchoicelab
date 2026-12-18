# Stage 10 check of stage_07c_static_js.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 2

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S07c-001 | P1 | CONFIRMED | P1 | project() uses w,h copied once at line 569; resize() (604) never updates them, so labels stay at the old size. |
| S07c-002 | P1 | CONFIRMED | P1 | R sends one voter or one alternative as a bare value; the widget loops on .length and draws nothing or one letter. |

### S07c-001 [P1] Surface widget: after a resize, all text labels are placed using the old width and height
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/inst/htmlwidgets/utility_surface_canvas.js:569 (`var w = width, h = height;`), 571-577 (`project`), 603-609 (`resize`). Same lines as the report.
- **How I tried to refute it:** 
  - Looked for any place that updates the inner w and h after creation. `resize` sets only `width`, `height`, camera aspect and renderer size. The `w`,`h` in `resize` are its own parameters. No other assignment exists (grep of `width`).
  - Checked that `project` is the only source of label positions (axis, tick and contour labels all call it in `animate`). It is.
  - Checked that the scene is built from `width` and `height` at line 399 and 404, so the copy is only stale for the labels.
- **Independent check:** by reading, lines 569-577 and 603-609 quoted above. The scale error is exact: a label at NDC x projects to ndc*0.5+0.5 times the old width, while the canvas is the new width. I did not run a node harness; the reviewer's run (t7_resize.js) agrees with the logic. Whether a given viewer calls resize is still not shown here (the htmlwidgets framework does call it on pane or window resize).
- **Differences from the report:** none
- **Duplicates and related:** none found
- **Note for the fix plan:** make `project` read `width` and `height` at call time.

### S07c-002 [P1] Five payload fields are treated as arrays
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** spatial_voting_canvas.js:348-350, 363, 522-526, 710, 990, 1067, 1222-1225; utility_surface_canvas.js:153 (`d.level_values.forEach`). Same as the report.
- **How I tried to refute it:** 
  - Asked whether R really sends bare values. I built the widget in R and serialised `w$x` with auto_unbox: `plot_spatial_voting(c(0.3,0.4), c(1,2), sq=..., show_labels=TRUE)` gives `{"voters_x":0.3,"voters_y":0.4,"voter_names":"V1","alternative_names":"Alt 1"}`. So the bare value does reach the browser.
  - Asked whether the widget normalises it. `var vx = d.voters_x || []` keeps the number; `vx.length` is undefined, so the loops run zero times and `hasVoters` is undefined (lines 710, 990). A string name indexes to its first letter.
  - Surface: `plot_utility_surface(0,0, n_levels=1)` sends `"level_values":-9.0026` (bare). Line 153 then calls `.forEach` on a number and throws. The default `n_levels` is 5 and sends an array, so the surface failure needs `n_levels = 1`; the report's example (a one-level surface) says the same.
- **Independent check:** $S10/work/s07c_static_js/a.R and b.R, run with Rscript; outputs quoted above. The JavaScript failure is by reading the lines named, not by a node run.
- **Differences from the report:** none that matter. The surface case only appears when n_levels is 1, and one-voter or one-alternative figures are less common than normal ones, but both are ordinary inputs and the result is a wrong picture, so P1 fits.
- **Duplicates and related:** S06c-001 is the cause (R sends bare values); S07c-002 is its browser-side effect. S07c-008 covers what the user sees when the surface throws.
- **Note for the fix plan:** fix at the R source (S06c-001) and keep a `[].concat` guard in the widgets.
