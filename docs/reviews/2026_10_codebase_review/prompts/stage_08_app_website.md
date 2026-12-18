# Stage 8 prompt: Shiny app, service layer and website

**Model:** Sonnet, high effort. **Agents:** 1.

**Before launch (review session):** prepare `$SCR/stage8` outside the repository
(`SCR=/private/tmp/claude-501/s/655019594056/scratchpad`):
- `src/socialchoicelab/`: a `git archive` copy of `include`, `src`, `python`, `app`,
  `CMakeLists.txt`, `docs/architecture`, `.github` and `scripts` at `10e7286`.
  `src/socialchoicestudiowebsite/`: a `git archive` copy of `backend` and `README.md` at
  `03d9c52`. The two folders are siblings, as the website expects.
- `lib/`: the Release `libscs_api` that Stage 7 built. The C++ code (`include`, `src`,
  `CMakeLists.txt`) is byte-identical between the Stage 7 copy and `10e7286` (`diff -rq`).
- `venv/`: a Python 3.11.9 environment with the library installed as a package from
  `src/socialchoicelab/python` (not editable), plus `shiny` 1.11.0, `fastapi` 0.168.3,
  `starlette` 1.11.0, `pydantic` 2.14.4, `uvicorn` 0.58.0, `httpx` 0.29.0, `numpy` 2.4.6,
  `cffi` 1.17.1 and `pytest` 8.4.2. The website's own `.venv` is unusable (it points at a
  Python that is not on the machine) and was left alone.
- `quiet.c`, `quiet.dylib`: the quiet-crash helper (source in
  `prompts/stage_07_plotting_js.md`).
- `env.sh`: sets `SCR`, `S8`, `LAB`, `WEB`, `SCS_LIB_PATH`, `DYLD_LIBRARY_PATH`, `PY`,
  `QUIET` and `NODE`, and unsets `SOCIALCHOICELAB_PYTHON_SRC` and `PYTHONPATH`.
- Baselines, run against the copies:
  - `baseline_app_tests.txt`: `app/tests`, 6 passed.
  - `baseline_service_tests.txt`: `python/tests/test_service.py`, 12 passed.
  - `baseline_python_all.txt`: `python/tests`, 307 passed.
  - `baseline_website_tests.txt`: `backend/tests`, 7 passed, 1 failed.
    `test_invalid_configured_socialchoicelab_path_falls_back_to_sibling` fails in the full
    run and passes when run alone.
- `browser_check.txt`: the review session ran the scratch website and opened it in a real
  browser. The console shows "competition_canvas.js requires scs_canvas_core.js to be loaded
  first", and after "Run simulation" the page shows the text results and the red message
  "Competition canvas renderer is not loaded." with an empty chart.

Docker is not installed on this machine, so `app/Dockerfile` cannot be built.

The agent uses these read-only.

---

You are running Stage 8 of a staged code review. This stage reviews the two front ends and
the layer between them and the library:

- in `socialchoicelab` (`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`,
  commit `10e7286`): the Shiny app in `app/` and the Python service layer `service.py`;
- in `socialchoicestudiowebsite`
  (`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicestudiowebsite`, commit
  `03d9c52`): the FastAPI backend, the browser page and its tests.

You review for a wrong number or picture shown to a user first, then crashes and requests
that fail with no useful message, then the website against the owner's decision Q15 (a thin
front end), then limits and safety for a page that strangers can reach, then tests,
contracts and design. Line numbers in this prompt are at the two commits above. The library
code has not changed since Stage 5 (`95f1860`); only review documents have.

## Read first, in this order

Paths without a project name are in `socialchoicelab`.

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: rules, severity, finding
   format, the **Owner decisions** section and the checklists. Follow it exactly.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`: the cross-cutting principle
   and every **answered** question (Q1 to Q18), including "For reviewers" and "Implies".
   **Q15 is the contract for the website: read it in full, including "Background", "For
   reviewers" and "Implies".** Also read Q3, Q4, Q5, Q7, Q8, Q9, Q10 and Q13 in full; each
   one decides behaviour that the app or the website passes on to a user. Q19 to Q48 are
   unanswered: behaviour they cover is an open question, not a defect.
3. `docs/reviews/2026_10_codebase_review/stage_01_architecture_map.md`, sections 4.6, 8, 9
   and 10.
4. The "Contracts this layer provides" sections of `stage_05c_python_infra.md`,
   `stage_05d_python_objects.md`, `stage_07b_competition_surface_bindings.md` and
   `stage_07d_competition_js.md`. They say what the library calls you will see do with bad
   input, which error classes they raise, and what the animation script expects.
5. `docs/architecture/application_service_layer.md`, `hosted_mvp_design.md` and
   `nontechnical_mvp_design.md`: the written contract for the service layer and the app.
6. `.cursor/rules/End-User-Error-Messages.mdc`, and the five rule files in the website's
   `.cursor/rules/`.
7. `/private/tmp/claude-501/s/655019594056/scratchpad/stage8/browser_check.txt` and the four
   `baseline_*.txt` files beside it.

Then read **every line of every file under "Files"** in full.

## Files (about 2,180 lines)

`socialchoicelab` at `10e7286` (835 lines):
`app/app.py` (222), `app/Dockerfile` (49), `app/requirements.txt` (4), `app/README.md` (44),
`app/tests/test_app.py` (98), `python/src/socialchoicelab/service.py` (306),
`python/tests/test_service.py` (112).

`socialchoicestudiowebsite` at `03d9c52` (1,344 lines):
`backend/app/bootstrap.py` (66), `backend/app/main.py` (77), `backend/app/models.py` (103),
`backend/app/simulation.py` (217), `backend/app/static/app.js` (122),
`backend/app/static/index.html` (212), `backend/app/static/app.css` (231),
`backend/tests/conftest.py` (11), `backend/tests/test_api.py` (189),
`backend/requirements.txt` (6), `README.md` (108), and the two `__init__.py` files (2).

Read as context only, when a call leads there: `python/src/socialchoicelab/plots.py`
(`_htmlwidgets_stub_script` at 399, `_html_from_payload` at 415, `_html_from_spatial_payload`
at 464, the competition payload at 941 to 1209, `render_spatial_voting_html` at 1552),
`_competition.py`, `_stream_manager.py`, `scenarios.py`, `__init__.py`, `CMakeLists.txt` (for
the Dockerfile) and `.github/workflows/ci.yml` (for what runs the tests). These were
reviewed in Stages 5 and 7; do not review them again.

## Already known (cite the ID; do not report again)

- **Q15 "Implies" list (decided work).** Website: `bootstrap.py`, `_load_socialchoicelab`,
  `_padded_range`, `_range_with_origin` and `_build_canvas_payload` are removed and replaced
  by a call to a new library service function; the page's scripts come from the library by
  a public route; the library is installed as a package; `README.md:23-40`,
  `backend/requirements.txt` and `.venv` are updated; the search-path tests
  (`test_api.py:125, 171`) are replaced and a script-loading test is added. Library: the new
  competition function in `service.py` with tests and docs; the payload code in `plots.py`
  split from the page wrapper; a public way to get the scripts in load order; the website
  rule in `.cursor/rules/`.
- **Q15 "Background" (checked facts).** The search-path insertion; the copied payload code
  and range helpers; the four places the copy has drifted (no strategy label on names,
  trail length from rounds + 1, no `overlays_static` and no overlay data, the private
  `_voter_point_color` with a hard-coded fallback colour); the "Final" frame paired with the
  last pre-move vote shares (S07b-001); the animation that has not worked since 2026-03-25
  (now confirmed in a browser, `browser_check.txt`); the unusable `.venv`.
- **S07a-004, S07b-002:** the Python page builders put titles and names into the page
  without escaping. Stage 8 reports only the **reach**: which text a visitor or a file can
  put into a page through the Shiny app or the website, and whether it runs.
- **S07b-001, Q34:** the last frame's vote shares. **S07d-012:** the older payload fields
  (settled: the website sends none of them).
- **S05c-010:** an input the C API rejects raises `SCSError`, which is not a `ValueError`.
  Stage 8 reports what the user of the app and of the website sees when that happens.
- **Q13 "Implies":** the local Euclidean circle in `layer_ic` and
  `layer_preferred_regions`, which `service.py` calls. **Q5 "Implies":** how winset
  emptiness is decided. **Q10 "Implies":** competition bounds inferred from the data and
  not settable from Python. **Q8 "Implies":** `hunter_sticker` is replaced. **Q4, Q7 and Q9
  "Implies":** the random-number, tie and thread-safety work in the library.
- **Stage 1 K11, K12, K13:** the Dockerfile has not been build-verified; there are no
  request, time or rate limits; only 3 of 34 scenarios have a status quo; the service layer
  is Python-only by decision. These are on record as one-line notes. Stage 8 turns K11 into
  findings with evidence (see leads). K13 is a decision: do not report a missing R
  equivalent of anything in this stage.
- **S02d-009:** memory use of a competition run at the website's largest sizes.
  **Stage 0:** `service.py:33` unused import (ruff F401).

For these, report only what Stage 8 adds: the consequence a user of the app or the website
sees, a further instance, or a reason the planned fix will not work as written.

## How to work

- **Wrong number or picture first.** For each value the app or the website shows or returns
  (the summary line and the figure in the app; every field of the `/api/competition/run`
  response, the two text panels and the animation data in the website), follow it back to
  the library call that produced it and ask whether what the user reads is what the library
  computed, under the label the user sees. A plausible wrong value is worse than a crash.
  P0 if reachable with ordinary input, P1 if it needs unusual input.
- **The website against Q15.** Go through every line of `simulation.py`, `models.py`,
  `main.py`, `app.js` and `index.html` and list each place that (a) repeats logic the
  library has, (b) uses a library name that starts with `_` or a module path that is not
  part of the public interface, (c) hard-codes something the library owns (a name, a list
  of allowed values, a default, a colour, a file name, a stream name, a field name of the
  animation data), or (d) makes a modelling decision that belongs in the library (how
  voters are drawn, which distance is used, how headings are normalised, what the box is).
  For each, say: on the Implies list, in the Background, or new (a finding with
  `Decision: Q15` on the **Where** line). Build the table under "Output". Apply the same
  four questions to `app/app.py` against `service.py`, since Q15 names the Shiny app as the
  model to follow.
- **What the response returns against what the library computes.** Run the README's example
  request and several others through `simulation.run_competition`, and compare every
  response field with the same run done directly through the public library calls
  (`competition_run`, the trace accessors, and `animate_competition_canvas` for the
  animation data). Report every difference that Q15 "Background" does not already list.
- **Every way a request can fail, and what the user then sees.** For the app and for the
  website, list the kinds of bad or unlucky input (see leads) and follow each one to the
  screen: the exact text shown, or nothing, or a traceback. Judge each against the end-user
  rule (what failed, what was entered, how to fix it). Build the table under "Output".
- **Limits.** For every input a visitor controls, give the limit in the page, in the server
  and in the library, and measure the cost at the limit (time, memory, response size).
  State the sizes and the machine load you measured under. Build the table under "Output".
- **Text placed in the page.** Follow every string a visitor or a file can supply (a
  competitor name, a scenario name or title, manually typed text, an error message that
  quotes the input) to the place it is shown: `textContent`, `innerHTML`, an HTML string,
  JSON inside a `<script>` tag, an `iframe` `srcdoc`, a downloaded file. P1 if supplied text
  runs as script in the app or the website; P2 if it only breaks the page.
- **Tests.** For each test: what it would catch if the code under it were wrong, and what it
  cannot catch because the thing tested is replaced by a stand-in. Name the behaviours with
  no test. Say where each test set runs automatically, if anywhere.
- **Documents against code.** `application_service_layer.md`, `hosted_mvp_design.md`,
  `nontechnical_mvp_design.md`, `app/README.md` and the website `README.md` against what
  the code does today. Stage 9 reviews the documents in general; you report only claims
  about this stage's code that are false.
- **Demonstrate when you can.** Run `. /private/tmp/claude-501/s/655019594056/scratchpad/stage8/env.sh`
  first. Use `$PY` for Python and `$NODE` for JavaScript. `$LAB` and `$WEB` are the scratch
  copies of the two projects; run code from there, not from the repositories. Check once
  that `import socialchoicelab` loads from `$S8` and that the library file comes from
  `$S8/lib`. Put your scripts and output in `$S8/work/`. A demonstrated finding is
  `confirmed`; include the script path and the relevant output. Prefer FastAPI's
  `TestClient` to a running server. For `app.js`, use `node` with small stand-ins for
  `document` and `fetch`, as Stage 7 did for the widgets (`plots.py:399` shows the
  `HTMLWidgets` stand-in the Python pages use).

## Leads

**Service layer (`service.py`, `test_service.py`)**
- **From fraction to `k`** (`service.py:167-180`): the arithmetic that turns a supermajority
  fraction into a number of voters, for products that are not exact in floating point
  (try 0.7 with 10 voters, 0.6 with 5, 0.55 with 20), for the wording "0.67 means a
  two-thirds majority" with 3, 6 and 9 voters, and at the ends of the allowed range. Compare
  the `k` in the summary with the `k` the winset was computed with, in both the majority
  path (which passes -1 and reports its own formula) and the supermajority path. Check the
  result against the definition the library uses (Stage 1 map section 6, invariant 9).
- **What `_flat_pairs` lets through** (`:54-75`): `True` and `False`, `NaN`, infinity,
  very large values, numbers as strings, NumPy numbers, tuples, two voters at the same
  point, all voters on a line, the status quo on a voter. For each: accepted or rejected,
  by which layer, with which error class (S05c-010) and which message.
- **Scenario path:** a scenario whose `dim_names` does not have two entries (`:281`), voter
  names of the wrong length, the scenario title used as page title, a scenario with no
  status quo, `scenario_name` given as `""` or with a path in it (S05c-014 is the loader
  side).
- **`theme`** (`:271-275`): an unknown theme name. **`overlays`:** values that are not
  booleans (`:196`). **`decision_rule`:** extra keys, `fraction` given with `majority`.
  Unknown top-level keys in the request (a misspelled key is ignored: say what the caller
  then gets).
- **The promise of plain data** (`application_service_layer.md` "Contract"): is every value
  in the result a plain Python value for every overlay combination and both input modes
  (`json.dumps(result, allow_nan=False)`); is the request left unchanged; is the result
  independent of an earlier call?
- **The winset handle** (`:286-288`): the layer is built inside the `with` block and used
  after it. Is anything in `fig` still tied to the closed handle?
- **Cost:** time and result size against the number of manual voters (10, 100, 1,000,
  5,000) with each overlay on. Nothing limits the number of voters.
- **Tests:** which of the checks above have a test; whether any test checks a number in
  the figure (a winset coordinate, a hull point) or only that keys exist.

**Shiny app (`app/`)**
- **Errors that are not `ValueError`** (`app.py:162-166`): typed text that Python's `float`
  accepts but the library rejects (`nan`, `inf`, `1e999`, `1_000`, ` 1 , 2 `), an
  `SCSError` from the library, an `ImportError` at start when the compiled library is
  missing. Say what the user sees in the page for each. You may run the app's server
  function pieces directly, or start the app (see "Hard constraints") and read the HTML it
  serves.
- **Manual entry parsing** (`:122-155`): empty text, one voter, a trailing comma, a
  semicolon or tab or space as separator, a decimal comma, blank lines and the line number
  the message reports, thousands of lines.
- **The slider and the rule** (`:88-94`, `:115-116`): what `k` the default supermajority
  setting gives with the default three manual voters and with each of the three usable
  scenarios, and whether the summary line tells the user.
- **The summary line** (`:192-203`): every item against the service result; "Winset empty:
  True/False" against Q5; whether the overlays the user ticked and the labels they are
  shown under ("Pareto set (convex hull)") say what the library drew.
- **The figure in an `iframe`** (`:181-190`): the size of the HTML sent on every change of
  an input, what is rebuilt on each change, and whether the downloaded file is the figure
  on screen.
- **Import-time work** (`:33-50`): every scenario is loaded when the module is imported.
  What happens to the app if one scenario file is bad?
- **Public names:** `socialchoicelab.plots.render_spatial_voting_html` (`:31, 186, 218`) and
  every other library name the app uses: is each one part of the public interface
  (`__init__.py`, `__all__`)?
- **`Dockerfile`** (read only; Docker is not installed): the files it copies against what
  `CMakeLists.txt` needs to configure and build `scs_api`; network use during the build;
  the packages in the build image against those in the final image, and what the final
  image needs at run time; the Python version against `pyproject.toml`; whether the wheel
  contains the scripts and scenario files (`$S8/venv/lib/python3.11/site-packages/socialchoicelab`
  shows what an install puts there); the build context without a `.dockerignore`; the user
  the app runs as; the address it listens on. Mark each point `plausible` unless you can
  demonstrate it without Docker.
- **`requirements.txt` and `README.md`:** the `shiny` range against the note at
  `app.py:205-209` and the version in `$S8/venv`; the README's steps against a clean
  machine.
- **Tests:** `test_app.py:11-18` changes the import path; nothing runs the server function,
  the rendering or the download; `.github/workflows/ci.yml:197-198` runs `python/tests`
  only. Confirm and say what is unprotected.

**Website backend (`bootstrap.py`, `main.py`, `models.py`, `simulation.py`)**
- **The three items Q15 leaves unverified.** (1) The stream names (`simulation.py:14-18`):
  where the library defines them, whether a public name or function gives them, what
  happens if the library renames one or adds one (Q4, Q7 and Q8 will add draws), and what
  the allowlist does to a run that needs a stream that is not on it (see the 5d contract on
  unknown stream names). (2) The option lists (`models.py:10-14`): each list against the
  values the library accepts today (`_competition.py`), values the library has that the
  website leaves out, values that Q8 changes, and whether the library offers a public list.
  (3) Voter generation (`simulation.py:118-130`): whether the library already has a public
  function that draws voters, how the website's loop differs from it (order of draws,
  stream, range ends, Q20), and the cost of 10,000 separate calls.
- **The box** (`models.py:17-29`, `simulation.py:140-142, 183-191`): what the visitor's
  bounds are used for, and what box the run really uses (Q10). Demonstrate with a start
  position outside the entered box, with voters that fill only part of it, and with each
  boundary policy the page offers.
- **Two managers from one seed** (`:121, 183`): which draws are shared or independent; the
  same seed with a different number of voters; the seed range (negative, above 2^64 - 1,
  `true`, a float) and what each gives the visitor.
- **Headings** (`:38-44, 146-153`): a zero heading, a heading for one competitor only, how
  the library normalises headings and whether the website's own normalisation changes the
  result.
- **Numbers the model lets through** (`models.py`): `NaN` and infinity (Python's JSON
  reader accepts them, and S07d notes that the JSON writer may refuse them on the way out),
  huge values, a step size of 0, `min_step_size` and `max_step_size` with a `kind` that
  ignores them, a position outside the box, two competitors at the same point (Q7),
  `seat_count` above the number of competitors, name length and empty names, duplicate
  names, unknown fields in the request.
- **The response** (`simulation.py:192-217`, `models.py:91-103`): every field against the
  trace accessors; `.astype(int)` on totals; whether seat totals and seat shares agree;
  `termination: dict` and what is in it; data sent twice; the size of the response at the
  largest allowed request.
- **Errors** (`main.py:65-77`): which library errors become 400, 500 or 503 (S05c-010 means
  a rejected input is not a `ValueError`); the 422 that the model raises and what its body
  looks like; that the 500 path discards the cause (is anything logged?); the 503 texts,
  which name a variable Q15 removes.
- **Limits and exposure:** time and memory for the largest request the model allows
  (5,000 voters, 12 competitors, 500 rounds, 100 seats), and for several at once; the
  endpoint is a plain `def` (how FastAPI runs it, and Q9); request body size; no time
  limit; `/docs` and `/openapi.json` served; the address and `--reload` in the README.
  The title says "Local GUI" and Q15 says the website is a live project: report both
  readings where the severity depends on who can reach the page.
- **Serving files** (`main.py:28-62`): a file read from the library's folder on each
  request, content types, caching, and what a visitor gets when the file is missing.
- **`backend/requirements.txt`:** what is used and not listed (`pydantic`), what is listed
  and not used directly, ranges against the versions in `$S8/venv`, test tools mixed with
  run-time packages, and the `httpx` warning in `baseline_website_tests.txt`.

**Website page (`app.js`, `index.html`, `app.css`)**
- **A failed request on the screen** (`app.js:96-120`): the body FastAPI sends for a 422
  is a list, not a string; an empty number box (`num` at `:10-12`); a response that is not
  JSON; no connection. Run `app.js` in `node` with stand-ins and report the exact status
  text for each.
- **The inline script** (`index.html:8-27`) against the library's own `HTMLWidgets`
  stand-in (`plots.py:399`): is it another copy, and has it drifted?
- **What the page hard-codes** (`app.js:23-62`, `index.html`): two competitors, one seat,
  vote share, fixed steps, headings always sent, the option lists in the `<select>`
  elements against `models.py` and the library, the limits in the `<input>` elements
  against `models.py`.
- **The summary** (`app.js:64-75`): which numbers are shown, under which headings, and
  whether "final" shares are the shares at the final positions (S07b-001 reaches here).
- **Drawing** (`app.js:77-94`): private `HTMLWidgets._init` and `_hasWidgets`; a second
  run; size on a narrow screen; anything left running from the first run (see the 7d
  contract on listeners and animation loops).
- **Names:** a competitor name such as `<img src=x onerror=alert(1)>` or
  `</script><script>alert(1)</script>` from the form to every place it is shown.
- `app.css`: only what breaks the page or hides something the user needs (an error
  message that cannot be seen, a control that cannot be reached).

**Website tests (`backend/tests`)**
- Why the test at `test_api.py:171` fails in the full run and passes alone (one line; the
  test is on the Implies list for replacement).
- The tests at `:101-168` replace `run_competition` with a stand-in: say what they prove.
- `_socialchoicelab_available` (`:19-21`) and the two `skipif` marks: what a run reports
  when the library is missing.
- What no test covers: the numbers in the response, the model's limits, the page, the
  scripts. Nothing runs these tests automatically; confirm.

## Hard constraints

- Do not modify any file in either repository except your output file. Do not commit. Do
  not use, rebuild or repair either repository's `build/` or `.venv`, and do not change
  the shared `$S8` copies outside `$S8/work/`.
- Do not install packages and do not use the network. If something you need is missing,
  say so under "What could not be run".
- Do not run `scripts/check-all.sh`, `lint.sh format` or `check-bindings.sh`.
- **Never open a browser, a viewer or a plot window.** The browser check is done
  (`browser_check.txt`); cite it. Do not call `webbrowser.open` or `open` on an HTML file.
- **Servers.** If you must start the Shiny app or the website, bind it to `127.0.0.1` on a
  port from 8770 to 8779, start it from `$LAB` or `$WEB`, read it with `curl` or `httpx`,
  and stop it by its process id before you finish. Stop only processes you started.
- **No crash windows.** Any Python process that might crash the library runs on its own
  and installs the quiet handler right after `import socialchoicelab`:
  `import os, ctypes; ctypes.CDLL(os.environ["QUIET"]).quiet_crashes()`. A crash then shows
  as exit code 134, 138 or 139. Do not repeat crashes that earlier stages demonstrated.
- Keep measurements short: no single run over two minutes; say so when a limit stopped you.
- Never read or print `.env` or `.github_token`.
- Do not read `old_codebases/`, or the website's `agent_conversations/` and `ResearchDocs/`.
- Do not start sub-agents.
- The library modules are Stages 2 to 7. Note anything you notice there in one line under
  "Out-of-slice notes".
- The website is not an R/Python parity target, and the service layer is Python-only by
  decision. Do not report a missing R equivalent.
- If the files turn out too many to read in full, stop and say which parts you did not
  read rather than skimming.

## Output

Write `docs/reviews/2026_10_codebase_review/stage_08_app_website.md` in `socialchoicelab`,
using the structure in the rubric. Finding IDs are `S08-nnn`. Start each **Where** line with
the project (`library:` or `website:`), since the two are fixed separately. The header line
gives both commits. After Findings, add:

```
## Website and app against Q15
| Where | What is repeated, private, hard-coded or decided outside the library | Status: Implies list / Background / new (finding ID) / not a defect (why) |

## Response against the library
| Response field | Library source | Same? | Finding ID, known ID, or why it is not a defect |

## What the user sees when a request fails
| Front end | Input or failure | What the code does | Exact text the user sees | Meets the end-user rule? (finding ID if not) |

## Limits
| Input | Limit in the page | Limit in the server | Limit in the library | Measured cost at the limit |

## What could not be run
One line each, with the reason (for example: the Docker build).

## Tool leads checked
One line per lead above: lead → finding ID / already known (ID) / not a defect (why).
```

Do not use em dashes in the report. When done, reply with: your Summary section, the list of
finding IDs with severity and title, and any open questions for the owner.
