// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <socialchoicelab/competition/competitor.h>

#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace socialchoicelab::competition {

// A text fingerprint of the competitors' positions, used to detect a repeated
// state. Each coordinate is written as the whole number of `resolution` units
// nearest to it, in full, so two positions get the same fingerprint exactly
// when they round to the same multiple of `resolution`, at any magnitude.
// The fingerprint covers positions only: headings and round metrics are not
// part of it.
[[nodiscard]] inline std::string state_signature(
    const std::vector<CompetitorState>& competitors, double resolution) {
  if (!std::isfinite(resolution) || resolution <= 0.0) {
    throw std::invalid_argument(
        "state_signature: resolution must be a finite number greater than "
        "zero. Got " +
        detail::format_double(resolution) + ".");
  }

  std::ostringstream out;
  out.imbue(std::locale::classic());
  out << std::fixed << std::setprecision(0);
  for (const auto& competitor : competitors) {
    out << competitor.id << ':';
    for (int d = 0; d < competitor.position.size(); ++d) {
      double units = std::round(competitor.position[d] / resolution);
      if (units == 0.0) units = 0.0;  // write minus zero as zero
      out << units << ',';
    }
    out << '|';
  }
  return out.str();
}

}  // namespace socialchoicelab::competition
