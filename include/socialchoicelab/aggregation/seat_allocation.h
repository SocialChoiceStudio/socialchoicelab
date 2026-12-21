// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Seat allocation: turn vote totals into seat counts.
//
// Two rules are provided.
//
// 1. plurality_top_k_seat_allocation: the seat_count competitors with the
//    most votes win one seat each.
//
// 2. hare_largest_remainder_allocation: the Hare-quota method with residual
//    fit by greatest remainders, also called the largest remainder (LR)
//    method, the Hamilton method and the Hare-Niemeyer method.
//    Source: Pukelsheim, F. (2017). Proportional Representation: Apportionment
//    Methods and Their Applications, 2nd ed., Springer. Definition in
//    Sect. 5.2 (pp. 95-96); the other names in Sect. 5.7 (p. 100).
//
// Tie rules. Pukelsheim treats every way of resolving a tie as equally
// justified by the method itself (p. 96) and lists the provisions that
// electoral laws add (Sect. 4.9, p. 85). This library uses the provision he
// calls "Stronger parties first", followed by a step of its own:
//
//   - Plurality top-k: more votes first; among equal vote totals the
//     competitor listed first (lowest index) wins.
//   - Hare largest remainder: greatest remainder first; among equal
//     remainders the competitor with more votes wins ("Stronger parties
//     first"); among equal remainders and equal votes the competitor listed
//     first (lowest index) wins.
//
// The final "listed first" step is this library's own rule and has no
// source. Remainders are compared exactly, in whole numbers, so two
// remainders that are equal on paper are always treated as equal here.
//
// All-zero votes. Pukelsheim's definition assumes at least one vote was cast.
// When every vote total is zero, the Hare rule here spreads the seats as
// evenly as possible and gives any seats left over to the competitors listed
// first. This fallback is also this library's own rule.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace socialchoicelab::aggregation {

namespace detail {

[[nodiscard]] inline std::vector<int> sorted_indices_desc_then_index(
    const std::vector<int>& values) {
  std::vector<int> order(values.size());
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](int a, int b) {
    if (values[a] != values[b]) return values[a] > values[b];
    return a < b;
  });
  return order;
}

// Shared input checks. Each message says what failed, what was entered and
// how to fix it.
inline void check_seat_count_not_negative(const char* function_name,
                                          int seat_count) {
  if (seat_count < 0) {
    throw std::invalid_argument(
        std::string(function_name) + ": seat_count must be 0 or more, but " +
        std::to_string(seat_count) +
        " was given. Pass the number of seats to fill as a whole number that "
        "is 0 or larger.");
  }
}

inline void check_vote_totals_not_negative(
    const char* function_name, const std::vector<int>& vote_totals) {
  for (std::size_t i = 0; i < vote_totals.size(); ++i) {
    if (vote_totals[i] < 0) {
      throw std::invalid_argument(
          std::string(function_name) +
          ": every vote total must be 0 or more, but the vote total at "
          "position " +
          std::to_string(i) + " (counting from 0) is " +
          std::to_string(vote_totals[i]) +
          ". Pass vote counts that are 0 or larger.");
    }
  }
}

}  // namespace detail

/**
 * @brief Plurality top-k: the seat_count competitors with the most votes win
 *        one seat each.
 *
 * Ties at the boundary go to the competitor listed first (lowest index). For
 * example, votes {5, 5, 3} with 1 seat give {1, 0, 0}.
 *
 * @param vote_totals Votes for each competitor; each must be 0 or more.
 * @param seat_count Seats to fill; from 0 to the number of competitors.
 * @return Seats per competitor (each 0 or 1), in the order of vote_totals.
 * @throws std::invalid_argument if seat_count is negative or larger than the
 *         number of competitors, or if any vote total is negative.
 */
[[nodiscard]] inline std::vector<int> plurality_top_k_seat_allocation(
    const std::vector<int>& vote_totals, int seat_count) {
  constexpr const char* kName = "plurality_top_k_seat_allocation";
  detail::check_seat_count_not_negative(kName, seat_count);
  if (static_cast<std::size_t>(seat_count) > vote_totals.size()) {
    throw std::invalid_argument(
        std::string(kName) + ": seat_count is " + std::to_string(seat_count) +
        ", but there are only " + std::to_string(vote_totals.size()) +
        " competitors, and under this rule a competitor can win at most one "
        "seat. Pass a seat_count of at most " +
        std::to_string(vote_totals.size()) +
        ", or use the Hare largest remainder rule, which lets one competitor "
        "win several seats.");
  }
  detail::check_vote_totals_not_negative(kName, vote_totals);

  std::vector<int> seats(vote_totals.size(), 0);
  const auto order = detail::sorted_indices_desc_then_index(vote_totals);
  for (int i = 0; i < seat_count; ++i) {
    ++seats[order[i]];
  }
  return seats;
}

/**
 * @brief Hare-quota method with residual fit by greatest remainders (largest
 *        remainder method).
 *
 * Source: Pukelsheim (2017), Sect. 5.2, pp. 95-96. With V total votes and S
 * seats, competitor i first receives the whole-number part of v_i * S / V.
 * The seats still unfilled go, one each, to the competitors with the greatest
 * remainders.
 *
 * The remainders are compared exactly: v_i * S is divided by V in 64-bit
 * whole numbers, and the whole-number remainder of that division is what is
 * ranked. (Dividing by V does not change the ranking of the fractional
 * parts.) No rounding can therefore decide a tie.
 *
 * Tie order for the last seats: greatest remainder, then more votes
 * ("Stronger parties first", Pukelsheim 2017, Sect. 4.9, p. 85), then the
 * competitor listed first (lowest index; this library's own rule). For
 * example, votes {0, 7, 35} with 9 seats have exact shares 0, 1.5 and 7.5;
 * the two remainders tie, the 35-vote competitor is stronger, and the result
 * is {0, 1, 8}.
 *
 * seat_count may be larger than the number of competitors: under a
 * proportional rule one competitor can win several seats. This differs from
 * plurality_top_k_seat_allocation by design.
 *
 * If every vote total is zero, the seats are spread as evenly as possible
 * and any seats left over go to the competitors listed first (this library's
 * own rule; the source assumes at least one vote).
 *
 * @param vote_totals Votes for each competitor; each must be 0 or more.
 * @param seat_count Seats to fill; must be 0 or more.
 * @return Seats per competitor, in the order of vote_totals. The seats sum
 *         to seat_count unless there are no competitors.
 * @throws std::invalid_argument if seat_count or any vote total is negative.
 */
[[nodiscard]] inline std::vector<int> hare_largest_remainder_allocation(
    const std::vector<int>& vote_totals, int seat_count) {
  constexpr const char* kName = "hare_largest_remainder_allocation";
  detail::check_seat_count_not_negative(kName, seat_count);
  detail::check_vote_totals_not_negative(kName, vote_totals);

  const int n = static_cast<int>(vote_totals.size());
  std::vector<int> seats(n, 0);
  if (seat_count == 0 || n == 0) return seats;

  // 64-bit sum: many int vote totals can add up to more than an int holds.
  const std::int64_t total_votes =
      std::accumulate(vote_totals.begin(), vote_totals.end(), std::int64_t{0});

  if (total_votes == 0) {
    const int base = seat_count / n;
    const int remainder = seat_count % n;
    std::fill(seats.begin(), seats.end(), base);
    for (int i = 0; i < remainder; ++i) {
      ++seats[i];
    }
    return seats;
  }

  // Exact whole-number arithmetic. v_i and seat_count are each below 2^31,
  // so their product is below 2^62 and fits in a signed 64-bit integer.
  // v_i * S = seats_i * V + remainder_i, with 0 <= remainder_i < V.
  std::vector<std::int64_t> remainders(n, 0);
  std::int64_t allocated = 0;
  for (int i = 0; i < n; ++i) {
    const std::int64_t scaled = static_cast<std::int64_t>(vote_totals[i]) *
                                static_cast<std::int64_t>(seat_count);
    seats[i] = static_cast<int>(scaled / total_votes);
    remainders[i] = scaled % total_votes;
    allocated += seats[i];
  }

  std::vector<int> order(n);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](int a, int b) {
    if (remainders[a] != remainders[b]) return remainders[a] > remainders[b];
    if (vote_totals[a] != vote_totals[b])
      return vote_totals[a] > vote_totals[b];
    return a < b;
  });

  // The seats still unfilled number fewer than n (Pukelsheim 2017, p. 96).
  const std::int64_t residual =
      static_cast<std::int64_t>(seat_count) - allocated;
  for (std::int64_t i = 0; i < residual; ++i) {
    ++seats[order[static_cast<std::size_t>(i)]];
  }

  return seats;
}

}  // namespace socialchoicelab::aggregation
