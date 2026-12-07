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

cmake_minimum_required(VERSION 3.28...4.5)

project(
  cxx-qdmi-device
  LANGUAGES C CXX
  VERSION 0.2.0
  DESCRIPTION "CXX QDMI Device Implementation")

set(PROJECT_VERSION_PRERELEASE "")
set(PROJECT_VERSION_FULL "${PROJECT_VERSION}${PROJECT_VERSION_PRERELEASE}")

if(SKBUILD AND NOT PROJECT_VERSION_FULL STREQUAL SKBUILD_PROJECT_VERSION_FULL)
  message(
    FATAL_ERROR
      "CMake version ${PROJECT_VERSION_FULL} differs from Python version ${SKBUILD_PROJECT_VERSION_FULL}"
  )
endif()

if(PROJECT_IS_TOP_LEVEL
   AND NOT CMAKE_BUILD_TYPE
   AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE
      Release
      CACHE STRING "Choose the type of build." FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release"
                                               "MinSizeRel" "RelWithDebInfo")
endif()

include(CMakeDependentOption)

option(USE_INSTALLED_CXX_QDMI_DEVICE
       "Use an installed version of the CXX QDMI Device to build tests" OFF)

if(USE_INSTALLED_CXX_QDMI_DEVICE)
  find_package(cxx-qdmi-device ${PROJECT_VERSION} CONFIG REQUIRED)
endif()

if(PROJECT_IS_TOP_LEVEL AND "${CMAKE_EXPORT_COMPILE_COMMANDS}" STREQUAL "")
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

set(CMAKE_VERIFY_INTERFACE_HEADER_SETS ON)

set(QDMI_PREFIX "CXX")
set(CXX_QDMI_DEVICE_ID
    "cxx.default"
    CACHE STRING "Stable identifier for the CXX QDMI Device")

cmake_dependent_option(
  INSTALL_CXX_QDMI_DEVICE
  "Generate installation instructions for the CXX QDMI Device"
  ${PROJECT_IS_TOP_LEVEL} "NOT USE_INSTALLED_CXX_QDMI_DEVICE" OFF)
option(BUILD_CXX_QDMI_TESTS "Build tests for the CXX QDMI device"
       ${PROJECT_IS_TOP_LEVEL})
option(BUILD_CXX_QDMI_DOCS "Build documentation for the CXX QDMI device" OFF)

# Manage external dependencies
include(cmake/ExternalDependencies.cmake)

# Set target name
set(QDMI_TARGET_NAME "cxx-qdmi-device")

# Add the main library code
if(NOT USE_INSTALLED_CXX_QDMI_DEVICE)
  add_subdirectory(src)
endif()

# Add the documentation
if(BUILD_CXX_QDMI_DOCS)
  add_subdirectory(docs)
endif()

# Add the tests
if(BUILD_CXX_QDMI_TESTS)
  get_target_property(EXPORTED_QDMI_DEVICE_ID ${QDMI_TARGET_NAME}
                      QDMI_DEVICE_ID)
  get_target_property(EXPORTED_QDMI_DEVICE_PREFIX ${QDMI_TARGET_NAME}
                      QDMI_DEVICE_PREFIX)
  if(NOT EXPORTED_QDMI_DEVICE_ID STREQUAL "${CXX_QDMI_DEVICE_ID}")
    message(FATAL_ERROR "The CXX QDMI target does not export its stable ID")
  endif()
  if(NOT EXPORTED_QDMI_DEVICE_PREFIX STREQUAL "${QDMI_PREFIX}")
    message(FATAL_ERROR "The CXX QDMI target does not export its symbol prefix")
  endif()

  enable_testing()
  include(GoogleTest)
  add_subdirectory(test)
endif()
