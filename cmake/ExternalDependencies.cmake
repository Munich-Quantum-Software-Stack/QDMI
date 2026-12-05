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

include(FetchContent)
set(FETCH_PACKAGES "")

if(BUILD_QDMI_DOCS)
  set(DOXYGEN_VERSION
      1.18.0
      CACHE STRING "Doxygen version")
  set(DOXYGEN_REV
      "8e760943e5d9581a444cf327f43a0b4d20d29482" # Release_1_18_0
      CACHE STRING "Doxygen identifier (tag, branch or commit hash)")
  FetchContent_Declare(
    Doxygen
    GIT_REPOSITORY https://github.com/doxygen/doxygen.git
    GIT_TAG ${DOXYGEN_REV}
    SYSTEM EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS ${DOXYGEN_VERSION})
  list(APPEND FETCH_PACKAGES Doxygen)

  set(DOXYGEN_AWESOME_VERSION
      2.5.0
      CACHE STRING "Doxygen Awesome version")
  # renovate: datasource=github-tags depName=jothepro/doxygen-awesome-css
  set(DOXYGEN_AWESOME_REV
      "46483f1e5a70ffb9ecd3b82d0a1cd1b24edf13da" # tag=v2.5.0
      CACHE STRING "Doxygen Awesome identifier (tag, branch or commit hash)")
  FetchContent_Declare(
    doxygen-awesome-css
    GIT_REPOSITORY https://github.com/jothepro/doxygen-awesome-css.git
    GIT_TAG ${DOXYGEN_AWESOME_REV}
    EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS ${DOXYGEN_AWESOME_VERSION})
  list(APPEND FETCH_PACKAGES doxygen-awesome-css)
endif()

if(BUILD_QDMI_TESTS)
  set(GTEST_VERSION
      1.18.0
      CACHE STRING "Google Test version")
  # renovate: datasource=github-tags depName=google/googletest
  set(GTEST_REV
      "063de7e9578f82b369302001269680b4b1553359" # tag=v1.18.0
      CACHE STRING "Google Test identifier (tag, branch or commit hash)")
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG ${GTEST_REV}
    SYSTEM EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS ${GTEST_VERSION} NAMES GTest)
  list(APPEND FETCH_PACKAGES googletest)
endif()

# Make all declared dependencies available.
FetchContent_MakeAvailable(${FETCH_PACKAGES})

if(USE_INSTALLED_QDMI)
  find_package(QDMI ${PROJECT_VERSION} REQUIRED)
endif()
