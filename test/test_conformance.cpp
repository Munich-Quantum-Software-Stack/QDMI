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

#include "PropertyQuery.hpp"
#include "qdmi/constants.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>
#include <span>
#include <type_traits>
#include <vector>

namespace {
using qdmi::conformance::detail::Properties;

// Return arbitrary bytes, including representations a conforming device cannot
// produce. The reader must diagnose them before interpreting the payload.
auto Bytes(std::span<const std::byte> payload, bool overwrite = false) {
  return [=](int, size_t capacity, void *value, size_t *size_ret) {
    if (value != nullptr && capacity < payload.size()) {
      return QDMI_ERROR_INVALIDARGUMENT;
    }
    if (size_ret != nullptr) {
      *size_ret = payload.size();
    }
    if (value != nullptr) {
      if (!payload.empty()) {
        std::memcpy(value, payload.data(), payload.size());
      }
      if (overwrite) {
        static_cast<std::byte *>(value)[capacity] = std::byte{0};
      }
    }
    return QDMI_SUCCESS;
  };
}

TEST(ConformanceReader, ChecksDestinationBoundsAndEmptyResults) {
  const std::array value{size_t{7}};
  const auto bytes = std::as_bytes(std::span{value});
  for (const bool oversized : {false, true}) {
    const Properties corrupt{Bytes(bytes, true),
                             [](int) {},
                             {.oversized = oversized, .return_size = true}};
    EXPECT_NONFATAL_FAILURE((void)corrupt.read<size_t>(0),
                            "past its destination");
    const Properties empty{
        Bytes({}), [](int) {}, {.oversized = oversized, .return_size = false}};
    const auto result = empty.read_array<size_t>(0);
    EXPECT_EQ(result, std::vector<size_t>{});
  }
}

TEST(ConformanceReader, RejectsMalformedPayloads) {
  std::array<std::byte, sizeof(QDMI_Device_Status)> invalid{};
  invalid.fill(std::byte{0xff});
  const Properties query{
      Bytes(invalid), [](int) {}, {.oversized = false, .return_size = true}};
  EXPECT_NONFATAL_FAILURE((void)query.read<QDMI_Device_Status>(0),
                          "invalid device status");
  EXPECT_NONFATAL_FAILURE((void)query.read_array<char>(0), "terminating NUL");
  if constexpr (std::has_unique_object_representations_v<bool>) {
    std::array<std::byte, sizeof(bool)> invalid_bool{};
    invalid_bool.fill(std::byte{0x42});
    const Properties boolean{Bytes(invalid_bool),
                             [](int) {},
                             {.oversized = false, .return_size = true}};
    EXPECT_NONFATAL_FAILURE((void)boolean.read<bool>(0),
                            "invalid bool representation");
  }
  const Properties missing{
      [](int, size_t, void *, size_t *) { return QDMI_SUCCESS; },
      [](int) {},
      {.oversized = false, .return_size = true}};
  EXPECT_NONFATAL_FAILURE((void)missing.read<size_t>(0),
                          "invalid payload size");
}
} // namespace
