// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "socialchoicelab/core/numeric_constants.h"

namespace socialchoicelab::preference::loss {

/**
 * @brief Loss function types based on empirical research.
 *
 * Each comment gives the loss L(d), a positive magnitude; the utility is
 * u = -L(d).
 */
enum class LossFunctionType {
  LINEAR,     // L = α|d| (Singh 2013: empirically superior)
  QUADRATIC,  // L = αd² (traditional spatial voting)
  GAUSSIAN    // L = α(1 - e^(-βd²)), reverse S-shaped (Poole and Rosenthal
              // 1985; empirical support: Conevska and Mutlu 2025)
};

/**
 * @brief Linear loss function
 *
 * Based on Singh (2013) empirical findings that linear loss outperforms
 * quadratic across 20 countries. Linear loss imposes constant penalty on
 * deviations. Returns positive loss magnitude; utility is u = -L(d) (see
 * distance_to_utility).
 *
 * Formula: L(d) = α|d|
 * where d is distance and α is sensitivity parameter
 *
 * @tparam T Numeric type
 * @param distance Distance from ideal point
 * @param sensitivity Sensitivity parameter (α > 0)
 * @return Positive loss magnitude
 */
template <typename T>
[[nodiscard]] T linear_loss(T distance, T sensitivity = T{1.0}) {
  static_assert(std::is_floating_point_v<T>,
                "Linear loss requires a floating-point type");
  if constexpr (std::is_floating_point_v<T>) {
    if (!std::isfinite(distance))
      throw std::invalid_argument("linear_loss: distance must be finite");
    if (!std::isfinite(sensitivity))
      throw std::invalid_argument("linear_loss: sensitivity must be finite");
  }
  if (sensitivity <= T{0})
    throw std::invalid_argument("linear_loss: sensitivity must be positive");
  return sensitivity * std::abs(distance);
}

/**
 * @brief Quadratic loss function
 *
 * Traditional spatial voting assumption. Imposes increasing penalty on distant
 * alternatives. Returns positive loss magnitude; utility is u = -L(d) (see
 * distance_to_utility).
 *
 * Formula: L(d) = αd²
 * where d is distance and α is sensitivity parameter
 *
 * @tparam T Numeric type
 * @param distance Distance from ideal point
 * @param sensitivity Sensitivity parameter (α > 0)
 * @return Positive loss magnitude
 */
template <typename T>
[[nodiscard]] T quadratic_loss(T distance, T sensitivity = T{1.0}) {
  static_assert(std::is_floating_point_v<T>,
                "Quadratic loss requires a floating-point type");
  if constexpr (std::is_floating_point_v<T>) {
    if (!std::isfinite(distance))
      throw std::invalid_argument("quadratic_loss: distance must be finite");
    if (!std::isfinite(sensitivity))
      throw std::invalid_argument("quadratic_loss: sensitivity must be finite");
  }
  if (sensitivity <= T{0})
    throw std::invalid_argument("quadratic_loss: sensitivity must be positive");
  return sensitivity * distance * distance;
}

/**
 * @brief Gaussian (reverse S-shaped) loss function
 *
 * Source of the formula: Poole and Rosenthal (1985), "A spatial model for
 * legislative roll call analysis", American Journal of Political Science,
 * equation (2), p. 361: utility = β·exp(-ω²d²/2). The utility here,
 * u = -L(d) = α·e^(-βd²) - α, is that utility minus the constant α, which
 * changes no preference. The settings map as: max_loss (α here) is their β;
 * steepness (β here) is their ω²/2. Conevska and Mutlu (2025) find that
 * reverse S-shaped functions such as this one predict voter behaviour
 * better than concave functions.
 *
 * Returns positive loss magnitude; utility is u = -L(d) (see
 * distance_to_utility).
 *
 * Formula: L(d) = α(1 - e^(-βd²))
 * where d is distance, α is maximum loss, β controls steepness. Computed as
 * -α·expm1(-βd²), which stays accurate when βd² is small.
 *
 * @tparam T Numeric type
 * @param distance Distance from ideal point
 * @param max_loss Maximum loss value (α > 0)
 * @param steepness Steepness parameter (β > 0)
 * @return Positive loss magnitude
 */
template <typename T>
[[nodiscard]] T gaussian_loss(T distance, T max_loss = T{1.0},
                              T steepness = T{1.0}) {
  static_assert(std::is_floating_point_v<T>,
                "gaussian_loss requires a floating-point type");
  if constexpr (std::is_floating_point_v<T>) {
    if (!std::isfinite(distance))
      throw std::invalid_argument("gaussian_loss: distance must be finite");
    if (!std::isfinite(max_loss))
      throw std::invalid_argument("gaussian_loss: max_loss must be finite");
    if (!std::isfinite(steepness))
      throw std::invalid_argument("gaussian_loss: steepness must be finite");
  }
  if (max_loss <= T{0})
    throw std::invalid_argument("gaussian_loss: max_loss must be positive");
  if (steepness <= T{0})
    throw std::invalid_argument("gaussian_loss: steepness must be positive");
  return max_loss * (-std::expm1(-steepness * distance * distance));
}

/**
 * @brief Loss settings: the loss type and its numbers, as one value.
 *
 * Settings used per loss type (the others are ignored):
 * | Loss type  | Used                | Ignored             |
 * |------------|---------------------|---------------------|
 * | LINEAR     | sensitivity         | max_loss, steepness |
 * | QUADRATIC  | sensitivity         | max_loss, steepness |
 * | GAUSSIAN   | max_loss, steepness | sensitivity         |
 */
struct LossConfig {
  LossFunctionType loss_type = LossFunctionType::QUADRATIC;
  double sensitivity = 1.0;  ///< α for LINEAR and QUADRATIC (> 0).
  double max_loss = 1.0;     ///< α for GAUSSIAN (> 0).
  double steepness = 1.0;    ///< β for GAUSSIAN (> 0).
};

/**
 * @brief Throws std::invalid_argument unless the settings the loss type uses
 * are finite and greater than 0 and the loss type is known.
 *
 * Settings the loss type ignores are not checked. The message names the
 * setting, gives the value entered and says what is allowed. @p caller
 * prefixes the message.
 */
inline void validate_loss_config(const LossConfig& cfg, const char* caller) {
  const auto require_positive = [caller](double value, const char* name,
                                         const char* loss_name) {
    if (!(value > 0.0) || !std::isfinite(value)) {
      std::ostringstream os;
      os << caller << ": " << name << " is " << value << ", but " << loss_name
         << " loss needs a " << name << " that is finite and greater than 0.";
      throw std::invalid_argument(os.str());
    }
  };
  switch (cfg.loss_type) {
    case LossFunctionType::LINEAR:
      require_positive(cfg.sensitivity, "sensitivity", "linear");
      return;
    case LossFunctionType::QUADRATIC:
      require_positive(cfg.sensitivity, "sensitivity", "quadratic");
      return;
    case LossFunctionType::GAUSSIAN:
      require_positive(cfg.max_loss, "max_loss", "Gaussian");
      require_positive(cfg.steepness, "steepness", "Gaussian");
      return;
    default: {
      std::ostringstream os;
      os << caller << ": unknown loss type (number "
         << static_cast<int>(cfg.loss_type)
         << "); use LINEAR, QUADRATIC or GAUSSIAN.";
      throw std::invalid_argument(os.str());
    }
  }
}

/**
 * @brief Convert distance to utility using the given loss settings.
 *
 * @param distance Distance from ideal point (finite).
 * @param cfg Loss settings; see LossConfig for which numbers each type uses.
 * @return Utility value (negative of loss).
 * @throws std::invalid_argument for a non-finite distance, an unknown loss
 * type, or a setting the loss type uses that is not finite and > 0.
 */
[[nodiscard]] inline double distance_to_utility(double distance,
                                                const LossConfig& cfg) {
  if (!std::isfinite(distance))
    throw std::invalid_argument("distance_to_utility: distance must be finite");

  double loss;
  switch (cfg.loss_type) {
    case LossFunctionType::LINEAR:
      loss = linear_loss(distance, cfg.sensitivity);
      break;
    case LossFunctionType::QUADRATIC:
      loss = quadratic_loss(distance, cfg.sensitivity);
      break;
    case LossFunctionType::GAUSSIAN:
      loss = gaussian_loss(distance, cfg.max_loss, cfg.steepness);
      break;
    default:
      throw std::invalid_argument("Unknown LossFunctionType");
  }

  return -loss;  // Convert loss to utility
}

/**
 * @brief Precomputes utility bounds once for batch normalization (Item 12)
 *
 * Use when normalizing many utilities with the same loss settings and
 * max_distance: construct once, then call normalize(utility) for each value.
 *
 * normalize() maps the utility at distance 0 to 1 and the utility at
 * @p max_distance to 0. Callers must provide consistent inputs: a utility
 * outside the range implied by @p max_distance gives a result outside
 * [0, 1].
 *
 * Degenerate case: when the utility range (max_utility - min_utility) is
 * zero or negligible (within relative/absolute tolerance; see
 * socialchoicelab::core::near_zero), normalize() returns 1.0 so that "all
 * utilities are the same" is interpreted as "all tied for best."
 */
class UtilityNormalizer {
 public:
  /**
   * @brief Construct and precompute bounds for the given loss settings.
   * @param max_distance Maximum possible distance (finite, >= 0).
   * @param cfg Loss settings.
   */
  UtilityNormalizer(double max_distance, const LossConfig& cfg) {
    if (!std::isfinite(max_distance))
      throw std::invalid_argument(
          "UtilityNormalizer: max_distance must be finite");
    if (max_distance < 0.0)
      throw std::invalid_argument(
          "UtilityNormalizer: max_distance must be >= 0");
    max_utility_ = distance_to_utility(0.0, cfg);
    min_utility_ = distance_to_utility(max_distance, cfg);
  }

  /**
   * @brief Normalize a single utility to [0, 1] using precomputed bounds.
   * @param utility Raw utility value (finite).
   * @return Normalized utility in [0, 1].
   */
  [[nodiscard]] double normalize(double utility) const {
    if (!std::isfinite(utility))
      throw std::invalid_argument(
          "UtilityNormalizer::normalize: utility must be finite");
    const double range = max_utility_ - min_utility_;
    const double scale =
        std::max({std::abs(max_utility_), std::abs(min_utility_), 1.0});
    const double tol =
        std::max(socialchoicelab::core::near_zero::k_near_zero_rel * scale,
                 socialchoicelab::core::near_zero::k_near_zero_abs);
    if (std::abs(range) <= tol) return 1.0;  // All the same → treat as best
    return (utility - min_utility_) / range;
  }

 private:
  double max_utility_;
  double min_utility_;
};

/**
 * @brief Normalize utility to the [0, 1] range.
 *
 * Uses the same loss settings as were used to produce the raw utility. Same
 * rules as UtilityNormalizer, which this function builds for one value.
 *
 * @param utility Raw utility value (finite).
 * @param max_distance Maximum possible distance for normalization (finite,
 * >= 0).
 * @param cfg Loss settings.
 * @return Normalized utility in [0, 1].
 */
[[nodiscard]] inline double normalize_utility(double utility,
                                              double max_distance,
                                              const LossConfig& cfg) {
  if (!std::isfinite(utility))
    throw std::invalid_argument("normalize_utility: utility must be finite");
  if (!std::isfinite(max_distance))
    throw std::invalid_argument(
        "normalize_utility: max_distance must be finite");
  if (max_distance < 0.0)
    throw std::invalid_argument("normalize_utility: max_distance must be >= 0");
  return UtilityNormalizer(max_distance, cfg).normalize(utility);
}

}  // namespace socialchoicelab::preference::loss
