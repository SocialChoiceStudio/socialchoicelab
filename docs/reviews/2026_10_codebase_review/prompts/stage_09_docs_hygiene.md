# Stage 9 prompt: documents and repository housekeeping

**Model:** Haiku, medium effort. **Agents:** 4, one per slice (9a, 9b, 9c, 9d), run in
parallel. Each agent is told which slice it owns; everything above "Slices" applies to all.

**Change from the plan:** the plan had two agents (9a documents, 9b housekeeping). Counted at
`cd45c04`, the documents are 7,200 lines (425 KB) and the housekeeping files 7,300 lines
(268 KB), each more than twice the 3,000-line target of the Stage 1 map. Each half is split
in two: 9a and 9c are documents, 9b and 9d are housekeeping. Where Q16 and Q17 say
"Stage 9a" they mean 9a and 9c; where they say "Stage 9b" they mean 9b and 9d.

**Before launch (review session):** prepare `$SCR/stage9` outside the repository
(`SCR=/private/tmp/claude-501/s/655019594056/scratchpad`). `README.txt` there lists every
file. In short:
- `src/`: a `git archive` copy of the whole repository at `cd45c04`. File names in it are
  the names git records, which are the names on GitHub.
- For the documents: `doc_links.tsv` (91 relative links: 72 ok, 10 differ in letter case,
  9 missing), `doc_path_mentions.tsv` (97 backticked paths that are not tracked files),
  `doc_code_names.tsv` (36 function-like names that appear nowhere in the code),
  `unsaved_claims.txt` (12 lines), `names_git_vs_mac.txt` (2 files), `git_log.txt`,
  `git_tags.txt`, `docs_in_scope.txt`.
- For housekeeping: `tracked_files.txt` (800), `ignored_but_tracked.txt`,
  `ignored_on_disk.txt`, `bash_n.txt` (all 11 shell scripts parse), `cmake_tests_vs_files.txt`
  (all 36 test files are built), `sizes.txt`, `dup_assets.txt` (5 script files and 34
  scenario files identical in R and Python), `demo_py_names.txt`, `demo_r_names.txt`,
  `roxygen_diff.txt` (the saved R help pages against a fresh roxygen2 7.3.3 run on a scratch
  copy: 99 lines of difference).

Agents use these read-only. Nothing was run from the repository itself, and no demo script
was run (most of them open a browser).

---

You are running Stage 9<slice> of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`), commit `cd45c04`. This
stage reviews what surrounds the code: the documents (slices 9a and 9c) and the repository's
housekeeping (slices 9b and 9d). You look for statements that are false, pointers that lead
nowhere, things that exist twice and disagree, and files and steps that no longer do what
they say.

The package code has not changed since Stage 5 (`95f1860`); only review documents have.

## Read first, in this order

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: rules, severity, finding
   format, and the **Owner decisions** section. Follow it exactly.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`, lines 1 to 1103:
   - the cross-cutting principle at the top;
   - **Q16 and Q17 in full** (lines 914 to 1101), including "Background", "For reviewers"
     and "Implies". They are the contract for this stage;
   - for every other answered question (Q1 to Q15 and Q18): the bold **Decision** sentence
     and the **Implies** list. You need them so that you do not report again a document
     change that is already decided.
   Questions from Q19 on are unanswered; you do not need to read them.
3. `docs/reviews/2026_10_codebase_review/stage_01_architecture_map.md`, section 6 (the list
   of stated contracts; every line marked with a warning sign is a mismatch between a
   document and the code that is **already on record**) and section 8 (known issues K1 to
   K24).
4. `/private/tmp/claude-501/s/655019594056/scratchpad/stage9/README.txt`, then the prepared
   files named for your slice.

Then read **every line of every file in your slice**.

## Already known (cite the ID or the question; do not report again)

- **Q16:** every line listed in its "Background" and every change in its "Implies"
  (`WHERE_WE_ARE.md`, `.cursor/HANDOFF.md`, `ROADMAP.md:170`, the pointers to `HANDOFF.md`,
  the missing plan file and its six pointers, `scripts/end-of-session.sh:5, 33-39`,
  `git_reference.md:26-61`, `follow_up_queue.md:25-26`).
- **Q17:** the seven renames and the 100 capital-letter references to those seven files.
  In `doc_links.tsv` and `doc_path_mentions.tsv`, a row whose status is "CASE DIFFERS" and
  whose target is one of the seven files is decided work.
- **Q11 "Implies":** the version numbers (CMake 0.1.0, C API 0.2.0, packages 0.3.0).
  **Q12 "Implies":** the deprecation wording in `c_api_design.md`. **Q1 and Q14 "Implies":**
  the Heart and Yolk documents and layers named there. **Q13 and Q15 "Implies":** the
  documents named there.
- **Stage 1 map, section 6:** every mismatch marked there. **Section 8:** K1 to K24.
- **Stage 0 (`stage_00_baseline.md`, sections 8 and 9):** linter output, tracked files that
  look like build leftovers (none), the largest tracked files, the folders on disk and
  whether git ignores them, the count of TODO marks.
- **S05a-020, S05a-021:** R documentation comments that disagree with behaviour;
  `r/NAMESPACE` edited by hand. **S08-001, S08-019, S08-020, S08-028:** the Dockerfile, the
  app tests missing from CI, and false statements in `application_service_layer.md`,
  `hosted_mvp_design.md`, `nontechnical_mvp_design.md` and `app/README.md`.

For these, report only what Stage 9 adds: another document or line with the same problem
that the list missed. Give it an ID as usual and add `Decision: Q<n>` or the known ID to the
**Where** line.

## How to work

- **One finding per document and kind of problem**, listing the lines, not one finding per
  line. Twenty stale lines in one file are one finding with twenty line numbers.
- **Check before you report.** A statement about the code is checked by opening the code at
  the place named (`$S9/src` or the repository; both are the same commit). A statement
  about what was saved or released is checked in `git_log.txt`, `git_tags.txt` and
  `CHANGELOG.md`. If you cannot settle a point in a few minutes, put it under "Open
  questions" with what you saw. Do not guess.
- **A row in a prepared file is a lead, not a finding.** Open the document at that line and
  read the sentence. An example path, a planned file, or a name in a history entry that was
  true when written is not a defect. Say which rows you dismissed and why, in one line per
  group.
- **Severity for this stage.** P0 does not apply. **P1:** a document, script or check tells
  a reader to do something that fails or does harm, or states as current fact something
  false that a user or a new session would act on (a function that does not exist, a wrong
  default, a step that cannot work, a check that can never fail). **P2:** stale or
  contradictory content that will mislead later; two copies with nothing keeping them equal;
  a generated file that is out of date. **P3:** wording, dead links to minor pages,
  leftovers, naming.
- **Evidence** is `path:line` in the repository for every claim, plus the line of the code,
  history or prepared file that shows it is false.
- **Sizes.** If your slice is too large to read in full, stop and list what you did not
  read. Do not skim and report as if you had read it.

## Hard constraints

- Do not modify any repository file except your output file. Do not commit.
- **Do not run anything from the repository**: no script in `scripts/`, no `lint.sh`, no
  demo, no build, no tests, no hook. Most demo scripts open a browser. You may run
  read-only commands: `grep`, `wc`, `diff`, `cmp`, `ls`, `cat`, `git log`, `git ls-files`,
  `git show`.
- Never open a browser, a viewer or a plot window. Do not use the network. Do not install
  anything.
- Never read or print `.env` or `.github_token`. Their names appear in
  `ignored_on_disk.txt`; that is all you need.
- Do not read `old_codebases/`, `agent_conversations/` or `papers_and_presentations/`.
- Do not review `docs/reviews/` (this review), and do not report links or names inside
  `docs/status/archive/` (archived plans are left as written, Q17).
- Vendored and generated files (`three.min.js`, `docs/site/`, `r/docs/`) are not read line
  by line. Slice 9d checks only whether they are out of date and whether they belong in
  the repository.
- Do not start sub-agents.
- Put your own notes in `$S9/work<slice>/`.

## Output

Write your output file in `docs/reviews/2026_10_codebase_review/`, using the structure in
the rubric (header, Summary, Contracts, Findings, Open questions, Out-of-slice notes).
Finding IDs are `S09a-nnn`, `S09b-nnn`, `S09c-nnn` or `S09d-nnn`. "Contracts this layer
provides" is, for this stage, a short list of what Stage 11 may rely on (for example: "all
36 test files are built", "the two copies of every script file are identical today"). After
Findings, add:

```
## Prepared checks
One line per prepared file named for your slice: rows that became findings (IDs), rows that
are decided work (Q16, Q17 or another ID), rows dismissed (why).

## Leads checked
One line per lead listed for your slice: lead → finding ID / already known (ID) / not a
defect (why).
```

Do not use em dashes in the report. When done, reply with: your Summary section, the list of
finding IDs with severity and title, and any open questions for the owner.

---

## Slices

Line counts are at `cd45c04`.

### 9a: status documents, root documents and rule files → `stage_09a_docs_status.md`

**Files (about 2,960 lines):** `docs/status/WHERE_WE_ARE.md` (445), `ROADMAP.md` (368),
`MILESTONE_GATES.md` (166), `PROJECT_LOG.md` (181; on the Mac it is `project_log.md`),
`competition_plan.md` (696), `follow_up_queue.md` (31), `docs/status/archive/README.md`;
`docs/README.md` (137); the root `README.md` (62), `CHANGELOG.md` (256), `CONTRIBUTING.md`
(122), `SECURITY.md` (17), `CLAUDE.md` (19); `python/README.md` (133), `r/README.md` (86);
`.cursor/HANDOFF.md` (87); the nine files in `.cursor/rules/` (150).

**Prepared files:** `doc_links.tsv`, `doc_path_mentions.tsv`, `doc_code_names.tsv`,
`unsaved_claims.txt` (rows for your files only), `git_log.txt`, `git_tags.txt`,
`names_git_vs_mac.txt`.

**Leads:**
- **Q16 "For reviewers", every item.** Stale statements, one finding per document, beyond
  the lines Q16 lists. Other documents that say work is unsaved (`unsaved_claims.txt`).
  The "Known Issues" section of `WHERE_WE_ARE.md` (lines 15 to 41) against Q1 and Q14.
  `PROJECT_LOG.md`, `MILESTONE_GATES.md` and `ROADMAP.md` against `git_log.txt` and
  `CHANGELOG.md`. Whether to keep `PROJECT_LOG.md`: report as an open question with the
  options.
- **`CHANGELOG.md` against the history.** Every release heading against `git_tags.txt`
  (does the tag exist, on which date); the "Unreleased" section against the saves since the
  last tag in `git_log.txt` (a user-visible change with no entry, an entry for something
  that was later removed); the same change listed twice.
- **`ROADMAP.md` and `MILESTONE_GATES.md`:** items marked open that the code or the history
  shows are done, items marked done that are not, and items that an owner decision (Q1 to
  Q18) has changed or cancelled and that the "Implies" lists do not name.
- **`competition_plan.md`** (696 lines, a plan for work that is finished): is it marked as
  finished or does it read as current; do its type and function names exist
  (`doc_code_names.tsv` has 9 from this file); should it be in `docs/status/archive/`?
- **The READMEs** (`README.md`, `docs/README.md`, `python/README.md`, `r/README.md`,
  `CONTRIBUTING.md`): every install and run step against the files it names (does the
  script, target or file exist; is the command spelled as the script expects); every
  function shown in an example against the code (`r/NAMESPACE`, `python/src/socialchoicelab/__init__.py`);
  what each says the project contains against what exists; the same instruction given
  differently in two of them.
- **`SECURITY.md` and `CONTRIBUTING.md`:** addresses, versions and process steps that are
  placeholders or that contradict the rule files.
- **The rule files and `CLAUDE.md`:** a rule that names a file that does not exist
  (`doc_path_mentions.tsv`), two rules that contradict each other, a rule that contradicts
  an owner decision (Q12 against `No-Backward-Compat-Until-Open.mdc` is known), and the
  workspace rule that Q15 adds (known).
- **Other documents under `docs/` whose name breaks the naming rule** (Q17 "For
  reviewers"), and links whose target does not exist under either spelling
  (`doc_links.tsv`, status MISSING).

### 9c: architecture and development documents → `stage_09c_docs_design.md`

**Files (about 4,240 lines):** `docs/architecture/`: `Design_Document.md` (231),
`aggregation_design.md` (330), `application_service_layer.md` (92), `c_api_design.md` (641),
`canvas_overlay_schema.md` (246), `competition_canvas_widget.md` (69),
`competition_design.md` (218), `geometry_design.md` (548), `hosted_mvp_design.md` (91),
`indifference_design.md` (126), `nontechnical_mvp_design.md` (61),
`rendering_consolidation_evaluation.md` (307), `stream_manager_design.md` (259);
`docs/development/`: `DEVELOPMENT.md` (300), `Git_Reference.md` (195; on the Mac it is
`git_reference.md`), `sample_simulation_description.md` (278), `setup_checklist.md` (80),
`visualization_design.md` (171).

**Prepared files:** `doc_links.tsv`, `doc_path_mentions.tsv`, `doc_code_names.tsv`,
`unsaved_claims.txt` (rows for your files only), `names_git_vs_mac.txt`.

**Leads:**
- **Each document's own status line** ("Draft", "Implemented", "Planned", "not yet built")
  against what exists. A design document that describes a plan as future when the code is
  there, or as built when it is not.
- **Names that are not in the code** (`doc_code_names.tsv`): for each row in your files,
  open the sentence. Is it a function that was renamed or removed (finding), a planned one
  (is it marked as planned?), or an example?
- **Paths that are not in the repository** (`doc_path_mentions.tsv`, `doc_links.tsv`): the
  same, for files. `c_api_extensions_plan.md`, `geometry_plan.md`, `binding_plan.md` and
  `implementation_priority.md` are named in several places: are they in
  `docs/status/archive/`, somewhere else, or nowhere?
- **Two documents that describe the same thing differently:** a default value, a function
  signature, a list of supported metrics, a citation (author, year) for the same algorithm,
  the list of strategies, the list of streams, the file format of a saved animation. Report
  the pair with both lines. Stage 1 map section 6 lists the ones already found.
- **`Design_Document.md`:** the layer and file layout it describes against the folders that
  exist (`r/src/scs_bindings.c`, `python/socialchoicelab/_bindings.py` and
  `python/socialchoicelab/scs_api.h` are named and are not there).
- **`rendering_consolidation_evaluation.md`** (an evaluation of a past decision): does it
  say what was decided and when, or does it read as an open proposal? Does it describe
  Plotly functions (`finalize_plot`, `fig.write_html`) as current?
- **`visualization_design.md`:** layers it lists (`layer_heart`, `layer_cut_lines`,
  `layer_yolk`) against the code and against Q1, Q13 and Q14.
- **`DEVELOPMENT.md`, `setup_checklist.md`, `Git_Reference.md`:** every command and script
  name against `scripts/` and `lint.sh` (does the script exist, does it take that
  argument); tool versions named against `.github/workflows/ci.yml` and `CMakeLists.txt`;
  steps that Q16 removes (known); the naming-rule table against the rule file.
- **`sample_simulation_description.md`:** does the code it shows use functions that exist,
  with the arguments they take today?
- **The three documents Stage 8 covered** (`application_service_layer.md`,
  `hosted_mvp_design.md`, `nontechnical_mvp_design.md`): check links and names only; their
  false statements are S08-028.

### 9b: build, CI, scripts, hooks and ignore files → `stage_09b_build_scripts.md`

**Files (about 2,470 lines):** `CMakeLists.txt` (383), `lint.sh` (140), `scripts/`:
`check-all.sh` (126), `check-bindings.sh` (163), `check-setup.sh` (63),
`end-of-milestone.sh` (102), `end-of-session.sh` (79), `pre-commit.sh` (28),
`pre-push.sh` (59), `setup-build.sh` (163); `.github/workflows/ci.yml` (203);
`.gitignore` (133), `.cursorignore` (7), `.clang-format` (333), `.clang-tidy` (22);
`.cursor/hooks/model-advisor.sh` (122), `session-init.sh` (14);
`.cursor/skills/check-before-push/SKILL.md` (33); `python/pyproject.toml`,
`python/MANIFEST.in`, `r/DESCRIPTION`, `r/.Rbuildignore` (packaging settings only; the
code they package was Stage 5).

**Prepared files:** `tracked_files.txt`, `ignored_but_tracked.txt`, `ignored_on_disk.txt`,
`bash_n.txt`, `cmake_tests_vs_files.txt`, `sizes.txt`, `names_git_vs_mac.txt`.

**Leads:**
- **What CI runs against what the local scripts run.** Make one table: each check (C++
  build, C++ tests, sanitizers, format, lint, Python tests, R tests, R CMD check, the app
  tests, the binding checks, the documentation builds) against `ci.yml`,
  `check-all.sh`, `check-bindings.sh`, `pre-commit.sh` and `pre-push.sh`. Report a check
  that only one side runs, a check that runs with different options on the two sides, and a
  check that can pass without running anything (a missing tool treated as success, an
  `|| true`, a skipped step).
- **Each script, line by line:** an exit code that is lost (a pipe without `pipefail`, a
  command in `$( )` whose failure is ignored), an unquoted variable in a path, a path that
  assumes the current folder, a tool that is assumed installed, `rm -rf` on a variable, a
  script that changes files while it is described as a check (`lint.sh format` and the
  pre-commit hook are known to format), a message that says "passed" on a path where
  something was skipped.
- **Hooks:** how `pre-commit.sh` and `pre-push.sh` are installed (who creates the link in
  `.git/hooks/`), what a fresh clone gets, and whether `CONTRIBUTING.md` says so.
  `.cursor/hooks.json` is ignored by git (`ignored_on_disk.txt`) while the two scripts in
  `.cursor/hooks/` are tracked: are the hooks usable from a fresh clone?
- **Scripts that expect a status update every session** (Q16 "For reviewers", Stage 9b):
  `end-of-session.sh` is known; report any other script, hook or skill that does.
- **`CMakeLists.txt`:** options and their defaults; everything fetched from the network at
  configure time and whether its version is pinned; test targets that are built and not
  registered as tests, or the reverse; the two `scratch/` targets; flags that differ
  between build types; whether the `scs_api` library can be built without the tests
  (S08-001 shows the Dockerfile needs that); install rules.
- **`ci.yml`:** action versions pinned or floating; the operating systems and compiler,
  R and Python versions against what `DEVELOPMENT.md` and `pyproject.toml` say; caches;
  steps with `continue-on-error`; what triggers a run; anything the workflow uploads.
- **`.gitignore`:** rules that hide files the project needs (the `*.json` rule and the
  scenario files, `.cursor/hooks.json`); rules for folders that do not exist; folders on
  disk that are neither tracked nor ignored by a folder rule (`build17/` is known from
  Stage 0); `tmp/.gitkeep` tracked inside an ignored folder (`ignored_but_tracked.txt`).
- **Naming** (Q17 "For reviewers", Stage 9b): files outside `docs/` whose name breaks the
  rule for its type in `.cursor/rules/File-Naming-Conventions.mdc` (C++ headers, sources,
  tests, shell scripts). Use `tracked_files.txt`.
- **Packaging settings:** `pyproject.toml` (what goes into the wheel: scripts, scenario
  files, `three.min.js`; the placeholder fields), `MANIFEST.in` against the build backend
  in use, `r/DESCRIPTION` (placeholder author is S05a-021; dependencies listed against
  those the code loads), `r/.Rbuildignore` (demo scripts, `docs/`, `doc/` left in or out
  of the built package).
- **`.clang-format` and `.clang-tidy`:** only whether the scripts and CI use them and with
  which tool version.

### 9d: demo scripts, notebooks, duplicated and generated files → `stage_09d_demos_generated.md`

**Files (about 4,840 lines read in full):** the 13 Python scripts in `python/` (2,032;
`benchmark_ic.py`, `canvas_load_demo.py`, `canvas_save_demo.py`, `competition_1d_demo.py`,
`competition_2D_demo_2Cand.py`, `_3Cand.py`, `_5Cand.py`, `compound_api_demo.py`,
`compound_api_interactive_common.py`, `compound_api_interactive_demo.py`,
`devScript_MAIN.py`, `static_scenarios_demo.py`, `utility_surface_demo.py`) and
`python/compound_api_interactive_shell.html` (426); the 11 R scripts in `r/` (1,519);
`python/notebooks/spatial_voting.ipynb`, `docs/python/api/notebooks/spatial_voting.ipynb`
and `r/doc/spatial_voting.Rmd`; `docs/mkdocs.yml` (61), `r/_pkgdown.yml` (168) and the 11
pages in `docs/python/api/`.

**Not read line by line, checked as described below:** `r/man/` (92 files), `r/docs/`
(226), `r/inst/doc/`, `docs/site/` (61), the scenario files in both packages (34 each), the
script files in both packages.

**Prepared files:** `demo_py_names.txt`, `demo_r_names.txt`, `dup_assets.txt`,
`roxygen_diff.txt`, `sizes.txt`, `tracked_files.txt`.

**Leads:**
- **Each demo script against the library today.** `demo_py_names.txt` and
  `demo_r_names.txt` show that every script parses and which names it uses. For each
  script, also check the **arguments**: every library call in the script against the
  function's definition (`python/src/socialchoicelab/`, `r/R/`): an argument name that does
  not exist, a default the script's comment states wrongly, a result field the script reads
  that the function does not return. Do not run the scripts.
- **Private names in demos:** `compound_api_demo.py` and
  `compound_api_interactive_common.py` import `_check`, `_ffi`, `_lib` and
  `_to_cffi_dist`. What do they do with them, is the same thing available through public
  functions today, and what does the R twin do?
- **R and Python twins.** The demo scripts come in pairs (the same name in `python/` and
  `r/`). For each pair: the same scenario, seed, sizes and options? A script with no twin
  (`benchmark_ic.py`, `compound_api_interactive_common.py`)? The parity rule
  (`.cursor/rules/R-Python-Layer-Parity.mdc`) covers the packages; say whether the demos
  are kept in step and report differences as P3 unless one of the pair is wrong.
- **What the demos assume about the machine:** absolute paths, `devtools::load_all` with a
  path, `SCS_LIB_PATH` values, a browser opened without asking, files written into the
  repository (where, and are they ignored by git).
- **`devScript_MAIN.py` and `devScript_MAIN.R`:** what they are for, whether anything
  refers to them, and whether they belong in the repository.
- **Demo scripts and the owner decisions:** a demo that uses something an answer removes or
  changes (Heart, `layer_yolk`, `hunter_sticker`, the default tie-break, bounds). List
  them so the fix phase updates the demos; cite the question.
- **The notebook, twice:** `python/notebooks/spatial_voting.ipynb` and
  `docs/python/api/notebooks/spatial_voting.ipynb`: are they the same file (`cmp`), which
  one does `mkdocs.yml` use, and does anything keep them equal? The R vignette source is
  `r/doc/spatial_voting.Rmd` with the built page in `r/inst/doc/`: is that the layout R
  expects (`vignettes/`), and does `r/DESCRIPTION` declare a vignette builder?
- **Files that exist twice** (`dup_assets.txt`: identical today): what, if anything, checks
  that they stay identical (search `scripts/`, `ci.yml` and the tests for a `cmp` or
  `diff`); which copy is the source. Stage 1 noted this without a finding; report it once.
- **The saved R help pages are out of date** (`roxygen_diff.txt`, 99 lines): report what a
  user reading `?animate_competition_canvas` or `?CompetitionTrace` is told that is wrong
  or missing, per help page. `plot_utility_surface.Rd` is not produced by the fresh run
  (see `roxy/roxygen_run.log`): say what that means for the saved page. The `NAMESPACE`
  order is S05a-021.
- **The two generated websites in the repository** (`r/docs/`, 226 files, 4.0 MB;
  `docs/site/`, 61 files, 3.8 MB): for each, find the version and date it shows (for
  example `r/docs/index.html`, `r/docs/pkgdown.yml`, `docs/site/index.html`) and compare
  with `r/DESCRIPTION` and the history; pick three functions added since (from
  `CHANGELOG.md`) and check whether the site has them; say whether anything (a script, CI)
  rebuilds them, and whether `.cursorignore` and the README say they are generated. Do not
  judge whether they should be tracked; put that under "Open questions" with the sizes.
- **`docs/python/api/` and `mkdocs.yml`:** every module or function a page names exists;
  every public module has a page (compare with `python/src/socialchoicelab/__init__.py`);
  `service.py` and `palette.py` covered or not. **`r/_pkgdown.yml`:** every function in the
  reference index exists in `r/NAMESPACE`, and every export is in the index (pkgdown fails
  on a missing one).
- **Scenario files:** `dup_assets.txt` says the 34 files are identical in both packages.
  `hosted_mvp_design.md` says two of them were once malformed: do all 34 parse as JSON (you
  may check with `python3 -c "import json,sys; json.load(open(sys.argv[1]))" <file>` on the
  copies in `$S9/src`) and have the same set of keys?
