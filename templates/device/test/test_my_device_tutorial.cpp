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

#include "my_qdmi/device.h"

#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <string>

namespace {
class Tutorial : public testing::Test {
protected:
  MY_QDMI_Device_Session session = nullptr;
  MY_QDMI_Device_Job job = nullptr;

  void SetUp() override {
    ASSERT_EQ(MY_QDMI_device_initialize(), QDMI_SUCCESS)
        << "Complete checkpoint-1 before continuing.";
  }

  void TearDown() override {
    if (job != nullptr) {
      MY_QDMI_device_job_free(job);
    }
    if (session != nullptr) {
      MY_QDMI_device_session_free(session);
    }
    EXPECT_EQ(MY_QDMI_device_finalize(), QDMI_SUCCESS);
  }

  void open_session() {
    ASSERT_EQ(MY_QDMI_device_session_alloc(&session), QDMI_SUCCESS);
    ASSERT_NE(session, nullptr);
    constexpr auto token = std::to_array("tutorial");
    ASSERT_EQ(MY_QDMI_device_session_set_parameter(
                  session, QDMI_DEVICE_SESSION_PARAMETER_TOKEN, token.size(),
                  token.data()),
              QDMI_SUCCESS);
    ASSERT_EQ(MY_QDMI_device_session_init(session), QDMI_SUCCESS)
        << "Check token handling in checkpoint-2.";
  }
};

TEST_F(Tutorial, Checkpoint1) {
  // SetUp and TearDown check initialization and finalization.
}

TEST_F(Tutorial, Checkpoint2) {
  EXPECT_EQ(MY_QDMI_device_session_alloc(nullptr), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(MY_QDMI_device_session_alloc(&session), QDMI_SUCCESS);
  ASSERT_NE(session, nullptr);
  constexpr auto param = QDMI_DEVICE_SESSION_PARAMETER_TOKEN;
  EXPECT_EQ(MY_QDMI_device_session_set_parameter(session, param, 0, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(MY_QDMI_device_session_init(session), QDMI_ERROR_PERMISSIONDENIED)
      << "A support query must not set the token.";
  constexpr auto token = std::to_array("tutorial");
  EXPECT_EQ(MY_QDMI_device_session_set_parameter(
                session, param, token.size() - 1, token.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(MY_QDMI_device_session_set_parameter(session, param, token.size(),
                                                 token.data()),
            QDMI_SUCCESS);
  ASSERT_EQ(MY_QDMI_device_session_init(session), QDMI_SUCCESS);
  EXPECT_EQ(MY_QDMI_device_session_init(session), QDMI_ERROR_BADSTATE);
  EXPECT_EQ(MY_QDMI_device_session_set_parameter(session, param, token.size(),
                                                 token.data()),
            QDMI_ERROR_BADSTATE);
}

TEST_F(Tutorial, Checkpoint3) {
  const auto query = MY_QDMI_device_session_query_device_property;
  constexpr auto name = QDMI_DEVICE_PROPERTY_NAME;
  size_t size = 0;
  EXPECT_EQ(query(nullptr, name, 0, nullptr, &size),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(MY_QDMI_device_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(query(session, name, 0, nullptr, &size), QDMI_ERROR_BADSTATE);
  MY_QDMI_device_session_free(session);
  session = nullptr;
  ASSERT_NO_FATAL_FAILURE(open_session());
  ASSERT_EQ(query(session, name, 0, nullptr, &size), QDMI_SUCCESS);
  ASSERT_EQ(size, sizeof("Tutorial device"))
      << "Include the terminating null byte.";
  std::string text(size, '?');
  EXPECT_EQ(query(session, name, size - 1, text.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(query(session, name, size, text.data(), nullptr), QDMI_SUCCESS);
  EXPECT_EQ(text, std::string("Tutorial device", sizeof("Tutorial device")));
  size_t qubits = 0;
  ASSERT_EQ(query(session, QDMI_DEVICE_PROPERTY_QUBITSNUM, sizeof(qubits),
                  &qubits, &size),
            QDMI_SUCCESS);
  EXPECT_EQ(size, sizeof(qubits));
  EXPECT_EQ(qubits, 1U);
  EXPECT_EQ(query(session, QDMI_DEVICE_PROPERTY_CUSTOM1, 0, nullptr, &size),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(query(session, QDMI_DEVICE_PROPERTY_MAX, 0, nullptr, &size),
            QDMI_ERROR_INVALIDARGUMENT);
}

TEST_F(Tutorial, Checkpoint4) {
  ASSERT_NO_FATAL_FAILURE(open_session());
  const auto create = MY_QDMI_device_session_create_device_job;
  EXPECT_EQ(create(nullptr, &job), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(create(session, nullptr), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(create(session, &job), QDMI_SUCCESS);
  ASSERT_NE(job, nullptr);
  EXPECT_EQ(MY_QDMI_device_job_set_parameter(
                job, QDMI_DEVICE_JOB_PARAMETER_SHOTSNUM, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  const auto set = MY_QDMI_device_job_set_programs;
  constexpr auto format = QDMI_PROGRAM_FORMAT_QASM2;
  EXPECT_EQ(set(nullptr, format, 1, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(set(job, format, 0, nullptr, nullptr), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(set(job, format, 2, nullptr, nullptr), QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(set(job, format, 1, nullptr, nullptr), QDMI_SUCCESS);
  EXPECT_EQ(MY_QDMI_device_job_submit(job), QDMI_ERROR_BADSTATE)
      << "A format probe must not install a program.";

  constexpr auto program =
      std::to_array("OPENQASM 2.0; include \"qelib1.inc\"; qreg q[1]; h q[0];");
  auto source = program;
  const void *input = source.data();
  size_t bytes = source.size() - 1;
  EXPECT_EQ(set(job, format, 1, &bytes, &input), QDMI_ERROR_INVALIDARGUMENT);
  bytes = source.size();
  ASSERT_EQ(set(job, format, 1, &bytes, &input), QDMI_SUCCESS);
  source.front() = 'X';
  decltype(source) copy{};
  ASSERT_EQ(
      MY_QDMI_device_job_get_program(job, 0, copy.size(), copy.data(), &bytes),
      QDMI_SUCCESS);
  EXPECT_EQ(bytes, copy.size());
  EXPECT_EQ(copy, program) << "The job must own a copy of the input.";

  const auto get = MY_QDMI_device_job_get_results;
  constexpr auto result = QDMI_JOB_RESULT_PROBABILITIES_DENSE;
  EXPECT_EQ(get(job, 0, result, 0, nullptr, &bytes), QDMI_ERROR_BADSTATE);
  EXPECT_EQ(MY_QDMI_device_job_submit(nullptr), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(MY_QDMI_device_job_submit(job), QDMI_SUCCESS);
  EXPECT_EQ(MY_QDMI_device_job_submit(job), QDMI_ERROR_BADSTATE);
  EXPECT_EQ(set(job, format, 1, &bytes, &input), QDMI_ERROR_BADSTATE);
  QDMI_Job_Status status = QDMI_JOB_STATUS_CREATED;
  EXPECT_EQ(MY_QDMI_device_job_check(nullptr, &status),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(MY_QDMI_device_job_check(job, nullptr), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(MY_QDMI_device_job_check(job, &status), QDMI_SUCCESS);
  EXPECT_EQ(status, QDMI_JOB_STATUS_DONE);
  EXPECT_EQ(get(nullptr, 0, result, 0, nullptr, &bytes),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(get(job, 1, result, 0, nullptr, &bytes), QDMI_ERROR_OUTOFRANGE);
  EXPECT_EQ(get(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, &bytes),
            QDMI_ERROR_NOTSUPPORTED);
  ASSERT_EQ(get(job, 0, result, 0, nullptr, &bytes), QDMI_SUCCESS);
  std::array<double, 2> probabilities{};
  ASSERT_EQ(bytes, probabilities.size() * sizeof(double));
  EXPECT_EQ(get(job, 0, result, bytes - 1, probabilities.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(get(job, 0, result, bytes, probabilities.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(probabilities, (std::array{0.5, 0.5}));
}
} // namespace
