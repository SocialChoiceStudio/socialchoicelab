# Stage 11: synthesis and ranked fix plan
Model / effort: Opus 5.5 / high   Commit: 1706c61 (website 03d9c52)

Inputs: the 34 review files (Stages 0 to 9 and `copilot_findings.md`), `stage_10_verification.md`, `owner_questions.md` (Q1 to Q18 answered, Q19 to Q62 open), the Stage 1 map and the prepared inventory of 563 findings. The ledger rows are in `$S11/assignments.tsv` (one row per finding); the review session builds `findings_ledger.md` from it.

Coordinator note (review session, 2026-12-18): the review session checked the assignments with its own script before building `findings_ledger.md`. All 563 findings have exactly one row; every merged finding points at a finding that is not itself merged and takes its severity; the 96 packages in the assignments are the 96 package blocks below; every finding named in a package block is assigned to that package; and the four packages that hold a P0 are ranked ahead of every package with nothing above P2. The review session also read the 24 merges one by one and found none that joins two different defects. One severity differs from Stage 10: S09d-002 is P2 here (P1 in Stage 10), to match S09a-002 and S09a-003, which are the same kind of failing example. A first run of this stage was cut off when the app closed and left no output; this report is from a second run started from the beginning. The three decisions listed at the end under "Decisions that no question covers" were put to the owner after this report was written, as Q63 (the Predator's default target, package F53), Q64 (how an Aggregator moves, finding S02d-007 in package F07) and Q65 (whether the Q38 answer covers every function that takes points, package F35).

## Summary

- **563 findings were reported; 539 remain after merging.** 24 findings report a defect that another finding already states, so they are merged into it. Three of the 539 were already fixed in October (PR #1); the other 536 are placed in fix packages.
- **Final severity of the 539 distinct findings:** 10 P0, 90 P1, 267 P2, 168 P3, and 4 with no defect left. A P0 is a wrong result or a crash in ordinary use; a P1 is a real bug with narrower reach, or R and Python behaving differently.
- **The things that matter most.** (1) R can crash, or quietly read memory it does not own, when a vector is shorter than expected or a setting is empty; Python can do the same with weights (F02). (2) The Yolk calculation is wrong for almost every input (F04). (3) R returns some results in the wrong order: experiment positions and matrices of utilities (F03). (4) A mistyped stream name closes R or Python at once (F01). (5) Many tests cannot fail: for most P0 and P1 defects, no existing test would have caught them.
- **What can be trusted.** The C++ core's distances, majority comparisons, voting rules and winset Boolean operations are sound on ordinary input. R and Python agree on more than 5,900 of 6,398 compared cases. The Shiny app and the website show numbers the library computed, unchanged. The October fixes hold and are properly tested.
- **96 fix packages.** Each is one checked change that one session can carry out and test. 74 can start now. 22 wait for an answer to one or more open owner questions.
- **What to do first:** F01 to F04, the packages that hold the P0 findings, in that order. F01 (the stream-name crash) is small and safe. F02 and F03 remove the crashes and wrong orders in R and Python. F04 (the Yolk) is the largest of the four.
- **Five owner questions to answer first:** Q62 (default loss in R and Python), Q38 (a matrix of points), Q37 (names that contain HTML), Q34 (the last animation frame) and Q22 (the Yolk with an even number of voters). Together they free five packages and 15 findings, 11 of them P1. One of the five packages (F42) also needs Q23.
- **The decided work (Q1 to Q18) is all placed.** Every item of every "Implies" list is in a package (table near the end). Q18 has no "Implies" list; it was carried out in PR #1.

## What the review found, in plain words

**C++ core.** The core is in good shape for ordinary use. Distances, loss functions, majority comparisons, the voting rules, the winset operations and the competition engine's round logic all behave as documented on ordinary input, and there is no shared global state that would make threads unsafe. The worst problem is the Yolk: the solver never moves from its starting point, so its centre is the average voter position and its radius is too large (S02b-002, F04). Other wrong results are narrower: rounding can decide a tied last seat (S02c-001), nearby master seeds give the same replications (S02a-002), and an Aggregator with no supporters walks towards the point (0, 0) (S02d-001).

**C API.** The C API is the boundary between the core and R and Python. Its basic structure is sound: every one of its 124 functions is exported, structures match the Python copy exactly, null handles are rejected, and the October checks for weights and non-finite numbers hold. The worst problem is that a mistyped stream name throws an error through the boundary and closes the calling program (S03b-001, F01). The other problems are missing checks: counts are multiplied before they are checked (F12), unknown option numbers are replaced by defaults (F13), and the competition functions skip some checks for NaN and infinity (F14).

**R package.** The R code shifts every index exactly once and agrees with Python on seeded draws, profiles, winsets and competitions. The worst problem is that the R layer and its C glue check almost nothing about the vectors they pass on: an empty setting, a short vector or an empty set of headings crashes R or gives wrong values (S05b-001 to S05b-004, F02). R also reads matrices column by column where the library expects rows (S05a-001, F03), and it returns experiment positions in the wrong layout (S06b-001, F03).

**Python package.** The Python copy of the C header matches it exactly, memory is handled safely, and returned arrays are always copies. The worst problem is that two weighted functions do not check that there is one weight per voter, so the library reads past the end of the array (S05c-001, S05d-001, F02). Arrays of the wrong shape are flattened and read as pairs of points without a word (S05d-003, F17).

**Plotting and JavaScript.** The plot data are correct: about 60,000 numbers agree between R and Python, and indifference curves, winsets and Voronoi cells were checked against independent calculations. Text in the browser widgets is never treated as code. The worst problems are that Python pastes titles and names into saved pages without escaping them (S07a-004, S07b-002, waiting for Q37), that the last animation frame pairs final positions with the previous round's vote shares (S07b-001, waiting for Q34), and that R sends a single voter as a bare number, so the voter is not drawn (S07a-001, F20).

**Shiny app and service layer.** The app calls only public library functions and shows what the library computed. The worst problems are that a supermajority fraction is turned into a voter count with rounding errors (S08-003, F25) and that the app's container cannot be built as written (S08-001, F26). The app has no limit on input; how much that matters depends on who can reach it (Q49).

**Website.** The website's numbers equal a direct library run, bit for bit. The worst problems are that every form mistake shows "[object Object]" (S08-002, F27), and that the animation has not worked since March 2026, because the website copies library code and names library files itself (Q15, F60 and F61).

**Tests.** The suites are fast, deterministic and green, and the October fixes are tested well. But most tests check that something runs and has the right shape, not that the numbers are right. For most of the P0 and P1 defects in this review, no existing test would fail; deliberate faults (a Yolk that returns the average voter, swapped coordinates, a wrong radius) pass unnoticed in every suite. Each fix package adds the test that would have caught its defect, and packages F77 to F83 strengthen the rest.

**Documents and housekeeping.** The build, the C API design example and most links are right, and every shell script and C++ file follows the naming rule. The worst problems are examples in the Python README and the API quick start that fail when run (F84), status documents that are months behind (Q16, F63), seven document names that break the naming rule (Q17, F63), and a pre-push hook that can delete unsaved files in the generated site folders (S09b-001, waiting for Q55).

## Themes that run across stages

1. **The bindings trust the lengths and shapes they are given.** Many C API functions take a pointer and read as many values as another argument says. R and Python pass vectors on without comparing the lengths, so a short vector is read past its end, and a matrix or an odd-length vector is read as the wrong points. Examples: S05b-003, S05c-001, S05d-001, S05d-003, S05a-001, S07a-003. Root cause: no shared input-check step in either language. Change of practice: one input-check helper per language that every wrapper calls, and a CI test that passes every public function a short, odd-length and matrix input.

2. **Checks at the C boundary run too late or fall back to a default.** Counts are multiplied before they are checked, so the check itself overflows; unknown option numbers silently become the first option. Examples: SCP-003, S03a-004, S03c-004, S03a-002, S03c-003, S03h-002. Root cause: each entry point does its own checking, after some arithmetic. Change of practice: shared helpers that check a count or an option before anything else, and a rule that a switch over option values has no silent default.

3. **Tests check that code runs, not that answers are right.** Fixtures are often symmetric, so a wrong answer looks right (the Yolk tests use shapes whose centre is the average voter), and most assertions check sizes or types. Examples: S04c-001, S04f-001, S06d-002, S06c-003, S06b-009, S04a-008. Root cause: no habit of checking that a new test fails on the broken code. Change of practice: for every bug fix, run the new test against the old code and record that it failed; prefer known-answer cases with asymmetric data.

4. **R and Python drift apart.** Parity is kept by hand, so names, argument order, defaults, string spellings and saved files differ. Examples: S05a-009, S06a-001, S05a-008, S06b-007, S06d-007, S07a-002. Root cause: nothing runs the same case in both languages and compares the results. Change of practice: one shared case file run by both test suites in CI, with results compared, and a generated list of signatures that must match (F39).

5. **Rounding decides questions that have an exact answer.** Floating-point arithmetic is used where the answer is a whole number or an exact tie: seat remainders, a supermajority count, cycle signatures, the exact-half weighted majority. Examples: S02c-001, S08-003, S02d-004, S02b-006, SCP-002, S03a-007. Root cause: doubles used by default. Change of practice: a rule that any comparison that decides a discrete outcome (who wins, how many voters) uses integer or exact arithmetic, with a test on a grid of exact ties.

6. **Randomness is not yet fully reproducible.** Seeds are portable, but some draws bypass the project's own generator, two draws in one call come in an order the compiler chooses, nearby seeds collide, and R converts bad seeds into other seeds. Examples: S02a-002, SCP-004, S03b-005, S02d-005, S05b-006, S03b-001. Root cause: the reproducibility promise (Q4) came after the code. Change of practice: the golden-value test on two platforms in CI that Q4 decides, and a rule to draw into named variables, one draw per statement.

7. **The plotting layers compute or reshape what the core should supply.** The statistics panel computes its own distances, the surface computes its own rings, the last frame pairs mismatched data, and R and Python each build the animation data in their own way. Examples: S06d-004, S07b-009, S07b-008, S07b-001, S07a-001, S06d-018. Root cause: no written schema for the plot data and no rule file for "plotting only draws" (Q13 notes that the rule lived only in a design document). Change of practice: the Q13 rule file, a written schema for each payload, and a test that compares R and Python payloads field by field.

8. **Errors are swallowed or replaced by defaults.** Bad settings give an empty answer, a closed StreamManager counts as "no manager", an invalid stopping value is replaced by 1e-6, and tests skip without notice. Examples: S02a-005, S03c-006, S05d-002, S02d-006, S06b-016, S06c-009. Root cause: code written to "keep going". Change of practice: a rule that invalid input is always an error with an end-user message, never a silent substitute; CI fails on any skipped test.

9. **Documents and examples are not run.** README examples, the quick start, the overlay schema and design documents describe calls that fail or functions that do not exist. Examples: S09a-002, S09d-002, S09c-001, S02b-018, S09a-004, S03h-005. Root cause: nothing executes the examples or checks the claims. Change of practice: a CI step that runs every README and quick-start example, and a link check over `docs/`.

## Counts

"Rows" counts every one of the 563 findings; "primaries" counts the 539 left after merging. A merged finding takes the final severity of the finding it is merged into.

| Severity | Rated by reviewers | Final, all 563 rows | Final, primaries only |
|---|---|---|---|
| P0 | 15 | 12 | 10 |
| P1 | 143 | 101 | 90 |
| P2 | 234 | 276 | 267 |
| P3 | 171 | 170 | 168 |
| none | 0 | 4 | 4 |
| Total | 563 | 563 | 539 |

| Rated \ Final | P0 | P1 | P2 | P3 | none |
|---|---|---|---|---|---|
| P0 | 11 | 1 | 0 | 0 | 3 |
| P1 | 1 | 98 | 41 | 2 | 1 |
| P2 | 0 | 2 | 232 | 0 | 0 |
| P3 | 0 | 0 | 3 | 168 | 0 |

| Status | Rows |
|---|---|
| open | 496 |
| merged | 24 |
| decided | 13 |
| question | 16 |
| wontfix | 11 |
| fixed | 3 |

| Layer (by the report that found it) | Rows | Primaries | Final P0 | P1 | P2 | P3 | none |
|---|---|---|---|---|---|---|---|
| C++ core | 73 | 72 | 1 | 16 | 26 | 27 | 3 |
| C API | 59 | 52 | 1 | 17 | 25 | 16 | 0 |
| C++ tests | 79 | 78 | 0 | 15 | 48 | 16 | 0 |
| C API tests | 43 | 43 | 0 | 1 | 36 | 6 | 0 |
| R package | 40 | 34 | 7 | 11 | 9 | 13 | 0 |
| Python package | 33 | 30 | 2 | 8 | 12 | 11 | 0 |
| R/Python parity | 21 | 21 | 1 | 6 | 10 | 4 | 0 |
| Plot tests | 35 | 34 | 0 | 10 | 17 | 7 | 1 |
| Plotting (R, Python) | 35 | 34 | 0 | 8 | 20 | 7 | 0 |
| JavaScript | 31 | 29 | 0 | 5 | 16 | 10 | 0 |
| App and service layer | 13 | 13 | 0 | 2 | 8 | 3 | 0 |
| Website | 15 | 15 | 0 | 1 | 9 | 5 | 0 |
| Documents | 39 | 39 | 0 | 0 | 19 | 20 | 0 |
| Build and scripts | 24 | 23 | 0 | 0 | 8 | 16 | 0 |
| Demos and generated files | 23 | 22 | 0 | 1 | 13 | 9 | 0 |

| Package kind | Packages | Ready now | Waiting for an answer |
|---|---|---|---|
| wrong results | 21 | 13 | 8 |
| hardening | 22 | 20 | 2 |
| decided design change | 22 | 16 | 6 |
| tests only | 8 | 8 | 0 |
| documents | 11 | 9 | 2 |
| housekeeping | 5 | 4 | 1 |
| app | 4 | 2 | 2 |
| website | 3 | 2 | 1 |
| Total | 96 | 74 | 22 |

How the severities moved:
- **Stage 10 levels kept** for the 158 checked findings, with one exception: S09d-002 (the Python API quick start calls `winset_2d` with keywords it does not have) goes from P1 to P2. The Stage 10 checkers rated the same kind of finding P2 in S09a-002 and S09a-003 (README examples that fail when run), and the rubric's table puts a wrong document at P2 or P3. One level for all three is more useful to the owner than two.
- **The five Stage 9 findings where the review session and the checkers differ** (S09a-001, S09a-002, S09a-003, S09c-001, S09d-004) stay at the checkers' P2. The facts are agreed; each is a document or demo that is wrong, and none changes what the library computes. S09a-001 also waits for Q54.
- **S08-004 and S08-005** stay at P2 with `Q49 Q50` in `blocked_by`. They become P1 if Q49 says strangers or invited users can reach the pages.
- **Merges that change a level:** S05a-004 (P1) joins S05b-003 (P0); S05a-010 and S05b-009 (P2 after Stage 10) join P1 findings; S05c-006 (P2) joins S05d-003 (P1); S03b-013, S07c-011 and S09b-014 (P3) join P2 findings. Each note in `assignments.tsv` says so.
- **P2 and P3 ratings** are the reviewers' own. I found none plainly out of line with the rubric or with how Stage 10 rated the same kind of finding.

## Fix plan

**Progress (updated 2026-12-24):** F01 to F06 are finished and merged (PR #9, #13, #14, #16, and #17 for F05 and F06 together). F07 is finished in PR #18; Q64 was answered (the Aggregator moves to its supporters' average in one move, as published) and carried out there. F04 also settled the even-number rule of F42 after Q22 was answered; F42 keeps binding the Yolk in R and Python and the Q23 claims. F08 is finished in f803d66 (uploaded straight to `main`). Q19 and Q21 were decided on 2026-12-21: threshold loss was removed (no voting source), and the Gaussian formula's source is Poole and Rosenthal (1985). F09 is finished in 726514d (uploaded straight to `main`), without a threshold case. F10 is finished in f1ec6a8. F11 is finished in 5199573; its either/or was decided by the owner (a polygon level set reports its real centre). F12 is finished in 6ead2dc; the owner decided that a count of 0 is refused wherever at least 1 is needed, so R and Python see new errors for no alternatives or no voters (the plan's parity line said C API only). F13 is finished in a49ae58 and F14 in 088f863 (done together at the owner's request); in F14 the owner decided to remove `retain_traces`. F15 is finished in 5698113; the owner decided that a seed is a whole number from 0 to 2^53 - 1 in both R and Python (the review had suggested up to 2^64 - 1 for Python). F16 is finished in c626b62: the number of dimensions of a competition run follows the data and no `n_dims` argument was added (the owner approved that design). F17 is finished in 3d7b3dc and 87aa844: the owner answered Q38 and Q65 with option (a) on 2026-12-22, so an n by 2 matrix of points is accepted and read by rows in every computing function in R and Python; the plot functions remain for F35, which no longer waits for an answer. F18 is finished in 9eebc0e: scoring-rule scores come from rank counts, so the winners no longer change with the order of the voters, and the owner decided that scores within the project tolerance of the highest score are tied (option b of the proposal). F19 is finished in 85ef7c8: R and Python share one signature per function, and a table of every public signature (`signatures.tsv` in both test folders) is checked in both languages; the owner approved all seven recommended spellings on 2026-12-23, which also settled S05c-005 from F66. F20 is finished in e6a7bc5: R marks the five payload fields that can hold one element as arrays, and the browser code turns a bare value back into an array as a second guard. F21 is finished in 0508746: the plot functions check their input and give one sentence in R and Python, and the owner decided on 2026-12-24 that F21 also reads a matrix of voters by rows in the plot functions, which finishes F35. The next package is F22. `findings_ledger.md` records the status of every finding and is updated when a package is merged; the table below is the plan as written and is not edited.

How the order was built:
1. **P0 packages first (F01 to F04).** All four are independent of each other. Two orders are defensible: deepest layer first would put the Yolk (C++ core) before the R and Python checks. I put the three small packages first because they remove crashes that ordinary R and Python use can reach today, while the Yolk reaches R and Python only through `core_2d`'s first candidate point, and its replacement is large.
2. **P1 wrong results and crashes (F05 to F27),** C++ core first, then the C API, then the bindings, plotting, the service layer, the app and the website. **P1 packages that wait for an answer (F28 to F36)** follow, at the place they will take once answered. F30 holds only P2 findings; it stays next to F29 because both settle what an aggregation function means.
3. **Shared foundations (F37 to F39):** consistent C API error codes, Python error classes that the app and the website rely on, and a CI check that tests cannot skip and that R and Python are compared.
4. **Decided design changes (F40 to F63),** in an order that does each change once: the Heart and `layer_yolk` are removed before anything else touches those files; the random-number rewrite (Q4) comes before the competition changes that add new random draws (Q7, Q8); the plotting changes (Q13) come before the library service function (Q15), which comes before the website change. Several of these packages hold P1 findings that are additional instances of the decision (for example S02a-003 under Q2); fixing them alone would mean doing the work twice.
5. **Remaining code fixes at P2 and P3 (F64 to F76).** The rank rules do not name this group; I put it after the decided changes and before tests-only packages, because it changes library behaviour.
6. **Tests only (F77 to F83), documents (F84 to F92), housekeeping (F93 to F96).** Tests-only packages come after the fixes in their area, so their expected values are settled.

Website packages (F27, F61, F76) run in `socialchoicestudiowebsite`; every other package runs in `socialchoicelab`. Where a library package changes something the website calls, its "Parity and website" line says "flag for the website", as the workspace rule requires; the website is then brought up to date in its own package (Q15).

| Rank | Package | Title | Kind | Size | Highest final severity | Ready now? |
|---|---|---|---|---|---|---|
| 1 | F01 | Stop the crash when a stream name is mistyped | hardening | S | P0 | yes |
| 2 | F02 | R and Python check the length of every vector before calling the library | hardening | M | P0 | yes |
| 3 | F03 | R gives experiment positions and utility matrices in the right order | wrong results | S | P0 | yes |
| 4 | F04 | Replace the Yolk solver so it finds the real Yolk | wrong results | L | P0 | yes |
| 5 | F05 | Hare largest remainder gives exact ties their documented order | wrong results | S | P1 | yes |
| 6 | F06 | Nearby master seeds give independent replications | wrong results | S | P1 | yes |
| 7 | F07 | Competition engine: Aggregator, Reflect boundary and cycle detection | wrong results | M | P1 | yes |
| 8 | F08 | Voronoi cells are not dropped when a dividing line hits a corner | wrong results | S | P1 | yes |
| 9 | F09 | Indifference curves for Gaussian loss, and level sets that report bad settings | wrong results | M | P1 | yes |
| 10 | F10 | Duplicate alternatives and out-of-range indices | hardening | S | P1 | yes |
| 11 | F11 | Level-set-to-polygon checks the level set it is given | hardening | S | P1 | yes |
| 12 | F12 | The C API checks counts before multiplying them | hardening | M | P1 | yes |
| 13 | F13 | The C API rejects unknown option values | hardening | M | P1 | yes |
| 14 | F14 | Competition entry points check their inputs | hardening | S | P1 | yes |
| 15 | F15 | Seeds and whole numbers in R and Python StreamManager | hardening | S | P1 | yes |
| 16 | F16 | Competition run defaults work for 2D data in R and Python | wrong results | M | P1 | yes |
| 17 | F17 | Point arrays: reject odd lengths and wrong shapes | hardening | M | P1 | yes |
| 18 | F18 | Profiles need at least one alternative; aggregation edge cases | hardening | S | P1 | yes |
| 19 | F19 | R and Python use the same argument names, order and defaults | wrong results | M | P1 | yes |
| 20 | F20 | R plots draw a single voter or a single level | wrong results | S | P1 | yes |
| 21 | F21 | Plot functions check the voters they are given | hardening | S | P1 | yes |
| 22 | F22 | Competition animation data is the same in R and Python, and saved files load in both | wrong results | M | P1 | yes |
| 23 | F23 | Competition animation: size limits that count voters, and faster building | hardening | M | P1 | yes |
| 24 | F24 | 3D utility surface keeps its labels in place after a resize | wrong results | S | P1 | yes |
| 25 | F25 | Service layer counts a supermajority exactly | wrong results | S | P1 | yes |
| 26 | F26 | The Shiny app container builds, and app tests run automatically | app | S | P1 | yes |
| 27 | F27 | Website shows validation errors in words | website | S | P1 | yes |
| 28 | F28 | One default loss function in R and Python | wrong results | S | P1 | no: Q62 |
| 29 | F29 | Copeland ranking: one definition | wrong results | S | P1 | no: Q27 |
| 30 | F30 | Majority consistency: name or definition | wrong results | S | P2 | no: Q28 |
| 31 | F31 | Share-delta step size moves competitors | wrong results | S | P1 | no: Q32 |
| 32 | F32 | The last animation frame shows numbers that belong to it | wrong results | M (option a, in the core) or S | P1 | no: Q34 |
| 33 | F33 | Animation statistics panel: winset area and seat count | wrong results | S to M | P1 | no: Q35 Q36 |
| 34 | F34 | Names and titles cannot break or inject code into a saved page | hardening | S | P1 | no: Q37 |
| 35 | F35 | A matrix of points means the same in R and Python | wrong results | M | P1 | no: Q38 |
| 36 | F36 | Layer functions and the figure they are given | wrong results | S | P1 | no: Q39 |
| 37 | F37 | C API error codes are consistent, with no leaks on failure | hardening | M | P2 | yes |
| 38 | F38 | Python library errors are ValueError when the input is wrong | hardening | S | P2 | yes |
| 39 | F39 | Tests cannot skip silently, and R and Python are compared automatically | tests only | M | P2 | yes |
| 40 | F40 | Remove the Heart | decided design change | M | P3 | yes |
| 41 | F41 | Remove layer_yolk until the Yolk is bound | decided design change | M | P3 | yes |
| 42 | F42 | Yolk for an even number of voters and supermajorities; bind the Yolk | decided design change | L | P1 | no: Q22 Q23 |
| 43 | F43 | One version number for the whole project | decided design change | S | P3 | yes |
| 44 | F44 | Ties go to the lowest-index alternative by default, everywhere | decided design change | S | P2 | yes |
| 45 | F45 | Exact Minkowski distance at every order p | decided design change | M | P1 | yes |
| 46 | F46 | Random draws give the same numbers on every computer | decided design change | L | P1 | yes |
| 47 | F47 | A reproducibility page for users | documents | S | P3 | yes |
| 48 | F48 | Can a random number in a range equal its top value? | decided design change | S | P3 | no: Q20 |
| 49 | F49 | Weighted winsets use the weights exactly | decided design change | L | P1 | yes |
| 50 | F50 | Winset emptiness is decided exactly | decided design change | L | P2 | yes |
| 51 | F51 | Equally close competitors split voters at random; a run needs a StreamManager | decided design change | L | P1 | yes |
| 52 | F52 | Competitors at the same place share one Voronoi cell | decided design change | M | P2 | no: Q24 |
| 53 | F53 | Satisficing replaces hunter_sticker; Predator target becomes an option | decided design change | L | P2 | yes |
| 54 | F54 | Competition rules waiting for answers: seat ties, Predator self-tie, bounce, shared seeds, Hunter step | decided design change | M | P2 | no: Q26 Q27 Q28 Q29 Q30 Q32 |
| 55 | F55 | Competition space bounds: explicit, or relative to the data, and recorded | decided design change | M | P2 | yes |
| 56 | F56 | Thread-safety rule stated and checked | decided design change | M | P2 | yes |
| 57 | F57 | Indifference curves always come from the core; renderers-only rule file | decided design change | S | P2 | yes |
| 58 | F58 | Animation distance statistics come from the core | decided design change | M | none | yes |
| 59 | F59 | Utility-surface rings come from the core | decided design change | M | P2 | yes |
| 60 | F60 | Library gives front ends a service function and the scripts they need | decided design change | M | P2 | yes |
| 61 | F61 | Website becomes a thin front end over the installed library | website | M | P2 | yes |
| 62 | F62 | C API stability promises take effect only when the project opens | documents | S | P2 | yes |
| 63 | F63 | One slim status file, and document names that follow the rule | housekeeping | M | P2 | yes |
| 64 | F64 | Very large or very small numbers do not crash or mislead | hardening | M | P2 | yes |
| 65 | F65 | Uncovered-set boundary: what to return for one or two corner points | hardening | S | P2 | no: Q25 |
| 66 | F66 | The majority threshold k is checked the same way everywhere | hardening | S | P2 | yes |
| 67 | F67 | Handles in R and Python: release, copying and closed objects | hardening | M | P2 | yes |
| 68 | F68 | Error messages say what failed, what was entered and how to fix it | hardening | M | P3 | yes |
| 69 | F69 | Plot functions: small fixes and cleanup | hardening | S | P2 | yes |
| 70 | F70 | Static figure design choices waiting for answers | decided design change | M | P2 | no: Q40 Q41 Q42 Q43 Q44 |
| 71 | F71 | JavaScript widgets: zoom, play, ticks and clean-up | hardening | M | P2 | yes |
| 72 | F72 | Competition animation design choices waiting for answers | decided design change | M | P2 | no: Q45 Q46 Q47 Q48 |
| 73 | F73 | Shiny app reports library errors and refuses empty downloads | app | S | P2 | yes |
| 74 | F74 | Shiny app limits before any hosting | app | S | P2 | no: Q49 Q50 |
| 75 | F75 | Supermajority wording in the app | app | S | P3 | no: Q51 |
| 76 | F76 | Website limits before any hosting | website | S | P2 | no: Q49 Q50 |
| 77 | F77 | Competition animation tests that check values | tests only | M | P1 | yes |
| 78 | F78 | C++ geometry tests that check values (winsets, majority, hull, Copeland) | tests only | M | P2 | yes |
| 79 | F79 | C++ geometry tests that check values (uncovered set, centrality, integration) | tests only | S | P2 | yes |
| 80 | F80 | C++ aggregation and competition tests that check values | tests only | M | P2 | yes |
| 81 | F81 | C API tests that check values (part 1) | tests only | M | P2 | yes |
| 82 | F82 | C API tests that check values (part 2) | tests only | M | P2 | yes |
| 83 | F83 | R and Python binding tests that check values | tests only | M | P2 | yes |
| 84 | F84 | README and quick-start examples run as written | documents | S | P2 | yes |
| 85 | F85 | C API header and design document describe the real contract | documents | S | P2 | yes |
| 86 | F86 | Geometry and aggregation documents state only what is true | documents | S | P2 | yes |
| 87 | F87 | Architecture and development documents match the repository | documents | S | P2 | yes |
| 88 | F88 | Canvas overlay schema matches the code | documents | S | P2 | yes |
| 89 | F89 | Binding help pages and the Python API site | documents | M | P2 | yes |
| 90 | F90 | Demo scripts and notebook run correctly | documents | S | P2 | yes |
| 91 | F91 | Documents waiting for answers: old plans, milestone tags, README aims, branches, overlay names | documents | S | P2 | no: Q52 Q53 Q54 Q60 Q61 |
| 92 | F92 | Demos and the R vignette waiting for answers | documents | S | P2 | no: Q58 Q59 |
| 93 | F93 | Commit and push checks behave as documented | housekeeping | S | P2 | yes |
| 94 | F94 | Packaging and ignore files | housekeeping | S | P2 | yes |
| 95 | F95 | R help pages are regenerated and checked | housekeeping | S | P2 | yes |
| 96 | F96 | Generated sites and stricter checks waiting for answers | housekeeping | M | P2 | no: Q55 Q56 Q57 |

### F01. Stop the crash when a stream name is mistyped
- **Goal:** Today a mistyped stream name with a random tie-break closes R or Python at once, even when no tie happens. Afterwards the call stops with a clear error message and nothing crashes.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API, R, Python
- **Findings fixed:** S03b-001 [P0]; S04f-002 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** All seven tie-break entry points return SCS_ERROR_INVALID_ARGUMENT for a name outside the allowlist, from C, R and Python; one random tie-break that succeeds with a registered name (S04f-002).
- **Parity and website:** R and Python get the error from the C API; add the same test in both. Nothing the website calls changes.
- **Size:** S. Risk: low; move resolve_prng inside the try block at every call site.

### F02. R and Python check the length of every vector before calling the library
- **Goal:** Today a vector that is too short, or an empty setting, makes R crash or read memory it does not own, and Python can do the same with weights. Afterwards both languages compare every length with the count it goes with and stop with a message that says what was wrong.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, C API (glue)
- **Findings fixed:** S05b-001 [P0] (with S05a-002 merged); S05b-002 [P0]; S05b-003 [P0] (with S05a-004 merged); S05b-004 [P0]; S05c-001 [P0]; S05d-001 [P0]; S05a-003 [P1]; S06b-004 [P2]; S05b-014 [P3]; S05b-015 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** For each function in the findings: a short vector, an empty config value (NULL, numeric(0)), zero weights length in competition_run and a short weights array in weighted_majority_prefers_2d and weighted_winset_2d each give the same end-user error in R and Python (S06b-004 lists the cases).
- **Parity and website:** Same checks and same message text in R and Python in this change. Python competition_run and StreamManager are called by the website; only bad input is affected, so no website change is expected (flag it in the notes).
- **Size:** M. Risk: many call sites; a shared length-check helper in each language keeps it uniform.

### F03. R gives experiment positions and utility matrices in the right order
- **Goal:** Today R mixes up which run and competitor a final position belongs to, and reads a matrix of utilities column by column, so voters get the wrong rankings. Afterwards R gives the same numbers as Python.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R (code and glue)
- **Findings fixed:** S05a-001 [P0]; S06b-001 [P0]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** run_final_positions with 2 or more runs and 2 or more competitors equals Python; profile_from_utility_matrix with a tie-free 3 by 2 matrix equals Python; the R test that asserts the wrong layout is corrected.
- **Parity and website:** Python is already right; add the matching Python test so both suites check the same values.
- **Size:** S. Risk: low; check any R demo that relied on the old layout.

### F04. Replace the Yolk solver so it finds the real Yolk
- **Goal:** Today the Yolk calculation never leaves the average voter position, so its centre and radius are wrong for almost every input, and core_2d starts its search from that wrong point. Afterwards the Yolk is computed by a cited exact method for simple majority with an odd number of voters, and core_2d is checked again.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, documents
- **Findings fixed:** S02b-002 [P0]; S03b-004 [P1]; S04c-001 [P1]; S04f-001 [P1]; S02b-009 [P2]; S02b-011 [P2]; S03b-010 [P2]; S04c-003 [P2]; S04c-004 [P2]; S04c-009 [P2]; S04f-006 [P2]; S02b-016 [P3]
- **Decided work carried out:**
  - Q14 Implies: recheck core_2d, which uses the Yolk centre as its first candidate, when the solver is replaced.
- **Needs the owner first:** nothing for this package. The even-number and supermajority rule waits for Q22 and is split into F42; Q23 affects only claims, also in F42.
- **Depends on:** none
- **Tests to add:** Right triangles 3-4-5, 6-8-10 and the thin 10-by-1 triangle give the incircle; one asymmetric 5-voter case against an independent LP; coordinates near 3e7 give a finite answer; scs_yolk_2d rejects a non-Euclidean config and bad num_samples; duplicate voters.
- **Parity and website:** The Yolk is not bound in R or Python (Q14), so no binding change. core_2d results in R and Python may change; the website does not call core_2d.
- **Size:** L. Risk: choosing and citing a published exact algorithm (Stage 1 K1 names Gudmundsson and Wong 2019 as top candidate).

### F05. Hare largest remainder gives exact ties their documented order
- **Goal:** Today rounding in the remainders decides some exactly tied last seats, against the documented rule. Afterwards remainders are compared exactly, so the documented order decides every tie.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core
- **Findings fixed:** S02c-001 [P1]; S04d-004 [P1]; S02c-009 [P2] (with S04d-018 merged); S02c-013 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing for the exact comparison. Q26 (who wins a tied last seat) decides the final step of the order; that part is in F54.
- **Depends on:** none
- **Tests to add:** Votes {0,7,35} with 9 seats give (0,1,8); a grid of exact-tie cases; every error branch of both seat methods (S02c-009).
- **Parity and website:** Core only; competition results in R and Python change where exact ties occurred. Flag for the website (seat totals can change).
- **Size:** S. Risk: low; integer arithmetic for the remainders.

### F06. Nearby master seeds give independent replications
- **Goal:** Today experiments with master seeds 1 and 2 reuse the same 100 run seeds, so two studies that look independent are mostly duplicates. Afterwards the master seed and the run number are mixed before they are combined.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, documents
- **Findings fixed:** S02a-002 [P1]; S04a-002 [P1]; S04a-012 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Masters 1 and 2 with 100 runs share no run seed; golden run seeds for fixed masters; StreamManager contracts listed in S04a-012.
- **Parity and website:** Core only; seeded experiment results in R and Python change once. Do this before F46 so golden values are set once.
- **Size:** S. Risk: low; changes every seeded experiment result once.

### F07. Competition engine: Aggregator, Reflect boundary and cycle detection
- **Goal:** Today an Aggregator with no supporters walks towards the point (0, 0), a Reflect boundary can loop for ever on a large step, and runs stop early on false cycles. Afterwards each of these follows its documented rule, and bad step or stopping values are rejected.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API
- **Findings fixed:** S02d-001 [P1]; S02d-003 [P1]; S02d-004 [P1]; S04d-008 [P1]; S04d-010 [P1]; S04d-011 [P1]; S02d-007 [P2]; S02d-009 [P2]; S02d-010 [P2]; S03c-006 [P2]; S04d-017 [P2]; S02d-013 [P3]; S02d-018 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q30 (flip direction on a bounce) decides only one test about heading after a bounce; it is kept in F54.
- **Depends on:** none
- **Tests to add:** Zero-supporter Aggregator stays put; Reflect with steps 1e9, 1e17 and Inf returns at once or is rejected; lower-bound reflection; signatures distinguish 500.0001 and 500.0004; a stationary state is not called a cycle; NaN and Inf step and termination values are rejected; seat_count above the active competitors fails before round 0.
- **Parity and website:** Core and C API; R and Python see the new errors and trajectories. Flag for the website (trajectories change).
- **Size:** M. Risk: changes trajectories users have already seen; L&S is the reference, not the target.

### F08. Voronoi cells are not dropped when a dividing line hits a corner
- **Goal:** Today a voter region (Voronoi cell) disappears when a dividing line passes exactly through a corner, for example with three sites at (0,0), (2,0), (0,2). Afterwards every site gets its cell.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python (tests)
- **Findings fixed:** S02b-004 [P1]; S06d-005 [P1]; S04b-003 [P2]; S04b-009 [P2]; S04e-008 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. The shared cell for competitors at the same place (Q7, Q24) is F52.
- **Depends on:** none
- **Tests to add:** Sites on a box diagonal and on box corners; a 2 by 2 grid of sites; cell areas sum to the box area; vertex values, in C++, the C API and the canvas tests of R and Python.
- **Parity and website:** Core fix; add the same canvas test in R and Python. Not used by the website.
- **Size:** S. Risk: low; deduplicate vertices before the simplicity check.

### F09. Indifference curves for Gaussian loss, and level sets that report bad settings
- **Goal:** Today an indifference curve with Gaussian loss fails for a status quo more than about 6 units away, and a one-dimensional level set quietly returns nothing when a setting is wrong. Afterwards the curve is built from distance directly and bad settings give an error.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python
- **Findings fixed:** S02a-004 [P1]; S02a-005 [P1]; S04a-004 [P1]; S04a-005 [P1]; S02a-007 [P2]; S02a-010 [P2]; S04a-009 [P2]; S04a-011 [P2]; S02a-017 [P3]; S02a-018 [P3]; S02a-019 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. Q19 (threshold curve inside the zone) and Q21 (formula sources) are open but no finding here depends on them.
- **Depends on:** none
- **Tests to add:** Gaussian and threshold curves through far and near points in 1D and 2D; precision near d = 0; level_set_1d rejects negative sensitivity, NaN level and unknown loss type; 1D weights, vertex orientation and normalize_utility values (S04a-009, S04a-011).
- **Parity and website:** Core change; R and Python get it through the C API; add the same binding test in both.
- **Size:** M. Risk: changes the 1D result from empty to an error for bad settings.

### F10. Duplicate alternatives and out-of-range indices
- **Goal:** Today two alternatives at the same point are both reported as the first one, and the Condorcet predicates answer "true" for an index that does not exist (Python passes it, R stops). Afterwards each alternative keeps its own index and a bad index is an error in every language.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python
- **Findings fixed:** S02c-004 [P1] (with S03b-006 merged); S03b-003 [P1]; S04d-006 [P1]; S04f-003 [P2]; S04f-004 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Duplicate alternatives in uncovered_set_2d; indices 99, -1 and n for both predicates; a cycle profile that separates the two predicates.
- **Parity and website:** R already checks the range; make the R and Python messages the same.
- **Size:** S. Risk: low.

### F11. Level-set-to-polygon checks the level set it is given
- **Goal:** Today a hand-edited level set can return made-up vertices, read past the end of a vector, or crash R. Afterwards the C API, R and Python all check the shape, the number of vertices and the exponent.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API, R (glue), Python
- **Findings fixed:** S03a-003 [P1]; S05b-005 [P1] (with S05a-010 merged); S03a-011 [P2]; S04e-005 [P2]; S05c-009 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Polygon with 6 vertices, vector instead of matrix, missing keys, negative radius, exponent 0, -2 and 5000, in C, R and Python; a POLYGON level set reports its real centre or documents (0, 0).
- **Parity and website:** Same checks and messages in R and Python.
- **Size:** S. Risk: low.

### F12. The C API checks counts before multiplying them
- **Goal:** Today a huge or negative count can overflow inside the library's own safety check, which is then skipped, so the call reads or writes past a buffer. Afterwards one shared helper rejects bad counts before any arithmetic.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API
- **Findings fixed:** S03a-004 [P1]; S03a-005 [P1]; S03b-002 [P1]; S03c-004 [P1]; SCP-003 [P1]; S03a-009 [P2]; S03b-009 [P2]; S03c-008 [P2]; S04e-001 [P2]; S04f-005 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Counts of -1, 0, INT_MAX/2+1 and -1073741825 for every entry point that takes a count (Voronoi, hull, pairwise, competition, profiles), run as separate processes or after the fix so a crash does not stop the suite (S04e-001, S04f-005).
- **Parity and website:** C API only; R and Python pass real lengths. No website change.
- **Size:** M. Risk: low; one helper used at about 20 call sites.

### F13. The C API rejects unknown option values
- **Goal:** Today an unknown loss, distance, seat rule, boundary or objective number is silently replaced by a default, for example Hare runs as plurality. Afterwards an unknown value is an error, and the option fields use fixed-width integers.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API, R (glue), Python (cdef)
- **Findings fixed:** S03a-002 [P1]; S03c-003 [P1]; S03b-008 [P2]; S03h-002 [P2]; S04e-003 [P2]; S04f-012 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. Q12 allows the struct change now.
- **Depends on:** none
- **Tests to add:** Value 99 for every enum and for tie_break gives SCS_ERROR_INVALID_ARGUMENT; struct sizes still match the Python cdef.
- **Parity and website:** Update Python cdef and R glue in the same change.
- **Size:** M. Risk: ABI change in public structs; check every binding struct.

### F14. Competition entry points check their inputs
- **Goal:** Today the experiment runner accepts NaN positions, an infinite step can hang a run, a missing output buffer crashes, and the 1D winset accepts NaN voters. Afterwards these calls reject such values with a clear error.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API
- **Findings fixed:** S03a-006 [P1] (with S05b-009 merged); S03c-001 [P1]; S03c-002 [P1]; S03c-005 [P1]; S03c-009 [P2]; S04e-004 [P2]; S04f-013 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** NaN and Inf positions, headings, voters, steps and stopping values in run and experiment; null and short strategy_kinds buffers; NaN voters in winset_interval_1d; retain_traces either readable or removed (S04e-004, S04f-013).
- **Parity and website:** R and Python see new errors; add the same binding tests in both. Flag for the website (bad input now gives 400-class errors from the library).
- **Size:** S. Risk: low.

### F15. Seeds and whole numbers in R and Python StreamManager
- **Goal:** Today R turns seeds such as -1, NaN or 1e30 into other seeds without a word, and uniform_choice returns negative numbers above 2^31. Afterwards both languages accept the same seeds and whole numbers and reject the rest with the same message.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R (code and glue), Python
- **Findings fixed:** S05a-007 [P1] (with S05b-007 merged); S05b-006 [P1] (with S05a-006 merged); S05a-012 [P2]; S05b-010 [P2]; S05c-007 [P2]; S05c-008 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Seeds -1, NaN, Inf, 1.5, 2^53+1 and 2^64 give the same result or error in R and Python; uniform_choice(3e9); skip(-1); stream names with non-ASCII text; StreamManager("voters") in Python.
- **Parity and website:** Both languages in this change. Website calls StreamManager with integer seeds; flag for the website.
- **Size:** S. Risk: low.

### F16. Competition run defaults work for 2D data in R and Python
- **Goal:** Today the default distance setting makes a 2D competition run quietly one-dimensional in R and fail in Python, and the voters drawn by draw_voters are rejected by competition_run. Afterwards the defaults follow the data and the documented calls work.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python
- **Findings fixed:** S05a-005 [P1]; S05d-004 [P1]; S05b-008 [P2]; S05d-006 [P2]; S05d-007 [P2]; S05d-008 [P2]; S05d-017 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F02 (length checks in the same functions).
- **Tests to add:** Default call with 2D data in both languages; draw_voters output passed to competition_run; 1D flat vectors in Python; NA and non-whole competition settings rejected.
- **Parity and website:** Both languages in this change. The website calls competition_run: flag for the website.
- **Size:** M. Risk: default behaviour of a common call changes.

### F17. Point arrays: reject odd lengths and wrong shapes
- **Goal:** Today Python reads a 3-column or transposed array as pairs of points, and both languages drop an odd last number, giving plausible but wrong answers. Afterwards a bad shape stops with a message naming the shape it got.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python, R
- **Findings fixed:** S05d-003 [P1] (with S05c-006 merged); S05a-013 [P2]; S05a-014 [P2]; S05d-009 [P2]; S05d-016 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing for odd lengths and wrong widths. Whether an n by 2 matrix is accepted is Q38 (F35).
- **Depends on:** F02.
- **Tests to add:** Odd length, n by 3, 2 by n, and 3-D arrays in every point-taking function; non-whole and string counts in R.
- **Parity and website:** Same rules and messages in R and Python.
- **Size:** M. Risk: scripts that relied on silent flattening start to fail; fix demos in the same change.

### F18. Profiles need at least one alternative; aggregation edge cases
- **Goal:** Today a profile with no alternatives works in Python and fails in R, and a NaN score can loop for ever. Afterwards both are rejected with a clear error in every layer, and scoring rules give the same winners whatever the voter order.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python
- **Findings fixed:** S06b-008 [P1]; S02c-005 [P2]; S02c-006 [P2]; S02c-007 [P2]; S04d-013 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Zero-alternative profile errors identically in R and Python; NaN score; voter-order invariance of scoring_rule winners; the test asserting zero alternatives is accepted is changed (S04d-013).
- **Parity and website:** Both languages through the core error.
- **Size:** S. Risk: low.

### F19. R and Python use the same argument names, order and defaults
- **Goal:** Today the same call means different things in R and Python, for example a StreamManager lands in "lo", or k and grid size swap places. Afterwards each function has one signature, one set of defaults and one string spelling rule in both languages.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, documents
- **Findings fixed:** S05a-009 [P1] (with S05d-005 merged); S05c-003 [P1]; S05c-004 [P1]; S06a-001 [P1]; S06a-002 [P1]; S06b-007 [P1]; S06a-004 [P3]; S06b-015 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing; the package proposes one spelling per difference for the owner to approve before editing (project rule). Q46 differences are in F72.
- **Depends on:** F02, F16, F17 (same functions; avoid editing twice).
- **Tests to add:** A generated table of every public signature in R and Python that must match (from Stage 6a); load_scenario status_quo is the same empty value; upper-case strings handled the same.
- **Parity and website:** This package is the parity fix. Flag for the website: Python names it calls may change.
- **Size:** M. Risk: breaks existing scripts, demos and notebook; update them in the same change.

### F20. R plots draw a single voter or a single level
- **Goal:** Today R sends a single voter or a single contour level as a bare number, so the page draws nothing or throws. Afterwards one voter, one alternative and one level draw the same as in Python.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, JavaScript
- **Findings fixed:** S07a-001 [P1] (with S06c-001 merged); S07c-002 [P1]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** One voter, one alternative, one level in R and Python; R payload fields are arrays; the JS normalises bare values.
- **Parity and website:** R fix plus shared JS; Python already sends arrays.
- **Size:** S. Risk: low.

### F21. Plot functions check the voters they are given
- **Goal:** Today a NaN voter is drawn at 0 in R and empties the axis in Python, and odd-length or malformed voters are read differently in each language. Afterwards both languages reject such voters with the same message.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S06c-002 [P1]; S06d-009 [P1]; S07a-005 [P1]; S07a-007 [P2]; S07b-011 [P2]; S07c-007 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing; matrices of voters are Q38 (F35).
- **Depends on:** F17 (same shape helper).
- **Tests to add:** NaN, Inf, odd-length and malformed voters for every plot function in R and Python; invalid-input table of S06c-002; JS does not draw null coordinates at 0.
- **Parity and website:** Same checks and messages in R and Python.
- **Size:** S. Risk: low.

### F22. Competition animation data is the same in R and Python, and saved files load in both
- **Goal:** Today an empty 1D winset shows "0.0000" in R and "empty" in Python, a Python-saved file can fail to load in R, an R file saved at the default size cannot be shown again, and a run with no rounds differs. Afterwards both languages write and read the same data.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S06d-007 [P1]; S06d-008 [P1]; S06d-010 [P1]; S07d-002 [P1]; S06d-013 [P2]; S06d-018 [P2]; S07b-005 [P2]; S07b-014 [P2]; S07d-003 [P2]; S06d-021 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Empty 1D winset in both languages and in the JS; save in one language, load in the other, for 1D and 2D; default size; zero rounds; frames with no overlays; overlays_static present; file version checked.
- **Parity and website:** Both languages and the shared JS. The website serves competition_canvas.js: flag for the website.
- **Size:** M. Risk: changes the saved-file format; old files may need the version check.

### F23. Competition animation: size limits that count voters, and faster building
- **Goal:** Today the winset limit ignores the number of voters, so ordinary runs can take hours, and R spends up to 100 seconds writing curves. Afterwards the limits reflect the real cost and each winset is computed once.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S07b-003 [P1]; S06d-011 [P2]; S06d-012 [P2]; S07b-004 [P2]; S07d-008 [P2]; S07a-018 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** winset_max scales with voters; one winset build per seat holder and frame; R and Python build times for a fixed case; winset_k honoured in 1D or rejected; limit boundary values.
- **Parity and website:** Same limits and messages in R and Python.
- **Size:** M. Risk: new limits may refuse runs that used to finish slowly.

### F24. 3D utility surface keeps its labels in place after a resize
- **Goal:** Today, after the window is resized, every label of the 3D surface is placed for the old size. Afterwards labels follow the new size, and a drawing error shows a message instead of a blank box.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** JavaScript
- **Findings fixed:** S07c-001 [P1]; S07c-008 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Headless JS check that labels move after resize; an exception inside renderValue shows a message.
- **Parity and website:** Shared JS used by R and Python.
- **Size:** S. Risk: low.

### F25. Service layer counts a supermajority exactly
- **Goal:** Today 56% of 25 voters becomes 15 voters instead of 14 because of rounding, so the app draws the wrong winset. Afterwards the count is exact, the reported k is the one used, and misspelled request keys are rejected.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python (service layer)
- **Findings fixed:** S08-003 [P1]; S08-012 [P2]; S08-013 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. The wording of the slider (Q51) is F75.
- **Depends on:** none
- **Tests to add:** All fractions and voter counts on a grid against exact rational arithmetic; reported k equals the library k; unknown keys and string booleans rejected.
- **Parity and website:** The service layer is Python-only by decision (K13); no R port.
- **Size:** S. Risk: low.

### F26. The Shiny app container builds, and app tests run automatically
- **Goal:** Today the app's Dockerfile cannot build, nothing runs the app tests, and the image runs as the administrator account. Afterwards the image builds, app tests run on GitHub, and the image is smaller and safer.
- **Kind:** app
- **Where the session runs:** socialchoicelab
- **Layers touched:** app, scripts
- **Findings fixed:** S08-001 [P1]; S08-019 [P2]; S08-020 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** CI job that builds the image (or the library without tests) and runs app/tests; a service test that checks a number.
- **Parity and website:** App only.
- **Size:** S. Risk: CI time.

### F27. Website shows validation errors in words
- **Goal:** Today every form mistake on the website shows "[object Object]". Afterwards the page shows what was wrong, NaN and infinity are refused, and the run summary uses words instead of codes.
- **Kind:** website
- **Where the session runs:** socialchoicestudiowebsite
- **Layers touched:** website
- **Findings fixed:** S08-002 [P1]; S08-009 [P2]; S08-022 [P3]; S08-023 [P3]; S08-024 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. The "Final vote shares" wording follows Q34 (F32).
- **Depends on:** none
- **Tests to add:** Website tests for a 422 detail list, NaN and Inf fields, empty boxes and large seeds.
- **Parity and website:** Website only.
- **Size:** S. Risk: low.

### F28. One default loss function in R and Python
- **Goal:** Today the same call gives -2 in R and -4 in Python because the default loss differs. Afterwards both languages use the default the owner chooses.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, documents, demos
- **Findings fixed:** S05a-008 [P1] (with S05c-002, S09d-006 merged); S06b-002 [P1]; S09d-003 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q62 blocks all of it.
- **Depends on:** none
- **Tests to add:** distance_to_utility(2) and the threshold default equal in R and Python; the two contradicting default tests replaced by one shared expectation; demo label fixed.
- **Parity and website:** Both languages in this change. Flag for the website if it relies on the Python default.
- **Size:** S. Risk: changes numbers for one language.

### F29. Copeland ranking: one definition
- **Goal:** Today pairwise_ranking claims to be Copeland but counts differently and disagrees with the Copeland functions. Afterwards both use the definition the owner chooses.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02c-002 [P1]; S04b-014 [P2]; S04d-005 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q27 blocks all of it.
- **Depends on:** none
- **Tests to add:** Profiles where wins-only and wins-minus-losses differ; ties, metric and k cases for Copeland (S04b-014).
- **Parity and website:** Both languages through the core.
- **Size:** S. Risk: low.

### F30. Majority consistency: name or definition
- **Goal:** Today is_majority_consistent tests "is the Condorcet winner" while its name says something else. Afterwards the name or the code matches, as the owner decides.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02c-003 [P2]; S04d-003 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q28 blocks all of it.
- **Depends on:** F10 (index checks in the same function).
- **Tests to add:** Rewrite the four tests to the chosen meaning.
- **Parity and website:** Both languages.
- **Size:** S. Risk: low.

### F31. Share-delta step size moves competitors
- **Goal:** Today the share-delta step option never moves anyone. Afterwards the step depends on the quantity the owner chooses.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, R, Python
- **Findings fixed:** S02d-002 [P1]; S04d-009 [P1]
- **Decided work carried out:** none
- **Needs the owner first:** Q32 blocks all of it.
- **Depends on:** F07.
- **Tests to add:** A run with the policy moves competitors by the expected step after round 0.
- **Parity and website:** Both languages through the core. Flag for the website (step options).
- **Size:** S. Risk: low.

### F32. The last animation frame shows numbers that belong to it
- **Goal:** Today the "Final" frame shows the positions after the last move with the vote shares from before it. Afterwards the frame and the final shares match, in the way the owner chooses.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python
- **Findings fixed:** S07b-001 [P1]; S02d-008 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q34 blocks all of it.
- **Depends on:** F22.
- **Tests to add:** Final frame shares equal a count at the final positions (option a), or the frame has no shares (b, c); final_vote_shares documented.
- **Parity and website:** Both languages. Reaches the website through F60 and F61; flag for the website.
- **Size:** M (option a, in the core) or S. Risk: changes results users have seen.

### F33. Animation statistics panel: winset area and seat count
- **Goal:** Today the "Area" number adds overlapping winsets and "Seats: N" counts seat holders in the first frame. Afterwards both show what the owner chooses, labelled correctly.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript, C++ core (option a of Q35)
- **Findings fixed:** S07d-001 [P1]; S07d-004 [P1]
- **Decided work carried out:** none
- **Needs the owner first:** Q35 blocks the area part; Q36 blocks the seat part.
- **Depends on:** F58 (stats come from the payload).
- **Tests to add:** Multi-seat run: area equals the union area (or per holder); a 3-seat run won by one competitor.
- **Parity and website:** Both languages and the shared JS.
- **Size:** S to M. Risk: low.

### F34. Names and titles cannot break or inject code into a saved page
- **Goal:** Today a title or name containing "</script>" adds a working script to a page saved by Python, and "<!--<script>" breaks pages in both languages. Afterwards every name is either escaped or refused, as the owner decides.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python, R, JavaScript
- **Findings fixed:** S07a-004 [P1]; S07b-002 [P1]; S07a-006 [P2]; S07a-014 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q37 blocks all of it.
- **Depends on:** none
- **Tests to add:** Names with </script>, <!--<script> and & in every page builder and in a loaded .scsview file; the three Python page builders share one function.
- **Parity and website:** Both languages.
- **Size:** S. Risk: low.

### F35. A matrix of points means the same in R and Python
- **Goal:** Today an n by 2 matrix of points is read column by column in R, so the wrong voters are used, and row by row in Python. Afterwards both languages accept it by rows or both reject it, as the owner decides.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python
- **Findings fixed:** S06b-003 [P1]; S07a-003 [P1]
- **Decided work carried out:** none
- **Needs the owner first:** Q38 blocks all of it. Q38 is written for plot functions; the same answer is needed for every function that takes points.
- **Depends on:** F17.
- **Tests to add:** n by 2 matrices in every point-taking function, plot and non-plot, give the same result in R and Python or the same error.
- **Parity and website:** Both languages.
- **Size:** M. Risk: wide reach across R functions.

### F36. Layer functions and the figure they are given
- **Goal:** Today a Python layer function changes the figure passed to it, while R returns a copy. Afterwards Python behaves like R, or the difference is documented, as the owner decides.
- **Kind:** wrong results
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python, documents
- **Findings fixed:** S07a-002 [P1, question]
- **Decided work carried out:** none
- **Needs the owner first:** Q39 blocks all of it.
- **Depends on:** none
- **Tests to add:** Building two figures from one base figure in both languages.
- **Parity and website:** Both languages.
- **Size:** S. Risk: notebooks that call layer_x(fig) without keeping the result.

### F37. C API error codes are consistent, with no leaks on failure
- **Goal:** Today a failed winset or profile call leaks memory, a too-small buffer gives one of two codes, and some input errors are called internal errors. Afterwards each failure has one documented code and nothing leaks.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API, R (glue), Python, documents
- **Findings fixed:** S03a-001 [P2]; S03a-008 [P2] (with S03h-004 merged); S03a-010 [P2]; S03b-007 [P2]; S03c-010 [P2]; S03h-003 [P2] (with S03b-013 merged); S03h-008 [P2]; S04e-002 [P2]; S04f-011 [P2]; S04f-014 [P2]; S03a-013 [P3]; S03h-015 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Failing factory calls under a leak check; every fixed-size output with a short buffer returns BUFFER_TOO_SMALL; export_boundary returns INVALID_ARGUMENT for bad input; out-of-memory paths return OUT_OF_MEMORY.
- **Parity and website:** Python and R map the codes; check both. Flag for the website (error classes it sees).
- **Size:** M. Risk: bindings that test a specific code change.

### F38. Python library errors are ValueError when the input is wrong
- **Goal:** Today an input error found by the library is not a ValueError, so the app and the website treat it as a crash. Afterwards wrong input raises a ValueError subclass in every path.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python
- **Findings fixed:** S05c-010 [P2]; S05d-010 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F37.
- **Tests to add:** Every SCSInvalidArgumentError is a ValueError; factory failures raise the subclass.
- **Parity and website:** R has no exception classes; message text stays the same. Flag for the website (its except clauses).
- **Size:** S. Risk: low.

### F39. Tests cannot skip silently, and R and Python are compared automatically
- **Goal:** Today many R tests skip without notice when the library is missing, CI does not run binding jobs for some changes, and nothing checks that the copied JS, scenario and notebook files stay equal. Afterwards a skip fails CI, R and Python run the same cases and compare results, and copies are checked.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** R tests, Python tests, scripts, CI
- **Findings fixed:** S06b-013 [P2]; S06c-008 [P2]; S06c-009 [P2]; S09b-003 [P2]; S09d-015 [P2]; S06b-016 [P3]; S06d-019 [P3]; S09b-024 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** CI fails on any skipped binding test; a shared case file run by R and Python with results compared; byte-compare of the duplicated files; CI path filter includes docs; local and CI commands match.
- **Parity and website:** This package is the parity check. No library behaviour changes.
- **Size:** M. Risk: CI time.

### F40. Remove the Heart
- **Goal:** The Heart calculation is not Schofield's Heart and is withdrawn (Q1). Afterwards no Heart code, test, C API function or document claim remains until a correct Heart is written as a separate task.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents, scripts
- **Findings fixed:** S02b-019 [P3, wontfix]; S03b-017 [P3, wontfix]; S03h-009 [P3, wontfix]; S04c-012 [P3, wontfix]; S04f-021 [P3, wontfix]; S05a-019 [P3, wontfix]; S07d-010 [P3, wontfix]; S09a-013 [P3, wontfix]; S09b-008 [P3, wontfix]; S09c-012 [P3, wontfix]
- **Decided work carried out:**
  - Q1 Implies: delete heart.h, test_heart.cpp and the Heart tests in test_geometry_integration.cpp:367-400.
  - Q1 Implies: remove scs_heart_2d, scs_heart_boundary_size_2d, scs_heart_boundary_2d and their tests in test_c_api.cpp.
  - Q1 Implies: remove or mark withdrawn the Heart sections of geometry_design.md, c_api_design.md, Design_Document.md, canvas_overlay_schema.md, the MVP and service-layer docs, service.py:19 and the WHERE_WE_ARE.md Known Issues entry.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Build and test suites pass with the Heart gone; a grep check that no Heart symbol remains outside the archive.
- **Parity and website:** R and Python never bound the Heart; remove the doc mentions in both. Website not affected (Q1).
- **Size:** M. Risk: low; many files, no behaviour others use.

### F41. Remove layer_yolk until the Yolk is bound
- **Goal:** layer_yolk draws a circle the user types in, under the name Yolk (Q14). Afterwards it is gone from R, Python, the JavaScript, themes, tests, notebook and documents, until the Yolk is bound with a correct solver.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript, documents
- **Findings fixed:** S07c-015 [P3, wontfix]
- **Decided work carried out:**
  - Q14 Implies: remove layer_yolk from plots.py and spatial_voting_canvas.R, NAMESPACE, layer_yolk.Rd, _pkgdown.yml, docs/python/api/plots.md and the link at spatial_voting_canvas.R:97.
  - Q14 Implies: remove the Yolk drawing, hover, legend and toggle code from both copies of spatial_voting_canvas.js, keeping them identical.
  - Q14 Implies: remove the "yolk" theme entries in palette.py, plots.py, palette.R and spatial_voting_canvas.R.
  - Q14 Implies: remove the unused SCS_Yolk2d struct from the Python cdef.
  - Q14 Implies: remove or rewrite the Yolk tests in test_plots.py, test_palette.py, test_plots.R and test_palette.R; keep test_service.py:102-107.
  - Q14 Implies: remove the Yolk cell and the second layer_yolk call from the notebook.
  - Q14 Implies: drop the yolk and the heart from README.md:16.
  - Q14 Implies: update visualization_design.md:21, 54, 147 and the Yolk entries of canvas_overlay_schema.md; add a CHANGELOG entry.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Plot and palette tests pass without Yolk entries; the two JS copies stay byte-identical; test_service still rejects a Yolk overlay.
- **Parity and website:** Removed from R and Python in the same change. Website not affected (Q14).
- **Size:** M. Risk: low.

### F42. Yolk for an even number of voters and supermajorities; bind the Yolk
- **Goal:** Today the Yolk uses only one edge of each median band when the number of voters is even or a supermajority is used, and the cited sources do not support two claims. Afterwards the rule the owner chooses is implemented and the Yolk is bound in R and Python, with layer_yolk drawing only a computed Yolk.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02b-005 [P1, question]; S04c-002 [P1]; S02b-017 [P3]; S04c-015 [P3]
- **Decided work carried out:**
  - Q14 Implies: when yolk_2d is bound, add R and Python tests with identical results, the known-answer cases and the non-Euclidean error.
- **Needs the owner first:** Q22 blocks the even-n and supermajority rule; Q23 blocks the claim that the Yolk centre is in the uncovered set (tests and citations). Q14 binds the Yolk only after both are answered.
- **Depends on:** F04 (new solver), F41 (layer_yolk removed first).
- **Tests to add:** Mirrored voter sets give the same radius for n = 6 and 8; known even-n cases from Koehler (1992) if Q22 (a); R and Python yolk_2d identical; non-Euclidean config rejected.
- **Parity and website:** yolk_2d and layer_yolk added to R and Python together.
- **Size:** L. Risk: source for the supermajority Yolk is open.

### F43. One version number for the whole project
- **Goal:** Today CMake says 0.1.0, the C API says 0.2.0 and the packages say 0.3.0 (Q11). Afterwards all say 0.3.0, a check fails when they differ, and R and Python refuse to load a library with another version.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C API, R, Python, scripts, documents
- **Findings fixed:** S03h-010 [P3]; S05b-018 [P3]; S05c-013 [P3]; S09a-016 [P3]
- **Decided work carried out:**
  - Q11 Implies: CMakeLists.txt:2 and scs_api.h:29-31 say 0.3.0.
  - Q11 Implies: check-all.sh compares all five copies and fails on a mismatch.
  - Q11 Implies: R and Python add the load-time version check, with a test for the mismatch error.
  - Q11 Implies: c_api_design.md:37-42 says the C API version is the project version; reconcile lines 44-49 and 620-625 with Q11 and Q12.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** Mismatched library version gives the end-user error in R and Python; check-all.sh fails on a changed copy.
- **Parity and website:** Same load check and message in R and Python. Website not affected (Q11).
- **Size:** S. Risk: low.

### F44. Ties go to the lowest-index alternative by default, everywhere
- **Goal:** Today the C++ default tie-break is random with no random-number source, which fails on any tie, and some documents call random the default (Q3). Afterwards smallest index is the default in every layer and the documents warn when to use random.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, documents, R, Python
- **Findings fixed:** S04d-020 [P2]; S09c-003 [P2]; S02c-010 [P3]
- **Decided work carried out:**
  - Q3 Implies: plurality.h:70, borda.h:79, 97, antiplurality.h:80, scoring_rule.h:109, social_ranking.h:41, 92 default to kSmallestIndex, with @param comments.
  - Q3 Implies: aggregation_design.md section 3 states the default and when to use kRandom.
  - Q3 Implies: R (voting_rules.R, social.R) and Python (_voting_rules.py, _social.py) docs add the bias warning.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** A tie with no tie_break argument goes to the lowest index in C++, R and Python (S04d-020).
- **Parity and website:** Docs in both languages. Website not affected.
- **Size:** S. Risk: low.

### F45. Exact Minkowski distance at every order p
- **Goal:** Today a Minkowski distance with p of 100 or more is replaced by a different distance (Chebyshev), in distances, indifference curves and winsets (Q2). Afterwards the exact distance is used at every p, with scaling so large and small numbers do not overflow.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python (tests), documents, scripts
- **Findings fixed:** S02a-003 [P1]; S04a-001 [P1, decided]; S04a-003 [P1]; S00-001 [P2, decided]; S02a-009 [P2]; S04a-006 [P2, decided]; S04a-007 [P2]; S04a-013 [P2]; S04b-007 [P2]; S06b-010 [P2]; S02a-015 [P3]; S04a-016 [P3]; S04e-019 [P3]; S09c-018 [P3]
- **Decided work carried out:**
  - Q2 Implies: distance_functions.h drops k_minkowski_chebyshev_cutoff and uses scaled Minkowski.
  - Q2 Implies: winset.h:163-169 drops the p >= 100 square branch.
  - Q2 Implies: level_set.h:335-337 superellipse sampling checked for underflow at very large p.
  - Q2 Implies: rewrite test_distance_functions.cpp:275-300 and test_distance_speed.cpp:47-80, 162-181; add tests at p = 50, 99, 100, 1000 with differences of about 1e4 and 1e-4.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** The Q2 list; level_set_2d at p >= 100 returns a superellipse; winset at p = 150; C API distance at p = 1000; AccuracyCheck runs in CI with a relative tolerance of 1e-12; binding value tests for non-Euclidean distances.
- **Parity and website:** Numbers change through the core in both languages. Flag for the website if it offers Minkowski.
- **Size:** M. Risk: changes numbers users see at large p.

### F46. Random draws give the same numbers on every computer
- **Goal:** Today the same seed can give different random numbers on a Mac and on Linux, because standard-library distributions and the order of two draws in one call differ (Q4). Afterwards the project uses its own cited draw algorithms, a fixed draw order, a version number for the algorithms, and a CI check on both systems.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, scripts, CI
- **Findings fixed:** S02d-005 [P1]; S03b-005 [P1]; SCP-004 [P1]; S02a-008 [P2] (with S03c-007 merged); S04a-008 [P2]; S04d-007 [P2, decided]; S04e-013 [P2]; S04f-007 [P2, decided]; S02a-012 [P3]; S02a-013 [P3]; S02a-014 [P3]; S04a-014 [P3]; S04a-015 [P3]; S04d-025 [P3]
- **Decided work carried out:**
  - Q4 Implies: prng.h:68-259 uses project-owned, cited algorithms.
  - Q4 Implies: tie_break.h:66, borda.h:126, social_ranking.h:69, profile_generators.h:65-151, step_policy.h:44-59 and initialization.h:55-67 draw only through PRNG methods.
  - Q4 Implies: add an RNG algorithm-version constant, exposed through the C API and recorded in experiment results.
  - Q4 Implies: add a cross-platform golden-value test in CI (macOS and Ubuntu).
  - Q4 Implies: regenerate seeded expected values in existing tests once.
  - Q4 Implies: compile libscs_api with -ffp-contract=off; disable Eigen vectorisation or list the ARM FMA difference; add the symmetric-tie regression test.
- **Needs the owner first:** nothing. Q20 (can uniform_real return its top value) is split into F48.
- **Depends on:** F06 (run seeds settled first), F07 (same competition files).
- **Tests to add:** Golden values: exact for uniform, integer, bernoulli, discrete and shuffle; last-bit tolerance for normal, gamma and beta; draw order x then y; five deliberate PRNG bugs from S04a-008 are caught; same-seed and different-seed tests that depend on the seed.
- **Parity and website:** R and Python StreamManager gain the version accessor in the same change. Flag for the website (seeded results change once).
- **Size:** L. Risk: every seeded result changes once; do it in one change with the regeneration.

### F47. A reproducibility page for users
- **Goal:** No page tells users what "same seed, same result" covers. Afterwards one plain page says what is guaranteed, what the project did, what can still differ, and what to record, linked from the R and Python StreamManager help.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, R, Python (docs)
- **Findings fixed:** S05a-018 [P3]
- **Decided work carried out:**
  - Q4 Implies: stream_manager_design.md:14 replaces "always" with the scoped promise.
  - Q4 Implies: add the user-facing reproducibility page and link it from the R and Python StreamManager docs.
- **Needs the owner first:** nothing
- **Depends on:** F46.
- **Tests to add:** None (documents only); mkdocs and pkgdown builds link the page.
- **Parity and website:** Same text linked from both languages.
- **Size:** S. Risk: low.

### F48. Can a random number in a range equal its top value?
- **Goal:** For very narrow ranges, uniform_real can return the top of the range, which its documentation excludes. Afterwards the code or the documentation is changed, as the owner decides.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, documents
- **Findings fixed:** S02a-011 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q20 blocks all of it.
- **Depends on:** F46.
- **Tests to add:** Narrow-range draws never equal max (option a), or the documented exception (option b).
- **Parity and website:** Through the core.
- **Size:** S. Risk: low.

### F49. Weighted winsets use the weights exactly
- **Goal:** Today weighted winsets round the weights and copy voters, which can be wrong and can run for minutes, and exactly half the weight counts as winning in both directions (Q6). Afterwards winsets are built from coalitions of the real weights, the default means "more than half", and large inputs fail with a clear message.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02b-006 [P1] (with S03h-001 merged); S04b-002 [P2, decided]; S04c-010 [P2]; S04e-006 [P2, decided]; S06b-005 [P2]; S04b-001 [P3]
- **Decided work carried out:**
  - Q6 Implies: replace winset.h:474-580 with an exact coalition-based method, a size limit and no int weight arithmetic.
  - Q6 Implies: the default threshold in C++, the C API, Python and R means "more than half" (a sentinel); explicit thresholds mean "at least".
  - Q6 Implies: remove weight_scale.
  - Q6 Implies: geometry_design.md:248-252 and :500 describe the new method.
  - Q6 Implies: tests for 1/1/2.004, an equal-weight even split, 6-7 party vote shares under 1 s, and the size-limit error.
- **Needs the owner first:** nothing
- **Depends on:** F02 (weights length checks in the bindings), F37 (factory failure paths).
- **Tests to add:** The Q6 list; weighted_majority_prefers with two equal weights is false both ways by default; R and Python call every weighted function with values (S06b-005).
- **Parity and website:** New default and threshold meaning in R and Python together. Website not affected (Q6).
- **Size:** L. Risk: exact sums need rational arithmetic; cost grows as 2^n.

### F50. Winset emptiness is decided exactly
- **Goal:** Today "the winset is empty" is read from sampled polygons, so a status quo that can be beaten is reported as unbeatable (Q5). Afterwards an exact test decides it, and the documents and the app say so.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, app, documents
- **Findings fixed:** S03h-006 [P2]; S04b-004 [P2, decided]; S04e-016 [P2]; S05d-011 [P2]; S06d-006 [P2]; S07a-013 [P2]; S08-006 [P2, decided]; S02b-014 [P3]; S03a-015 [P3]; S03b-015 [P3]; S04c-016 [P3]; S05a-017 [P3]
- **Decided work carried out:**
  - Q5 Implies: add an exact core function (for example is_majority_winner_2d) with C API wrapper, R and Python bindings and tests, including the near-Plott cases and exact symmetry.
  - Q5 Implies: winset_is_empty and the "Empty iff" doc in winset.h use or point to the exact test.
  - Q5 Implies: scs_winset_is_empty reports the exact result for winset_2d handles; boolean-operation results documented as approximate.
  - Q5 Implies: core.h:165 uses the exact test.
  - Q5 Implies: geometry_design.md sections 7 and 11 and c_api_design.md:271 updated.
  - Q5 Implies (possible follow-up): check whether core_2d can test every voter ideal exactly; check the paper's assumptions first.
- **Needs the owner first:** nothing
- **Depends on:** F04 (core_2d uses the Yolk centre).
- **Tests to add:** The Q5 list; app summary line for diagonal voters; empty and near-empty winsets on the canvas in R and Python; C API export_boundary with invalid k.
- **Parity and website:** New binding in R and Python together; is_empty docs in both. Website not affected (Q5).
- **Size:** L. Risk: extensions beyond Euclidean simple majority must be labelled approximate until proved.

### F51. Equally close competitors split voters at random; a run needs a StreamManager
- **Goal:** Today a voter exactly between two competitors always goes to the first one, the Predator always picks the first of two equal targets, and a run can go ahead with no random-number source (Q7). Afterwards ties are broken at random from named streams and every run requires a StreamManager.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S04d-001 [P1]; S04d-002 [P1]; S05d-002 [P1]; S02c-008 [P2]; S02d-006 [P2]; S02d-011 [P2]; S04d-012 [P2, decided]; S04e-014 [P2]; S05a-015 [P2]; S06b-014 [P2]; S06d-016 [P2]; S02d-016 [P3]
- **Decided work carried out:**
  - Q7 Implies: election_feedback.h:84-97 breaks distance ties at random from a new named stream.
  - Q7 Implies: adaptation.h:87-105 (leader_index) breaks ties for largest at random from a named stream.
  - Q7 Implies: scs_competition_run and competition_run in R and Python require a StreamManager with an end-user error.
  - Q7 Implies: competition_design.md tie rule and stream map, and the experiment_runner.h allowlist, add the new streams.
  - Q7 Implies: REFERENCE_INDEX.md entries for the Laver-Sergenti NetLogo models, Duggan (2005) and Duggan and Jackson (2005).
  - Q7 Implies: tests for co-located stickers, a Predator tie, a tie-free run that is bit-identical, and the missing-StreamManager error.
- **Needs the owner first:** Q26 decides seat ties (F54); Q29 decides a Predator tied with itself (F54). Neither blocks this package.
- **Depends on:** F46 (draws through PRNG methods), F07 (same engine files).
- **Tests to add:** The Q7 list; a closed StreamManager raises the same error in Python as in R; existing fixtures pass a StreamManager.
- **Parity and website:** Both languages in this change. Website: its stream list must add the new streams (F61); flag for the website.
- **Size:** L. Risk: every competition fixture changes.

### F52. Competitors at the same place share one Voronoi cell
- **Goal:** Today competitors at the same point get overlapping cells, and nearly coincident ones can lose their cell (Q7). Afterwards co-located competitors get one shared cell, marked as shared and drawn once.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, JavaScript, documents
- **Findings fixed:** S02b-007 [P2]
- **Decided work carried out:**
  - Q7 Implies: voronoi_2d.h:48-63 detects co-located sites and returns one shared cell, marked in the C API output; R and Python overlays draw it once, labelled shared.
  - Q7 Implies: the Voronoi docs describe the shared cell; test for the shared cell.
- **Needs the owner first:** Q24 blocks all of it (exact coordinates or a tolerance).
- **Depends on:** F08, F51.
- **Tests to add:** Co-located sites in C++, C API, R and Python canvas tests; nearly coincident sites.
- **Parity and website:** Both languages and the shared JS.
- **Size:** M. Risk: changes the C API Voronoi output format.

### F53. Satisficing replaces hunter_sticker; Predator target becomes an option
- **Goal:** Today hunter_sticker is an unpublished strategy, a competitor that stands still loses its heading, and Hunters compare with the wrong round (Q8). Afterwards each competitor can satisfice on vote or seat share, keeps its heading and memory while paused, and the Predator target is a setting.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents, demos
- **Findings fixed:** S04d-019 [P2]; S02d-015 [P3]; S02d-017 [P3]; S05b-012 [P3]; S07b-015 [P3]; S09d-023 [P3]
- **Decided work carried out:**
  - Q8 Implies: remove kHunterSticker / "hunter_sticker" from competition_types.h, scs_api.h, strategy_registry.h, competition.R, _competition.py and rewrite its R and Python tests as seat_share tests.
  - Q8 Implies: add per-competitor comfort metric and kappa to the C++ config, the C API and both bindings.
  - Q8 Implies: motion.h does not zero the stored heading when a competitor stands still.
  - Q8 Implies: the Hunter keeps its own "support before my last move".
  - Q8 Implies: add a Predator target option at strategy_registry.h:157-162 / adaptation.h:87-105, with the default pending.
  - Q8 Implies: competition_design.md documents satisficing, the heading and memory rule, and the Predator variants with citations.
  - Q8 Implies: tests for a satisficing Hunter, seat_share with kappa = 1/S, heading preserved, wake-up comparison, both Predator targets.
- **Needs the owner first:** The Predator target default is "flag both ways" in Q8 and has no question number; until the owner chooses, keep today's behaviour (largest) as the default. Q33 (Hunter step length on a repeat) is open and not required here.
- **Depends on:** F51 (leader_index rewritten there), F07.
- **Tests to add:** The Q8 list; the C label table no longer lists hunter_sticker; demos updated.
- **Parity and website:** Both languages in this change. Website not affected today (models.py allows four strategies); exposing satisficing there would be website work.
- **Size:** L. Risk: changes the C API engine config layout.

### F54. Competition rules waiting for answers: seat ties, Predator self-tie, bounce, shared seeds, Hunter step
- **Goal:** Several competition rules depend on open questions: who wins a tied last seat, what a Predator tied with itself does, whether a bounce flips direction, and whether shared seeds across scenarios are intended. Afterwards each follows the owner's answer and its tests say so.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02d-012 [P2, question]; S02d-014 [P3, question]; S04d-026 [P3, question]
- **Decided work carried out:** none
- **Needs the owner first:** Q26 (seat ties), Q29 (Predator self-tie), Q30 (bounce direction), Q31 (shared seeds, document only), Q33 (Hunter step length). Each part waits for its own question.
- **Depends on:** F51, F53.
- **Tests to add:** The tests listed in S04d-026 rewritten to the answers.
- **Parity and website:** Both languages through the core.
- **Size:** M. Risk: low.

### F55. Competition space bounds: explicit, or relative to the data, and recorded
- **Goal:** Today the competition space is the data box plus 1.0 in absolute units, which is far too much on a small scale, and the box used is never reported (Q10). Afterwards users can give bounds, the default margin is 10% of the range, and the bounds used are stored with the results.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S04e-015 [P2]
- **Decided work carried out:**
  - Q10 Implies: SCS_CompetitionEngineConfig accepts optional per-dimension bounds.
  - Q10 Implies: scs_api.cpp bounds code replaced by one shared helper.
  - Q10 Implies: CompetitionTrace and the experiment result store the bounds, with a C API accessor.
  - Q10 Implies: R make_competition_engine_config and Python CompetitionEngineConfig gain bounds; CompetitionTrace exposes them.
  - Q10 Implies: competition_design.md and scs_api.h document bounds and the default.
  - Q10 Implies: tests for explicit bounds, scale invariance at 1e-3 and 1e3, the zero-range fallback and error, out-of-bounds rejection, and read-back.
- **Needs the owner first:** nothing
- **Depends on:** F13 (same config struct), F14.
- **Tests to add:** The Q10 list; C API competition accessors and error paths (S04e-015).
- **Parity and website:** Both languages in this change. Website: pass request.bounds (F61); flag for the website.
- **Size:** M. Risk: trajectories change for every run that touched the edge.

### F56. Thread-safety rule stated and checked
- **Goal:** The rule is: separate objects may be used in separate threads, one object never in two at once, even for reading (Q9). Afterwards the header and documents say so, an unused shared global is removed, and CI checks for data races.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents, CI
- **Findings fixed:** S02a-006 [P2]; S03h-007 [P2]
- **Decided work carried out:**
  - Q9 Implies: c_api_design.md:594-603 states the scoped rule; lines 96-110 reconciled.
  - Q9 Implies: R and Python docs for Winset, Profile, StreamManager, CompetitionTrace and CompetitionExperiment carry the one-thread-at-a-time warning.
  - Q9 Implies: add a ThreadSanitizer stress test to CI on separate objects.
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** TSan job with 8 threads on separate objects reports zero races.
- **Parity and website:** Same warning in both languages. Website: Q9 notes the thread pool; the hosting part is F76.
- **Size:** M. Risk: TSan build time in CI.

### F57. Indifference curves always come from the core; renderers-only rule file
- **Goal:** Today R and Python draw their own circles when no distance setting is given (Q13). Afterwards every curve comes from the core, and a rule file tells every session that plotting code only draws.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, documents, rules
- **Findings fixed:** S06c-003 [P2]
- **Decided work carried out:**
  - Q13 Implies: add .cursor/rules/Visualization-Renderers-Only.mdc (alwaysApply: true) and import it in socialchoicelab/CLAUDE.md.
  - Q13 Implies: plots.py and spatial_voting_canvas.R drop the local circle; remove _circle_pts and .circle_pts if unused.
  - Q13 Implies: visualization_design.md:107-108 updated.
  - Q13 Implies: test that layer_ic and layer_preferred_regions without dist_config equal an explicit Euclidean config.
- **Needs the owner first:** nothing
- **Depends on:** F41 (same plot files).
- **Tests to add:** The Q13 test; at least one coordinate check per polygon layer (S06c-003).
- **Parity and website:** Both languages in this change. Website not affected.
- **Size:** S. Risk: low (measured 5.7 vs 5.3 ms).

### F58. Animation distance statistics come from the core
- **Goal:** Today the statistics panel computes plain straight-line distances in the browser, whatever metric the run used (Q13). Afterwards R and Python put the distances, computed with the run's own setting, into the data and the browser only shows them.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S06d-004 [none, decided]
- **Decided work carried out:**
  - Q13 Implies: animate_competition_canvas adds per-frame distance stats with the trace's dist_config; competition_canvas.js stDist and the 1D path read them.
  - Q13 Implies: test that payload stats equal calculate_distance for a Manhattan and a weighted trace, in 2D and 1D.
- **Needs the owner first:** nothing
- **Depends on:** F22 (payload format).
- **Tests to add:** The Q13 test, in R and Python with identical results.
- **Parity and website:** Both languages and the shared JS. Website gets the fields through F60 and F61 (Q15 Implies).
- **Size:** M. Risk: low.

### F59. Utility-surface rings come from the core
- **Goal:** Today the browser computes the surface rings itself and the ideal-point marker sits at the grid maximum (Q13). Afterwards R and Python send ring polygons from the core and the utility at the ideal point, and the browser only draws them.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript, documents
- **Findings fixed:** S06c-007 [P2]; S07b-009 [P2] (with S07c-011 merged); S07b-010 [P2]
- **Decided work carried out:**
  - Q13 Implies: plot_utility_surface adds ring polygons from level_set_polygon_2d; utility_surface_canvas.js draws them clipped, without marching squares; check by eye.
  - Q13 Implies: ROADMAP.md:122 updated.
  - Q13 Implies: test that Manhattan rings have exactly 4 corners and equal level_set_polygon_2d.
- **Needs the owner first:** nothing
- **Depends on:** F24 (same JS file).
- **Tests to add:** The Q13 test; ideal_u equals the utility at the ideal point; R and Python validate the same arguments with the same messages.
- **Parity and website:** Both languages and the shared JS.
- **Size:** M. Risk: rings must sit on the mesh (check by eye).

### F60. Library gives front ends a service function and the scripts they need
- **Goal:** Today the website copies library code to build its animation data and names library script files itself (Q15). Afterwards the library offers one service function that returns the run and its animation data, and a public way to get the scripts in order.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** Python, JavaScript, documents, rules
- **Findings fixed:** S07d-012 [P2, decided]
- **Decided work carried out:**
  - Q15 Implies: add a competition function to service.py with tests in test_service.py and a section in application_service_layer.md; update its "out of scope" note and nontechnical_mvp_design.md:38.
  - Q15 Implies: in plots.py, separate building the competition payload from wrapping it in a page, with no behaviour change.
  - Q15 Implies: a public way for front ends to get the canvas scripts in load order.
  - Q15 Implies: add the website rule to .cursor/rules/ and mention the website in docs/README.md.
  - Q15 Implies: remove the unused branches for older payload fields in competition_canvas.js (S07d-012).
- **Needs the owner first:** nothing
- **Depends on:** F22, F57, F58 (payload complete first).
- **Tests to add:** Service function returns the same payload as animate_competition_canvas; script list loads in Node without error.
- **Parity and website:** Service layer is Python-only by decision; no R port. Flag for the website: this is what F61 calls.
- **Size:** M. Risk: low.

### F61. Website becomes a thin front end over the installed library
- **Goal:** Today the website finds the library through a search-path trick, copies its code, and its animation has not worked since March 2026 (Q15). Afterwards it installs the library as a package, calls the new service function, serves the scripts the library names, and its tests catch a broken page.
- **Kind:** website
- **Where the session runs:** socialchoicestudiowebsite
- **Layers touched:** website, documents
- **Findings fixed:** S08-008 [P2]; S08-010 [P2]; S08-014 [P2]; S08-015 [P2]; S08-016 [P2]; S08-017 [P2]; S08-018 [P2]; S08-025 [P3]; S08-026 [P3]
- **Decided work carried out:**
  - Q15 Implies: remove bootstrap.py, _load_socialchoicelab, _padded_range, _range_with_origin and _build_canvas_payload; call the new service function.
  - Q15 Implies: serve the scripts the library names (main.py:43-62, index.html:28).
  - Q15 Implies: install the library as a package; update README.md:23-40 and requirements.txt; rebuild .venv.
  - Q15 Implies: add the script-loading test; replace the search-path tests.
  - Q15 Implies: reword workspace CLAUDE.md:6 once the website installs the library.
  - Q7 Implies: simulation.py:14-18 stream list adds the new streams (or uses a library list).
  - Q10 Implies: simulation.py:135-160 passes request.bounds to the engine.
  - Q13 Implies (met by Q15): the stats fields arrive with the library payload.
- **Needs the owner first:** nothing
- **Depends on:** F60, F51, F55 (library side first).
- **Tests to add:** Script-loading test that fails on a missing script; API test with the library missing gives 503; validation and library errors logged; option lists read from the library.
- **Parity and website:** Website only; it is not an R/Python parity target.
- **Size:** M. Risk: environment rebuild (.venv points at a missing Anaconda).

### F62. C API stability promises take effect only when the project opens
- **Goal:** Documents present stability and deprecation rules as already in force, which conflicts with the no-backward-compatibility rule (Q12). Afterwards they say these rules start when the project opens, and the broken pointers in the rule file are fixed.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, rules
- **Findings fixed:** S09a-011 [P2, decided]; S03h-011 [P3]
- **Decided work carried out:**
  - Q12 Implies: c_api_design.md:629-642 and :44-49 say they take effect when the project opens.
  - Q12 Implies: MILESTONE_GATES.md:96 says the same; its heading at line 87 matches the closed status.
  - Q12 Implies: c_api_design.md:620-625 marks SOVERSION as a post-opening task.
  - Q12 Implies: before opening, write the post-opening deprecation policy, and fix the pointers at No-Backward-Compat-Until-Open.mdc:19.
- **Needs the owner first:** nothing
- **Depends on:** F43 (same c_api_design.md lines).
- **Tests to add:** None (documents only).
- **Parity and website:** None. Website not affected.
- **Size:** S. Risk: low.

### F63. One slim status file, and document names that follow the rule
- **Goal:** Status documents say saved work is unsaved and are months behind, and seven document names break the naming rule (Q16, Q17). Afterwards there is one short status snapshot, the old logs are archived, HANDOFF.md is gone, and the seven files have lower-case names with every link updated.
- **Kind:** housekeeping
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, rules, scripts
- **Findings fixed:** S09a-004 [P2]; S09a-006 [P2]; S09a-007 [P2]; S09a-010 [P2]
- **Decided work carried out:**
  - Q16 Implies: cut WHERE_WE_ARE.md to the snapshot; move lines 46-445 to docs/status/archive/ and list it there.
  - Q16 Implies: move "desktop packaging is cancelled" to ROADMAP.md, then delete .cursor/HANDOFF.md.
  - Q16 Implies: remove the HANDOFF.md pointers (socialchoicelab/CLAUDE.md:15, workspace CLAUDE.md:5, DEVELOPMENT.md:12, ROADMAP.md:170) and reword ROADMAP.md:170.
  - Q16 Implies: add a rules file with the two status rules; update Cpp-Core-And-C-API-Workflow.mdc:12 and docs/README.md:8, 17.
  - Q16 Implies: drop the per-session WHERE_WE_ARE.md step from end-of-session.sh and git_reference.md.
  - Q16 Implies: copy the missing plan file into the archive and fix the six pointers, or remove the pointers.
  - Q16 Implies: delete follow_up_queue.md:25-26.
  - Q17 Implies: rename the seven files with git mv and check with git ls-files docs.
  - Q17 Implies: correct the 100 capital-letter references in 23 files, including the code comments in eight code files (normal code checks); check whether the r/R/competition.R:142 comment needs the help pages regenerated.
  - Q17 Implies: rename WHERE_WE_ARE.md together with the Q16 trim; leave docs/status/archive/ unchanged.
- **Needs the owner first:** nothing. Whether to keep project_log.md is Q52 (F91).
- **Depends on:** F40, F41 (their Known Issues edits first).
- **Tests to add:** None (no library behaviour); mkdocs --strict and a link check pass.
- **Parity and website:** None. Website not affected. The workspace CLAUDE.md is outside both repositories.
- **Size:** M. Risk: case-only renames on a case-insensitive disk; use git mv.

### F64. Very large or very small numbers do not crash or mislead
- **Goal:** Today finite but extreme coordinates can still turn into infinity inside the geometry code and stop the program, and tiny unequal weights are treated as equal. Afterwards such inputs give a clear error or the right shape.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API
- **Findings fixed:** S02b-010 [P2]; S03a-007 [P2] (with SCP-001 merged); S03b-011 [P2]; S03b-012 [P2]; S04a-010 [P2]; S04b-008 [P2]; S04e-018 [P2]; SCP-002 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F45 (scaled distance).
- **Tests to add:** Coordinates near 1e308 with Manhattan, Chebyshev and Voronoi; weights (1e-13, 1e-12); ranges whose width overflows; grid_resolution limits; scale-invariance cases (S04a-010, S04b-008, S04e-018).
- **Parity and website:** Through the core in both languages.
- **Size:** M. Risk: low.

### F65. Uncovered-set boundary: what to return for one or two corner points
- **Goal:** The uncovered-set boundary can be a single point or a line, is called an outer bound when it is not, and has no size limit. Afterwards the result follows the owner's answer, the documentation is accurate, and large grids fail clearly.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python, documents
- **Findings fixed:** S02b-008 [P2]; S04c-008 [P2]; S04f-008 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q25 blocks the degenerate-shape part; the claim and the size limit are kept with it.
- **Depends on:** F64.
- **Tests to add:** Boundary tests that check vertices and reject a single-vertex result if Q25 says so; resolution handling.
- **Parity and website:** Both languages through the core.
- **Size:** S. Risk: low.

### F66. The majority threshold k is checked the same way everywhere
- **Goal:** Today any negative k quietly means simple majority, Python truncates k = 2.9 to 2, and pairwise_matrix_2d accepts a k it ignores. Afterwards only "simple" (or -1) and whole numbers from 1 to n are accepted, and the unused argument is removed.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R, Python
- **Findings fixed:** S05a-016 [P2]; S05c-005 [P2]; S02b-015 [P3]; S02b-020 [P3] (with S03a-012, S03b-014 merged); S04b-017 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** k = -5, 0, 2.9, "simple" and n+1 in C, R and Python; pairwise_matrix_2d without k; grid default the same in C++ and the bindings.
- **Parity and website:** Same rule and message in R and Python.
- **Size:** S. Risk: low.

### F67. Handles in R and Python: release, copying and closed objects
- **Goal:** Today copying a Python StreamManager can leave a dangling pointer, a closed object says "null pointer argument", and R handles have no release method. Afterwards objects can be released and copied safely and a closed object says it is closed.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R (code and glue), Python
- **Findings fixed:** S05a-011 [P2]; S05b-011 [P2]; S05c-011 [P2]; S05a-022 [P3]; S05b-013 [P3]; S05c-012 [P3]; S05c-014 [P3]; S05c-016 [P3]; S05d-012 [P3]; S05d-013 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** copy.copy and deepcopy; use after close; failed constructor; R release method; finalizer with NULL; load_scenario path names and NULL.
- **Parity and website:** Same behaviour and messages in R and Python.
- **Size:** M. Risk: low.

### F68. Error messages say what failed, what was entered and how to fix it
- **Goal:** Many error messages from the library say only "null pointer argument" or leave out the value entered. Afterwards they follow the project rule for end-user messages, and tests check the text.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ core, C API, R (glue)
- **Findings fixed:** S02a-016 [P3]; S03a-014 [P3]; S03b-016 [P3]; S03c-011 [P3]; S04a-017 [P3]; S05b-016 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F37.
- **Tests to add:** Message text asserted for a sample of each error class in C++, the C API and the bindings.
- **Parity and website:** R and Python pass the text through; check both show the same message.
- **Size:** M. Risk: tests that match old text.

### F69. Plot functions: small fixes and cleanup
- **Goal:** Several plot functions have small problems: black-and-white with voter colours fails, the uncovered-set layer ignores the metric, R leaves a folder next to every saved file. Afterwards these work the same in both languages and dead code is gone.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python
- **Findings fixed:** S06c-005 [P2]; S07a-010 [P2]; S07a-011 [P2]; S06c-011 [P3]; S06c-013 [P3]; S07a-016 [P3]; S07a-017 [P3]; S07b-017 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F41, F57 (same files).
- **Tests to add:** color_by_voter with theme "bw"; layer_uncovered_set with a Manhattan config; save_plot writes one file in both languages; theme colours for voters in bw.
- **Parity and website:** Both languages.
- **Size:** S. Risk: low.

### F70. Static figure design choices waiting for answers
- **Goal:** How winset holes are drawn, how axis ranges are chosen, whether layers use the figure theme, what the name argument does and which colour spellings are accepted all wait for the owner. Afterwards each follows the answer in both languages.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S07a-008 [P2, question] (with S07b-012 merged); S07a-009 [P2] (with S07c-003 merged); S07a-012 [P2]; S07a-015 [P3, question]; S07c-012 [P3]; S07c-014 [P3, question]
- **Decided work carried out:** none
- **Needs the owner first:** Q40 (holes), Q41 (axis ranges), Q42 (layer theme), Q43 (name), Q44 (UK spellings). Each part waits for its own question.
- **Depends on:** F57, F69.
- **Tests to add:** One test per answer, in R and Python.
- **Parity and website:** Both languages and the shared JS.
- **Size:** M. Risk: low.

### F71. JavaScript widgets: zoom, play, ticks and clean-up
- **Goal:** The browser widgets have small faults: Play does nothing after the end, 1D zoom never works, tick labels can repeat or print "-0", and listeners are never released. Afterwards these work and a missing field gives a message, not a blank widget.
- **Kind:** hardening
- **Where the session runs:** socialchoicelab
- **Layers touched:** JavaScript
- **Findings fixed:** S07c-004 [P2]; S07c-005 [P2]; S07c-006 [P2]; S07d-005 [P2]; S07d-006 [P2]; S07d-011 [P2]; S07c-010 [P3]; S07c-013 [P3]; S07c-016 [P3]; S07d-013 [P3]; S07d-014 [P3]; S07d-015 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F24, F59 (same files).
- **Tests to add:** Headless JS checks for each fault; missing required field shows a message.
- **Parity and website:** Shared JS; the two copies stay identical. Flag for the website (competition_canvas.js).
- **Size:** M. Risk: low.

### F72. Competition animation design choices waiting for answers
- **Goal:** Black-and-white and large fields of competitors, what the plot functions return and save, the 1D markers, and two layout checks wait for the owner. Afterwards each follows the answer.
- **Kind:** decided design change
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, Python, JavaScript
- **Findings fixed:** S06a-003 [P2, question]; S07b-006 [P2]; S07b-007 [P2]; S07b-008 [P2, question]; S07b-013 [P2, question]; S07c-009 [P2, question]; S07d-007 [P2, question]
- **Decided work carried out:** none
- **Needs the owner first:** Q45 (colours), Q46 (returns and save functions), Q47 (1D markers), Q48 (owner looks at two layouts). Each part waits for its own question.
- **Depends on:** F22.
- **Tests to add:** One test per answer, in R and Python.
- **Parity and website:** Both languages.
- **Size:** M. Risk: low.

### F73. Shiny app reports library errors and refuses empty downloads
- **Goal:** Today typing nan or 1e999 in the app gives three raw error boxes and an empty download, and one bad scenario file stops the app. Afterwards the app shows one clear message, disables the download on error and skips a bad scenario.
- **Kind:** app
- **Where the session runs:** socialchoicelab
- **Layers touched:** app
- **Findings fixed:** S08-007 [P2]; S08-011 [P2]; S08-027 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F38 (ValueError classes).
- **Tests to add:** App tests for nan, inf, 1e999, a broken scenario file and the download in an error state.
- **Parity and website:** App only.
- **Size:** S. Risk: low.

### F74. Shiny app limits before any hosting
- **Goal:** The app has no limit on typed voters: 100 voters keep the page busy for 23 seconds and block every other visitor. Afterwards limits suited to who can reach the app are in place.
- **Kind:** app
- **Where the session runs:** socialchoicelab
- **Layers touched:** app, Python (service layer)
- **Findings fixed:** S08-004 [P2]
- **Decided work carried out:** none
- **Needs the owner first:** Q49 (who can reach it) and Q50 (the numbers) block all of it.
- **Depends on:** F26.
- **Tests to add:** Requests above the limit are refused with a clear message.
- **Parity and website:** App only.
- **Size:** S. Risk: low.

### F75. Supermajority wording in the app
- **Goal:** The help text says "0.67 means a two-thirds majority", but with 3 voters it means unanimity. Afterwards the wording or the control follows the owner's choice.
- **Kind:** app
- **Where the session runs:** socialchoicelab
- **Layers touched:** app, Python (service layer)
- **Findings fixed:** S08-021 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q51 blocks all of it.
- **Depends on:** F25.
- **Tests to add:** Summary shows "k of n"; slider or named rules as chosen.
- **Parity and website:** App only.
- **Size:** S. Risk: low.

### F76. Website limits before any hosting
- **Goal:** The website accepts any request size, any name length and any number of runs at once. Afterwards limits suited to who can reach it are in place.
- **Kind:** website
- **Where the session runs:** socialchoicestudiowebsite
- **Layers touched:** website
- **Findings fixed:** S08-005 [P2]
- **Decided work carried out:**
  - Q9 note (website, not a library change): for hosted use, consider fixed-size worker processes or a job queue.
- **Needs the owner first:** Q49 and Q50 block all of it.
- **Depends on:** F61.
- **Tests to add:** Oversized body, long names and many simultaneous runs are refused.
- **Parity and website:** Website only.
- **Size:** S. Risk: low.

### F77. Competition animation tests that check values
- **Goal:** Today every animation test uses one run in which nothing moves, and 15 of 16 deliberate faults pass. Afterwards the tests use moving runs and check positions, shares, overlays and their metric.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** R tests, Python tests
- **Findings fixed:** S06d-001 [P1]; S06d-002 [P1]; S06d-003 [P1]; S06d-014 [P2]; S06d-015 [P2]; S06d-017 [P2]; S06d-020 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F22, F51 (fixtures need a StreamManager).
- **Tests to add:** Fixtures with Hunter, Aggregator and Predator, two seats and non-Euclidean metrics; value assertions that catch the 16 faults of Stage 6d; a parse and run of the JS.
- **Parity and website:** Same fixtures and assertions in R and Python.
- **Size:** M. Risk: low.

### F78. C++ geometry tests that check values (winsets, majority, hull, Copeland)
- **Goal:** Many geometry tests check only that a result is not empty, so wrong answers pass. Afterwards they check areas, vertices and values.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ tests
- **Findings fixed:** S04b-005 [P2]; S04b-006 [P2]; S04b-010 [P2]; S04b-011 [P2]; S04b-012 [P2]; S04b-013 [P2]; S04b-015 [P2]; S04b-016 [P2]; S04b-018 [P3]; S04b-019 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F49, F50 (winset behaviour settled first).
- **Tests to add:** The cases listed in each finding: union and difference results, winset area, hull vertices, 1D seat left of the median, core_2d with k, geom2d near collinearity, full Q18 rejection.
- **Parity and website:** C++ only.
- **Size:** M. Risk: low.

### F79. C++ geometry tests that check values (uncovered set, centrality, integration)
- **Goal:** The uncovered-set tests check the covering rule only where it cannot fail, and never use another metric. Afterwards they test both directions and non-default settings.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ tests
- **Findings fixed:** S04c-005 [P2]; S04c-006 [P2]; S04c-007 [P2]; S04c-011 [P2]; S04c-013 [P3]; S04c-014 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F04.
- **Tests to add:** Covering condition 2 where it holds; Manhattan and weighted DistConfig; edge cases; centrality with non-finite input; corrected names.
- **Parity and website:** C++ only.
- **Size:** S. Risk: low.

### F80. C++ aggregation and competition tests that check values
- **Goal:** Seeded competition tests do not depend on the seed, and no engine test checks a hand-computed trajectory. Afterwards they do.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ tests
- **Findings fixed:** S04d-014 [P2]; S04d-015 [P2]; S04d-016 [P2]; S04d-021 [P2]; S04d-022 [P2]; S04d-023 [P2]; S04d-024 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F07, F51.
- **Tests to add:** Seed-dependent reproducibility; a three-round hand-computed run; strategy code paths; stronger voting-rule assertions; 2D and non-Euclidean cases; one shared test helper header.
- **Parity and website:** C++ only.
- **Size:** M. Risk: low.

### F81. C API tests that check values (part 1)
- **Goal:** 14 of 17 deliberate faults in the first half of the C API tests went unnoticed. Afterwards the tests check vertices, containment, hole flags and loss families.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ tests (test_c_api.cpp)
- **Findings fixed:** S04e-007 [P2]; S04e-009 [P2]; S04e-010 [P2]; S04e-011 [P2]; S04e-012 [P2]; S04e-020 [P3]; S04e-021 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F12, F13.
- **Tests to add:** The cases in each finding.
- **Parity and website:** C++ only.
- **Size:** M. Risk: low.

### F82. C API tests that check values (part 2)
- **Goal:** In the second half every expected ranking is the identity, and centrality has no test. Afterwards rankings, not-found cases, scores and centrality are checked.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** C++ tests (test_c_api.cpp)
- **Findings fixed:** S04f-009 [P2]; S04f-010 [P2]; S04f-015 [P2]; S04f-016 [P2]; S04f-017 [P2]; S04f-018 [P2]; S04f-020 [P2]; S04f-019 [P3]; S04f-022 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F37.
- **Tests to add:** The cases in each finding, including the three centrality functions and the error-buffer contract.
- **Parity and website:** C++ only.
- **Size:** M. Risk: low.

### F83. R and Python binding tests that check values
- **Goal:** For many public functions no assertion looks at the value, and the shared fixture makes every voter tie. Afterwards tests check values, use tie-free fixtures, and cover the competition options.
- **Kind:** tests only
- **Where the session runs:** socialchoicelab
- **Layers touched:** R tests, Python tests
- **Findings fixed:** S06b-006 [P2]; S06b-009 [P2]; S06b-011 [P2]; S06b-012 [P2]; S06c-004 [P2]; S06c-006 [P2]; S06c-010 [P2]; S06b-017 [P3]; S06c-012 [P3]; S06c-014 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F19, F39.
- **Tests to add:** Value assertions for the 39 Python and 16 R targets of S06b-009; tie-free fixtures; palette values; competition options in the bindings.
- **Parity and website:** Same tests in R and Python.
- **Size:** M. Risk: low.

### F84. README and quick-start examples run as written
- **Goal:** The Python README and the API quick start contain calls that fail when run. Afterwards every example in the root and package READMEs runs, and small errors in root documents are fixed.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents
- **Findings fixed:** S09a-002 [P2]; S09a-003 [P2]; S09d-002 [P2]; S09a-012 [P3]; S09a-014 [P3]; S09a-015 [P3]; S09a-018 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. The README claims about planned features are Q54 (F91).
- **Depends on:** F19 (final signatures).
- **Tests to add:** A script that runs every README and quick-start example.
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F85. C API header and design document describe the real contract
- **Goal:** 25 of the 26 competition functions have no header comment, and the design document disagrees with the header in places. Afterwards ownership, buffer shapes and errors are documented.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, C API (comments)
- **Findings fixed:** S03h-005 [P2]; S03h-012 [P3]; S03h-013 [P3]; S03h-014 [P3]; S09c-009 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F37, F13.
- **Tests to add:** None (comments only; normal code checks).
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F86. Geometry and aggregation documents state only what is true
- **Goal:** Some documents claim things that are false, such as "the Pareto set is inside the hull" under Manhattan distance, or describe functions that do not exist. Afterwards the claims are correct or removed.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, C++ (comments)
- **Findings fixed:** S02b-012 [P2]; S02b-013 [P3]; S02b-018 [P3]; S02c-011 [P3]; S02c-012 [P3]; S09c-015 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** None (documents and comments only).
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F87. Architecture and development documents match the repository
- **Goal:** Several documents name missing files, wrong versions or archived plans, and one link points into the owner's home folder. Afterwards they match the repository.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents
- **Findings fixed:** S09a-009 [P2]; S09c-004 [P2]; S09c-005 [P2]; S09c-008 [P2] (with S09b-014 merged); S08-028 [P3]; S09a-017 [P3]; S09c-010 [P3]; S09c-011 [P3]; S09c-014 [P3]; S09c-017 [P3]; S09c-019 [P3]; S09c-020 [P3]; S09c-021 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F63 (renamed files first).
- **Tests to add:** mkdocs --strict and a link check.
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F88. Canvas overlay schema matches the code
- **Goal:** The overlay schema shows example calls to functions that do not exist and disagrees with the code on keys and the 1D format. Afterwards it matches the code.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents
- **Findings fixed:** S07d-009 [P2]; S09c-001 [P2]; S09c-013 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. Overlay names for uncovered set and core are Q61 (F91).
- **Depends on:** F40, F41.
- **Tests to add:** None (documents only).
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F89. Binding help pages and the Python API site
- **Goal:** The Python competition API has no docstrings, the API site lacks pages for many functions, and some help text says the wrong thing. Afterwards every public function has accurate help in both languages.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents, R (roxygen), Python (docstrings)
- **Findings fixed:** S09d-014 [P2]; S05a-020 [P3]; S05c-015 [P3]; S05d-014 [P3]; S05d-015 [P3]; S07b-016 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** F19.
- **Tests to add:** mkdocs --strict lists every public function.
- **Parity and website:** Help text kept in step in both languages.
- **Size:** M. Risk: low.

### F90. Demo scripts and notebook run correctly
- **Goal:** One R demo reinstalls the package when sourced, another reads a file nobody writes, and one gives voters the wrong range. Afterwards the demos run as their headers say and change nothing in the repository.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** demos, documents
- **Findings fixed:** S09d-001 [P2]; S09d-004 [P2]; S09d-005 [P2]; S09d-008 [P3]; S09d-016 [P3]; S09d-018 [P3]; S09d-021 [P3]; S09d-022 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing. Matching the R and Python demo pairs and opening windows is Q58 (F92).
- **Depends on:** F19, F53.
- **Tests to add:** Run every demo in a scratch folder; no tracked file changes.
- **Parity and website:** Demo pairs updated together.
- **Size:** S. Risk: low.

### F91. Documents waiting for answers: old plans, milestone tags, README aims, branches, overlay names
- **Goal:** Several documents describe finished work as current, name tags that were never made, or claim planned features. Afterwards each is archived, corrected or marked as planned, as the owner decides.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** documents
- **Findings fixed:** S09a-001 [P2]; S09a-005 [P2]; S09a-008 [P2]; S09c-002 [P2]; S09c-006 [P2]; S09c-007 [P2]; S09c-016 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q52 (old plans), Q53 (tags), Q54 (README aims), Q60 (branches), Q61 (overlay names). Each part waits for its own question.
- **Depends on:** F63.
- **Tests to add:** None (documents only).
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F92. Demos and the R vignette waiting for answers
- **Goal:** The R and Python demo pairs run different models, most open a browser window without asking, and the R vignette is never rebuilt. Afterwards they follow the owner's choices.
- **Kind:** documents
- **Where the session runs:** socialchoicelab
- **Layers touched:** demos, documents, R
- **Findings fixed:** S09d-007 [P2]; S09d-013 [P2]; S09d-017 [P3]; S09d-019 [P3]; S09d-020 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q58 (demos), Q59 (vignette). Each part waits for its own question.
- **Depends on:** F90.
- **Tests to add:** Vignette builds with the package if Q59 (a).
- **Parity and website:** Demo pairs in both languages.
- **Size:** S. Risk: low.

### F93. Commit and push checks behave as documented
- **Goal:** The format check blocks commits for unrelated edits, a hook logs every prompt to a file, a script exports an unused token, and tool versions float. Afterwards each script does what its documentation says.
- **Kind:** housekeeping
- **Where the session runs:** socialchoicelab
- **Layers touched:** scripts, CI
- **Findings fixed:** S09b-004 [P2]; S09b-010 [P3]; S09b-011 [P3]; S09b-018 [P3]; S09b-019 [P3]; S09b-020 [P3]; S09b-021 [P3]; S09b-022 [P3]; S09b-023 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** None (no library behaviour); run each script once in a scratch clone.
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F94. Packaging and ignore files
- **Goal:** R does not declare base packages it uses, install rules omit the C API library, MANIFEST.in has no effect, and an ignore rule hides a tracked file. Afterwards packaging and ignore files are correct.
- **Kind:** housekeeping
- **Where the session runs:** socialchoicelab
- **Layers touched:** scripts, R, Python (packaging)
- **Findings fixed:** S09b-006 [P2]; S05b-017 [P3]; S09b-009 [P3]; S09b-012 [P3]; S09b-013 [P3]; S09b-015 [P3]; S09b-016 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** R CMD check without the DESCRIPTION warnings; cmake --install installs libscs_api and scs_api.h.
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F95. R help pages are regenerated and checked
- **Goal:** The saved R help pages disagree with their source, one is hand-written, NAMESPACE was edited by hand, and nothing checks them. Afterwards roxygen regenerates them and CI fails when they differ.
- **Kind:** housekeeping
- **Where the session runs:** socialchoicelab
- **Layers touched:** R, CI
- **Findings fixed:** S09b-007 [P2]; S09d-009 [P2]; S09d-010 [P2]; S09d-011 [P2]; S05a-021 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** nothing
- **Depends on:** none
- **Tests to add:** CI runs roxygenise and fails on a diff.
- **Parity and website:** None.
- **Size:** S. Risk: low.

### F96. Generated sites and stricter checks waiting for answers
- **Goal:** The pre-push hook deletes unsaved files in the generated site folders, the saved R site is out of date, the checks say "passed" after skipping steps, and no check uses warnings or the memory checker. Afterwards each follows the owner's choice.
- **Kind:** housekeeping
- **Where the session runs:** socialchoicelab
- **Layers touched:** scripts, CI, documents
- **Findings fixed:** S04e-017 [P2, question]; S09b-001 [P2]; S09b-002 [P2, question]; S09b-005 [P2, question]; S09d-012 [P2]; S09b-017 [P3]
- **Decided work carried out:** none
- **Needs the owner first:** Q55 (generated sites), Q56 (skipped checks), Q57 (stricter checks). Each part waits for its own question.
- **Depends on:** F39.
- **Tests to add:** CI job per answer.
- **Parity and website:** None.
- **Size:** M. Risk: CI time.

## Questions the owner needs to answer

Every unanswered question that blocks a package, ordered by the number of P0 and P1 findings it frees, then by all findings it frees. "Findings it frees" counts ledger rows whose `blocked_by` names the question.

| Question | What it decides | Packages waiting | Findings it frees (of them P0 or P1) |
|---|---|---|---|
| Q62 | Default loss in R and Python: linear, quadratic or none; default threshold 0, 1 or none. | F28 | 5 (4) |
| Q37 | Names containing HTML: escape them, or reject them? | F34 | 4 (2) |
| Q32 | Share-delta step: own change in vote share, or gap to the leader? | F31, F54 | 3 (2) |
| Q22 | Yolk with an even number of voters or a supermajority: touch both band edges (Koehler) or one; and the source for the k-majority Yolk. | F42 | 2 (2) |
| Q38 | An n by 2 matrix of points: accept by rows in both languages, or reject in both? | F35 | 2 (2) |
| Q27 | Which definition of "beats" and which score should both Copeland functions use? | F29, F54 | 4 (1) |
| Q34 | Last animation frame: hold one more election, show positions only, or drop it? | F32 | 2 (1) |
| Q35 | Winset "Area" with several seat holders: union, one per holder, or a labelled sum? | F33 | 1 (1) |
| Q36 | Legend "Seats: N": number of seats, number of seat holders, or both? | F33 | 1 (1) |
| Q39 | Should Python layer functions return a copy, as R does? | F36 | 1 (1) |
| Q25 | Is an uncovered-set boundary of one or two points acceptable, flagged, or an error? | F65 | 3 (0) |
| Q28 | is_majority_consistent: rename it, or change the code to match the name? | F30, F54 | 3 (0) |
| Q41 | Axis ranges: always include the origin? Use explicit limits exactly or keep a square plot? | F70 | 3 (0) |
| Q55 | The two generated websites in the repository: stop saving, rebuild at release, or keep? | F96 | 3 (0) |
| Q59 | R vignette: move to vignettes/ so R builds it, or drop it? | F92 | 3 (0) |
| Q23 | May the project rely on "the Yolk centre is in the uncovered set", and on what source? | F42 | 2 (0) |
| Q26 | Who wins a tied last seat: random final step, random for any tie, or keep the fixed order? | F54 | 2 (0) |
| Q29 | A Predator tied for largest: stand still (L&S) or pick at random including itself? | F54 | 2 (0) |
| Q40 | Winset holes: cut them out (changes the data sent), or paint with the background colour? | F70 | 2 (0) |
| Q45 | Animation colours: support black-and-white? What happens with 9 or more competitors? | F72 | 2 (0) |
| Q46 | Which R/Python differences in returns, save functions and default sizes are intended? | F72 | 2 (0) |
| Q48 | Look at two layouts in a real browser: is a control row cut off or overlapping? | F72 | 2 (0) |
| Q49 | Who can reach the Shiny app and the website: owner only, public, or invited people? | F74, F76 | 2 (0) |
| Q50 | The limits for a hosted page (voters, request size, runs at once, time limit). | F74, F76 | 2 (0) |
| Q52 | Old status and plan documents: archive, update, or delete project_log.md? | F91 | 2 (0) |
| Q53 | Milestone tag names that were never made: drop, create, or keep as history? | F91 | 2 (0) |
| Q57 | Stricter automatic checks: warnings build and memory checker, warnings only, or none? | F96 | 2 (0) |
| Q58 | Demo pairs: must match, are separate examples, or cut down; and whether to open windows. | F92 | 2 (0) |
| Q20 | Can uniform_real return the top of its range: clamp, or document? | F48 | 1 (0) |
| Q24 | When do two competitors count as being at the same place for the shared Voronoi cell: exactly, or within a tolerance? | F52 | 1 (0) |
| Q30 | Should a competitor's direction flip when it bounces off the wall? | F54 | 1 (0) |
| Q42 | Should a layer use the figure's theme by default? | F70 | 1 (0) |
| Q43 | The layer "name" argument: set the legend text, or remove it? | F70 | 1 (0) |
| Q44 | UK spellings (line_colour): add to Python, or remove from R? | F70 | 1 (0) |
| Q47 | 1D centroid and median markers: from the core, or allowed in the bindings? | F72 | 1 (0) |
| Q51 | What a supermajority fraction means in the app, and how the user sets it. | F75 | 1 (0) |
| Q54 | Main README: only what exists, or aims marked available or planned? | F91 | 1 (0) |
| Q56 | When a check cannot run: fail, pass with a list of skipped steps, or keep? | F96 | 1 (0) |
| Q60 | Side branches for unfinished work: describe today's practice, none, or always? | F91 | 1 (0) |
| Q61 | Overlay names uncovered_set and core: remove from the document, mark planned, or build? | F91 | 1 (0) |
| Q31 | Is it intended that sweep scenarios with the same seed share random numbers? (document) | F54 | 0 (0) |
| Q33 | Should a Hunter that gained votes reuse its last step length? | F54 | 0 (0) |

**Answer these five first:**
1. **Q62, the default loss function.** It frees the most findings (5, 4 of them P1): today the same call without a loss setting gives -2 in R and -4 in Python. The answer is a choice between two defaults, and the fix (F28) is small.
2. **Q38, a matrix of points.** An n by 2 matrix is how R users naturally pass points, and R reads it column by column in 10 of 12 point-taking functions, giving wrong voters with no error (S06b-003). Please say whether the answer covers every function that takes points, not only the plot functions the question names.
3. **Q37, names that contain HTML.** Today a name or title can add a working script to a page saved by Python. Both options close that hole; the fix (F34) is small.
4. **Q34, the last animation frame.** Every animation's last frame shows vote shares that belong to the previous positions, and the website shows the same numbers. The question ranks below Q32 by count, but Q32 affects only one optional step rule, while Q34 affects every run.
5. **Q22, the Yolk with an even number of voters or a supermajority.** With Q23, it is the last owner decision before the Yolk can be offered in R and Python (Q14). It is needed only after F04 has replaced the solver, so it can be answered while F04 is under way.

Q19 (threshold indifference curve inside the zone) and Q21 (sources for the Gaussian and threshold formulas) are open, but no finding depends on them, so no package waits for them.

## Decided work and where it is carried out

Each item of each answered question's "Implies" list, in a few words, and the package that carries it out. Every item is placed; none is left over.

| Question | Implies item (in a few words) | Package |
|---|---|---|
| Q1 | delete heart.h, test_heart.cpp and the Heart tests in test_geometry_integration.cpp:367-400. | F40 |
| Q1 | remove scs_heart_2d, scs_heart_boundary_size_2d, scs_heart_boundary_2d and their tests in test_c_api.cpp. | F40 |
| Q1 | remove or mark withdrawn the Heart sections of geometry_design.md, c_api_design.md, Design_Document.md, canvas_overlay_schema.md, the MVP and service-layer docs, service.py:19 and the WHERE_WE_ARE.md Known Issues entry. | F40 |
| Q2 | distance_functions.h drops k_minkowski_chebyshev_cutoff and uses scaled Minkowski. | F45 |
| Q2 | winset.h:163-169 drops the p >= 100 square branch. | F45 |
| Q2 | level_set.h:335-337 superellipse sampling checked for underflow at very large p. | F45 |
| Q2 | rewrite test_distance_functions.cpp:275-300 and test_distance_speed.cpp:47-80, 162-181; add tests at p = 50, 99, 100, 1000 with differences of about 1e4 and 1e-4. | F45 |
| Q3 | plurality.h:70, borda.h:79, 97, antiplurality.h:80, scoring_rule.h:109, social_ranking.h:41, 92 default to kSmallestIndex, with @param comments. | F44 |
| Q3 | aggregation_design.md section 3 states the default and when to use kRandom. | F44 |
| Q3 | R (voting_rules.R, social.R) and Python (_voting_rules.py, _social.py) docs add the bias warning. | F44 |
| Q4 | prng.h:68-259 uses project-owned, cited algorithms. | F46 |
| Q4 | tie_break.h:66, borda.h:126, social_ranking.h:69, profile_generators.h:65-151, step_policy.h:44-59 and initialization.h:55-67 draw only through PRNG methods. | F46 |
| Q4 | add an RNG algorithm-version constant, exposed through the C API and recorded in experiment results. | F46 |
| Q4 | add a cross-platform golden-value test in CI (macOS and Ubuntu). | F46 |
| Q4 | regenerate seeded expected values in existing tests once. | F46 |
| Q4 | compile libscs_api with -ffp-contract=off; disable Eigen vectorisation or list the ARM FMA difference; add the symmetric-tie regression test. | F46 |
| Q4 | stream_manager_design.md:14 replaces "always" with the scoped promise. | F47 |
| Q4 | add the user-facing reproducibility page and link it from the R and Python StreamManager docs. | F47 |
| Q5 | add an exact core function (for example is_majority_winner_2d) with C API wrapper, R and Python bindings and tests, including the near-Plott cases and exact symmetry. | F50 |
| Q5 | winset_is_empty and the "Empty iff" doc in winset.h use or point to the exact test. | F50 |
| Q5 | scs_winset_is_empty reports the exact result for winset_2d handles; boolean-operation results documented as approximate. | F50 |
| Q5 | core.h:165 uses the exact test. | F50 |
| Q5 | geometry_design.md sections 7 and 11 and c_api_design.md:271 updated. | F50 |
| Q5 | check whether core_2d can test every voter ideal exactly; check the paper's assumptions first. | F50 |
| Q6 | replace winset.h:474-580 with an exact coalition-based method, a size limit and no int weight arithmetic. | F49 |
| Q6 | the default threshold in C++, the C API, Python and R means "more than half" (a sentinel); explicit thresholds mean "at least". | F49 |
| Q6 | remove weight_scale. | F49 |
| Q6 | geometry_design.md:248-252 and :500 describe the new method. | F49 |
| Q6 | tests for 1/1/2.004, an equal-weight even split, 6-7 party vote shares under 1 s, and the size-limit error. | F49 |
| Q7 | election_feedback.h:84-97 breaks distance ties at random from a new named stream. | F51 |
| Q7 | adaptation.h:87-105 (leader_index) breaks ties for largest at random from a named stream. | F51 |
| Q7 | scs_competition_run and competition_run in R and Python require a StreamManager with an end-user error. | F51 |
| Q7 | competition_design.md tie rule and stream map, and the experiment_runner.h allowlist, add the new streams. | F51 |
| Q7 | REFERENCE_INDEX.md entries for the Laver-Sergenti NetLogo models, Duggan (2005) and Duggan and Jackson (2005). | F51 |
| Q7 | tests for co-located stickers, a Predator tie, a tie-free run that is bit-identical, and the missing-StreamManager error. | F51 |
| Q7 | voronoi_2d.h:48-63 detects co-located sites and returns one shared cell, marked in the C API output; R and Python overlays draw it once, labelled shared. | F52 |
| Q7 | the Voronoi docs describe the shared cell; test for the shared cell. | F52 |
| Q7 | simulation.py:14-18 stream list adds the new streams (or uses a library list). | F61 |
| Q8 | remove kHunterSticker / "hunter_sticker" from competition_types.h, scs_api.h, strategy_registry.h, competition.R, _competition.py and rewrite its R and Python tests as seat_share tests. | F53 |
| Q8 | add per-competitor comfort metric and kappa to the C++ config, the C API and both bindings. | F53 |
| Q8 | motion.h does not zero the stored heading when a competitor stands still. | F53 |
| Q8 | the Hunter keeps its own "support before my last move". | F53 |
| Q8 | add a Predator target option at strategy_registry.h:157-162 / adaptation.h:87-105, with the default pending. | F53 |
| Q8 | competition_design.md documents satisficing, the heading and memory rule, and the Predator variants with citations. | F53 |
| Q8 | tests for a satisficing Hunter, seat_share with kappa = 1/S, heading preserved, wake-up comparison, both Predator targets. | F53 |
| Q9 | c_api_design.md:594-603 states the scoped rule; lines 96-110 reconciled. | F56 |
| Q9 | R and Python docs for Winset, Profile, StreamManager, CompetitionTrace and CompetitionExperiment carry the one-thread-at-a-time warning. | F56 |
| Q9 | add a ThreadSanitizer stress test to CI on separate objects. | F56 |
| Q9 | for hosted use, consider fixed-size worker processes or a job queue. | F76 |
| Q10 | SCS_CompetitionEngineConfig accepts optional per-dimension bounds. | F55 |
| Q10 | scs_api.cpp bounds code replaced by one shared helper. | F55 |
| Q10 | CompetitionTrace and the experiment result store the bounds, with a C API accessor. | F55 |
| Q10 | R make_competition_engine_config and Python CompetitionEngineConfig gain bounds; CompetitionTrace exposes them. | F55 |
| Q10 | competition_design.md and scs_api.h document bounds and the default. | F55 |
| Q10 | tests for explicit bounds, scale invariance at 1e-3 and 1e3, the zero-range fallback and error, out-of-bounds rejection, and read-back. | F55 |
| Q10 | simulation.py:135-160 passes request.bounds to the engine. | F61 |
| Q11 | CMakeLists.txt:2 and scs_api.h:29-31 say 0.3.0. | F43 |
| Q11 | check-all.sh compares all five copies and fails on a mismatch. | F43 |
| Q11 | R and Python add the load-time version check, with a test for the mismatch error. | F43 |
| Q11 | c_api_design.md:37-42 says the C API version is the project version; reconcile lines 44-49 and 620-625 with Q11 and Q12. | F43 |
| Q12 | c_api_design.md:629-642 and :44-49 say they take effect when the project opens. | F62 |
| Q12 | MILESTONE_GATES.md:96 says the same; its heading at line 87 matches the closed status. | F62 |
| Q12 | c_api_design.md:620-625 marks SOVERSION as a post-opening task. | F62 |
| Q12 | before opening, write the post-opening deprecation policy, and fix the pointers at No-Backward-Compat-Until-Open.mdc:19. | F62 |
| Q13 | add .cursor/rules/Visualization-Renderers-Only.mdc (alwaysApply: true) and import it in socialchoicelab/CLAUDE.md. | F57 |
| Q13 | plots.py and spatial_voting_canvas.R drop the local circle; remove _circle_pts and .circle_pts if unused. | F57 |
| Q13 | visualization_design.md:107-108 updated. | F57 |
| Q13 | test that layer_ic and layer_preferred_regions without dist_config equal an explicit Euclidean config. | F57 |
| Q13 | animate_competition_canvas adds per-frame distance stats with the trace's dist_config; competition_canvas.js stDist and the 1D path read them. | F58 |
| Q13 | test that payload stats equal calculate_distance for a Manhattan and a weighted trace, in 2D and 1D. | F58 |
| Q13 | plot_utility_surface adds ring polygons from level_set_polygon_2d; utility_surface_canvas.js draws them clipped, without marching squares; check by eye. | F59 |
| Q13 | ROADMAP.md:122 updated. | F59 |
| Q13 | test that Manhattan rings have exactly 4 corners and equal level_set_polygon_2d. | F59 |
| Q13 | the stats fields arrive with the library payload. | F61 |
| Q14 | recheck core_2d, which uses the Yolk centre as its first candidate, when the solver is replaced. | F04 |
| Q14 | remove layer_yolk from plots.py and spatial_voting_canvas.R, NAMESPACE, layer_yolk.Rd, _pkgdown.yml, docs/python/api/plots.md and the link at spatial_voting_canvas.R:97. | F41 |
| Q14 | remove the Yolk drawing, hover, legend and toggle code from both copies of spatial_voting_canvas.js, keeping them identical. | F41 |
| Q14 | remove the "yolk" theme entries in palette.py, plots.py, palette.R and spatial_voting_canvas.R. | F41 |
| Q14 | remove the unused SCS_Yolk2d struct from the Python cdef. | F41 |
| Q14 | remove or rewrite the Yolk tests in test_plots.py, test_palette.py, test_plots.R and test_palette.R; keep test_service.py:102-107. | F41 |
| Q14 | remove the Yolk cell and the second layer_yolk call from the notebook. | F41 |
| Q14 | drop the yolk and the heart from README.md:16. | F41 |
| Q14 | update visualization_design.md:21, 54, 147 and the Yolk entries of canvas_overlay_schema.md; add a CHANGELOG entry. | F41 |
| Q14 | when yolk_2d is bound, add R and Python tests with identical results, the known-answer cases and the non-Euclidean error. | F42 |
| Q15 | add a competition function to service.py with tests in test_service.py and a section in application_service_layer.md; update its "out of scope" note and nontechnical_mvp_design.md:38. | F60 |
| Q15 | in plots.py, separate building the competition payload from wrapping it in a page, with no behaviour change. | F60 |
| Q15 | a public way for front ends to get the canvas scripts in load order. | F60 |
| Q15 | add the website rule to .cursor/rules/ and mention the website in docs/README.md. | F60 |
| Q15 | remove the unused branches for older payload fields in competition_canvas.js (S07d-012). | F60 |
| Q15 | remove bootstrap.py, _load_socialchoicelab, _padded_range, _range_with_origin and _build_canvas_payload; call the new service function. | F61 |
| Q15 | serve the scripts the library names (main.py:43-62, index.html:28). | F61 |
| Q15 | install the library as a package; update README.md:23-40 and requirements.txt; rebuild .venv. | F61 |
| Q15 | add the script-loading test; replace the search-path tests. | F61 |
| Q15 | reword workspace CLAUDE.md:6 once the website installs the library. | F61 |
| Q16 | cut WHERE_WE_ARE.md to the snapshot; move lines 46-445 to docs/status/archive/ and list it there. | F63 |
| Q16 | move "desktop packaging is cancelled" to ROADMAP.md, then delete .cursor/HANDOFF.md. | F63 |
| Q16 | remove the HANDOFF.md pointers (socialchoicelab/CLAUDE.md:15, workspace CLAUDE.md:5, DEVELOPMENT.md:12, ROADMAP.md:170) and reword ROADMAP.md:170. | F63 |
| Q16 | add a rules file with the two status rules; update Cpp-Core-And-C-API-Workflow.mdc:12 and docs/README.md:8, 17. | F63 |
| Q16 | drop the per-session WHERE_WE_ARE.md step from end-of-session.sh and git_reference.md. | F63 |
| Q16 | copy the missing plan file into the archive and fix the six pointers, or remove the pointers. | F63 |
| Q16 | delete follow_up_queue.md:25-26. | F63 |
| Q17 | rename the seven files with git mv and check with git ls-files docs. | F63 |
| Q17 | correct the 100 capital-letter references in 23 files, including the code comments in eight code files (normal code checks); check whether the r/R/competition.R:142 comment needs the help pages regenerated. | F63 |
| Q17 | rename WHERE_WE_ARE.md together with the Q16 trim; leave docs/status/archive/ unchanged. | F63 |
| Q18 | No "Implies" list: zero, negative and non-finite weights are rejected in 2D geometry (done in PR #1, 01f5aba). The partial tests are S04b-016 (F78) and S04f-016 (F82). | F78, F82 |

Items in the answers that are not work for this plan: "Website: not affected" lines (Q1, Q2, Q3, Q5, Q6, Q8, Q11, Q12, Q14, Q16, Q17); Q7's "out of scope" note (profile ties by index stay; S02c-008 documents the consequence, F51); Q8's note that exposing satisficing on the website would be website work; Q17's "the rule file needs no change".

## Not in the plan

- **Findings with status `question`** (16 rows) are all placed in a waiting package, because each will need a change of code or text once answered. None is left without a package.
- **Heart code (Q1) and `layer_yolk` (Q14)** are not fixed: they are removed. Their 11 rows are `wontfix` and sit in F40 and F41, which carry out the removal.
- **Binding the Yolk in R and Python** waits for the conditions in Q14 (new solver, Q22 and Q23 answered, tests that fail today pass); it is F42.
- **A correct Schofield Heart** is a separate future task (Q1). No package writes it.
- **The post-opening deprecation policy** (Q12) is listed in F62 but is needed only before the project opens.
- **The Q5 follow-up** (testing every voter ideal exactly in `core_2d`) is listed in F50 as a check of the paper's assumptions, not as a promised change.
- **Hosting the website** with worker processes or a job queue (Q9 note) is listed in F76 and depends on Q49.
- **Q19, Q21, Q31 and Q33** block no finding; Q31 and Q33 are named in F54 because their answers belong with the competition rules there.

## Risks and limits of this synthesis

**What I could not read or settle.**
- I read the Summary and Contracts sections of every report and the full text of every finding I merged or whose place was not clear from its title (about 50). For the other findings I relied on the title, place, decision and Stage 10 columns of the inventory.
- I ran no code. Every severity and verdict comes from the reports and Stage 10.

**Merges I was unsure of.**
- S05b-007 into S05a-007: the C glue line is the direct cause of the negative `uniform_choice`, but S05a-007 names that line too and also covers `uniform_int` and `skip`, so I made the wider finding the primary.
- S07b-012 into S07a-008: the same axis formula, but S07b-012 adds that competition axes ignore the engine's bounds (Q10). The note says so.
- SCP-001 into S03a-007: S03a-007 is the same overflow shown wider, so the later report is the primary.
- S03a-012 and S03b-014 into S02b-020: S02b-020 is a composite of three small items; only its first bullet (any negative k means simple majority) is the merged defect.
- **Repeats I kept apart:** S07a-005 and S07b-011 (both reach `plots.py:91-99`, `_padded_range`, but from different plot functions); S06d-009 and S07b-011 (overlapping odd-length voter cases); S05c-012 and S05d-013 (the same `__del__` fault in different classes); S03a-010 and S03c-010 (the same pattern at different sites); S07b-014 (a cause statement for four findings in F22); and S05b-017 with S07b-017, which both name the one `.Call` without `PACKAGE` at `competition_canvas.R:306`. That line sits in F94 and F69; whichever runs first should fix it.

**Things in earlier stages that looked wrong to me (listed, not investigated).**
- Stage 10 marked S04d-007 as decided work (Q4 golden values) but gave the same verdict as "confirmed" to S04f-007, S04b-002, S04b-004, S04a-001 and S04a-006, which are just as plainly on an "Implies" list. I marked all of these `decided`, keeping Stage 10's severity.
- S05a-004 says "Python checks each of these" lengths, but S05c-001 and S05d-001 show that Python does not check the weights length.
- Stage 10 kept S09d-002 at P1 while rating S09a-002 and S09a-003, the same kind of finding, at P2 (see Counts).
- Q38 is written for plot functions only, while S06b-003 shows the same column-by-column reading in 10 of 12 non-plot functions.

**Decisions that no question covers (questions to raise).**
- **The Predator target default.** Q8 says the default is "not decided: flag both ways" and gives it no question number. F53 keeps today's behaviour (largest) as the default until the owner chooses.
- **The Aggregator's step (S02d-007, in F07).** The fix would make the Aggregator jump to its supporters' centre, as Laver and Sergenti do, instead of taking fixed steps. Under the "reference, not target" principle this is a design choice; please confirm before F07 changes it.
- **Q38's scope:** whether the answer applies to every function that takes points.
- **The workspace `CLAUDE.md`** is changed by F61 (line 6) and F63 (line 5). It is outside both repositories, so those edits are not part of either repository's saved history.
