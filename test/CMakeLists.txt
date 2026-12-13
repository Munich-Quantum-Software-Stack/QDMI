# Copyright (c) 2024 - 2026 QDMI Maintainers
# All rights reserved.
#
# Licensed under the Apache License v2.0 with LLVM Exceptions (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# https://llvm.org/LICENSE.txt
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
# WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
# License for the specific language governing permissions and limitations under
# the License.
#
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

if(TARGET qdmi_test)
  return()
endif()

get_target_property(qdmi_target_version qdmi::qdmi VERSION)
if(USE_INSTALLED_QDMI)
  set(qdmi_expected_version "${QDMI_VERSION}")
else()
  set(qdmi_expected_version "${PROJECT_VERSION}")
endif()
if(NOT qdmi_target_version STREQUAL qdmi_expected_version)
  message(
    FATAL_ERROR
      "Expected qdmi::qdmi VERSION ${qdmi_expected_version}, got ${qdmi_target_version}"
  )
endif()

# add CXX language support
enable_language(CXX)

add_subdirectory(utils)

add_test(NAME DeviceConformance
         COMMAND cxx-qdmi-device-test
                 --gtest_filter=QDMIImplementationTest.DeviceConformance)

# ------------------------------------------------------------------------------
# Functional Tests
# ------------------------------------------------------------------------------

# Compile the snippets shown in the tutorial against the template headers.
add_executable(
  qdmi_tutorial_test
  ${PROJECT_SOURCE_DIR}/examples/tutorial/tutorial_device.cpp
  ${PROJECT_SOURCE_DIR}/templates/device/test/test_my_device_tutorial.cpp)
target_compile_features(qdmi_tutorial_test PRIVATE cxx_std_20)
target_compile_definitions(
  qdmi_tutorial_test
  PRIVATE MY_QDMI_DEVICE_ID="$<TARGET_PROPERTY:my-qdmi-device,QDMI_DEVICE_ID>"
          MY_QDMI_device_EXPORTS)
target_include_directories(
  qdmi_tutorial_test
  PRIVATE $<TARGET_PROPERTY:my-qdmi-device,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(
  qdmi_tutorial_test PRIVATE qdmi::qdmi qdmi::qdmi_project_warnings
                             GTest::gtest_main)
gtest_discover_tests(qdmi_tutorial_test)

# create an executable in which the tests will be stored
add_executable(qdmi_test test_qdmi.cpp)
target_include_directories(qdmi_test
                           PRIVATE "${PROJECT_SOURCE_DIR}/cmake/conformance")

# link the Google test infrastructure to the test executable.
target_link_libraries(
  qdmi_test
  PRIVATE qdmi::qdmi
          qdmi::test_impl
          qdmi::example_tool
          qdmi::example_fomac
          qdmi::example_driver
          qdmi::qdmi_project_warnings
          GTest::gtest_main
          GTest::gmock)

target_compile_features(qdmi_test PRIVATE cxx_std_20)
target_compile_definitions(
  qdmi_test
  PRIVATE
    QDMI_TEST_EXAMPLE_DEVICE_PATH="$<PATH:RELATIVE_PATH,$<TARGET_FILE:cxx-qdmi-device>,${CMAKE_CURRENT_BINARY_DIR}>"
    QDMI_TEST_TEMPLATE_DEVICE_PATH="$<PATH:RELATIVE_PATH,$<TARGET_FILE:my-qdmi-device>,${CMAKE_CURRENT_BINARY_DIR}>"
)

if(WIN32)
  add_custom_command(
    TARGET qdmi_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:qdmi_example_driver> $<TARGET_FILE_DIR:qdmi_test>
    VERBATIM)
endif()

# discover tests
gtest_discover_tests(
  qdmi_test
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
             DISCOVERY_TIMEOUT 60)

# ensure cxx-qdmi-device are built whenever qdmi_test is built. Those targets
# build the dynamic libraries that are loaded in the tests.
add_dependencies(qdmi_test cxx-qdmi-device)
# ensure my_device_test is built whenever qdmi_test is built. That target
# ensures that there is no compilation error in the templates provided with QDMI
# and their tests.
add_dependencies(qdmi_test my-qdmi-device-test qdmi_tutorial_test)

if(UNIX)
  add_subdirectory(exports)
endif()
