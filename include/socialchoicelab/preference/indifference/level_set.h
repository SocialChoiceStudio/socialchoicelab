// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "socialchoicelab/core/numeric_constants.h"
#include "socialchoicelab/core/types.h"
#include "socialchoicelab/preference/distance/distance_functions.h"
#include "socialchoicelab/preference/loss/loss_functions.h"

namespace socialchoicelab::preference::indifference {

using socialchoicelab::core::types::Point2d;
using socialchoicelab::core::types::PointNd;

// --- Config structs (match distance_to_utility and calculate_distance) ---

/** @brief Loss settings; defined with the loss functions. */
using loss::LossConfig;

/**
 * @brief Distance configuration for level-set computation.
 * salience_weights.size() must equal ideal point dimension.
 */
struct DistanceConfig {
  distance::DistanceType distance_type = distance::DistanceType::EUCLIDEAN;
  double order_p = 2.0;
  std::vector<double> salience_weights;
};

// --- 2D shape types (exact representations when possible) ---

/** @brief Circle: center and radius. Euclidean, equal weights. */
struct Circle2d {
  Point2d center;
  double radius;
};

/** @brief Axis-aligned ellipse: center and semi-axes. Euclidean, unequal
 * weights. */
struct Ellipse2d {
  Point2d center;
  double semi_axis_0;  // along first coordinate
  double semi_axis_1;  // along second coordinate
};

/** @brief Axis-aligned superellipse (Lamé): center, semi-axes, exponent p.
 * Minkowski 1<p<∞. */
struct Superellipse2d {
  Point2d center;
  double semi_axis_0;
  double semi_axis_1;
  double exponent_p;
};

/** @brief Closed polygon: ordered vertices (first not repeated at end). */
struct Polygon2d {
  std::vector<Point2d> vertices;
};

/** @brief Level set in 2D: one of circle, ellipse, superellipse, or polygon. */
using LevelSet2d = std::variant<Circle2d, Ellipse2d, Superellipse2d, Polygon2d>;

namespace detail {

/** @brief Throws unless the utility level is finite. @p caller prefixes the
 * message. */
inline void require_finite_level(double level, const char* caller) {
  if (!std::isfinite(level)) {
    std::ostringstream os;
    os << caller << ": utility_level is " << level
       << ", but it must be a finite number.";
    throw std::invalid_argument(os.str());
  }
}

/** @brief The distance r at which utility equals @p level, or no value when
 * no distance gives that utility.
 *
 * @p cfg must already have passed loss::validate_loss_config and @p level
 * must be finite. A level is unreachable when it is above 0 (utility is 0 at
 * the ideal point and falls from there) or, for Gaussian loss, at or below
 * -max_loss (utility approaches -max_loss but never reaches it). The Gaussian
 * inverse uses log1p, which stays accurate for levels near 0. */
[[nodiscard]] inline std::optional<double> distance_at_utility_level(
    double level, const LossConfig& cfg) {
  if (level > 0.0) return std::nullopt;
  const double loss = -level;
  switch (cfg.loss_type) {
    case loss::LossFunctionType::LINEAR:
      return loss / cfg.sensitivity;
    case loss::LossFunctionType::QUADRATIC:
      return std::sqrt(loss / cfg.sensitivity);
    case loss::LossFunctionType::GAUSSIAN: {
      if (level <= -cfg.max_loss) return std::nullopt;
      const double d_sq = -std::log1p(level / cfg.max_loss) / cfg.steepness;
      return std::sqrt(std::max(d_sq, 0.0));
    }
    default:
      throw std::invalid_argument("level_set: unknown LossFunctionType");
  }
}

/** @brief Message for a utility level no distance can give. */
[[nodiscard]] inline std::string unreachable_level_message(
    double level, const LossConfig& cfg, const char* caller) {
  std::ostringstream os;
  os << caller << ": no point has utility " << level << ". Utility is 0 at "
     << "the ideal point and negative everywhere else";
  if (cfg.loss_type == loss::LossFunctionType::GAUSSIAN) {
    os << ", and with Gaussian loss and max_loss " << cfg.max_loss
       << " it stays above " << -cfg.max_loss << ". Use a utility_level "
       << "that is at most 0 and greater than " << -cfg.max_loss << ".";
  } else {
    os << ". Use a utility_level that is at most 0.";
  }
  return os.str();
}

/** @brief Throws unless w is finite and > 0. A 1D level set divides by the
 * weight; plain distance still allows 0. @p caller prefixes the message. */
inline void require_shape_weight_1d(double w, const char* caller) {
  if (!(w > 0.0) || !std::isfinite(w)) {
    std::ostringstream os;
    os << caller << ": the salience weight is " << w
       << ", but it must be finite and greater than 0.";
    throw std::invalid_argument(os.str());
  }
}

inline bool equal_weights_2d(const std::vector<double>& w) {
  if (w.size() != 2u) return false;
  const double scale = std::max(std::abs(w[0]), std::abs(w[1]));
  const double tol =
      std::max(socialchoicelab::core::near_zero::k_near_zero_abs,
               socialchoicelab::core::near_zero::k_near_zero_rel * scale);
  return std::abs(w[0] - w[1]) <= tol;
}

/** @brief Throws unless w has size 2 and both weights are finite and > 0.
 * Every function that builds a bounded 2D shape (level set, preferred-to set,
 * winset) needs this: with a weight of 0 the shape is an unbounded strip.
 * Plain distance still allows 0 (dimension masking, Convention B).
 * @p caller prefixes the message. */
inline void require_shape_weights_2d(const std::vector<double>& w,
                                     const char* caller) {
  if (w.size() != 2u) {
    throw std::invalid_argument(std::string(caller) +
                                ": salience_weights must have size 2 (got " +
                                std::to_string(w.size()) + ").");
  }
  for (std::size_t i = 0; i < 2u; ++i) {
    if (!(w[i] > 0.0) || !std::isfinite(w[i])) {
      std::ostringstream os;
      os << caller << ": salience_weights[" << i << "] is " << w[i]
         << " (weights entered: " << w[0] << ", " << w[1]
         << "), but a 2D shape needs every weight to be finite and > 0; a "
            "weight of 0 makes the shape an unbounded strip. Use a small "
            "positive weight, or analyse the other dimension in 1D.";
      throw std::invalid_argument(os.str());
    }
  }
}

/** @brief The 2D level set {x : d(center, x) = r} at weighted distance r.
 * The semi-axes are r / w0 and r / w1; Euclidean with equal weights gives a
 * circle of radius r / w0. Weights must already have passed
 * require_shape_weights_2d. Shared by level_set_2d and the winset
 * preferred-to sets so the shape logic exists once. @p caller prefixes error
 * messages. */
[[nodiscard]] inline LevelSet2d level_set_at_distance_2d(
    const Point2d& center, double r, distance::DistanceType distance_type,
    double order_p, const std::vector<double>& w, const char* caller) {
  const double a0 = r / w[0];
  const double a1 = r / w[1];
  if (!std::isfinite(a0) || !std::isfinite(a1)) {
    std::ostringstream os;
    os << caller << ": the shape is too large to represent: weighted distance "
       << r << " divided by salience weights (" << w[0] << ", " << w[1]
       << ") gives semi-axes (" << a0 << ", " << a1
       << "). Use larger salience weights or rescale the coordinates to a "
          "smaller range.";
    throw std::invalid_argument(os.str());
  }

  switch (distance_type) {
    case distance::DistanceType::EUCLIDEAN:
      if (equal_weights_2d(w)) {
        return Circle2d{center, a0};
      }
      return Ellipse2d{center, a0, a1};

    case distance::DistanceType::MANHATTAN: {
      Polygon2d poly;
      poly.vertices.resize(4);
      poly.vertices[0] = center + Point2d(a0, 0);
      poly.vertices[1] = center + Point2d(0, a1);
      poly.vertices[2] = center + Point2d(-a0, 0);
      poly.vertices[3] = center + Point2d(0, -a1);
      return poly;
    }

    case distance::DistanceType::CHEBYSHEV: {
      Polygon2d poly;
      poly.vertices.resize(4);
      poly.vertices[0] = center + Point2d(a0, a1);
      poly.vertices[1] = center + Point2d(-a0, a1);
      poly.vertices[2] = center + Point2d(-a0, -a1);
      poly.vertices[3] = center + Point2d(a0, -a1);
      return poly;
    }

    case distance::DistanceType::MINKOWSKI: {
      const double p = order_p;
      if (!std::isfinite(p) || p < 1.0) {
        std::ostringstream os;
        os << caller << ": Minkowski order_p must be finite and >= 1 (got " << p
           << ").";
        throw std::invalid_argument(os.str());
      }
      if (p <= 1.0 + 1e-9) {
        Polygon2d poly;
        poly.vertices.resize(4);
        poly.vertices[0] = center + Point2d(a0, 0);
        poly.vertices[1] = center + Point2d(0, a1);
        poly.vertices[2] = center + Point2d(-a0, 0);
        poly.vertices[3] = center + Point2d(0, -a1);
        return poly;
      }
      if (p >= 100.0) {
        Polygon2d poly;
        poly.vertices.resize(4);
        poly.vertices[0] = center + Point2d(a0, a1);
        poly.vertices[1] = center + Point2d(-a0, a1);
        poly.vertices[2] = center + Point2d(-a0, -a1);
        poly.vertices[3] = center + Point2d(a0, -a1);
        return poly;
      }
      return Superellipse2d{center, a0, a1, p};
    }

    default:
      throw std::invalid_argument(std::string(caller) +
                                  ": unknown DistanceType");
  }
}

}  // namespace detail

// --- Entry points ---

/**
 * @brief Level set in 1D: points where u(x) = level.
 *
 * @return 2 points (ideal ± r / weight) when the level is reached at distance
 * r > 0; 1 point (the ideal) when r = 0; empty when no point has that utility
 * (level above 0, or at or below -max_loss for Gaussian loss).
 * @throws std::invalid_argument for wrong dimensions, loss settings that are
 * not valid (loss::validate_loss_config), a non-finite level, or a weight
 * that is not finite and > 0. Only an unreachable level gives an empty
 * result; a bad setting is always an error.
 */
[[nodiscard]] inline std::vector<PointNd> level_set_1d(
    const PointNd& ideal_point, double utility_level,
    const LossConfig& loss_config, const DistanceConfig& distance_config) {
  if (ideal_point.size() != 1) {
    throw std::invalid_argument(
        "level_set_1d: ideal_point must have dimension 1");
  }
  if (distance_config.salience_weights.size() != 1u) {
    throw std::invalid_argument(
        "level_set_1d: salience_weights must have size 1");
  }
  loss::validate_loss_config(loss_config, "level_set_1d");
  detail::require_finite_level(utility_level, "level_set_1d");
  const double w = distance_config.salience_weights[0];
  detail::require_shape_weight_1d(w, "level_set_1d");
  const std::optional<double> r =
      detail::distance_at_utility_level(utility_level, loss_config);
  if (!r) return {};
  if (*r <= 0) {
    PointNd one(1);
    one(0) = ideal_point(0);
    return {one};
  }
  const double half = *r / w;
  PointNd a(1), b(1);
  a(0) = ideal_point(0) - half;
  b(0) = ideal_point(0) + half;
  return {a, b};
}

/**
 * @brief Level set in 2D as an exact shape (circle, ellipse, superellipse, or
 * polygon).
 *
 * At utility level 0 the distance is 0 and the shape is degenerate: a circle
 * of radius 0, or the other shapes with zero semi-axes, at the ideal point.
 * Both salience weights must be finite and > 0 (plain distance allows 0, but
 * a weight of 0 makes the shape an unbounded strip).
 *
 * @throws std::invalid_argument for the wrong number of weights, loss
 * settings that are not valid (loss::validate_loss_config), a non-finite
 * level, a weight that is not finite and > 0, or a level no point has (above
 * 0, or at or below -max_loss for Gaussian loss). Unlike level_set_1d, an
 * unreachable level is an error here, because there is no empty shape to
 * return. Settings are checked before reachability.
 */
[[nodiscard]] inline LevelSet2d level_set_2d(
    const Point2d& ideal_point, double utility_level,
    const LossConfig& loss_config, const DistanceConfig& distance_config) {
  if (distance_config.salience_weights.size() != 2u) {
    throw std::invalid_argument(
        "level_set_2d: salience_weights must have size 2");
  }
  loss::validate_loss_config(loss_config, "level_set_2d");
  detail::require_finite_level(utility_level, "level_set_2d");
  detail::require_shape_weights_2d(distance_config.salience_weights,
                                   "level_set_2d");
  const std::optional<double> r =
      detail::distance_at_utility_level(utility_level, loss_config);
  if (!r) {
    throw std::invalid_argument(detail::unreachable_level_message(
        utility_level, loss_config, "level_set_2d"));
  }
  return detail::level_set_at_distance_2d(
      ideal_point, *r, distance_config.distance_type, distance_config.order_p,
      distance_config.salience_weights, "level_set_2d");
}

/**
 * @brief Sample a LevelSet2d into a closed polygon with num_samples vertices.
 */
[[nodiscard]] inline Polygon2d to_polygon(const LevelSet2d& level_set,
                                          std::size_t num_samples = 128) {
  return std::visit(
      [num_samples](const auto& shape) -> Polygon2d {
        using T = std::decay_t<decltype(shape)>;
        if constexpr (std::is_same_v<T, Polygon2d>) {
          return shape;
        }
        if constexpr (std::is_same_v<T, Circle2d>) {
          Polygon2d out;
          out.vertices.reserve(num_samples);
          for (std::size_t i = 0; i < num_samples; ++i) {
            const double t = 2.0 * std::numbers::pi * static_cast<double>(i) /
                             static_cast<double>(num_samples);
            out.vertices.push_back(shape.center +
                                   shape.radius *
                                       Point2d(std::cos(t), std::sin(t)));
          }
          return out;
        }
        if constexpr (std::is_same_v<T, Ellipse2d>) {
          Polygon2d out;
          out.vertices.reserve(num_samples);
          for (std::size_t i = 0; i < num_samples; ++i) {
            const double t = 2.0 * std::numbers::pi * static_cast<double>(i) /
                             static_cast<double>(num_samples);
            out.vertices.push_back(shape.center +
                                   Point2d(shape.semi_axis_0 * std::cos(t),
                                           shape.semi_axis_1 * std::sin(t)));
          }
          return out;
        }
        if constexpr (std::is_same_v<T, Superellipse2d>) {
          Polygon2d out;
          out.vertices.reserve(num_samples);
          const double p = shape.exponent_p;
          for (std::size_t i = 0; i < num_samples; ++i) {
            const double t = 2.0 * std::numbers::pi * static_cast<double>(i) /
                             static_cast<double>(num_samples);
            const double c = std::cos(t);
            const double s = std::sin(t);
            const double r = std::pow(
                std::pow(std::abs(c), p) + std::pow(std::abs(s), p), -1.0 / p);
            out.vertices.push_back(
                shape.center +
                Point2d(shape.semi_axis_0 * r * c, shape.semi_axis_1 * r * s));
          }
          return out;
        }
        return Polygon2d{};
      },
      level_set);
}

/**
 * @brief The indifference curve through a reference point in 1D: the points
 * as far from the ideal as the reference point is.
 *
 * The curve is built from the distance itself. Every loss function falls as
 * distance grows, so the points with the same utility as the reference point
 * are the points at the same distance, and no loss value is computed. The
 * loss settings are still checked, so a bad setting is an error.
 *
 * @param ideal_point     Voter's ideal point (dimension 1).
 * @param reference_point Reference point (status quo / seat), dimension 1.
 * @param loss_config     Loss settings (checked, not used for the points).
 * @param distance_config Distance settings (salience_weights.size() must be
 *                        1; the weight must be finite and > 0).
 * @return 2 points, the reference point and its mirror image about the
 * ideal, in increasing order; or 1 point when the reference point is the
 * ideal.
 * @throws std::invalid_argument for wrong dimensions, non-finite
 * coordinates, or loss or distance settings that are not valid.
 */
[[nodiscard]] inline std::vector<PointNd> ic_interval_1d(
    const PointNd& ideal_point, const PointNd& reference_point,
    const LossConfig& loss_config, const DistanceConfig& distance_config) {
  if (ideal_point.size() != 1 || reference_point.size() != 1) {
    throw std::invalid_argument(
        "ic_interval_1d: ideal_point and reference_point must have dimension "
        "1");
  }
  if (distance_config.salience_weights.size() != 1u) {
    throw std::invalid_argument(
        "ic_interval_1d: salience_weights must have size 1");
  }
  loss::validate_loss_config(loss_config, "ic_interval_1d");
  detail::require_shape_weight_1d(distance_config.salience_weights[0],
                                  "ic_interval_1d");
  // Checks the coordinates and the distance settings (type, order_p). In 1D
  // every metric gives weight * |reference - ideal|, so the half-width in
  // coordinates is |reference - ideal| and needs no division by the weight.
  (void)distance::calculate_distance(
      ideal_point, reference_point, distance_config.distance_type,
      distance_config.order_p, distance_config.salience_weights);
  const double half = std::abs(reference_point(0) - ideal_point(0));
  if (half <= 0) {
    PointNd one(1);
    one(0) = ideal_point(0);
    return {one};
  }
  PointNd a(1), b(1);
  a(0) = ideal_point(0) - half;
  b(0) = ideal_point(0) + half;
  return {a, b};
}

/**
 * @brief The indifference curve through a reference point (e.g. status quo
 * or seat position) in 2D, sampled as a polygon.
 *
 * The curve is the set of points at the same weighted distance from the
 * ideal as the reference point, built from that distance directly. Every
 * loss function falls as distance grows, so no loss value is computed, and
 * the curve is exact however far away the reference point is. The loss
 * settings are still checked, so a bad setting is an error. When the
 * reference point is the ideal, every vertex is the ideal point.
 *
 * @param ideal_point     Voter's ideal point (2D).
 * @param sq_point        Reference point (status quo / seat position) (2D).
 * @param loss_config     Loss settings (checked, not used for the shape).
 * @param distance_config Distance metric configuration
 *                        (salience_weights.size() must be 2; both weights
 *                        finite and > 0).
 * @param num_samples     Boundary samples for smooth shapes (>= 3).
 *                        Ignored for polygon shapes (exact 4 vertices).
 * @return Polygon2d with the sampled boundary vertices.
 * @throws std::invalid_argument for the wrong number of weights,
 * num_samples < 3, non-finite coordinates, or loss or distance settings that
 * are not valid.
 */
[[nodiscard]] inline Polygon2d ic_polygon_2d(
    const Point2d& ideal_point, const Point2d& sq_point,
    const LossConfig& loss_config, const DistanceConfig& distance_config,
    std::size_t num_samples = 64) {
  if (distance_config.salience_weights.size() != 2u) {
    throw std::invalid_argument(
        "ic_polygon_2d: salience_weights must have size 2");
  }
  if (num_samples < 3) {
    throw std::invalid_argument("ic_polygon_2d: num_samples must be >= 3");
  }
  loss::validate_loss_config(loss_config, "ic_polygon_2d");
  detail::require_shape_weights_2d(distance_config.salience_weights,
                                   "ic_polygon_2d");
  const double d = distance::calculate_distance(
      ideal_point, sq_point, distance_config.distance_type,
      distance_config.order_p, distance_config.salience_weights);
  return to_polygon(detail::level_set_at_distance_2d(
                        ideal_point, d, distance_config.distance_type,
                        distance_config.order_p,
                        distance_config.salience_weights, "ic_polygon_2d"),
                    num_samples);
}

}  // namespace socialchoicelab::preference::indifference
