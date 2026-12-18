# Stage 09c: architecture and development documents

Coordinator note (review session, 2026-12-18): the one P1 finding (S09c-001) was re-checked and holds. It has a note below.

Model / effort: Haiku 5.5, medium   Commit: cd45c04   Files reviewed: 15 documents read in full (about 4,000 lines); 3 Stage 8 documents checked for links and names only (about 245 lines)

Not read (if any): `application_service_layer.md`, `hosted_mvp_design.md` and `nontechnical_mvp_design.md` were checked for links and names only, as Stage 9c requires. I read their link rows in `doc_links.tsv` and the lines around them, not the whole text. Their false statements belong to S08-028.

## Summary

- 21 findings: 1 P1, 7 P2, 13 P3. No P0.
- P1: `canvas_overlay_schema.md` gives an R and Python example that calls three helper functions that do not exist, and passes a `yolk` overlay that both bindings reject (S09c-001).
- Most important P2s: the Design_Document still says the tie-break default is `kRandom` (Q3 contradicts this), labels built parts as "planned", and names binding files that are not in the repository. The rendering-backend evaluation contradicts itself. The Git reference tells the reader to create phase tags that do not exist.
- Many other document-against-code problems were already decided or known (Q1, Q3, Q14, Q16, Q17, Stage 1 section 6), and are not reported again. See "Prepared checks" and "Leads checked".

## Contracts this layer provides

- `reset_for_run(master_seed, run_index)` exists (`include/socialchoicelab/core/rng/stream_manager.h:137`). `stream_manager_design.md` items C2, C3 and C5 are implemented: that header has no `mutex`, no `mutable`, and only the non-const `get_stream` (line 96).
- The two canvas JavaScript files shared by R and Python are byte-identical (`r/inst/htmlwidgets/competition_canvas.js` and `python/src/socialchoicelab/competition_canvas.js`; same for `scs_canvas_core.js`).
- Plotly is absent from `r/DESCRIPTION` and `python/pyproject.toml`, as `rendering_consolidation_evaluation.md` says.
- The three layer names in `visualization_design.md` (`layer_ic`, `layer_preferred_regions`, `layer_winset` and the others it lists as implemented) exist in both R and Python. Also `scl_palette`, `scl_theme_colors` and `save_plot` exist in both.
- Every C API call in the `c_api_design.md` usage example (lines 556 to 602) matches the declaration in `include/scs_api.h`, including argument order and buffer units.
- The `socialchoicelab_geometry` interface target and `find_package(CGAL REQUIRED)` are as `geometry_design.md` section 14 says.
- `DistanceSpeedTest` and `PerformanceComparisonTest` carry the `benchmark` label (`CMakeLists.txt:126-127`).
- `./lint.sh [--strict] [format|lint|both] [target]`, `./scripts/setup-build.sh [Debug|Release]`, `./scripts/end-of-session.sh [--no-push]` and `./scripts/end-of-milestone.sh TAG` accept the arguments `DEVELOPMENT.md` and `Git_Reference.md` give them.

## Findings

### S09c-001 [P1, confirmed] The R and Python overlay example calls functions that do not exist and passes a yolk overlay that both bindings reject
- **Where:** `docs/architecture/canvas_overlay_schema.md:151-153` (R) and `:164-166` (Python). Decision: Q14 covers only the `yolk` line (line 152 and 165); the three helper names are not decided.
- **What:** The example calls `compute_centroid(voters)`, `compute_yolk(voters)` and `compute_pareto_set(voters)`. No definition of any of the three exists in the repository (a search of the whole tree finds them only in this document). The helpers the R documentation names are `centroid_2d` (`r/R/geometry.R:237`), `marginal_median_2d` (`r/R/geometry.R:217`), `geometric_mean_2d` (`r/R/geometry.R:258`) and `convex_hull_2d` (`r/R/functions.R:277`), as `r/R/competition_canvas.R:352-360` says. The overlay serialiser accepts only `centroid`, `marginal_median`, `geometric_mean` and `pareto_set`, and stops on anything else: `r/R/competition_canvas.R:63` (`stop("Unknown overlay key: ...")`), and `python/src/socialchoicelab/plots.py:314` (`ValueError`).
- **Failure scenario:** A user copies the R example. It stops at `compute_centroid`, which is not defined. After the helper is fixed, `yolk = ...` still stops with "Unknown overlay key: 'yolk'".
- **Suggested fix:** Rewrite the example with `centroid_2d`, `marginal_median_2d` and `convex_hull_2d`, and remove the `yolk` line. Do not show a yolk overlay until Q14 is carried out.
- **Also affects:** Python example at lines 160-168 (same fix). `canvas_overlay_schema.md:88` lists yolk as a flat-field overlay.
- **Coordinator note (review session, 2026-12-18):** confirmed by reading and by search. `canvas_overlay_schema.md:151-153` and `:164-166` call `compute_centroid`, `compute_yolk` and `compute_pareto_set`. None of the three names appears in any `.py`, `.R`, `.h`, `.cpp`, `.c` or `.js` file or in `r/NAMESPACE`, so the first line of the example stops with "could not find function" in R and `NameError` in Python. The real functions are `centroid_2d` and `convex_hull_2d`. A `yolk` key is refused by both languages (`competition_canvas.R:63`, `plots.py:312-316`); that part is Q14. The reach is a design document, not a user guide.

### S09c-002 [P2, confirmed] The overlay key vocabulary and toggle table present keys the bindings reject as current
- **Where:** `docs/architecture/canvas_overlay_schema.md:42-74` (static keys `yolk`, `heart`, `uncovered_set`, `core`), `:186-197` (toggle table, with a toggle for each). Decision: Q1 (`heart`), Q14 (`yolk`). `uncovered_set` and `core` are not decided.
- **What:** The R and Python serialisers accept only `centroid`, `marginal_median`, `geometric_mean` and `pareto_set` (`r/R/competition_canvas.R:41-63`; `plots.py:289-316`). A static `heart`, `uncovered_set`, `core` or `yolk` key is rejected. The document presents these as the vocabulary and the toggles of the current player. Its own implementation order says they are planned (`canvas_overlay_schema.md:238-239`).
- **Failure scenario:** A developer builds a toggle or payload for `uncovered_set` on the strength of this table. The R and Python layers reject the key, so the feature never reaches the player.
- **Suggested fix:** Mark `uncovered_set` and `core` as planned in the vocabulary and the toggle table, and remove `yolk` and `heart` as Q1 and Q14 require.
- **Also affects:** JavaScript `competition_canvas.js` toggles (Stage 7 scope).

### S09c-003 [P2, confirmed] The Design Document gives `kRandom` as the tie-break default (Q3 changes this)
- **Where:** `docs/architecture/Design_Document.md:76-77` ("Default is `kRandom`; tests use `kSmallestIndex` explicitly."). Decision: Q3 ("Reviewers should report any `kRandom` default, or any doc that calls random the default, as a defect"). This is an instance Q3's Implies list did not name; Stage 1 section 6 item 7 names only `aggregation_design.md`.
- **What:** The line states the current C++ default. Under Q3 the default becomes `kSmallestIndex` at every layer (`plurality.h:70` and the other entries in Q3's Implies list). So the line describes behaviour that the owner has rejected, and it is not the intended default. Classed P2 because the code still matches the line today; it becomes false when the Q3 change lands.
- **Failure scenario:** A reader of the Design Document expects random tie-breaking by default and builds a simulation on that, or keeps the `kRandom` default after the Q3 change because the document says it is correct.
- **Suggested fix:** Change the line to say the default is `kSmallestIndex` once Q3 is carried out, and remove the statement that tests pass `kSmallestIndex` explicitly.
- **Also affects:** `aggregation_design.md:84-87` (Stage 1 section 6 item 7, already known).

### S09c-004 [P2, confirmed] The Design Document calls built parts "planned, not yet built"
- **Where:** `docs/architecture/Design_Document.md:98-110`: section 6 "Outcome Concepts *(planned, not yet built)*" (line 98) lists Copeland, Strong Point, Heart, Yolk and Uncovered sets; section 7 "Simulation Engines ... *(planned, not yet built)*" (line 101) lists adaptive candidates and the experiment runner; section 8 "FFI & Interfaces *(planned, not yet built)*" (line 105) lists c_api, python and r. Decision: Q1 for the Heart entry (line 99).
- **What:** Section 3 of the same document marks copeland, yolk, uncovered-set and heart as implemented (lines 59-63). The code exists: `include/socialchoicelab/geometry/copeland.h`, `yolk.h`, `uncovered_set.h`, `heart.h`; `include/socialchoicelab/competition/engine.h` and `experiment_runner.h`; `include/scs_api.h`; `r/src/init.c`; `python/src/socialchoicelab/_loader.py`. Sections 6 to 8 describe the same built code as future work.
- **Failure scenario:** A new contributor reads section 7 and writes a second experiment runner, because the document says none exists.
- **Suggested fix:** Change the three headings to the current state and remove the Heart entry (Q1).
- **Also affects:** none beyond this document.

### S09c-005 [P2, confirmed] The Design Document names three binding files that are not in the repository
- **Where:** `docs/architecture/Design_Document.md:126` (`r/src/scs_bindings.c`), `:133` (`python/socialchoicelab/_bindings.py`, `python/socialchoicelab/scs_api.h`). Prepared check: `doc_path_mentions.tsv` rows 126 and 133 (MISSING).
- **What:** `r/src/scs_bindings.c` does not exist; the R C glue is in `r/src/*.c` (`init.c`, `functions.c`, and others). The Python package is `python/src/socialchoicelab/` (not `python/socialchoicelab/`). Its cffi loader is `python/src/socialchoicelab/_loader.py`, not `_bindings.py`. `scs_api.h` is at `include/scs_api.h`, not in the Python package.
- **Failure scenario:** A reader following the layout looks for `_bindings.py` or `scs_bindings.c` and does not find them.
- **Suggested fix:** Replace the three paths with the current files.
- **Also affects:** `competition_plan.md:498` (Stage 9a) names `r/src/scs_bindings.c` too.

### S09c-006 [P2, confirmed] The rendering evaluation says the migration is done and also that the decision is still open
- **Where:** `docs/architecture/rendering_consolidation_evaluation.md:3` and `:11-18` (status: "Migration complete ... Plotly is removed"; "Adopted: Full migration"). Against it: `:262-297` (Phase 1 spike, "After 0.3.0 ... The spike does not block any current milestone") and `:301-307` (decision record, "To be filled in after the Phase 1 spike is complete", empty table).
- **What:** The status and decision sections say the migration is adopted and complete. The evaluation plan still treats the spike and its go/no-go gate as future, and the decision record is empty. The code agrees with the status: `plotly` is absent from `r/DESCRIPTION` and `python/pyproject.toml`, and `finalize_plot` is not defined anywhere in the code.
- **Failure scenario:** A reader cannot tell whether a Plotly-or-Canvas decision is open. A session might start the Phase 1 spike for a migration that is already finished.
- **Suggested fix:** Either fill the decision record with the 2026 adoption and mark the spike as superseded, or mark the document as historical and remove the spike plan.
- **Also affects:** none.

### S09c-007 [P2, confirmed] The Git reference tells the reader to create phase tags that do not exist
- **Where:** `docs/development/Git_Reference.md:105-116` (creates `phase-0`, `phase-1`, `phase-2`; "For the current state (Phases 0–2 done), run these once", then `git push origin --tags`), and `:189-194` ("Add the three phase tags above").
- **What:** The repository has two tags, `v0.2.0` (2026-03-08) and `v0.3.0` (2026-03-18) (`git_tags.txt`). No `phase-*` tag exists. The steps would tag the current commit with names that say phases 0 to 2 were finished at that point, and `git push origin --tags` would publish them.
- **Failure scenario:** The owner follows the one-time setup on a new machine or after a reset. The steps create three misleading tags on HEAD and push them to GitHub.
- **Suggested fix:** Remove the phase-tag steps (lines 105-116 and 194), and point the reader to `v0.2.0` and `v0.3.0` for milestones.
- **Also affects:** none.

### S09c-008 [P2, confirmed] The developer guide gives the wrong GoogleTest version
- **Where:** `docs/development/DEVELOPMENT.md:169` ("Dependencies (GTest 1.14, Eigen 3.4, Clang 17+, GCC 13+)").
- **What:** `CMakeLists.txt:21-24` fetches GoogleTest at `GIT_TAG v1.17.0`. `geometry_design.md` section 14 says the same tag is pinned. Eigen 3.4.0 (`CMakeLists.txt:37`) matches.
- **Failure scenario:** A contributor compares the tested version with the documented one, finds a mismatch, and downgrades GoogleTest to 1.14 to match the docs, which changes the test build.
- **Suggested fix:** Change `GTest 1.14` to `GTest 1.17.0 (pinned in CMakeLists.txt)`.
- **Also affects:** none.

### S09c-009 [P3, confirmed] Three documents describe the C API and geometry exposure as partial or future, though the header declares them
- **Where:** `docs/architecture/c_api_design.md:218-222` ("The current minimal milestone exposes only a subset of the eventual stable C surface"); `docs/architecture/Design_Document.md:123` ("Status: c_api minimal milestone complete"); `docs/architecture/geometry_design.md:469-470` ("c_api geometry extensions: Exposing geometry services through `scs_api.h` is a follow-on").
- **What:** `include/scs_api.h` declares the winset (`scs_winset_2d`, line 698), the uncovered-set boundary (`scs_uncovered_set_boundary_size_2d`, line 1097) and Yolk (`scs_yolk_2d`, line 1210), plus the rest of the geometry surface. The geometry exposure is not a follow-on.
- **Failure scenario:** A contributor thinks geometry is not bound through the C API and writes a second geometry wrapper.
- **Suggested fix:** Describe the C API as covering the core, geometry, aggregation and competition surfaces, and drop the "follow-on" sentence. Keep the planned items only where the header lacks them.
- **Also affects:** none.

### S09c-010 [P3, confirmed] Four links point to plan files that have moved to `docs/status/archive/`
- **Where:** `docs/architecture/c_api_design.md:222` and `:530` (`docs/status/c_api_extensions_plan.md`); `docs/architecture/geometry_design.md:6` (`../status/geometry_plan.md`) and `:456` (plain-text "geometry_plan.md open question"). Prepared check: `doc_path_mentions.tsv` rows 222 and 530 (MISSING); `doc_links.tsv` for `geometry_design.md:6` (MISSING).
- **What:** The files exist only as `docs/status/archive/c_api_extensions_plan.md` and `docs/status/archive/geometry_plan.md` (`tracked_files.txt`). The checklist and contracts that `c_api_design.md:530` points to are therefore in the archive, not at the stated path.
- **Failure scenario:** A reader following the link to the checklist gets "not found".
- **Suggested fix:** Point the four references to `docs/status/archive/...`, or state that the plans are archived.
- **Also affects:** `docs/architecture/c_api_design.md` lines 222 and 530 (C API checklist).

### S09c-011 [P3, confirmed] The visualization spec says level-set polygons repeat the first vertex, as the core export does; the core does not
- **Where:** `docs/development/visualization_design.md:116-118` ("for polygons from level sets, the first vertex is repeated at the end ... (same convention as the core boundary export)"). Against it: `include/socialchoicelab/preference/indifference/level_set.h:74` ("Closed polygon: ordered vertices (first not repeated at end)") and `docs/architecture/c_api_design.md:303` ("Sampled rings do **not** repeat the closing vertex").
- **What:** The core level-set polygon and the core winset export both leave the first vertex unrepeated. The document's claim of a shared convention is false for the core. Whether the R and Python layers repeat it when they build coordinate arrays is not checked here.
- **Failure scenario:** A developer relies on the core output already being closed, and draws or intersects an unclosed ring.
- **Suggested fix:** Say that the core rings are not closed and that the R and Python layers close them, if they do. Remove "same convention as the core boundary export".
- **Also affects:** Stage 1 section 6 item 15 (the same mismatch in `canvas_overlay_schema.md`, already known).

### S09c-012 [P3, confirmed] The visualization spec still lists a Heart layer, though the Heart is withdrawn
- **Where:** `docs/development/visualization_design.md:19` (layer 3, `layer_heart()`, "Planned") and `:170` ("`layer_heart(fig, ...)` Filled region ... Fill/line colours TBD"). Decision: Q1 (the Heart is withdrawn; "list any remaining Heart ... doc claims once, as P3 'to be removed'"). Also `:145` (dash style for Heart).
- **What:** No Heart layer exists in the code. The document still plans one. Q1's Implies list does not name this file.
- **Failure scenario:** A future session implements `layer_heart` from this spec, against Q1.
- **Suggested fix:** Remove the Heart row, the planned-layers entry and the dash-style row.
- **Also affects:** `visualization_design.md:145` (Q1).

### S09c-013 [P3, confirmed] The overlay implementation order still lists as planned a step already done
- **Where:** `docs/architecture/canvas_overlay_schema.md:232-236` ("Implementation order (planned) 1. Payload pipeline: add `overlays_static` and `overlays_frames` slots ...").
- **What:** The R payload already sets `payload$overlays_static` (`r/R/competition_canvas.R:282`), and the JavaScript reads it (`competition_canvas.js`, Stage 7 scope).
- **Failure scenario:** A session repeats the payload work, or treats the overlay pipeline as not yet built.
- **Suggested fix:** Mark step 1 as done.
- **Also affects:** none.

### S09c-014 [P3, confirmed] The rendering evaluation's "current Plotly API" examples use removed functions
- **Where:** `docs/architecture/rendering_consolidation_evaluation.md:186-191` ("The current Plotly API has a composable layer-stacking pattern: `plot_spatial_voting(scenario) |> layer_ic(voter = 1) |> layer_winset() |> layer_yolk() |> finalize_plot()`", and "`finalize_plot()` enforces z-ordering").
- **What:** The document itself says at lines 15 and 42 that `finalize_plot()` is removed. The code does not define it. The example also calls `layer_yolk()`, which Q14 removes. The words "current" and the present tense are wrong for a removed API.
- **Failure scenario:** A reader takes the example as the supported pattern.
- **Suggested fix:** Label the block as the historical Plotly API ("previously"), or delete it.
- **Also affects:** `layer_yolk` (Q14).

### S09c-015 [P3, confirmed] Two citations for the same algorithm differ between the geometry design and the code
- **Where:** `docs/architecture/geometry_design.md:483` (Winset: McKelvey (1976), "✅ Verified"); `:495-496` and `:244` (veto players: Tsebelis (2002)). Against them: `include/socialchoicelab/geometry/winset.h:44-46` (Plott (1967) and McKelvey (1979)) and `:376` (`Tsebelis (1995)` for the veto-player winset).
- **What:** The design document and the header cite different works, and different years, for the same two concepts. Stage 1 section 7 records the Tsebelis pair in its citation table, but section 6 does not list it, so it is reported here.
- **Failure scenario:** A paper that cites the code's reference (Tsebelis 1995) is checked against the design table (Tsebelis 2002) and found to disagree.
- **Suggested fix:** Give both references for each concept, or pick the one the code cites and make the design table match.
- **Also affects:** none.

### S09c-016 [P3, confirmed] The developer guide recommends WIP branches; the Git reference says not to branch
- **Where:** `docs/development/DEVELOPMENT.md:21-22` ("push a **WIP branch**: `git checkout -b wip/short-description`"), against `docs/development/Git_Reference.md:163` ("Branching | Not worth it until you have collaborators or a stable API to protect ... Revisit at c_api milestone").
- **What:** Both documents give advice on the same practice, and they disagree. The Git reference's "revisit at c_api milestone" is also stale, since the c_api milestone is tagged `v0.2.0`.
- **Failure scenario:** The owner follows one document and not the other, and the same workflow is done two different ways on two machines.
- **Suggested fix:** Decide the branch policy (see the open questions) and state it once.
- **Also affects:** none.

### S09c-017 [P3, confirmed] The stream-name list is "standard" in one document and "suggested" in another
- **Where:** `docs/development/DEVELOPMENT.md:266-277` ("All simulation randomness must come from a declared named stream. The standard names are:" then six names). Against it: `docs/architecture/stream_manager_design.md:47-48` ("Suggested stream names (different simulations may adjust)"), with the same six names.
- **What:** The competition code uses different names: `competition_init_positions` and the other `competition_*` streams (`include/socialchoicelab/competition/initialization.h:17-19`, `step_policy.h:13`, `adaptation.h:15`). The six names are defined only in the global helpers (`include/socialchoicelab/core/rng/stream_manager.h:315-330`).
- **Failure scenario:** A contributor reads "standard" and forces the competition layer to use the six names, or ignores the list because the other document calls it suggested.
- **Suggested fix:** Say which names are required (none, or the six for the global helpers) and mark the rest as examples.
- **Also affects:** `competition_design.md` stream map (lines 30-36), which is correct for the competition layer.

### S09c-018 [P3, confirmed] A style example uses a constant that Q2 removes
- **Where:** `docs/development/DEVELOPMENT.md:104` (`k_minkowski_chebyshev_cutoff` as an example of the constant naming). Decision: Q2 (remove the Chebyshev substitution). The constant is defined at `include/socialchoicelab/preference/distance/distance_functions.h:31` and used at `:167`.
- **What:** The example names a constant that will be removed.
- **Failure scenario:** After Q2 is carried out, the style example names a constant that no longer exists.
- **Suggested fix:** Use `k_default_master_seed` (`include/socialchoicelab/core/rng/prng.h:17`) as the example, or another constant that stays.
- **Also affects:** none.

### S09c-019 [P3, confirmed] The developer guide's project tree lists a folder that does not exist and omits three folders
- **Where:** `docs/development/DEVELOPMENT.md:223-235` (the tree shows `examples/` as "Reserved for future example programs", and lists only `preference/` and `core/` under `include/socialchoicelab/`).
- **What:** `examples/` does not exist in the repository. The `include/socialchoicelab/` folder also has `aggregation/`, `competition/` and `geometry/`, which the tree omits.
- **Failure scenario:** A contributor looks for the example folder, or for where geometry and aggregation headers live, and is misled.
- **Suggested fix:** Replace the tree with the current folders, or say it is partial and point to `docs/architecture/`.
- **Also affects:** none.

### S09c-020 [P3, confirmed] A table cell in the setup checklist has an unclosed code span
- **Where:** `docs/development/setup_checklist.md:13` (the CGAL row: `` `sudo apt-get install -y libcgal-dev libgmp-dev libmpfr-dev | `` with no closing backtick).
- **What:** The code span runs into the table's column separator, so the Ubuntu cell and the row break when rendered.
- **Failure scenario:** The Ubuntu install command for CGAL is not shown correctly on GitHub.
- **Suggested fix:** Close the backtick before the `|`.
- **Also affects:** none.

### S09c-021 [P3, confirmed] A link in the non-technical MVP design is an absolute path into the owner's home folder
- **Where:** `docs/architecture/nontechnical_mvp_design.md:31` (`[python/src/socialchoicelab/data/scenarios/](/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab/python/src/socialchoicelab/data/scenarios/)`). Prepared check: `doc_links.tsv` row (MISSING).
- **What:** The link points to a path on the owner's Mac. GitHub and any other machine cannot open it. The relative path `python/src/socialchoicelab/data/scenarios/` does exist.
- **Failure scenario:** A reader on GitHub follows the link and gets a 404.
- **Suggested fix:** Use the relative link `../../python/src/socialchoicelab/data/scenarios/`.
- **Also affects:** Stage 8 scope (S08 owns the false statements in this file).

## Prepared checks

- `doc_links.tsv` (rows for my files): rows that became findings: S09c-010 (`geometry_design.md:6`), S09c-021 (`nontechnical_mvp_design.md:31`). Decided work: `application_service_layer.md:4`, `hosted_mvp_design.md:5`, `nontechnical_mvp_design.md:3` (missing plan file, Q16). Dismissed: `Design_Document.md:47, 51, 69, 119`, `competition_canvas_widget.md:63`, `hosted_mvp_design.md:8, 16`, `application_service_layer.md:79` (ok); `DEVELOPMENT.md:27`, `setup_checklist.md:51, 73` (ok, anchors checked: `CONTRIBUTING.md:57` heading "Binding development (R and Python)" matches).
- `doc_path_mentions.tsv` (rows for my files): rows that became findings: S09c-005 (`Design_Document.md:126, 133`), S09c-010 (`c_api_design.md:222, 530`). Decided work: `Design_Document.md:176` (`project_log.md`, Q17), `Git_Reference.md:33` (`where_we_are.md`, Q17). Dismissed: `indifference_design.md:113` (`preference/config.h`, conditional "if we want"); `DEVELOPMENT.md:12` (`.cursor/hooks.json`, ignored by git on purpose, present on disk per `ignored_on_disk.txt`); `DEVELOPMENT.md:31, 35, 41` and `setup_checklist.md:32` (`build/`, the build output folder); `DEVELOPMENT.md:117` (`docs/architecture/README.md`, an example in the naming table, not a claim that it exists).
- `doc_code_names.tsv` (rows for my files): rows that became findings: `finalize_plot` (`rendering_consolidation_evaluation.md:191`, S09c-014), `layer_heart` (`visualization_design.md:19, 170`, S09c-012). Known: `SCS_DEFAULT_YOLK_SAMPLES` (`c_api_design.md:139`, Stage 1 section 6 item 28). Dismissed: `layer_cut_lines` (`visualization_design.md:23, 171`; planned, and the document says so); `finalize_plot` at `rendering_consolidation_evaluation.md:15, 42` (the document says it is removed); `canvas.toDataURL` (`rendering_consolidation_evaluation.md:280`; a planned spike step); `rand` (`stream_manager_design.md:39, 79`, `DEVELOPMENT.md:279`; quoted in a "do not use" rule); `scs_bindings` (`Design_Document.md:126`, S09c-005).
- `unsaved_claims.txt` (rows for my files): dismissed. `DEVELOPMENT.md:20`, `Git_Reference.md:43` and `Git_Reference.md:175` are general advice about uncommitted changes, not statements about this project's saved state.
- `names_git_vs_mac.txt`: `project_log.md` (`Design_Document.md:176`, `stream_manager_design.md:5`) and `git_reference.md` (`DEVELOPMENT.md`, `setup_checklist.md`, `Git_Reference.md`) are decided work (Q17). Dismissed: no other finding.

## Leads checked

- Each document's own status line (Draft, Implemented, Planned): `Design_Document.md` → S09c-004 and S09c-009; `c_api_design.md` → S09c-009; `geometry_design.md` → S09c-009 (the phases are accurate); `aggregation_design.md` "complete" is accurate (all headers and tests named exist); `indifference_design.md` "implemented" is accurate (`level_set.h` exists); `competition_design.md` "Layer 7 complete" is consistent with `competition/` (no finding); `stream_manager_design.md` "Adopted" and its C1 to C5 are implemented (no finding); `rendering_consolidation_evaluation.md` → S09c-006.
- Names that are not in the code (`doc_code_names.tsv`): see Prepared checks. Renamed or removed: `finalize_plot` (S09c-014). Planned: `layer_cut_lines`, `layer_heart` (S09c-012 for Heart only).
- Paths that are not in the repository: S09c-005 (binding files), S09c-010 (archived plans), S09c-021 (absolute path).
- Two documents that describe the same thing differently: tie-break default (S09c-003 against Q3 and aggregation §3, Stage 1 section 6 item 7); winset and veto citations (S09c-015); polygon closure (S09c-011, against `level_set.h:74` and `c_api_design.md:303`); branching advice (S09c-016); stream names (S09c-017). Already known: yolk centre (Stage 1 section 6 item 16), uncovered-set grid default (item 17), winset ring closure (item 15), the constant and error details in `c_api_design.md` (items 26 to 28).
- `Design_Document.md` layout against the folders: S09c-005 (files), S09c-004 (planned labels).
- `rendering_consolidation_evaluation.md`: decision record and spike (S09c-006); `finalize_plot` and `fig.write_html` (S09c-014 for `finalize_plot`; `fig.write_html` does not appear in the document, so not a lead).
- `visualization_design.md`: layers against code (all implemented layers exist in R and Python: no finding); `layer_heart` (S09c-012); `layer_yolk` and the yolk theme entries (Q14, known); the closure claim (S09c-011); the default theme `dark2` and `scl_palette` signature (match `palette.R:226, 252` and `palette.py:254, 294`).
- `DEVELOPMENT.md`, `setup_checklist.md`, `Git_Reference.md`: every command against `scripts/` and `lint.sh` (arguments match; see Contracts). Tool versions against `ci.yml` and `CMakeLists.txt`: S09c-008 (GTest). The naming table against `.cursor/rules/File-Naming-Conventions.mdc`: the table matches the rule file. Steps Q16 removes: known. Phase tags: S09c-007. Scripts that need a clean tree: out of scope (9b).
- `sample_simulation_description.md`: no library calls that could be checked. It names `reset_for_run(master_seed, run_index)`, which exists (`stream_manager.h:137`). Its "break ties at random" is a simulation specification, not a library default, so Q3 does not apply. No finding.
- `competition_design.md`: the stream map and tie rule are Q7 and Stage 1 section 6 item 36 (known). The strategy list omits `hunter_sticker` (Q8, Stage 1 section 6 item 37, known). No new finding.
- `indifference_design.md`: not a defect beyond the items above.
- The three Stage 8 documents (links and names only): missing plan file (Q16, known) in `application_service_layer.md:4`, `hosted_mvp_design.md:5`, `nontechnical_mvp_design.md:3`; absolute path in `nontechnical_mvp_design.md:31` (S09c-021). Their false statements belong to S08-028.

## Open questions

1. **Canvas overlays (S09c-002).** Should `uncovered_set` and `core` stay in the static overlay vocabulary as planned features, or be removed? Q1 and Q14 already decide `heart` and `yolk`. Options: (a) keep as planned and say so; (b) remove both until the bindings exist.
2. **Rendering evaluation (S09c-006).** Options: (a) fill the decision record now with the adoption already made, and mark the spike as superseded; (b) keep the spike, and state the status as "in progress, Plotly removed in advance".
3. **Phase tags (S09c-007).** Did the owner intend to create `phase-0` to `phase-2`? If so, which commits should they point to? If not, delete the steps. I have not checked the history for a commit that would match phase 0 to 2.
4. **Branch policy (S09c-016).** Use WIP branches (as `DEVELOPMENT.md:21-22` says) or no branches (as `Git_Reference.md:163` says)?
5. **Stream names (S09c-017).** Are the six names required for all simulations, or examples for the global helpers only?
6. **Tag date (not a finding).** `CHANGELOG.md` dates 0.3.0 as 2026-03-17 and `c_api_design.md:49` repeats that date, while the git tag `v0.3.0` is dated 2026-03-18 (`git_tags.txt`). This may be a time-zone effect on the tag. I did not change anything for it.

## Out-of-slice notes

- `nontechnical_mvp_design.md:32` says "33 scenarios", but `python/src/socialchoicelab/data/scenarios/` and `r/inst/extdata/scenarios/` each hold 34 scenario files (`dup_assets.txt`; the directory count above). This is a count, not a link or name, so it is left to Stage 8.
- `competition_canvas.js:47-53` reads the Voronoi toggle from `overlays_frames` first and falls back to `data.voronoi_cells`. This is consistent with `canvas_overlay_schema.md:136`. No defect found; Stage 7 may wish to check the fallback is still needed.
