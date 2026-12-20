# Handoff

**Date:** 2026-12-20
**State:** `main` matches GitHub. No uncommitted work. The separate copy (worktree) `affectionate-almeida-94cf84`, used for F04, still exists on disk and can be removed.

## What is going on

The October 2026 codebase review is finished. The work now is its ranked fix plan: 96 fix packages, F01 to F96.

- Plan: `docs/reviews/2026_10_codebase_review/stage_11_synthesis.md` (section "Fix plan").
- Status of every finding: `docs/reviews/2026_10_codebase_review/findings_ledger.md`.
- Owner's design answers: `docs/reviews/2026_10_codebase_review/owner_questions.md`.
- How to make, check and record a fix: `.cursor/rules/Fix-Session-Workflow.mdc`.

## Finished

| Package | What | Pull request |
|---|---|---|
| F01 | Mistyped stream name no longer crashes R or Python; clearer message; Python garbage-collection freeze fixed | #9, #10, #11 |
| F02 | R and Python check vector lengths and settings before calling the library | #13 |
| F03 | R gives experiment positions and utility matrices in the right order | #14 |
| F04 | The Yolk is the true Yolk (Tovey 1992 method, exact CGAL linear programs); both band edges for an even number of voters; simple majority only; when the centre is not unique, the one closest to the voter mean (Q22) | #16 |

## Next

**F05: Hare largest remainder gives exact ties their documented order.** Rated P1 and small. C++ core only. Remainders must be compared exactly so the documented order decides every tied last seat. Q26 (who wins a tied last seat) is a separate question and its part is in F54. Propose the approach to the owner before writing code.

The Yolk is still not available in R or Python: binding it is F42, which also waits for Q23. A limitation found during F04 (`core_2d` misses some cores with an even number of voters) is in `docs/status/follow_up_queue.md`. 22 of the remaining packages wait for an owner answer; the plan's table says which questions block each one.

## Open decisions for the owner

See `docs/status/follow_up_queue.md`. The one that touches fix work: which Python error type the 17 pointer-returning C API functions should raise (one of them is `scs_competition_run`, which the website calls).

## Older context

The hosted web app work from October 2026 (Shiny app in `app/`, `service.py`, design notes in `docs/architecture/hosted_mvp_design.md`) is committed and part of `main`. Hosting provider and user pilot are still undecided. Desktop packaging was cancelled by the owner; do not restart it unless asked.
