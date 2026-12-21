# Handoff

**Date:** 2026-12-21
**State:** `main` on GitHub holds F01 to F08. F08 (f803d66 and its record, 86f935d) was uploaded on 2026-12-21 after the full check passed on this computer. The leftover separate copy and its two branches were removed on 2026-12-21.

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
| F05 | Hare largest remainder compares remainders exactly, so the documented tie order decides tied last seats; tie rules and source (Pukelsheim 2017) documented | #17 |
| F06 | Nearby master seeds give unrelated run seeds; every multi-run experiment gives different numbers once | #17 |
| F07 | Competition engine: the Aggregator moves to its supporters' average in one move, as published (Q64), and stays put with no supporters; the Reflect boundary no longer hangs; no false cycles; a run where nobody moves reports "converged"; bad step, stopping and seat values are rejected at the start; stored rounds keep per-competitor results only | #18 |
| F08 | Voronoi regions: every site gets its region when a dividing line passes exactly through a corner of the box or of an earlier cut; tests check exact corners and that the regions add up to the box | none (f803d66, straight to `main`) |

## Next

**F08 upload:** the work differed from the description the owner approved in two ways (the repeated corner is not added in the first place, instead of being removed afterwards; four extra tests). The owner was asked and said "Upload it" on 2026-12-21. The next session reads the GitHub checks for that upload first.

**Owner decisions on 2026-12-21 (Q19, Q21), carried out the same day:** threshold loss is removed from the C++ core, C API, R and Python, because no voting source for it was found. Asking for loss type "threshold" in R or Python is an error that lists linear, quadratic and gaussian, and the `threshold` setting is gone from the loss settings in all four layers (the C struct `SCS_LossConfig` has four fields). The ε rule is on the roadmap (`docs/status/ROADMAP.md`) as a future feature and is not part of this review. The Gaussian formula has a source: Poole and Rosenthal (1985), equation (2); the code matches it. A first F09 proposal was shown to the owner on 2026-12-21 and was not approved; propose it again in a smaller form: the Gaussian fix, the bad-settings fix and the precision fix, with no threshold case. A direct C caller that passes the old loss number 3 gets quadratic loss with no error until F13 makes unknown loss numbers an error; R and Python reject the name first.

**F09: indifference curves for Gaussian loss, and level sets that report bad settings.** Rated P1, size M, so it is a large package: propose it alone, and show the owner the results before the upload. C++ core, C API, R and Python. Q19 and Q21 were decided on 2026-12-21 (see above). It changes the 1D result from empty to an error for bad settings.

**Start of the next session:** start it in the main folder `socialchoicelab/`. Check that the folder matches GitHub and read the GitHub checks for the last upload.

**Note on S02d-009 (F07):** added to the ledger on 2026-12-21. The C API test it names (`CApi_Competition.RunTraceAndExportRoundData`) reads vote shares, vote totals and seat totals from a stored round, and seat shares for the final result only. No C API test calls `scs_competition_trace_round_seat_shares`; the review already lists this among functions no test calls (`stage_03c_rng_competition.md`, coverage summary; S06b-009 in F83 for R and Python).

**How fix work runs (owner's decision, 2026-12-21).** See `.cursor/rules/Fix-Session-Workflow.mdc`. One folder, on `main`: propose, the owner approves, change the files, record, upload. No separate copies, no branches, no pull requests, no merges. Agents had added those steps on 2026-12-19 and 2026-12-20 against the owner's intent; no agent may add steps to the process unless the owner asks. The same file says how to report a difference from the proposal and how to write a note (what changed, why, the consequence, whether it matters).

**Published definitions are followed (owner, 2026-12-20).** "Laver & Sergenti is the reference, not the target" is about their NetLogo or R code as an implementation, which the project does not have to copy. It is not about the definitions of algorithms or other logic. Where a fix touches a rule the cited literature defines, read the sources in `references/` first and propose the published rule; a departure is the owner's decision. Recorded under Q64 in `owner_questions.md`.

**Flags for the website:**
- From the removal of threshold loss (2026-12-21): none. The website and the Shiny app never set a loss type.
- From F08: none. The website does not use Voronoi regions.
- From F07: Aggregator paths change in every run with an Aggregator; a run where nobody moves under the cycle stop reports "converged"; long runs use less memory. No website code change is expected (it already requires a positive `signature_resolution` and a seat count of at least 1). The website has not been edited.
- From F05 and F06: Hare seat totals can change where remainders tie exactly, and experiment results change once for the same master seed. The website has not been edited for either.

**Correction to the review:** finding S02d-015 says Laver (2005) is not in `references/`. It is there, in `references/social_choice/core/`. The reference index still has no Laver or Fowler entries.

The Yolk is still not available in R or Python: binding it is F42, which also waits for Q23. A limitation found during F04 (`core_2d` misses some cores with an even number of voters) is in `docs/status/follow_up_queue.md`, as is a note from F07 on adding per-voter data back to stored competition rounds. 22 of the remaining packages wait for an owner answer; the plan's table says which questions block each one.

## Open decisions for the owner

See `docs/status/follow_up_queue.md`. The one that touches fix work: which Python error type the 17 pointer-returning C API functions should raise (one of them is `scs_competition_run`, which the website calls).

## Older context

The hosted web app work from October 2026 (Shiny app in `app/`, `service.py`, design notes in `docs/architecture/hosted_mvp_design.md`) is committed and part of `main`. Hosting provider and user pilot are still undecided. Desktop packaging was cancelled by the owner; do not restart it unless asked.
