// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <socialchoicelab/geometry/voronoi_2d.h>

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using socialchoicelab::core::types::Point2d;
using socialchoicelab::geometry::voronoi_cells_2d;

namespace {

using Cell = std::vector<Point2d>;

// Area of a polygon by the shoelace formula (positive for CCW order).
double cell_area(const Cell& cell) {
  double twice = 0.0;
  for (std::size_t i = 0; i < cell.size(); ++i) {
    const Point2d& a = cell[i];
    const Point2d& b = cell[(i + 1) % cell.size()];
    twice += a.x() * b.y() - b.x() * a.y();
  }
  return twice / 2.0;
}

// True if p is inside or on the edge of a convex CCW polygon.
bool convex_cell_contains(const Cell& cell, double px, double py) {
  for (std::size_t i = 0; i < cell.size(); ++i) {
    const Point2d& a = cell[i];
    const Point2d& b = cell[(i + 1) % cell.size()];
    const double cross =
        (b.x() - a.x()) * (py - a.y()) - (b.y() - a.y()) * (px - a.x());
    if (cross < -1e-12) return false;
  }
  return true;
}

// The cell has exactly the expected vertices (in any order, any start).
void expect_vertex_set(const Cell& cell,
                       const std::vector<std::pair<double, double>>& expected,
                       const std::string& label) {
  ASSERT_EQ(cell.size(), expected.size()) << label;
  for (const auto& e : expected) {
    int hits = 0;
    for (const auto& p : cell) {
      if (std::abs(p.x() - e.first) <= 1e-12 &&
          std::abs(p.y() - e.second) <= 1e-12) {
        ++hits;
      }
    }
    EXPECT_EQ(hits, 1) << label << ": vertex (" << e.first << ", " << e.second
                       << ") should appear exactly once";
  }
}

// Every site inside the box gets a cell that contains it, no cell repeats a
// vertex, and the cells together cover the box exactly once (areas sum to the
// box area). This is the check that catches a dropped cell (S02b-004).
void expect_cells_partition_box(const std::vector<Cell>& cells,
                                const std::vector<double>& sites, double min_x,
                                double min_y, double max_x, double max_y) {
  ASSERT_EQ(cells.size(), sites.size() / 2);
  double total = 0.0;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    const Cell& cell = cells[i];
    ASSERT_GE(cell.size(), 3u) << "cell " << i << " is missing";
    for (std::size_t k = 0; k < cell.size(); ++k) {
      const Point2d& a = cell[k];
      const Point2d& b = cell[(k + 1) % cell.size()];
      EXPECT_FALSE(a.x() == b.x() && a.y() == b.y())
          << "cell " << i << " repeats vertex " << k;
    }
    EXPECT_TRUE(convex_cell_contains(cell, sites[2 * i], sites[2 * i + 1]))
        << "cell " << i << " does not contain its site";
    const double area = cell_area(cell);
    EXPECT_GT(area, 0.0) << "cell " << i;
    total += area;
  }
  const double box_area = (max_x - min_x) * (max_y - min_y);
  EXPECT_NEAR(total, box_area, 1e-12 * box_area);
}

TEST(Voronoi2d, TwoSitesBbox) {
  // Two sites at (0,0) and (2,0). The dividing line is x = 1 and meets the
  // box edges away from any corner.
  std::vector<double> sites = {0.0, 0.0, 2.0, 0.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 2, -0.5, -0.5, 2.5, 0.5);
  ASSERT_EQ(cells.size(), 2u);
  expect_vertex_set(
      cells[0], {{-0.5, -0.5}, {1.0, -0.5}, {1.0, 0.5}, {-0.5, 0.5}}, "cell 0");
  expect_vertex_set(
      cells[1], {{1.0, -0.5}, {2.5, -0.5}, {2.5, 0.5}, {1.0, 0.5}}, "cell 1");
  expect_cells_partition_box(cells, sites, -0.5, -0.5, 2.5, 0.5);
}

TEST(Voronoi2d, ThreeSites) {
  // Equilateral triangle: (0,0), (1,0), (0.5, sqrt(3)/2). The three dividing
  // lines meet at the centre of the triangle, (0.5, sqrt(3)/6), which is a
  // corner of every cell.
  std::vector<double> sites = {0.0, 0.0, 1.0, 0.0, 0.5, 0.866025403784439};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 3, -0.2, -0.2, 1.2, 1.1);
  ASSERT_EQ(cells.size(), 3u);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    int centre_hits = 0;
    for (const auto& p : cells[i]) {
      if (std::abs(p.x() - 0.5) <= 1e-9 &&
          std::abs(p.y() - 0.288675134594813) <= 1e-9) {
        ++centre_hits;
      }
    }
    EXPECT_EQ(centre_hits, 1) << "cell " << i;
  }
  // 1e-9 relative: the third site is sqrt(3)/2 rounded, so the three lines
  // meet only approximately; the partition is still exact to rounding.
  double total = 0.0;
  for (const auto& cell : cells) total += cell_area(cell);
  EXPECT_NEAR(total, 1.4 * 1.3, 1e-9);
}

TEST(Voronoi2d, OneSiteGetsTheWholeBox) {
  std::vector<double> sites = {0.25, 0.75};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 1, 0.0, 0.0, 1.0, 1.0);
  ASSERT_EQ(cells.size(), 1u);
  expect_vertex_set(cells[0], {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}},
                    "cell 0");
}

// --- A dividing line through a corner (S02b-004) ---------------------------

TEST(Voronoi2d, DividingLineThroughTwoBoxCorners) {
  // Sites (0,0) and (1,1) in [-1,2]^2. The dividing line x + y = 1 passes
  // exactly through the box corners (2,-1) and (-1,2). Each cell is a
  // triangle of area 4.5.
  std::vector<double> sites = {0.0, 0.0, 1.0, 1.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 2, -1.0, -1.0, 2.0, 2.0);
  ASSERT_EQ(cells.size(), 2u);
  expect_vertex_set(cells[0], {{-1.0, -1.0}, {2.0, -1.0}, {-1.0, 2.0}},
                    "cell 0");
  expect_vertex_set(cells[1], {{2.0, -1.0}, {2.0, 2.0}, {-1.0, 2.0}}, "cell 1");
  EXPECT_NEAR(cell_area(cells[0]), 4.5, 1e-12);
  EXPECT_NEAR(cell_area(cells[1]), 4.5, 1e-12);
  expect_cells_partition_box(cells, sites, -1.0, -1.0, 2.0, 2.0);
}

TEST(Voronoi2d, DividingLineThroughEarlierCornerAndBoxCorner) {
  // Sites (0,0), (2,0), (0,2) in [-1,3]^2. The lines x = 1 and y = 1 meet at
  // (1,1); the third line y = x passes through (1,1) and through the box
  // corners (-1,-1) and (3,3).
  std::vector<double> sites = {0.0, 0.0, 2.0, 0.0, 0.0, 2.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 3, -1.0, -1.0, 3.0, 3.0);
  ASSERT_EQ(cells.size(), 3u);
  expect_vertex_set(
      cells[0], {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}, "cell 0");
  expect_vertex_set(
      cells[1], {{1.0, -1.0}, {3.0, -1.0}, {3.0, 3.0}, {1.0, 1.0}}, "cell 1");
  expect_vertex_set(
      cells[2], {{-1.0, 1.0}, {1.0, 1.0}, {3.0, 3.0}, {-1.0, 3.0}}, "cell 2");
  EXPECT_NEAR(cell_area(cells[0]), 4.0, 1e-12);
  EXPECT_NEAR(cell_area(cells[1]), 6.0, 1e-12);
  EXPECT_NEAR(cell_area(cells[2]), 6.0, 1e-12);
  expect_cells_partition_box(cells, sites, -1.0, -1.0, 3.0, 3.0);
}

TEST(Voronoi2d, SitesOnTheBoxCorners) {
  // One site on each corner of [0,2]^2. Each cell is a unit square, and both
  // diagonal dividing lines run corner to corner through (1,1).
  std::vector<double> sites = {0.0, 0.0, 2.0, 0.0, 2.0, 2.0, 0.0, 2.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 4, 0.0, 0.0, 2.0, 2.0);
  ASSERT_EQ(cells.size(), 4u);
  expect_vertex_set(cells[0], {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}},
                    "cell 0");
  expect_vertex_set(cells[1], {{1.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}, {1.0, 1.0}},
                    "cell 1");
  expect_vertex_set(cells[2], {{1.0, 1.0}, {2.0, 1.0}, {2.0, 2.0}, {1.0, 2.0}},
                    "cell 2");
  expect_vertex_set(cells[3], {{0.0, 1.0}, {1.0, 1.0}, {1.0, 2.0}, {0.0, 2.0}},
                    "cell 3");
  expect_cells_partition_box(cells, sites, 0.0, 0.0, 2.0, 2.0);
}

TEST(Voronoi2d, TwoByTwoGridOfSites) {
  // Sites (0,0), (1,0), (0,1), (1,1) in [-1,2]^2. Each cell is a square of
  // side 1.5 with a corner at (0.5,0.5); the diagonal dividing lines pass
  // through that shared corner and through the box corners.
  std::vector<double> sites = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 4, -1.0, -1.0, 2.0, 2.0);
  ASSERT_EQ(cells.size(), 4u);
  expect_vertex_set(
      cells[0], {{-1.0, -1.0}, {0.5, -1.0}, {0.5, 0.5}, {-1.0, 0.5}}, "cell 0");
  expect_vertex_set(
      cells[1], {{0.5, -1.0}, {2.0, -1.0}, {2.0, 0.5}, {0.5, 0.5}}, "cell 1");
  expect_vertex_set(
      cells[2], {{-1.0, 0.5}, {0.5, 0.5}, {0.5, 2.0}, {-1.0, 2.0}}, "cell 2");
  expect_vertex_set(cells[3], {{0.5, 0.5}, {2.0, 0.5}, {2.0, 2.0}, {0.5, 2.0}},
                    "cell 3");
  for (const auto& cell : cells) EXPECT_NEAR(cell_area(cell), 2.25, 1e-12);
  expect_cells_partition_box(cells, sites, -1.0, -1.0, 2.0, 2.0);
}

TEST(Voronoi2d, ThreeSitesOnALine) {
  // Sites (0,0), (1,0), (2,0): three vertical strips split at x = 0.5 and
  // x = 1.5.
  std::vector<double> sites = {0.0, 0.0, 1.0, 0.0, 2.0, 0.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 3, -1.0, -1.0, 3.0, 1.0);
  ASSERT_EQ(cells.size(), 3u);
  expect_vertex_set(
      cells[0], {{-1.0, -1.0}, {0.5, -1.0}, {0.5, 1.0}, {-1.0, 1.0}}, "cell 0");
  expect_vertex_set(
      cells[1], {{0.5, -1.0}, {1.5, -1.0}, {1.5, 1.0}, {0.5, 1.0}}, "cell 1");
  expect_vertex_set(
      cells[2], {{1.5, -1.0}, {3.0, -1.0}, {3.0, 1.0}, {1.5, 1.0}}, "cell 2");
  expect_cells_partition_box(cells, sites, -1.0, -1.0, 3.0, 1.0);
}

TEST(Voronoi2d, IrregularSitesPartitionTheBox) {
  // Five sites with no special symmetry: the general case still partitions.
  std::vector<double> sites = {0.13, 0.71, 1.62, 0.28, 0.94,
                               1.57, 2.31, 1.19, 1.05, 0.02};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 5, -0.5, -0.5, 3.0, 2.0);
  expect_cells_partition_box(cells, sites, -0.5, -0.5, 3.0, 2.0);
}

TEST(Voronoi2d, SiteFarOutsideTheBoxGetsAnEmptyCell) {
  // The site at (10,0) is closer than (0,0) only where x > 5, outside the box.
  std::vector<double> sites = {0.0, 0.0, 10.0, 0.0};
  std::vector<Cell> cells =
      voronoi_cells_2d(sites.data(), 2, -1.0, -1.0, 1.0, 1.0);
  ASSERT_EQ(cells.size(), 2u);
  expect_vertex_set(
      cells[0], {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}, "cell 0");
  EXPECT_TRUE(cells[1].empty());
}

TEST(Voronoi2d, InvalidNSites) {
  double sites[] = {0.0, 0.0};
  EXPECT_THROW(voronoi_cells_2d(sites, 0, 0, 0, 1, 1), std::invalid_argument);
}

TEST(Voronoi2d, InvalidBbox) {
  double sites[] = {0.0, 0.0};
  EXPECT_THROW(voronoi_cells_2d(sites, 1, 1.0, 0, 0.5, 1),
               std::invalid_argument);
  EXPECT_THROW(voronoi_cells_2d(sites, 1, 0, 1, 1, 0.5), std::invalid_argument);
}

}  // namespace
