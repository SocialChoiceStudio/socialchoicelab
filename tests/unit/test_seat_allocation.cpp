// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <socialchoicelab/aggregation/seat_allocation.h>

#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using socialchoicelab::aggregation::hare_largest_remainder_allocation;
using socialchoicelab::aggregation::plurality_top_k_seat_allocation;

namespace {

// Runs `call`, expects std::invalid_argument, and returns its message.
template <typename Callable>
std::string invalid_argument_message(Callable&& call) {
  try {
    call();
  } catch (const std::invalid_argument& error) {
    return error.what();
  } catch (...) {
    ADD_FAILURE() << "threw something other than std::invalid_argument";
    return {};
  }
  ADD_FAILURE() << "did not throw";
  return {};
}

void expect_contains(const std::string& text, const std::string& part) {
  EXPECT_NE(text.find(part), std::string::npos)
      << "expected \"" << part << "\" in: " << text;
}

// Checks a Hare result against the definition, without using the library's
// own arithmetic: the remainder is found by repeated subtraction, and the
// result is checked pair by pair instead of by sorting.
//
// A result is correct when (1) the seats add up, (2) every competitor has its
// whole-number share or one seat more, and (3) every competitor that won an
// extra seat ranks ahead of every competitor that did not, by remainder, then
// votes, then position in the list.
void expect_matches_hare_definition(const std::vector<int>& votes,
                                    int seat_count,
                                    const std::vector<int>& seats) {
  const int n = static_cast<int>(votes.size());
  ASSERT_EQ(static_cast<int>(seats.size()), n);

  std::int64_t total_votes = 0;
  for (int v : votes) total_votes += v;
  ASSERT_GT(total_votes, 0);

  std::vector<int> whole(n, 0);
  std::vector<std::int64_t> remainder(n, 0);
  for (int i = 0; i < n; ++i) {
    std::int64_t left = static_cast<std::int64_t>(votes[i]) * seat_count;
    while (left >= total_votes) {
      left -= total_votes;
      ++whole[i];
    }
    remainder[i] = left;
  }

  int seat_sum = 0;
  for (int i = 0; i < n; ++i) {
    seat_sum += seats[i];
    const int extra = seats[i] - whole[i];
    ASSERT_TRUE(extra == 0 || extra == 1)
        << "competitor " << i << " has " << seats[i]
        << " seats but a whole-number share of " << whole[i];
  }
  ASSERT_EQ(seat_sum, seat_count);

  for (int winner = 0; winner < n; ++winner) {
    if (seats[winner] == whole[winner]) continue;
    for (int loser = 0; loser < n; ++loser) {
      if (seats[loser] != whole[loser]) continue;
      bool winner_ranks_first = false;
      if (remainder[winner] != remainder[loser]) {
        winner_ranks_first = remainder[winner] > remainder[loser];
      } else if (votes[winner] != votes[loser]) {
        winner_ranks_first = votes[winner] > votes[loser];
      } else {
        winner_ranks_first = winner < loser;
      }
      ASSERT_TRUE(winner_ranks_first)
          << "competitor " << winner << " won an extra seat ahead of "
          << "competitor " << loser << ", which ranks first";
    }
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// Plurality top-k
// ---------------------------------------------------------------------------

TEST(SeatAllocation, PluralityTopKAssignsSeatsToHighestVoteTotals) {
  const auto seats = plurality_top_k_seat_allocation({3, 10, 2, 7}, 2);
  EXPECT_EQ(seats, (std::vector<int>{0, 1, 0, 1}));
}

TEST(SeatAllocation, PluralityTopKZeroSeatsAndAllSeats) {
  EXPECT_EQ(plurality_top_k_seat_allocation({4, 9, 1}, 0),
            (std::vector<int>{0, 0, 0}));
  EXPECT_EQ(plurality_top_k_seat_allocation({4, 9, 1}, 3),
            (std::vector<int>{1, 1, 1}));
  EXPECT_TRUE(plurality_top_k_seat_allocation({}, 0).empty());
}

// Tie rule pending Q26: the final "listed first wins" step may change when
// owner question Q26 (who wins a tied last seat) is answered.
TEST(SeatAllocation, PluralityTopKBoundaryTieGoesToTheFirstListed) {
  EXPECT_EQ(plurality_top_k_seat_allocation({10, 7, 7, 2}, 2),
            (std::vector<int>{1, 1, 0, 0}));
  EXPECT_EQ(plurality_top_k_seat_allocation({5, 5, 3}, 1),
            (std::vector<int>{1, 0, 0}));
  EXPECT_EQ(plurality_top_k_seat_allocation({3, 5, 5}, 1),
            (std::vector<int>{0, 1, 0}));
}

TEST(SeatAllocation, PluralityTopKRejectsNegativeSeatCount) {
  const std::string message = invalid_argument_message(
      [] { (void)plurality_top_k_seat_allocation({5, 3}, -2); });
  expect_contains(message, "plurality_top_k_seat_allocation");
  expect_contains(message, "-2");
  expect_contains(message, "0 or larger");
}

TEST(SeatAllocation, PluralityTopKRejectsMoreSeatsThanCompetitors) {
  const std::string message = invalid_argument_message(
      [] { (void)plurality_top_k_seat_allocation({5, 3, 1}, 4); });
  expect_contains(message, "seat_count is 4");
  expect_contains(message, "only 3 competitors");
  expect_contains(message, "at most 3");
}

TEST(SeatAllocation, PluralityTopKRejectsNegativeVotes) {
  const std::string message = invalid_argument_message(
      [] { (void)plurality_top_k_seat_allocation({5, -7, 1}, 1); });
  expect_contains(message, "position 1");
  expect_contains(message, "-7");
  expect_contains(message, "0 or larger");
}

// ---------------------------------------------------------------------------
// Hare largest remainder
// ---------------------------------------------------------------------------

TEST(SeatAllocation, HareLargestRemainderMatchesWorkedExample) {
  const auto seats = hare_largest_remainder_allocation({100, 60, 40}, 5);
  EXPECT_EQ(seats, (std::vector<int>{3, 1, 1}));
}

// Pukelsheim (2017), Table 1.5, p. 5: the 2014 European Parliament election
// in Bulgaria, 17 seats, evaluated with this method.
TEST(SeatAllocation, HareLargestRemainderMatchesPukelsheimBulgaria2014) {
  const auto seats = hare_largest_remainder_allocation(
      {680838, 424037, 386725, 238629, 144532}, 17);
  EXPECT_EQ(seats, (std::vector<int>{6, 4, 4, 2, 1}));
}

TEST(SeatAllocation, HareLargestRemainderPreservesSeatCount) {
  const auto seats = hare_largest_remainder_allocation({12, 9, 4, 1}, 7);
  EXPECT_EQ(std::accumulate(seats.begin(), seats.end(), 0), 7);
  EXPECT_EQ(seats, (std::vector<int>{3, 3, 1, 0}));
}

TEST(SeatAllocation, HareLargestRemainderHandlesZeroVoteCompetitors) {
  const auto seats = hare_largest_remainder_allocation({10, 0, 5}, 3);
  EXPECT_EQ(seats, (std::vector<int>{2, 0, 1}));
}

// Review finding S02c-001. The exact shares are 0, 1.5 and 7.5, so the two
// remainders are equal and the competitor with more votes takes the last
// seat. With remainders held as decimal numbers, rounding made the 7-vote
// competitor's remainder look larger and the result was {0, 2, 7}.
TEST(SeatAllocation, HareExactRemainderTieGoesToTheCompetitorWithMoreVotes) {
  EXPECT_EQ(hare_largest_remainder_allocation({0, 7, 35}, 9),
            (std::vector<int>{0, 1, 8}));
  // Second case from S02c-001: both remainders are 82156 / 150516.
  EXPECT_EQ(hare_largest_remainder_allocation({8980, 57298, 84238}, 160),
            (std::vector<int>{9, 61, 90}));
  // Shares 0.5 and 1.5: the 3-vote competitor is stronger.
  EXPECT_EQ(hare_largest_remainder_allocation({1, 3}, 2),
            (std::vector<int>{0, 2}));
  // The order in which the competitors are listed does not matter here.
  EXPECT_EQ(hare_largest_remainder_allocation({35, 7, 0}, 9),
            (std::vector<int>{8, 1, 0}));
}

// Tie rule pending Q26: equal remainders and equal votes go to the
// competitor listed first. This final step may change when owner question
// Q26 (who wins a tied last seat) is answered.
TEST(SeatAllocation, HareTieWithEqualVotesGoesToTheFirstListed) {
  EXPECT_EQ(hare_largest_remainder_allocation({50, 50}, 1),
            (std::vector<int>{1, 0}));
  EXPECT_EQ(hare_largest_remainder_allocation({2, 2, 2}, 4),
            (std::vector<int>{2, 1, 1}));
  EXPECT_EQ(hare_largest_remainder_allocation({2, 2, 2}, 5),
            (std::vector<int>{2, 2, 1}));
}

// Every allocation for three competitors with 0 to 40 votes each and 1 to 12
// seats, checked against the definition.
TEST(SeatAllocation, HareMatchesTheDefinitionOnEverySmallCase) {
  std::int64_t cases = 0;
  for (int a = 0; a <= 40; ++a) {
    for (int b = 0; b <= 40; ++b) {
      for (int c = 0; c <= 40; ++c) {
        if (a + b + c == 0) continue;
        for (int seat_count = 1; seat_count <= 12; ++seat_count) {
          const std::vector<int> votes = {a, b, c};
          const auto seats =
              hare_largest_remainder_allocation(votes, seat_count);
          expect_matches_hare_definition(votes, seat_count, seats);
          if (::testing::Test::HasFailure()) {
            FAIL() << "votes {" << a << ", " << b << ", " << c << "}, "
                   << seat_count << " seats";
          }
          ++cases;
        }
      }
    }
  }
  EXPECT_EQ(cases, std::int64_t{(41 * 41 * 41 - 1) * 12});
}

// Five competitors, where up to four seats are settled by remainders.
TEST(SeatAllocation, HareMatchesTheDefinitionWithFiveCompetitors) {
  for (int a = 0; a <= 6; ++a) {
    for (int b = 0; b <= 6; ++b) {
      for (int c = 0; c <= 6; ++c) {
        for (int d = 0; d <= 6; ++d) {
          for (int e = 0; e <= 6; ++e) {
            if (a + b + c + d + e == 0) continue;
            for (int seat_count : {1, 4, 7, 10}) {
              const std::vector<int> votes = {a, b, c, d, e};
              const auto seats =
                  hare_largest_remainder_allocation(votes, seat_count);
              expect_matches_hare_definition(votes, seat_count, seats);
              ASSERT_FALSE(::testing::Test::HasFailure());
            }
          }
        }
      }
    }
  }
}

TEST(SeatAllocation, HareAllowsMoreSeatsThanCompetitors) {
  EXPECT_EQ(hare_largest_remainder_allocation({80, 20}, 10),
            (std::vector<int>{8, 2}));
}

TEST(SeatAllocation, HareZeroSeatsOrNoCompetitors) {
  EXPECT_EQ(hare_largest_remainder_allocation({5, 3}, 0),
            (std::vector<int>{0, 0}));
  EXPECT_TRUE(hare_largest_remainder_allocation({}, 3).empty());
}

TEST(SeatAllocation,
     HareLargestRemainderAllZeroVotesFallsBackDeterministically) {
  EXPECT_EQ(hare_largest_remainder_allocation({0, 0, 0}, 5),
            (std::vector<int>{2, 2, 1}));
  EXPECT_EQ(hare_largest_remainder_allocation({0, 0, 0}, 100),
            (std::vector<int>{34, 33, 33}));
  EXPECT_EQ(hare_largest_remainder_allocation({0, 0, 0}, 2),
            (std::vector<int>{1, 1, 0}));
}

// Vote totals whose sum is larger than an int can hold, and a large seat
// count: the arithmetic is 64-bit, so neither overflows.
TEST(SeatAllocation, HareHandlesLargeVoteTotalsAndSeatCounts) {
  EXPECT_EQ(hare_largest_remainder_allocation({2000000000, 2000000000}, 3),
            (std::vector<int>{2, 1}));
  EXPECT_EQ(hare_largest_remainder_allocation(
                {2000000000, 1000000000, 1000000000}, 2000000000),
            (std::vector<int>{1000000000, 500000000, 500000000}));
}

// The two exact shares are 999999999.50000000025 and 1000000000.49999999975,
// so the first competitor has the larger remainder. Held as decimal numbers,
// both remainders rounded to 0.5, the tie went to the competitor with more
// votes, and the result was {999999999, 1000000001}.
TEST(SeatAllocation, HareNearlyEqualRemaindersAreNotTreatedAsATie) {
  EXPECT_EQ(
      hare_largest_remainder_allocation({1000000000, 1000000001}, 2000000000),
      (std::vector<int>{1000000000, 1000000000}));
}

TEST(SeatAllocation, HareRejectsNegativeSeatCount) {
  const std::string message = invalid_argument_message(
      [] { (void)hare_largest_remainder_allocation({5, 3}, -1); });
  expect_contains(message, "hare_largest_remainder_allocation");
  expect_contains(message, "-1");
  expect_contains(message, "0 or larger");
}

TEST(SeatAllocation, HareRejectsNegativeVotes) {
  const std::string message = invalid_argument_message(
      [] { (void)hare_largest_remainder_allocation({5, 3, -4}, 2); });
  expect_contains(message, "position 2");
  expect_contains(message, "-4");
  expect_contains(message, "0 or larger");
}
