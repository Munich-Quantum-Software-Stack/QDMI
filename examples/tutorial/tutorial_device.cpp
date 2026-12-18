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

//! [lifecycle]
#include "my_qdmi/device.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <new>
#include <span>
#include <string>
#include <string_view>

int MY_QDMI_device_initialize() { return QDMI_SUCCESS; }

int MY_QDMI_device_finalize() { return QDMI_SUCCESS; }
//! [lifecycle]

//! [session]
struct MY_QDMI_Device_Session_impl_d {
  bool has_token = false;
  bool initialized = false;
};

int MY_QDMI_device_session_alloc(MY_QDMI_Device_Session *session) {
  if (session == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  *session = new (std::nothrow) MY_QDMI_Device_Session_impl_d;
  return *session == nullptr ? QDMI_ERROR_OUTOFMEM : QDMI_SUCCESS;
}

int MY_QDMI_device_session_set_parameter(MY_QDMI_Device_Session session,
                                         QDMI_Device_Session_Parameter param,
                                         size_t size, const void *value) {
  if (session == nullptr || (value != nullptr && size == 0) ||
      QDMI_IS_INVALID_ENUM_VALUE(param, QDMI_DEVICE_SESSION_PARAMETER)) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (session->initialized) {
    return QDMI_ERROR_BADSTATE;
  }
  if (param != QDMI_DEVICE_SESSION_PARAMETER_TOKEN) {
    return QDMI_ERROR_NOTSUPPORTED;
  }
  if (value != nullptr) {
    const std::string_view token(static_cast<const char *>(value), size);
    if (token.find('\0') != token.size() - 1) {
      return QDMI_ERROR_INVALIDARGUMENT;
    }
    session->has_token = token.size() > 1;
  }
  return QDMI_SUCCESS;
}

int MY_QDMI_device_session_init(MY_QDMI_Device_Session session) {
  if (session == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (session->initialized) {
    return QDMI_ERROR_BADSTATE;
  }
  if (!session->has_token) {
    return QDMI_ERROR_PERMISSIONDENIED;
  }
  session->initialized = true;
  return QDMI_SUCCESS;
}

void MY_QDMI_device_session_free(MY_QDMI_Device_Session session) {
  delete session;
}
//! [session]

//! [properties]
namespace {
template <typename T, size_t Extent>
int Copy_result(std::span<T, Extent> source, size_t size, void *value,
                size_t *size_ret) {
  const auto bytes = source.size_bytes();
  if (value != nullptr) {
    if (size < bytes) {
      return QDMI_ERROR_INVALIDARGUMENT;
    }
    std::memcpy(value, source.data(), bytes);
  }
  if (size_ret != nullptr) {
    *size_ret = bytes;
  }
  return QDMI_SUCCESS;
}
} // namespace

int MY_QDMI_device_session_query_device_property(MY_QDMI_Device_Session session,
                                                 QDMI_Device_Property prop,
                                                 size_t size, void *value,
                                                 size_t *size_ret) {
  if (session == nullptr ||
      QDMI_IS_INVALID_ENUM_VALUE(prop, QDMI_DEVICE_PROPERTY)) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (!session->initialized) {
    return QDMI_ERROR_BADSTATE;
  }
  constexpr auto id = std::to_array(MY_QDMI_DEVICE_ID);
  constexpr auto name = std::to_array("Tutorial device");
  constexpr size_t qubits = 1;
  switch (prop) {
  case QDMI_DEVICE_PROPERTY_ID:
    return Copy_result(std::span{id}, size, value, size_ret);
  case QDMI_DEVICE_PROPERTY_NAME:
    return Copy_result(std::span{name}, size, value, size_ret);
  case QDMI_DEVICE_PROPERTY_QUBITSNUM:
    return Copy_result(std::span{&qubits, 1}, size, value, size_ret);
  default:
    return QDMI_ERROR_NOTSUPPORTED;
  }
}
//! [properties]

//! [program]
struct MY_QDMI_Device_Job_impl_d {
  std::string program;
  QDMI_Job_Status status = QDMI_JOB_STATUS_CREATED;
};

int MY_QDMI_device_session_create_device_job(MY_QDMI_Device_Session session,
                                             MY_QDMI_Device_Job *job) {
  if (session == nullptr || job == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (!session->initialized) {
    return QDMI_ERROR_BADSTATE;
  }
  *job = new (std::nothrow) MY_QDMI_Device_Job_impl_d;
  return *job == nullptr ? QDMI_ERROR_OUTOFMEM : QDMI_SUCCESS;
}

void MY_QDMI_device_job_free(MY_QDMI_Device_Job job) { delete job; }

int MY_QDMI_device_job_set_parameter(MY_QDMI_Device_Job job,
                                     QDMI_Device_Job_Parameter param,
                                     size_t size, const void *value) {
  if (job == nullptr || (value != nullptr && size == 0) ||
      QDMI_IS_INVALID_ENUM_VALUE(param, QDMI_DEVICE_JOB_PARAMETER)) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  return job->status == QDMI_JOB_STATUS_CREATED ? QDMI_ERROR_NOTSUPPORTED
                                                : QDMI_ERROR_BADSTATE;
}

int MY_QDMI_device_job_set_programs(MY_QDMI_Device_Job job,
                                    QDMI_Program_Format format, size_t count,
                                    const size_t *sizes,
                                    const void *const *programs) {
  if (job == nullptr || count == 0 ||
      QDMI_IS_INVALID_ENUM_VALUE(format, QDMI_PROGRAM_FORMAT)) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (job->status != QDMI_JOB_STATUS_CREATED) {
    return QDMI_ERROR_BADSTATE;
  }
  if (format != QDMI_PROGRAM_FORMAT_QASM2 || count != 1) {
    return QDMI_ERROR_NOTSUPPORTED;
  }
  if (programs == nullptr) {
    return QDMI_SUCCESS;
  }
  if (sizes == nullptr || sizes[0] == 0 || programs[0] == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  const std::string_view text(static_cast<const char *>(programs[0]), sizes[0]);
  if (text.find('\0') != text.size() - 1) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  try {
    job->program = text;
  } catch (const std::bad_alloc &) {
    return QDMI_ERROR_OUTOFMEM;
  } catch (...) {
    return QDMI_ERROR_FATAL;
  }
  return QDMI_SUCCESS;
}

int MY_QDMI_device_job_get_program(MY_QDMI_Device_Job job, size_t index,
                                   size_t size, void *data, size_t *size_ret) {
  if (job == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (job->program.empty()) {
    return QDMI_ERROR_BADSTATE;
  }
  if (index != 0) {
    return QDMI_ERROR_OUTOFRANGE;
  }
  return Copy_result(std::span{job->program}, size, data, size_ret);
}
//! [program]

//! [result]
int MY_QDMI_device_job_submit(MY_QDMI_Device_Job job) {
  if (job == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (job->program.empty() || job->status != QDMI_JOB_STATUS_CREATED) {
    return QDMI_ERROR_BADSTATE;
  }
  job->status = QDMI_JOB_STATUS_DONE;
  return QDMI_SUCCESS;
}

int MY_QDMI_device_job_check(MY_QDMI_Device_Job job, QDMI_Job_Status *status) {
  if (job == nullptr || status == nullptr) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  *status = job->status;
  return QDMI_SUCCESS;
}

int MY_QDMI_device_job_get_results(MY_QDMI_Device_Job job, size_t index,
                                   QDMI_Job_Result result, size_t size,
                                   void *data, size_t *size_ret) {
  if (job == nullptr || QDMI_IS_INVALID_ENUM_VALUE(result, QDMI_JOB_RESULT)) {
    return QDMI_ERROR_INVALIDARGUMENT;
  }
  if (index != 0 || job->program.empty()) {
    return QDMI_ERROR_OUTOFRANGE;
  }
  if (job->status != QDMI_JOB_STATUS_DONE) {
    return QDMI_ERROR_BADSTATE;
  }
  if (result != QDMI_JOB_RESULT_PROBABILITIES_DENSE) {
    return QDMI_ERROR_NOTSUPPORTED;
  }
  constexpr std::array probabilities{0.5, 0.5};
  return Copy_result(std::span{probabilities}, size, data, size_ret);
}
//! [result]

// The remaining entry points are outside the scope of the tutorial.
int MY_QDMI_device_session_retrieve_device_job_by_id(
    MY_QDMI_Device_Session /*session*/, const char * /*id*/,
    MY_QDMI_Device_Job * /*job*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
int MY_QDMI_device_job_get_program_status(MY_QDMI_Device_Job /*job*/,
                                          size_t /*index*/,
                                          QDMI_Job_Status * /*status*/) {
  return QDMI_ERROR_NOTSUPPORTED;
}
int MY_QDMI_device_job_query_property(MY_QDMI_Device_Job /*job*/,
                                      QDMI_Device_Job_Property /*prop*/,
                                      size_t /*size*/, void * /*value*/,
                                      size_t * /*size_ret*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
int MY_QDMI_device_job_cancel(MY_QDMI_Device_Job /*job*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
int MY_QDMI_device_job_wait(MY_QDMI_Device_Job /*job*/, size_t /*timeout*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
int MY_QDMI_device_session_query_site_property(
    MY_QDMI_Device_Session /*session*/, MY_QDMI_Site /*site*/,
    QDMI_Site_Property /*prop*/, size_t /*size*/, void * /*value*/,
    size_t * /*size_ret*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
int MY_QDMI_device_session_query_operation_property(
    MY_QDMI_Device_Session /*session*/, MY_QDMI_Operation /*operation*/,
    size_t /*num_sites*/, const MY_QDMI_Site * /*sites*/, size_t /*num_params*/,
    const double * /*params*/, QDMI_Operation_Property /*prop*/,
    size_t /*size*/, void * /*value*/, size_t * /*size_ret*/) {
  return QDMI_ERROR_NOTIMPLEMENTED;
}
