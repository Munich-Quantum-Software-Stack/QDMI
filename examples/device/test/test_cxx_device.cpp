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

#include "cxx_qdmi/conformance.hpp"
#include "cxx_qdmi/device.h"

#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <initializer_list>
#include <limits>
#include <string_view>
#include <vector>

namespace {

class QDMIImplementationTest : public ::testing::Test {
protected:
  CXX_QDMI_Device_Session session = nullptr;

  void SetUp() override {
    ASSERT_EQ(CXX_QDMI_device_initialize(), QDMI_SUCCESS)
        << "Failed to initialize the device";

    ASSERT_EQ(CXX_QDMI_device_session_alloc(&session), QDMI_SUCCESS)
        << "Failed to allocate a session";

    constexpr std::string_view token = "token";
    ASSERT_EQ(CXX_QDMI_device_session_set_parameter(
                  session, QDMI_DEVICE_SESSION_PARAMETER_TOKEN,
                  token.size() + 1, token.data()),
              QDMI_SUCCESS);

    ASSERT_EQ(CXX_QDMI_device_session_init(session), QDMI_SUCCESS)
        << "Failed to initialize a session. Potential errors: Wrong or missing "
           "authentication information, device status is offline, or in "
           "maintenance. To provide credentials, take a look in " __FILE__
        << ":" << (__LINE__ - 4);
  }

  void TearDown() override {
    CXX_QDMI_device_session_free(session);
    CXX_QDMI_device_finalize();
  }
};

TEST_F(QDMIImplementationTest, DeviceConformance) {
  qdmi::conformance::check_device(session, QDMI_PROGRAM_FORMAT_QASM2,
                                  "OPENQASM 2.0;\nqreg q[5];\n",
                                  "OPENQASM 2.0;\nqreg q[5];\nx q[0];\n");
}

// These properties are part of this device's advertised capabilities.
TEST_F(QDMIImplementationTest, AdvertisedMetadata) {
  for (const auto property :
       {QDMI_DEVICE_PROPERTY_SITES, QDMI_DEVICE_PROPERTY_QUBITSNUM}) {
    EXPECT_EQ(CXX_QDMI_device_session_query_device_property(
                  session, property, 0, nullptr, nullptr),
              QDMI_SUCCESS);
  }
}

TEST_F(QDMIImplementationTest, FailedSubmissionKeepsJobReady) {
  CXX_QDMI_Device_Job job = nullptr;
  ASSERT_EQ(CXX_QDMI_device_session_create_device_job(session, &job),
            QDMI_SUCCESS);
  constexpr auto program = std::to_array("OPENQASM 2.0;\nqreg q[5];\n");
  constexpr size_t size = program.size();
  const std::array<const void *, 1> programs{program.data()};
  ASSERT_EQ(CXX_QDMI_device_job_set_programs(job, QDMI_PROGRAM_FORMAT_QASM2, 1,
                                             &size, programs.data()),
            QDMI_SUCCESS);
  const size_t huge_shots = std::numeric_limits<size_t>::max();
  ASSERT_EQ(
      CXX_QDMI_device_job_set_parameter(job, QDMI_DEVICE_JOB_PARAMETER_SHOTSNUM,
                                        sizeof(huge_shots), &huge_shots),
      QDMI_SUCCESS);
  EXPECT_EQ(CXX_QDMI_device_job_submit(job), QDMI_ERROR_FATAL);

  QDMI_Job_Status status = QDMI_JOB_STATUS_RUNNING;
  EXPECT_EQ(CXX_QDMI_device_job_check(job, &status), QDMI_SUCCESS);
  EXPECT_EQ(status, QDMI_JOB_STATUS_CREATED);
  const size_t shots = 2;
  ASSERT_EQ(CXX_QDMI_device_job_set_parameter(
                job, QDMI_DEVICE_JOB_PARAMETER_SHOTSNUM, sizeof(shots), &shots),
            QDMI_SUCCESS);
  EXPECT_EQ(CXX_QDMI_device_job_submit(job), QDMI_SUCCESS);
  CXX_QDMI_device_job_free(job);
}

TEST_F(QDMIImplementationTest, QueryStableDeviceId) {
  size_t size = 0;
  ASSERT_EQ(CXX_QDMI_device_session_query_device_property(
                session, QDMI_DEVICE_PROPERTY_ID, 0, nullptr, &size),
            QDMI_SUCCESS);
  ASSERT_GT(size, 1U);
  std::vector<char> id(size);
  ASSERT_EQ(CXX_QDMI_device_session_query_device_property(
                session, QDMI_DEVICE_PROPERTY_ID, size, id.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_STREQ(id.data(), CXX_QDMI_DEVICE_ID);
}
} // namespace
