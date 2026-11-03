#pragma once

#include <bit>
#include <cassert>
#include <cstddef>
#include <vector>

#include "cp/ds/monoids.hpp"

namespace cp {

template <class Monoid>
class SparseTable {
public:
    using T = typename Monoid::value_type;

    explicit SparseTable(const std::vector<T>& values) {
        if (values.empty()) {
            return;
        }
        const std::size_t levels = std::bit_width(values.size());
        table_.assign(levels, values);
        for (std::size_t level = 1; level < levels; ++level) {
            const std::size_t width = std::size_t{1} << level;
            for (std::size_t left = 0; left + width <= values.size(); ++left) {
                table_[level][left] = Monoid::combine(table_[level - 1][left],
                                                     table_[level - 1][left + width / 2]);
            }
        }
    }

    // Monoid must be idempotent: min, max, gcd, bit-and, or bit-or.
    T fold(std::size_t left, std::size_t right) const {
        assert(left <= right && !table_.empty() && right < table_[0].size());
        const std::size_t width = right - left + 1;
        const std::size_t level = std::bit_width(width) - 1;
        return Monoid::combine(table_[level][left], table_[level][right + 1 - (std::size_t{1} << level)]);
    }

private:
    std::vector<std::vector<T>> table_;
};

template <class Monoid>
class SparseTable2D {
public:
    using T = typename Monoid::value_type;

    explicit SparseTable2D(const std::vector<std::vector<T>>& values) {
        if (values.empty() || values.front().empty()) {
            return;
        }

        height_ = values.size();
        width_ = values.front().size();
        for (const auto& row : values) {
            assert(row.size() == width_);
        }

        const std::size_t row_levels = std::bit_width(height_);
        const std::size_t column_levels = std::bit_width(width_);
        table_.resize(row_levels);
        for (auto& row_table : table_) {
            row_table.resize(column_levels);
        }
        table_[0][0] = values;

        for (std::size_t column_level = 1; column_level < column_levels; ++column_level) {
            const std::size_t width = std::size_t{1} << column_level;
            const std::size_t half_width = width / 2;
            table_[0][column_level].assign(height_, std::vector<T>(width_ - width + 1));
            for (std::size_t row = 0; row < height_; ++row) {
                for (std::size_t column = 0; column + width <= width_; ++column) {
                    table_[0][column_level][row][column] = Monoid::combine(
                        table_[0][column_level - 1][row][column],
                        table_[0][column_level - 1][row][column + half_width]);
                }
            }
        }

        for (std::size_t row_level = 1; row_level < row_levels; ++row_level) {
            const std::size_t height = std::size_t{1} << row_level;
            const std::size_t half_height = height / 2;
            for (std::size_t column_level = 0; column_level < column_levels; ++column_level) {
                const std::size_t width = std::size_t{1} << column_level;
                table_[row_level][column_level].assign(height_ - height + 1,
                                                        std::vector<T>(width_ - width + 1));
                for (std::size_t row = 0; row + height <= height_; ++row) {
                    for (std::size_t column = 0; column + width <= width_; ++column) {
                        table_[row_level][column_level][row][column] = Monoid::combine(
                            table_[row_level - 1][column_level][row][column],
                            table_[row_level - 1][column_level][row + half_height][column]);
                    }
                }
            }
        }
    }

    std::size_t height() const { return height_; }
    std::size_t width() const { return width_; }

    // Monoid must be idempotent: min, max, gcd, bit-and, or bit-or.
    // The rectangle is [top, bottom] x [left, right].
    T fold(std::size_t top, std::size_t left, std::size_t bottom, std::size_t right) const {
        assert(top <= bottom && bottom < height_ && left <= right && right < width_);
        const std::size_t row_level = std::bit_width(bottom - top + 1) - 1;
        const std::size_t column_level = std::bit_width(right - left + 1) - 1;
        const std::size_t height = std::size_t{1} << row_level;
        const std::size_t width = std::size_t{1} << column_level;
        const auto& blocks = table_[row_level][column_level];

        const T top_left = blocks[top][left];
        const T top_right = blocks[top][right + 1 - width];
        const T bottom_left = blocks[bottom + 1 - height][left];
        const T bottom_right = blocks[bottom + 1 - height][right + 1 - width];
        return Monoid::combine(Monoid::combine(top_left, top_right),
                               Monoid::combine(bottom_left, bottom_right));
    }

private:
    std::size_t height_ = 0;
    std::size_t width_ = 0;
    std::vector<std::vector<std::vector<std::vector<T>>>> table_;
};

template <class T>
using SparseTableMin = SparseTable<MinMonoid<T>>;

template <class T>
using SparseTableMax = SparseTable<MaxMonoid<T>>;

template <class T>
using SparseTableGcd = SparseTable<GcdMonoid<T>>;

template <class T>
using SparseTableBitAnd = SparseTable<BitAndMonoid<T>>;

template <class T>
using SparseTableBitOr = SparseTable<BitOrMonoid<T>>;

template <class T>
using SparseTable2DMin = SparseTable2D<MinMonoid<T>>;

template <class T>
using SparseTable2DMax = SparseTable2D<MaxMonoid<T>>;

template <class T>
using SparseTable2DGcd = SparseTable2D<GcdMonoid<T>>;

template <class T>
using SparseTable2DBitAnd = SparseTable2D<BitAndMonoid<T>>;

template <class T>
using SparseTable2DBitOr = SparseTable2D<BitOrMonoid<T>>;

}  // namespace cp

