# Stage 11 prompt: synthesis, merged ledger and ranked fix plan

**Model:** Opus, high effort. **Agents:** 1.

**Before launch (review session):** prepare `$S11` outside the repository
(`S11=/private/tmp/claude-501/s/655019594056/scratchpad/stage11`):
- `inventory.tsv`: one row for each of the 563 findings in the 33 reports and
  `copilot_findings.md` (15 rated P0, 143 P1, 234 P2, 171 P3), read from the report headings
  by script. Columns: `id`, `rated`, `confidence`, `stage10_verdict`, `stage10_severity`,
  `stage10_same_cause` (the Stage 10 checker's view of which findings share a root cause),
  `decision` (owner questions the finding cites), `report:line`, `title`, `where`,
  `also_affects`. Stage 10 columns are filled for the 158 P0 and P1 findings only.
- `inventory.json`: the same rows as JSON.

The agent writes `stage_11_synthesis.md` in the review folder and `$S11/assignments.tsv`.
The review session checks that every finding has exactly one row in `assignments.tsv`, then
builds `findings_ledger.md` from it by script.

---

You are running Stage 11, the last stage of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`, commit `1706c61`) and its
sibling project `socialchoicestudiowebsite` (commit `03d9c52`). Stages 0 to 9 produced 563
findings in 34 files. Stage 10 re-checked the 158 rated P0 or P1. Your job is to turn all of
this into two things the owner can work from:

1. **A ledger:** every finding, with repeats merged, a final severity, and the fix package
   it belongs to.
2. **A ranked fix plan:** an ordered list of fix packages, each small enough to be one
   reviewed change, with what blocks it.

You review nothing new. You do not re-check findings and you do not read the source code,
except to settle whether two findings are the same defect.

The owner is a social scientist who works alone and is not a software engineer. Write the
summary, the themes and each package's "Goal" in plain words, short sentences, with no git
jargon ("save", "put on GitHub", "a checked change"). Technical detail belongs in the
package's other fields.

## Read first, in this order

All in `docs/reviews/2026_10_codebase_review/` unless a path says otherwise.

1. `README.md` (the stage table and "Where to run sessions") and `review_rubric.md` (the
   severity table and the **Owner decisions** section).
2. `owner_questions.md` in full. Answered questions (Q1 to Q18) are decisions: each
   "Implies" list is **decided work that the fix plan must carry out**, whether or not a
   finding names it. Unanswered questions (Q19 to Q62) are decisions the owner still has to
   make; a fix that depends on one is **blocked** until it is answered.
3. `stage_10_verification.md` in full (verdicts, severity after the check, "same cause",
   and "Notes from the review session").
4. `stage_01_architecture_map.md`, sections 2, 3, 5, 6, 8 and 10 (the layers, what depends
   on what, the stated contracts and the known issues).
5. `/private/tmp/claude-501/s/655019594056/scratchpad/stage11/inventory.tsv` in full.
6. The **Summary** and **Contracts this layer provides** sections of every stage report
   (`stage_00` to `stage_09d`, and `copilot_findings.md`). Open a finding's full text
   (`report:line` in the inventory) whenever its title and place are not enough to decide
   where it belongs, and always before you merge it into another finding.
7. In the repository: `CLAUDE.md`, the rule files in `.cursor/rules/`, and
   `/Users/robiragan/Dropbox/SocialChoiceStudioDev/CLAUDE.md` (the workspace rules). The fix
   plan must follow them.

## Part 1: the ledger

Give every one of the 563 findings exactly one row in
`/private/tmp/claude-501/s/655019594056/scratchpad/stage11/assignments.tsv` (tab-separated,
with this header line, one finding per line, the IDs exactly as in the inventory):

```
id	primary	final	status	package	blocked_by	note
```

- **`primary`:** the ID of the finding that states the defect. For a finding that stands on
  its own, its own ID. For a finding that reports **the same defect** as another (the same
  code doing the same wrong thing, seen from another layer or another stage), the ID of the
  one that states the cause most directly, which is usually the deepest layer (C++ core
  before C API before binding before test before document). A primary's own `primary` is
  itself; no chains.
  - Merge only the same defect. A finding that says "no test covers defect X" is **not**
    the same defect as X: it keeps its own row as a primary and goes in the **same
    package** as X. The same holds for "the document describes X wrongly".
  - Use Stage 10's "same cause" column as a lead and check it; it was written per report
    and is not complete. Stage 10 and the coordinator notes name some repeats outright
    (for example S09d-006 repeats S05a-008 and S05c-002).
- **`final`:** `P0`, `P1`, `P2`, `P3` or `none`.
  - For the 158 findings Stage 10 checked: use Stage 10's severity after the check, unless
    you have a stated reason to differ; put the reason in `note`. Stage 10's notes list
    five Stage 9 findings where the review session and the checker differ (decide each, and
    say why), and two (S08-004, S08-005) that depend on Q49 (use Stage 10's level and put
    `Q49` in `blocked_by`).
  - For P2 and P3 findings: the reviewer's rating, unless it is plainly out of line with
    the rubric or with how Stage 10 rated the same kind of finding; say so in `note`.
  - A merged finding takes its primary's final severity. `none` is for findings that are
    fixed, or wholly decided work with no defect left of their own.
- **`status`:** one of `open` (a defect to fix), `merged` (same defect as its primary),
  `decided` (real, and already listed under an answered question's "Implies"; the package
  that carries out that decision fixes it), `fixed` (already fixed in the code),
  `question` (the intended behaviour depends on an unanswered question; not a defect until
  the owner answers), `wontfix` (code that an owner decision removes, so there is nothing
  to fix: Heart code under Q1, `layer_yolk` under Q14 and the like; the removal itself is
  in a package).
- **`package`:** the fix package ID from Part 2 (`F01`, `F02`, ...), or `-` for `fixed`.
  Every other row has a package, including `question` rows (the package they will belong
  to once answered) and `wontfix` rows (the package that does the removal).
- **`blocked_by`:** the unanswered owner questions that must be answered before this
  finding can be fixed, separated by spaces (`Q22 Q49`), or `-`.
- **`note`:** at most 20 words, only when something needs saying (why merged, why the
  severity differs, what the finding adds beyond its primary). Otherwise `-`.

Work through the inventory report by report so that no row is skipped. Before you finish,
count the rows: there must be 563, each ID once.

## Part 2: the fix plan

Group the work into fix packages. A package is one reviewed change (or a short series in
one area) that a single session can carry out and test.

**What goes in a package**
- The findings it fixes (primaries; their merged repeats come along).
- The decided work it carries out: items from "Implies" lists of Q1 to Q18. Go through
  every "Implies" list and make sure each item is in some package. Say which.
- The tests it adds. The project rule is that new functionality needs a test; for a bug
  fix, the test that would have caught it. The "no test covers X" findings name them.
- Everything the project rules require in the same change: a C++ feature that R and Python
  use needs a C API wrapper, documents and tests; a change to R or Python is ported to the
  other in the same package (the parity rule); a change that alters anything the website
  calls is flagged, and the website is brought up to date in **its own package** in its own
  repository (Q15).

**How to cut packages**
- By root cause and layer, not by stage or reviewer. One cause fixed once, at the layer
  where it lives, with its effects in other layers checked in the same package.
- Small enough to review: as a guide, at most about 15 primaries, or one decided design
  change (for example "exact Minkowski at every p", Q2) with everything it implies.
- Keep apart: (a) fixes that change numbers a user sees, (b) hardening against bad input
  (crashes, reads past the end of a buffer, missing checks), (c) decided design changes,
  (d) tests only, (e) documents only, (f) repository housekeeping, (g) the Shiny app,
  (h) the website. A package of kind (d), (e) or (f) changes no library behaviour.
- A package that is blocked by an unanswered question in part: split it, so the unblocked
  part can go ahead.

**How to rank**
1. Wrong results and crashes that ordinary use from R or Python can reach (final P0, then
   P1), deepest layer first: a fix in the C++ core or the C API comes before the binding
   fixes that depend on it.
2. Then what later packages depend on (a shared helper, a contract change that many
   findings wait for, a test or CI change that makes later fixes safer to check).
3. Then the decided design changes, ordered so that each one is done once (do not fix a
   function in one package that a later package removes or rewrites: Heart, `layer_yolk`,
   the website's copied code).
4. Then tests-only, documents and housekeeping.
5. Within a rank, smaller and safer first.

Where two orders are both defensible, say so and give the reason for your choice in one
line. Do not rank by stage number.

**For each package, write:**

```
### F07. <short title in plain words>
- **Goal:** one or two plain sentences: what is wrong today and what will be true afterwards.
- **Kind:** wrong results | hardening | decided design change | tests only | documents | housekeeping | app | website
- **Where the session runs:** socialchoicelab | socialchoicestudiowebsite
- **Layers touched:** C++ core, C API, R, Python, JavaScript, app, website, documents, scripts (those that apply)
- **Findings fixed:** primary IDs, highest severity first (final severity in brackets)
- **Decided work carried out:** "Qn Implies: <item>" lines, or "none"
- **Needs the owner first:** unanswered questions that block all or part of it, with the part each blocks; or "nothing"
- **Depends on:** package IDs that must be done first, with the reason in a few words; or "none"
- **Tests to add:** the tests that prove the fix, named by what they check
- **Parity and website:** what must be ported to the other language in the same change; "flag for the website" if anything the website calls changes
- **Size:** S (under a day), M (one to three days), L (more than three days); and the main risk in one line
```

## Part 3: the report

Write `docs/reviews/2026_10_codebase_review/stage_11_synthesis.md`:

```
# Stage 11: synthesis and ranked fix plan
Model / effort: ...   Commit: 1706c61 (website 03d9c52)

## Summary
Six to ten plain bullets for the owner: how many findings there are after merging, how many
at each final severity, the handful of things that matter most, how many fix packages, how
many are ready to start now and how many wait for an answer, and what to do first.

## What the review found, in plain words
One short paragraph per layer (C++ core, C API, R package, Python package, plotting and
JavaScript, Shiny app and service layer, website, tests, documents and housekeeping): its
state, the worst problem, and what is sound. Say what is sound; the owner needs to know
what can be trusted.

## Themes that run across stages
Five to ten themes. For each: what the pattern is, three to six example finding IDs, the
root cause, and the one change of practice that would stop it recurring (a check in CI, a
rule, a shared helper).

## Counts
Tables: findings by rated severity and by final severity; by status; by layer; packages by
kind; packages ready now against blocked.

## Fix plan
The packages in rank order, in the block format above. Before the first package, a table:
| Rank | Package | Title | Kind | Size | Highest final severity | Ready now? |

## Questions the owner needs to answer
A table of every unanswered question that blocks a package: question, what it decides in
one plain line, which packages wait for it. Order it by how much work each answer frees,
and say which five to answer first.

## Decided work and where it is carried out
A table: each answered question (Q1 to Q18), each item of its "Implies" list in a few
words, and the package that carries it out. Flag any item you could not place.

## Not in the plan
Findings left out on purpose (status `question` with no package yet possible, items the
owner decided against), with the reason.

## Risks and limits of this synthesis
What you could not read or settle, merges you were unsure of, and anything in the earlier
stages that looked wrong to you while merging (list it; do not investigate).
```

## Hard constraints

- Do not modify any repository file except `stage_11_synthesis.md`. Do not write
  `findings_ledger.md`; the review session builds it from your `assignments.tsv`. Do not
  commit.
- Do not run code, builds, tests or scripts from either repository. Read-only commands
  only (`grep`, `wc`, `cat`, `awk`, `sed -n`, `git log`, `git show`), plus small scripts of
  your own in `$S11/work/` to count and cross-check your tables.
- No browser, no network, no installs, no sub-agents.
- Never read or print `.env` or `.github_token`. Do not read `old_codebases/`,
  `agent_conversations/` or `papers_and_presentations/`.
- Do not invent findings, owner answers or decisions. If something needs a decision that
  no question covers, list it under "Risks and limits" as a question to raise.
- Do not use em dashes.
- Before you finish, check with a script of your own that: `assignments.tsv` has 563 data
  rows and each inventory ID once; every `primary` is an ID whose own `primary` is itself;
  every package named in `assignments.tsv` is a package in the report and the reverse;
  every finding ID named in a package exists and is assigned to that package; every final
  P0 is in a package ranked ahead of every package that holds no P0 or P1, unless the
  report says why not.

When done, reply with: the Summary section, the ranked table of packages, the five owner
questions to answer first, and the results of your own cross-checks.
