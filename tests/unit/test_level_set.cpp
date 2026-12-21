// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "socialchoicelab/core/types.h"
#include "socialchoicelab/preference/distance/distance_functions.h"
#include "socialchoicelab/preference/indifference/level_set.h"
#include "socialchoicelab/preference/loss/loss_functions.h"

using socialchoicelab::core::types::Point2d;
using socialchoicelab::core::types::PointNd;
using socialchoicelab::preference::distance::calculate_distance;
using socialchoicelab::preference::distance::DistanceType;
using socialchoicelab::preference::indifference::Circle2d;
using socialchoicelab::preference::indifference::DistanceConfig;
using socialchoicelab::preference::indifference::Ellipse2d;
using socialchoicelab::preference::indifference::ic_interval_1d;
using socialchoicelab::preference::indifference::ic_polygon_2d;
using socialchoicelab::preference::indifference::level_set_1d;
using socialchoicelab::preference::indifference::level_set_2d;
using socialchoicelab::preference::indifference::LevelSet2d;
using socialchoicelab::preference::indifference::LossConfig;
using socialchoicelab::preference::indifference::Polygon2d;
using socialchoicelab::preference::indifference::Superellipse2d;
using socialchoicelab::preference::indifference::to_polygon;
using socialchoicelab::preference::loss::distance_to_utility;
using socialchoicelab::preference::loss::LossFunctionType;

TEST(LevelSet1d, TwoPointsSymmetric) {
  PointNd ideal(1);
  ideal(0) = 5.0;
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  loss.sensitivity = 1.0;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  dist.salience_weights = {1.0};
  double level = -4.0;  // u = -d^2 => d = 2
  auto pts = level_set_1d(ideal, level, loss, dist);
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_DOUBLE_EQ(pts[0](0), 3.0);
  EXPECT_DOUBLE_EQ(pts[1](0), 7.0);
}

TEST(LevelSet1d, OnePointAtIdeal) {
  PointNd ideal(1);
  ideal(0) = 0.0;
  LossConfig loss;
  loss.loss_type = LossFunctionType::LINEAR;
  DistanceConfig dist;
  dist.salience_weights = {1.0};
  double level = 0.0;  // max utility at d=0
  auto pts = level_set_1d(ideal, level, loss, dist);
  ASSERT_EQ(pts.size(), 1u);
  EXPECT_DOUBLE_EQ(pts[0](0), 0.0);
}

TEST(LevelSet1d, EmptyWhenLevelUnreachable) {
  PointNd ideal(1);
  ideal(0) = 0.0;
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.salience_weights = {1.0};
  double level = 1.0;  // above max utility 0
  auto pts = level_set_1d(ideal, level, loss, dist);
  EXPECT_TRUE(pts.empty());
}

TEST(LevelSet2d, EuclideanEqualWeightsReturnsCircle) {
  Point2d ideal(0.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  loss.sensitivity = 1.0;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  dist.salience_weights = {1.0, 1.0};
  double level = -1.0;  // d = 1
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  ASSERT_TRUE(std::holds_alternative<Circle2d>(ls));
  const auto& c = std::get<Circle2d>(ls);
  EXPECT_DOUBLE_EQ(c.center(0), 0.0);
  EXPECT_DOUBLE_EQ(c.center(1), 0.0);
  EXPECT_DOUBLE_EQ(c.radius, 1.0);
}

TEST(LevelSet2d, EuclideanUnequalWeightsReturnsEllipse) {
  Point2d ideal(0.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  dist.salience_weights = {2.0, 1.0};  // r/w0 = r/2, r/w1 = r
  double level = -4.0;  // d = 2 => semi_axis_0 = 1, semi_axis_1 = 2
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  ASSERT_TRUE(std::holds_alternative<Ellipse2d>(ls));
  const auto& e = std::get<Ellipse2d>(ls);
  EXPECT_DOUBLE_EQ(e.semi_axis_0, 1.0);
  EXPECT_DOUBLE_EQ(e.semi_axis_1, 2.0);
}

TEST(LevelSet2d, ManhattanReturnsPolygonFourVertices) {
  Point2d ideal(0.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::LINEAR;
  loss.sensitivity = 1.0;
  DistanceConfig dist;
  dist.distance_type = DistanceType::MANHATTAN;
  dist.salience_weights = {1.0, 1.0};
  double level = -2.0;  // d = 2
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  ASSERT_TRUE(std::holds_alternative<Polygon2d>(ls));
  const auto& p = std::get<Polygon2d>(ls);
  ASSERT_EQ(p.vertices.size(), 4u);
  EXPECT_DOUBLE_EQ(p.vertices[0](0), 2.0);
  EXPECT_DOUBLE_EQ(p.vertices[0](1), 0.0);
  EXPECT_DOUBLE_EQ(p.vertices[1](0), 0.0);
  EXPECT_DOUBLE_EQ(p.vertices[1](1), 2.0);
}

TEST(LevelSet2d, ChebyshevReturnsPolygonFourVertices) {
  Point2d ideal(0.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::LINEAR;
  DistanceConfig dist;
  dist.distance_type = DistanceType::CHEBYSHEV;
  dist.salience_weights = {1.0, 1.0};
  double level = -1.0;  // d = 1 => square ±1
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  ASSERT_TRUE(std::holds_alternative<Polygon2d>(ls));
  const auto& poly = std::get<Polygon2d>(ls);
  ASSERT_EQ(poly.vertices.size(), 4u);
  EXPECT_DOUBLE_EQ(poly.vertices[0](0), 1.0);
  EXPECT_DOUBLE_EQ(poly.vertices[0](1), 1.0);
}

TEST(LevelSet2d, MinkowskiMiddlePReturnsSuperellipse) {
  Point2d ideal(0.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::MINKOWSKI;
  dist.order_p = 3.0;
  dist.salience_weights = {1.0, 1.0};
  double level = -1.0;
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  ASSERT_TRUE(std::holds_alternative<Superellipse2d>(ls));
  const auto& s = std::get<Superellipse2d>(ls);
  EXPECT_DOUBLE_EQ(s.exponent_p, 3.0);
  EXPECT_DOUBLE_EQ(s.semi_axis_0, 1.0);
  EXPECT_DOUBLE_EQ(s.semi_axis_1, 1.0);
}

TEST(LevelSet2d, CirclePointsOnCurve) {
  Point2d ideal(1.0, 2.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  dist.salience_weights = {1.0, 1.0};
  double level = -9.0;  // d = 3
  LevelSet2d ls = level_set_2d(ideal, level, loss, dist);
  Polygon2d poly = to_polygon(ls, 64);
  ASSERT_EQ(poly.vertices.size(), 64u);
  std::vector<double> w = {1.0, 1.0};
  for (const auto& pt : poly.vertices) {
    double d = calculate_distance(ideal, pt, DistanceType::EUCLIDEAN, 2.0, w);
    EXPECT_NEAR(d, 3.0, 1e-10);
    double u = distance_to_utility(d, loss);
    EXPECT_NEAR(u, level, 1e-10);
  }
}

TEST(LevelSet2d, InvalidDimensionThrows) {
  PointNd ideal_2d_wrong(2);
  ideal_2d_wrong(0) = 0.0;
  ideal_2d_wrong(1) = 0.0;
  LossConfig loss;
  DistanceConfig dist;
  dist.salience_weights = {1.0};
  EXPECT_THROW((void)level_set_1d(ideal_2d_wrong, 0.0, loss, dist),
               std::invalid_argument);
  Point2d ideal_2d(0.0, 0.0);
  dist.salience_weights = {1.0};  // size 1, but level_set_2d requires size 2
  EXPECT_THROW((void)level_set_2d(ideal_2d, 0.0, loss, dist),
               std::invalid_argument);
}

// --- Equal non-unit salience weights (review finding S02a-001) ---
//
// r is the weighted distance, so the level set's semi-axes are r / w. Before
// the fix the equal-weights Euclidean branch returned a circle of radius r,
// so weights (2, 2) gave a curve twice the true size and (0.5, 0.5) half.

TEST(LevelSet2d, EqualNonUnitWeightsCircleRadiusIsROverW) {
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  for (double w : {2.0, 0.5}) {
    dist.salience_weights = {w, w};
    // u = -d^2 = -4 -> weighted distance d = 2 -> radius 2 / w.
    LevelSet2d ls = level_set_2d(Point2d(0.0, 0.0), -4.0, loss, dist);
    ASSERT_TRUE(std::holds_alternative<Circle2d>(ls)) << "w = " << w;
    EXPECT_DOUBLE_EQ(std::get<Circle2d>(ls).radius, 2.0 / w) << "w = " << w;
  }
}

// For every distance type and for equal non-unit and unequal weights, the IC
// through sq has every vertex at weighted distance d(ideal, sq), and the
// vertex at parameter angle 0 is sq itself (sq lies on the +x axis).
TEST(LevelSet2d, IcPolygonVerticesAtWeightedDistanceForAllMetrics) {
  struct Metric {
    DistanceType type;
    double p;
    bool vertex0_is_sq;  // Chebyshev's first vertex is a corner, not sq.
  };
  const Metric metrics[] = {{DistanceType::EUCLIDEAN, 2.0, true},
                            {DistanceType::MANHATTAN, 1.0, true},
                            {DistanceType::CHEBYSHEV, 1.0, false},
                            {DistanceType::MINKOWSKI, 3.0, true}};
  const std::vector<std::vector<double>> weight_sets = {
    {2.0, 2.0}, {0.5, 0.5}, {2.0, 0.5}};
  const Point2d ideal(0.0, 0.0);
  const Point2d sq(1.0, 0.0);
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  for (const auto& m : metrics) {
    for (const auto& w : weight_sets) {
      DistanceConfig dist;
      dist.distance_type = m.type;
      dist.order_p = m.p;
      dist.salience_weights = w;
      const double r = calculate_distance(ideal, sq, m.type, m.p, w);
      Polygon2d poly = ic_polygon_2d(ideal, sq, loss, dist, 64);
      ASSERT_FALSE(poly.vertices.empty());
      const std::string ctx =
          "type " + std::to_string(static_cast<int>(m.type)) + ", w = (" +
          std::to_string(w[0]) + ", " + std::to_string(w[1]) + ")";
      for (const auto& v : poly.vertices) {
        EXPECT_NEAR(calculate_distance(ideal, v, m.type, m.p, w), r, 1e-9)
            << ctx;
      }
      if (m.vertex0_is_sq) {
        EXPECT_NEAR(poly.vertices[0](0), sq(0), 1e-9) << ctx;
        EXPECT_NEAR(poly.vertices[0](1), sq(1), 1e-9) << ctx;
      }
    }
  }
}

// --- Zero / negative / non-finite weights (review finding S02b-003) ---

TEST(LevelSet2d, NonPositiveOrNonFiniteWeightThrowsWithMessage) {
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  for (const auto& w : std::vector<std::vector<double>>{
         {0.0, 1.0}, {1.0, 0.0}, {-1.0, 1.0}, {nan, 1.0}, {1.0, inf}}) {
    dist.salience_weights = w;
    try {
      (void)level_set_2d(Point2d(0.0, 0.0), -1.0, loss, dist);
      ADD_FAILURE() << "level_set_2d accepted weights (" << w[0] << ", " << w[1]
                    << ")";
    } catch (const std::invalid_argument& e) {
      const std::string msg = e.what();
      EXPECT_NE(msg.find("level_set_2d: salience_weights["), std::string::npos)
          << msg;
      EXPECT_NE(msg.find("finite and > 0"), std::string::npos) << msg;
    }
    EXPECT_THROW(
        (void)ic_polygon_2d(Point2d(0.0, 0.0), Point2d(1.0, 0.0), loss, dist),
        std::invalid_argument);
  }
}

TEST(LevelSet2d, SemiAxisOverflowThrows) {
  // A tiny positive weight passes the weight check, but r / w overflows.
  LossConfig loss;
  loss.loss_type = LossFunctionType::QUADRATIC;
  DistanceConfig dist;
  dist.distance_type = DistanceType::EUCLIDEAN;
  dist.salience_weights = {1e-310, 1.0};
  try {
    (void)level_set_2d(Point2d(0.0, 0.0), -1.0, loss, dist);
    ADD_FAILURE() << "level_set_2d accepted a semi-axis that overflows";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find("too large to represent"),
              std::string::npos)
        << e.what();
  }
}

// ---------------------------------------------------------------------------
// Fix package F09: curves built from distance, settings checked first,
// Gaussian precision (review findings S02a-004, -005, -007, -010, -019;
// S04a-004, -005, -009).
// ---------------------------------------------------------------------------

namespace {

LossConfig make_loss(LossFunctionType type, double sensitivity = 1.0,
                     double max_loss = 1.0, double steepness = 1.0) {
  LossConfig cfg;
  cfg.loss_type = type;
  cfg.sensitivity = sensitivity;
  cfg.max_loss = max_loss;
  cfg.steepness = steepness;
  return cfg;
}

DistanceConfig make_dist(DistanceType type, std::vector<double> weights,
                         double order_p = 2.0) {
  DistanceConfig cfg;
  cfg.distance_type = type;
  cfg.order_p = order_p;
  cfg.salience_weights = std::move(weights);
  return cfg;
}

PointNd point_1d(double x) {
  PointNd p(1);
  p(0) = x;
  return p;
}

// The message of the std::invalid_argument that fn throws, or "" if it does
// not throw one.
template <typename Fn>
std::string invalid_argument_message(Fn fn) {
  try {
    fn();
  } catch (const std::invalid_argument& e) {
    return e.what();
  }
  return "";
}

// Twice the signed area of a polygon (shoelace); positive = counter-clockwise.
double twice_signed_area(const Polygon2d& poly) {
  double sum = 0.0;
  const std::size_t n = poly.vertices.size();
  for (std::size_t i = 0; i < n; ++i) {
    const Point2d& a = poly.vertices[i];
    const Point2d& b = poly.vertices[(i + 1) % n];
    sum += a(0) * b(1) - b(0) * a(1);
  }
  return sum;
}

}  // namespace

static const LossFunctionType kAllLossTypes[] = {LossFunctionType::LINEAR,
                                                 LossFunctionType::QUADRATIC,
                                                 LossFunctionType::GAUSSIAN};

// --- level_set_1d ---

TEST(LevelSet1d, WeightScalesTheHalfWidth) {
  // Quadratic, level -4 => weighted distance 2; half-width = 2 / weight.
  const LossConfig loss = make_loss(LossFunctionType::QUADRATIC);
  auto pts = level_set_1d(point_1d(5.0), -4.0, loss,
                          make_dist(DistanceType::EUCLIDEAN, {2.0}));
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_DOUBLE_EQ(pts[0](0), 4.0);
  EXPECT_DOUBLE_EQ(pts[1](0), 6.0);

  pts = level_set_1d(point_1d(5.0), -4.0, loss,
                     make_dist(DistanceType::EUCLIDEAN, {0.5}));
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_DOUBLE_EQ(pts[0](0), 1.0);
  EXPECT_DOUBLE_EQ(pts[1](0), 9.0);
}

TEST(LevelSet1d, InvalidLossSettingsThrowInsteadOfReturningEmpty) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0});
  const PointNd ideal = point_1d(0.0);
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  // Negative sensitivity (was: empty result).
  EXPECT_EQ(invalid_argument_message([&] {
              (void)level_set_1d(
                  ideal, -1.0, make_loss(LossFunctionType::LINEAR, -1.0), dist);
            }),
            "level_set_1d: sensitivity is -1, but linear loss needs a "
            "sensitivity that is finite and greater than 0.");
  EXPECT_THROW(
      (void)level_set_1d(ideal, -1.0,
                         make_loss(LossFunctionType::QUADRATIC, 0.0), dist),
      std::invalid_argument);
  // Unknown loss type (was: empty result).
  EXPECT_THROW(
      (void)level_set_1d(ideal, -1.0,
                         make_loss(static_cast<LossFunctionType>(42)), dist),
      std::invalid_argument);
  // Bad Gaussian settings.
  EXPECT_THROW(
      (void)level_set_1d(
          ideal, -0.5, make_loss(LossFunctionType::GAUSSIAN, 1.0, -1.0), dist),
      std::invalid_argument);
  EXPECT_THROW((void)level_set_1d(
                   ideal, -0.5,
                   make_loss(LossFunctionType::GAUSSIAN, 1.0, 1.0, 0.0), dist),
               std::invalid_argument);
  // Level that is not a finite number (was: empty result).
  for (double bad : {nan, inf, -inf}) {
    const std::string msg = invalid_argument_message([&] {
      (void)level_set_1d(ideal, bad, make_loss(LossFunctionType::LINEAR), dist);
    });
    EXPECT_NE(msg.find("level_set_1d: utility_level is "), std::string::npos)
        << msg;
    EXPECT_NE(msg.find("must be a finite number"), std::string::npos) << msg;
  }
}

TEST(LevelSet1d, BadWeightOrDimensionThrows) {
  const LossConfig loss = make_loss(LossFunctionType::QUADRATIC);
  const PointNd ideal = point_1d(0.0);
  const double inf = std::numeric_limits<double>::infinity();
  // Wrong number of weights.
  EXPECT_THROW(
      (void)level_set_1d(ideal, -1.0, loss,
                         make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0})),
      std::invalid_argument);
  // Ideal point that is not 1D.
  PointNd ideal2(2);
  ideal2 << 0.0, 0.0;
  EXPECT_THROW((void)level_set_1d(ideal2, -1.0, loss,
                                  make_dist(DistanceType::EUCLIDEAN, {1.0})),
               std::invalid_argument);
  // Weight that is not finite and > 0, also when the level is unreachable.
  for (double w : {0.0, -1.0, inf}) {
    for (double level : {-1.0, 1.0}) {
      const std::string msg = invalid_argument_message([&] {
        (void)level_set_1d(ideal, level, loss,
                           make_dist(DistanceType::EUCLIDEAN, {w}));
      });
      EXPECT_NE(msg.find("level_set_1d: the salience weight is "),
                std::string::npos)
          << "w = " << w << ": " << msg;
    }
  }
}

TEST(LevelSet1d, UnreachableLevelIsEmptyForEveryLossType) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0});
  const PointNd ideal = point_1d(0.0);
  for (LossFunctionType type : kAllLossTypes) {
    EXPECT_TRUE(level_set_1d(ideal, 1.0, make_loss(type), dist).empty())
        << "type " << static_cast<int>(type);
    EXPECT_TRUE(level_set_1d(ideal, 1e-300, make_loss(type), dist).empty())
        << "type " << static_cast<int>(type);
  }
  // Gaussian utility approaches -max_loss and never reaches it.
  const LossConfig gaussian = make_loss(LossFunctionType::GAUSSIAN, 1.0, 2.0);
  EXPECT_TRUE(level_set_1d(ideal, -2.0, gaussian, dist).empty());
  EXPECT_TRUE(level_set_1d(ideal, -3.0, gaussian, dist).empty());
  EXPECT_EQ(level_set_1d(ideal, -1.999, gaussian, dist).size(), 2u);
}

TEST(LevelSet1d, LevelOfADistanceGivesThatDistanceBack) {
  // For each loss type: the level set at u(d) is ideal ± d.
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0});
  const PointNd ideal = point_1d(1.0);
  const LossConfig configs[] = {
    make_loss(LossFunctionType::LINEAR, 2.0),
    make_loss(LossFunctionType::QUADRATIC, 0.5),
    make_loss(LossFunctionType::GAUSSIAN, 1.0, 2.0, 0.5)};
  // 1e-6 is the precision case: the Gaussian level is -1e-12, where
  // log(1 + level / max_loss) loses digits and log1p does not.
  for (const LossConfig& loss : configs) {
    for (double d : {1e-6, 0.5, 1.0, 3.0}) {
      const double level = distance_to_utility(d, loss);
      auto pts = level_set_1d(ideal, level, loss, dist);
      ASSERT_EQ(pts.size(), 2u);
      const std::string ctx = "type " +
                              std::to_string(static_cast<int>(loss.loss_type)) +
                              ", d = " + std::to_string(d);
      EXPECT_NEAR(1.0 - pts[0](0), d, d * 1e-9) << ctx;
      EXPECT_NEAR(pts[1](0) - 1.0, d, d * 1e-9) << ctx;
    }
  }
}

// --- level_set_2d ---

TEST(LevelSet2d, LinearAndGaussianRadius) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0});
  const Point2d ideal(1.0, -2.0);
  // Linear, sensitivity 2, level -3 => radius 1.5.
  LevelSet2d ls =
      level_set_2d(ideal, -3.0, make_loss(LossFunctionType::LINEAR, 2.0), dist);
  ASSERT_TRUE(std::holds_alternative<Circle2d>(ls));
  EXPECT_DOUBLE_EQ(std::get<Circle2d>(ls).radius, 1.5);
  EXPECT_DOUBLE_EQ(std::get<Circle2d>(ls).center(0), 1.0);
  EXPECT_DOUBLE_EQ(std::get<Circle2d>(ls).center(1), -2.0);

  // Gaussian, max_loss 2, steepness 0.5: the level of distance 1.25 gives a
  // circle of radius 1.25.
  const LossConfig gaussian =
      make_loss(LossFunctionType::GAUSSIAN, 1.0, 2.0, 0.5);
  ls = level_set_2d(ideal, distance_to_utility(1.25, gaussian), gaussian, dist);
  ASSERT_TRUE(std::holds_alternative<Circle2d>(ls));
  EXPECT_NEAR(std::get<Circle2d>(ls).radius, 1.25, 1e-12);
}

TEST(LevelSet2d, UnreachableLevelThrowsWithMessage) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0});
  const Point2d ideal(0.0, 0.0);
  EXPECT_EQ(invalid_argument_message([&] {
              (void)level_set_2d(ideal, 1.0,
                                 make_loss(LossFunctionType::QUADRATIC), dist);
            }),
            "level_set_2d: no point has utility 1. Utility is 0 at the ideal "
            "point and negative everywhere else. Use a utility_level that is "
            "at most 0.");
  EXPECT_EQ(invalid_argument_message([&] {
              (void)level_set_2d(
                  ideal, -2.0, make_loss(LossFunctionType::GAUSSIAN, 1.0, 2.0),
                  dist);
            }),
            "level_set_2d: no point has utility -2. Utility is 0 at the ideal "
            "point and negative everywhere else, and with Gaussian loss and "
            "max_loss 2 it stays above -2. Use a utility_level that is at "
            "most 0 and greater than -2.");
}

TEST(LevelSet2d, SettingsAreCheckedBeforeReachability) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0});
  const Point2d ideal(0.0, 0.0);
  // Review finding S02a-019: max_loss -1 with level -0.5 used to report an
  // unreachable level instead of the bad max_loss.
  EXPECT_EQ(invalid_argument_message([&] {
              (void)level_set_2d(
                  ideal, -0.5, make_loss(LossFunctionType::GAUSSIAN, 1.0, -1.0),
                  dist);
            }),
            "level_set_2d: max_loss is -1, but Gaussian loss needs a max_loss "
            "that is finite and greater than 0.");
  // A bad sensitivity is reported even when the level is also unreachable.
  EXPECT_EQ(invalid_argument_message([&] {
              (void)level_set_2d(
                  ideal, 1.0, make_loss(LossFunctionType::LINEAR, -1.0), dist);
            }),
            "level_set_2d: sensitivity is -1, but linear loss needs a "
            "sensitivity that is finite and greater than 0.");
  const std::string msg = invalid_argument_message([&] {
    (void)level_set_2d(ideal, std::numeric_limits<double>::quiet_NaN(),
                       make_loss(LossFunctionType::LINEAR), dist);
  });
  EXPECT_NE(msg.find("level_set_2d: utility_level is "), std::string::npos)
      << msg;
}

TEST(LevelSet2d, LevelZeroGivesADegenerateShapeAtTheIdeal) {
  const Point2d ideal(3.0, 4.0);
  const LossConfig loss = make_loss(LossFunctionType::LINEAR);
  LevelSet2d ls = level_set_2d(ideal, 0.0, loss,
                               make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0}));
  ASSERT_TRUE(std::holds_alternative<Circle2d>(ls));
  EXPECT_DOUBLE_EQ(std::get<Circle2d>(ls).radius, 0.0);

  ls = level_set_2d(ideal, 0.0, loss,
                    make_dist(DistanceType::MANHATTAN, {1.0, 1.0}));
  ASSERT_TRUE(std::holds_alternative<Polygon2d>(ls));
  for (const Point2d& v : std::get<Polygon2d>(ls).vertices) {
    EXPECT_DOUBLE_EQ(v(0), 3.0);
    EXPECT_DOUBLE_EQ(v(1), 4.0);
  }
}

TEST(LevelSet2d, ManhattanAndChebyshevCornersAndOrientation) {
  // Linear, level -2 => weighted distance 2. Weights (2, 0.5) => semi-axes
  // 1 and 4. Ideal (1, -1).
  const Point2d ideal(1.0, -1.0);
  const LossConfig loss = make_loss(LossFunctionType::LINEAR);

  LevelSet2d ls = level_set_2d(ideal, -2.0, loss,
                               make_dist(DistanceType::MANHATTAN, {2.0, 0.5}));
  ASSERT_TRUE(std::holds_alternative<Polygon2d>(ls));
  const Polygon2d diamond = std::get<Polygon2d>(ls);
  const double diamond_expected[4][2] = {
    {2.0, -1.0}, {1.0, 3.0}, {0.0, -1.0}, {1.0, -5.0}};
  ASSERT_EQ(diamond.vertices.size(), 4u);
  for (int i = 0; i < 4; ++i) {
    EXPECT_DOUBLE_EQ(diamond.vertices[i](0), diamond_expected[i][0]) << i;
    EXPECT_DOUBLE_EQ(diamond.vertices[i](1), diamond_expected[i][1]) << i;
  }
  // Counter-clockwise, area 2 * 1 * 4 = 8 (a bow-tie would give 0).
  EXPECT_DOUBLE_EQ(twice_signed_area(diamond), 16.0);

  ls = level_set_2d(ideal, -2.0, loss,
                    make_dist(DistanceType::CHEBYSHEV, {2.0, 0.5}));
  ASSERT_TRUE(std::holds_alternative<Polygon2d>(ls));
  const Polygon2d box = std::get<Polygon2d>(ls);
  const double box_expected[4][2] = {
    {2.0, 3.0}, {0.0, 3.0}, {0.0, -5.0}, {2.0, -5.0}};
  ASSERT_EQ(box.vertices.size(), 4u);
  for (int i = 0; i < 4; ++i) {
    EXPECT_DOUBLE_EQ(box.vertices[i](0), box_expected[i][0]) << i;
    EXPECT_DOUBLE_EQ(box.vertices[i](1), box_expected[i][1]) << i;
  }
  // Counter-clockwise, area 4 * 1 * 4 = 16.
  EXPECT_DOUBLE_EQ(twice_signed_area(box), 32.0);
}

TEST(LevelSet2d, MinkowskiOrderBelowOneOrNotFiniteThrows) {
  const LossConfig loss = make_loss(LossFunctionType::LINEAR);
  for (double p : {0.5, 0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
                   std::numeric_limits<double>::infinity()}) {
    const std::string msg = invalid_argument_message([&] {
      (void)level_set_2d(Point2d(0.0, 0.0), -1.0, loss,
                         make_dist(DistanceType::MINKOWSKI, {1.0, 1.0}, p));
    });
    EXPECT_NE(
        msg.find("level_set_2d: Minkowski order_p must be finite and >= 1"),
        std::string::npos)
        << "p = " << p << ": " << msg;
  }
}

// --- ic_polygon_2d ---

// Review finding S02a-004: with Gaussian loss the curve used to fail for a
// reference point more than about 6 units away (βd² > ~37.4), lose accuracy
// before that, and collapse to radius 0 for a point 1e-9 away.
TEST(IcPolygon2d, GaussianCurveIsExactNearAndFar) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0});
  const LossConfig gaussian = make_loss(LossFunctionType::GAUSSIAN);
  const Point2d ideal(0.0, 0.0);
  // βd² = 1e-18, 1, 30, 36, 38.44, 40, 49, 10000.
  for (double d :
       {1e-9, 1.0, std::sqrt(30.0), 6.0, 6.2, std::sqrt(40.0), 7.0, 100.0}) {
    Polygon2d poly;
    ASSERT_NO_THROW(poly =
                        ic_polygon_2d(ideal, Point2d(d, 0.0), gaussian, dist))
        << "d = " << d;
    ASSERT_EQ(poly.vertices.size(), 64u);
    EXPECT_DOUBLE_EQ(poly.vertices[0](0), d);
    EXPECT_DOUBLE_EQ(poly.vertices[0](1), 0.0);
    for (const Point2d& v : poly.vertices) {
      EXPECT_NEAR(calculate_distance(ideal, v, DistanceType::EUCLIDEAN, 2.0,
                                     dist.salience_weights),
                  d, d * 1e-12)
          << "d = " << d;
    }
  }
}

TEST(IcPolygon2d, EveryVertexIsAtTheReferenceDistanceForEveryLossAndMetric) {
  struct Metric {
    DistanceType type;
    double p;
  };
  const Metric metrics[] = {{DistanceType::EUCLIDEAN, 2.0},
                            {DistanceType::MANHATTAN, 1.0},
                            {DistanceType::CHEBYSHEV, 1.0},
                            {DistanceType::MINKOWSKI, 3.0}};
  const std::vector<std::vector<double>> weight_sets = {
    {1.0, 1.0}, {2.0, 2.0}, {2.0, 0.5}};
  const Point2d ideal(1.0, -2.0);
  const Point2d sq(8.0, 1.0);  // about 7.6 away: beyond the old Gaussian limit
  for (LossFunctionType loss_type : kAllLossTypes) {
    for (const Metric& m : metrics) {
      for (const auto& w : weight_sets) {
        const DistanceConfig dist = make_dist(m.type, w, m.p);
        const double r = calculate_distance(ideal, sq, m.type, m.p, w);
        const Polygon2d poly =
            ic_polygon_2d(ideal, sq, make_loss(loss_type), dist, 64);
        ASSERT_FALSE(poly.vertices.empty());
        for (const Point2d& v : poly.vertices) {
          EXPECT_NEAR(calculate_distance(ideal, v, m.type, m.p, w), r, r * 1e-9)
              << "loss " << static_cast<int>(loss_type) << ", metric "
              << static_cast<int>(m.type) << ", w = (" << w[0] << ", " << w[1]
              << ")";
        }
      }
    }
  }
}

TEST(IcPolygon2d, TheCurveDoesNotDependOnTheLossType) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {2.0, 0.5});
  const Point2d ideal(0.5, 0.25);
  const Point2d sq(3.0, -1.0);
  const Polygon2d reference =
      ic_polygon_2d(ideal, sq, make_loss(LossFunctionType::LINEAR), dist, 32);
  for (LossFunctionType loss_type : kAllLossTypes) {
    const Polygon2d poly =
        ic_polygon_2d(ideal, sq, make_loss(loss_type, 3.0, 2.0, 0.5), dist, 32);
    ASSERT_EQ(poly.vertices.size(), reference.vertices.size());
    for (std::size_t i = 0; i < poly.vertices.size(); ++i) {
      EXPECT_EQ(poly.vertices[i](0), reference.vertices[i](0));
      EXPECT_EQ(poly.vertices[i](1), reference.vertices[i](1));
    }
  }
}

TEST(IcPolygon2d, ReferenceAtTheIdealGivesEveryVertexAtTheIdeal) {
  const Point2d ideal(2.0, 3.0);
  const Polygon2d poly =
      ic_polygon_2d(ideal, ideal, make_loss(LossFunctionType::GAUSSIAN),
                    make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0}), 16);
  ASSERT_EQ(poly.vertices.size(), 16u);
  for (const Point2d& v : poly.vertices) {
    EXPECT_DOUBLE_EQ(v(0), 2.0);
    EXPECT_DOUBLE_EQ(v(1), 3.0);
  }
}

TEST(IcPolygon2d, InvalidArgumentsThrow) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0});
  const LossConfig loss = make_loss(LossFunctionType::QUADRATIC);
  const Point2d ideal(0.0, 0.0);
  const Point2d sq(1.0, 0.0);
  // Wrong number of weights.
  EXPECT_THROW((void)ic_polygon_2d(ideal, sq, loss,
                                   make_dist(DistanceType::EUCLIDEAN, {1.0})),
               std::invalid_argument);
  // Too few samples.
  EXPECT_THROW((void)ic_polygon_2d(ideal, sq, loss, dist, 2),
               std::invalid_argument);
  // The loss settings do not shape the curve, but a bad one is still an error.
  EXPECT_EQ(invalid_argument_message([&] {
              (void)ic_polygon_2d(
                  ideal, sq, make_loss(LossFunctionType::LINEAR, -1.0), dist);
            }),
            "ic_polygon_2d: sensitivity is -1, but linear loss needs a "
            "sensitivity that is finite and greater than 0.");
  EXPECT_THROW(
      (void)ic_polygon_2d(
          ideal, sq, make_loss(LossFunctionType::GAUSSIAN, 1.0, 0.0), dist),
      std::invalid_argument);
  EXPECT_THROW(
      (void)ic_polygon_2d(ideal, sq,
                          make_loss(static_cast<LossFunctionType>(42)), dist),
      std::invalid_argument);
  // Bad distance settings and coordinates.
  EXPECT_THROW(
      (void)ic_polygon_2d(ideal, sq, loss,
                          make_dist(DistanceType::MINKOWSKI, {1.0, 1.0}, 0.5)),
      std::invalid_argument);
  EXPECT_THROW(
      (void)ic_polygon_2d(
          ideal, Point2d(std::numeric_limits<double>::quiet_NaN(), 0.0), loss,
          dist),
      std::invalid_argument);
}

// --- ic_interval_1d ---

TEST(IcInterval1d, ThePointsAreTheReferenceAndItsMirrorImage) {
  // Ideal 2, reference 9: distance 7, so βd² = 49 with default Gaussian
  // settings, beyond the point where the old code returned nothing.
  for (LossFunctionType loss_type : kAllLossTypes) {
    for (double w : {1.0, 2.0, 0.5}) {
      const auto pts =
          ic_interval_1d(point_1d(2.0), point_1d(9.0), make_loss(loss_type),
                         make_dist(DistanceType::EUCLIDEAN, {w}));
      ASSERT_EQ(pts.size(), 2u)
          << "loss " << static_cast<int>(loss_type) << ", w = " << w;
      EXPECT_EQ(pts[0](0), -5.0);
      EXPECT_EQ(pts[1](0), 9.0);
    }
  }
  // Reference to the left of the ideal: still in increasing order.
  auto pts = ic_interval_1d(point_1d(2.0), point_1d(-1.0),
                            make_loss(LossFunctionType::GAUSSIAN),
                            make_dist(DistanceType::EUCLIDEAN, {1.0}));
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_EQ(pts[0](0), -1.0);
  EXPECT_EQ(pts[1](0), 5.0);
  // A reference 1e-9 away (was: one point, because the loss rounded to 0).
  pts = ic_interval_1d(point_1d(0.0), point_1d(1e-9),
                       make_loss(LossFunctionType::GAUSSIAN),
                       make_dist(DistanceType::EUCLIDEAN, {1.0}));
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_EQ(pts[0](0), -1e-9);
  EXPECT_EQ(pts[1](0), 1e-9);
}

TEST(IcInterval1d, ReferenceAtTheIdealGivesOnePoint) {
  const auto pts = ic_interval_1d(point_1d(4.0), point_1d(4.0),
                                  make_loss(LossFunctionType::LINEAR),
                                  make_dist(DistanceType::EUCLIDEAN, {1.0}));
  ASSERT_EQ(pts.size(), 1u);
  EXPECT_EQ(pts[0](0), 4.0);
}

TEST(IcInterval1d, EveryMetricGivesTheSamePoints) {
  const struct {
    DistanceType type;
    double p;
  } metrics[] = {{DistanceType::EUCLIDEAN, 2.0},
                 {DistanceType::MANHATTAN, 1.0},
                 {DistanceType::CHEBYSHEV, 1.0},
                 {DistanceType::MINKOWSKI, 3.0}};
  for (const auto& m : metrics) {
    const auto pts = ic_interval_1d(point_1d(1.0), point_1d(3.5),
                                    make_loss(LossFunctionType::QUADRATIC),
                                    make_dist(m.type, {2.0}, m.p));
    ASSERT_EQ(pts.size(), 2u);
    EXPECT_EQ(pts[0](0), -1.5);
    EXPECT_EQ(pts[1](0), 3.5);
  }
}

TEST(IcInterval1d, InvalidArgumentsThrow) {
  const DistanceConfig dist = make_dist(DistanceType::EUCLIDEAN, {1.0});
  const LossConfig loss = make_loss(LossFunctionType::QUADRATIC);
  PointNd two(2);
  two << 0.0, 0.0;
  EXPECT_THROW((void)ic_interval_1d(two, point_1d(1.0), loss, dist),
               std::invalid_argument);
  EXPECT_THROW((void)ic_interval_1d(point_1d(0.0), two, loss, dist),
               std::invalid_argument);
  EXPECT_THROW(
      (void)ic_interval_1d(point_1d(0.0), point_1d(1.0), loss,
                           make_dist(DistanceType::EUCLIDEAN, {1.0, 1.0})),
      std::invalid_argument);
  for (double w : {0.0, -1.0, std::numeric_limits<double>::infinity()}) {
    EXPECT_THROW((void)ic_interval_1d(point_1d(0.0), point_1d(1.0), loss,
                                      make_dist(DistanceType::EUCLIDEAN, {w})),
                 std::invalid_argument)
        << "w = " << w;
  }
  EXPECT_EQ(invalid_argument_message([&] {
              (void)ic_interval_1d(point_1d(0.0), point_1d(1.0),
                                   make_loss(LossFunctionType::LINEAR, -1.0),
                                   dist);
            }),
            "ic_interval_1d: sensitivity is -1, but linear loss needs a "
            "sensitivity that is finite and greater than 0.");
  EXPECT_THROW((void)ic_interval_1d(
                   point_1d(0.0), point_1d(1.0),
                   make_loss(LossFunctionType::GAUSSIAN, 1.0, 1.0, -2.0), dist),
               std::invalid_argument);
  EXPECT_THROW(
      (void)ic_interval_1d(point_1d(0.0),
                           point_1d(std::numeric_limits<double>::quiet_NaN()),
                           loss, dist),
      std::invalid_argument);
  EXPECT_THROW(
      (void)ic_interval_1d(point_1d(0.0), point_1d(1.0), loss,
                           make_dist(DistanceType::MINKOWSKI, {1.0}, 0.5)),
      std::invalid_argument);
}
