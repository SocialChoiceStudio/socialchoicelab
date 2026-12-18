# Stage 10 check of stage_04d_aggregation_competition_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 12

Work folder: /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s04d_aggregation_competition_tests/
(probe.cpp, probe2.cpp, run.sh, mutated header copies inc_m1, inc_m2, inc_m3, inc_m8, and the outputs m1.out, m3.out, m8.out.)
The reviewer's own scratch folder no longer exists, so none of the reviewer's scripts were run. Every check below is my own.
The code under test has not changed between the report's commit and cbeb486 for these files.

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04d-001 | P1 | CONFIRMED | P1 | Mutating ties to the highest index fails only this test; the voter at 1.0 is an exact tie. |
| S04d-002 | P1 | CONFIRMED | P1 | Picking the last maximum in leader_index fails only the Predator test. |
| S04d-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Tests match the documented code behaviour; what to change waits on open Q28. |
| S04d-004 | P1 | CONFIRMED | P1 | Hare gives (0,2,7) for {0,7,35} with 9 seats; exact answer is (0,1,8). No test sees it. |
| S04d-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Tests only use a profile where both definitions agree; which one is right is open Q27. |
| S04d-006 | P1 | CONFIRMED | P1 | Bad indices 99, -1, 3 do not throw in either predicate; no test tries them. |
| S04d-007 | P1 | DECIDED | P2 | Swapping the x and y draws leaves all tests green; golden-value tests are listed under Q4. |
| S04d-008 | P1 | CONFIRMED | P1 | An Aggregator with no supporters moves toward the origin (8 to 7); no test covers it. |
| S04d-009 | P1 | CONFIRMED | P1 | A 50-round run with the share-delta policy never moves a Hunter; no engine test uses it. |
| S04d-010 | P1 | CONFIRMED | P1 | Breaking lower-bound reflection leaves all tests green; a step of 1e17 hangs. |
| S04d-011 | P1 | CONFIRMED | P1 | Signatures of 1234.5671 and 1234.5674 are identical at resolution 1e-9; nothing tests it. |
| S04d-012 | P1 | DECIDED | P2 | Jitter without a StreamManager is silently accepted; the missing-manager test is on the Q7 test list. |

### S04d-001 [P1] Election-feedback test asserts lowest-index voter tie, seat tie and leader tie, all of which Q7/Q26 change
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_election_feedback.cpp:41-65 (unchanged); tie code at include/socialchoicelab/competition/election_feedback.h `build_spatial_profile_nd` (std::sort of (distance, index) pairs) and `rank_by_totals`.
- **How I tried to refute it:**
  - Checked the tie by hand: voter at 1.0, competitors at 0 and 2, distances 1.0 and 1.0, exactly equal in binary. The tie is real.
  - Mutated the sort to put ties at the highest index (inc_m2). Ran the five competition test programs. Only OneDimensionalPluralityFeedbackMatchesExpectations failed; engine (9), termination (7), runner (5), strategies (10) stayed green. So the claim that this one test alone locks the rule holds.
  - Read Q7: random split per voter from a named stream, so this fixture would depend on the seed after the decided change.
- **Independent check:** work/.../inc_m2 and run.sh. Output: `[  FAILED  ] CompetitionElectionFeedback.OneDimensionalPluralityFeedbackMatchesExpectations`, all others pass.
- **Differences from the report:** Only the voter tie is Q7 work. The seat tie and the leader_ranking tie are Q26 (open) or covered by neither question; the heading says "Q7/Q26 change" for all three, which overstates it.
- **Duplicates and related:** S04d-026 (open-question fixtures); Q7 Implies "Tests".
- **Note for the fix plan:** Move the voter off 1.0 and add explicit Q7 tie tests.

### S04d-002 [P1] Predator test asserts that the first of two jointly largest parties is the target
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_strategies.cpp:230-252; include/socialchoicelab/competition/adaptation.h:87-106 (`leader_index`, strict `>`).
- **How I tried to refute it:**
  - Read the fixture: competitors 1 and 2 both have share 0.6, so it is a tie. Heading +1 means the lower index.
  - Mutated `>` to `>=` (inc_m3). Only PredatorMovesTowardLeaderByCurrentObjective failed; engine, termination, runner and election feedback stayed green.
  - Checked Q29: it covers only the Predator tied with itself, which is a different case.
- **Independent check:** work/.../m3.out: one FAILED in test_competition_strategies, the rest pass.
- **Differences from the report:** none.
- **Duplicates and related:** S02d-014 (tied-leader behaviour).
- **Note for the fix plan:** Make the leader unique in this fixture and add Q7 Predator tie tests.

### S04d-003 [P1] Four tests encode `is_majority_consistent` as "is the Condorcet winner"
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_aggregation_properties.cpp:202-247; include/socialchoicelab/aggregation/condorcet_consistency.h:135-143; test_aggregation_integration.cpp:118, 181.
- **How I tried to refute it:**
  - Read the function: it returns true only if the winner beats every other alternative by majority. That equals "is the Condorcet winner". The header comment says exactly this, so the tests match the documented behaviour.
  - Worked the textbook majority criterion by hand: in the 5-voter profile no alternative is first for more than 2.5 voters, so any outcome satisfies it. The test expects false for A. In the cycle each alternative is first once of three, so all are fine; the test expects false. The tests do disagree with the textbook definition, as the report says.
  - Q28 (rename or redefine) has no answer. By the rubric, behaviour under an open question is an open question, not a defect, so the test side cannot be a P1 defect yet.
- **Independent check:** by reading, lines quoted above. I did not run a separate reference.
- **Differences from the report:** The report says the P1 follows S02c-003. The tests agree with the code and its own comment; they are wrong only against the textbook meaning of the name. The stream-of-consciousness comment ("wait let me recalc") at line 229 is real (P3 clarity).
- **Duplicates and related:** S02c-003 states the cause; S04d-026.
- **Note for the fix plan:** Wait for Q28, then add the 5-voter profile as the discriminating fixture.

### S04d-004 [P1] Hare tests use binary-exact quotients, so S02c-001 is invisible
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_seat_allocation.cpp:18-31; include/socialchoicelab/aggregation/seat_allocation.h:96-117 (double quota and double remainders).
- **How I tried to refute it:**
  - Did the arithmetic with integers. Votes {0,7,35}, 9 seats: 7*9/42 = 1.5 and 35*9/42 = 7.5, remainders exactly equal, so the vote total decides and the answer is (0,1,8). The code returns (0,2,7).
  - Second case {8980,57298,84238}, 160 seats: integer floors 9,60,89, remainders (82156, 136720, 82156), two seats left. Remainder 136720 gets one; the exact tie between index 0 and 2 goes to the larger vote total, index 2. Correct answer (9,61,90). The code returns (10,61,89).
  - Confirmed all five existing seat tests pass today (they use exact quotas).
- **Independent check:** work/.../probe.cpp, test P.Hare. Output: `hare {0,7,35},9 -> 0 2 7` and `hare big -> 10 61 89`; integer reference printed alongside.
- **Differences from the report:** none. (The report's note that the index tie is only reached through the feedback test is accurate.)
- **Duplicates and related:** S02c-001 states the cause; S02c-009.
- **Note for the fix plan:** Add both cases and an exhaustive small-range comparison against integer arithmetic.

### S04d-005 [P1] `pairwise_ranking` is tested only on a profile where it agrees with Copeland
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_aggregation_integration.cpp:271-286; include/socialchoicelab/aggregation/social_ranking.h:91-103 (counts wins only).
- **How I tried to refute it:**
  - Searched all tests for `pairwise_ranking`: only these two (same profile), plus a C API test, a Python test and an R test. The C API fixture (A beats all, B beats C) also has the same order under both definitions. The no-disagreement claim holds.
  - Ran the report's scenario on a matrix of my own: 1 beats 0, 0 beats 2, 1 vs 2 tied. Wins-only gives (0,1,2); wins-minus-losses gives (1,0,2).
  - Q27 (which definition of "beats", and whether the score is wins minus losses) has no answer, so which output is correct is unknown.
- **Independent check:** work/.../probe.cpp, test P.Pairwise. Output: `pairwise_ranking -> 0 1 2`.
- **Differences from the report:** The report calls the failing scratch test's expectation "intended"; that depends on Q27. Only the gap (no disagreement fixture) is certain.
- **Duplicates and related:** S02c-002 states the cause; Q27 open.
- **Note for the fix plan:** After Q27, add the disagreement matrix and a 3-cycle.

### S04d-006 [P1] No test of out-of-range indices for the Condorcet and majority predicates
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_aggregation_properties.cpp:170-247 (no EXPECT_THROW there); code at condorcet_consistency.h:115-143.
- **How I tried to refute it:**
  - grep for EXPECT_THROW in both aggregation test files: only Pareto (lines 127, 128, 162, 163) and one rank_by_scores case.
  - Called both predicates on a cycle profile with winners 99, -1 and 3. None throws.
  - Checked that no other test in the slice calls them with a bad index.
- **Independent check:** work/.../probe.cpp, test P.BadIndex. Output: `w=99 majority no-throw=1 condorcet no-throw=1`, same for -1 and 3.
- **Differences from the report:** The report says both return true; I did not print the returned values, only that no exception occurs. (For -1 and 3 on the majority predicate, no index is read out of range since the loop only skips `b == winner`; there is no memory risk, only a wrong answer.)
- **Duplicates and related:** S02c-004 states the cause.
- **Note for the fix plan:** Add -1, n_alts and 99 cases for both predicates.

### S04d-007 [P1] Seeded tests cannot detect draw-order or portability changes
- **Verdict:** DECIDED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_profile.cpp:229-241, 287-295 and the other files named; profile_generators.h:71, 112.
- **How I tried to refute it:**
  - Swapped the x and y draws in both generators (inc_m1). test_profile (29), test_aggregation_integration (14), test_voting_rules (36), test_aggregation_properties (24) and test_voter_sampler (14) all still pass. The gap is real.
  - Read Q4 "Implies": it lists profile_generators.h:65-151 as a site to fix and asks for a cross-platform golden-value test in CI plus regenerating seeded expected values. So the missing golden tests are decided work.
- **Independent check:** work/.../m1.out: every test program prints PASSED.
- **Differences from the report:** The extra sites in S04d-025 (Hunter heading, random step sizes, break_tie) are additional instances that Q4's list does not name, but they are P3 as the report itself rates them.
- **Duplicates and related:** SCP-004 and S02d-005 state the cause; S04d-025.
- **Note for the fix plan:** Part of the Q4 golden-value work; include an explicit draw-order test.

### S04d-008 [P1] No test for an Aggregator with no supporters
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_strategies.cpp:192-228; include/socialchoicelab/competition/adaptation.h:110-118 (`supporter_mean` returns zero) and strategy_registry.h:149-155.
- **How I tried to refute it:**
  - Read the tests: every Aggregator test has supporters.
  - Ran an Aggregator at 8 with no supporters: the heading comes out as -1, and a one-round engine run moves it to 7. The mean is the zero vector, so it heads for the origin.
  - Considered whether moving toward the origin is intended: the code comment and registry give no such rule, and a party with no supporters has nothing to move toward.
- **Independent check:** work/.../probe.cpp, test P.Aggregator. Output: `aggregator no supporters heading=-1` and `after 1 round aggregator pos=7`.
- **Differences from the report:** none.
- **Duplicates and related:** S02d-001 states the cause.
- **Note for the fix plan:** Add 1D and 2D no-supporter tests, including one away from the origin.

### S04d-009 [P1] Share-delta step test locks in the zero first step and nothing checks that anyone ever moves
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_motion.cpp:93-120; include/socialchoicelab/competition/step_policy.h:61-64 and `objective_delta`.
- **How I tried to refute it:**
  - grep: kShareDeltaProportional appears in the slice only in the two unit tests, none in an engine test.
  - Ran a 50-round engine run with a Sticker and a Hunter (start -3, heading +1) under the share-delta policy: the Hunter ends at -3 after 50 rounds. The policy never moves anyone.
  - Considered whether Q32 (open) could make this fine: any definition has to move someone in some run, so the missing multi-round test is needed under every answer.
- **Independent check:** work/.../probe2.cpp. Output: `hunter start -3, final -3, rounds 50`.
- **Differences from the report:** The report rates this "plausible" and did not run it; I ran it, so it is confirmed. The first-round-zero test itself is fine under today's definition.
- **Duplicates and related:** S02d-002 states the cause; Q32 open.
- **Note for the fix plan:** After Q32 add a multi-round engine test asserting non-zero displacement.

### S04d-010 [P1] Reflect boundary policy: one bounce at the upper bound is the only test
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_motion.cpp:136-141; include/socialchoicelab/competition/boundary_policy.h:14-27.
- **How I tried to refute it:**
  - Broke the lower-bound reflection (`value = lower;`, inc_m8). test_competition_motion (8), engine (9), termination (7), runner (5) and strategies (10) all pass.
  - Ran apply_boundary_policy with reflect on 2.5, 1e6 and 1e17. 2.5 gives -0.5, 1e6 gives 0, and 1e17 did not return within 5 seconds (exit 124). The hang is real.
- **Independent check:** work/.../probe (`./probe reflect 1e17`), m8.out.
- **Differences from the report:** none. Whether the direction should flip is Q30 (open) but the hang and the untested lower branch do not depend on it.
- **Duplicates and related:** S02d-003 states the cause; Q30 open.
- **Note for the fix plan:** Test lower bound, 2x width, 1e6, 1e17 and inf, each under a deadline.

### S04d-011 [P1] Signature test uses small magnitudes; cycle detection is tested only with a stationary state
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_competition_termination.cpp:76-82, 135-150; include/socialchoicelab/competition/state_signature.h:28-30 (default stream precision 6); engine.h:296-298 (initial state seeded), 339-349.
- **How I tried to refute it:**
  - Computed signatures for 1234.5671 and 1234.5674 at resolution 1e-9: both `0:1234.57,|`. The two distinct states collide, so a false cycle can be declared.
  - Read the cycle test: two Stickers and an initial signature already in the list, so the first round matches and it stops with one round. The "push and prune" lines are never reached in that test.
  - Read the signature test: values 1e-7 and 1.4999999 need no more than six digits.
- **Independent check:** work/.../probe.cpp, test P.Signature. Output: `sig a=0:1234.57,| b=0:1234.57,|`.
- **Differences from the report:** The report mixes S02d-004 (P1, a real wrong result) with S02d-013 (P3, a stationary state called a cycle). The P1 part is the precision loss; the stationary-state part is only P3.
- **Duplicates and related:** S02d-004 states the cause; S02d-013.
- **Note for the fix plan:** Add the large-magnitude case, a real period-2 cycle and a window test.

### S04d-012 [P1] No test that a run without a `StreamManager` is rejected, or that jitter without one is an error
- **Verdict:** DECIDED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_competition_engine.cpp:252-318; step_policy.h:`resolve_step_size` (jitter used only when the manager is not null).
- **How I tried to refute it:**
  - Ran a 3-round engine with jitter 0.5 and no StreamManager: it returns without error and the Hunter moves with exact steps, so jitter is silently dropped. The gap is real.
  - Read Q7: "a competition run that can proceed without a StreamManager" is reported work, and Q7's test list names "The missing-StreamManager error". That makes the test decided work.
- **Independent check:** work/.../probe.cpp, test P.Jitter. Output: `jitter w/o StreamManager: no throw; final hunter pos -2`.
- **Differences from the report:** The Implies list names the C API, R and Python entry points, not the core engine. The core case is S02d-006, an additional instance of Q7, so the gap is known but the core fix is not listed explicitly. Treated as decided because Q7's test list covers the error.
- **Duplicates and related:** S02d-006 states the cause; Q7.
- **Note for the fix plan:** Decide whether the check goes in the core engine or only at the API entry points, then test where it lands.
