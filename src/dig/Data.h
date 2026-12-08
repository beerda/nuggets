/**********************************************************************
 * nuggets: An R framework for exploration of patterns in data
 * Copyright (C) 2026 Michal Burda
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 **********************************************************************/


#pragma once

#include "../common.h"
#include <xsimd/xsimd.hpp>


class Data {
public:
    Data(const List& dataList,
         const LogicalVector& isConditionVec,
         const LogicalVector& isFocusVec)
        : dataList(dataList),
          isConditionVec(isConditionVec),
          isFocusVec(isFocusVec)
    {
        if (dataList.size() != isConditionVec.size() || dataList.size() != isFocusVec.size()) {
            throw std::invalid_argument("Data: data, isCondition and isFocus vectors must have the same length");
        }
    }

    inline size_t size() const
    { return dataList.size(); }

    inline bool isCondition(const size_t i) const
    { return isConditionVec[i]; }

    inline bool isFocus(const size_t i) const
    { return isFocusVec[i]; }

    inline SEXP operator[](size_t i) const
    { return dataList[i]; }

    inline bool allLogical() const
    {
        bool allLogical = true;
        for (size_t i = 0; i < size(); ++i) {
            if (!isCondition(i) && !isFocus(i)) {
                continue;
            }
            if (!Rf_isLogical((*this)[i])) {
                allLogical = false;
                break;
            }
        }

        return allLogical;
    }

    size_t countTrueValues() const
    {
        using batch_type = xsimd::batch<int32_t>;
        constexpr size_t simd_size = batch_type::size;
        constexpr size_t chunk = size_t(1) << 32;
        size_t count = 0;

        for (size_t i = 0; i < size(); ++i) {
            if (!isCondition(i) && !isFocus(i)) {
                continue;
            }
            LogicalVector vec = (*this)[i];
            const int* raw = vec.begin();
            const size_t n = vec.size();
            const size_t n_simd = n - n % simd_size;

            size_t j = 0;
            for (; j < n_simd; ) {
                batch_type acc(0);
                const size_t end = std::min(j + chunk, n_simd);
                for (; j < end; j += simd_size) {
                    acc += batch_type::load_unaligned(raw + j);
                }
                count += xsimd::reduce_add(acc);
            }

            for (; j < n; ++j) {
                count += raw[j];
            }
        }

        return count;
    }

private:
    const List& dataList;
    const LogicalVector& isConditionVec;
    const LogicalVector& isFocusVec;
};
