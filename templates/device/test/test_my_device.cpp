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

#include "my_qdmi/conformance.hpp"
#include "my_qdmi/device.h"

#include <cstddef>
#include <gtest/gtest.h>
#include <initializer_list>
#include <vector>

class QDMIImplementationTest : public ::testing::Test {
protected:
  MY_QDMI_Device_Session session = nullptr;

  void SetUp() override {
    ASSERT_EQ(MY_QDMI_device_initialize(), QDMI_SUCCESS)
        << "Failed to initialize the device";

    ASSERT_EQ(MY_QDMI_device_session_alloc(&session), QDMI_SUCCESS)
        << "Failed to allocate a session";

    ASSERT_EQ(MY_QDMI_device_session_init(session), QDMI_SUCCESS)
        << "Failed to initialize a session. Potential errors: Wrong or missing "
           "authentication information, device status is offline, or in "
           "maintenance. To provide credentials, take a look in " __FILE__
        << ":" << (__LINE__ - 4);
  }

  void TearDown() override {
    if (session != nullptr) {
      MY_QDMI_device_session_free(session);
    }
    EXPECT_EQ(MY_QDMI_device_finalize(), QDMI_SUCCESS);
  }
};

TEST_F(QDMIImplementationTest, DeviceConformance) {
  qdmi::conformance::check_device(session);
}

// These properties are part of this device's advertised capabilities.
TEST_F(QDMIImplementationTest, AdvertisedMetadata) {
  for (const auto property :
       {QDMI_DEVICE_PROPERTY_SITES, QDMI_DEVICE_PROPERTY_QUBITSNUM}) {
    EXPECT_EQ(MY_QDMI_device_session_query_device_property(session, property, 0,
                                                           nullptr, nullptr),
              QDMI_SUCCESS);
  }
}

TEST_F(QDMIImplementationTest, QueryStableDeviceId) {
  size_t size = 0;
  ASSERT_EQ(MY_QDMI_device_session_query_device_property(
                session, QDMI_DEVICE_PROPERTY_ID, 0, nullptr, &size),
            QDMI_SUCCESS);
  ASSERT_GT(size, 1U);
  std::vector<char> id(size);
  ASSERT_EQ(MY_QDMI_device_session_query_device_property(
                session, QDMI_DEVICE_PROPERTY_ID, size, id.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_STREQ(id.data(), MY_QDMI_DEVICE_ID);
}
