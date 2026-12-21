// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <Eigen/Dense>
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "socialchoicelab/preference/loss/loss_functions.h"

using socialchoicelab::preference::loss::distance_to_utility;
using socialchoicelab::preference::loss::gaussian_loss;
using socialchoicelab::preference::loss::linear_loss;
using socialchoicelab::preference::loss::LossConfig;
using socialchoicelab::preference::loss::LossFunctionType;
using socialchoicelab::preference::loss::normalize_utility;
using socialchoicelab::preference::loss::quadratic_loss;
using socialchoicelab::preference::loss::UtilityNormalizer;
using socialchoicelab::preference::loss::validate_loss_config;

class LossFunctionsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Test distances for various scenarios
    distances = {0.0, 0.5, 1.0, 2.0, 5.0, 10.0};
    sensitivity = 2.0;
    max_loss = 5.0;
    steepness = 1.0;
  }

  // Loss settings of the given type with the fixture's numbers.
  LossConfig config(LossFunctionType type) const {
    LossConfig cfg;
    cfg.loss_type = type;
    cfg.sensitivity = sensitivity;
    cfg.max_loss = max_loss;
    cfg.steepness = steepness;
    return cfg;
  }

  std::vector<double> distances;
  double sensitivity;
  double max_loss;
  double steepness;
};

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

// Test linear loss function
TEST_F(LossFunctionsTest, LinearLoss) {
  // Test basic linear loss: L(d) = α|d| (positive loss magnitude)
  for (double d : distances) {
    double loss = linear_loss(d, sensitivity);
    double expected = sensitivity * std::abs(d);
    EXPECT_DOUBLE_EQ(loss, expected) << "Linear loss failed for distance " << d;
  }

  // Test at distance 0 (should be 0)
  EXPECT_DOUBLE_EQ(linear_loss(0.0, sensitivity), 0.0);

  // Test negative distance (should be same as positive)
  EXPECT_DOUBLE_EQ(linear_loss(-2.0, sensitivity),
                   linear_loss(2.0, sensitivity));

  // Test sensitivity parameter
  double loss_default = linear_loss(3.0);
  double loss_custom = linear_loss(3.0, sensitivity);
  EXPECT_DOUBLE_EQ(loss_default, 3.0);
  EXPECT_DOUBLE_EQ(loss_custom, 6.0);
}

// Test quadratic loss function
TEST_F(LossFunctionsTest, QuadraticLoss) {
  // Test basic quadratic loss: L(d) = αd² (positive loss magnitude)
  for (double d : distances) {
    double loss = quadratic_loss(d, sensitivity);
    double expected = sensitivity * d * d;
    EXPECT_DOUBLE_EQ(loss, expected)
        << "Quadratic loss failed for distance " << d;
  }

  // Test at distance 0 (should be 0)
  EXPECT_DOUBLE_EQ(quadratic_loss(0.0, sensitivity), 0.0);

  // Test negative distance (should be same as positive)
  EXPECT_DOUBLE_EQ(quadratic_loss(-2.0, sensitivity),
                   quadratic_loss(2.0, sensitivity));

  // Test sensitivity parameter
  double loss_default = quadratic_loss(3.0);
  double loss_custom = quadratic_loss(3.0, sensitivity);
  EXPECT_DOUBLE_EQ(loss_default, 9.0);
  EXPECT_DOUBLE_EQ(loss_custom, 18.0);
}

// Test gaussian loss function
TEST_F(LossFunctionsTest, GaussianLoss) {
  // Test basic gaussian loss: L(d) = α(1 - e^(-βd²))
  for (double d : distances) {
    double loss = gaussian_loss(d, max_loss, steepness);
    double expected = max_loss * (1.0 - std::exp(-steepness * d * d));
    EXPECT_NEAR(loss, expected, 1e-10)
        << "Gaussian loss failed for distance " << d;
  }

  // Test at distance 0 (should be 0)
  EXPECT_DOUBLE_EQ(gaussian_loss(0.0, max_loss, steepness), 0.0);

  // Test negative distance (should be same as positive)
  EXPECT_DOUBLE_EQ(gaussian_loss(-2.0, max_loss, steepness),
                   gaussian_loss(2.0, max_loss, steepness));

  // Test max_loss parameter
  double loss_default = gaussian_loss(2.0);
  double loss_custom = gaussian_loss(2.0, max_loss, steepness);
  double expected_default = 1.0 * (1.0 - std::exp(-1.0 * 4.0));
  double expected_custom = max_loss * (1.0 - std::exp(-steepness * 4.0));
  EXPECT_NEAR(loss_default, expected_default, 1e-10);
  EXPECT_NEAR(loss_custom, expected_custom, 1e-10);

  // Test steepness parameter
  double loss_steep = gaussian_loss(2.0, max_loss, 2.0 * steepness);
  double expected_steep = max_loss * (1.0 - std::exp(-2.0 * steepness * 4.0));
  EXPECT_NEAR(loss_steep, expected_steep, 1e-10);
}

// Test monotonicity properties
TEST_F(LossFunctionsTest, MonotonicityProperties) {
  std::vector<double> increasing_distances = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};

  // Linear loss (positive magnitude) should increase with distance
  for (size_t i = 1; i < increasing_distances.size(); ++i) {
    double loss_prev = linear_loss(increasing_distances[i - 1], sensitivity);
    double loss_curr = linear_loss(increasing_distances[i], sensitivity);
    EXPECT_GT(loss_curr, loss_prev)
        << "Linear loss should increase with distance";
  }

  // Quadratic loss (positive magnitude) should increase with distance
  for (size_t i = 1; i < increasing_distances.size(); ++i) {
    double loss_prev = quadratic_loss(increasing_distances[i - 1], sensitivity);
    double loss_curr = quadratic_loss(increasing_distances[i], sensitivity);
    EXPECT_GT(loss_curr, loss_prev)
        << "Quadratic loss should increase with distance";
  }

  // Gaussian loss should be monotonically increasing (approaching max_loss)
  for (size_t i = 1; i < increasing_distances.size(); ++i) {
    double loss_prev =
        gaussian_loss(increasing_distances[i - 1], max_loss, steepness);
    double loss_curr =
        gaussian_loss(increasing_distances[i], max_loss, steepness);
    EXPECT_GT(loss_curr, loss_prev)
        << "Gaussian loss should be monotonically increasing";
  }
}

// Test boundary conditions
TEST_F(LossFunctionsTest, BoundaryConditions) {
  // All loss functions should return 0 at distance 0
  EXPECT_DOUBLE_EQ(linear_loss(0.0, sensitivity), 0.0);
  EXPECT_DOUBLE_EQ(quadratic_loss(0.0, sensitivity), 0.0);
  EXPECT_DOUBLE_EQ(gaussian_loss(0.0, max_loss, steepness), 0.0);

  // Test very large distances (all losses positive except at 0)
  double large_distance = 1000.0;
  EXPECT_GT(linear_loss(large_distance, sensitivity), 0.0);
  EXPECT_GT(quadratic_loss(large_distance, sensitivity), 0.0);
  EXPECT_GT(gaussian_loss(large_distance, max_loss, steepness), 0.0);

  // Gaussian loss should approach max_loss as distance approaches infinity
  double very_large_distance = 1000000.0;
  double gaussian_large =
      gaussian_loss(very_large_distance, max_loss, steepness);
  EXPECT_NEAR(gaussian_large, max_loss, 1e-6);
}

// Gaussian loss against values worked out by hand, not by the code's own
// formula (review finding S04a-011).
TEST_F(LossFunctionsTest, GaussianLossHandComputedValues) {
  // 5 * (1 - e^-4)
  EXPECT_NEAR(gaussian_loss(2.0, 5.0, 1.0), 4.908421805556329, 1e-14);
  // 5 * (1 - e^-9)
  EXPECT_NEAR(gaussian_loss(3.0, 5.0, 1.0), 4.999382950979567, 1e-14);
}

// Near d = 0 the loss is x - x^2/2 + ... with x = βd² (review finding
// S02a-007). 1 - exp(-x) gives 0 for d = 1e-9; expm1 does not.
TEST_F(LossFunctionsTest, GaussianLossIsAccurateNearZero) {
  // d = 1e-5: x = 1e-10, loss = 1e-10 - 5e-21.
  EXPECT_NEAR(gaussian_loss(1e-5, 1.0, 1.0), 9.9999999995e-11, 1e-25);
  // d = 1e-9: x = 1e-18. d = 2e-9: x = 4e-18.
  EXPECT_NEAR(gaussian_loss(1e-9, 1.0, 1.0), 1e-18, 1e-33);
  EXPECT_NEAR(gaussian_loss(2e-9, 1.0, 1.0), 4e-18, 1e-33);
  // d = 1e-8: x = 1e-16 (was 1.11e-16, an 11% error).
  EXPECT_NEAR(gaussian_loss(1e-8, 1.0, 1.0), 1e-16, 1e-31);

  // Two alternatives at different tiny distances no longer tie.
  LossConfig cfg;
  cfg.loss_type = LossFunctionType::GAUSSIAN;
  EXPECT_GT(distance_to_utility(1e-9, cfg), distance_to_utility(5e-9, cfg));
  EXPECT_NEAR(distance_to_utility(5e-9, cfg), -2.5e-17, 1e-32);
}

// Test distance_to_utility conversion
TEST_F(LossFunctionsTest, DistanceToUtilityConversion) {
  // sensitivity=2.0, max_loss=5.0, steepness=1.0
  // test_distance=3.0

  // LINEAR: loss = sensitivity * d = 2.0 * 3.0 = 6.0 → utility = -6.0
  double utility_linear =
      distance_to_utility(3.0, config(LossFunctionType::LINEAR));
  EXPECT_DOUBLE_EQ(utility_linear, -6.0);

  // QUADRATIC: loss = sensitivity * d^2 = 2.0 * 9.0 = 18.0 → utility = -18.0
  double utility_quadratic =
      distance_to_utility(3.0, config(LossFunctionType::QUADRATIC));
  EXPECT_DOUBLE_EQ(utility_quadratic, -18.0);

  // GAUSSIAN: loss = 5.0 * (1 - e^-9) = 4.999382950979567
  double utility_gaussian =
      distance_to_utility(3.0, config(LossFunctionType::GAUSSIAN));
  EXPECT_NEAR(utility_gaussian, -4.999382950979567, 1e-14);

  // At distance 0, all utilities should be 0 (no loss when at the ideal point)
  for (LossFunctionType type :
       {LossFunctionType::LINEAR, LossFunctionType::QUADRATIC,
        LossFunctionType::GAUSSIAN}) {
    EXPECT_DOUBLE_EQ(distance_to_utility(0.0, config(type)), 0.0);
  }

  // The defaults are quadratic loss with sensitivity 1.
  EXPECT_DOUBLE_EQ(distance_to_utility(3.0, LossConfig{}), -9.0);

  // Unknown enum value must throw, not silently fall back. 3 was the value of
  // the removed threshold loss type.
  EXPECT_THROW(
      distance_to_utility(3.0, config(static_cast<LossFunctionType>(999))),
      std::invalid_argument);
  EXPECT_THROW(
      distance_to_utility(3.0, config(static_cast<LossFunctionType>(3))),
      std::invalid_argument);
}

// Test that invalid loss parameters throw (Item 21)
TEST_F(LossFunctionsTest, InvalidLossParametersThrow) {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();

  EXPECT_THROW(linear_loss(1.0, 0.0), std::invalid_argument);
  EXPECT_THROW(linear_loss(1.0, -0.1), std::invalid_argument);
  EXPECT_THROW(linear_loss(nan, 1.0), std::invalid_argument);
  EXPECT_THROW(linear_loss(1.0, inf), std::invalid_argument);
  EXPECT_THROW(quadratic_loss(1.0, -1.0), std::invalid_argument);
  EXPECT_THROW(quadratic_loss(inf, 1.0), std::invalid_argument);
  EXPECT_THROW(quadratic_loss(1.0, nan), std::invalid_argument);

  EXPECT_THROW(gaussian_loss(1.0, 0.0, 1.0), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(1.0, 1.0, -0.1), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(nan, 1.0, 1.0), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(1.0, inf, 1.0), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(1.0, nan, 1.0), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(1.0, 1.0, inf), std::invalid_argument);
  EXPECT_THROW(gaussian_loss(1.0, 1.0, nan), std::invalid_argument);

  const LossConfig linear = config(LossFunctionType::LINEAR);
  EXPECT_THROW(distance_to_utility(nan, linear), std::invalid_argument);
  EXPECT_THROW(distance_to_utility(inf, linear), std::invalid_argument);

  EXPECT_THROW(normalize_utility(0.5, -1.0, linear), std::invalid_argument);
  EXPECT_THROW(normalize_utility(nan, 10.0, linear), std::invalid_argument);
  EXPECT_THROW(normalize_utility(0.5, inf, linear), std::invalid_argument);
  EXPECT_THROW(normalize_utility(0.5, nan, linear), std::invalid_argument);

  EXPECT_THROW(UtilityNormalizer(-1.0, linear), std::invalid_argument);
  EXPECT_THROW(UtilityNormalizer(inf, linear), std::invalid_argument);
  const UtilityNormalizer normalizer(10.0, linear);
  EXPECT_THROW((void)normalizer.normalize(nan), std::invalid_argument);
  EXPECT_THROW((void)normalizer.normalize(inf), std::invalid_argument);
}

// validate_loss_config checks the settings the loss type uses, ignores the
// others, and names the setting and the value entered.
TEST_F(LossFunctionsTest, ValidateLossConfig) {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();

  for (LossFunctionType type :
       {LossFunctionType::LINEAR, LossFunctionType::QUADRATIC,
        LossFunctionType::GAUSSIAN}) {
    EXPECT_NO_THROW(validate_loss_config(config(type), "caller"));
  }

  for (LossFunctionType type :
       {LossFunctionType::LINEAR, LossFunctionType::QUADRATIC}) {
    for (double bad : {0.0, -1.0, inf, nan}) {
      LossConfig cfg = config(type);
      cfg.sensitivity = bad;
      EXPECT_THROW(validate_loss_config(cfg, "caller"), std::invalid_argument);
    }
    // Settings this loss type ignores are not checked.
    LossConfig cfg = config(type);
    cfg.max_loss = -1.0;
    cfg.steepness = nan;
    EXPECT_NO_THROW(validate_loss_config(cfg, "caller"));
  }

  for (double bad : {0.0, -1.0, inf, nan}) {
    LossConfig cfg = config(LossFunctionType::GAUSSIAN);
    cfg.max_loss = bad;
    EXPECT_THROW(validate_loss_config(cfg, "caller"), std::invalid_argument);
    cfg = config(LossFunctionType::GAUSSIAN);
    cfg.steepness = bad;
    EXPECT_THROW(validate_loss_config(cfg, "caller"), std::invalid_argument);
  }
  LossConfig gaussian = config(LossFunctionType::GAUSSIAN);
  gaussian.sensitivity = -1.0;  // ignored by Gaussian loss
  EXPECT_NO_THROW(validate_loss_config(gaussian, "caller"));

  // Message: who was called, which setting, the value entered, what is
  // allowed.
  LossConfig cfg = config(LossFunctionType::LINEAR);
  cfg.sensitivity = -3.0;
  EXPECT_EQ(invalid_argument_message(
                [&] { validate_loss_config(cfg, "level_set_1d"); }),
            "level_set_1d: sensitivity is -3, but linear loss needs a "
            "sensitivity that is finite and greater than 0.");
  cfg = config(LossFunctionType::GAUSSIAN);
  cfg.max_loss = 0.0;
  EXPECT_EQ(invalid_argument_message(
                [&] { validate_loss_config(cfg, "ic_polygon_2d"); }),
            "ic_polygon_2d: max_loss is 0, but Gaussian loss needs a "
            "max_loss that is finite and greater than 0.");
  cfg = config(static_cast<LossFunctionType>(42));
  EXPECT_EQ(invalid_argument_message(
                [&] { validate_loss_config(cfg, "level_set_1d"); }),
            "level_set_1d: unknown loss type (number 42); use LINEAR, "
            "QUADRATIC or GAUSSIAN.");
}

// Item 28: degenerate range (near-zero utility spread) returns 1.0
TEST_F(LossFunctionsTest, NormalizeUtilityDegenerateRangeReturnsOne) {
  double tiny_max_distance = 1e-15;
  const LossConfig linear = config(LossFunctionType::LINEAR);
  double raw_utility = distance_to_utility(0.0, linear);
  double normalized = normalize_utility(raw_utility, tiny_max_distance, linear);
  EXPECT_DOUBLE_EQ(normalized, 1.0);
}

// Test utility normalization
TEST_F(LossFunctionsTest, UtilityNormalization) {
  double max_distance = 10.0;
  std::vector<double> test_distances = {0.0, 2.0, 5.0, 10.0};

  for (LossFunctionType loss_type :
       {LossFunctionType::LINEAR, LossFunctionType::QUADRATIC,
        LossFunctionType::GAUSSIAN}) {
    const LossConfig cfg = config(loss_type);
    for (double d : test_distances) {
      double raw_utility = distance_to_utility(d, cfg);
      double normalized = normalize_utility(raw_utility, max_distance, cfg);

      // Normalized utility should be in [0, 1] range
      EXPECT_GE(normalized, 0.0)
          << "Normalized utility should be >= 0 for loss_type "
          << static_cast<int>(loss_type) << " at distance " << d;
      EXPECT_LE(normalized, 1.0)
          << "Normalized utility should be <= 1 for loss_type "
          << static_cast<int>(loss_type) << " at distance " << d;
    }

    // Utility at distance 0 should normalize to 1 (highest utility)
    double utility_at_zero = distance_to_utility(0.0, cfg);
    double normalized_at_zero =
        normalize_utility(utility_at_zero, max_distance, cfg);
    EXPECT_DOUBLE_EQ(normalized_at_zero, 1.0)
        << "Normalized utility at distance 0 should be 1.0 for loss_type "
        << static_cast<int>(loss_type);
  }
}

// Normalised values worked out by hand: 1 at distance 0, 0 at max_distance,
// and a value in between (review finding S04a-011).
TEST_F(LossFunctionsTest, NormalizeUtilityHandComputedValues) {
  // LINEAR, sensitivity 2, max_distance 10: u = -2d, normalised = 1 - d/10.
  const LossConfig linear = config(LossFunctionType::LINEAR);
  EXPECT_DOUBLE_EQ(normalize_utility(0.0, 10.0, linear), 1.0);
  EXPECT_DOUBLE_EQ(normalize_utility(-10.0, 10.0, linear), 0.5);  // d = 5
  EXPECT_DOUBLE_EQ(normalize_utility(-20.0, 10.0, linear), 0.0);  // d = 10

  // QUADRATIC, sensitivity 2, max_distance 10: u = -2d², range 200.
  const LossConfig quadratic = config(LossFunctionType::QUADRATIC);
  EXPECT_DOUBLE_EQ(normalize_utility(0.0, 10.0, quadratic), 1.0);
  EXPECT_DOUBLE_EQ(normalize_utility(-50.0, 10.0, quadratic), 0.75);  // d = 5
  EXPECT_DOUBLE_EQ(normalize_utility(-200.0, 10.0, quadratic), 0.0);  // d = 10

  // GAUSSIAN, max_loss 5, steepness 1, max_distance 2:
  // lowest utility = -5(1 - e^-4) = -4.908421805556329.
  // At d = 1: u = -5(1 - e^-1) = -3.1606027941427883,
  // normalised = (4.908421805556329 - 3.1606027941427883) / 4.908421805556329.
  const LossConfig gaussian = config(LossFunctionType::GAUSSIAN);
  EXPECT_DOUBLE_EQ(normalize_utility(0.0, 2.0, gaussian), 1.0);
  EXPECT_NEAR(normalize_utility(-3.1606027941427883, 2.0, gaussian),
              0.35608574011202765, 1e-14);
  EXPECT_NEAR(normalize_utility(-4.908421805556329, 2.0, gaussian), 0.0, 1e-14);
}

// Test template instantiation with different numeric types
TEST_F(LossFunctionsTest, TemplateInstantiation) {
  // Test with float (positive loss magnitude)
  float f_distance = 2.5f;
  float f_linear = linear_loss(f_distance, 1.5f);
  float f_quadratic = quadratic_loss(f_distance, 1.5f);
  float f_gaussian = gaussian_loss(f_distance, 3.0f, 0.5f);

  EXPECT_FLOAT_EQ(f_linear, 1.5f * 2.5f);
  EXPECT_FLOAT_EQ(f_quadratic, 1.5f * 2.5f * 2.5f);
  // 3 * (1 - e^(-0.5 * 6.25)) = 3 * (1 - e^-3.125)
  EXPECT_FLOAT_EQ(f_gaussian, 2.8681892f);

  // The loss functions require floating-point T (Item 4: avoid unsigned +
  // INT_MIN UB). Integer instantiation would not compile.
}

// Item 12: UtilityNormalizer precomputes bounds; normalize() matches
// normalize_utility
TEST_F(LossFunctionsTest, UtilityNormalizerMatchesNormalizeUtility) {
  const double max_distance = 10.0;
  const LossConfig linear = config(LossFunctionType::LINEAR);
  UtilityNormalizer normalizer(max_distance, linear);
  for (double d : distances) {
    double raw = distance_to_utility(d, linear);
    double expected = normalize_utility(raw, max_distance, linear);
    EXPECT_DOUBLE_EQ(normalizer.normalize(raw), expected)
        << "UtilityNormalizer::normalize should match normalize_utility at d="
        << d;
  }
  // Degenerate range: max_distance 0 => max_utility == min_utility => normalize
  // returns 1.0
  UtilityNormalizer deg(0.0, linear);
  EXPECT_DOUBLE_EQ(deg.normalize(0.0), 1.0);
}

// Consensus plan 4 test gap: GAUSSIAN ignores sensitivity; passing 5.0 matches
// default 1.0
TEST_F(LossFunctionsTest, DistanceToUtilityGaussianIgnoresSensitivity) {
  const double d = 2.0;
  LossConfig cfg;
  cfg.loss_type = LossFunctionType::GAUSSIAN;
  double with_default = distance_to_utility(d, cfg);
  cfg.sensitivity = 5.0;
  double with_five = distance_to_utility(d, cfg);
  EXPECT_DOUBLE_EQ(with_five, with_default)
      << "sensitivity=5.0 should be ignored for GAUSSIAN; output should match "
         "default sensitivity=1.0";
}
