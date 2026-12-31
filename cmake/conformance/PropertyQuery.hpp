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
#include <cstddef>
#include <cstring>
#include <functional>
#include <gtest/gtest.h>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace qdmi::conformance::detail {

// Each pass checks the returned values and their relationships using one ABI
// calling convention, including devices that branch on size_ret.
struct Buffer_variant {
  bool oversized;
  bool return_size;

  template <class Query, class T>
  [[nodiscard]] bool retrieve(Query query, size_t bytes,
                              std::span<T> storage) const {
    auto raw = std::as_writable_bytes(storage);
    constexpr auto guard = std::byte{0x7f};
    const auto intact = [&](size_t end) {
      return std::ranges::all_of(raw.subspan(end),
                                 [](auto byte) { return byte == guard; });
    };
    constexpr auto unset = std::numeric_limits<size_t>::max();
    size_t actual = unset;
    auto *const size_ret = return_size ? &actual : nullptr;
    if (bytes != 0 && !oversized) {
      std::ranges::fill(raw.subspan(bytes - 1), guard);
      EXPECT_EQ(query(bytes - 1, storage.data(), size_ret),
                QDMI_ERROR_INVALIDARGUMENT);
      EXPECT_TRUE(intact(bytes - 1))
          << "short query wrote past its destination";
    }

    // The short read may have modified the payload. Start with safe defaults
    // for handles and a non-NUL sentinel for strings.
    std::ranges::fill(storage, T{});
    std::ranges::fill(raw.subspan(std::is_same_v<T, char> ? 0 : bytes), guard);
    actual = unset;
    const size_t capacity = bytes + (oversized ? sizeof(T) : 0);
    const auto status = query(capacity, storage.data(), size_ret);
    EXPECT_EQ(status, QDMI_SUCCESS);
    const bool in_bounds = intact(bytes == 0 ? 0 : capacity);
    EXPECT_TRUE(in_bounds) << "query wrote past its destination";
    if (return_size) {
      EXPECT_EQ(actual, bytes);
    }
    return status == QDMI_SUCCESS && in_bounds &&
           (!return_size || actual == bytes);
  }
};

inline bool Valid_status(const QDMI_Device_Status &status) {
  std::underlying_type_t<QDMI_Device_Status> bits{};
  std::memcpy(&bits, &status, sizeof(bits));
  if (std::cmp_less(bits, 0) ||
      !std::cmp_less(bits, static_cast<int>(QDMI_DEVICE_STATUS_MAX))) {
    ADD_FAILURE() << "invalid device status " << bits;
    return false;
  }
  return true;
}

// Bind the session (and, for site/operation queries, the object) once.
template <class Query, class CheckNull> struct Properties {
  Query query;
  CheckNull check_null;
  Buffer_variant variant;

  // Reads also run conformance checks when the caller ignores the value.
  template <class T, class Enum>
  auto read_array(Enum property) const { // NOLINT(modernize-use-nodiscard)
    return read<T, true>(property);
  }

  template <class T, bool list = false, class Enum>
  auto read(Enum property) const // NOLINT(modernize-use-nodiscard)
      -> std::optional<std::conditional_t<list, std::vector<T>, T>> {
    SCOPED_TRACE(::testing::Message()
                 << "property " << static_cast<int>(property));
    const auto get = std::bind_front(query, property);
    constexpr auto unset = std::numeric_limits<size_t>::max();
    size_t bytes = unset;
    const auto status = get(0, nullptr, &bytes);
    const bool first = !variant.oversized && !variant.return_size;
    if (first) {
      EXPECT_EQ(get(0, nullptr, nullptr), status);
      EXPECT_EQ(get(unset, nullptr, nullptr), status);
    }
    if (status == QDMI_ERROR_NOTSUPPORTED) {
      return {};
    }
    EXPECT_EQ(status, QDMI_SUCCESS);
    if (status != QDMI_SUCCESS) {
      return {};
    }
    if (first) {
      check_null(property);
    }
    if (bytes > size_t{64} * 1024U * 1024U || bytes % sizeof(T) != 0 ||
        (!list && bytes != sizeof(T))) {
      ADD_FAILURE() << "invalid payload size " << bytes;
      return {};
    }

    const size_t count = bytes / sizeof(T);
    std::conditional_t<list, std::vector<T>, std::array<T, 3>> storage{};
    if constexpr (list) {
      storage.resize(count + 2);
    }
    if (!variant.retrieve(get, bytes, std::span<T>{storage})) {
      return {};
    }
    // Check nontrivial representations before the first typed load.
    if constexpr (std::is_same_v<T, bool> &&
                  std::has_unique_object_representations_v<bool>) {
      if (std::ranges::none_of(std::array{false, true}, [&](const bool &valid) {
            return std::memcmp(storage.data(), &valid, sizeof(bool)) == 0;
          })) {
        ADD_FAILURE() << "invalid bool representation";
        return {};
      }
    } else if constexpr (std::is_same_v<T, QDMI_Device_Status_Snapshot>) {
      const auto &item = storage.front();
      if (!Valid_status(item.status)) {
        return {};
      }
      EXPECT_LE(item.has_status, 1);
      EXPECT_LE(item.has_queue_length, 1);
    } else if constexpr (std::is_same_v<T, QDMI_Device_Status>) {
      if (!std::ranges::all_of(std::span{storage}.first(count), Valid_status)) {
        return {};
      }
    } else if constexpr (std::is_same_v<T, QDMI_Program_Format>) {
      for (const T &item : std::span{storage}.first(count)) {
        std::underlying_type_t<T> bits{};
        std::memcpy(&bits, &item, sizeof(bits));
        if (std::cmp_less(bits, 0) ||
            QDMI_IS_INVALID_ENUM_VALUE(bits, QDMI_PROGRAM_FORMAT) ||
            bits == 6 || bits == 9) {
          ADD_FAILURE() << "invalid program format " << bits;
          return {};
        }
      }
    } else if constexpr (std::is_same_v<T, char>) {
      if (count == 0 || storage.at(count - 1) != '\0') {
        ADD_FAILURE() << "string has no terminating NUL";
        return {};
      }
      if (std::memchr(storage.data(), '\0', count - 1) != nullptr) {
        ADD_FAILURE() << "string contains an embedded NUL";
        return {};
      }
    }
    if constexpr (list) {
      storage.resize(count);
      return storage;
    } else {
      return storage.front();
    }
  }
};

template <class Query, class CheckNull>
Properties(Query, CheckNull, Buffer_variant) -> Properties<Query, CheckNull>;
} // namespace qdmi::conformance::detail
