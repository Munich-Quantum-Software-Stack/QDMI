/*
 * Copyright (c) 2024 - 2026 QDMI Maintainers
 * All rights reserved.
 *
 * Licensed under the Apache License v2.0 with LLVM Exceptions (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * https://llvm.org/LICENSE.txt
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 * License for the specific language governing permissions and limitations under
 * the License.
 *
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#pragma once

#include "qdmi/constants.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <gtest/gtest.h>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace qdmi::conformance::detail {

struct Buffer_variant {
  bool oversized;
  bool return_size;
};

// Bind the session (and, for site/operation queries, the object) once.
// A missing result means an optional property was unsupported or a check
// failed.
template <class Query, class CheckNull> struct Properties {
  Query query;
  CheckNull check_null;
  Buffer_variant variant;

  Properties(Query function, CheckNull null_check, Buffer_variant buffer)
      : query(std::move(function)), check_null(std::move(null_check)),
        variant(buffer) {}

  template <class T, class Enum> auto read_array(Enum property) const {
    return read<T, true>(property);
  }

  // The assertions also run when the caller only checks a property's shape.
  template <class T, bool list = false, class Enum>
  auto read(Enum property) const { // NOLINT(modernize-use-nodiscard)
    using Result = std::optional<std::conditional_t<list, std::vector<T>, T>>;
    SCOPED_TRACE(::testing::Message()
                 << "property " << static_cast<int>(property));

    constexpr auto unset = std::numeric_limits<size_t>::max();
    size_t bytes = unset;
    const auto status = query(property, 0, nullptr, &bytes);
    // Size is ignored without a destination. Do the argument probes only once.
    if (!variant.oversized && !variant.return_size) {
      EXPECT_EQ(query(property, 0, nullptr, nullptr), status);
      EXPECT_EQ(query(property, unset, nullptr, nullptr), status);
    }
    if (status == QDMI_ERROR_NOTSUPPORTED) {
      return Result{};
    }
    EXPECT_EQ(status, QDMI_SUCCESS);
    if (status != QDMI_SUCCESS) {
      return Result{};
    }
    if (!variant.oversized && !variant.return_size) {
      check_null(property);
    }
    // Bound the harness allocation even if the provider forgets to write
    // size_ret.
    if (bytes > size_t{64} * 1024U * 1024U || bytes % sizeof(T) != 0 ||
        (!list && bytes != sizeof(T))) {
      ADD_FAILURE() << "invalid payload size " << bytes;
      return Result{};
    }

    const size_t count = bytes / sizeof(T);
    std::conditional_t<list, std::vector<T>, std::array<T, 3>> storage{};
    if constexpr (list) {
      storage.resize(count + 2);
    }
    void *const data = storage.data();
    size_t actual = unset;
    auto *const size_ret = variant.return_size ? &actual : nullptr;
    auto raw = std::as_writable_bytes(std::span{storage});
    constexpr auto guard = std::byte{0x7f};
    const auto check_guard = [&](size_t limit) {
      EXPECT_TRUE(std::ranges::all_of(raw.subspan(limit), [](auto b) {
        return b == guard;
      })) << "query wrote past its destination";
    };
    if (bytes != 0 && !variant.oversized) {
      std::ranges::fill(raw.subspan(bytes - 1), guard);
      EXPECT_EQ(query(property, bytes - 1, data, size_ret),
                QDMI_ERROR_INVALIDARGUMENT);
      check_guard(bytes - 1);
    }
    // A failing short read may overwrite the advertised bytes.
    std::ranges::fill(storage, T{});
    if constexpr (std::is_same_v<T, char>) {
      std::ranges::fill(raw, guard);
    } else {
      std::ranges::fill(raw.subspan(bytes), guard);
    }

    actual = unset;
    const auto capacity = bytes + (variant.oversized ? sizeof(T) : 0);
    const auto result = query(property, capacity, data, size_ret);
    EXPECT_EQ(result, QDMI_SUCCESS);
    if (result != QDMI_SUCCESS) {
      return Result{};
    }
    if (size_ret != nullptr && actual != bytes) {
      ADD_FAILURE() << "expected " << bytes << " bytes, retrieval reported "
                    << actual;
      return Result{};
    }
    check_guard(bytes == 0 ? 0 : capacity);
    if constexpr (std::is_same_v<T, bool> &&
                  std::has_unique_object_representations_v<bool>) {
      using Bytes = std::array<std::byte, sizeof(bool)>;
      const auto payload = raw.first(sizeof(bool));
      if (!std::ranges::equal(payload, std::bit_cast<Bytes>(false)) &&
          !std::ranges::equal(payload, std::bit_cast<Bytes>(true))) {
        ADD_FAILURE() << "invalid bool representation";
        return Result{};
      }
    }
    // Inspect the representation before loading an out-of-range C enum.
    if constexpr (std::is_enum_v<T> && !std::is_same_v<T, std::byte>) {
      for (const T &item : std::span{storage}.first(count)) {
        const auto bits = std::bit_cast<std::underlying_type_t<T>>(item);
        if constexpr (std::is_same_v<T, QDMI_Device_Status>) {
          if (!std::cmp_less(bits, static_cast<int>(QDMI_DEVICE_STATUS_MAX)) ||
              std::cmp_less(bits, 0)) {
            ADD_FAILURE() << "invalid device status " << bits;
            return Result{};
          }
        } else {
          static_assert(std::is_same_v<T, QDMI_Program_Format>);
          if (std::cmp_less(bits, 0) ||
              QDMI_IS_INVALID_ENUM_VALUE(bits, QDMI_PROGRAM_FORMAT) ||
              bits == 6 || bits == 9) {
            ADD_FAILURE() << "invalid program format " << bits;
            return Result{};
          }
        }
      }
    }
    if constexpr (std::is_same_v<T, char>) {
      if (bytes == 0 || storage.at(bytes - 1) != '\0') {
        ADD_FAILURE() << "string has no terminating NUL";
        return Result{};
      }
    }
    if constexpr (list) {
      storage.resize(count);
      return Result{std::move(storage)};
    } else {
      return Result{storage.front()};
    }
  }
};
} // namespace qdmi::conformance::detail
