#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>

#include "cp/types.hpp"
#include "cp/utils.hpp"

namespace cp {

// A geometric rectangle with closed endpoint notation:
// [top, bottom] x [left, right].
// Its boundary has zero area, so the sweep internally covers elementary
// half-open intervals between consecutive compressed coordinates.
struct ClosedRectangle {
    Pair<i64> top_left;
    Pair<i64> bottom_right;
};

class RectangleUnionCoverage {
  public:
    explicit RectangleUnionCoverage(Vec<i64> y_coordinates)
        : y_coordinates_(std::move(y_coordinates)), cover_count_((y_coordinates_.size() - 1) * 4, 0),
          covered_length_((y_coordinates_.size() - 1) * 4, 0) {}

    void add(std::size_t left, std::size_t right, int delta) {
        assert(left <= right && right + 1 < y_coordinates_.size());
        add(1, 0, y_coordinates_.size() - 2, left, right, delta);
    }

    i64 covered_length() {
        return covered_length_[1];
    }

  private:
    Vec<i64> y_coordinates_;
    Vec<int> cover_count_;
    Vec<i64> covered_length_;

    void add(std::size_t node, std::size_t left, std::size_t right, std::size_t query_left, std::size_t query_right,
             int delta) {
        if (query_left <= left && right <= query_right) {
            cover_count_[node] += delta;
            pull(node, left, right);
            return;
        }

        std::size_t middle = left + (right - left) / 2;
        if (query_left <= middle) {
            add(node * 2, left, middle, query_left, query_right, delta);
        }
        if (middle < query_right) {
            add(node * 2 + 1, middle + 1, right, query_left, query_right, delta);
        }
        pull(node, left, right);
    }

    void pull(std::size_t node, std::size_t left, std::size_t right) {
        if (cover_count_[node] > 0) {
            covered_length_[node] = y_coordinates_[right + 1] - y_coordinates_[left];
        } else if (left == right) {
            covered_length_[node] = 0;
        } else {
            covered_length_[node] = covered_length_[node * 2] + covered_length_[node * 2 + 1];
        }
    }
};

inline i64 rectangle_union_area(Vec<ClosedRectangle> &rectangles) {
    struct Event {
        i64 row;
        i64 column_left;
        i64 column_right;
        int delta;
    };

    Vec<Event> events;
    Vec<i64> y_coordinates;
    events.reserve(rectangles.size() * 2);
    y_coordinates.reserve(rectangles.size() * 2);

    for (ClosedRectangle &rectangle : rectangles) {
        auto [top, left] = rectangle.top_left;
        auto [bottom, right] = rectangle.bottom_right;
        assert(top <= bottom && left <= right);
        if (top == bottom || left == right) {
            continue;
        }
        events.push_back({top, left, right, 1});
        events.push_back({bottom, left, right, -1});
        y_coordinates.push_back(left);
        y_coordinates.push_back(right);
    }

    if (events.empty()) {
        return 0;
    }

    CoordinateCompression<i64> y_compression(std::move(y_coordinates));
    std::sort(events.begin(), events.end(), [](Event left, Event right) { return left.row < right.row; });

    RectangleUnionCoverage coverage(y_compression.values());
    i128 area = 0;
    i64 previous_row = events.front().row;

    for (std::size_t event_index = 0; event_index < events.size();) {
        i64 row = events[event_index].row;
        area += static_cast<i128>(row - previous_row) * coverage.covered_length();

        while (event_index < events.size() && events[event_index].row == row) {
            Event &event = events[event_index];
            std::size_t left = y_compression.compress(event.column_left);
            std::size_t right = y_compression.compress(event.column_right) - 1;
            coverage.add(left, right, event.delta);
            ++event_index;
        }
        previous_row = row;
    }

    return static_cast<i64>(area);
}

} // namespace cp
