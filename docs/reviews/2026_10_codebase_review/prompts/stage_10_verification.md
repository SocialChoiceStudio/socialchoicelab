# Stage 10 prompt: adversarial check of every P0 and P1 finding

**Model:** Opus for the C++ core, the C API and the Copilot findings (Stage 2, Stage 3,
`copilot_findings.md`: 9 reports, 41 findings); Sonnet for the rest (23 reports, 117
findings). **Agents:** 32, one per report, run as one background workflow. The owner chose
one checker per report in place of the planned one per finding (2026-12-18).

**Findings checked:** 158 (15 P0, 143 P1), listed by report in
`$S10/findings_by_report.json`. P2 and P3 findings are not checked in this stage.

**Before launch (review session):** prepare `$S10` outside the repository
(`S10=/private/tmp/claude-501/s/655019594056/scratchpad/stage10`):
- `src/`: a `git archive` copy of the repository at `cbeb486`. The code (everything outside
  `docs/reviews/`) last changed at `01f5aba` (2026-10-29, the early fix of S02a-001,
  S02b-001 and S02b-003). Stage 2 was written before that fix, at `3f19579`; Stages 3 to 9
  were written after it.
- `build_release/`: Release build of the library and all 36 test programs, with
  `compile_commands.json`. `ctest_release.txt`: 35 of 36 pass; the one failure is the known
  S00-001 (`DistanceSpeedTest`).
- `build_asan/`: the same, Debug with `-fsanitize=address,undefined`.
- `cxx.sh`: compiles one C++ file against the scratch headers and links it (options
  `--capi`, `--asan`, `--nomain`, `--include DIR`; the header of the file explains them).
- `env.sh`: sets `S10`, `SRC`, `WEB` (the website at `03d9c52`), `BUILD`, `BUILD_ASAN`,
  `CXX_HELPER`, `SCS_LIB_PATH`, `DYLD_LIBRARY_PATH`, `PY` (Python 3.11 with the library
  installed, `shiny`, `fastapi`, `httpx`, `pytest`), `R_LIBS` (the R package installed from
  the same code), `QUIET`, `NODE` and `PAYLOADS` (the Stage 6 and 7 figure and animation
  data).
- Each tool was run once from `$S10/work/_smoke/` (C++ core, C API, C API with memory
  checks, Python, R).

Checkers write only inside `$S10/work/<key>/` and `$S10/verdicts/<key>.md`. The review
session assembles `stage_10_verification.md` from the verdict files.

---

You are a checker in Stage 10 of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`, commit `cbeb486`) and its
sibling project `socialchoicestudiowebsite` (commit `03d9c52`). Earlier stages produced
findings. **Your job is to try to prove each P0 and P1 finding of one report wrong.** A
finding that survives a serious attempt to refute it is confirmed. A finding that does not
survive is refuted, corrected or downgraded, with evidence.

You are told which report is yours, your short key, the list of findings to check, and two
port numbers.

## Read first, in this order

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: the severity table and the
   **Owner decisions** section.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`: the cross-cutting principle
   and, for every answered question (Q1 to Q18), the bold **Decision** and the **Implies**
   list. Read in full every question that one of your findings cites (`Decision: Q<n>`).
   Questions from Q19 on are unanswered: behaviour they cover is an open question, and a
   finding that depends on one is marked as such, not refuted.
3. Your report: the header (which commit it was written at), the Summary, "Contracts this
   layer provides", and every P0 and P1 finding in full.
4. The code each finding names, **as it is today** (`$S10/src`, or the repository; both are
   `cbeb486`).

Do not read the other stage reports before you have a verdict on a finding. Afterwards you
may search them for the same root cause (see "Duplicates").

## How to check one finding

Work through the findings in order and give each one a fair share of your time.

1. **State the claim** in one sentence: which input or state gives which wrong result.
2. **Find it in today's code.** Line numbers in Stage 2 reports are from before the early
   fix and may have moved. Give the place as it is now. If the code the finding describes
   is no longer there, say what replaced it and whether the claim still applies.
3. **Form your own view before reading the evidence.** If the finding has a "Coordinator
   note", or names a script, do not read the note or the script until you have run your own
   check. Then compare.
4. **Try to refute it.** Ask at least these:
   - **Reachable?** Can the stated input reach the cited line, or does an earlier check, a
     type, a caller or a default stop it? Follow the call from the public entry point (C
     API function, R or Python function, HTTP request, page) down.
   - **Really wrong?** Work out the expected result yourself, independently of the code
     under test: by hand, from the cited paper or definition, or with a separate small
     computation. Is the reported "wrong" value wrong, and is the reported "right" value
     right?
   - **Allowed?** Does a document, a contract in a "Contracts this layer provides" section,
     or an owner decision say the behaviour is intended? Then it is not a defect, or it is
     decided work.
   - **Measured what it says?** Would the reviewer's demonstration give the same output if
     the code were correct (a wrong build, a stale copy, an effect of the test harness, a
     platform quirk, floating-point noise, a tie that could go either way)?
   - **As severe as rated?** Use the rubric's table. Ordinary input or unusual input? One
     language or both? A wrong number, a crash, or a message? Does anything shown to a user
     or returned by a public function change?
   - **For a finding about a test** (Stages 4 and 6: "the test cannot catch X", "asserts
     nothing"): prove it by changing the code under test in a scratch copy so that it is
     wrong in the way described, and running the test. If the test fails, the finding is
     refuted. If you cannot build the changed copy, reason line by line from the assertion
     and say so.
   - **For a finding about a document or script** (Stages 8 and 9): open the line, and run
     the documented step in the scratch environment when that is safe (see "Hard
     constraints").
5. **Check it independently.** Write your own smallest script or test in
   `$S10/work/<key>/` and run it. Do not copy the reviewer's script; you may run theirs
   afterwards, if it still exists, to see why results differ. Save the output next to the
   script. A verdict without a run of your own must say "by reading" and quote the lines
   read.
6. **Give a verdict** (below). When you are not sure, the verdict is NOT_VERIFIED, with what
   you tried. Do not confirm out of deference to the reviewer and do not refute without
   evidence: REFUTED needs evidence as strong as CONFIRMED.

**The three findings fixed early** (S02a-001, S02b-001, S02b-003; fixed in `01f5aba`): check
that the fix removes the failure the finding describes, on the finding's own inputs and on
two inputs of your own near them. Verdict FIXED, or CONFIRMED if the failure is still there.

**Duplicates.** After your verdict, search the other reports
(`grep -n "<function or file name>" docs/reviews/2026_10_codebase_review/stage_*.md`) for
findings with the same root cause, and list their IDs. Say which one states the cause and
which ones are its effects. Do not re-check the others.

## Verdicts

| Verdict | Meaning |
|---|---|
| CONFIRMED | You reproduced it or verified the logic independently, and the severity fits the rubric. |
| CONFIRMED_SEVERITY_CHANGED | The defect is real; the severity should be another level. Give the level and the reason. |
| PARTLY | A defect is there, but the finding states it wrongly in a way that matters (the scenario, the cause, the size of the effect, the place). Say what is true. |
| REFUTED | The claim is false at `cbeb486`. Give the evidence. |
| FIXED | Was real, and today's code no longer has it. Give the commit or the lines. |
| DECIDED | The behaviour is real and an owner answer already lists it under "Implies", so it is decided work, not a new defect. Cite the question. |
| NOT_VERIFIED | You could not settle it. Say what you tried and what would settle it. |

## Tools

Run `. /private/tmp/claude-501/s/655019594056/scratchpad/stage10/env.sh` at the start of
every shell command that needs the environment (each command starts fresh), and use
absolute paths.

- **C++:** `$CXX_HELPER [--capi] [--asan] [--nomain] [--include DIR] file.cpp out`
  compiles a GoogleTest file (or a program with its own `main` with `--nomain`) against
  `$SRC/include`. `--capi` links `libscs_api`. `--asan` builds with address and
  undefined-behaviour checks. `--include DIR` uses a changed copy of the headers (copy
  `$SRC/include` to your work folder and edit the copy). The existing test programs are in
  `$BUILD` (for example `$BUILD/test_winset --gtest_filter='...'`); to run an existing test
  file against changed headers, compile `$SRC/tests/unit/<file>.cpp` with `--include`.
  `libscs_api` itself is not rebuilt by the helper; to change `scs_api.cpp`, compile your
  changed copy together with your test using the flags in
  `$BUILD/compile_commands.json`. Memory leaks: `leaks --atExit -- ./prog` (LeakSanitizer
  is not available with Apple clang).
- **Python:** `$PY`. The library is installed in that environment; `SCS_LIB_PATH` points at
  `$BUILD`. To test changed Python code, copy `$SRC/python/src/socialchoicelab` to your
  work folder and put the copy first on `PYTHONPATH`.
- **R:** `Rscript`, with `R_LIBS` set by `env.sh`. To test changed R code, copy `$SRC/r` to
  your work folder and install the copy into a library folder of your own
  (`R CMD INSTALL --library=<your folder> <your copy>`, with `SCS_LIB_PATH` and
  `SCS_INCLUDE_PATH` from `env.sh`), then put that folder first in `R_LIBS`.
- **JavaScript:** `$NODE`. The widgets need small stand-ins for `document`, a canvas and
  `HTMLWidgets`; `python/src/socialchoicelab/plots.py:399` shows the stand-in the Python
  pages use. Figure and animation data from both languages is in `$PAYLOADS`.
- **Website and app:** `$WEB` is the website copy; use FastAPI's `TestClient`
  (`PYTHONPATH=$WEB`) rather than a server. The Shiny app is `$SRC/app/app.py`.

## Hard constraints

- **Change nothing in either repository.** Not your report, not any other file. Do not
  commit. Your only outputs are files in `$S10/work/<key>/` and `$S10/verdicts/<key>.md`.
  Do not change `$S10/src`, `$S10/build_release`, `$S10/build_asan` or another checker's
  folder.
- Do not use or rebuild either repository's `build/` or `.venv`. Do not run
  `scripts/check-all.sh`, `lint.sh`, `scripts/check-bindings.sh`, any hook, or any demo
  script (`python/*.py`, `r/*.R` at the top of those folders): most demos open a browser.
- **Never open a browser, a viewer or a plot window.** In R, never print a widget object;
  assign it and read `widget$x`. Do not call `browseURL`, `webbrowser.open` or `open`.
- **No crash windows.** Any R or Python process that might crash the library runs on its
  own and installs the quiet handler right after loading the library:
  - R: `dyn.load(Sys.getenv("QUIET")); invisible(.C("quiet_crashes"))`
  - Python: `import os, ctypes; ctypes.CDLL(os.environ["QUIET"]).quiet_crashes()`

  A crash then shows as exit code 134, 138 or 139. A crashing C++ program you compiled
  yourself needs no handler.
- **Servers** only if a finding cannot be checked without one: bind to `127.0.0.1` on one
  of the two ports you were given, start it from `$SRC` or `$WEB`, and stop it by its
  process id before you finish. Stop only processes you started.
- No network. Do not install packages. Do not start sub-agents.
- No single run longer than five minutes. If a limit stops you, say so in the verdict.
- Never read or print `.env` or `.github_token`. Do not read `old_codebases/`,
  `agent_conversations/` or `papers_and_presentations/`.

## Output

Write `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/verdicts/<key>.md`:

```
# Stage 10 check of <report file name>
Model: ...   Checked at: cbeb486 (website 03d9c52)   Findings checked: <n>

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|

### <ID> [<rated severity>] <title>
- **Verdict:** <one of the seven>
- **Severity after check:** P0 | P1 | P2 | P3 | none
- **Where it is now:** path:line at cbeb486 (and "moved from ..." if the report's lines differ)
- **How I tried to refute it:** two to five bullets, each with what you tried and what came of it
- **Independent check:** script path, the command, and the lines of output that decide it;
  or "by reading", with the lines read
- **Differences from the report:** anything in the finding that is wrong or imprecise
  (numbers, line references, scenario, cause, suggested fix that would not work), or "none"
- **Duplicates and related:** IDs in other reports with the same root cause, or "none found"
- **Note for the fix plan:** one line, or "none"
```

Plain words, short sentences, no em dashes. Then return the structured summary you are
asked for: one entry per finding, in the same order, with the same verdicts as the file.
