# Stage 09d: demo scripts, notebooks, duplicated and generated files

Coordinator note (review session, 2026-12-18): all eight P1 findings were re-checked; each has a note below. Two hold as P1 (S09d-002, S09d-004). Four are confirmed and the review session rates them P2 (S09d-001, S09d-003, S09d-005, S09d-007). One repeats an earlier finding (S09d-006 is S05a-008 and S05c-002). One is not confirmed on the owner's Mac and becomes P3 (S09d-008). The headings below keep the reviewer's own ratings.

Model / effort: Haiku 5.5, medium   Commit: cd45c04   Review only; no demo, script, build or test was run.

Files reviewed (read in full unless stated):
- Python demos: 13 scripts in `python/` (2,032 lines), including `python/compound_api_interactive_common.py` and `python/devScript_MAIN.py`.
- R demos: 11 scripts in `r/` (1,519 lines). `r/competition_2D_demo_5Cand.R` was read as a diff against `r/competition_2D_demo_3Cand.R`, which was read in full.
- Notebook: `python/notebooks/spatial_voting.ipynb` (31 cells; all 18 code cells read; 0 stored outputs).
- Vignette source: `r/doc/spatial_voting.Rmd` (196 lines).
- Site configuration: `docs/mkdocs.yml` (61), `r/_pkgdown.yml` (168), the 11 pages in `docs/python/api/` (188).
- Scenario JSON: 68 files parsed and compared by key set (tool check, not read by eye).
- Duplicate files: compared with `cmp` (prepared `dup_assets.txt`).

Not read (stated): `r/man/` (92 files) and `r/inst/` were compared only through the prepared roxygen run (`roxygen_diff.txt`), not read line by line. `r/docs/` (226 files) and `docs/site/` (61 files) were not read; only the version and date fields and three function names were checked. `python/compound_api_interactive_shell.html` was not read.

## Summary

- 8 P1, 7 P2, 8 P3. The P1 items: a demo that runs `devtools::document()` and `devtools::install()` when sourced (S09d-001); a Python API example that calls `winset_2d` with keyword names it does not have (S09d-002); a Python demo that labels quadratic-loss output as "linear loss" (S09d-003); an R demo whose uniform voter range is wrong because an argument binds to the wrong parameter (S09d-004); an R load demo that reads a file the R save demo no longer writes (S09d-005); R and Python defaults for the loss function differ (S09d-006, package code, listed here because the demos expose it); a vignette that says a function returns NULL where it returns NA (S09d-007); and R demos whose `load_all("r/")` step fails when run as their own header says (S09d-008, plausible, not run).
- The most important point: S09d-001 runs when the file is sourced or run line by line, which `r/README.md:56-57` tells users to do. Running it rewrites tracked help pages and `NAMESPACE`.
- The R and Python competition demos are not the same scenarios, although the comments say they are. The 5-candidate pair matches. Decided work (Q8, Q14) is listed in the prepared-checks section and is not counted as a new defect, except for the four Q8 lines S09d-023 that the Q8 list missed.

## Contracts this layer provides

- All 34 scenario JSON files exist in both `python/src/socialchoicelab/data/scenarios/` and `r/inst/extdata/scenarios/`, have the same names and the same key set, and parse as JSON today.
- The notebook pair (`python/notebooks/spatial_voting.ipynb`, `docs/python/api/notebooks/spatial_voting.ipynb`), the five JS files and the 34 scenario files are byte-identical today. Nothing checks this (see S09d-015).
- Every Python library name the demos and notebook use exists in `python/src/socialchoicelab/__init__.py` or in `plots.py`, except the private names listed under "Leads checked".
- The C calls in `python/compound_api_demo.py` pass 17 arguments, matching `include/scs_api.h:857-862`. The `.Call` calls in `r/compound_api_demo.R` pass 6 and 3 arguments, matching the registrations in `r/src/init.c:169` and the 3-argument `r_scs_voronoi_cells_2d` routine.
- `r/_pkgdown.yml` lists all 90 exports in `r/NAMESPACE` (plus `.PALETTE_HEX`, which has an alias in `r/man/dot-PALETTE_HEX.Rd`).

## Findings

### S09d-001 [P1, confirmed] The R development script runs `devtools::document()` and `devtools::install()` when sourced
- **Where:** `r/devScript_MAIN.R:11-12` (the two calls have no leading `#`; line 10 is the comment that describes them). `r/README.md:56-57` tells users to run `devScript_MAIN.R` line by line with Cmd+Enter.
- **What:** Lines 11 and 12 are live R code, not comments. `document()` regenerates `NAMESPACE` and every man page from the roxygen source, and `install()` reinstalls the package.
- **Failure scenario:** A user follows the README and runs the script. The tracked files `r/NAMESPACE` and `r/man/*.Rd` are rewritten. The fresh run changes the `make_dist_config.Rd` text (`weight0`, see S09d-010), changes the export order in `NAMESPACE`, and rewrites the help pages listed in S09d-009.
- **Suggested fix:** Prefix both lines with `#`, or move them into a separate maintainer script that is not part of the walkthrough.
- **Also affects:** `r/.Rbuildignore:3` already excludes this file from the package. The Python `devScript_MAIN.py` is unaffected.
- **Coordinator note (review session, 2026-12-18):** the mechanism is confirmed by reading: `r/devScript_MAIN.R:11-12` are indented code lines, not comments, and the prepared parse check lists `document` and `install` among the script's calls. Run from the `r/` folder they rewrite `r/NAMESPACE` and four help pages (the differences in `roxygen_diff.txt`) and reinstall the package. The review session rates the harm lower than P1: the changes show up as modified files, they can be undone, and the reader is a developer working through a script named devScript. Treat as P2.

### S09d-002 [P1, confirmed] The Python API quick start calls `winset_2d` with keyword names that do not exist
- **Where:** `docs/python/api/index.md:20` (`ws = scl.winset_2d(alt_xy=[0, 0], voter_ideals_xy=voter_ideals)`). Definition: `python/src/socialchoicelab/_winset.py:268-274` (parameters `status_quo_x`, `status_quo_y`, `voter_ideals_xy`, `dist_config`, `k`, `num_samples`).
- **What:** The example passes `alt_xy`, which is not a parameter, and omits the required `status_quo_x` and `status_quo_y`.
- **Failure scenario:** A reader who copies the quick start gets a `TypeError` on the first winset call. The mkdocs build does not run code, so `check-all.sh` and CI do not catch it.
- **Suggested fix:** `ws = scl.winset_2d(0.0, 0.0, voter_ideals)`.
- **Also affects:** none found.
- **Coordinator note (review session, 2026-12-18):** confirmed by running in the Stage 8 scratch environment: `scl.winset_2d(alt_xy=[0, 0], voter_ideals_xy=voter_ideals)` stops with `TypeError: winset_2d() got an unexpected keyword argument 'alt_xy'` (`/private/tmp/claude-501/s/655019594056/scratchpad/stage9/recheck/rc_9d.py`, `rc_9d_py.txt`). This page is the front page of the Python documentation site. Same kind of fault as S09a-002 and S09a-003.

### S09d-003 [P1, confirmed] The Python development script labels quadratic-loss output as "linear loss"
- **Where:** `python/devScript_MAIN.py:61-62` (calls with no loss config) and `:64` (label "Utility (linear loss):"). Definitions: `python/src/socialchoicelab/_functions.py:105-116` (`loss_config=None` uses quadratic loss, per the docstring at line 116); `python/src/socialchoicelab/_types.py:99` (`LossConfig.loss_type` defaults to `"quadratic"`).
- **What:** The printed values at distance 2 and 5 are quadratic-loss values, under a label that says linear.
- **Failure scenario:** A reader compares the printed numbers with a linear-loss hand calculation and finds them wrong.
- **Suggested fix:** Pass `scl.make_loss_config("linear")` explicitly, or change the label to quadratic. Either makes the script agree with its own text.
- **Also affects:** the R script is correct, because the R default is linear (`r/R/functions.R:66`). That difference is the subject of S09d-006.
- **Coordinator note (review session, 2026-12-18):** confirmed by running: with the default loss, `distance_to_utility(2.0)` is -4.0 and `distance_to_utility(5.0)` is -25.0, the quadratic values; linear loss gives -2.0 and -5.0. The script prints the quadratic values under the heading "Utility (linear loss)". The cause is already on record: the default loss is linear in R and quadratic in Python (S05a-008, S05c-002), and the Python script carries the R script's label. A wrong label in a walkthrough script; treat as P2.

### S09d-004 [P1, confirmed] The R three-candidate demo gives the voters a uniform range on [-0.75, 1.0] instead of [-0.75, 0.75]
- **Where:** `r/competition_2D_demo_3Cand.R:20` (`make_voter_sampler("uniform",lo =-.75, .75)`). Definition: `r/R/voter_sampler.R:35-37` (signature `kind, mean = 0.0, sd = 1.0, lo = -1.0, hi = 1.0`) and `r/R/voter_sampler.R:52-54` (the uniform branch stores only `lo` and `hi`).
- **What:** The unnamed `.75` is matched to the second formal, `mean`, which the uniform branch ignores. `hi` keeps its default of 1.0.
- **Failure scenario:** The 200 voters are drawn from [-0.75, 1.0]. The run completes without an error and the figure is for a different voter distribution from the one the script and its Python twin intend. The R canvas save demo uses `lo = -.75, hi = .75` for the same model (`r/canvas_save_demo.R:132`), which shows the intent.
- **Suggested fix:** `make_voter_sampler("uniform", lo = -.75, hi = .75)`.
- **Also affects:** the voter count (200, see S09d-016) is a separate question.
- **Coordinator note (review session, 2026-12-18):** confirmed by running in R: `make_voter_sampler("uniform", lo = -.75, .75)` gives lo = -0.75 and hi = 1, because the unnamed 0.75 is matched to `mean`. Of the 400 coordinates of the 200 voters the demo draws, 62 are above 0.75 (largest 0.999). The demo's picture therefore shows voters from a lopsided range, where the line was meant to give plus or minus 0.75 (`/private/tmp/claude-501/s/655019594056/scratchpad/stage9/recheck/rc_9d.R`, `rc_9d_R.txt`).

### S09d-005 [P1, confirmed] The R load demo reads a 2D file that the R save demo never writes
- **Where:** `r/canvas_load_demo.R:21` and `:40-41` (loads `tmp/canvas_2d_demo.scsview`). `r/canvas_save_demo.R:8` (header: "Saves all three payloads"); `r/canvas_save_demo.R:72-125` (the 2D block is commented out); `r/canvas_save_demo.R:178` is the only 2D save left, and it writes the 3-candidate file. Definition of the failing call: `r/R/competition_canvas.R:819-821` (`load_competition_canvas` stops with "file not found" when the path does not exist).
- **What:** The R save script writes two files (1D and 3-candidate). The R load script expects three.
- **Failure scenario:** A user runs `canvas_save_demo.R` and then `canvas_load_demo.R`. The load stops at line 41 with "file not found", unless the Python demo was run earlier and left `tmp/canvas_2d_demo.scsview` on disk.
- **Suggested fix:** Either restore the 2D block in `canvas_save_demo.R` or remove the 2D load from `canvas_load_demo.R`, and correct the header in `canvas_save_demo.R:8`.
- **Also affects:** the Python pair writes all three files, so the cross-language claim in `canvas_load_demo.py:12-14` holds only one way.
- **Coordinator note (review session, 2026-12-18):** confirmed by reading: in `r/canvas_save_demo.R` the whole two-candidate section, including `save_competition_canvas(w_2d, PATH_2D)` at line 124, is commented out, while `r/canvas_load_demo.R:41` loads `PATH_2D` and `load_competition_canvas` stops when the file is missing. The owner's Mac has no `canvas_2d_demo.scsview` in `tmp/` or `r/tmp/` (only files with the older `.scscanvas` ending), so the load demo stops at that line there too. Narrow reach (one demo script); treat as P2.

### S09d-006 [P1, confirmed] The R and Python loss-function defaults differ (package code; listed because the demos expose it)
- **Where:** R: `r/R/utils.R:87` (`make_loss_config(loss_type = "linear", ...)`) and `r/R/utils.R:91` (`threshold = 0.0`); `r/R/functions.R:66` (`distance_to_utility(distance, loss_config = make_loss_config())`), so the R default is linear. Python: `python/src/socialchoicelab/_types.py:149` (`loss_type: str = "quadratic"`), `_types.py:153` (`threshold: float = 1.0`), and `python/src/socialchoicelab/_functions.py:116` (None means quadratic).
- **What:** The same call with defaults gives a different loss in R and in Python, and the threshold default differs too (0.0 in R, 1.0 in Python). The R help page `r/man/make_loss_config.Rd` also states "linear" as the default.
- **Failure scenario:** `distance_to_utility(2)` returns a linear-loss value in R and a quadratic-loss value in Python. A user who moves code between the two gets different results without an error.
- **Suggested fix (both ways, per the rubric; the owner decides):** make both defaults quadratic with threshold 1.0, or both linear with threshold 0.0, and fix the help text and the demo label in S09d-003 to match.
- **Also affects:** `python/devScript_MAIN.py:61-64` and `r/devScript_MAIN.R:47-50`; the Python and R help pages; the parity rule in `.cursor/rules/R-Python-Layer-Parity.mdc`. Stage 5 owner should confirm the package-side fix.
- **Coordinator note (review session, 2026-12-18):** not new. This is S05a-008 and S05c-002 (the default loss is linear in R and quadratic in Python), which the Stage 9 prompt did not list under "Already known". Stage 11 should merge it into those two and not count it again.

### S09d-007 [P1, confirmed] The vignette says `condorcet_winner_profile` returns NULL when there is no winner; it returns NA
- **Where:** `r/doc/spatial_voting.Rmd:127` (`condorcet_winner_profile(prof)    # 1-based index, or NULL`). Documentation: `r/R/social.R:145` ("Integer (1-based), or `NA_integer_` if no Condorcet winner"). Code: `r/src/social.c:123` (`found ? ScalarInteger(winner + 1) : ScalarInteger(NA_INTEGER)`).
- **What:** The vignette comment disagrees with the roxygen text and the C code.
- **Failure scenario:** A user writes `if (is.null(w))` after a call that returns NA. The test is FALSE, and the NA is then used as an index or in a comparison.
- **Suggested fix:** Change the comment to "or NA".
- **Also affects:** `r/doc/spatial_voting.Rmd` is not built (see S09d-013), so this text is read only in the source file or in `r/inst/doc/spatial_voting.html`, if that copy has the same line.
- **Coordinator note (review session, 2026-12-18):** confirmed by running in R on a three-voter cycle: `has_condorcet_winner_profile()` is FALSE and `condorcet_winner_profile()` returns `NA_integer_`; `is.null()` of the result is FALSE. The vignette comment at `r/doc/spatial_voting.Rmd:127` says "or NULL"; the function's own help text says NA. One wrong word in a comment; treat as P2 (`/private/tmp/claude-501/s/655019594056/scratchpad/stage9/recheck/rc_9d.R`).

### S09d-008 [P1, plausible] Six R demos fail their own load step when run in RStudio the way their headers say
- **Where:** `r/canvas_save_demo.R:11-15`, `r/canvas_load_demo.R:9-13`, `r/competition_1d_demo.R:3-7`, `r/competition_2D_demo_2Cand.R:3-7`, `r/competition_2D_demo_3Cand.R:3-7`, `r/competition_2D_demo_5Cand.R:3-7`. Each header says "Session > Set Working Directory > To Source File Location" and then calls `devtools::load_all("r/")` on line 15, 13 or 7. Working demos that avoid this: `r/compound_api_demo.R:18-27` and `r/utility_surface_demo.R:12-21` (detect the root or `r/`), and `r/static_scenarios_demo.R:28` (uses `load_all(".")` and says to run from `r/`).
- **What:** The file lives in `r/`, so "To Source File Location" sets the working directory to `r/`. Then `load_all("r/")` looks for `r/r/DESCRIPTION`, which does not exist.
- **Failure scenario:** The documented RStudio route stops at `load_all`. The user does not reach the plot.
- **Suggested fix:** Use the detection code from `r/compound_api_demo.R:18-27` in each of the six scripts.
- **Confidence note:** Reasoned from the path semantics; not run. The owner can confirm in one RStudio session.
- **Coordinator note (review session, 2026-12-18):** NOT confirmed: on the owner's Mac the step works. From inside `r/`, the path `"r/"` leads to the package's own `R` folder, because the Mac's disk ignores letter case, and `devtools::load_all` accepts a path inside a package and finds the package one level up. Checked without loading anything: from the scratch copy of `r/`, `normalizePath("r/")` gives `.../r/R` and `pkgload::pkg_path("r/")` gives `.../r`. On a disk that distinguishes letter case (Linux) the path does not exist and the line fails, so the scripts work on the Mac by accident. Treat as P3: write `load_all(".")` or state the folder the script expects, and note that `tmp/` then means `r/tmp/`, not the `tmp/` in the project root that the comment names.

### S09d-009 [P2, confirmed] The saved R help pages disagree with the roxygen source (four pages)
- **Where:** From the prepared roxygen run (`roxygen_diff.txt`, saved file on the left, fresh run on the right):
  - `r/man/CompetitionTrace.Rd`: lacks the `dist_config()` method. The source has it at `r/R/competition.R:146`, and the fresh run adds it (diff lines 29-30 and 225-245).
  - `r/man/animate_competition_canvas.Rd`: says a `NULL` distance configuration "uses 2D Euclidean" for the overlay, winset and Voronoi options (diff lines 75-125). The source says `NULL` uses the trace's own configuration, and it says Voronoi needs the trace to be Euclidean (fresh run).
  - `r/man/save_competition_canvas.Rd` and `r/man/load_competition_canvas.Rd`: say `.scscanvas` (diff lines 5, 14 and 5, 10). The source says `.scsview` (`r/R/competition_canvas.R:771, 781, 805, 812`), and the saved format name is `scsview` (`r/R/competition_canvas.R:792`).
  - `r/man/level_set_polygon_2d.Rd`: has an `\examples` block that the source no longer has (diff lines 36-43).
- **What:** The help a user reads with `?animate_competition_canvas`, `?CompetitionTrace` and `?load_competition_canvas` is out of date.
- **Failure scenario:** A user names a file `.scscanvas` because the help says so, or looks for `dist_config()` on the trace and does not find it.
- **Suggested fix:** Regenerate these pages after S09d-010 is fixed, or edit them by hand to match the source.
- **Also affects:** the built site `r/docs/reference/index.html:717` and `:724` also say `.scscanvas`. `NAMESPACE` export order is S05a-021 (known).

### S09d-010 [P2, confirmed] A roxygen run garbles the `make_dist_config` help text
- **Where:** `r/R/utils.R:19` (the continuation line starts with `> 0 and give an error otherwise.`). The roxygen run reports `r/R/utils.R:14: @param markdown translation failed; block quotes are not currently supported` (`roxy/roxygen_run.log`). The saved `r/man/make_dist_config.Rd` shows `> 0`; the fresh run shows `weight0` (diff of `make_dist_config.Rd`).
- **What:** Markdown reads a line that starts with `>` as a block quote. The fresh page loses the `>` and reads "every weight0".
- **Failure scenario:** Any `devtools::document()` run, including the one in S09d-001, replaces the requirement "every weight > 0" with "every weight0", so the help no longer states the rule.
- **Suggested fix:** Write "greater than 0" in the source, or escape the `>`.
- **Also affects:** `docs/development/DEVELOPMENT.md` if it describes the regeneration step (not checked).

### S09d-011 [P2, confirmed] `plot_utility_surface.Rd` is hand-maintained, and roxygen skips it
- **Where:** `r/man/plot_utility_surface.Rd:1` (header: "Generated by hand; keep in sync with functions.R"). `roxy/roxygen_run.log` ("Skipping plot_utility_surface.Rd ... It already exists and was not generated by roxygen2"). The roxygen block for the function is at `r/R/functions.R:388-431`; the function is at line 432.
- **What:** `document()` leaves this page alone, so the only guard against drift is a comment. The page was not compared with the roxygen block line by line.
- **Failure scenario:** A change to the roxygen block is silently not written to the help page; the two drift apart and nothing reports it.
- **Suggested fix:** Either give the page a roxygen header and let it be generated, or add a check that compares the two.
- **Also affects:** the pkgdown index, which lists `plot_utility_surface` (`r/_pkgdown.yml`, Utility section).

### S09d-012 [P2, confirmed] The built R site is out of date, and nothing refreshes it
- **Where:** `r/docs/pkgdown.yml` (built 2026-04-06, pkgdown 2.2.0); `r/docs/index.html` (version label `0.2.0`); `r/DESCRIPTION` (version `0.3.0` since commit `16ea4e8`, dated 2026-10-10, which changed the line from 0.2.0 to 0.3.0). `r/docs/reference/CompetitionTrace.html` has no `dist_config()` entry (0 matches). `r/docs/reference/index.html:717, 724` still say `.scscanvas`.
- **What:** The committed site was built before the 0.3.0 version bump and before the S09d-009 help changes.
- **Failure scenario:** A reader of the site sees a version number and a method list that do not match the package.
- **Why nothing refreshes it:** `scripts/check-all.sh:86-91` builds the site, and `scripts/pre-push.sh:51-59` restores `r/docs` and `docs/site` from the index after the check, so the committed copy changes only when someone commits a rebuild by hand. The CI job at `.github/workflows/ci.yml:158-161` says "verify only, no deploy".
- **Suggested fix:** Decide whether the generated sites stay in git (see open question 2). If they stay, add a rebuild-and-commit step; if not, remove them and publish from CI.
- **Also affects:** `docs/site/` (3.8 MB, 61 files) has the same pattern; it was built with mkdocs 1.6.1 and material 9.7.5, which match `ci.yml:202`.

### S09d-013 [P2, plausible] The R vignette source is excluded from the package, and the package has no `vignettes/` folder
- **Where:** `r/.Rbuildignore:6` (`^doc$`); `r/DESCRIPTION` (`VignetteBuilder: knitr`); no `r/vignettes/` directory exists. The only vignette artefact in the package is `r/inst/doc/spatial_voting.html`, which is copied in by hand.
- **What:** R builds vignettes from `vignettes/`. The source here is in `doc/`, which is excluded from the build, so the vignette is not rebuilt from source during package build.
- **Failure scenario:** The shipped HTML can drift from `doc/spatial_voting.Rmd` (for example, the NULL/NA line in S09d-007 and the scenario count in S09d-019), and no check notices.
- **Suggested fix:** Move the source to `vignettes/` and remove the `^doc$` rule, or drop the vignette and keep only the pkgdown article.
- **Confidence note:** From R's package layout rules, not run with `R CMD build`.

### S09d-014 [P2, confirmed] The Python API site has no page for many public functions, including the whole competition API
- **Where:** `docs/mkdocs.yml` (`nav`, the API Reference list) and `docs/python/api/*.md`. Exports: `python/src/socialchoicelab/__init__.py`.
- **What:** Public names with no page: the competition API (`competition_run`, `CompetitionTrace`, `CompetitionExperiment`, `CompetitionStepConfig`, `CompetitionEngineConfig`, `animate_competition_canvas`, `load_competition_canvas`); the voter sampler (`make_voter_sampler`, `draw_voters`, `VoterSamplerConfig`); scenarios (`list_scenarios`, `load_scenario`); palette (`scl_palette`, `scl_theme_colors`); plots (`save_plot`, `plot_utility_surface`, `save_utility_surface`, `layer_ic`, `layer_preferred_regions`, `layer_centroid`, `layer_marginal_median`); geometry (`centroid_2d`, `marginal_median_2d`, `geometric_mean_2d`); functions (`ic_interval_1d`, `ic_polygon_2d`, `level_set_polygon_2d`); and the service (`run_spatial_voting_mvp`). `python/src/socialchoicelab/palette.py`, `scenarios.py` and `service.py` have no page. The built site `docs/site/` has no competition page either.
- **Failure scenario:** A reader of the Python docs cannot find the competition API, the sampler, or the scenario loader.
- **Suggested fix:** Add pages (or sections) for the missing groups and add them to the nav.
- **Also affects:** `docs/python/api/plots.md:19` lists `layer_yolk`, which is removed under Q14 (decided; not counted here).

### S09d-015 [P2, confirmed] Two copies of the notebook, five JS files and 34 scenario files, with nothing keeping them equal
- **Where:** Notebook: `python/notebooks/spatial_voting.ipynb` and `docs/python/api/notebooks/spatial_voting.ipynb` (`cmp`: identical; `docs/mkdocs.yml` `docs_dir: python/api` makes the docs copy the one that is built). JS: `scs_canvas_core.js`, `spatial_voting_canvas.js`, `utility_surface_canvas.js`, `competition_canvas.js` and `three.min.js` in both `python/src/socialchoicelab/` and `r/inst/htmlwidgets/`. Scenarios: 34 files in `python/src/socialchoicelab/data/scenarios/` and `r/inst/extdata/scenarios/`. All are identical today (`dup_assets.txt`).
- **What:** No script, CI step, test or rule compares them. `scripts/` and `.github/` contain `diff` only for formatting (`ci.yml:88`) and git status. Nothing says which copy is the source.
- **Failure scenario:** A fix to one notebook copy or one JS file is not made in the other, and the difference is not reported. Stage 1 noted this without a finding.
- **Suggested fix:** Pick a source for each pair and add a check (or generate one copy from the other in the build).
- **Also affects:** `python/notebooks/spatial_voting.ipynb` writes a file on each plot cell (S09d-018).

### S09d-016 [P3, confirmed] Stale comments and counts in the competition demos
- **Where and what:**
  - `python/competition_2D_demo_2Cand.py:5`: "runs a hunter-vs-aggregator race". The code at `:45` runs hunter vs hunter.
  - `python/competition_2D_demo_2Cand.py:25`: "80% of ic_max_curves = 5000". The code at `:104` passes `ic_max_curves=15000`.
  - `r/competition_1d_demo.R:14`: "draw_voters() only supports 2D, so we use rnorm()". The code at `:18` uses `runif(101L)`. `:15` says 20 voters; `:18` draws 101.
  - `r/competition_2D_demo_2Cand.R:18` says 20 voters; `:21` draws `draw_voters(10L, ...)`. `:87-88` says "commented out for demo" next to `COMPUTE_WINSET <- TRUE`.
  - `r/competition_2D_demo_3Cand.R:18` and `:57` say 20 voters and 4020 curves; `:21` draws `draw_voters(200L, ...)`.
  - `r/canvas_save_demo.R:75` (inside the commented-out 2D block): "10 voters, up to 300 rounds"; `:79` draws `30L`.
- **Failure scenario:** A reader takes the comments as the scenario and reports numbers that do not match the run.
- **Suggested fix:** Update each comment to the code, or the code to the comment, per the owner's choice in open question 5.

### S09d-017 [P3, confirmed] The R and Python twin demos run different scenarios, though their headers call them parallel or "same model"
- **Where and what:**
  - 1D: Python `python/competition_1d_demo.py:28-29` (20 normal voters, seed 123), `:46` (positions ±1.2), `:55` (fixed step 0.12), `:89-90` (900 by 400). R `r/competition_1d_demo.R:18` (101 uniform voters), `:30` (positions -0.8 and 0.7), `:39` (step 0.06), `:71-72` (400 by 400).
  - 2-candidate: Python `python/competition_2D_demo_2Cand.py:28` (20 Gaussian voters) and `:45` (hunter, hunter). R `r/competition_2D_demo_2Cand.R:21` (10 uniform voters) and `:52` (hunter, aggregator).
  - 3-candidate: Python `python/competition_2D_demo_3Cand.py:29` (20 Gaussian voters), `:45-46` (positions ±1.5, 1.2 and (0, 1.5); hunter, hunter, aggregator). R `r/competition_2D_demo_3Cand.R:21` (200 voters, see S09d-004), `:29` (different positions), `:31` (aggregator, hunter, aggregator).
  - Canvas save: Python `python/canvas_save_demo.py:37` (20 voters), `:46` (hunter_sticker); R `r/canvas_save_demo.R:32` (101 voters), `:41`. The R 2D block is commented out (`:72-125`). The 3-candidate R save uses 200 voters and `compute_ic = FALSE` (`:133`, `:172`); the Python one uses 20 voters and `compute_ic = True` (`:142`, `:185`).
  - Static scenarios: Python opens the first plot by default (`python/static_scenarios_demo.py:45`) and writes to the project root `tmp/` (`:42`). R uses `interactive()` (`r/static_scenarios_demo.R:38`) and writes to `getwd()/tmp` (`:293`).
  - Matching pair: the 5-candidate demos (positions, headings, strategies, 20 Gaussian voters, `compute_ic`) are the same.
- **Failure scenario:** Results from the two languages cannot be compared, and a reader assumes they can.
- **Suggested fix:** Owner to choose the intended scenario for each pair (open question 5), then align the other twin. Per the prompt, reported as P3 unless one twin is wrong; the 2-candidate Python docstring at `:5` disagrees with its own code, which is the clearest case.

### S09d-018 [P3, confirmed] The notebook writes an untracked preview file into its working folder
- **Where:** `python/notebooks/spatial_voting.ipynb` code cells 10, 23, 24, 25, 26 and 27 (0-based index in the notebook's cell list): each runs `_p = Path("_scs_notebook_preview.html")` and `sclp.save_plot(fig, _p)`. `.gitignore` has no rule for this name or for `*.html`.
- **What:** The preview file is written to whatever folder the notebook runs from, and git will show it as untracked.
- **Failure scenario:** A commit made with `git add -A` after running the notebook from `python/notebooks/` includes the preview file.
- **Suggested fix:** Write the preview to a temporary directory, or add a `.gitignore` rule.

### S09d-019 [P3, confirmed] The vignette says the package ships 33 scenarios; it ships 34
- **Where:** `r/doc/spatial_voting.Rmd:133` ("ships 33 canonical spatial voting scenarios"). Count: 34 JSON files in each package (`python/src/socialchoicelab/data/scenarios/`, `r/inst/extdata/scenarios/`). `list_scenarios()` reads the folder (`r/R/scenarios.R:32-36`; `python/src/socialchoicelab/scenarios.py:39-40`), so it returns 34.
- **Suggested fix:** Change the count, or derive it from `list_scenarios()` if the vignette is ever built.

### S09d-020 [P3, confirmed] The demos assume the owner's Mac and open browser windows by default
- **Where:**
  - macOS `open` through `subprocess.Popen`: `python/canvas_load_demo.py:38, 49, 60`; `python/competition_1d_demo.py:96`; `python/competition_2D_demo_2Cand.py:109`; `python/competition_2D_demo_3Cand.py:110`; `python/competition_2D_demo_5Cand.py:110`.
  - Browser windows opened without a prompt: `python/utility_surface_demo.py:45, 66, 87`; `python/static_scenarios_demo.py:45, 52`; `python/devScript_MAIN.py:286`; `python/compound_api_interactive_demo.py:31, 61` (`OPEN_BROWSER = True`); `r/utility_surface_demo.R:45, 66, 87` (then `Sys.sleep(5)` at `:93`); `r/compound_api_interactive_demo.R:18, 77`.
  - `r/.Renviron`: the R headers (`r/canvas_save_demo.R:13` and others) say it sets `SCS_LIB_PATH`. It is git-ignored (`ignored_on_disk.txt`), so a fresh clone does not have it.
  - Files are written to `/tmp` by `python/canvas_load_demo.py:35, 46, 57` and by the competition demos (`/tmp/...html`).
- **Failure scenario:** On another machine, or in a fresh clone, the demos fail or open windows the user did not ask for.
- **Suggested fix:** Use `webbrowser` or `browseURL` for all platforms; default the open flags to False; document the variable in the README instead of relying on `.Renviron`.

### S09d-021 [P3, confirmed] Dead commented-out code and a duplicate section number in the demos
- **Where:** `r/canvas_save_demo.R:72-125` (commented-out 2D save with stale description, see S09d-016); `r/competition_2D_demo_2Cand.R:23-39` (commented-out `competition_run` block with `aggregator, aggregator`); `r/devScript_MAIN.R:270` and `:279` (both "10.").
- **Suggested fix:** Delete the dead blocks (or restore one, per S09d-005) and renumber the R section headings.

### S09d-022 [P3, confirmed] The Python development script uses one alternative, so its pairwise and winner outputs are trivial
- **Where:** `python/devScript_MAIN.py:41` (`alts = sq`, "No other alternatives in this scenario") and `:77-102`. The same pattern is in the notebook cells 12 and 14 and in `r/devScript_MAIN.R:26`.
- **What:** With one alternative, pairwise, Copeland, Condorcet and uncovered-set outputs cannot show anything interesting, and the walkthrough reads as if they do.
- **Suggested fix:** Add a second and third alternative for the walkthrough, or state in the text that the outputs are trivial.

### S09d-023 [P3, confirmed; decided work, Decision: Q8] Four demo lines use `hunter_sticker`, which Q8 removes
- **Where:** `python/competition_1d_demo.py:47`; `python/canvas_save_demo.py:46`; `r/competition_1d_demo.R:32`; `r/canvas_save_demo.R:41`. The Q8 "Implies" list (owner_questions.md, the Q8 section) names the library, test and R sites but not these four demo lines.
- **What:** These demos will fail when `hunter_sticker` is removed. They are listed here so the fix phase updates them.
- **Suggested fix:** When Q8 is implemented, replace these lines with the satisficing setting the answer defines, in both languages.

## Prepared checks

- `demo_py_names.txt`: every Python demo parses. Library names used are all exported (checked against `__init__.py`). Private names in `compound_api_demo.py:24-26` and `compound_api_interactive_common.py:14-16`: dismissed (see Leads). Window-opening rows: S09d-020. Notebook: 18 code cells, 0 outputs, all names exist (S09d-002 is the only broken call in the Python documentation; the notebook itself is fine).
- `demo_r_names.txt`: "no definition found" rows: `load_all`, `document`, `install`, `devtools::` (devtools is not in the repository; `document` and `install` are S09d-001). `build_interactive_payload` and `format_interactive_validation_report`: defined in `r/tests/testthat/compound_api_interactive_common.R:77` and `:284`, which the demo sources at `r/compound_api_interactive_demo.R:40`; dismissed. `toJSON` (jsonlite, in Imports), `saveWidget` (htmlwidgets, in Imports): dismissed. `saveWidget` and `browseURL` rows: S09d-020.
- `dup_assets.txt`: 5 JS files and 34 scenario files identical; reported once as S09d-015. Notebook pair identical (checked by `cmp`), reported in S09d-015.
- `roxygen_diff.txt`: CompetitionTrace (S09d-009), animate_competition_canvas (S09d-009), save and load canvas (S09d-009), level_set_polygon_2d (S09d-009), make_dist_config (S09d-010), plot_utility_surface (S09d-011), NAMESPACE export order (S05a-021, known; dismissed here).
- `sizes.txt`: `r/docs` 3,992 KB (226 files) and `docs/site` 3,800 KB (61 files); the sites are generated, see S09d-012 and open question 2.
- `tracked_files.txt`: every demo file named in the slice exists; `tmp/.gitkeep` sits inside the git-ignored `tmp/` folder (`.gitignore:66`), which belongs to Stage 9b (`ignored_but_tracked.txt`).
- Decided work not counted as new: Q14 (`python/notebooks/spatial_voting.ipynb` cells 26 and 27, which use `layer_yolk`; `docs/python/api/plots.md:19`; `r/_pkgdown.yml`, Visualization section; Q14 "Implies" lists these at lines 395-399, 424 and in the sentence naming `_pkgdown.yml:119`). Q1 (no Heart calls in any demo; checked by grep). Q3 and Q10 (no demo sets a tie-break or bounds; checked by grep).

## Leads checked

- Each demo against the library, arguments and defaults: S09d-002 (`winset_2d` keywords), S09d-003 (default loss), S09d-004 (sampler argument), S09d-005 (2D file), S09d-007 (NA return), S09d-019 (scenario count). Other calls checked against their definitions with no mismatch: `competition_run`, `animate_competition_canvas`, `plot_spatial_voting`, `layer_*`, `save_plot`, `plot_utility_surface`, `save_utility_surface`, `StreamManager`, the `make_*_config` functions, `draw_voters`, `profile_*`, the voting rules, the social rankings and the C calls in the compound demos (argument counts match the headers).
- Private names in demos: `compound_api_demo.py` and `compound_api_interactive_common.py` use `_check`, `_ffi`, `_lib` and `_to_cffi_dist`. The C paths they exercise (winset export without a handle, Voronoi cells) have no public wrapper in `__init__.py`; the R twin uses `.Call` on registered routines (`r/compound_api_demo.R:52-57, 79-83`). Dismissed as intentional.
- R and Python twins: S09d-016, S09d-017. The 5-candidate pair matches.
- Machine assumptions: S09d-020.
- `devScript_MAIN.py` and `.R`: a walkthrough, referenced by `r/README.md:56` and `CHANGELOG.md:241`; `r/.Rbuildignore:3` excludes the R file from the package; the Python file is referenced by no build step. Whether to keep them is open question 3. Defects in them: S09d-001, S09d-003, S09d-021, S09d-022.
- Decided features in demos: S09d-023 (Q8), Q14 (above). No Heart, tie-break or bounds calls.
- Notebook twice: identical (`cmp`); S09d-015. `mkdocs` reads the docs copy (`docs/mkdocs.yml`).
- R vignette layout: S09d-013; the `DESCRIPTION` vignette field is present, the folder is not.
- Saved R help pages: S09d-009, S09d-010, S09d-011.
- Generated websites: S09d-012 (version and date checked; the R site is version label 0.2.0, built 2026-04-06; `docs/site` shows no version label and was built with mkdocs versions that match `ci.yml`; a rebuild step is in `check-all.sh`).
- `docs/python/api` and `mkdocs.yml`: every `:::` directive resolves to an existing name (checked). Coverage gap: S09d-014. Every nav file exists.
- `r/_pkgdown.yml`: all 90 exports are in the index; the index entry `.PALETTE_HEX` is an alias in `r/man/dot-PALETTE_HEX.Rd`. Not a defect. `layer_yolk` in the index is Q14.
- Scenario JSON: 68 files parse; same names and keys in both packages. No finding.

## Open questions

1. Which notebook is the source, `python/notebooks/spatial_voting.ipynb` or `docs/python/api/notebooks/spatial_voting.ipynb`? The second one is the one mkdocs builds. Options: keep both and add a check; or keep one and generate the other in the build.
2. Should the generated sites `r/docs` (3.99 MB, 226 files) and `docs/site` (3.8 MB, 61 files) stay in git? Options: (a) keep, and add a rebuild-and-commit step; (b) remove them and publish from CI. Not decided here.
3. Keep `python/devScript_MAIN.py` and `r/devScript_MAIN.R` as walkthroughs? Options: keep (after S09d-001 and S09d-003 are fixed); move them under `docs/`; or remove them.
4. Vignette: move `r/doc/` to `r/vignettes/` (so R builds it), or drop the vignette and keep only the pkgdown articles? (S09d-013.)
5. Twin scenarios: which is intended for the 2-candidate, 3-candidate and canvas-save pairs? The Python 2-candidate code and its docstring disagree, and the R and Python voter counts differ (20 against 10, 101 or 200). The reviewer cannot tell which side is wrong.
6. Loss defaults (S09d-006): quadratic or linear in both languages, and what threshold default? Flagged both ways; owner decides.
7. Should the demos open browser windows by default? Current behaviour: most do.

## Out-of-slice notes

- Argument names differ between R and Python in ways the parity rule covers: `make_voter_sampler` takes `sd` in R and `stddev` in Python; `winset_2d` takes `n_samples` in R and `num_samples` in Python, and its signatures differ (R takes a status-quo vector, Python takes x and y); `majority_prefers_2d` takes two vectors in R and four scalars in Python. Stage 5 owner to decide whether these are intended.
- `CHANGELOG.md:132` dates `v0.3.0` 2026-03-17; `git_tags.txt` dates the tag 2026-03-18. Stage 9a.
- `tmp/.gitkeep` is tracked inside the git-ignored `tmp/` folder. Stage 9b.
