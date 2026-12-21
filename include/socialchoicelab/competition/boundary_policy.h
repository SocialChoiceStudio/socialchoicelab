// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <socialchoicelab/competition/competition_types.h>
#include <socialchoicelab/competition/initialization.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace socialchoicelab::competition {

namespace detail {

// Reflects `value` into [lower, upper], bouncing off each wall as often as
// needed. A value already inside the box, or one bounce away from it, uses the
// plain mirror arithmetic. Anything further out is folded in closed form, so
// the cost does not grow with the size of the move.
[[nodiscard]] inline double reflect_coordinate(double value, double lower,
                                               double upper) {
  if (!std::isfinite(value)) {
    throw std::invalid_argument(
        "reflect_coordinate: cannot reflect a position that is not a finite "
        "number (got " +
        format_double(value) +
        "). Use finite positions and a finite step size.");
  }
  if (value >= lower && value <= upper) return value;

  const double once =
      value < lower ? lower + (lower - value) : upper - (value - upper);
  if (once >= lower && once <= upper) return once;

  // The path is periodic with period 2 * width: fold the offset from `lower`
  // into [0, 2 * width), then mirror the second half. Taking the remainder of
  // each term first keeps the subtraction from overflowing.
  const double width = upper - lower;
  const double period = 2.0 * width;
  double offset =
      std::fmod(std::fmod(value, period) - std::fmod(lower, period), period);
  if (offset < 0.0) offset += period;
  const double folded =
      offset <= width ? lower + offset : lower + (period - offset);
  return std::min(std::max(folded, lower), upper);
}

}  // namespace detail

[[nodiscard]] inline PointNd apply_boundary_policy(
    const PointNd& current_position, const PointNd& proposed_position,
    const CompetitionBounds& bounds, BoundaryPolicyKind boundary_policy) {
  validate_bounds(bounds);
  const int dimension = competition_dimension(bounds);
  detail::validate_point_dimension(current_position, dimension,
                                   "apply_boundary_policy");
  detail::validate_point_dimension(proposed_position, dimension,
                                   "apply_boundary_policy");

  switch (boundary_policy) {
    case BoundaryPolicyKind::kProjectToBox: {
      PointNd projected = proposed_position;
      for (int d = 0; d < dimension; ++d) {
        if (projected[d] < bounds.lower[d]) projected[d] = bounds.lower[d];
        if (projected[d] > bounds.upper[d]) projected[d] = bounds.upper[d];
      }
      return projected;
    }
    case BoundaryPolicyKind::kStayPut: {
      for (int d = 0; d < dimension; ++d) {
        if (proposed_position[d] < bounds.lower[d] ||
            proposed_position[d] > bounds.upper[d]) {
          return current_position;
        }
      }
      return proposed_position;
    }
    case BoundaryPolicyKind::kReflect: {
      PointNd reflected = proposed_position;
      for (int d = 0; d < dimension; ++d) {
        reflected[d] = detail::reflect_coordinate(reflected[d], bounds.lower[d],
                                                  bounds.upper[d]);
      }
      return reflected;
    }
  }
  return current_position;
}

}  // namespace socialchoicelab::competition
