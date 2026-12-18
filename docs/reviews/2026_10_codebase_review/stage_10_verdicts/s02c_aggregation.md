# Stage 10 check of stage_02c_aggregation.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 4

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S02c-001 | P1 | CONFIRMED | P1 | Double remainders break exact ties: {0,7,35},9 gives (0,2,7), exact rule gives (0,1,8); 10,731 mismatches, all exact ties. |
| S02c-002 | P1 | CONFIRMED | P1 | pairwise_ranking counts wins only with margin > 0; it ranks differently from copeland_scores in 874 of 2000 even-voter grid cases. Q27 open. |
| S02c-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | The function is the Condorcet winner test, and every layer documents that; the defect is the name and the "stronger" wording. Q28 open. |
| S02c-004 | P1 | CONFIRMED | P1 | Out-of-range index returns true in C++ and Python (3, 5, 99, -1 all True); R stops with a range error. |

### S02c-001 [P1] Hare largest remainder: floating-point remainders decide exact ties against the documented tie order
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/aggregation/seat_allocation.h:97-115 (unchanged since the report). Reached from competition/election_feedback.h:147.
- **How I tried to refute it:**
  - Reachable: the function is public and is the `kHareLargestRemainder` seat path in competition runs, where vote totals are voter counts, so equal exact remainders occur on ordinary input.
  - Really wrong: I wrote an exact integer version (remainder = v*S mod V) with the same comparator order (remainder, then votes, then index) and compared. For {0,7,35}, 9 seats the code computes remainders 0.5 and 0.49999999999999911, so the 7-vote party gets the seat; the exact rule gives it to the 35-vote party.
  - Measured what it says: every one of the 10,731 mismatches in the exhaustive grid is an exact nonzero-remainder tie; no mismatch happens without a tie, so it is not a general rounding problem.
  - Allowed: Q26 (who wins a tied last seat) is open, but every Q26 option keeps "larger remainder first" and treats equal remainders as a tie; none lets rounding noise decide. So the defect stands whatever Q26 decides.
- **Independent check:** work/s02c_aggregation/check.cpp, `$CXX_HELPER --nomain check.cpp check && ./check`, output in check.out:
  `votes(0,7,35) S=9 code=(0,2,7) exact=(0,1,8) DIFFER`;
  `votes(8980,57298,84238) S=160 code=(10,61,89) exact=(9,61,90) DIFFER`;
  `votes(7,35) S=9 code=(2,7) exact=(1,8) DIFFER` (my own near case);
  `exhaustive: total=2723772 differ=10731 nonzero-rem-tie cases=216498 differ-without-tie=0`.
- **Differences from the report:** the report gives 2,723,760 allocations in the grid; 61^3 x 12 = 2,723,772. The 12 difference is likely the all-zero vote cases; the mismatch and tie counts match exactly.
- **Duplicates and related:** S04d-004 (the tests cannot see this; effect). Q26 is related but open. S02c-001 states the cause.
- **Note for the fix plan:** compute seats and remainders in int64 (v*S / V and v*S % V) and add a tie test such as {0,7,35}, 9.

### S02c-002 [P1] `pairwise_ranking` is documented as Copeland but computes a different score than the library's Copeland
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/aggregation/social_ranking.h:12-13 (the "delegates to copeland_scores()" claim), 77-102 (the score). geometry/copeland.h:59-93 is the other Copeland.
- **How I tried to refute it:**
  - Allowed: a wins-only score is a recognised Copeland variant in some literature, and the header doc at lines 80-81 does say "number of j where pairwise(i, j) > 0". But line 13 says it delegates to `copeland_scores()`, which it does not, and the R and Python docs say only "Copeland score", which the library itself defines as wins minus losses under k-majority. So two functions called Copeland in one library disagree.
  - Really different: on odd voter counts in general position the two agree (0 of 2000 random cases differ), so the difference needs pairwise ties or indifferent voters. With 8 voters on an integer grid (even counts, equal distances, ordinary for teaching examples) the full ranking differs in 874 of 2000 cases and the top alternative in 225.
  - End to end: Python gives the same result as C++ on the report's spatial case (ranking [1 0 4 2 3], Copeland scores [3 3 -2 -4 0]).
  - Q27 (which "beats" and which score) is open, so the right fix is undecided; the inconsistency and the false "delegates" claim are defects whichever way Q27 is answered.
- **Independent check:** check.cpp (section S02c-002) and check.py. Lines that decide it:
  `pairwise_ranking=(1,0,4,2,3)  copeland_scores=(3,3,-2,-4,0)  rank(copeland)=(0,1,4,2,3)`;
  `random integer grid, 8 voters 5 alts, 2000 trials: ranking differs 874, top differs 225, first at trial 2`;
  `continuous points, 9 voters (no ties possible): ranking differs 0 of 2000`.
- **Differences from the report:** in the spatial case alternatives 0 and 1 tie on Copeland score 3, so "Copeland puts alternative 0 first" holds only through the lowest-index tie-break; the real difference is that `pairwise_ranking` puts 1 strictly ahead (4 wins against 3). Also the R doc (social.R:47) says the matrix holds 1/0/-1, but `pairwise_matrix_2d` returns margins; that is a separate small doc error.
- **Duplicates and related:** S04d-005 (test gap; effect). S05a-003 and S05d-009 are about the same R and Python function but have different causes. S02c-002 states the cause.
- **Note for the fix plan:** wait for Q27, then make both functions use one definition, or rename `pairwise_ranking`; remove the "delegates" line either way.

### S02c-003 [P1] `is_majority_consistent` uses a non-standard definition and states the logical relation backwards
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** include/socialchoicelab/aggregation/condorcet_consistency.h:122-142; include/scs_api.h:1816-1828; python/src/socialchoicelab/_social.py:241-247; r/R/social.R:183-198.
- **How I tried to refute it:**
  - Reproduced: on 2x B>A>C, 2x C>A>B, 1x A>B>C the function returns true for A (the Condorcet winner), while plurality, a rule that meets the majority criterion, picks {B, C} (scores 1, 2, 2). So the C API name `scs_is_selected_by_majority_consistent_rules` makes a false claim on this profile.
  - Allowed: every layer documents the actual behaviour plainly. The C++ doc, the C API doc ("i.e. it IS the Condorcet winner"), the Python docstring and the R Rd all say it returns true only for the Condorcet winner. A user who reads any of them gets the right meaning. No number differs from the documented contract.
  - "Backwards": the sentence "stronger condition than Condorcet consistency" is true of the two predicates as the code defines them (being the Condorcet winner implies being Condorcet consistent). It is backwards only for the literature's majority criterion, which is the point of the naming complaint.
  - Severity: what is wrong is a misleading name plus one sentence, with consistent docs. The rubric puts misleading names at P3 and design problems that will cause bugs at P2; I rate it P2 because the C API name states a false property. Q28 (rename or redefine) is open, so the fix direction is undecided.
- **Independent check:** check.cpp (section S02c-003): `CW=0  is_majority_consistent(A)=1`, `plurality scores=(1,2,2)  plurality winners=(1,2)`. check.py: `CW: 0 is_majority_consistent(0): True`.
- **Differences from the report:** the report says the doc "states the logical relation backwards"; that holds only against the literature's definition, not against the function's own documented definition.
- **Duplicates and related:** S04d-003 (tests encode the current meaning; effect). Q28 open. S02c-003 states the cause.
- **Note for the fix plan:** wait for Q28; if renaming, also rename the C API symbol and the R and Python functions.

### S02c-004 [P1] Condorcet and majority predicates accept out-of-range indices and return `true`; Python passes them through, R rejects them
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** condorcet_consistency.h:39-50 (`pairwise_count` leaves pos_a = -1), 115-120, 135-142. The C API (scs_api.cpp:3978-4020) passes the index straight through. Python _social.py:213-268 has no range check; R social.R:172-178 and 198-204 checks.
- **How I tried to refute it:**
  - Reachable: no check in C++, the C API or Python stops the index; I called the Python functions directly.
  - Logic: with a missing index, pos_a stays -1, so `pos_a < pos_b` holds for every voter and the count is n; so "beats every b" is true.
  - Results: `is_majority_consistent` returns true for -1, 3, 99 and -1000 in C++, and for 3, 5, 99, -1 in Python. `is_condorcet_consistent` returns true for those indices on a cycle, and false (not an error) when a Condorcet winner exists. In-range controls behave correctly (alternative 1 gives 0; on the cycle alternative 0 gives 0).
  - R stops with "is_majority_consistent: alt 4 is out of range [1, 3]." for 4, 6 and 0, so the two bindings differ on the same input, which is P1 in the rubric.
- **Independent check:** check.cpp (section S02c-004), check.py and check.R; outputs check.out, check_py.out, check_R.out. Deciding lines: `is_majority_consistent(p,99)=1  is_condorcet_consistent(cyc,99)=1`; `py is_majority_consistent(p,99) -> True`; R `"is_majority_consistent: alt 6 is out of range [1, 3]."`.
- **Differences from the report:** none. The report's wording "returns true whenever no Condorcet winner exists" for `is_condorcet_consistent` is exact; with a Condorcet winner it returns false rather than an error.
- **Duplicates and related:** S03b-006 (the same cause through the C API), S04d-006 and S04f-004 (test gaps; effects). S02c-004 states the cause.
- **Note for the fix plan:** validate the index in both C++ functions with the `is_pareto_efficient` style message, so Python and R then agree.
