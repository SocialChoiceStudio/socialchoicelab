# Stage 07b: competition and utility-surface bindings
Model / effort: Sonnet 5.5 / medium   Commit: 246379b (package code unchanged since 95f1860)   Files reviewed: about 2,000 lines, read in full: `r/R/competition_canvas.R` (863), `r/R/functions.R` 381-497, `python/src/socialchoicelab/plots.py` 289-398, 513-1267 and 1600-1790, plus `plots.py` 399-463 and `r/src/voronoi.c`, `r/src/winset_1d.c`, `r/inst/htmlwidgets/competition_canvas.yaml`, `utility_surface_canvas.yaml` as context. I also read `include/socialchoicelab/competition/engine.h` and `scs_api.cpp` (trace accessors, `scs_winset_2d_export_boundary`) to settle the frame question.
Not read: the JavaScript beyond the lines cited (slices 7c and 7d), `service.py`, the website, and the other Stage 7 reports.

Scratch folder: `/private/tmp/claude-501/s/887883316537/scratchpad/stage7b/` (called `$S7B` below). Every R and Python process that could crash loaded the quiet handler. No browser, viewer or plot window was opened; R widgets were read through `htmltools::renderTags()` text and `htmlwidgets:::toJSON()`. No repository file other than this report was changed.

## Summary
- **Counts:** 0 P0, 3 P1, 11 P2, 3 P3 (17 findings). Everything is `confirmed` by running code unless a finding says "plausible" or "by reading".
- **Most important (S07b-001, P1):** the last frame of every animation, "Final", is drawn at positions that were never voted on, with the vote shares, seat totals and seat holders of the previous round. The numbers are shown next to positions they do not belong to, in both languages. I reproduced it: in a 2-round run the "Final" frame shows competitor 1 at 39.0%; running one round more shows the real share at those same positions is 41.5%.
- **S07b-002 (P1):** Python builds the competition page and the utility-surface page by pasting `json.dumps(...)` and the title into `<script>` and `<title>` without escaping `</`. A competitor name, axis label or title containing `</script><script>alert(1)</script>` adds a live script element. R escapes `</`. A saved `.scsview` file with such a name does the same when loaded. S07b-003 (P1): `winset_max` counts seats and frames but not voters, and one winset costs roughly n^4 in the voter count, so ordinary runs (60 to 100 voters) take minutes to hours while the guard says "fine"; each winset is also computed twice.
- **One-element vectors (S06c-001):** the competition payload is protected in both languages (every vector goes through `as.list`); I built one-voter, one-competitor, one-round, 1D and 2D runs in both languages and compared the browser JSON: no difference. The only unprotected field in my slice is `level_values` in `plot_utility_surface` (R `functions.R:485`), already known.
- **R and Python payloads are otherwise equal** (9 scenarios, every number within 1e-9): the differences are `overlays_static` null/absent (S06d-018), 1D NaN (S06d-007), zero rounds (S06d-010), empty frames written as `[]` in R and `{}` in Python (S07b-005), and the surface and name logic drift listed below.
- **Q13:** in my slice the 2D statistics, indifference curves, winsets and Voronoi cells all come from the core. New instances: the 1D centroid and median markers are computed in both bindings (S07b-008) and `ideal_u` is a grid maximum, not the utility at the ideal (S07b-009). The utility surface still ships no rings (Implies list).

## Contracts this layer provides
For later stages. "Verified" means run in `$S7B`.

**Frames.** For a trace with `n` recorded rounds (`trace.dims()`), both languages send `n + 1` frames: frame `i` (0-based) for `i < n` is round `i + 1`, with the positions the election in that round was held at, and that round's vote shares and seat totals; the last frame is "Final". R loops 1-based and calls the accessor with `r`, which subtracts 1; Python loops 0-based; the two give identical numbers (verified, 9 scenarios). The "Final" frame uses `final_positions()` (positions after the last move) together with `final_vote_shares()` and `final_seat_shares()`, which are the previous round's values (S07b-001). A zero-round run gives one frame of data (S06d-010 for the label).

**Seat holders.** A competitor is a seat holder in a round when its seat total is greater than 0, and in the final frame when its final seat share is greater than 0. `seat_holder_indices`, indifference curves and winsets are built for seat holders only, with 0-based competitor indices in both languages.

**Overlays.** 2D per-frame geometry (indifference curves, winsets, Voronoi cells) travels only as `overlays_frames` (one object per frame, key absent when empty; the object itself is `{}` in Python and `[]` in R when a frame has nothing, S07b-005). 1D sends indifference curves as top-level `indifference_curves` and `ic_competitor_indices`, and winsets as `winset_intervals_1d`. The distance for indifference curves, winsets and Voronoi defaults to the trace's own `dist_config` in both languages.

**Limits.** `ic_max_curves` (default 5000 in code in both languages) counts voters x seat holders x frames and is checked before any curve is built; `winset_max` (default 1000) counts seat holders x frames only (S07b-003). Neither applies to 1D. The check is `total > limit` in both languages. Voronoi has no limit.

**Missing values.** 2D payloads contain no `NaN`. A 1D empty winset writes `NaN` for `lo` and `hi` (S06d-007). R's widget JSON writes `null` for `NaN` and `NA`; R's saved file writes the string `"NaN"`; Python writes the bare token `NaN` in both the page and the saved file.

**Save and load.** The envelope is `format`, `version` ("1"), `created`, `generator`, `width`, `height`, `payload`. Nothing reads `version`. Python's saved file is written with 17 digits, R's with 15.

**Utility surface.** `z` is x-major in both languages: `z[i * N + j]` is the utility at `(xvals[i], yvals[j])` (verified: the R loop writes `(i - 1) * N + j`, the Python loop appends in x-then-y order, and the JS reads `idx = i * N + j`). Ring levels are `min_u + (max_u - min_u) * k / (n_levels + 1)` for `k = 1..n_levels`.

## Findings

### S07b-001 [P1, confirmed] The "Final" frame shows positions after the last move with vote shares and seats from before it
- **Where:** `r/R/competition_canvas.R:164-170, 217-220, 254-259, 539-545, 579-580, 709-718`; `python/src/socialchoicelab/plots.py:942-947, 987-988, 1173-1177` (and the 1D copies, R 163-170, Python 561-566, 646-652). Source of the values: `src/c_api/scs_api.cpp:564-579` (`final_metric_shares_from_trace` reads `current_round_metrics` of `final_competitors`) and `include/socialchoicelab/competition/engine.h:355` (`trace.final_competitors = competitors`, the positions after the last motion step).
- **What:** round `r` holds the election at the positions evaluated in round `r`; then every competitor moves. `final_positions()` returns the moved positions. `final_vote_shares()` and `final_seat_shares()` return the metrics that were stored on the competitors in the last election, so they belong to the positions before the move. The builders append these as the last frame, so the last frame has the new positions but the vote shares, seat holders, `seat_holder_indices` and the seat holders used for indifference curves and winsets of the last election.
- **Failure scenario:** `$S7B/final_frame.py` (41 voters, three competitors, fixed step 0.7, 2 rounds): the payload's "Final" frame has positions `[-1.879, -3.838]`, `[1.604, 3.108]`, `[0.0, 4.0]` and vote shares `[0.39, 0.366, 0.244]`, identical to the "Round 2" frame (`True`). Running the same scenario for 3 rounds, round index 2 is the election held at exactly those positions: shares `[0.415, 0.341, 0.244]`. So the player shows competitor 1 at 39.0% on its final frame while its real share there is 41.5%. `$S7B/frames.py` shows the same equality for 1, 2 and 5 rounds. The seat holder can also differ between the two (the last election's seat holder is the one the final frame's indifference curves and winset are drawn through). In R the numbers come from the same accessors, so the effect is the same (by reading; the 9-scenario comparison shows R equals Python).
- **Suggested fix:** either run one more election at the final positions (an engine or accessor change, so the Final frame has its own shares and seats), or label the last frame "Final positions" and send no vote shares, seat holders or overlays for it. Decide with the owner (open question 1).
- **Also affects:** the website (it builds its own payload; Stage 8 should check whether it shows the same pairing), the statistics panel (slice 7d), `competition_canvas_widget.md` (no description of the last frame).
- **Coordinator note (review session, 2026-12-18):** the cause in the core is already recorded as S02d-008 (P2: "final vote/seat shares" do not belong to the "final positions"). This finding is its visible effect in the animation, and it adds the seat holders and overlays of the last frame. Re-checked with an independent vote count (101 voters, three competitors, 4 rounds): frames 1 to 4 match the count at their own positions; the "Final" frame shows 36.6%, 35.6%, 27.7% where the count at its positions is 37.6%, 35.6%, 26.7%.

### S07b-002 [P1, confirmed] Python writes names and titles into the competition and surface pages without escaping; R escapes
- **Where:** `plots.py:424, 434, 456` (`_html_from_payload`), `plots.py:1612-1613, 1618, 1641` (`_html_from_utility_surface_payload`); the loader `plots.py:1262-1265` feeds a file's payload straight into the same builder. Slice 7a reports the builder `_html_from_payload` itself; this finding is the competition and surface reach.
- **What:** the page is built by string concatenation. The payload goes in as `json.dumps(payload)` inside a `<script>` element, and `json.dumps` leaves `</script>` as it is. The title is concatenated into `<title>` unescaped. R's htmlwidgets writes the same text as `<\/script>`.
- **Failure scenario:** `$S7B/xss.py` (HTML parsed with `html.parser`; nothing opened in a browser). A normal page has 4 `<script>` elements. With `title`, with `competitor_names=[evil, "b"]` or with `dim_names=(evil, "y")` where `evil = "</script><script>alert(1)</script>"`, the page has 5 or 6, and the raw text `</script><script>alert(1)` is in the file. `load_competition_canvas()` of a `.scsview` file holding such a name gives the same result, so opening a file received from someone else runs their script. `plot_utility_surface(title=evil)` followed by `save_utility_surface` also contains the raw break-out and a raw `<title>`. `$S7B/xss.R`: R's widget JSON contains `<\/script><script>alert(1)<\/script>` and 3 `<script` tags, no break-out. A non-string title (`None`, `5`) raises `TypeError: can only concatenate str` in the competition page only; the surface page uses `str()`.
- **Suggested fix:** serialise the payload with `</` replaced by `<\/` (and `<!--`, U+2028 and U+2029 escaped), HTML-escape the title, `str()` it, and add a test in both languages with `</script>` in a name.
- **Also affects:** slice 7a (the builder), the website if it reuses the page builder (Stage 8), the in-browser use of the same names (slices 7c and 7d).

### S07b-003 [P1, confirmed] `winset_max` does not count voters, so the winset guard lets through runs that take minutes to hours; each winset is also built twice
- **Where:** `competition_canvas.R:643-652`; `plots.py:1045-1053` (guard); `competition_canvas.R:664-670` and `plots.py:1073-1102` (two calls); `r/src/winset.c:219, 244`; `src/c_api/scs_api.cpp:1742-1775` (each call builds the winset from scratch).
- **What:** the winset guard is `seat holders x frames > winset_max` (default 1000). The cost of one winset grows steeply with the number of voters, unlike `ic_max_curves`, which does include voters. In addition, both bindings call `scs_winset_2d_export_boundary` twice per winset (once to learn the size, once to fill the buffer), and the C function rebuilds the whole winset each time.
- **Failure scenario:** `$S7B/ws_time.py` (random voters, simple majority, 64 samples): 11 voters 0.04 s, 21 voters 0.24 s, 31 voters 0.74 s, 41 voters 1.62 s, 61 voters 5.44 s per winset. A run with 61 voters and 100 rounds has 101 winsets, under the limit of 1000, and would take about 9 minutes with one call per winset and about 18 minutes with the two calls made; 100 voters would be far longer (not run). My first attempt with 200 voters and 50 rounds did not finish a single winset batch in 100 s and I stopped it. `$S7B/ws_anim.py` (31 voters, 11 frames): `animate_competition_canvas(compute_winset=True)` took 14.5 s while the 10 single `winset_2d` calls at the same status quos took 6.9 s in total, so the extra cost is about a factor of 2. The error text for exceeding the limit does not mention voters.
- **Suggested fix:** include `n_voters` in the guard (for example a limit on seat holders x frames x n_voters^k, or a time estimate), say the voter count in the error, and ask the C API for a single-call export (size and data from one winset).
- **Also affects:** Q5 and Q6 work in the core (the winset speed), the 1D path (no guard, but cheap).

### S07b-004 [P2, confirmed] R spends 10 s to 100 s turning the indifference-curve payload into JSON; Python builds the same data in under a second
- **Where:** `competition_canvas.R:70-76, 97-99` (rings as lists of `list(x, y)` pairs), consumed by `htmlwidgets:::toJSON` at render time; Python `plots.py:319-322` builds the same shape but `json.dumps` is fast.
- **What:** each ring vertex is an R list of two numbers; there are about 33 vertices per curve. The R widget builds quickly but serialising it is slow.
- **Failure scenario:** `$S7B/perf2.R` and `perf2.py`, 50 voters x 100 frames = 5000 curves (exactly the default `ic_max_curves`): R build 0.30 s then 10.0 s to serialise (6.4 MB); Python build and full HTML 0.20 s (6.9 MB). `$S7B/perf.R`, 500 voters x 101 frames = 50,500 curves (limit raised): R build 3.6 s, serialisation 101 s (64 MB); Python build and HTML 2.4 s (69 MB). At 2,000 voters x 201 frames Python takes 20 s and writes 547 MB; I did not finish the R run. Plain and Voronoi runs of the same size are fast in both languages (R JSON 0.07 to 0.4 s).
- **Suggested fix:** send each ring as one flat numeric array (as the core returns it) and let the JS pair the coordinates; it also halves the payload. This changes the schema, so decide it together with the Q13 payload additions.
- **Also affects:** payload size in both languages, `canvas_overlay_schema.md`, slice 7d.

### S07b-005 [P2, confirmed] A frame with no overlays is `{}` in Python and `[]` in R
- **Where:** `plots.py:333` (`[{} for ...]`) against `competition_canvas.R:83` (`replicate(..., list())`).
- **What:** an R empty list becomes `[]` in JSON, a Python empty dict becomes `{}`.
- **Failure scenario:** `$S7B/emptyframes.py` and `emptyframes.R` give the same input (one frame with an empty winset, one with a winset): Python `[{}, {"winsets": ...}]`, R `[[], {"winsets": ...}]`. A frame is empty whenever the only overlay requested is an empty winset in that frame. The JS reads `frame[key]`, which is `undefined` on both, so I expect no visible effect (slice 7d should confirm), but the payloads differ and a later `typeof` or `Array.isArray` check would split the languages.
- **Suggested fix:** build the frame as a named list in R (so it serialises as `{}`), and add a payload equality test.
- **Also affects:** S06d-018 (same kind of drift at the top level).

### S07b-006 [P2, confirmed] `theme = "bw"` raises in the competition animation in both languages, though the documentation says the options match `plot_spatial_voting`
- **Where:** `competition_canvas.R:552` and `plots.py:962` (`scl_palette(theme, n_competitors, alpha = 0.95)`); docs at R `competition_canvas.R:346`, Python `plots.py:773-774`.
- **What:** `scl_palette` has no `bw` entry, but the other plot functions accept `bw`.
- **Failure scenario:** `$S7B/theme.py` and `theme.R`: `theme="bw"` gives "scl_palette: unknown palette 'bw'. Available palettes: dark2, okabe_ito, paired, set2." in both languages. The message says what failed and lists the options, so it follows the error rule, but the documented option fails. This is a different path from S06c-005 (`color_by_voter` in the static plots).
- **Suggested fix:** decide whether competition supports `bw` (grey line styles for competitors would be needed) or document that it does not and check `theme` at the top of the function.
- **Also affects:** S06c-005, S06c-013.

### S07b-007 [P2, confirmed] With more than 8 competitors two or more competitors get the same colour
- **Where:** `competition_canvas.R:552`, `plots.py:962`, via `scl_palette` (default theme `dark2` has 8 colours; the 1D palette wraps in the same way at `palette.R:123-127`).
- **What:** the palette is cycled (`i mod 8`), so competitor 9 has competitor 1's colour. The legend and the trails then name two competitors with one colour.
- **Failure scenario:** `$S7B/theme.py` and `theme.R`: 9 competitors give 8 distinct colours, 30 competitors give 8, in both languages. Competition studies with 9 or more parties are ordinary (Laver and Sergenti use up to 12). `theme = "auto"` picks the 12-colour `paired` palette for more than 8, but the default is `dark2`.
- **Suggested fix:** default to `"auto"` for competition, or warn when `n_competitors` exceeds the palette length.
- **Also affects:** none.

### S07b-008 [P2, confirmed] 1D centroid and median markers are computed in the bindings, and give different values for zero voters
- **Where:** `competition_canvas.R:187-191`; `plots.py:585-592`. Decision: Q13.
- **What:** in 2D the centroid and median come from the user's `centroid_2d()` and `marginal_median_2d()` results (core). In 1D the bindings compute `mean` and `median` of the voter positions themselves. This is metric-independent, but Q13 says plotting layers only render what the core computes, and the 2D path follows that.
- **Failure scenario:** with no voters Python writes `{"x": 0.0}` (a centroid marker at 0 that does not exist) while R's `mean(numeric(0))` is `NaN`, which the widget writes as `null`. The two languages show different markers for the same input (`plots.py:587, 591`).
- **Suggested fix:** ask the core (a 1D centroid and median function, or the 2D functions with a zero second coordinate), and send no marker when there are no voters.
- **Also affects:** the 1D statistics panel (Q13 Implies, slice 7d).

### S07b-009 [P2, confirmed] `ideal_u` is the largest utility on the grid, not the utility at the ideal point, so the ideal-point marker is wrong when the ideal is outside the window
- **Where:** `plots.py:1739` (`"ideal_u": float(max_u)`); `r/R/functions.R:485` (`ideal_u = max_u`); read at `utility_surface_canvas.js:287-289`. Decision: Q13 (a computed quantity that should come from the core).
- **What:** the marker is placed at `(ideal_x, ideal_u, ideal_y)` where `ideal_u` is the grid maximum. When the ideal lies inside the window the value is close to the true peak (within the grid step; at the default 60 points the grid has no point at (0, 0), so the "peak" is -0.0052 where the true peak is 0). When it lies outside the window the marker is placed outside the plotted box and at the height of the nearest edge.
- **Failure scenario:** `$S7B/surf.py` and `surf.R`: `plot_utility_surface(10, 0)` with the default window (-3, 3): `ideal_x` 10, `ideal_u` -49.0026, true utility at the ideal 0, identical in both languages. The JS draws the marker at x = 10 on a box that ends at 3 (by reading; not rendered).
- **Suggested fix:** compute the utility at the ideal point with `distance_to_utility(0, loss)` and clip or hide the marker when the ideal is outside the window.
- **Also affects:** slice 7c (marker drawing).

### S07b-010 [P2, confirmed] `plot_utility_surface` validates differently in R and Python, and a flat surface gives different ring levels
- **Where:** R `functions.R:440-447` (`stopifnot`) against Python `plots.py:1698-1730` (no validation); levels R `functions.R:472-474` against Python `plots.py:1722-1725`.
- **What:** R rejects `n_levels < 1`, `resolution < 4`, `xlim[1] >= xlim[2]` and `axis_labels` shorter than 2, with messages such as "n_levels >= 1L is not TRUE" (not what was entered or how to fix it). Python accepts or fails in other ways. For a surface with no variation R gives all levels equal to `min_u`; Python gives levels above the whole data range.
- **Failure scenario:** `$S7B/surf.py` against `surf.R`: `n_levels=0` Python OK with `level_values = []`, R error; `resolution=1` Python `ZeroDivisionError`, R error; `resolution=0` Python `ValueError: min() arg is an empty sequence`; `xlim=(3,-3)` Python OK with a mirrored mesh, R error; `xlim=(1,1)` Python OK (all `xvals` equal), R error; `axis_labels=("a",)` Python `IndexError`, R error; `resolution=2.5` Python `TypeError`; non-string `title` accepted by both. Flat surface (`threshold` loss with `threshold = 100`): R levels `0,0,0,0,0`, Python `0.1667 ... 0.8333` while the data range is 0 to 0. The grid itself and the levels agree for ordinary input.
- **Suggested fix:** one validation function with the same checks and end-user messages in both languages; use `min_u` for every level when the range is 0 (or send no levels).
- **Also affects:** slice 7c (a degenerate range in the mesh and ring code).

### S07b-011 [P2, confirmed] Voters are not checked: a NaN voter makes Python's axis `NaN`, and an odd-length voter vector gives Python unequal x and y lists
- **Where:** `plots.py:91-99, 949-958`; `competition_canvas.R:24-28, 173-176, 537-550` (`.padded_range` uses `na.rm = TRUE`). Known: S06d-009, S05b-009, S05a-001; this adds instances.
- **What:** neither language checks `voters` for finite values or an even length in the competition canvas. The two languages then handle bad values differently.
- **Failure scenario:** `$S7B/nanvoters.py` and `nanvoters.R`: voters `[NaN, 0, 1, 1, 2, 0]`: Python `xlim = [NaN, NaN]` and bare `NaN` in the payload (the axes cannot be drawn); R drops the NaN when computing the range (`xlim = [-0.5, 2.5]`) and writes `null` for the voter. With `compute_ic = TRUE` both stop with the core's message. Voters `[0, 0, 1, 1, 2]` (odd length): Python `voters_x = [0, 1, 2]`, `voters_y = [0, 1]` and `compute_ic` raises a raw `IndexError: list index out of range`; R drops the last value (`[0, 1]` and `[0, 1]`). 1D: a NaN or Inf voter is accepted with `compute_winset = TRUE` in both (S05b-009); with Inf Python gives `xlim = [-inf, inf]` and R `[null, null]`.
- **Suggested fix:** check length parity and finiteness once, in both languages, with an end-user message (what was entered and the expected shape).
- **Also affects:** S06d-009.

### S07b-012 [P2, confirmed] The axis range uses an absolute minimum padding and always includes the origin; the engine's bounds are neither used nor shown
- **Where:** `plots.py:91-99`; `r/R/spatial_voting_canvas.R:24-33`; used at `competition_canvas.R:176, 549-550`, `plots.py:574, 957-958`. Decision: Q10 (principle: no margins in absolute units).
- **What:** `pad = max(range * 0.12, 0.5)` and the range is then widened to include 0. On a scale such as 0 to 0.01 the 0.5 padding makes the data fill a tiny part of the plot; on a scale of 500 to 600 the plot starts at 0. The Voronoi box (`competition_canvas.R:692`, `plots.py:1130`) is this same range, so the cells extend to the padded range. The plot range is computed again from the data and never from the bounds the engine used (the engine's bounds are not in the trace yet; Q10 Implies lists adding them).
- **Failure scenario:** voters and competitors within 0.001 to 0.002: `xlim` is about `[-0.499, 0.502]` (the data take 0.1% of the width). This follows from the formula (computed by hand; both functions are identical in the two languages, the static plots share them, slice 7a).
- **Suggested fix:** once the trace records its bounds (Q10), take the axis range from them; until then use a relative padding and make "include the origin" an option.
- **Also affects:** slice 7a (static plots use the same functions), Q10 work in the trace.

### S07b-013 [P2, confirmed] The two bindings expose different functions and defaults for saving, loading and sizing
- **Where:** R `NAMESPACE:8, 53, 77, 89` against Python `__init__.py:134-137`; sizes `competition_canvas.R:324-332, 759-767`, `plots.py:736-737, 1263-1264`, utility `functions.R:437-439`, `plots.py:1678-1679`.
- **What:** (a) R has `save_competition_canvas(widget, path)` and no `save_utility_surface`; Python has `save_utility_surface` and no `save_competition_canvas` (it writes the file through `payload_path=` instead). (b) R returns a widget, Python returns an HTML string for the competition animation and a dict for the surface, and `load_competition_canvas` returns a widget in R and HTML in Python. (c) A 1D animation defaults to 900 by 400 in R and 900 by 800 in Python (verified: a Python load of the R-saved 1D file gives a `#competition-canvas` of 900 by 800); the surface defaults to the htmlwidgets size (100% width, 400 high) in R and 700 by 580 in Python. (d) An R widget created with `width = "100%"` saves `"width":"100%"`, and Python's loader then fails with `ValueError: invalid literal for int() with base 10: '100%'` (verified, `$S7B/misc.R` and `misc.py`).
- **Failure scenario:** code that saves and loads the same run in both languages needs different calls and sizes the same run differently; (d) cannot be loaded in Python at all.
- **Suggested fix:** list the intended differences in the docs and make the 1D default and the string width case behave the same.
- **Also affects:** S06d-008, S06d-013.

### S07b-014 [P2, confirmed] Saved files: where S06d-007, -008, -013 and -021 come from, and what a fix has to cover
- **Where:** `plots.py:532` (`json.dumps(envelope)`, `allow_nan` left at its default) and `plots.py:719` (the NaN enters here: `float(out_lo[0])` of the C API's NaN for an empty winset); R `competition_canvas.R:308-309` (same NaN), `:797-798, 801` (`write_json(..., auto_unbox = TRUE, digits = NA)`), `:830-831`; the loaders `:822-833`, `plots.py:1254-1264`. Known IDs: S06d-007, S06d-008, S06d-013, S06d-021.
- **What:** Stage 6 saw the symptoms. The causes are: (1) Python leaves `allow_nan=True`, so `NaN` goes into the file; R's jsonlite writes `"NaN"` as a string by default (`na = "string"`) and the htmlwidget page writes `null`; the JS therefore has to accept `NaN`, `"NaN"` and `null`. (2) R's `write_json` writes an R `NULL` as `{}` (default `null = "list"`), so the default size becomes `{}` and the loader's `!is.null(width)` check passes it on. (3) `digits = NA` is jsonlite's 15 significant digits.
- **Failure scenario:** verified again in `$S7B/xload.R`: R loading the Python-saved 1D empty-winset file fails with "lexical error: invalid char in json text ... "lo": NaN"; the R-saved file (`"lo":"NaN"`) loads in Python; the R file saved with the default size has `"width":{},"height":{}` and rendering the reloaded widget fails with "missing value where TRUE/FALSE needed". The planned fix in S06d-007 ("write `null` in both") needs `allow_nan=False` in Python after replacing NaN with `None` (Python's `json.dumps` would otherwise still write `NaN`), `na = "null"` and `null = "null"` in R's `write_json`, and a JS reader for `null` (slice 7d). `version` is written as `"1"` and never read, and the envelope has no field naming the payload layout (1D legacy fields against `overlays_frames`), so a file from an older layout cannot be told apart.
- **Suggested fix:** as in the failure scenario; write the version as a number and refuse unknown values.
- **Also affects:** website (if it writes `.scsview`).

### S07b-015 [P3, confirmed] Name logic has drifted: `hunter_sticker`, more than 26 duplicates, duplicate user names
- **Where:** `competition_canvas.R:9-36`; `plots.py:102-126`.
- **What:** Python uses `str.title()` and R uses upper-case of the first letter only, and Python builds the suffix with `chr(65 + idx)` while R uses `LETTERS[...]`.
- **Failure scenario:** `$S7B/names.py` and `names.R`: kind `hunter_sticker` gives "Hunter_Sticker" in Python and "Hunter_sticker" in R (the kind is being removed under Q8, so this goes away with it). Thirty competitors of one kind: Python "Sticker [", "Sticker \\", "Sticker ]", "Sticker ^"; R "Sticker NA" four times. User names are annotated as `name (Kind)` without checking for duplicates, so two competitors named "A" of the same kind are indistinguishable. Empty names give " (Hunter)". Everything else (one kind, repeated kinds, all four live kinds, non-ASCII) is identical.
- **Suggested fix:** one rule for suffixes beyond Z (for example numbers), and check user names for duplicates and emptiness.
- **Also affects:** none.

### S07b-016 [P3, confirmed] Documentation does not match the code
- **Where:** R `competition_canvas.R:345, 380` and `plots.py:766, 769-770, 806`; `docs/architecture/canvas_overlay_schema.md`; `competition_canvas_widget.md`.
- **What:** (a) `ic_max_curves` is documented as default 2000 in both languages; the code default is 5000 (known from S06d-011). (b) The R text says the title is "currently not drawn on canvas"; the JS draws it (`competition_canvas.js:1110-1115, 1456-1461`). (c) The Python docstring says the trace "Must be 2D" (1D is supported) and that names default to "Competitor 1, ..." (they default to strategy names). (d) The 1D path does not use `ic_max_curves`, `winset_k`, `winset_num_samples`, `winset_max`, `winset_dist_config` or `compute_voronoi`, and the docs do not say so (S06d-011, S06d-012). (e) The schema document: see "Schema against code".
- **Suggested fix:** correct the text; state which options 1D ignores.
- **Also affects:** none.

### S07b-017 [P3, confirmed] Dead code, unused parameters, repeated blocks, and the one `.Call` without `PACKAGE`
- **Where:** R `competition_canvas.R:306` (the only `.Call` in the file without `PACKAGE =`; it works because the symbol is unique), `:566, 627` (`if (is.null(...)) ... <- make_dist_config()` can never run, because the value was set from the trace at 450-452), `:621-622` (`ws_competitor_indices` is never used), `:157, 492` and `plots.py:554, 907` (`ic_max_curves` is passed to the 1D builder and not used), `plots.py:712` (`import math` unused), `:609-611, 974-975, 1028-1029` (same unreachable defaults), `plots.py:1137` onwards (a second copy of the Voronoi unpacking that R has in C).
- **What:** the seat-holder rule (`seats > 0`, final `seat_share > 0`) is written six times in each language (IC, winset and `seat_holder_indices`, for 1D and 2D). The 1D and 2D builders repeat about 250 lines of each other. R and Python each hold their own copy of the whole payload logic (about 860 lines and 700 lines), so the two have already drifted (S07b-005, -015, -008).
- **Suggested fix:** one helper for the per-frame seat holders and one for the common payload fields in each language; delete the unreachable defaults.
- **Also affects:** the website's third copy (Stage 8).

## Computed in the plotting layer (Q13)
| Where | What is computed | Status: Implies list / allowed (which allowance) / new (finding ID) |
|---|---|---|
| R `competition_canvas.R:437-452`, Python `plots.py:862-868` | Chooses the trace's `dist_config` as the default for indifference curves, winsets and Voronoi | Allowed: passes the run's own metric to the core |
| R `:606-610`, Python `:1011-1017` | Indifference curves | Core (`ic_polygon_2d`); no local circle in my slice |
| R `:664-670`, Python `:1073-1102` | Winsets | Core (`scs_winset_2d_export_boundary`); emptiness is polygon level (S06d-006, Q5) |
| R `:698-704`, Python `:1137-1141` | Voronoi cells | Core; box is the plot range (S07b-012) |
| R `:188-190`, Python `:585-592` | 1D centroid (mean) and median of voters | New: S07b-008 |
| R `:24-33`, Python `:91-99` | Axis range (padding 12%, minimum 0.5, origin included) | Allowed (coordinate transform), but absolute-unit padding: S07b-012 |
| R `:475-486`, Python `:890-900` | Trail length from the number of rounds | Allowed (a drawing parameter) |
| R `:217, 256, 297`, Python `:620, 650, 693` | Seat holders from seat totals and final seat shares | Allowed: reads core output; the final-frame source is S07b-001 |
| R `:501-506`, Python `:917-920` | "Euclidean with uniform weights" test for Voronoi | Allowed: checks the trace's configuration, no distance computed |
| Python `plots.py:1722-1725`, R `functions.R:472-474` | Ring levels `min_u + range * k / (n + 1)` | Allowed: Q13 says the ring levels are fixed in the payload by R and Python; flat-surface case S07b-010 |
| Python `plots.py:1714-1719`, R `functions.R:456-463` | Surface values by one `calculate_distance` and `distance_to_utility` call per grid point | Allowed: every value comes from the core |
| Python `plots.py:1739`, R `functions.R:485` | `ideal_u` as the grid maximum | New: S07b-009 |
| Payload (absent) | Per-frame "Centroid dist." and "Median dist." averages | Implies list (Q13): the payload has no such field yet; the panel still computes them (S06d-004) |
| Payload (absent) | Utility-surface rings | Implies list (Q13): not sent; the JS marching squares remains |

## R/Python payload differences
| Field or behaviour | R | Python | Finding ID, known ID, or why it is not a defect |
|---|---|---|---|
| Competition payload, 2D and 1D, 1 to 3 competitors, 1 to 6 voters, 0 to 3 rounds (9 scenarios) | same | same | Compared field by field and type by type with `$S7B/cmp.py`: all numbers equal within 1e-9, except the rows below |
| One-element vectors (one voter, one competitor, one round) | arrays | arrays | No S06c-001 problem in the competition payload (`as.list` everywhere); scenarios s2 and s5 |
| `level_values` of `plot_utility_surface` with `n_levels = 1` | bare number | array | S06c-001 (R `functions.R:485`); confirmed `"level_values":-9.00258546394714` |
| `overlays_static` when there are no overlays (2D) | absent | `null` | S06d-018 |
| Empty frame inside `overlays_frames` | `[]` | `{}` | S07b-005 |
| 1D empty winset `lo`, `hi` | widget `null`, file `"NaN"` | `NaN` | S06d-007; sources S07b-014 |
| Frame labels with zero rounds | `"Round "`, `"Final"` | `"Final"` | S06d-010 |
| Size defaults (1D animation, surface) | 900 x 400; 100% x 400 | 900 x 800; 700 x 580 | S07b-013 |
| Strategy-kind names | `Hunter_sticker`, "NA" after 26 | `Hunter_Sticker`, `[` after 26 | S07b-015 |
| `winset_k` | `"simple"` or integer >= 1 | `-1` or integer | Language convention used across both APIs; not a defect (documented); invalid values give different messages (Python `ValueError: invalid literal ...` for `"simple"`, `None`) |
| Voter NaN and odd length | range from finite values; last value dropped | range `NaN`; unequal lists | S07b-011 |
| `title` that is not a string | accepted | `TypeError` (animation), `str()` (surface) | S07b-002 |
| Text inside `<script>` | `<\/` escaped | not escaped | S07b-002 |
| 1D centroid with zero voters | `NaN` (`null`) | `0.0` | S07b-008 |
| `trail` argument | `match.arg` (partial matches such as `"f"` accepted) | exact match | Not a defect; messages differ, both name the options |
| `trace` not a trace | clear error | `AttributeError: 'NoneType' object has no attribute 'dims'` | S06c-002 type of drift; P3, listed here only |
| `dim_names = "Guns"` | one name | `['G','u','n','s']` | Part of S07b-011 type of missing validation; no length check in either language |
| Saved file digits | 15 | 17 | S06d-021 |
| Default surface validation and flat-surface levels | `stopifnot` errors; all levels equal | none or raw errors; levels above range | S07b-010 |
| `voters` matrix layout | column by column | row by row | S05a-001, S06b-003 |

## Schema against code
"Read by JS" is from a text search of `r/inst/htmlwidgets/competition_canvas.js` for the field name (slice 7d verifies what the code does with it). The fields in the first block belong to the payload but are not described in either contract document; the documents describe only the overlay fields.

| Field | In the schema document | Sent by R | Sent by Python | Read by JS | Note |
|---|---|---|---|---|---|
| `voters_x`, `voters_y`, `voter_color` | no | yes (array, array, string) | yes | yes | `voters_y` absent in 1D |
| `xlim`, `ylim` | no | yes (`ylim` 2D only) | yes | yes | origin always included, S07b-012 |
| `dim_names` | no | yes (1 element in 1D, as given in 2D) | yes | yes | length not checked, S07b-011 |
| `rounds` | yes ("same length as `rounds`") | yes | yes | yes | one extra label with zero rounds in R (S06d-010) |
| `positions` | no | yes | yes | yes | last frame is the post-move state, S07b-001 |
| `competitor_names`, `competitor_colors` | no | yes | yes | yes | colours repeat after 8, S07b-007 |
| `vote_shares` | no | yes | yes | yes | last frame stale, S07b-001 |
| `trail`, `trail_length`, `title` | no | yes | yes | yes | |
| `seat_holder_indices` | no | yes | yes | yes | last frame stale, S07b-001 |
| `n_dims` | no | 1D only | 1D only | yes | absent in 2D; the JS treats absence as 2D |
| `overlays_static` | yes | absent when empty | `null` when empty in 2D | yes | S06d-018 |
| `overlays_static.centroid`, `.marginal_median` | yes | yes (`x`, `y`) | yes | yes | 1D: `x` only (not in the document) |
| `overlays_static.geometric_mean` | no | yes | yes | yes | sent and read, not in the document |
| `overlays_static.pareto_set.polygon` | yes ("closed ring, CCW") | yes (pairs, as `convex_hull_2d` returns them) | yes | yes | closure and orientation are not enforced by the builders |
| `overlays_static.yolk`, `.heart`, `.uncovered_set`, `.core` | yes | no (the builders reject the key: "Unknown overlay key") | no | JS has no branch except through the generic keys | document lists four overlays no builder can send (Yolk to be removed, Q14; Heart withdrawn, Q1) |
| `overlays_frames` | yes (one entry per frame) | 2D only; absent when nothing to send | 2D only | yes | 1D never sends it |
| `overlays_frames[i].indifference_curves[].candidate`, `.curves[].ring` | yes | yes | yes | yes | one entry per seat holder, not "per candidate" as the document says |
| `overlays_frames[i].winsets[].candidate`, `.polygons[].ring`, `.hole` | yes | yes | yes | yes | entries for empty winsets are left out; holes and several pieces pass through unchanged |
| `overlays_frames[i].candidate_regions[]` | yes | yes (`hole` always false) | yes | yes | empty cells left out (Q7 case S06d-005) |
| `indifference_curves`, `ic_competitor_indices` (top level) | no | 1D only | 1D only | yes (legacy branch) | the only way 1D indifference curves travel; each curve is `[lo, hi]` |
| `winset_intervals_1d` | no | 1D only (`lo`, `hi`, `competitor_idx`) | 1D only | yes | NaN for empty, S06d-007; `winset_k` ignored (S06d-012) |
| `winsets`, `voronoi_cells` (top level) | no | never | never | yes (legacy branches, lines 43-110) | no builder sends them any more |
| `theme_colors` | no | no | no | no | not part of this payload |
| Surface: `xvals`, `yvals`, `z`, `ideal_x`, `ideal_y`, `ideal_u`, `min_u`, `max_u`, `level_values`, `axis_labels`, `title` | not covered by either document (the JS header lists them) | yes | yes (plus `_width`, `_height`, `_type`, which are removed before the page) | yes | `level_values` bare in R for 1 level; `title` null when absent in both |

## Tool leads checked
- **Frames and rounds** → S07b-001 (final frame); 0 rounds: S06d-010 (known); 1 and 2 rounds: correct and equal in both languages (`$S7B/frames.py`, scenarios s1, s2, s6); a run that stops early: the builders use `dims()`, which counts the rounds actually recorded (`scs_api.cpp` reads `rounds.size()`), by reading; 1-based against 0-based loops: no off-by-one (R subtracts 1 in the accessor).
- **Overlays per frame** → indifference curves, winsets and Voronoi use the seat holder of the same round with the trace's metric (verified by equal payloads and by reading); limits: S07b-003 and S06d-011; a failure in one frame is not swallowed (no `tryCatch` that returns `NULL`, no bare `except` except `plots.py:520`, which only falls back to the version string "unknown"); empty winset and empty Voronoi cell are dropped silently (Q5, Q7: S06d-005, S06d-006).
- **The 1D path** → `winset_k` ignored: S06d-012 (known; the 1D builder does not receive it, R `:154-159`, Python `:535-557`); NaN source: S07b-014; unchecked voters: S07b-011 and S05b-009; no limit: S06d-011.
- **One-element vectors (S06c-001)** → competition: protected, no finding (all fields built with `as.list`; verified one voter, one competitor, one round, 1D and 2D); `candidate`, `competitor_idx` and the strings are scalars by design in both languages; surface: `level_values` only (known).
- **Save and load** → S07b-014 and S07b-013; overwrite: both overwrite silently, a missing directory gives a raw error in both; encoding: Python writes ASCII (`json.dumps` default), R writes UTF-8, both read as UTF-8, non-ASCII names round-trip; a file from an older version: no version check (S06d-013); `allow_nan`: S07b-014; rounding: S06d-021.
- **Computing instead of drawing** → table above; Q10: S07b-012; grid orientation: x-major in both languages and in the JS, no finding; default loss: both functions set the loss explicitly (`quadratic` for the surface, linear for the curves), so S05a-008 does not reach this slice.
- **Duplicated logic** → S07b-017: overlay serialisation, ring conversion, per-frame builder, names, 1D and 2D builders, trail length, seat-holder rule exist in both languages; drift found in S07b-005, -008, -015; the website copy is for Stage 8.
- **Schema against code** → the table above.
- **`r/R/competition_canvas.R:306`** → S07b-017 (P3; works).
- **Names** → S07b-015.
- **Size and speed** → S07b-003 (winset), S07b-004 (R JSON), and the numbers in those findings; plain, Voronoi and surface builds are fast (surface at 200 x 200 takes 0.19 s in Python and 0.08 s in R).
- **Text placed in the page** → S07b-002; titles and names also reach the canvas only as drawn text in the places I read (slice 7d checks `innerHTML`).
- **Yolk (Q14)** → the schema document still lists `yolk` and `heart` as overlay keys; no builder in my slice sends them.

## Open questions
1. **Final frame.** Should the last frame be an election at the final positions (its own vote shares, seats and seat holders), or only a picture of where competitors ended up (no shares)? S07b-001 describes the problem; the answer decides whether the change is in the engine/trace accessors or only in the bindings and the JS.
2. **Competition and `theme = "bw"`.** Is `bw` meant to work for competitors (S07b-006), and what should 9 or more competitors look like (S07b-007)?
3. **Python return type.** Is it intended that Python returns an HTML string and R a widget, and that Python has no `save_competition_canvas` (S07b-013)? Parity rules say the function names should match.
4. **1D markers.** Is a 1D centroid and median computed in the binding acceptable, or should the core provide them (S07b-008, Q13)?

## Out-of-slice notes
- `r/src/*.o` and `r/src/socialchoicelab.so` are present in the working tree next to the tracked sources (they do not appear in `git ls-files r/src`); check that `.gitignore` covers them.
- `r/R/spatial_voting_canvas.R:10-17` (`.flat_to_xy`) silently drops the last value of an odd-length vector; Python keeps it in `voters_x` (slice 7a).
- Slice 7d: the JS has legacy branches for top-level `winsets` and `voronoi_cells` (`competition_canvas.js:43-110`) that no builder sends; the 1D indifference curves travel only through the other legacy branch.
- The static plot functions call the same `_range_with_origin` and `_padded_range`, so S07b-012 applies to slice 7a's figures too.
