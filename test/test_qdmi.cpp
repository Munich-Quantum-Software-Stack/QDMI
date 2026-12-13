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
#include "example_fomac.hpp"
#include "example_tool.hpp"
#include "qdmi/client.h"
#include "qdmi/constants.h"
#include "utils/test_impl.hpp"

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <gmock/gmock.h>
#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>
#include <random>
#include <sstream>
extern "C" {
#include <stdlib.h>
}
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
static_assert(QDMI_JOB_PARAMETER_SHOTSNUM == 2);
static_assert(QDMI_DEVICE_JOB_PARAMETER_SHOTSNUM == 2);
static_assert(QDMI_VERSION_MAJOR(QDMI_MAKE_VERSION(2, 1, 3)) == 2U);
static_assert(QDMI_VERSION_MINOR(QDMI_MAKE_VERSION(2, 1, 3)) == 1U);
static_assert(QDMI_VERSION_PATCH(QDMI_MAKE_VERSION(2, 1, 3)) == 3U);
static_assert(QDMI_IS_INVALID_ENUM_VALUE(QDMI_DEVICE_PROPERTY_MAX,
                                         QDMI_DEVICE_PROPERTY));

constexpr auto QASM2_FORMAT = QDMI_PROGRAM_FORMAT_QASM2;
constexpr auto QIR_BASE_TEXT_FORMAT = QDMI_PROGRAM_FORMAT_QIRBASESTRING;
constexpr auto QIR_BASE_BINARY_FORMAT = QDMI_PROGRAM_FORMAT_QIRBASEMODULE;

[[nodiscard]] constexpr QDMI_Program_Capability
Capability(QDMI_Program_Format format, uint32_t kind, uint32_t constraint,
           uint32_t value) {
  return {
      .format = format, .kind = kind, .constraint = constraint, .value = value};
}

/// Hash function for a pair
struct Pair_hash {
  template <class T, class U>
  auto operator()(const std::pair<T, U> &p) const noexcept -> std::size_t {
    // Use the hash of the first and second element of the pair
    return std::hash<T>{}(p.first) ^ std::hash<U>{}(p.second);
  }
};
} // namespace

// A conforming example only exercises the reader's success paths. Feed the
// same reader malformed bytes so it has to diagnose them before a typed load.
TEST(QDMIConformanceTest, RejectsMalformedPropertyResults) {
  using qdmi::conformance::detail::Properties;
  for (const bool oversized : {false, true}) {
    const auto malformed = [oversized](size_t bytes, bool overrun = false) {
      const auto query = [=](int, size_t capacity, void *out,
                             size_t *size_ret) {
        if (out != nullptr && capacity < bytes) {
          return QDMI_ERROR_INVALIDARGUMENT;
        }
        if (size_ret != nullptr) {
          *size_ret = bytes;
        }
        if (out != nullptr) {
          std::memset(out, 0x42, overrun ? capacity + 1 : bytes);
        }
        return QDMI_SUCCESS;
      };
      return Properties{
          .query = query,
          .check_null = [](int) {},
          .variant = {.oversized = oversized, .return_size = true},
      };
    };
    const auto reader = malformed(sizeof(QDMI_Device_Status));
    EXPECT_NONFATAL_FAILURE((void)reader.read<QDMI_Device_Status>(0),
                            "invalid device status");
    EXPECT_NONFATAL_FAILURE((void)reader.read_array<char>(0),
                            "terminating NUL");
    if constexpr (std::has_unique_object_representations_v<bool>) {
      EXPECT_NONFATAL_FAILURE((void)malformed(sizeof(bool)).read<bool>(0),
                              "invalid bool representation");
    }
    EXPECT_NONFATAL_FAILURE((void)malformed(0).read_array<char>(0),
                            "terminating NUL");
    EXPECT_EQ(malformed(0).read_array<size_t>(0), std::vector<size_t>{});
    for (const size_t bytes : {size_t{0}, sizeof(size_t)}) {
      EXPECT_NONFATAL_FAILURE(
          (void)malformed(bytes, true).read_array<size_t>(0),
          "past its destination");
    }
  }
  const Properties missing_size{
      .query = [](int, size_t, void *, size_t *) { return QDMI_SUCCESS; },
      .check_null = [](int) {},
      .variant = {.oversized = false, .return_size = true},
  };
  EXPECT_NONFATAL_FAILURE((void)missing_size.read<size_t>(0),
                          "invalid payload size");
}

TEST(QDMIConformanceTest, ProgramCapabilitiesByFormat) {
  using qdmi::conformance::detail::Check_program_capabilities;
  constexpr auto qasm = QDMI_PROGRAM_FORMAT_QASM3;
  constexpr auto qir = QDMI_PROGRAM_FORMAT_QIRADAPTIVESTRING;
  constexpr std::array formats{qasm, qir, QIR_BASE_TEXT_FORMAT};
  constexpr auto version = QDMI_PROGRAM_CAPABILITY_VERSION;
  constexpr auto loop = QDMI_PROGRAM_CAPABILITY_COUNTEDITERATION;
  constexpr auto iterations = QDMI_PROGRAM_CONSTRAINT_MAXITERATIONCOUNT;
  constexpr auto none = QDMI_PROGRAM_CONSTRAINT_NONE;
  // Two QASM versions share a single limit. QIR has an independent limit
  // and Base QIR only reports version information.
  std::array report{
      Capability(qasm, version, none, QDMI_MAKE_VERSION(3, 0, 0)),
      Capability(qir, loop, iterations, 16),
      Capability(qasm, loop, iterations, 4),
      Capability(qir, loop, QDMI_PROGRAM_CONSTRAINT_MAXNESTINGDEPTH, 2),
      Capability(qasm, version, none, QDMI_MAKE_VERSION(3, 1, 0)),
      Capability(qasm, QDMI_PROGRAM_CAPABILITY_FORWARDBRANCHING, none, 0),
      Capability(QIR_BASE_TEXT_FORMAT, version, none,
                 QDMI_MAKE_VERSION(1, 0, 0)),
  };
  EXPECT_TRUE(Check_program_capabilities(formats, {}));
  EXPECT_TRUE(Check_program_capabilities(formats, report));
  std::ranges::reverse(report);
  EXPECT_TRUE(Check_program_capabilities(formats, report));
}

TEST(QDMIConformanceTest, RejectsInvalidProgramCapabilities) {
  using qdmi::conformance::detail::Check_program_capabilities;
  constexpr auto format = QDMI_PROGRAM_FORMAT_QASM3;
  constexpr std::array formats{format};
  constexpr auto loop = QDMI_PROGRAM_CAPABILITY_COUNTEDITERATION;
  constexpr auto iterations = QDMI_PROGRAM_CONSTRAINT_MAXITERATIONCOUNT;
  constexpr auto none = QDMI_PROGRAM_CONSTRAINT_NONE;
  constexpr auto limit = Capability(format, loop, iterations, 4);
  constexpr auto version = Capability(format, QDMI_PROGRAM_CAPABILITY_VERSION,
                                      none, QDMI_MAKE_VERSION(3, 0, 0));
  EXPECT_FALSE(
      Check_program_capabilities(formats, std::array{version, version}));
  for (const auto &invalid : std::array{
           Capability(QIR_BASE_TEXT_FORMAT, loop, iterations, 4),
           Capability(format, QDMI_PROGRAM_CAPABILITY_VERSION, none,
                      QDMI_MAKE_VERSION(2, 0, 0)),
           Capability(format, QDMI_PROGRAM_CAPABILITY_VERSION, iterations, 1),
           Capability(format, loop, iterations, 0),
           Capability(format, loop, none, 1),
           Capability(format, loop, 999, 1),
           Capability(format, loop, QDMI_PROGRAM_CONSTRAINT_MAXCASECOUNT, 2),
       }) {
    EXPECT_FALSE(Check_program_capabilities(formats, std::array{invalid}));
  }
  for (const auto &conflict : std::array{
           Capability(format, loop, iterations, 16),
           Capability(format, loop, none, 0),
           Capability(format, QDMI_PROGRAM_CAPABILITY_NOFEATURES, none, 0),
       }) {
    EXPECT_FALSE(
        Check_program_capabilities(formats, std::array{limit, conflict}));
    EXPECT_FALSE(
        Check_program_capabilities(formats, std::array{conflict, limit}));
  }
}

TEST(QDMIConformanceTest, RejectsMetadataAfterStringTerminator) {
  const auto query = [](int, size_t capacity, void *out, size_t *size_ret) {
    constexpr auto name = std::to_array("A\0B");
    if (out != nullptr) {
      if (capacity < name.size()) {
        return QDMI_ERROR_INVALIDARGUMENT;
      }
      std::memcpy(out, name.data(), name.size());
    }
    if (size_ret != nullptr) {
      *size_ret = name.size();
    }
    return QDMI_SUCCESS;
  };
  for (const bool oversized : {false, true}) {
    for (const bool return_size : {false, true}) {
      const qdmi::conformance::detail::Properties reader{
          .query = query,
          .check_null = [](int) {},
          .variant = {.oversized = oversized, .return_size = return_size},
      };
      EXPECT_NONFATAL_FAILURE(
          (void)reader.read_array<char>(QDMI_DEVICE_PROPERTY_NAME),
          "embedded NUL");
    }
  }
}

TEST(QDMIDriverLoadingTest, LazyInitializationIsTransactionalAndRetryable) {
  EXPECT_EQ(QDMI_driver_get_client_abi_version(), QDMI_CLIENT_ABI_VERSION);
  const char *original_conf = std::getenv("QDMI_CONF");
  const std::string saved_conf = original_conf != nullptr ? original_conf : "";
  const char *original_home = std::getenv("HOME");
  const std::string saved_home = original_home != nullptr ? original_home : "";

  QDMI_Session session = nullptr;
#ifdef _WIN32
  _putenv_s("QDMI_CONF", "/nonexistent/path/to/qdmi.conf");
#else
  setenv("QDMI_CONF", "/nonexistent/path/to/qdmi.conf", 1);
#endif
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);

  const std::string invalid_library_config = "qdmi_invalid_library.conf";
  {
    std::ofstream config(invalid_library_config);
    config << "/nonexistent/path/to/library CXX missing.device\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", invalid_library_config.c_str());
#else
  setenv("QDMI_CONF", invalid_library_config.c_str(), 1);
#endif
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);

  const std::string duplicate_id_config = "qdmi_duplicate_id.conf";
  {
    std::ofstream config(duplicate_id_config);
    config << QDMI_TEST_EXAMPLE_DEVICE_PATH << " CXX duplicate.device\n"
           << QDMI_TEST_EXAMPLE_DEVICE_PATH << " CXX duplicate.device\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", duplicate_id_config.c_str());
#else
  setenv("QDMI_CONF", duplicate_id_config.c_str(), 1);
#endif
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);

  const std::string duplicate_library_config = "qdmi_duplicate_library.conf";
  {
    std::ofstream config(duplicate_library_config);
    config << QDMI_TEST_EXAMPLE_DEVICE_PATH << " CXX first.device\n"
           << QDMI_TEST_EXAMPLE_DEVICE_PATH << " CXX second.device\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", duplicate_library_config.c_str());
#else
  setenv("QDMI_CONF", duplicate_library_config.c_str(), 1);
#endif
  ASSERT_EQ(QDMI_session_alloc(&session), QDMI_SUCCESS);
  ASSERT_NE(session, nullptr);
  ASSERT_EQ(QDMI_session_set_parameter(session, QDMI_SESSION_PARAMETER_TOKEN,
                                       sizeof(""), ""),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_session_init(session), QDMI_SUCCESS);
  std::array<QDMI_Device, 2> configured_devices{};
  size_t devices_size = 0;
  ASSERT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_DEVICES,
                sizeof(configured_devices),
                static_cast<void *>(configured_devices.data()), &devices_size),
            QDMI_SUCCESS);
  ASSERT_EQ(devices_size, sizeof(configured_devices));
  EXPECT_NE(configured_devices[0], configured_devices[1]);
  std::unordered_set<std::string> configured_ids;
  for (auto *const device : configured_devices) {
    std::array<char, 32> id{};
    ASSERT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_ID,
                                                id.size(), id.data(), nullptr),
              QDMI_SUCCESS);
    configured_ids.emplace(id.data());
    size_t qubits = 0;
    ASSERT_EQ(QDMI_device_query_device_property(
                  device, QDMI_DEVICE_PROPERTY_QUBITSNUM, sizeof(qubits),
                  &qubits, nullptr),
              QDMI_SUCCESS);
    EXPECT_GT(qubits, 0U);
  }
  EXPECT_EQ(configured_ids,
            (std::unordered_set<std::string>{"first.device", "second.device"}));
  QDMI_session_free(session);
  session = nullptr;

  const std::string failing_initialize_config = "qdmi_failing_initialize.conf";
  {
    std::ofstream config(failing_initialize_config);
    config << QDMI_TEST_TEMPLATE_DEVICE_PATH << " MY template.device\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", failing_initialize_config.c_str());
#else
  setenv("QDMI_CONF", failing_initialize_config.c_str(), 1);
#endif
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);

  const std::string default_config = "qdmi.conf";
  {
    std::ofstream config(default_config);
    config << "\n# Ignore comments and empty lines.\n"
           << QDMI_TEST_EXAMPLE_DEVICE_PATH << " CXX example.cxx-simulator\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", "");
  _putenv_s("HOME", "/nonexistent/home/directory");
#else
  unsetenv("QDMI_CONF");
  setenv("HOME", "/nonexistent/home/directory", 1);
#endif
  const std::string outside_config = "../qdmi_outside_allowlist.conf";
  {
    std::ofstream config(outside_config);
    config << "# Outside the allowed working directory.\n";
  }
#ifdef _WIN32
  _putenv_s("QDMI_CONF", outside_config.c_str());
#else
  setenv("QDMI_CONF", outside_config.c_str(), 1);
#endif
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);
  std::filesystem::remove(outside_config);
#ifdef _WIN32
  _putenv_s("QDMI_CONF", "");
#else
  unsetenv("QDMI_CONF");
#endif
  EXPECT_EQ(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_NE(session, nullptr);
  QDMI_Session second_session = nullptr;
  EXPECT_EQ(QDMI_session_alloc(&second_session), QDMI_SUCCESS);
  QDMI_session_free(session);
  std::filesystem::remove(default_config);
  /// An existing session keeps libraries alive without rereading configuration.
  EXPECT_EQ(QDMI_session_alloc(&session), QDMI_SUCCESS);
  QDMI_session_free(second_session);
  QDMI_session_free(session);
  /// The final session releases libraries, so the next allocation reloads them.
  EXPECT_NE(QDMI_session_alloc(&session), QDMI_SUCCESS);
  EXPECT_EQ(session, nullptr);

  std::filesystem::remove(invalid_library_config);
  std::filesystem::remove(duplicate_id_config);
  std::filesystem::remove(duplicate_library_config);
  std::filesystem::remove(failing_initialize_config);
#ifdef _WIN32
  _putenv_s("QDMI_CONF", saved_conf.c_str());
  _putenv_s("HOME", saved_home.c_str());
#else
  if (saved_conf.empty()) {
    unsetenv("QDMI_CONF");
  } else {
    setenv("QDMI_CONF", saved_conf.c_str(), 1);
  }
  if (saved_home.empty()) {
    unsetenv("HOME");
  } else {
    setenv("HOME", saved_home.c_str(), 1);
  }
#endif
}

// Instantiate the test suite with different parameters
INSTANTIATE_TEST_SUITE_P(
    QDMIDevice,
    // Custom instantiation name
    QDMIImplementationTest,
    // Test suite name
    // Parameters to test with
    ::testing::Values(std::tuple{QDMI_TEST_EXAMPLE_DEVICE_PATH, "CXX",
                                 "example.cxx-simulator",
                                 TEST_SESSION_MODE::READONLY},
                      std::tuple{QDMI_TEST_EXAMPLE_DEVICE_PATH, "CXX",
                                 "example.cxx-simulator",
                                 TEST_SESSION_MODE::READWRITE}),
    [](const testing::TestParamInfo<std::tuple<
           std::string, std::string, std::string, TEST_SESSION_MODE>> &inf) {
      auto filename =
          std::filesystem::path(std::get<0>(inf.param)).stem().string();

      // Replace '-' by '_' for valid test names
      std::ranges::replace(filename, '-', '_');

      // Strip the 'lib' prefix if it exists
      const std::string prefix = "lib";
      if (filename.compare(0, prefix.size(), prefix) == 0) {
        filename = filename.substr(prefix.size());
      }

      // return name for the test
      switch (std::get<3>(inf.param)) {
      case TEST_SESSION_MODE::READONLY:
        return filename + "__readonly";
      case TEST_SESSION_MODE::READWRITE:
        return filename + "__readwrite";
      default:
        return filename;
      }
    });

TEST_P(QDMIImplementationTest, QueryNumQubits) {
  const auto fomac = FoMaC(device);
  ASSERT_GT(fomac.get_qubits_num(), 0);
}

TEST_P(QDMIImplementationTest, QueryOperationSet) {
  const auto fomac = FoMaC(device);
  const auto gates = fomac.get_operation_map();
  ASSERT_GT(gates.size(), 0);
  for (const auto &[op_name, op] : gates) {
    ASSERT_FALSE(op_name.empty());
    std::string name(op_name.length(), '\0');
    ASSERT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_NAME, name.length() + 1, name.data(),
                  nullptr),
              QDMI_SUCCESS);
    EXPECT_EQ(op_name, name);
    std::array<double, 4> domain{};
    const auto status = QDMI_device_query_operation_property(
        device, op, 0, nullptr, 0, nullptr,
        QDMI_OPERATION_PROPERTY_PARAMETERDOMAIN, sizeof(domain), domain.data(),
        nullptr);
    if (name == "rx") {
      ASSERT_EQ(status, QDMI_SUCCESS);
      EXPECT_THAT(domain, ::testing::ElementsAre(-1., -1., 0., 1.));
    } else {
      EXPECT_EQ(status, QDMI_ERROR_NOTSUPPORTED);
    }
  }
}

TEST_P(QDMIImplementationTest, QueryProgramCapabilities) {
  constexpr auto property = QDMI_DEVICE_PROPERTY_PROGRAMCAPABILITIES;
  size_t bytes = 0;
  ASSERT_EQ(
      QDMI_device_query_device_property(device, property, 0, nullptr, &bytes),
      QDMI_SUCCESS);
  std::array<QDMI_Program_Capability, 2> entries{};
  ASSERT_EQ(bytes, entries.size() * sizeof(QDMI_Program_Capability));
  EXPECT_EQ(QDMI_device_query_device_property(device, property, bytes - 1,
                                              entries.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(QDMI_device_query_device_property(device, property, bytes,
                                              entries.data(), nullptr),
            QDMI_SUCCESS);
  for (const auto &entry : entries) {
    EXPECT_EQ(entry.format, QASM2_FORMAT);
    EXPECT_EQ(entry.constraint, QDMI_PROGRAM_CONSTRAINT_NONE);
  }
  std::ranges::sort(entries, {}, &QDMI_Program_Capability::kind);
  const auto &[version, empty] = entries;
  EXPECT_EQ(version.kind, QDMI_PROGRAM_CAPABILITY_VERSION);
  EXPECT_EQ(version.value, QDMI_MAKE_VERSION(2, 0, 0));
  EXPECT_EQ(empty.kind, QDMI_PROGRAM_CAPABILITY_NOFEATURES);
  EXPECT_EQ(empty.value, 0U);
}

TEST_P(QDMIImplementationTest, QueryCouplingMap) {
  const auto fomac = FoMaC(device);
  bool fully_connected = true;
  ASSERT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_ISFULLYCONNECTED,
                sizeof(fully_connected), &fully_connected, nullptr),
            QDMI_SUCCESS);
  EXPECT_FALSE(fully_connected);
  const auto coupling_map = fomac.get_coupling_map();
  const auto num_qubits = fomac.get_qubits_num();
  if (num_qubits == 1) {
    ASSERT_TRUE(coupling_map.empty());
  } else {
    ASSERT_GT(coupling_map.size(), 0);
  }
}

TEST_P(QDMIImplementationTest, QueryGatePropertiesForEachGate) {
  // for every gate in the gate set, query the duration of the gate
  const auto fomac = FoMaC(device);
  const auto ops = fomac.get_operation_map();
  const auto sites = fomac.get_sites();
  const auto coupling_map = fomac.get_coupling_map();

  for (const auto &[name, op] : ops) {
    const auto gate_num_qubits = fomac.get_operands_num(op);
    bool everywhere = false;
    ASSERT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_ISAPPLICABLEEVERYWHERE,
                  sizeof(everywhere), &everywhere, nullptr),
              QDMI_SUCCESS);
    EXPECT_EQ(everywhere, name != "cx") << name;
    bool controls = true;
    ASSERT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_SUPPORTSARBITRARYCONTROLS,
                  sizeof(controls), &controls, nullptr),
              QDMI_SUCCESS);
    EXPECT_FALSE(controls) << name;
    const auto gate_num_params = fomac.get_parameters_num(op);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(0.0, 1.0);
    std::vector<double> params(gate_num_params);
    for (auto &param : params) {
      param = dis(gen);
    }

    uint64_t duration = 0;
    double fidelity = 0;
    if (gate_num_qubits == 1) {
      const std::unordered_set set_of_all_sites(sites.cbegin(), sites.cend());
      size_t size_of_supported_sites = 0;
      ASSERT_EQ(QDMI_device_query_operation_property(
                    device, op, 0, nullptr, 0, nullptr,
                    QDMI_OPERATION_PROPERTY_SITES, 0, nullptr,
                    &size_of_supported_sites),
                QDMI_SUCCESS);
      ASSERT_EQ(size_of_supported_sites % sizeof(QDMI_Site), 0)
          << "size_of_supported_sites (" << size_of_supported_sites
          << ") is not a multiple of sizeof(QDMI_Site) (" << sizeof(QDMI_Site)
          << ")";
      std::vector<QDMI_Site> supported_sites(size_of_supported_sites /
                                             sizeof(QDMI_Site));
      ASSERT_EQ(QDMI_device_query_operation_property(
                    device, op, 0, nullptr, 0, nullptr,
                    QDMI_OPERATION_PROPERTY_SITES, size_of_supported_sites,
                    static_cast<void *>(supported_sites.data()), nullptr),
                QDMI_SUCCESS);
      for (const auto &site : supported_sites) {
        EXPECT_NE(set_of_all_sites.find(site), set_of_all_sites.end())
            << "Supported sites must be a subset of all sites.";
        auto site_arr = std::array{site};
        EXPECT_EQ(QDMI_device_query_operation_property(
                      device, op, gate_num_qubits, site_arr.data(),
                      gate_num_params, params.data(),
                      QDMI_OPERATION_PROPERTY_DURATION, sizeof(uint64_t),
                      &duration, nullptr),
                  QDMI_SUCCESS)
            << "Failed to query duration for operation " << name;
        EXPECT_EQ(QDMI_device_query_operation_property(
                      device, op, gate_num_qubits, site_arr.data(),
                      gate_num_params, params.data(),
                      QDMI_OPERATION_PROPERTY_FIDELITY, sizeof(double),
                      &fidelity, nullptr),
                  QDMI_SUCCESS)
            << "Failed to query fidelity for operation " << name;
      }
    }
    if (gate_num_qubits == 2) {
      const std::unordered_set<std::pair<QDMI_Site, QDMI_Site>, Pair_hash>
          set_of_all_site_pairs(coupling_map.cbegin(), coupling_map.cend());
      size_t size_of_supported_site_pairs = 0;
      ASSERT_EQ(QDMI_device_query_operation_property(
                    device, op, 0, nullptr, 0, nullptr,
                    QDMI_OPERATION_PROPERTY_SITES, 0, nullptr,
                    &size_of_supported_site_pairs),
                QDMI_SUCCESS);
      ASSERT_EQ(size_of_supported_site_pairs %
                    sizeof(std::pair<QDMI_Site, QDMI_Site>),
                0)
          << "size_of_supported_site_pairs is not a multiple of "
             "sizeof(std::pair<QDMI_Site, QDMI_Site>)";
      std::vector<std::pair<QDMI_Site, QDMI_Site>> supported_site_pairs(
          size_of_supported_site_pairs /
          sizeof(std::pair<QDMI_Site, QDMI_Site>));
      ASSERT_EQ(QDMI_device_query_operation_property(
                    device, op, 0, nullptr, 0, nullptr,
                    QDMI_OPERATION_PROPERTY_SITES, size_of_supported_site_pairs,
                    static_cast<void *>(supported_site_pairs.data()), nullptr),
                QDMI_SUCCESS);
      for (const auto &pair : supported_site_pairs) {
        EXPECT_NE(set_of_all_site_pairs.find(pair), set_of_all_site_pairs.end())
            << "Supported site pairs must be a subset of edges in the coupling "
               "map.";
        const auto &[control, target] = pair;
        auto site_arr = std::array{control, target};
        EXPECT_EQ(QDMI_device_query_operation_property(
                      device, op, gate_num_qubits, site_arr.data(),
                      gate_num_params, params.data(),
                      QDMI_OPERATION_PROPERTY_DURATION, sizeof(uint64_t),
                      &duration, nullptr),
                  QDMI_SUCCESS)
            << "Failed to query duration for gate " << op;
        EXPECT_EQ(QDMI_device_query_operation_property(
                      device, op, gate_num_qubits, site_arr.data(),
                      gate_num_params, params.data(),
                      QDMI_OPERATION_PROPERTY_FIDELITY, sizeof(double),
                      &fidelity, nullptr),
                  QDMI_SUCCESS)
            << "Failed to query fidelity for gate " << op;
      }
    }

    bool is_global = true;
    EXPECT_EQ(
        QDMI_device_query_operation_property(device, op, 0, nullptr, 0, nullptr,
                                             QDMI_OPERATION_PROPERTY_ISZONED,
                                             sizeof(bool), &is_global, nullptr),
        QDMI_SUCCESS);
    EXPECT_FALSE(is_global);

    // The example device does not support neutral atom-specific properties
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_INTERACTIONRADIUS, 0, nullptr,
                  nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_BLOCKINGRADIUS, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_IDLINGFIDELITY, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_MEANSHUTTLINGSPEED, 0, nullptr,
                  nullptr),
              QDMI_ERROR_NOTSUPPORTED);

    // The MAX property is not a valid value for any device
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_MAX, 0, nullptr, nullptr),
              QDMI_ERROR_INVALIDARGUMENT);

    // The example devices do not support custom properties
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_CUSTOM1, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_CUSTOM2, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_CUSTOM3, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_CUSTOM4, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_operation_property(
                  device, op, 0, nullptr, 0, nullptr,
                  QDMI_OPERATION_PROPERTY_CUSTOM5, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
  }
}

TEST_P(QDMIImplementationTest, QuerySiteProperties) {
  // Check whether there are equally many sites as reported qubits
  const auto fomac = FoMaC(device);
  const auto sites = fomac.get_sites();
  const auto qubits_num = fomac.get_qubits_num();
  EXPECT_EQ(sites.size(), qubits_num);
  // For every site check that the site ID is less than the number of qubits.
  // Note that this assumption is only true for the provided example devices.
  for (const auto &site : sites) {
    const auto site_id = fomac.get_site_id(site);
    EXPECT_LT(site_id, qubits_num);
    const auto t1 = fomac.get_site_t1(site);
    EXPECT_GT(t1, 0);
    const auto t2 = fomac.get_site_t2(site);
    EXPECT_GT(t2, 0);

    // the example device only offers regular sites
    EXPECT_EQ(QDMI_device_query_site_property(
                  device, site, QDMI_SITE_PROPERTY_ISZONE, 0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    uint64_t module_id = 1;
    EXPECT_EQ(QDMI_device_query_site_property(
                  device, site, QDMI_SITE_PROPERTY_MODULEINDEX,
                  sizeof(uint64_t), &module_id, nullptr),
              QDMI_SUCCESS);
    // Example device always returns 0 for module index
    EXPECT_EQ(module_id, 0);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_SUBMODULEINDEX,
                                              0, nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    // The example devices do not support neutral atom-specific properties
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_XCOORDINATE, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_YCOORDINATE, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_ZCOORDINATE, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_XEXTENT, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_YEXTENT, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_ZEXTENT, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);

    // The MAX property is not a valid value for any device.
    EXPECT_EQ(QDMI_device_query_site_property(
                  device, site, QDMI_SITE_PROPERTY_MAX, 0, nullptr, nullptr),
              QDMI_ERROR_INVALIDARGUMENT);

    // The example devices do not support custom properties
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_CUSTOM1, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_CUSTOM2, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_CUSTOM3, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_CUSTOM4, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
    EXPECT_EQ(QDMI_device_query_site_property(device, site,
                                              QDMI_SITE_PROPERTY_CUSTOM5, 0,
                                              nullptr, nullptr),
              QDMI_ERROR_NOTSUPPORTED);
  }
}

TEST_P(QDMIImplementationTest, QueryDeviceProperties) {
  // Query the name of the device
  size_t size = 0;
  EXPECT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_NAME,
                                              0, nullptr, &size),
            QDMI_SUCCESS);
  std::string name(size - 1, '\0');
  EXPECT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_NAME,
                                              name.size() + 1, name.data(),
                                              nullptr),
            QDMI_SUCCESS);

  // Query the length unit of the device
  size = 0;
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_LENGTHUNIT, 0, nullptr, &size),
            QDMI_SUCCESS);
  std::string length_unit(size - 1, '\0');
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_LENGTHUNIT, length_unit.size() + 1,
                length_unit.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_THAT(length_unit, testing::AnyOf("mm", "um", "nm"));
  double scale_factor = 0.0;
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_LENGTHSCALEFACTOR, sizeof(double),
                &scale_factor, nullptr),
            QDMI_SUCCESS);
  EXPECT_GE(scale_factor, 0.0);

  // The example device does not support neutral atom-specific properties
  EXPECT_EQ(
      QDMI_device_query_device_property(
          device, QDMI_DEVICE_PROPERTY_MINATOMDISTANCE, 0, nullptr, nullptr),
      QDMI_ERROR_NOTSUPPORTED);

  // Queue length is optional and is not supported by the example device
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_QUEUELENGTH, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);

  // The MAX property is not a valid value for any device.
  EXPECT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_MAX,
                                              0, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  // The example devices do not support custom properties
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_CUSTOM1, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_CUSTOM2, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_CUSTOM3, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_CUSTOM4, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_device_query_device_property(
                device, QDMI_DEVICE_PROPERTY_CUSTOM5, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
}

TEST_P(QDMIImplementationTest, JobLifecycle) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job{};
  EXPECT_EQ(QDMI_device_create_job(device, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_device_create_job(nullptr, &job), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(QDMI_device_create_job(device, &job), QDMI_SUCCESS);

  for (const auto format : FoMaC(device).get_supported_program_formats()) {
    EXPECT_EQ(QDMI_job_set_programs(job, format, 1, nullptr, nullptr),
              QDMI_SUCCESS);
  }
  EXPECT_EQ(QDMI_job_set_programs(job, QDMI_PROGRAM_FORMAT_QASM3, 1, nullptr,
                                  nullptr),
            QDMI_ERROR_NOTSUPPORTED);

  /// The removed format parameter slot is not reused.
  /// NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
  EXPECT_EQ(QDMI_job_set_parameter(job, static_cast<QDMI_Job_Parameter>(0), 0,
                                   nullptr),
            QDMI_ERROR_NOTSUPPORTED);

  // The MAX parameter is not a valid value for any device
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_MAX, 0, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  // The example devices do not support custom parameters
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_CUSTOM1, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_CUSTOM2, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_CUSTOM3, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_CUSTOM4, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_CUSTOM5, 0, nullptr),
            QDMI_ERROR_NOTSUPPORTED);

  size_t shots = 5;
  EXPECT_EQ(QDMI_job_set_parameter(nullptr, QDMI_JOB_PARAMETER_SHOTSNUM,
                                   sizeof(size_t), &shots),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(
      QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM, 0, nullptr),
      QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_MAX, sizeof(size_t),
                                   &shots),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                   sizeof(size_t), &shots),
            QDMI_SUCCESS);
  // The set parameter value must coincide with the value returned for the
  // respective property
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_SHOTSNUM,
                                    sizeof(size_t), &shots, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(shots, 5);
  constexpr std::string_view program{"OPENQASM 2.0;\nqreg q[1];\n"};
  const size_t program_size = program.size() + 1;
  const void *program_data = program.data();
  ASSERT_EQ(
      QDMI_job_set_programs(job, QASM2_FORMAT, 1, &program_size, &program_data),
      QDMI_SUCCESS);
  QDMI_Program_Format format{};
  size_t size = 0;
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMFORMAT,
                                    sizeof(format), &format, &size),
            QDMI_SUCCESS);
  EXPECT_EQ(format, QASM2_FORMAT);
  EXPECT_EQ(size, sizeof(format));
  // Queue position is optional and is not supported by the example device.
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_QUEUEPOSITION, 0,
                                    nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  ASSERT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_submit(job), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_submit(nullptr), QDMI_ERROR_INVALIDARGUMENT);
  // Cannot get results from a job that is not done yet.
  EXPECT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, nullptr),
      QDMI_ERROR_BADSTATE);
  EXPECT_EQ(QDMI_job_check(job, nullptr), QDMI_ERROR_INVALIDARGUMENT);
  QDMI_Job_Status status{};
  EXPECT_EQ(QDMI_job_check(nullptr, &status), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_check(job, &status), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_wait(nullptr, 0), QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(QDMI_job_check(job, &status), QDMI_SUCCESS);
  EXPECT_EQ(status, QDMI_JOB_STATUS_DONE);
  EXPECT_EQ(QDMI_job_cancel(job), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_cancel(nullptr), QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                   sizeof(size_t), &shots),
            QDMI_ERROR_BADSTATE);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, SeededBatchReplaysIndividualPrograms) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Sampling requires a writable job";
  }
  constexpr auto program = std::to_array("OPENQASM 2.0; qreg q[1];");
  const std::array<const void *, 2> programs{program.data(), program.data()};
  const std::array<size_t, 2> sizes{program.size(), program.size()};
  constexpr size_t shots = 32;
  const auto submit = [&](QDMI_Job &job, size_t count, uint32_t seed) {
    ASSERT_EQ(QDMI_device_create_job(device, &job), QDMI_SUCCESS);
    ASSERT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, count, sizes.data(),
                                    programs.data()),
              QDMI_SUCCESS);
    ASSERT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SEED, sizeof(seed),
                                     &seed),
              QDMI_SUCCESS);
    ASSERT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                     sizeof(shots), &shots),
              QDMI_SUCCESS);
    ASSERT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
    EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SEED, sizeof(seed),
                                     &seed),
              QDMI_ERROR_BADSTATE);
    uint32_t actual = 0;
    EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_SEED,
                                      sizeof(actual), &actual, nullptr),
              QDMI_SUCCESS);
    EXPECT_EQ(actual, seed);
  };
  const auto collect = [](QDMI_Job job, size_t count,
                          std::vector<std::string> &results) {
    ASSERT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);
    for (size_t i = 0; i < count; ++i) {
      size_t size = 0;
      ASSERT_EQ(QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, 0, nullptr,
                                     &size),
                QDMI_SUCCESS);
      auto &data = results.emplace_back(size, '\0');
      ASSERT_EQ(QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, size,
                                     data.data(), nullptr),
                QDMI_SUCCESS);
    }
    QDMI_job_free(job);
  };
  std::vector<std::string> batch;
  std::vector<std::string> singles;
  std::array<QDMI_Job, 3> jobs{};
  submit(jobs[0], 2, UINT32_MAX);
  submit(jobs[1], 1, UINT32_MAX);
  submit(jobs[2], 1, 0);
  std::unordered_set<std::string> ids;
  for (auto *const job : jobs) {
    std::array<char, 32> id{};
    ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_ID, id.size(),
                                      id.data(), nullptr),
              QDMI_SUCCESS);
    EXPECT_TRUE(ids.emplace(id.data()).second);
  }
  collect(jobs[1], 1, singles);
  collect(jobs[2], 1, singles);
  collect(jobs[0], 2, batch);
  ASSERT_EQ(batch.size(), 2U);
  EXPECT_NE(batch.front(), batch.back());
  EXPECT_EQ(batch, singles);
}

TEST_P(QDMIImplementationTest, MultiProgramJob) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }

  QDMI_Job job = nullptr;
  ASSERT_EQ(QDMI_device_create_job(device, &job), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMFORMAT, 0,
                                    nullptr, nullptr),
            QDMI_ERROR_BADSTATE);
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM, 0,
                                    nullptr, nullptr),
            QDMI_ERROR_BADSTATE);
  EXPECT_EQ(QDMI_job_get_program(job, 0, 0, nullptr, nullptr),
            QDMI_ERROR_BADSTATE);
  EXPECT_EQ(QDMI_job_submit(job), QDMI_ERROR_BADSTATE);

  std::array<std::string, 3> programs{"OPENQASM 2.0;\nqreg q[1]; // 0",
                                      "OPENQASM 2.0;\nqreg q[2]; // 1",
                                      "OPENQASM 2.0;\nqreg q[3]; // 2"};
  std::array<size_t, 3> sizes{};
  std::array<const void *, 3> program_ptrs{};
  for (size_t i = 0; i < programs.size(); ++i) {
    sizes.at(i) = programs.at(i).size() + 1;
    program_ptrs.at(i) = programs.at(i).c_str();
  }

  EXPECT_EQ(QDMI_job_set_programs(nullptr, QASM2_FORMAT, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  constexpr QDMI_Program_Format invalid_format = QDMI_PROGRAM_FORMAT_MAX;
  EXPECT_EQ(QDMI_job_set_programs(job, invalid_format, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  constexpr QDMI_Program_Format unsupported_format = QDMI_PROGRAM_FORMAT_QASM3;
  EXPECT_EQ(QDMI_job_set_programs(job, unsupported_format, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_ERROR_NOTSUPPORTED);

  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, 42, nullptr, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM, 0,
                                    nullptr, nullptr),
            QDMI_ERROR_BADSTATE);
  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, 0, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, 0, sizes.data(),
                                  program_ptrs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, programs.size(), nullptr,
                                  program_ptrs.data()),
            QDMI_ERROR_INVALIDARGUMENT);

  EXPECT_EQ(QDMI_job_submit(job), QDMI_ERROR_BADSTATE);

  ASSERT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, 1, sizes.data(),
                                  program_ptrs.data()),
            QDMI_SUCCESS);
  size_t program_count = 0;
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM,
                                    sizeof(size_t), &program_count, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(program_count, 1);

  EXPECT_EQ(
      QDMI_job_set_programs(job, QIR_BASE_TEXT_FORMAT, 42, nullptr, nullptr),
      QDMI_SUCCESS);
  QDMI_Program_Format format{};
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMFORMAT,
                                    sizeof(QDMI_Program_Format), &format,
                                    nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(format, QASM2_FORMAT);

  auto invalid_programs = program_ptrs;
  invalid_programs.at(1) = nullptr;
  EXPECT_EQ(QDMI_job_set_programs(job, QIR_BASE_TEXT_FORMAT, programs.size(),
                                  sizes.data(), invalid_programs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  auto invalid_sizes = sizes;
  invalid_sizes.at(1) = programs.at(1).size();
  EXPECT_EQ(QDMI_job_set_programs(job, QIR_BASE_TEXT_FORMAT, programs.size(),
                                  invalid_sizes.data(), program_ptrs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  auto embedded_nul_program = programs.at(1);
  embedded_nul_program.at(4) = '\0';
  auto embedded_nul_programs = program_ptrs;
  embedded_nul_programs.at(1) = embedded_nul_program.c_str();
  EXPECT_EQ(QDMI_job_set_programs(job, QIR_BASE_TEXT_FORMAT, programs.size(),
                                  sizes.data(), embedded_nul_programs.data()),
            QDMI_ERROR_INVALIDARGUMENT);
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM,
                                    sizeof(size_t), &program_count, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(program_count, 1);
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMFORMAT,
                                    sizeof(QDMI_Program_Format), &format,
                                    nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(format, QASM2_FORMAT);

  ASSERT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM,
                                    sizeof(size_t), &program_count, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(program_count, programs.size());

  ASSERT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, 1, sizes.data(),
                                  program_ptrs.data()),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM,
                                    sizeof(size_t), &program_count, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(program_count, 1);
  ASSERT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_SUCCESS);

  EXPECT_EQ(QDMI_job_get_program(nullptr, 0, 0, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_get_program(job, programs.size(), 0, nullptr, nullptr),
            QDMI_ERROR_OUTOFRANGE);
  const auto original_programs = programs;
  for (auto &program : programs) {
    program.back() = '3';
  }
  for (size_t i = 0; i < programs.size(); ++i) {
    size_t size = 0;
    ASSERT_EQ(QDMI_job_get_program(job, i, 0, nullptr, &size), QDMI_SUCCESS);
    ASSERT_EQ(size, sizes[i]);
    std::string actual(size, '\0');
    EXPECT_EQ(QDMI_job_get_program(job, i, size - 1, actual.data(), nullptr),
              QDMI_ERROR_INVALIDARGUMENT);
    ASSERT_EQ(QDMI_job_get_program(job, i, size, actual.data(), nullptr),
              QDMI_SUCCESS);
    EXPECT_EQ(actual, original_programs[i] + '\0');
  }

  auto rejected_programs = program_ptrs;
  rejected_programs.at(1) = nullptr;
  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, programs.size(),
                                  sizes.data(), rejected_programs.data()),
            QDMI_ERROR_INVALIDARGUMENT);

  constexpr size_t shots = 1;
  ASSERT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                   sizeof(size_t), &shots),
            QDMI_SUCCESS);
  QDMI_Job_Status program_status = QDMI_JOB_STATUS_CREATED;
  EXPECT_EQ(QDMI_job_get_program_status(nullptr, 0, &program_status),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_get_program_status(job, 0, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_get_program_status(job, 0, &program_status),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_get_program_status(job, programs.size(), &program_status),
            QDMI_ERROR_OUTOFRANGE);
  ASSERT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_set_programs(job, QASM2_FORMAT, programs.size(),
                                  sizes.data(), program_ptrs.data()),
            QDMI_ERROR_BADSTATE);
  ASSERT_EQ(QDMI_job_query_property(job, QDMI_JOB_PROPERTY_PROGRAMSNUM,
                                    sizeof(size_t), &program_count, nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(program_count, programs.size());
  EXPECT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, nullptr),
      QDMI_ERROR_BADSTATE);
  ASSERT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);

  EXPECT_EQ(QDMI_job_get_results(nullptr, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_MAX, 0, nullptr, nullptr),
      QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_get_results(job, programs.size(), QDMI_JOB_RESULT_SHOTS, 0,
                                 nullptr, nullptr),
            QDMI_ERROR_OUTOFRANGE);

  constexpr std::array<std::string_view, 3> expected_shots{"01", "10", "11"};
  const FoMaC fomac(device);
  for (size_t i = 0; i < programs.size(); ++i) {
    size_t size = 0;
    ASSERT_EQ(
        QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, 0, nullptr, &size),
        QDMI_SUCCESS);
    std::string actual(size, '\0');
    ASSERT_EQ(QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, size,
                                   actual.data(), nullptr),
              QDMI_SUCCESS);
    actual.pop_back();
    ASSERT_EQ(actual.size(), fomac.get_qubits_num());
    EXPECT_EQ(actual.substr(1), std::string(fomac.get_qubits_num() - 3, '0') +
                                    std::string(expected_shots.at(i)));
  }

  QDMI_job_free(job);

  ASSERT_EQ(QDMI_device_create_job(device, &job), QDMI_SUCCESS);
  const std::array<std::string, 2> qir_programs{"program 0", "program 1"};
  const std::array<size_t, 2> qir_sizes{qir_programs[0].size() + 1,
                                        qir_programs[1].size() + 1};
  const std::array<const void *, 2> qir_program_ptrs{qir_programs[0].c_str(),
                                                     qir_programs[1].c_str()};
  ASSERT_EQ(QDMI_job_set_programs(job, QIR_BASE_TEXT_FORMAT,
                                  qir_programs.size(), qir_sizes.data(),
                                  qir_program_ptrs.data()),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                   sizeof(size_t), &shots),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);
  std::array<std::vector<char>, qir_programs.size()> outputs;
  for (size_t i = 0; i < qir_programs.size(); ++i) {
    size_t output_size = 0;
    ASSERT_EQ(QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, 0, nullptr,
                                   &output_size),
              QDMI_SUCCESS);
    outputs[i].resize(output_size);
    ASSERT_EQ(QDMI_job_get_results(job, i, QDMI_JOB_RESULT_SHOTS, output_size,
                                   outputs[i].data(), nullptr),
              QDMI_SUCCESS);
  }
  EXPECT_NE(outputs[0], outputs[1]);
  QDMI_job_free(job);

  ASSERT_EQ(QDMI_device_create_job(device, &job), QDMI_SUCCESS);
  constexpr std::array<unsigned char, 3> binary_program{0, 1, 0};
  constexpr std::array binary_sizes{binary_program.size(),
                                    binary_program.size()};
  const std::array<const void *, 2> binary_programs{binary_program.data(),
                                                    binary_program.data()};
  ASSERT_EQ(QDMI_job_set_programs(job, QIR_BASE_BINARY_FORMAT,
                                  binary_programs.size(), binary_sizes.data(),
                                  binary_programs.data()),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_cancel(job), QDMI_SUCCESS);
  ASSERT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);
  QDMI_Job_Status canceled_status{};
  ASSERT_EQ(QDMI_job_check(job, &canceled_status), QDMI_SUCCESS);
  EXPECT_EQ(canceled_status, QDMI_JOB_STATUS_CANCELED);
  EXPECT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, nullptr),
      QDMI_ERROR_BADSTATE);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, ValidatesProgramPayloadEncoding) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }

  QDMI_Job text_job = nullptr;
  ASSERT_EQ(QDMI_device_create_job(device, &text_job), QDMI_SUCCESS);
  constexpr std::array<char, 3> valid_text{'x', 'y', '\0'};
  const void *valid_text_data = valid_text.data();
  const size_t valid_text_size = valid_text.size();
  constexpr std::array<char, 2> unterminated_text{'x', 'y'};
  const void *unterminated_text_data = unterminated_text.data();
  const size_t unterminated_text_size = unterminated_text.size();
  EXPECT_EQ(QDMI_job_set_programs(text_job, QASM2_FORMAT, 1,
                                  &unterminated_text_size,
                                  &unterminated_text_data),
            QDMI_ERROR_INVALIDARGUMENT);
  constexpr std::array<char, 4> embedded_nul{'x', '\0', 'y', '\0'};
  const void *embedded_nul_data = embedded_nul.data();
  const size_t embedded_nul_size = embedded_nul.size();
  EXPECT_EQ(QDMI_job_set_programs(text_job, QASM2_FORMAT, 1, &embedded_nul_size,
                                  &embedded_nul_data),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_job_set_programs(text_job, QASM2_FORMAT, 1, &valid_text_size,
                                  &valid_text_data),
            QDMI_SUCCESS);
  QDMI_job_free(text_job);

  QDMI_Job binary_job = nullptr;
  ASSERT_EQ(QDMI_device_create_job(device, &binary_job), QDMI_SUCCESS);
  constexpr std::array<unsigned char, 3> binary{0U, 0xFFU, 0U};
  const void *binary_data = binary.data();
  constexpr size_t empty_binary_size = 0;
  EXPECT_EQ(QDMI_job_set_programs(binary_job, QIR_BASE_BINARY_FORMAT, 1,
                                  &empty_binary_size, &binary_data),
            QDMI_ERROR_INVALIDARGUMENT);
  const size_t binary_size = binary.size();
  EXPECT_EQ(QDMI_job_set_programs(binary_job, QIR_BASE_BINARY_FORMAT, 1,
                                  &binary_size, &binary_data),
            QDMI_SUCCESS);
  QDMI_job_free(binary_job);
}

TEST_P(QDMIImplementationTest, ToolCompile) {
  Tool tool(device);
  const auto fomac = FoMaC(device);
  const auto num_qubits = fomac.get_qubits_num();

  const std::string input = "OPENQASM 2.0;\n"
                            "include \"qelib1.inc\";\n"
                            "qreg q[2];\n"
                            "h q[0];\n"
                            "cx q[0], q[1];\n";
  const std::string expected = "OPENQASM 2.0;\n"
                               "include \"qelib1.inc\";\n"
                               "qreg q[" +
                               std::to_string(num_qubits) +
                               "];\n"
                               "h q[0];\n"
                               "cx q[0], q[1];\n";
  const std::string actual = tool.compile(input);
  ASSERT_EQ(actual, expected);
}

namespace {
QDMI_Job Submit_test_job(QDMI_Device dev, const size_t num_shots = 0) {
  static const std::string TEST_CIRCUIT = R"(
OPENQASM 2.0;
include "qelib1.inc";
qreg q[2];
creg c[2];
h q[0];
cx q[0], q[1];
measure q -> c;
  )";
  QDMI_Job job = nullptr;
  EXPECT_EQ(QDMI_device_create_job(dev, &job), QDMI_SUCCESS);
  const size_t program_size = TEST_CIRCUIT.size() + 1;
  const void *program = TEST_CIRCUIT.c_str();
  EXPECT_EQ(
      QDMI_job_set_programs(job, QASM2_FORMAT, 1, &program_size, &program),
      QDMI_SUCCESS);
  if (num_shots > 0) {
    EXPECT_EQ(QDMI_job_set_parameter(job, QDMI_JOB_PARAMETER_SHOTSNUM,
                                     sizeof(size_t), &num_shots),
              QDMI_SUCCESS);
  }
  EXPECT_EQ(QDMI_job_submit(job), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_job_wait(job, 0), QDMI_SUCCESS);
  return job;
}
} // namespace

TEST_P(QDMIImplementationTest, GetResultsCornerCases) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);

  // The MAX parameter is not a valid value for any device
  EXPECT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_MAX, 0, nullptr, nullptr),
      QDMI_ERROR_INVALIDARGUMENT);

  // The example devices do not support custom results
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_CUSTOM1, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_CUSTOM2, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_CUSTOM3, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_CUSTOM4, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_CUSTOM5, 0, nullptr,
                                 nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetShots) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  const auto fomac = FoMaC(device);
  const size_t shots_num = 64;
  QDMI_Job job = Submit_test_job(device, shots_num);
  size_t size = 0;
  ASSERT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, &size),
      QDMI_SUCCESS);
  std::string shots(static_cast<std::size_t>(size - 1), '\0');
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, size,
                                 shots.data(), nullptr),
            QDMI_SUCCESS);
  std::vector<std::string> shots_vec;
  std::string token;
  std::stringstream ss(shots);
  while (std::getline(ss, token, ',')) {
    shots_vec.emplace_back(token);
    ASSERT_EQ(token.size(), fomac.get_qubits_num());
  }
  ASSERT_EQ(shots_vec.size(), shots_num);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetHistogram) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  const auto fomac = FoMaC(device);
  const size_t shots_num = 64;
  QDMI_Job job = Submit_test_job(device, shots_num);

  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_KEYS, 0, nullptr,
                                 &size),
            QDMI_SUCCESS);
  std::string key_list(size - 1, '\0');
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_KEYS, size,
                                 key_list.data(), nullptr),
            QDMI_SUCCESS);
  std::vector<std::string> key_vec;
  std::string token;
  std::stringstream ss(key_list);
  while (std::getline(ss, token, ',')) {
    ASSERT_EQ(token.size(), fomac.get_qubits_num());
    key_vec.emplace_back(token);
  }

  // keys should be sorted
  for (size_t i = 1; i < key_vec.size(); ++i) {
    ASSERT_LT(key_vec[i - 1], key_vec[i]);
  }

  size_t val_size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_VALUES, 0,
                                 nullptr, &val_size),
            QDMI_SUCCESS);
  ASSERT_EQ(val_size / sizeof(size_t), key_vec.size());

  std::vector<size_t> val_vec(key_vec.size());
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_VALUES, val_size,
                                 val_vec.data(), nullptr),
            QDMI_SUCCESS);

  size_t sum = 0;
  for (const auto &val : val_vec) {
    sum += val;
  }
  ASSERT_EQ(sum, shots_num);

  std::unordered_map<std::string, size_t> results;
  for (size_t i = 0; i < key_vec.size(); ++i) {
    results[key_vec[i]] = val_vec[i];
  }
  ASSERT_EQ(results.size(), key_vec.size());

  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetStateDense) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);

  size_t state_size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_STATEVECTOR_DENSE, 0,
                                 nullptr, &state_size),
            QDMI_SUCCESS);
  const size_t vec_length = state_size / sizeof(double);
  ASSERT_EQ(vec_length % 2, 0) << "State vector must contain pairs of values";

  std::vector<double> state_vector(vec_length);
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_STATEVECTOR_DENSE,
                                 state_size, state_vector.data(), nullptr),
            QDMI_SUCCESS);

  std::vector<std::complex<double>> complex_state_vector;
  complex_state_vector.reserve(vec_length / 2);
  for (size_t i = 0; i < state_vector.size(); i += 2) {
    complex_state_vector.emplace_back(state_vector[i], state_vector[i + 1]);
  }

  // assert that the complex vector is normalized up to a certain tolerance
  double norm = 0;
  for (const auto &val : complex_state_vector) {
    norm += std::norm(val);
  }
  ASSERT_NEAR(norm, 1, 1e-6);

  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetStateSparse) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  const auto fomac = FoMaC(device);
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_KEYS, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::string key_list(size - 1, '\0');
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_KEYS, size,
                                 key_list.data(), nullptr),
            QDMI_SUCCESS);
  std::vector<std::string> key_vec;
  std::string token;
  std::stringstream ss(key_list);
  while (std::getline(ss, token, ',')) {
    ASSERT_EQ(token.size(), fomac.get_qubits_num());
    key_vec.emplace_back(token);
  }

  // keys should be sorted
  for (size_t i = 1; i < key_vec.size(); ++i) {
    ASSERT_LT(key_vec[i - 1], key_vec[i]);
  }

  size_t val_size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_VALUES, 0,
                                 nullptr, &val_size),
            QDMI_SUCCESS);
  ASSERT_EQ(val_size / 2 / sizeof(double), key_vec.size());

  std::vector<std::complex<double>> val_vec(key_vec.size());
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_VALUES,
                                 val_size, val_vec.data(), nullptr),
            QDMI_SUCCESS);

  double norm = 0;
  for (const auto &val : val_vec) {
    norm += std::norm(val);
  }
  ASSERT_NEAR(norm, 1, 1e-6);

  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetProbsDense) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  const auto fomac = FoMaC(device);
  QDMI_Job job = Submit_test_job(device);

  std::vector<double> prob_vector(1ULL << fomac.get_qubits_num());
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_PROBABILITIES_DENSE,
                                 sizeof(double) * prob_vector.size(),
                                 prob_vector.data(), nullptr),
            QDMI_SUCCESS);

  double sum = 0;
  for (const auto &prob : prob_vector) {
    sum += prob;
  }
  ASSERT_NEAR(sum, 1.0, 1e-6);

  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetProbsSparse) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  const auto fomac = FoMaC(device);
  QDMI_Job job = Submit_test_job(device);

  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_KEYS, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::string key_list(size - 1, '\0');
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_KEYS,
                                 size, key_list.data(), nullptr),
            QDMI_SUCCESS);
  std::vector<std::string> key_vec;
  std::string token;
  std::stringstream ss(key_list);
  while (std::getline(ss, token, ',')) {
    ASSERT_EQ(token.size(), fomac.get_qubits_num());
    key_vec.emplace_back(token);
  }

  // keys should be sorted
  for (size_t i = 1; i < key_vec.size(); ++i) {
    ASSERT_LT(key_vec[i - 1], key_vec[i]);
  }

  size_t val_size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_VALUES, 0,
                                 nullptr, &val_size),
            QDMI_SUCCESS);
  ASSERT_EQ(val_size / sizeof(double), key_vec.size());

  std::vector<double> val_vec(key_vec.size());
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_VALUES,
                                 val_size, val_vec.data(), nullptr),
            QDMI_SUCCESS);

  double sum = 0;
  for (const auto &val : val_vec) {
    sum += val;
  }
  ASSERT_NEAR(sum, 1.0, 1e-6);

  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetShotsBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device, 64);
  size_t size = 0;
  ASSERT_EQ(
      QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, 0, nullptr, &size),
      QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_SHOTS, buffer.size(),
                                 buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetHistogramKeysBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device, 64);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_KEYS, 0, nullptr,
                                 &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_KEYS,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetHistogramValuesBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device, 64);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_VALUES, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_HIST_VALUES,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetStateDenseBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_STATEVECTOR_DENSE, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_STATEVECTOR_DENSE,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetStateSparseKeysBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_KEYS, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_KEYS,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetStateSparseValuesBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_VALUES, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_STATEVECTOR_SPARSE_VALUES,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetProbsDenseBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_PROBABILITIES_DENSE, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0, QDMI_JOB_RESULT_PROBABILITIES_DENSE,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetProbsSparseKeysBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_KEYS, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_KEYS,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, GetProbsSparseValuesBufferTooSmall) {
  if (mode == TEST_SESSION_MODE::READONLY) {
    GTEST_SKIP() << "Skipping test for read-only session";
  }
  QDMI_Job job = Submit_test_job(device);
  size_t size = 0;
  ASSERT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_VALUES, 0,
                                 nullptr, &size),
            QDMI_SUCCESS);
  std::vector<char> buffer(size - 1); // Buffer too small
  EXPECT_EQ(QDMI_job_get_results(job, 0,
                                 QDMI_JOB_RESULT_PROBABILITIES_SPARSE_VALUES,
                                 buffer.size(), buffer.data(), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);
  QDMI_job_free(job);
}

TEST_P(QDMIImplementationTest, SessionSetParameter) {
  const std::string test_token = "test_token";
  EXPECT_EQ(QDMI_session_set_parameter(session, QDMI_SESSION_PARAMETER_TOKEN,
                                       test_token.length() + 1,
                                       test_token.c_str()),
            QDMI_ERROR_BADSTATE);

  QDMI_Session session2 = nullptr;
  ASSERT_EQ(QDMI_session_alloc(&session2), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_session_set_parameter(session2,
                                       QDMI_SESSION_PARAMETER_USERNAME, 1, ""),
            QDMI_ERROR_NOTSUPPORTED);
  QDMI_session_free(session2);
}

TEST_P(QDMIImplementationTest, SessionInit) {
  // `session == nullptr` is not a valid argument
  EXPECT_EQ(QDMI_session_init(nullptr), QDMI_ERROR_INVALIDARGUMENT);

  // Initializing a session again is not allowed
  ASSERT_EQ(QDMI_session_init(session), QDMI_ERROR_BADSTATE);

  // Driver requires token for initialization
  QDMI_Session session2 = nullptr;
  ASSERT_EQ(QDMI_session_alloc(&session2), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_session_init(session2), QDMI_ERROR_PERMISSIONDENIED);

  const std::string test_token = "test_token";
  EXPECT_EQ(QDMI_session_set_parameter(session2, QDMI_SESSION_PARAMETER_TOKEN,
                                       test_token.length() + 1,
                                       test_token.c_str()),
            QDMI_SUCCESS);
  EXPECT_EQ(QDMI_session_init(session2), QDMI_SUCCESS);
  QDMI_session_free(session2);
}

TEST_P(QDMIImplementationTest, RetrieveJobById) {
  QDMI_Job job = nullptr;
  EXPECT_EQ(QDMI_session_retrieve_job_by_id(nullptr, "job-id", &job),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_session_retrieve_job_by_id(device, nullptr, &job),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_session_retrieve_job_by_id(device, "", &job),
            QDMI_ERROR_INVALIDARGUMENT);
  EXPECT_EQ(QDMI_session_retrieve_job_by_id(device, "job-id", nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  const auto expected = mode == TEST_SESSION_MODE::READONLY
                            ? QDMI_ERROR_PERMISSIONDENIED
                            : QDMI_ERROR_NOTSUPPORTED;
  EXPECT_EQ(QDMI_session_retrieve_job_by_id(device, "job-id", &job), expected);
}

TEST_P(QDMIImplementationTest, SessionQuerySessionProperty) {
  // `session == nullptr` is not a valid argument
  EXPECT_EQ(QDMI_session_query_session_property(
                nullptr, QDMI_SESSION_PROPERTY_DEVICES, 0, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  // `prop >= QDMI_SESSION_PROPERTY_MAX` is not a valid argument
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_MAX, 0, nullptr, nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  // The example driver does not support custom properties
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_CUSTOM1, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_CUSTOM2, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_CUSTOM3, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_CUSTOM4, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_CUSTOM5, 0, nullptr, nullptr),
            QDMI_ERROR_NOTSUPPORTED);

  // Must not query on an uninitialized session
  QDMI_Session session2 = nullptr;
  ASSERT_EQ(QDMI_session_alloc(&session2), QDMI_SUCCESS);
  EXPECT_EQ(QDMI_session_query_session_property(
                session2, QDMI_SESSION_PROPERTY_DEVICES, 0, nullptr, nullptr),
            QDMI_ERROR_BADSTATE);

  // Buffer too small
  constexpr size_t size = sizeof(QDMI_Device) - 1;
  std::array<char, size> devices{};
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_DEVICES, size,
                static_cast<void *>(devices.data()), nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  // Successful query
  size_t devices_size = 0;
  EXPECT_EQ(QDMI_session_query_session_property(session,
                                                QDMI_SESSION_PROPERTY_DEVICES,
                                                0, nullptr, &devices_size),
            QDMI_SUCCESS);
  std::vector<QDMI_Device> devices_vec(devices_size / sizeof(QDMI_Device));
  EXPECT_EQ(QDMI_session_query_session_property(
                session, QDMI_SESSION_PROPERTY_DEVICES, devices_size,
                static_cast<void *>(devices_vec.data()), nullptr),
            QDMI_SUCCESS);
  QDMI_session_free(session2);
}

TEST_P(QDMIImplementationTest, ClientVisibleDeviceIdIsStable) {
  size_t id_size = 0;
  ASSERT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_ID,
                                              0, nullptr, &id_size),
            QDMI_SUCCESS);
  ASSERT_GT(id_size, 1U);
  std::vector<char> id(id_size);
  ASSERT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_ID,
                                              id.size(), id.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(id.back(), '\0');
  EXPECT_EQ(std::string(id.data()), "example.cxx-simulator");
  EXPECT_EQ(QDMI_device_query_device_property(device, QDMI_DEVICE_PROPERTY_ID,
                                              id.size() - 1, id.data(),
                                              nullptr),
            QDMI_ERROR_INVALIDARGUMENT);

  QDMI_Session second_session = nullptr;
  ASSERT_EQ(QDMI_session_alloc(&second_session), QDMI_SUCCESS);
  const char *token = mode == TEST_SESSION_MODE::READWRITE ? "token" : "";
  ASSERT_EQ(QDMI_session_set_parameter(second_session,
                                       QDMI_SESSION_PARAMETER_TOKEN,
                                       std::strlen(token) + 1, token),
            QDMI_SUCCESS);
  ASSERT_EQ(QDMI_session_init(second_session), QDMI_SUCCESS);
  QDMI_Device second_device = nullptr;
  ASSERT_EQ(QDMI_session_query_session_property(
                second_session, QDMI_SESSION_PROPERTY_DEVICES,
                sizeof(QDMI_Device), static_cast<void *>(&second_device),
                nullptr),
            QDMI_SUCCESS);
  std::vector<char> second_id(id_size);
  EXPECT_EQ(QDMI_device_query_device_property(
                second_device, QDMI_DEVICE_PROPERTY_ID, second_id.size(),
                second_id.data(), nullptr),
            QDMI_SUCCESS);
  EXPECT_EQ(second_id, id);
  QDMI_session_free(second_session);
}
