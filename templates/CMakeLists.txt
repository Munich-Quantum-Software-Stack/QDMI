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

# Template instantiation should be an explicit action (build target), not a
# configure-time side effect.
option(QDMI_GENERATE_TEMPLATE
       "Enable targets to generate a prefixed device template" OFF)

if(QDMI_GENERATE_TEMPLATE)
  set(TEMPLATE_PREFIX
      "MY"
      CACHE STRING "Prefix for the template")
  string(TOLOWER "${TEMPLATE_PREFIX}" TEMPLATE_prefix)

  set(TEMPLATE_PATH
      "${PROJECT_SOURCE_DIR}/../${TEMPLATE_prefix}-qdmi-device"
      CACHE PATH "Path where the instantiated template should be generated")
  option(TEMPLATE_TEST_SUITE "Generate the device tutorial checkpoints" OFF)
  set(generator_args
      "-DQDMI_TEMPLATE_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/device"
      "-DQDMI_TEMPLATE_OUTPUT_DIR=${TEMPLATE_PATH}"
      "-DQDMI_TEMPLATE_PREFIX=${TEMPLATE_PREFIX}"
      "-DQDMI_TEMPLATE_TEST_SUITE=${TEMPLATE_TEST_SUITE}")
  set(generator_script "${PROJECT_SOURCE_DIR}/cmake/GenerateTemplate.cmake")

  add_custom_target(
    qdmi-template
    COMMAND "${CMAKE_COMMAND}" ${generator_args} -P "${generator_script}"
    COMMENT "Generate the ${TEMPLATE_PREFIX} QDMI device in ${TEMPLATE_PATH}"
    VERBATIM)

  add_custom_target(
    qdmi-template-clean
    COMMAND "${CMAKE_COMMAND}" ${generator_args} -DQDMI_TEMPLATE_CLEAN=ON -P
            "${generator_script}"
    COMMENT "Remove ${TEMPLATE_PATH} and regenerate the QDMI device"
    VERBATIM)
endif()

add_subdirectory(device)
