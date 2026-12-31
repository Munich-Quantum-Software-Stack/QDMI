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

"""Tests for the paths exported by the QDMI device package."""

from __future__ import annotations

import ctypes
from pathlib import Path

from my.qdmi import (
    MY_QDMI_CMAKE_DIR,
    MY_QDMI_INCLUDE_DIR,
    MY_QDMI_LIBRARY_PATH,
)


def test_installed_headers_and_cmake() -> None:
    """Check the files used by C and CMake consumers."""
    assert MY_QDMI_INCLUDE_DIR.name == "include"
    assert (MY_QDMI_INCLUDE_DIR / "my_qdmi" / "device.h").is_file()
    assert MY_QDMI_CMAKE_DIR.name == "cmake"
    package = MY_QDMI_CMAKE_DIR / "my-qdmi-device"
    assert (package / "my-qdmi-device-config.cmake").is_file()


def test_installed_library_loads() -> None:
    """Load the exported library and resolve the device entry point."""
    assert MY_QDMI_LIBRARY_PATH.is_file()
    assert "my-qdmi-device" in MY_QDMI_LIBRARY_PATH.name
    library = ctypes.CDLL(str(MY_QDMI_LIBRARY_PATH))
    assert callable(library.MY_QDMI_device_initialize)


def test_paths_are_pathlib_objects() -> None:
    """Test that all path variables are pathlib.Path objects."""
    assert isinstance(MY_QDMI_INCLUDE_DIR, Path)
    assert isinstance(MY_QDMI_CMAKE_DIR, Path)
    assert isinstance(MY_QDMI_LIBRARY_PATH, Path)


def test_paths_are_absolute() -> None:
    """Test that all paths are absolute."""
    assert MY_QDMI_INCLUDE_DIR.is_absolute()
    assert MY_QDMI_CMAKE_DIR.is_absolute()
    assert MY_QDMI_LIBRARY_PATH.is_absolute()
