# Stage 09a: status documents, root documents and rule files

Coordinator note (review session, 2026-12-18): all three P1 findings were re-checked and hold (S09a-002 and S09a-003 by running every statement of the Python README's examples). Each has a note below.

Model / effort: Haiku 5.5, medium   Commit: cd45c04   Files reviewed: 22 files, about 2,960 lines
Not read: none. Every line of the files in slice 9a was read. Python and R code was not run (Stage 9 rule). Signatures and names were checked by reading the code.

## Summary

- 18 findings: 3 P1, 8 P2, 7 P3. No P0 (does not apply to Stage 9).
- The three P1 findings are all in `python/README.md` and `README.md`. Two Python calls in the README fail as written (`majority_prefers_2d` takes four scalars; `winset_is_empty` does not exist). The root README claims minimax, monotonicity and strategy-proofness simulations that the code does not have.
- The status documents are mostly as Q16 describes. New items beyond Q16: `WHERE_WE_ARE.md` says `layer_yolk` was removed from example scripts (it was not), the six milestone tags named in `MILESTONE_GATES.md` do not exist in git, and `ROADMAP.md` says the overlay guard is the next task in one place and closed in another.
- Two rule files point at things that do not exist: `Cpp-Core-And-C-API-Workflow.mdc` names an archived plan at its old path, and `No-Backward-Compat-Until-Open.mdc` cites a deprecation policy in `MILESTONE_GATES.md` that is not there.
- The naming and link decisions (Q17) and the Q16 status-file changes were not re-reported, except where a new line showed a new problem.

## Contracts this layer provides

For Stage 11 to rely on, after a check of each item in the repository:
- Git tags are exactly `v0.2.0` (commit `d2078d9`, 2026-03-08) and `v0.3.0` (annotated tag object `4ea74b6`, tagged commit `38f13dc`, tagger date 2026-03-18). No other tags exist (`git tag -l`).
- Package versions are `0.3.0` in `python/pyproject.toml:7`, `python/src/socialchoicelab/__init__.py:142` and `r/DESCRIPTION:4`. The C API version macro is `0.2.0` (`include/scs_api.h:29-31`).
- `CLAUDE.md` imports all nine rule files in `.cursor/rules/` (`CLAUDE.md:5-13`). The nine files exist with the same names.
- The Python names used in `python/README.md` exist in the package: `majority_prefers_2d` (`_functions.py:516`), `winset_2d` (`_winset.py:268`), `copeland_scores_2d`, `has_condorcet_winner_2d`, `marginal_median_2d`, `centroid_2d`, `profile_build_spatial`, `plurality_scores`, `borda_scores`, `list_scenarios`, `load_scenario`, `scs_version`, `plot_spatial_voting` (`plots.py:172`), `layer_winset`, `layer_ic` (with `color_by_voter`), `layer_centroid`, `layer_marginal_median`, `save_plot`. Only `winset_is_empty` is missing (S09a-003). The scenario `laing_olmsted_bear` exists.
- `calculate_distance` is exported (`r/NAMESPACE:20`) and `r/devScript_MAIN.R` exists.
- `CONTRIBUTING.md` names a CMake target `scs_api` that exists (`CMakeLists.txt:326`), `lint.sh` accepts `format` and `lint` (`lint.sh:120-130`), and `python/pyproject.toml` has the `dev` extra (line 25).
- No minimax voting rule, monotonicity test or strategy-proofness test exists in `include/`, `src/`, `python/src/` or `r/R/`.
- `layer_yolk` is still exported in R (`r/NAMESPACE`) and Python (`python/src/socialchoicelab/plots.py`) and used in `python/notebooks/spatial_voting.ipynb`.

## Findings

### S09a-001 [P1, confirmed] Root README claims simulations and rule properties the code does not have
- **Where:** `README.md:20`. Related: `README.md:56` (test count, not checked further).
- **What:** The "Voting Rule Property Simulation" paragraph says the project evaluates "plurality, Borda, approval, Copeland, minimax, and others" against "Condorcet consistency, Pareto efficiency, monotonicity, strategy-proofness, and more" by "Monte Carlo simulation across configurable preference distributions". Minimax is not a voting rule in the code, and monotonicity and strategy-proofness are not tested anywhere.
- **Evidence:** `grep -rni minimax` over `include/`, `src/`, `python/src/`, `r/R/` finds only the Yolk solver wording (`include/socialchoicelab/geometry/yolk.h:40, 301, 317, 378, 412`). `grep -rnil "strategy.proof"` over `*.h *.cpp *.py *.R` finds nothing. Monotonicity appears only as a future idea (`docs/status/ROADMAP.md:221`), and the track that would hold the property work is "Characteristics of Voting Rules", still future (`docs/status/ROADMAP.md:54`). The rules that do exist are listed in `CHANGELOG.md:215-220` (generators, plurality, Borda, approval, anti-plurality, scoring rules, Condorcet, Pareto). Monte Carlo generators exist (`CHANGELOG.md:215`), so the Monte Carlo part is partly true.
- **Failure scenario:** A reader plans a study of minimax or strategy-proofness on this platform, or cites the README as a list of implemented features, and finds that no such function or test exists.
- **Suggested fix:** Rewrite `README.md:20` to name the rules and axiom checks that exist. Move minimax, monotonicity and strategy-proofness to the "Characteristics of Voting Rules" entry in `ROADMAP.md`. The owner should say whether the claim is meant as future work (see Open questions).
- **Also affects:** Any site or page that copies this paragraph. Not checked.
- **Coordinator note (review session, 2026-12-18):** confirmed by search. `README.md:20` lists minimax, monotonicity and strategy-proofness. In `include/`, `src/`, `python/src/` and `r/R/` the only file that contains any of the three words is `geometry/yolk.h` (the Yolk solver's own minimax step); there is no minimax voting rule and no monotonicity or strategy-proofness check. The same paragraph of the README also names the yolk and the heart, which Q1 and Q14 already cover.

### S09a-002 [P1, confirmed] Python README example calls `majority_prefers_2d` with the wrong arguments
- **Where:** `python/README.md:25`.
- **What:** The example is `scl.majority_prefers_2d(a, sq, voters)`, which passes two 2-element arrays and the voter array. The function takes four scalars and then the voters.
- **Evidence:** `python/src/socialchoicelab/_functions.py:516-522`: `majority_prefers_2d(point_a_x, point_a_y, point_b_x, point_b_y, voter_ideals_xy, dist_config=None, k=-1)`.
- **Failure scenario:** A new user runs the first code block in the README. The third line raises `TypeError` (missing `point_b_y` and `voter_ideals_xy`). This is the first library call in the Quick start.
- **Suggested fix:** Change the line to `scl.majority_prefers_2d(a[0], a[1], sq[0], sq[1], voters)`. Check the R README and `r/` equivalent for the same call (not part of this slice).
- **Also affects:** Not checked: the same example in other documents.
- **Coordinator note (review session, 2026-12-18):** confirmed by running. Every statement of every Python example in `python/README.md` was run one at a time in the Stage 8 scratch environment. Line 25 fails with `TypeError: majority_prefers_2d() missing 2 required positional arguments`. Lines 25 and 29 are the only two that fail; the other 25 statements run (the `save_plot` line was not run because it writes a file). Script and output: `/private/tmp/claude-501/s/655019594056/scratchpad/stage9/recheck/rc_9a_readme.py`, `rc_9a_readme.txt`.

### S09a-003 [P1, confirmed] Python README calls `scl.winset_is_empty`, which does not exist
- **Where:** `python/README.md:29`.
- **What:** The example is `scl.winset_is_empty(ws)`. There is no such function in the package.
- **Evidence:** `grep -rn winset_is_empty python/src/socialchoicelab/*.py` finds no definition and no export; the only match is the C declaration `python/src/socialchoicelab/_loader.py:436`. The emptiness check is a method: `Winset.is_empty(self)` at `python/src/socialchoicelab/_winset.py:65`, used as `winset.is_empty()` at `python/src/socialchoicelab/plots.py:1413`.
- **Failure scenario:** The user runs `scl.winset_is_empty(ws)` and gets `AttributeError: module 'socialchoicelab' has no attribute 'winset_is_empty'`.
- **Suggested fix:** Change the line to `ws.is_empty()`.
- **Also affects:** None in this slice.
- **Coordinator note (review session, 2026-12-18):** confirmed by running (same script as S09a-002). Line 29 fails with `AttributeError: module 'socialchoicelab' has no attribute 'winset_is_empty'`.

### S09a-004 [P2, confirmed] Known Issues says `layer_yolk` was removed from example scripts; it still exists
- **Where:** `docs/status/WHERE_WE_ARE.md:31` (Known Issues, Yolk section).
- **What:** The text says "`layer_yolk` has been removed from example scripts." The function is still exported and used.
- **Evidence:** `r/NAMESPACE` (contains `layer_yolk`), `r/R/spatial_voting_canvas.R`, `python/src/socialchoicelab/plots.py`, `python/notebooks/spatial_voting.ipynb` (the Yolk cell and a second `layer_yolk` call). `r/man/layer_yolk.Rd` exists. The Q14 decision (answered 2026-12-17, see `owner_questions.md` Q14) says `layer_yolk` is to be removed until the solver is replaced; its Implies list names the notebook cells (lines 395-399 and 424).
- **Failure scenario:** A reader who trusts this line believes the example scripts and notebook are free of Yolk, and does not look at them when the Yolk solver changes.
- **Suggested fix:** Rewrite the sentence to say `layer_yolk` is still exported and used in `python/notebooks/spatial_voting.ipynb`, until Q14 is carried out. The removal itself is Q14 work.
- **Also affects:** None.

### S09a-005 [P2, confirmed] Six milestone tags named in MILESTONE_GATES do not exist in git
- **Where:** `docs/status/MILESTONE_GATES.md:3` (the convention), and the headings at lines 7, 22, 35, 48, 61, 74, each marked "(tag: ...)" with a check mark: `phase-3`, `c-api-minimal`, `geometry-complete`, `aggregation-complete`, `c-api-extensions`, `visualization-complete`.
- **What:** The gates say each milestone was tagged. Only `v0.2.0` and `v0.3.0` exist.
- **Evidence:** `git tag -l` returns `v0.2.0 v0.3.0` only. `docs/status/project_log.md:110-113` (2026-03-03) records that the `.git` folder was deleted and the GitHub repository cleared, and `WHERE_WE_ARE.md:317` records corrupted history. The tags were probably lost then (inference, not confirmed).
- **Failure scenario:** A user runs `git checkout phase-3` or `git show geometry-complete`, which fails, or cites a tag name from the gates that does not exist.
- **Suggested fix:** Either create the tags on the commits the gates name (if the commits can be identified), or state in each heading that the tag was not kept. Owner decision (see Open questions).
- **Also affects:** `docs/status/ROADMAP.md` and `docs/status/WHERE_WE_ARE.md` where they refer to these tags (not checked line by line).

### S09a-006 [P2, confirmed] ROADMAP gives the overlay guard as both next and closed
- **Where:** `docs/status/ROADMAP.md:237` (Summary table, "Near": "Next sitting: the non-Euclidean overlay guard on the competition animation") and `docs/status/ROADMAP.md:170` ("closed, uncommitted").
- **What:** The two lines disagree about whether the guard is still to do. Line 170 is covered by Q16 (its wording is to be changed). Line 237 is not in any decision, and it still names the guard as the next task.
- **Evidence:** `CHANGELOG.md:71-80` ("Non-Euclidean overlay guard on `animate_competition_canvas()`", which "closes" the follow-up item). `scs_api.h:1926` (`scs_competition_trace_dist_config`) is in the code. `follow_up_queue.md` does not list the guard any more.
- **Failure scenario:** The next session starts work on the guard that is already done, or leaves out the step that is still open.
- **Suggested fix:** Replace the "Next sitting" sentence in `ROADMAP.md:237` with the next real step (the Fishburn paper sentence is already named there). Do this in the same save as the Q16 change to line 170.
- **Also affects:** None.

### S09a-007 [P2, confirmed] ROADMAP links to a priority guide that is no longer in the repository
- **Where:** `docs/status/ROADMAP.md:8` (table row, "Implementation Priority Guide"), `:55` (long-term list), `:297` (documentation standards); and `:153` (a `docs/references/` path for a mapping note). `docs/README.md:43, 106, 119` have the same problem with the outside-repository library (its text says the folder is outside the repository, so those three are explained and are P3 at most).
- **What:** The link target `../references/implementation_priority.md` is missing. `docs/references/` is not tracked (`git ls-files docs/references` is empty).
- **Evidence:** `doc_links.tsv` rows for `ROADMAP.md` lines 8, 55, 297 (status MISSING). `git log` shows the folder moved out of the repository in commit `d2cef8b` (2026-03-16, "Move old_codebases/ and docs/references/ out of repo"). `docs/development/... docs/README.md:43` says the library is at `SocialChoiceStudioDev/references/`.
- **Failure scenario:** A reader following the table in `ROADMAP.md` gets a dead link for the feature priority list, which is the document the table says to use for "Feature and algorithm prioritization".
- **Suggested fix:** Either copy the guide into the repository (for example as `docs/status/implementation_priority.md`, if the owner wants it tracked) or change the three links to say the document is kept outside the repository.
- **Also affects:** `docs/architecture/` and `docs/development/` documents that name the same file (Stage 9c).

### S09a-008 [P2, confirmed] The competition plan names functions, folders and files that do not exist
- **Where:** `docs/status/competition_plan.md`: C API names at lines 455-470 (for example `scs_competition_run_fixed_voters_2d`, `scs_competition_trace_positions_2d`, `scs_competition_trace_vote_totals`); enum names at 433-441 (`SCS_CompetitionStrategy` etc.); folder `include/socialchoicelab/simulation/competition/` in the Phase deliverables (lines 172-178, 257-263, 299-307, 341-347, 392-398, 539-541, and the layout at 662); `r/src/scs_bindings.c` (498); `r/tests/testthat/test-competition.R` (502), `r/R/competition_experiments.R` (545), `python/src/socialchoicelab/_competition_experiments.py` (546).
- **What:** The plan's "C API surface" section and file layout describe names that were not built. The real entry points are `scs_competition_run`, `scs_competition_run_experiment`, `scs_competition_trace_*` and `scs_competition_experiment_*` (`include/scs_api.h:1892-1967` and the names listed there). The real folder is `include/socialchoicelab/competition/` (`ls` shows `adaptation.h`, `boundary_policy.h`, `competition_types.h` under it).
- **Evidence:** `grep -o 'scs_competition[a-z_0-9]*' include/scs_api.h | sort -u` (no match for the names at lines 455-470). The header note at the top of the plan says the work is "largely implemented", but most phase sections are still written as future deliverables and milestone gates.
- **Failure scenario:** A developer or agent trusts the plan and calls `scs_competition_run_fixed_voters_2d` (undefined symbol), or creates files in `include/socialchoicelab/simulation/competition/` (a second folder beside the real one).
- **Suggested fix:** Rewrite the "C API surface" sections and the file layout to the real names and paths, or archive the plan (Open questions). Either way, add a status line that says which phases are done.
- **Also affects:** `docs/architecture/competition_design.md` (Stage 9c) may use the same names.

### S09a-009 [P2, confirmed] CONTRIBUTING links to a type-mapping document that was archived
- **Where:** `CONTRIBUTING.md:116`.
- **What:** "See `docs/status/binding_plan.md` §§ B1.2 and B1.3 for the canonical type-mapping table and the error-propagation conventions." The file is not at that path.
- **Evidence:** `doc_links.tsv` row (MISSING). The section exists in `docs/status/archive/binding_plan_completed.md:151` (B1.2 Error handling conventions) and `:157` (B1.3 Type mapping).
- **Failure scenario:** A contributor writing a new binding follows the link to the type-mapping table and gets a 404 on GitHub, or a missing file locally.
- **Suggested fix:** Change the link to `docs/status/archive/binding_plan_completed.md`, and say it is archived.
- **Also affects:** None in this slice.

### S09a-010 [P2, confirmed] Cpp-Core rule names an archived plan at its old path
- **Where:** `.cursor/rules/Cpp-Core-And-C-API-Workflow.mdc:10`.
- **What:** "Open only the relevant section of `docs/architecture/c_api_design.md` or `docs/status/c_api_extensions_plan.md`." The plan is now at `docs/status/archive/c_api_extensions_plan.md`.
- **Evidence:** `git ls-files docs/status` does not list `docs/status/c_api_extensions_plan.md`; `git ls-files docs/status/archive` lists the archived copy. `CHANGELOG.md:246` records the archiving. The rule's line 12 is covered by Q16.
- **Failure scenario:** An agent applying this rule looks for the plan, does not find it, and either skips the check or invents its own C API section list.
- **Suggested fix:** Change the path to `docs/status/archive/c_api_extensions_plan.md`, or drop the reference because the plan is archived and `c_api_design.md` is the live document.
- **Also affects:** `.cursor/rules/File-Naming-Conventions.mdc:15` gives `docs/references/README.md` as an example of a README (a rule example, not a pointer; not a finding).

### S09a-011 [P2, confirmed] Backward-compatibility rule cites a deprecation policy that does not exist
- **Where:** `.cursor/rules/No-Backward-Compat-Until-Open.mdc:19`: "the deprecation policy in `milestone_gates.md` (First binding / 1.0)".
- **What:** The rule says the project-open deprecation policy is in `MILESTONE_GATES.md`, under a "First binding / 1.0" entry. `MILESTONE_GATES.md` has no deprecation text and no "First binding" entry.
- **Evidence:** `grep -n -i deprecat docs/status/*.md` finds no policy in `MILESTONE_GATES.md`. `grep -n -i "first binding"` over `docs/status/` finds nothing. The only deprecation section is `docs/architecture/c_api_design.md:629-638` ("Stability and deprecation"). The 1.0 entry is `MILESTONE_GATES.md:117-126`, which has no deprecation rule.
- **Failure scenario:** When the project opens, a maintainer follows the rule to find the policy, finds nothing, and has no rule for deprecating a public function.
- **Suggested fix:** Point the rule to `c_api_design.md` § "Stability and deprecation", and add a deprecation paragraph to the 1.0 gate in `MILESTONE_GATES.md` if the owner wants one (Open questions).
- **Also affects:** Q12 (deprecation wording in `c_api_design.md`) is already decided and is not repeated here.

### S09a-012 [P3, confirmed] Root and R README tells the user to open a file that git does not track
- **Where:** `r/README.md:31, 35` ("Open `r/r.Rproj` in RStudio").
- **What:** `r/r.Rproj` is not tracked; `.gitignore:132` ignores `r/*.Rproj`. It exists on the owner's Mac (`ignored_on_disk.txt`).
- **Evidence:** `git ls-files r | grep -i rproj` is empty. `.gitignore:131` also ignores `r/.Renviron`, which the README tells the user to create (that instruction is correct).
- **Failure scenario:** On a fresh clone, the step "Open r/r.Rproj" has no file to open, and the `.Renviron` step (which RStudio reads through the project) is skipped.
- **Suggested fix:** Say "If you use RStudio, create a project in `r/`" or, if the owner wants the project file tracked, remove `r/*.Rproj` from `.gitignore` (9b decision).
- **Also affects:** None.

### S09a-013 [P3, confirmed] Heart claims remain in status documents; Q1 says to report them as "to be removed"
- **Where:** `docs/status/MILESTONE_GATES.md:37, 41, 67, 136, 166`; `docs/status/ROADMAP.md:22, 31, 189-201, 243-256, 201`; `docs/status/WHERE_WE_ARE.md:33-41` (withdrawn in Q1, Implies already names this section); `docs/README.md:29` (geometry services "Yolk, Heart").
- **What:** Q1 (answered 2026-12-17) withdraws the Heart. Its Implies list names the `heart.h` code, the C API entries, the design-document sections and the WHERE_WE_ARE entry. It does not name these status lines, but its last Implies rule says to report every remaining Heart doc claim as "to be removed". This finding is that report.
- **Evidence:** `owner_questions.md` Q1 "Decision: withdraw" and "Reviewers should not review the current Heart code... Report any remaining Heart... doc claims as 'to be removed.'" Each cited line was read.
- **Failure scenario:** A reader plans to implement the Heart from a roadmap line that still lists it as a current geometry concept.
- **Suggested fix:** Mark the Heart as withdrawn in these lines, or remove them, in the Q1 change. Historical lines in `MILESTONE_GATES.md` (the 2026-03 gate for Geometry Layer 3) can say "Heart (later withdrawn, Q1)" instead of being removed.
- **Also affects:** `README.md:16` and the Yolk lines of the same documents are Q14 work (decided), not repeated here.

### S09a-014 [P3, confirmed] CHANGELOG gives 2026-03-17 for 0.3.0; the tag is dated 2026-03-18
- **Where:** `CHANGELOG.md:132` (heading `[0.3.0]`, dated 2026-03-17).
- **What:** The release heading date is one day before the tag date.
- **Evidence:** `git for-each-ref refs/tags` shows `v0.3.0 2026-03-18 4ea74b6` (annotated tag, tagged commit `38f13dc`, commit date `Wed Mar 18 18:43:17 2026`). `docs/status/MILESTONE_GATES.md:100` says "Tagged 2026-03-18". `docs/status/ROADMAP.md:162` and `docs/status/WHERE_WE_ARE.md` do not give a different date.
- **Failure scenario:** A user checks the release date against the tag and finds a one-day mismatch.
- **Suggested fix:** Change the heading to 2026-03-18, unless the owner knows the release was cut on 17 March (Open questions).
- **Also affects:** None.

### S09a-015 [P3, confirmed] CHANGELOG has no entry for a packaging fix that changes what the Python wheel contains
- **Where:** `CHANGELOG.md` `[Unreleased]` (lines 5-130): no entry for commit `3d679b0` (2026-10-10, "fix(python): include git-ignored scenario JSON via hatch artifacts").
- **What:** The commit adds three lines to `python/pyproject.toml`, so the built wheel now includes the git-ignored scenario JSON. The `[Unreleased]` section covers the scenario fix (`CHANGELOG.md:111-122`) but not the packaging change.
- **Evidence:** `git show --stat 3d679b0` lists `python/pyproject.toml | 3 +++`. `pyproject.toml:30-33` is the hatch wheel section. `grep -n hatch CHANGELOG.md` finds nothing.
- **Failure scenario:** A user who installs from a wheel built before and after this change sees different package contents, with no note explaining it.
- **Suggested fix:** Add a short "Fixed" entry under `[Unreleased]` for the wheel contents.
- **Also affects:** None.

### S09a-016 [P3, confirmed] Python README shows an old C API version
- **Where:** `python/README.md:106` (expected output `{'major': 0, 'minor': 1, 'patch': 0}`).
- **What:** The compiled C API version is 0.2.0.
- **Evidence:** `include/scs_api.h:29-31` (`SCS_API_VERSION_MAJOR 0`, `MINOR 2`, `PATCH 0`). `docs/status/MILESTONE_GATES.md` and Q11 (packages 0.3.0, C API 0.2.0) are the decided numbers. The output in the README is the 0.1.0 of the earlier release.
- **Failure scenario:** A user runs the verify step, sees 0.2.0, and thinks the install is wrong.
- **Suggested fix:** Show `{'major': 0, 'minor': 2, 'patch': 0}`, or write "prints the C API version, currently 0.2.0".
- **Also affects:** None.

### S09a-017 [P3, confirmed] Documentation index leaves out three architecture documents
- **Where:** `docs/README.md:16-46` (the ownership table) and `docs/README.md:61-103` (the layout tree). The index rule (`docs/README.md:137`, "When adding new docs, add them to this index") is not followed for these files.
- **What:** Three documents that exist are not in the index or the tree: `docs/architecture/canvas_overlay_schema.md`, `docs/architecture/competition_canvas_widget.md` and `docs/architecture/rendering_consolidation_evaluation.md`.
- **Evidence:** `git ls-files docs/architecture` lists all three. Neither table nor tree mentions them (search for "canvas_overlay", "competition_canvas_widget" and "rendering_consolidation" in `docs/README.md` finds nothing).
- **Failure scenario:** A reader looking for the canvas overlay format or the rendering decision does not find it from the index.
- **Suggested fix:** Add one row to the table for each file, and one line each to the tree.
- **Also affects:** None.

### S09a-018 [P3, confirmed] Security policy gives no contact route
- **Where:** `SECURITY.md:12`: "Report it to the maintainers privately (e.g. via the repository's contact mechanism or the SocialChoiceStudio project)."
- **What:** The policy names no address, form or channel. The phrase "the repository's contact mechanism" is a placeholder: the repository has no such mechanism in its files.
- **Evidence:** `grep -n "@\|mailto\|contact\|security" SECURITY.md` finds only this line. `CONTRIBUTING.md:122` also points to "the maintainers through the SocialChoiceStudio project" with no address.
- **Failure scenario:** A person who finds a vulnerability does not know where to send it, and may open a public issue, which the policy asks them not to do.
- **Suggested fix:** Name one private route (for example a GitHub private vulnerability report, if enabled, or an address the owner chooses). Owner decision (Open questions).
- **Also affects:** None.

## Open questions

1. **Keep `docs/status/project_log.md`?** It ends on 2026-03-30 and has no entries for the October work. Options: (a) keep it and add entries for the October and December work (it is the only narrative of why decisions were taken, which `CHANGELOG.md` does not give); (b) move it to `docs/status/archive/` with a short note that it stops in March; (c) delete it, and rely on `CHANGELOG.md` and git history. Q16 says the status set should be one slim file, which points to (b) or (c). The owner decides.
2. **Archive `docs/status/competition_plan.md`?** The plan says the work is largely implemented (`competition_plan.md:7-16`), but its phase sections are still written as future work and name functions and folders that were not built (S09a-008). Options: (a) archive it, as the other completed plans are; (b) keep it and rewrite the phase sections as a status record. My recommendation is (a), with a link from `ROADMAP.md`.
3. **The six milestone tags (S09a-005).** Were `phase-3`, `c-api-minimal`, `geometry-complete`, `aggregation-complete`, `c-api-extensions` and `visualization-complete` ever created? The 2026-03-03 history loss suggests they were lost. Options: create them on the commits the gates name (if the commits can be identified), or change the gate headings to say the tag was not kept.
4. **Is the root README's minimax, monotonicity and strategy-proofness paragraph (S09a-001) meant as future work?** If yes, move it to the ROADMAP. If the owner has code for these in another place (a branch, the paper, or the website), say where, so the README can point to it.
5. **Release date of 0.3.0 (S09a-014):** 17 March (the CHANGELOG) or 18 March (the tag and commit)?
6. **Should the R README's RStudio step (S09a-012) stay for the owner's Mac only**, or should `r/r.Rproj` be tracked?
7. **The release note for 0.2.0 names `scs_is_condorcet_consistent`, `scs_is_majority_consistent` and `scs_pairwise_ranking` (`CHANGELOG.md:207`).** None of these appears in the code (`doc_code_names.tsv`). The release is history, so I did not report it as a defect. Did these names ever exist, or was the note wrong when written? Checking the 0.2.0 tag would settle it, and the owner may want a one-line note in the CHANGELOG.
8. **Heart in gate history (S09a-013):** should the history lines in `MILESTONE_GATES.md` say "later withdrawn", or be removed?

## Out-of-slice notes

- `docs/status/archive/README.md` lists three archived files that are not in its table (`binding_decisions_resolved.md`, `binding_plan_completed.md`, `visualization_plan.md`). The file is inside the archive, which this stage does not review (Q17), so it is not a finding. Stage 9c or the owner may want to add the rows.
- `r/man/` and `r/docs/`: not reviewed here (Stage 9d).
- `docs/status/WHERE_WE_ARE.md:59` says "32 of 34 bundled scenarios have no status quo point" and, in the same bullet, "filtered to the 3 that do". 34 minus 3 is 31. The line is in the session log that Q16 moves to the archive, so no finding is raised. The arithmetic should be fixed in the moved text or dropped.
- `CONTRIBUTING.md:36-41` says the pre-push hook runs `R CMD check` and `pytest`. The hook is Stage 9b.

## Prepared checks

Rows from the prepared files that cover slice 9a. Row numbers are as in `$S9`.

- `doc_links.tsv`:
  - CASE DIFFERS rows in `CONTRIBUTING.md`, `README.md`, `docs/README.md`, `docs/status/ROADMAP.md`, `docs/status/MILESTONE_GATES.md` (`docs/development/development.md`, `docs/development/git_reference.md`, `docs/architecture/design_document.md`): decided (Q17), not reported.
  - MISSING `CONTRIBUTING.md:116` (`docs/status/binding_plan.md`): S09a-009.
  - MISSING `docs/status/ROADMAP.md:8, 55, 297` (`../references/implementation_priority.md`): S09a-007.
  - ok rows: checked against `git ls-files`; no finding.
- `doc_path_mentions.tsv`:
  - `.cursor/HANDOFF.md:8` (`.cursor/plans/nontechnical-user-release_61acb40c.plan.md`): decided (Q16).
  - `.cursor/rules/Cpp-Core-And-C-API-Workflow.mdc:10`: S09a-010.
  - `.cursor/rules/File-Naming-Conventions.mdc:15` (`docs/references/README.md`): a rule example of a README name, not a pointer; not a finding.
  - `CONTRIBUTING.md:51` (`.git/hooks/`): generic instruction; not a finding.
  - `docs/README.md:26, 55, 132` (`project_log.md`), `:28`, `:39`, `:41`, `:122`: CASE DIFFERS, decided (Q17).
  - `docs/README.md:43, 106, 119` (`../references/`, `SocialChoiceStudioDev/references/`): the text says the folder is outside the repository; explained in S09a-007.
  - `docs/status/PROJECT_LOG.md:89, 110, 111, 131, 133`: history entries (for example the removed `tests/CMakeLists.txt` and the removed GitButler files); not defects.
  - `docs/status/ROADMAP.md:153` (`docs/references/`): part of S09a-007.
  - `docs/status/WHERE_WE_ARE.md:5`: decided (Q16). `:277-425` (`consensus_plan*.md`, `tests/CMakeLists.txt`, `roadmap.md`, `milestone_gates.md`, `Phase2Changes.md`, `docs/references/`, `agent_discussions/`): session log lines that Q16 moves to the archive; no finding.
  - `docs/status/competition_plan.md:172-662`: S09a-008.
  - `docs/status/follow_up_queue.md:27` (`.claude/settings.json`, a to-do to add the file) and `:27` (`old_codebases/`, a deliberate block): planned or intended; not defects.
- `doc_code_names.tsv`:
  - `SCS_Competition*` and `scs_competition_*` at `docs/status/competition_plan.md:433-469`: S09a-008.
  - `animate_competition_trace`, `plot_competition_trace` (`competition_plan.md:584-585`): names in the planned Phase J; S09a-008.
  - `scs_bindings` (`competition_plan.md:498`): S09a-008.
  - `finalize_plot`, `fig.write_html`, `fig.write_image`, `plotly::save_image` (`CHANGELOG.md:36, 182-183`, `ROADMAP.md:130`, `rendering_consolidation_evaluation.md` is Stage 9c): history of removed API (ROADMAP:130 says it was removed); not defects.
  - `scs_is_condorcet_consistent`, `scs_is_majority_consistent`, `scs_pairwise_ranking` (`CHANGELOG.md:207`): open question 7.
  - `export_script` (`ROADMAP.md:48`) and `read_scenario` (`ROADMAP.md:351`): planned long-term items; not defects.
  - `scs_my_function` (`ROADMAP.md:364`): a placeholder example in the wrapper-template note; not a defect.
  - `SetUp` (`WHERE_WE_ARE.md:445`), `testthat::test_dir` (`.cursor/HANDOFF.md:72`): `SetUp` is a session-log mention moved by Q16; `testthat::test_dir` is a real function of the `testthat` package.
- `unsaved_claims.txt`:
  - `.cursor/HANDOFF.md:4, 13, 16, 18`: Q16.
  - `docs/status/WHERE_WE_ARE.md:5, 48, 50`: Q16.
  - `docs/status/ROADMAP.md:170`: Q16 (the wording change); S09a-006 is the separate line 237.
  - `.cursor/rules/Check-State-And-Tailor.mdc:9`: a rule that asks for a check of "uncommitted changes"; an instruction, not a claim. Dismissed.
  - `docs/development/DEVELOPMENT.md:20` and `docs/development/Git_Reference.md:43, 175`: not in slice 9a (Stage 9c).
- `git_log.txt`: used for the Q16 history, the v0.3.0 tag commit (`38f13dc`) and the 2026-03-16 `docs/references` move (`d2cef8b`). `git_tags.txt`: used in S09a-005 and S09a-014 (it matches `git for-each-ref`).
- `names_git_vs_mac.txt`: `PROJECT_LOG.md` and `Git_Reference.md`: decided (Q17).

## Leads checked

- Q16 "For reviewers", item 1 (stale statements beyond the Q16 list, one finding per document): `WHERE_WE_ARE.md` lines 31 and 59 → S09a-004 and the arithmetic note (out-of-slice); `ROADMAP.md` lines 237 and 22, 31 → S09a-006 and S09a-013.
- Q16 item 2 (other documents that say work is unsaved, or "in the working tree"): none beyond the Q16 list, after `unsaved_claims.txt` was checked line by line. `Check-State-And-Tailor.mdc` is an instruction (dismissed).
- Q16 item 3 (Known Issues of `WHERE_WE_ARE.md`, lines 15-41, against Q1 and Q14): Heart section (33-41) → Q1, and S09a-013 for the status lines that remain; Yolk section (17-31) → S09a-004. The LP-yolk description and its citations were not checked (the Yolk research is in Stage 2b).
- Q16 item 4 (`PROJECT_LOG.md`, `MILESTONE_GATES.md` and `ROADMAP.md` against `git_log.txt` and `CHANGELOG.md`): `MILESTONE_GATES.md` → S09a-005, S09a-013, S09a-014 (the CHANGELOG date is in the other direction); `ROADMAP.md` → S09a-006, S09a-007; `PROJECT_LOG.md` → open question 1.
- Q16 item 5 (keep `PROJECT_LOG.md`?): open question 1.
- `CHANGELOG.md` against the history: each release heading against `git_tags.txt`: `0.2.0` (2026-03-08, tag 2026-03-08) matches; `0.3.0` → S09a-014. The `[Unreleased]` section against the saves since the last tag: 3d679b0 → S09a-015; the other user-visible saves are present (for example 16ea4e8, ec5f91f, fbc52da, a640587, aa19b05, 01f5aba). A duplicated item: none found.
- `ROADMAP.md` and `MILESTONE_GATES.md`: items marked open that the history shows done, and items marked done that are not: the Layer 7 and visualization items match `CHANGELOG.md`. Items changed or cancelled by Q1 to Q18 and not named in their Implies lists: Heart → S09a-013; Yolk status lines → Q14 (decided).
- `competition_plan.md` (696 lines): finished or current? Partly current (its header says "largely implemented") and partly future (phase sections). Names and folders → S09a-008. Archive? → open question 2.
- READMEs: install and run steps: root `README.md` has no install steps (checked). `CONTRIBUTING.md` steps: `lint.sh format`/`lint` (`lint.sh:120-130`), `cmake --build build --target scs_api` (`CMakeLists.txt:326`), `pip install -e "./python[dev]"` (`pyproject.toml:25`), `cd build && ctest -LE benchmark` (not run; `ctest` in `build/` exists after the configure step) → S09a-009. `docs/README.md`: all links in the index checked against `git ls-files` → S09a-017, S09a-007. `python/README.md`: functions checked (listed in Contracts) → S09a-002, S09a-003, S09a-016. `r/README.md`: `calculate_distance` exported, `devScript_MAIN.R` exists, `r.Rproj` not tracked → S09a-012. The same instruction given differently in two documents: `CONTRIBUTING.md:80` says `R CMD INSTALL r/`; `r/README.md:41-43` says `devtools::install()`. Both work; the difference is only the tool. Not a finding, noted for Stage 9b.
- `SECURITY.md` and `CONTRIBUTING.md`: contact route → S09a-018; versions and process steps: no placeholder version found. The process steps in `CONTRIBUTING.md` were checked against the rule files (for example `./lint.sh format` before commit matches `scripts/pre-commit.sh`, checked in Stage 9b).
- Rule files and `CLAUDE.md`: a rule that names a file that does not exist → S09a-010 (Cpp-Core), S09a-011 (No-Backward-Compat, policy not in the named file). Two rules that contradict each other: none found (Approval-Before-Implementing and Verify-Library-Behaviour are compatible: one asks for approval before edits, the other for documentation lookup before a proposal). A rule that contradicts an owner decision: No-Backward-Compat's historical-algorithm exception names "1980s yolk and heart algorithms" (`.mdc:16`); Q1 withdraws the Heart, so this example is out of date. Not a finding; noted for the owner. Q12 against No-Backward-Compat is known and not repeated. Workspace rule Q15: known.
- Other documents under `docs/` whose name breaks the naming rule: only the seven Q17 files (outside `docs/reviews/`, `docs/site/`, `r/docs/`). `docs/status/competition_plan.md`, `follow_up_queue.md`, `docs/status/archive/*` and the other `docs/` files in slice 9a use `snake_case.md` or the README form. None found beyond Q17.
- Links whose target does not exist under either spelling: `docs/README.md:43` (outside repository, explained), `ROADMAP.md:8, 55, 297` → S09a-007; `CONTRIBUTING.md:116` → S09a-009. The `archive/` links were not reported (Q17).
- The rendering and Plotly claims in `ROADMAP.md:130` and `CHANGELOG.md:33-38`: checked against `python/pyproject.toml` and `r/DESCRIPTION`. `grep -il plotly` on both finds nothing, so "Plotly removed from dependencies" is true. Not a finding.
- The `CHANGELOG.md` claim that `save_plot()` raises for PNG and SVG (`CHANGELOG.md:37-38`): not checked in code (Stage 7 covers the plotting layer). Not a finding.
- `README.md:16` (yolk and heart) → Q14 decided. `README.md:56` (over 300 unit tests): Python alone has 302 tests per `.cursor/HANDOFF.md:70`, C++ has 34 suites; the claim is plausible and not checked further.
