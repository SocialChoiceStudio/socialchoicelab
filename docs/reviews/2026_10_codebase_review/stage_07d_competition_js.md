# Stage 07d: competition JavaScript
Model / effort: Sonnet 5.5 / medium   Commit: 246379b (package code unchanged since 95f1860)   Files reviewed: `r/inst/htmlwidgets/competition_canvas.js` (2,473 lines, read in full), `scs_canvas_core.js` (147, read in full), `docs/architecture/canvas_overlay_schema.md` (246), `docs/architecture/competition_canvas_widget.md` (69), `r/inst/htmlwidgets/competition_canvas.yaml`. Total about 2,990 lines.
Not read: the Python copy of the JS (byte-identical per `js_checks.txt`), the website's payload builder (Stage 8), the HTML page builders (slice 7a).

Scratch folder: `/private/tmp/claude-501/s/887883316537/scratchpad/stage7d/` (called `$S` below). Nothing was opened in a browser. The JS was run headless in node (`$S/harness.js`): it loads `scs_canvas_core.js` and `competition_canvas.js` into a `vm` context with a stand-in `document`, a recording canvas context (a `Proxy`), a manual `requestAnimationFrame` queue and an `HTMLWidgets` stand-in. The only instrumentation is one string replacement made in memory on a copy of the source, which exposes the widget object as `globalThis.__W`; no repository file was changed. Payloads were the 23 saved Python files from Stage 6d plus 8 scenarios I added (`$S/scen/scenarios.json`): one voter and one competitor in 2D and 1D, zero rounds in 2D and 1D, one frame, a dominant competitor under Hare seats, and a degenerate run. R payloads were taken in the exact form the browser receives them: `htmlwidgets:::toJSON2(widget$x)` (`$S/run_r.R`), not from the `.scsview` file, because the file path differs from the widget path (S06d-008).

## Summary
- **Counts:** 0 P0, 3 P1, 8 P2, 4 P3 (15 findings). The JS never throws on a payload that a builder produces, with these exceptions: R with zero rounds (S06d-010, now seen from the browser side in S07d-003).
- **Most important (S07d-001):** the "Win Set / Area" number in the statistics panel adds the winset areas of all seat holders. Where seat holders' winsets overlap (always, in the multi-seat runs I tried) the number is 1.1 to 2.1 times the area that is actually shaded. Measured on 8 multi-seat animations (46 frames) against a 200,000-point Monte Carlo union.
- **R and Python show different text for an empty 1D winset (S07d-002):** R's JSON carries `null`, Python's carries `NaN`. The JS tests `isNaN(lo)`, and `isNaN(null)` is false, so R shows "Length 0.0000" and Python shows "Length empty". The empty winset is common in 1D (a competitor at the median).
- **The "Seats: N" legend line is not the number of seats (S07d-004):** it is the number of competitors that hold a seat in frame 0. With 3 Hare seats all won by one competitor it says "Seats: 1".
- **No script injection in this file.** Every name, title and axis label is drawn with `fillText` or placed with `createTextNode`; the only `innerHTML` write is `overlayRow.innerHTML = ""` (line 730). A competitor name, title, dimension name and overlay key set to `</script><script>alert(1)</script><img src=x onerror=alert(2)>` produced no DOM markup (`$S/out_xss.txt`). The website serves this same file, so that result holds there too. How the payload is placed in a page is slice 7a.
- **One-element vectors (S06c-001):** the competition canvas is protected at the source in R. Every array field in both payload builders goes through `as.list()`, and I checked one voter, one competitor and one frame through `toJSON2` in 2D and 1D: all arrays stay arrays and R and Python agree (`$S/keys2.js`). The JS itself does no normalising, so any future bare value would break it (S07d-011).

## Contracts this layer provides
- **Frame contract:** the number of frames is `rounds.length`. `positions`, `vote_shares`, `seat_holder_indices` and (2D) `overlays_frames` are indexed by the same frame index; slider value, `currentFrame`, and the label `rounds[i] / rounds[last]` all use it. The JS does not check that these arrays are as long as `rounds`.
- **Drawing is stateless per frame.** Trails, ghosts, arrows and overlays are recomputed from `positions[...]` for the current frame, so seeking (slider, keys) gives the same picture as playing to that frame.
- **What the JS computes (Q13):** the statistics panel (distances to the centroid and median, winset area, winset length), the KDE heatmap, arrows from consecutive positions, zoom and pan. No distance, curve, level set, cell or winset is computed other than the stats panel distances. See the Q13 table.
- **Input assumptions:** required fields are `rounds`, `positions`, `competitor_colors`, `dim_names` (2D), `xlim` (and `ylim` in 2D). Optional: everything else. `n_dims === 1` selects the 1D path, which reads three older top-level keys (`indifference_curves`, `ic_competitor_indices`, `winset_intervals_1d`); the 2D path reads `overlays_frames`.
- **Text safety:** user-controlled strings are never parsed as HTML in this file.
- **Lifetime:** one widget object per element; it adds two `document` listeners that are never removed and a `requestAnimationFrame` loop that stops only at the last frame, on a Pause click, or on an exception.

## Findings

### S07d-001 [P1, confirmed] "Win Set / Area" adds the areas of all seat holders, so overlapping winsets are counted several times
- **Where:** `r/inst/htmlwidgets/competition_canvas.js:2416-2443` (the loop over `wsFrameStat` entries adds every entry's polygons into one `totalArea`; label at 2442-2443)
- **What:** the panel shows one number labelled "Win Set, Area". The code sums the shoelace areas of the winsets of every seat holder in the frame. The winsets of different seat holders overlap (each is the set of points that beat one seat holder's position, and they share most of the middle of the voter cloud). The label does not say "sum over seat holders".
- **Failure scenario:** run a 2D animation with two or three seat holders and winsets on, switch "Win Set" on. `$S/t_area.js` over the 2D payloads with two or more seat holders: `m2d_hare` frame 0 (3 holders) shows 7.2931, the area actually covered by the union is 3.42 (2.1 times too large); `m2d_moving` frame 0 shows 4.1422 against 2.51; `m2d_chebyshev` frame 0 4.0716 against 2.47. Every one of the 46 frames printed is 1.14 to 2.13 times the union (`$S/out_area.txt`). One seat holder gives the right number, so tests with a single seat (all of Stage 6d's fixtures, S06d-001) cannot see this.
- **Suggested fix:** decide what the number means (per seat holder, or the union) and say so in the label. A union needs polygon clipping, which belongs in the core (Q13: winset operations are core work); a per-seat-holder list ("Cand 1: 2.31, Cand 3: 1.97") needs only the code that is there.
- **Also affects:** the website (same JS). The shoelace formula itself handles holes correctly (the `hole` flag subtracts) as long as holes lie inside their outer ring.

### S07d-002 [P1, confirmed] Empty 1D winset: R shows "0.0000", Python shows "empty", because `isNaN(null)` is false
- **Where:** `competition_canvas.js:1718` (band drawing), `:1985` (stats row); the payload source is the builders (S06d-007)
- **What:** an empty 1D winset is sent as `lo = hi = NaN`. Python embeds the literal `NaN` in the page, which JS reads as a number. R's `toJSON2` writes `null` (`na = "null"`). The JS guard is `isNaN(entry.lo) || isNaN(entry.hi)`; `isNaN(null)` is `false` because `null` converts to 0. So for R the entry is treated as the interval [0, 0].
- **Failure scenario:** `$S/t_null.js` on `m1d_empty_winset` (voters at -1, 0, 1, seat holder at 0, so the winset is empty): Python path draws no band and the panel reads `["Win Set","Length","empty"]`; R path draws no band (width 0 is skipped by the next test) and reads `["Win Set","Length","0.0000"]`. The same run therefore reads differently by language. In 1D a seat holder at the median is the ordinary case, not an edge case. Also (by reading, not run) if only one of `lo` and `hi` were `null` the band would be drawn from x = 0.
- **Suggested fix:** test `lo == null || hi == null || !isFinite(lo) || !isFinite(hi)` (or `Number.isFinite`). Better: send an explicit empty marker (Q5 says emptiness is decided exactly in the core) rather than NaN, which also removes S06d-007.
- **Also affects:** Python-saved files cannot be read by R (S06d-007); FastAPI's default JSON response refuses NaN, so the website's 1D path may fail before the JS is reached (Stage 8 to check).

### S07d-003 [P2, confirmed] JS trusts `rounds.length` as the frame count: an R zero-round payload freezes the widget with the button on "Pause"
- **Where:** `competition_canvas.js:772` (`slider.max = rounds.length - 1`), `:792-800` (`setFrame`), `:802-825` (`requestFrame`)
- **What:** this adds the browser side of S06d-010. R sends `rounds = ["Round ", "Final"]` (2 labels) but one frame of positions, vote shares and seat holders; Python sends `["Final"]`. The JS never compares the lengths of the per-frame arrays with `rounds`.
- **Failure scenario:** `$S/t_zero.js` and `$S/t_int.js`: R zero-round payload (2D and 1D) mounts and shows frame 0 with the label "Round  / Final" (note the double space). Dragging the slider to its end, pressing the right arrow, or pressing Play throws `Cannot read properties of undefined (reading '0')` from `draw`. During playback the exception happens inside the `requestAnimationFrame` callback before `requestFrame()` is called again, so animation stops while `playing` stays `true` and the button reads "Pause". The user sees a frozen picture and a button that suggests it is still playing. Python's payload works. The same freeze occurs for any payload where a per-frame array is shorter than `rounds` (hand-edited or older file; see S07d-011).
- **Suggested fix:** fix the builder (S06d-010). In the JS, derive the frame count from `positions.length` and validate once in `setData` with an end-user message on the page (what is wrong, which field, what to do).
- **Also affects:** S06d-010, S06d-013.

### S07d-004 [P1, confirmed] The legend line "Seats: N" is the number of seat-holding competitors in frame 0, not the number of seats
- **Where:** `competition_canvas.js:1216-1232` (1D legend) and `:1484-1505` (2D legend): `nSeats = seat_holder_indices[0].length`
- **What:** `seat_holder_indices[f]` lists the competitors with at least one seat in frame `f` (R: `which(st > 0)`, Python the same). A competitor can hold several seats under Hare largest remainder or any rule with a large share. The legend line is drawn once, from frame 0, and not updated.
- **Failure scenario:** `$S/t_seats.js` on a 3-seat Hare run (`x2d_hare_dominant`, 20 voters near competitor 0, 1 near competitor 1; final vote shares 0.95 and 0.05): every frame has `seat_holder_indices = [0]`, so the legend reads "Seats: 1" for a run with `seat_count = 3`. The wrong picture is silent. It also shows the stale frame-0 value if holders change count later in the run.
- **Suggested fix:** send `seat_count` (and per-frame seat totals) in the payload and display those; draw the label per frame or call it "Seat holders" which is what the stats panel header already says.
- **Also affects:** builders (7b): payload field to add. Tests: the Stage 6d fixtures all have one seat.

### S07d-005 [P2, confirmed] Pressing Play after the animation has ended does nothing
- **Where:** `competition_canvas.js:532-537` (Play handler), `:802-825` (`requestFrame`)
- **What:** at the last frame with Loop off, `requestFrame` computes `next >= rounds.length`, sets `playing = false` and returns. Play does not rewind first.
- **Failure scenario:** `$S/t_play.js`: play to the end (frame 6 of 6), press Play again: `playing` is false again within one tick, frame stays 6, the user must drag the slider back first. Most media players restart.
- **Suggested fix:** in the Play handler, if `currentFrame` is the last frame, call `setFrame(0)` first.

### S07d-006 [P2, confirmed] In 1D, wheel zoom, drag-to-pan and double-click reset never work, but the screen says "dbl-click to reset"
- **Where:** `competition_canvas.js:575-583` (`overPlot` uses `plotSide`, which is 0 in 1D), `:1862-1868` (1D zoom hint)
- **What:** 1D layout sets `plotW` and leaves `plotSide = 0`, so `overPlot` is always false, so the wheel, mouse-down and double-click handlers return at once. Only the +/-/reset buttons work.
- **Failure scenario:** `$S/t_int.js` on a 1D payload: a wheel event over the strip leaves the view unchanged; after pressing "+" the canvas draws "1.4×  dbl-click to reset" and a double-click leaves the view zoomed. The header comment (lines 14-15) advertises scroll-wheel zoom and drag-to-pan without saying 2D only.
- **Suggested fix:** make `overPlot` use `plotW` and the strip height in 1D, or drop the hint text and the claim.

### S07d-007 [P2, plausible] The controls bar keeps its 96 px height when the overlay row is shown, but the canvas is sized for 124 px
- **Where:** `competition_canvas.js:152` and `:213-223` (height set once from `controlsH`), `:777-786` (`controlsH` changed, `controlsOuter.style.height` never updated), `:896` (`ch = height - controlsH`)
- **What:** `setData` changes `this.controlsH` to 124 when any overlay toggle exists (Indiff. Curves, Win Set, Cutlines, centroid, ...), and sizes the canvas as `height - 124`. The bar element that holds the rows (including the new 28 px overlay row) keeps `height:96px`, with a flex-grown canvas wrapper above it. The rows contain more than 96 px of content when the overlay row is on.
- **Failure scenario:** by reading; layout cannot be checked headless and I did not open a browser. Expected result: the overlay checkbox row spills below the widget's bottom edge, or is cut off by the host element, and a 28 px blank band sits between canvas and controls. The document `competition_canvas_widget.md` says the bar is a fixed 96 px.
- **Suggested fix:** set `controlsOuter.style.height = controlsH + "px"` in `setData`. Confirm by eye once, since this is the one place I could not test.

### S07d-008 [P2, confirmed] The KDE heatmap blocks the page for seconds with many voters, and its bandwidth is not tied to the voters
- **Where:** `competition_canvas.js:958-1008` (`computeHeatmap`; called from `resize`, line 922, which `setData` calls)
- **What:** the loop is `160 x 160 x n_voters` evaluations of `Math.exp`, synchronous, on every `setData`. The bandwidth is `0.14 * max(xRange, yRange)` of the plot limits (which include where the competitors travel), not a rule based on the voters, and the picture is scaled to its own maximum. The label says only "Heatmap", so it claims nothing the core defines (allowed by Q13 as a KDE from raw voter positions).
- **Failure scenario:** plain node (no harness overhead), 160 x 160 grid: 1,000 voters 0.19 s, 10,000 voters 1.9 s (`$S/kde_bench.js`); it is linear, so 50,000 voters is about 10 s of frozen page. The same voters give a smoother or sharper map depending on how far competitors wander, because the range comes from `xlim`. Zoom does not recompute, so a deeply zoomed view shows a blurred 160 x 160 picture.
- **Suggested fix:** compute on a coarser grid when `n` is large (or bin voters first), and say in the docs that the bandwidth is a fraction of the axis range.

### S07d-009 [P2, confirmed] The schema document and the code disagree on overlay keys and on the 1D format
- **Where:** `docs/architecture/canvas_overlay_schema.md` (the `overlays_static` block, the toggle table, "Implementation order"), `competition_canvas.js:732-733`, `:1717-1990` (1D keys)
- **What:** see the "Schema against code" table. Summary: the document lists static keys `yolk`, `heart`, `uncovered_set` and `core` that no builder sends (Python's `_serialise_overlays_static` accepts only `centroid`, `marginal_median`, `geometric_mean`, `pareto_set`; R has no handling for the others) and the JS cannot draw. The code sends and reads `geometric_mean`, which the document does not mention. The 1D format (`indifference_curves`, `ic_competitor_indices`, `winset_intervals_1d`, all top-level) is not in the document at all. The toggle table says `winsets` is a dropdown "None / Winner(s)"; the JS has a checkbox "Win Set". `pareto_set` appears twice in the toggle table.
- **Failure scenario:** a developer who follows the document builds an `uncovered_set` overlay: the JS makes a checkbox for it (any key in `overlays_static` gets one), then draws a marker at `obj.x`, which is `undefined`, so nothing appears except a legend row with an "X" symbol (S07d-010).
- **Suggested fix:** bring the document in line with the code: remove Yolk (Q14 Implies list), Heart (Q1) and the two unbuilt sets until they exist; describe the 1D format; fix the toggle table.
- **Also affects:** `competition_canvas_widget.md` is stale in smaller ways (S07d-015).

### S07d-010 [P3, confirmed] Heart and Yolk remain in the schema document (to be removed)
- **Where:** `canvas_overlay_schema.md` (the `heart` and `yolk` entries in the JSON example, the toggle table, the metric table, "Implementation order" step 3, and the R and Python examples that call `compute_yolk`)
- **What:** Yolk entries are already on the Q14 "Implies" list; Heart is withdrawn (Q1). There is no Yolk or Heart code in `competition_canvas.js`, which is good. Listed once as P3 "to be removed".

### S07d-011 [P2, confirmed] The JS does no input checking, so a missing required field gives a blank widget and a console error
- **Where:** `competition_canvas.js:764` (`setData`), `:1217-1218`, `:1371` (`dim_names[0]`), `:1241` (`competitor_colors[lc]`), `:1733` (`ic_competitor_indices[frameIdx]`)
- **What:** each required field is dereferenced without a check. There is no format version in the payload (S06d-013). `$S/t_odd.js` (`$S/out_odd.txt`, 55 cases): all 55 ran without a crash except these, which throw an uncaught TypeError and leave a blank widget: `competitor_colors` missing (2D and 1D), `dim_names` missing, `seat_holder_indices` containing an index outside the competitors, `rounds` longer than `positions`, `overlays_static.centroid` set to `null`, 1D `indifference_curves` without `ic_competitor_indices`, `n_dims` missing on a 1D payload (2D code reached with 1D data: `ylim` undefined). Silent wrong pictures rather than errors: `voters_y` shorter than `voters_x` draws NaN positions; `xlim = [1, 1]` draws nothing (6,613 NaN-coordinate canvas calls, 1D 831); a one-element bare string for `dim_names` or `competitor_colors` would read single characters (`"rgba(...)"[0]` is `"r"`, parsed as black).
- **Failure scenario:** an older or hand-edited `.scsview` or a payload from the website's builder with one field missing. The user sees nothing and no message.
- **Suggested fix:** one `validate(data)` at the start of `setData` that checks required fields, array lengths against `rounds`, and finite `xlim`/`ylim`, and writes a plain message into the widget element (what is wrong, what was found, what to do).
- **Also affects:** S06c-001: R is protected at the source today (summary), so this is future-proofing; S06d-013 (no version).

### S07d-012 [P2, plausible] Legacy payload formats are still read in 2D, and no builder sends them
- **Where:** `competition_canvas.js:35-111` (`hasCompetitionOverlayData`, `getCompetitionOverlayEntries`: branches for top-level `indifference_curves` with flat paths, `voronoi_cells` with `paths` and `competitor_idx`, `winsets` with `paths`, `is_hole`, `competitor_idx`), `flatPathToRing` (26-33)
- **What:** R and Python 2D payloads send only `overlays_frames` (the Stage 6d tests assert that the old keys are absent). So these branches are dead for 2D, except for 1D, which reads `data.indifference_curves` and `ic_competitor_indices` directly and never calls `getCompetitionOverlayEntries`. The project is pre-open (no compatibility shims). Two code paths for the same data also let the IC toggle decide "present" differently in 1D and 2D.
- **Failure scenario:** none today; the cost is that every change to overlays has to be made in two formats. Plausible rather than confirmed because the website's builder (Stage 8) may still send the old keys.
- **Suggested fix:** check what `simulation.py:_build_canvas_payload` sends; if nothing needs it, delete the legacy branches and move 1D to `overlays_frames`.

### S07d-013 [P3, confirmed] Playback speed and trail settings are approximate or inconsistent between 1D and 2D
- **Where:** `competition_canvas.js:545-548` and `:805-824` (speed), `:1744-1760` (1D trail), `:2017`, `:2057-2074` (2D trail), `:1764-1770` ("Ghost")
- **What:** (a) At most one frame is advanced per animation tick and the timer is reset to the tick time, so speeds above the display rate are capped and others are rounded to whole ticks. `$S/out_speed.txt`: at 60 Hz the "4x" setting gives 33.4 ms per frame (nominal 25, so 3x); 2x gives 57 ms (nominal 50); at 120 Hz 4x gives 28.7 ms. (b) 2D defaults `trail_length` to 10 and fades each older segment by 0.62 per step (anything older than 10 steps is below the 0.01 cut-off, so a `trail_length` above 10 changes nothing); 1D has no default (a payload without `trail_length` draws no fading trail) and fades linearly. (c) The "Ghost" and "Heatmap" controls are shown in 1D and do nothing there (`draw1d` and `drawBackground1d` never read `showGhost` or `showHeatmap`).
- **Suggested fix:** accumulate elapsed time and advance several frames per tick when needed; share one trail formula; hide the controls that 1D ignores.

### S07d-014 [P3, confirmed] No limits on zoom, and listeners and animation outlive the widget
- **Where:** `competition_canvas.js:591-611` (wheel), `:620-637` (`document` listeners), `:162` and `:635` (`_zoomTimer`, `overPlot._lastOver`)
- **What:** (a) Wheel zoom has no minimum or maximum: 200 wheel steps give a view 1.8e-12 wide (`$S/out_int.txt`), 2D tick labels use two decimals (`formatTick`, slice 7c), so past about 100x the labels repeat. (b) Every widget adds a `mousemove` and a `mouseup` listener to `document` and never removes them (3 widgets gave 6 listeners); each keeps the widget and its payload alive. A running Loop animation keeps requesting frames if its element is removed. (c) `overPlot._lastOver` is never set, so after a drag the cursor shows "default" until the next move.
- **Suggested fix:** clamp the zoom factor to a fixed range; add a `destroy`/remove listeners when the element goes away; delete `_lastOver`.

### S07d-015 [P3, confirmed] Small layout and documentation problems
- **Where:** `competition_canvas.js:18` (header says ResizeObserver, none exists; the factory's `resize` at 2459 is a no-op), `:732-733` (`POINT_KEYS`, `POLY_KEYS` declared and unused), `:162` (`_zoomTimer` unused), `:196-203` vs `:836-845`; `competition_canvas_widget.md`
- **What:**
  - **Stale comments and documentation:** the header comment mentions a ResizeObserver that does not exist. The document says the right padding is `max(120, 8 + 13 + w + 14)` and the controls bar is 96 px; the code uses `max(130, 8 + 13 + w + 22)` and 96 or 124 px. It points to `resize()` at lines about 611-660, which is now 828-925. The 1D layout (canvas height computed from the legend and stats rows) is not described. The container uses `width || 800` by `height || 700`, while `resize` falls back to 700 by 600 (the document says 700 by 600).
  - **Wrong colour on legend entries:** the IC, Win Set and Cutlines legend swatches (`:1573`, `:1608`, `:1632`) always use competitor 0's colour, although the curves are drawn in each seat holder's colour.
  - **Layout without overflow handling:** the legend and the stats panel have no overflow handling. By calculation at the default 900 x 800: the stats panel is dropped silently when about 24 competitors are present (`statsY0 < canvasH - 20`, line 2302), earlier with overlays toggled, and the legend itself passes the bottom edge at about 27. In 1D, the stats panel's start row counts all overlay keys, IC and Win Set rows even when not toggled (`:1882-1885`), leaving a gap.
  - **Labels:** the 1D Win Set rows say "Cand N length" using the index, not the competitor name.
- **Suggested fix:** delete the dead variables and the false comment; update the document.

## Computed in the plotting layer (Q13)
| Where | What is computed | Status: Implies list / allowed (which allowance) / new (finding ID) |
|---|---|---|
| `competition_canvas.js:2320-2323` (`stDist`) and `:2382-2413` | Euclidean distance of each competitor and of seat holders to the centroid and the marginal median; averages | Implies list (Q13, "Competition stats panel"; line numbers 2318-2323 in Q13 now 2320-2323) and S06d-004 |
| `:1960-1978` (1D panel) | `abs(x - centroid)`, `abs(x - median)` averages, ignores weights | Implies list (Q13, "1D panel", lines 1955-1973 in Q13 now 1960-1978) |
| `:2416-2443` | Winset area by the shoelace formula, summed over seat holders | Allowed (Q13: shoelace area of a polygon the JS was given). The sum over seat holders is a defect: S07d-001 |
| `:1985-1990` | 1D winset length `abs(hi - lo)` | Allowed (a measurement of an interval it was given that does not depend on the metric) |
| `:958-1008` (`computeHeatmap`) | Gaussian kernel density from raw voter positions | Allowed (KDE from raw voter positions); cost and bandwidth in S07d-008. It claims nothing the core defines |
| `:2078-2109` and `:1790-1815` (arrows), `:2039-2050` (ghost), trails | direction and length from consecutive positions, pixel offsets | Allowed (trails, coordinate transforms); the arrow is the displacement, not the engine's heading, so a move cut by the boundary shows the actual move |
| `:1216-1232`, `:1484-1505` (`Seats: N`) | count of seat holders in frame 0 | Allowed as a count, but mislabelled: S07d-004 |
| `:1823-1845`, `:2111-2132` (vote bar) | `round(share * width)` per segment | Allowed (coordinate transform); rounding each segment separately can leave the bar one or two pixels short or long |
| `:1853-1866`, `:2268-2275` (zoom text) | ratio of axis ranges | Allowed (zoom) |
| `scs_canvas_core.js:pointInPolygon` | ray casting | Allowed (pixel-space hit-test); not used in this file |
No hover, tooltip or hit-testing exists in `competition_canvas.js`. No indifference curve, winset, Voronoi cell, centroid or median is computed in the JS; the markers are drawn from `overlays_static`.

## Schema against code
| Field | In the schema document | Sent by R | Sent by Python | Read by JS | Note |
|---|---|---|---|---|---|
| `overlays_static.centroid` `{x,y}` | yes | yes | yes | yes (`obj.x`, `obj.y`; 1D `x`) | In the 1D case the value comes from `overlays` set to `TRUE`. |
| `overlays_static.marginal_median` `{x,y}` | yes | yes | yes | yes | |
| `overlays_static.geometric_mean` `{x,y}` | no | yes | yes | yes (colour, label, generic "X" marker) | Undocumented. |
| `overlays_static.pareto_set` `{polygon}` | yes (twice in the toggle table) | yes | yes | yes (`polygon[i][0..1]`) | The document says closed ring, CCW; JS closes it itself and does not care about the winding. |
| `overlays_static.yolk` `{cx,cy,r}` | yes | no | no (`ValueError`, unknown key) | no | Q14: document entry to be removed. |
| `overlays_static.heart` | yes | no | no | no | Withdrawn (Q1); S07d-010. |
| `overlays_static.uncovered_set`, `core` `{polygons}` | yes | no | no | no (any key gets a toggle; non-point keys draw a marker at NaN) | S07d-009. |
| `overlays_static` absent / `null` / `{}` | "omit a key to skip" | absent | `null` (S06d-018) | all three accepted (`if (!overlays) return`; `typeof === "object"`) | No problem in the JS. |
| `overlays_frames[f].indifference_curves` `[{candidate, curves:[{ring}]}]` | yes | yes (2D) | yes (2D) | yes | The ring has no `hole`; JS closes it. |
| `overlays_frames[f].candidate_regions` `[{candidate, polygons:[{ring,hole}]}]` | yes | yes | yes | yes (`hole` not read for drawing) | Two competitors at one place give two identical cells drawn twice (S06d-005, Q7: no "shared" field exists). |
| `overlays_frames[f].winsets` | yes | yes | yes | yes (`hole` read for area only; fill uses `evenodd`) | An entry with `polygons: []` shows area "0.0000"; no entry at all shows "empty". |
| `overlays_frames` length = `rounds` length | yes ("same length as rounds") | yes | yes | tolerated shorter, `null` entries, `[]` | |
| `indifference_curves`, `ic_competitor_indices` (top level, 1D) | no | yes (1D) | yes (1D) | yes | The 1D format is undocumented. |
| `winset_intervals_1d` `[[{lo,hi,competitor_idx}]]` (1D) | no | yes | yes | yes | `null` versus `NaN`: S07d-002. |
| `voronoi_cells`, `winsets`, 2D `indifference_curves` with flat `paths` | no ("historically") | no | no | yes (legacy branches) | S07d-012. |
| `n_dims` | no | 1D only | 1D only | yes (`=== 1`) | Not documented. |
| `voters_x`, `voters_y`, `voter_color`, `xlim`, `ylim`, `dim_names`, `rounds`, `positions`, `competitor_names`, `competitor_colors`, `vote_shares`, `trail`, `trail_length`, `title`, `seat_holder_indices` | no (the document describes only overlays) | yes | yes | yes | The core payload has no document. |
| `seat_count`, bounds used (Q10), Voronoi "shared" flag (Q7) | no | no | no | no | Fields that Q7 and Q10 "Implies" lists ask to add; the JS has no place for them yet. |
| Default size 800 x 700 (viewer) / 900 x 800 (browser) | yes (2D) | yes (1D: 800 x 400 / 900 x 400) | n/a | `width || 800`, `height || 700` | 1D sizes not documented. |

## Tool leads checked
- **Schema against code** → table above; S07d-009, S07d-010, S07d-012.
- **Frames** → frame index = round index with label `rounds[i] / rounds[last]`; seeking, first and last frame, one frame (slider max 0), Loop and speed changes checked in `$S/t_play.js`; trails and ghosts are stateless so a seek is correct. Defects: S07d-005 (Play at end), S07d-013 (speed), S07d-003 (zero rounds, S06d-010).
- **Computing instead of drawing (Q13)** → table above: stats panel (Implies list, S06d-004), area sum S07d-001, KDE S07d-008 (allowed), nothing else.
- **Overlays** → `overlays_static` `null`, absent, `{}`, unknown key, a key with no points (`pareto_set` with 0 or 1 point), per-frame arrays shorter than the frames or `[]`, a `null` frame entry, a ring of 1 or 2 points, and a candidate index out of range all run without error (`$S/out_odd.txt`). Only `centroid: null` throws (S07d-011). Toggle for a layer the payload does not have: not shown (IC, Win Set and Cutlines toggles appear only when some frame has entries); unknown static keys get a toggle (S07d-009).
- **Arrays assumed (S06c-001, browser side)** → R payloads checked with `htmlwidgets:::toJSON2` for one voter, one competitor, one frame, one seat, in 2D and 1D: all arrays remain arrays, and the R and Python key shapes are identical (`$S/keys2.js`). The only differences found are S06d-010, S06d-018, and rounding. The JS indexes every field directly (`positions[f][c][0]`, `competitor_colors[i]`, `seat_holder_indices[f]`), so a bare value would break it; one normalising step in `setData` would cover all of them (S07d-011).
- **Missing and odd values** → 55 mutation cases plus the 31 payloads in both languages (`$S/t_odd.js`, `$S/t_all.js`: every toggle on, three trail modes, every frame; no NaN coordinates, no exceptions apart from the R zero-round case). `NaN` as `null`: S07d-002. 1D against 2D: `n_dims` decides; missing `n_dims` on 1D data throws (S07d-011). R file against Python file of the same run: payload shapes identical (S06d summary); JS output identical except S07d-002 (`$S/out_all.txt`).
- **Text in the page** → no finding (see Summary; `$S/t_xss.js`). Names, title, dimension names, overlay keys and labels are drawn on the canvas or inserted as text nodes. The JS never builds HTML from payload strings.
- **1D mode** → axis, strip clipping, voters on the line (not stacked: voters at the same x overlap into one dot, no density cue), intervals, stats panel (Q13 Implies list); defects S07d-002, S07d-006, S07d-013 and the legend gap in S07d-015. Voters are drawn at 50% alpha, so repeated positions look darker, which partly shows density.
- **Layout, interaction and lifetime** → keyboard handlers are on the canvas, not `document` (good: several widgets on a page do not steal keys). `document` mouse listeners and the animation loop: S07d-014. Resize: the factory's `resize` is a no-op and no ResizeObserver exists (S07d-015). Device pixel ratio is read once at construction (a window moved between screens keeps the old ratio; not shown to matter). Controls height: S07d-007.
- **Size and speed** → heatmap S07d-008 (1,000 voters 0.19 s, 10,000 voters 1.9 s in plain node). Per frame: no recomputation of heatmap, colours are parsed with one regex per competitor per frame (negligible), voters are redrawn only on the background layer. A "full" trail with 1,001 frames takes about 1.5 ms per frame in the stub and a "fade" trail 0.6 ms, so 1,000 frames is not a limit for drawing; the payload size and the per-frame IC polylines (voters x seat holders x samples) are the real limit (builders, 7b). With 10,000 voters `drawBackground` took 26 ms in the stub per zoom or pan event, and with 50,000 voters 86 ms.
- **Dead code** → S07d-012 (legacy payload branches), S07d-015 (`POINT_KEYS`, `POLY_KEYS`, `_zoomTimer`, `_lastOver`, false ResizeObserver comment).
- **Owner decisions:** Q5 (empty winset: S07d-002, and the entry with no polygons shows "0.0000" where no entry shows "empty"; S06d-006), Q7 (co-located competitors draw two identical cells, no shared marker: S06d-005, nothing new), Q8 (the JS shows names only; no strategy logic), Q10 (the JS draws `xlim` and `ylim` from the payload; the engine bounds are not sent, so the plot cannot show the box the competitors are held to), Q13 (table).

## Open questions
1. **What should the winset "Area" number mean for several seat holders (S07d-001)?** The sum over holders, one number per holder, or the union? I assumed the label means the area of the shaded region.
2. **Should the legend say the number of seats or the number of seat holders (S07d-004)?** The payload has no `seat_count`.
3. **Does the website still send the older 2D keys (`voronoi_cells`, `winsets`, flat `indifference_curves`)?** If yes, S07d-012 cannot be fixed in the JS alone.
4. **Is the overlay row meant to push the canvas up, or overflow (S07d-007)?** I could not check layout without a browser; please look once at a 2D animation with winsets on.

## Out-of-slice notes
- `scs_canvas_core.js:formatTick` uses two decimals, so tick labels repeat after about 100x zoom; and `parseRGBA` returns black for named colours and 3-digit hex (slice 7c). `COLORS`, `OVERLAY_LABELS` and `pointInPolygon` are shared with the static widget.
- The website serves this JS with its own payload; FastAPI's default JSON response rejects `NaN`, so a 1D empty winset may fail in the website before the JS runs (Stage 8).
- Scripts and outputs (all in `/private/tmp/claude-501/s/887883316537/scratchpad/stage7d/`): `harness.js` (headless harness), `t_all.js` (every payload, every toggle), `t_odd.js` (55 odd-input cases), `t_area.js` (S07d-001), `t_null.js` (S07d-002), `t_zero.js` and `t_int.js` (S07d-003, S07d-006, S07d-014), `t_seats.js` (S07d-004), `t_play.js` and `t_speed.js` (S07d-005, S07d-013), `t_xss.js`, `kde_bench.js` and `t_perf.js` (S07d-008), `run_py.py` and `run_r.R` (payload builders, with `scen/scenarios.json`), `keys2.js` (R against Python key shapes).
