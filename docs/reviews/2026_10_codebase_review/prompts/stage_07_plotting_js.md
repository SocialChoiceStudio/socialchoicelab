# Stage 7 prompt: plotting bindings and JavaScript

**Model:** Sonnet, medium effort. **Agents:** 4, one per slice (7a, 7b, 7c, 7d), run in
parallel. Each agent is told which slice it owns; everything above "Slices" applies to all.

**Before launch (review session):** prepare `$SCR/stage7` outside the repository, from the
commit below (the package code is unchanged since `95f1860`):
- `src/`: a `git archive` copy of `include`, `r`, `python`, `src`, `CMakeLists.txt` and
  `docs/architecture`.
- `lib/`: the Release `libscs_api` built from that code.
- `rlib/`: the R package, installed from `src/r` against `lib/`.
- `quiet.c`, `quiet.dylib`: the quiet-crash helper (source below).
- `env.sh`: sets `SCR`, `SCR7`, `SCS_LIB_PATH`, `SCS_INCLUDE_PATH`, `PYTHONPATH`, `R_LIBS`,
  `PY`, `QUIET` and `NODE` to those copies.
- `pytest_baseline.txt`, `testthat_baseline.txt`: the existing tests run against the copies
  (307 Python tests passed; 253 R tests passed, none failed or skipped).
- `js_checks.txt`: `cmp` of the R and Python copies of the four JS files (all identical) and
  `node --check` on each (all parse).
- `payloads/static/py_out.json`, `r_out.json`: 124 static figures, utility surfaces and
  palettes built in both languages by Stage 6c (same key in both files; `build_py.py` and
  `build_r.R` made them). `payloads/competition/py/*.scsview`, `r/*.scsview`: 23 competition
  animations saved in both languages by Stage 6d (`scen/scenarios.json`, `run_py.py`,
  `run_r.R` made them). These are real inputs for the JavaScript.

Agents use these read-only.

Quiet-crash helper (`cc -dynamiclib -O1 -o quiet.dylib quiet.c`). Without it, a crashing R
or Python process makes macOS show a crash window on the owner's screen:

```c
#include <signal.h>
#include <unistd.h>
static void q(int s) { _exit(128 + s); }
void quiet_crashes(void) {
  int s[] = {SIGABRT, SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGTRAP};
  for (int i = 0; i < 6; i++) signal(s[i], q);
}
```

---

You are running Stage 7<slice> of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`), commit `246379b`. This
stage reviews the plotting code: the R and Python functions that build the data sent to the
browser (the "payload"), and the JavaScript that draws it. You review for wrong pictures,
crashes and broken pages first, then R and Python sending different data, then plotting code
that computes instead of drawing, then contracts and design.

The package code has not changed since Stage 5 (`95f1860`); only review documents have.
Line numbers in this prompt are at `246379b`.

## Read first, in this order

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: rules, severity, finding
   format, the **Owner decisions** section and the checklists. Follow it exactly.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`: the cross-cutting principle
   and every **answered** question (Q1 to Q14, Q18), including "For reviewers" and
   "Implies". **Q13 and Q14 are the main ones for this stage; read them in full.** Q15 to
   Q17 and Q19 to Q33 are unanswered: behaviour they cover is an open question, not a defect.
3. `docs/reviews/2026_10_codebase_review/stage_01_architecture_map.md`, sections 4.5, 5, 6
   and 10.
4. `docs/architecture/canvas_overlay_schema.md` and
   `docs/architecture/competition_canvas_widget.md`: the written contract between the
   payload builders and the JavaScript. `docs/development/visualization_design.md` for the
   design intent.
5. The **Summary**, **Contracts** and **Findings** sections of
   `stage_06c_static_plot_tests.md` and `stage_06d_competition_canvas_tests.md`. Stage 6
   compared the R and Python payloads field by field and found the differences listed
   under "Already known" below. You need the IDs so that you don't report them again.
6. `.cursor/rules/R-Python-Layer-Parity.mdc` and `.cursor/rules/End-User-Error-Messages.mdc`.

Then read **every line of your slice** in full.

## Already known (cite the ID; do not report again)

- **Q13 Implies list:** the local Euclidean circle in `layer_ic` and
  `layer_preferred_regions` (R and Python); the statistics-panel distances in
  `competition_canvas.js` (`stDist`, and the 1D panel); the marching-squares rings in
  `utility_surface_canvas.js`. Allowed in JS: coordinate transforms, clipping, zoom and pan,
  trails, KDE heatmaps from raw voter positions, winset area by the shoelace formula.
- **Q14 Implies list:** `layer_yolk` and every piece of Yolk drawing code, theme entry, test
  and doc it names are to be removed. Heart is withdrawn (Q1).
- **S06c-001:** R sends a one-element vector as a bare value, Python sends an array, and the
  browser code breaks in R. Stage 6 found the symptom. Stage 7 finds **the source**: every
  place in R where a vector that may have length 1 reaches the payload without `I()` or an
  equivalent, and every place in the JS that assumes an array (see slice leads).
- **S06c-002, S06c-005, S06c-011, S06c-013:** invalid input to the plot functions differs
  between R and Python; `color_by_voter` with theme `bw` fails; harmless payload
  differences; `scl_theme_colors("voters", "bw")`.
- **S06c-003, S06d-001, S06d-002, S06d-017:** the tests check no coordinate, and no test
  runs the JavaScript.
- **S06d-004, S06d-005, S06d-006:** the Q13 statistics panel, Voronoi cells with
  competitors at the same place (Q7, S02b-004), and empty winsets (Q5) seen through the
  canvas.
- **S06d-007, S06d-008, S06d-013, S06d-021:** saved files: Python writes `NaN`, which R
  cannot read; R saves the default size as `{}`; no version check and raw errors on bad
  files; R rounds to 15 digits.
- **S06d-009, S06d-010, S06d-011, S06d-012, S06d-018:** `voters` with a bad shape; a
  zero-round run gives different frames; the size limits; `winset_k` ignored in 1D;
  `overlays_static` is `null` in Python and absent in R.
- **S05a-001, S06b-003:** R reads a matrix column by column where Python reads row by row.
  **S05a-008, S05c-002:** the default loss differs between R and Python.
- **S05b-009, S03a-007:** `winset_interval_1d` on unchecked voter positions; Voronoi with
  extreme positions.

For these, report only what Stage 7 adds: the exact source line when Stage 6 saw only the
symptom, a further instance, or a reason the planned fix will not work as written.

## How to work

- **Wrong picture first.** For each drawing path, ask what the user would see that is false:
  a shape in the wrong place, the wrong voter's colour, a legend entry that names the wrong
  thing, a frame out of step with its round, a label under the wrong metric, an axis range
  that cuts data off, x and y swapped. A wrong picture that looks plausible is worse than a
  crash. P0 if reachable with ordinary input, P1 if it needs unusual input.
- **Computing instead of drawing (Q13).** List every place your slice computes a distance,
  curve, level set, area, centroid, median, hull, share, rank or other quantity instead of
  receiving it from the core. For each, say: on the Implies list (cite), allowed by Q13
  (say which allowance), or a new instance (finding, `Decision: Q13`). Include "fast path",
  "approximate", "heuristic" and Euclidean special cases.
- **R and Python must send the same payload** (P1 when they don't, unless listed above):
  same field names, nesting, types, array or bare value, `null` or absent, number of
  points, colours and defaults. The payload builders exist twice (R and Python) and partly
  a third time in the website. Name logic that has drifted, and logic that is copied and
  will drift.
- **The schema document against the code.** For every field in
  `canvas_overlay_schema.md` and `competition_canvas_widget.md`: is it sent by R, sent by
  Python, read by the JS? And the reverse: fields sent or read that the documents do not
  mention. Report mismatches; build the table in slices 7b and 7d.
- **Missing and odd values.** Fields that are missing, `null`, `NaN`, `Infinity`, empty
  arrays, a bare value where an array is expected, arrays of different lengths, zero
  voters, one voter, one competitor, one frame, zero rounds, a degenerate axis range
  (`xlim[0] == xlim[1]`), very large or very small coordinates, non-ASCII and very long
  names. Say what the user sees for each one that goes wrong.
- **Text placed in the page.** Follow every title, name and label from the user's argument
  to the page: `innerHTML`, HTML strings built by concatenation, JSON placed inside a
  `<script>` tag, file names. A name such as `</script><script>alert(1)</script>` or
  `<img src=x onerror=...>` that runs or breaks the page is a finding (P1 if it runs code
  in a saved file or in the website, which serves the same JS; P2 if it only breaks the
  page). Demonstrate by building the HTML text or by running the JS headless, never in a
  browser.
- **Size and speed.** What grows with voters x frames x samples: payload size, time to
  build, time per frame. Where are the limits (`ic_max_curves`, `winset_max` and others),
  are they enforced in both languages, and what happens just over them? Measure with
  timers when a claim depends on it; state the sizes you used.
- **Errors** follow the end-user rule (what failed, what was entered, how to fix it), and
  are the same in R and Python.
- **Dead code** and leftovers: unused functions, fields that are built and never read,
  options that do nothing, commented-out code, compatibility shims (the project is
  pre-open, so they are removal candidates).
- **Demonstrate when you can.** Run `. $SCR/stage7/env.sh` first, where
  `SCR=/private/tmp/claude-501/s/887883316537/scratchpad`, then use `$PY` for Python,
  `Rscript` for R and `$NODE` for JavaScript. Check once that R and Python load from
  `$SCR/stage7`. Put your scripts and output in `$SCR/stage7<slice>/`. A demonstrated
  finding is `confirmed`; include the script path and the relevant output.
- **Running JavaScript without a browser.** The widgets need `document`, a canvas and
  `HTMLWidgets`. In `node`, load the file with `vm` or `require` after defining small
  stand-ins: a `document` whose `createElement` returns objects with the properties the
  code touches, and a canvas 2D context made with a `Proxy` that records every call.
  `plots.py:399` (`_htmlwidgets_stub_script`) shows the `HTMLWidgets` stand-in the Python
  pages use. Then call the widget's `renderValue` or `setData` with a payload from
  `$SCR/stage7/payloads/` and read the recorded drawing calls. Do not install packages and
  do not use the network. If a part cannot be run this way (for example the Three.js
  scene), review it by reading and say so.

## Hard constraints

- Do not modify any repository file except your output file. Do not commit. Do not use or
  rebuild the repository's `build/`, and do not change the shared `$SCR/stage7` copies.
- Do not run `scripts/check-all.sh`, `lint.sh format` or `check-bindings.sh` (they write
  to the repository). Install the R package only into your own scratch folder, and only if
  you need a changed copy.
- **No crash windows.** Every R or Python process that might crash must install the quiet
  handler before calling the library, and runs in its own process:
  - R, after `library(socialchoicelab)`:
    `dyn.load(Sys.getenv("QUIET")); invisible(.C("quiet_crashes"))`
  - Python, after `import socialchoicelab`:
    `import os, ctypes; ctypes.CDLL(os.environ["QUIET"]).quiet_crashes()`

  A crash then shows as exit code 128 + signal (134, 138 or 139). Do not repeat crashes
  that earlier stages already demonstrated.
- **Never open a browser, a viewer or a plot window.** In R, never print a widget object
  (printing opens the viewer): assign it and read `widget$x`, or serialise it with
  `jsonlite`. Do not call `browseURL`, `htmlwidgets::saveWidget(..., selfcontained)` with a
  viewer, `webbrowser.open`, or `open` on an HTML file. Write HTML to a file and read it as
  text.
- Never read or print `.env` or `.github_token`.
- Do not read `old_codebases/` or `agent_conversations/`.
- Do not start sub-agents.
- Vendored Three.js (`three.min.js`, `r/inst/htmlwidgets/lib/three/`) is not reviewed.
- The tests are Stage 6, `service.py` and the Shiny app are Stage 8, and the website is
  Stage 8. Note anything you notice there in one line under "Out-of-slice notes".
- If your slice turns out too large to read in full, stop and say which parts you did not
  read rather than skimming.

## Output

Write your output file in `docs/reviews/2026_10_codebase_review/`, using the structure in
the rubric, plus after Findings:

```
## Computed in the plotting layer (Q13)
| Where | What is computed | Status: Implies list / allowed (which allowance) / new (finding ID) |

## R/Python payload differences            (slices 7a and 7b)
| Field or behaviour | R | Python | Finding ID, known ID, or why it is not a defect |

## Schema against code                      (slices 7b and 7d)
| Field | In the schema document | Sent by R | Sent by Python | Read by JS | Note |

## Tool leads checked
One line per lead listed for your slice: lead → finding ID / already known (ID) / not a
defect (why).
```

Do not use em dashes in the report. When done, reply with: your Summary section, the list of
finding IDs with severity and title, and any open questions for the owner.

---

## Slices

Line counts are at `246379b`. The `plots.py` ranges were checked against the function
boundaries at this commit and match Stage 1 §9, except that the static range ends at 1599
and the utility-surface range starts at 1600.

### 7a: static plot bindings → `stage_07a_static_plot_bindings.md`

**Files (about 1,950 lines):** `r/R/spatial_voting_canvas.R` (620), `r/R/palette.R` (264),
`python/src/socialchoicelab/palette.py` (333), and `python/src/socialchoicelab/plots.py`
lines 1 to 288 (imports, helpers, theme colours, `plot_spatial_voting`), 399 to 512 (the
HTML page builders `_htmlwidgets_stub_script`, `_html_from_payload`,
`_html_from_spatial_payload`) and 1268 to 1599 (`layer_ic` to `save_plot`). Also
`r/inst/htmlwidgets/spatial_voting_canvas.yaml`.

**Leads:**
- **One-element vectors at the source (S06c-001).** List every payload field in
  `spatial_voting_canvas.R` and say whether a length-1 value is protected (`I()`, a list,
  `auto_unbox = FALSE`) or becomes a bare value. Find where the JSON conversion is
  configured (`htmlwidgets::createWidget`, `jsonlite` options, `TOJSON_ARGS`). Say whether
  one setting fixes all fields or each needs its own fix, and what else that setting would
  change.
- **Computing instead of drawing:** beyond the listed circles, check `layer_centroid`,
  `layer_marginal_median`, `layer_convex_hull`, `layer_uncovered_set`, the automatic axis
  range (`_padded_range`, `_range_with_origin`), any sorting or closing of polygons, and
  any resampling of a boundary.
- **Matrix and vector layout:** flat `[x0, y0, x1, y1, ...]` input against matrix input in
  each `layer_*` function, in both languages; R's column order (S05a-001) reaching a plot;
  odd-length input; NaN voters.
- **`layer_winset`:** holes and several pieces (ring order and winding, as the schema
  document describes them); an empty winset (Q5); a `Winset` object passed in against one
  computed from `voters`; the object's lifetime.
- **Colours:** every theme and palette entry identical in both languages (Stage 6c compared
  values; you check the logic: wrap-around when there are more voters than palette
  colours, alpha handling, `rgba` parsing, invalid names, `color_by_voter`).
- **HTML page builders (Python):** how the payload is placed in the page
  (`json.dumps` inside `<script>`), what a title or name containing `</script>`, `<!--`,
  U+2028 or a quote does, how the JS files are inlined, file encoding, and what
  `allow_nan` does with NaN. `_html_from_payload` builds the competition page; it is in
  your slice, slice 7b uses it.
- **`save_plot` in R against Python:** file types accepted, self-contained or not, what is
  written beside the file, the return value, errors on a bad path.
- Functions that change `fig` in place against functions that return a copy (does calling a
  layer twice, or reusing a base figure, give the same result in R and Python?).
- `width`, `height`, `_width`, `_height`: defaults and where they are read.

**Owner decisions:** Q5, Q6, Q13, Q14, Q18.

### 7b: competition and utility-surface bindings → `stage_07b_competition_surface_bindings.md`

**Files (about 2,000 lines):** `r/R/competition_canvas.R` (863), `r/R/functions.R` lines 381
to 497 (`plot_utility_surface` with its documentation), and
`python/src/socialchoicelab/plots.py` lines 289 to 398 (`_serialise_overlays_static`,
`_flat_path_to_ring`, `_build_overlays_frames`), 513 to 1267 (`_save_scsview`,
`_animate_competition_canvas_1d`, `animate_competition_canvas`, `load_competition_canvas`)
and 1600 to 1790 (`_html_from_utility_surface_payload`, `plot_utility_surface`,
`save_utility_surface`). Also `r/inst/htmlwidgets/competition_canvas.yaml` and
`utility_surface_canvas.yaml`. Read `plots.py` 399 to 463 (`_html_from_payload`, slice 7a)
as context.

**Leads:**
- **Frames and rounds.** How many frames a trace with `n` rounds gives, which positions,
  vote shares and seats go with which frame, and where the final state goes. An off-by-one
  here is a wrong picture on every animation. Check 0, 1 and 2 rounds (S06d-010 is known
  for 0), a run that stops early, and R's 1-based loops against Python's 0-based ones.
- **Overlays per frame** (`_build_overlays_frames` / `.build_overlays_frames`):
  indifference curves, winsets, Voronoi cells. Which seat or competitor each is computed
  for, under which metric (the trace's `dist_config` or an override), what happens at the
  limits `ic_max_curves` and `winset_max`, and whether a failure in one frame is reported
  or silently dropped (look for bare `except`, `tryCatch` that returns `NULL`, and
  `plots.py:520`).
- **The 1D path** (`_animate_competition_canvas_1d` and its R twin): the same questions,
  plus `winset_k` (S06d-012), NaN intervals (S06d-007 at its source: where NaN enters the
  payload and what each language writes), and unchecked voter positions (S05b-009).
- **One-element vectors (S06c-001) in the competition and surface payloads:** one
  competitor, one voter, one frame, one seat, one level. List every field in
  `competition_canvas.R` and `plot_utility_surface` that can have length 1 and say whether
  it is protected.
- **Save and load** (`_save_scsview`, `save_competition_canvas`, `load_competition_canvas`):
  the source of S06d-007 and S06d-008; the envelope fields and version; what a file from
  the other language or an older version does; `allow_nan`; numbers rounded on save;
  overwriting an existing file; text encoding of names.
- **Computing instead of drawing:** beyond the listed statistics, check vote-share and seat
  arithmetic, any ranking or "leader" decision, any centroid or median of voters, the axis
  range and bounds (Q10: the engine's bounds against the range the plot shows), trail or
  path construction, and the utility-surface grid (`plot_utility_surface` evaluates the
  surface through the C API on an N x N grid: check the grid orientation, which index is x
  and which is y in R (column order) and Python (row order), the level values, and the
  default loss, S05a-008).
- **Duplicated logic:** name each block that exists in both `competition_canvas.R` and
  `plots.py` and say whether the two have drifted. Stage 8 will compare the website's third
  copy (`simulation.py:_build_canvas_payload`); do not read it.
- **Schema against code:** build the table for the fields R and Python send (slice 7d fills
  in the JS side).
- `r/R/competition_canvas.R:306` is the only `.Call` without `PACKAGE =` (Stage 5b).
- Names: `_names_from_strategies`, `_annotate_names_with_strategies` and their R twins
  (identical output for every strategy kind, duplicates, empty names).
- Size and speed: build time and payload size for a run with many voters, frames and
  overlays; where the time goes.

**Owner decisions:** Q5, Q6, Q7, Q8, Q10, Q13, Q18.

### 7c: static JavaScript → `stage_07c_static_js.md`

**Files (about 2,150 lines):** `r/inst/htmlwidgets/scs_canvas_core.js` (147),
`spatial_voting_canvas.js` (1,371), `utility_surface_canvas.js` (613), and the three
`.yaml` files in `r/inst/htmlwidgets/`. The Python copies in
`python/src/socialchoicelab/` are byte-identical (`$SCR/stage7/js_checks.txt`); review the
R copy only. `competition_canvas.js` is slice 7d, but read how it uses
`scs_canvas_core.js` when judging the shared helpers.

**Leads:**
- **Arrays assumed (S06c-001, browser side):** every place the code indexes, loops over or
  calls `.length`, `.map` or `.forEach` on a payload field. Say which fail when the field
  is a bare number or string, and whether one normalising step at `setData` or
  `renderValue` would cover all of them.
- **Computing instead of drawing (Q13):** beyond the marching-squares rings
  (`utility_surface_canvas.js`), check hover and hit-testing (`pointInPolygon`, nearest
  point: which distance?), any area, centroid, distance or label computed in the browser,
  tick and grid computation, and anything that depends on the metric. Hit-testing in pixel
  space is drawing; a distance shown to the user as a number is not.
- **Yolk code (Q14):** confirm the listed line ranges still match and report any Yolk code
  the list missed.
- **Missing and odd values:** run the list in "How to work" against `setData` and `draw`
  with payloads from `$SCR/stage7/payloads/static/` changed by hand: no voters, one voter,
  no alternatives, no status quo, an empty layer list, a layer of unknown type, a polygon
  with fewer than three points, NaN coordinates, `xlim[0] == xlim[1]`.
- **Polygons with holes and several pieces** (winset layers): how rings are drawn (fill
  rule, winding), and whether the schema document's description matches.
- **Text in the page:** every `innerHTML` and HTML string; titles, voter names, alternative
  names, layer names, axis labels, tooltips, legend entries; text drawn on the canvas is
  safe, text placed in the DOM is not unless escaped.
- **Layout and interaction:** resize, device pixel ratio, zoom and pan limits, legend
  toggles and their state after `setData` is called again, event listeners added on every
  render and never removed, timers or animation frames left running, more than one widget
  on a page (shared globals in `scs_canvas_core.js`).
- **Utility surface:** grid orientation (which index is x, which is y) against what slice
  7b sends, the vertical scale, colour scale and legend against the values, level values
  and ring heights, behaviour with `n_levels` of 0 or 1 and a flat surface, WebGL not
  available, and disposal of Three.js objects on re-render.
- **Colour helpers** (`parseRGBA`, `rgba`): hex colours, named colours, `rgb(...)`, bad
  input.
- **`.yaml` files:** dependencies named exist at the stated paths and versions; the script
  order matches what the Python page builders inline.
- Dead code, unused functions and variables, unreachable branches, duplicated helpers
  between the two widgets that belong in `scs_canvas_core.js`.

**Owner decisions:** Q5, Q13, Q14.

### 7d: competition JavaScript → `stage_07d_competition_js.md`

**Files (about 2,470 lines, plus 315 lines of contract):**
`r/inst/htmlwidgets/competition_canvas.js` (2,473), with
`docs/architecture/canvas_overlay_schema.md` (246) and
`docs/architecture/competition_canvas_widget.md` (69) as the contract. Read
`scs_canvas_core.js` (147, slice 7c) for the helpers it uses. The Python copy is
byte-identical; review the R copy only.

**Leads:**
- **Schema against code:** for every field in the two contract documents, whether the JS
  reads it, under what name, and what it does when the field is missing; and every payload
  field the JS reads that the documents do not mention. Slice 7b does the same for the
  sending side.
- **Frames:** which frame index is shown for which round, the playback loop, the slider,
  the first and last frame, speed changes, pause and resume, one frame only, zero rounds
  (S06d-010), and trails (which past frames a trail covers and whether it restarts
  correctly after a seek).
- **Computing instead of drawing (Q13):** beyond `stDist` and the 1D panel, check every
  number shown to the user (vote shares, seats, ranks, "leader", winset area, counts,
  centroid or median markers, distances in tooltips), the KDE heatmap (allowed, but check
  its bandwidth and whether it claims to be anything the core defines), and whether the
  area by the shoelace formula handles holes and several pieces.
- **Overlays:** `getCompetitionOverlayEntries`, `_drawOverlaysStatic` and the per-frame
  overlays: `overlays_static` being `null`, absent or empty (S06d-018), an overlay type the
  code does not know, an overlay with no points, per-frame arrays shorter than the number
  of frames, toggles that show a layer the payload does not have.
- **Arrays assumed (S06c-001, browser side):** one competitor, one voter, one frame, one
  seat: every field that may arrive as a bare value from R, and what breaks.
- **Missing and odd values:** run the list in "How to work" against `setData` and `draw`
  with files from `$SCR/stage7/payloads/competition/` (the `.scsview` files hold the
  payload under `payload`), changed by hand. Include `NaN` written as `null`, 1D against
  2D, and a file saved by R against the same run saved by Python.
- **Text in the page:** every `innerHTML` and HTML string: competitor names, strategy
  names, titles, dimension names, the statistics panel, legends, tooltips. The website
  serves this same file to visitors, so a name that runs script is P1.
- **1D mode:** axis, stacking of voters, interval drawing, the statistics panel (listed
  under Q13), and anything that is 2D code reached with 1D data.
- **Layout, interaction and lifetime:** resize, device pixel ratio, zoom and pan, keyboard
  handlers bound to `document` (several widgets on a page, widget removed), timers and
  `requestAnimationFrame` loops that are never cancelled, listeners added on each
  `setData`.
- **Size and speed:** work done per animation frame that could be done once (heatmap,
  parsing colours, building paths), and behaviour with 10,000 voters or 1,000 frames
  (estimate from the code and from headless timing; say which).
- Dead code: functions never called, options read but never sent, branches for fields no
  builder sends, leftovers from removed features.

**Owner decisions:** Q5, Q7, Q8, Q10, Q13.
