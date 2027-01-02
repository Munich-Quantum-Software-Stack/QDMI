# Copyright (c) 2024 - 2027 QDMI Maintainers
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

import pytest

from my.qdmi import (
    MY_QDMI_CMAKE_DIR,
    MY_QDMI_INCLUDE_DIR,
    MY_QDMI_LIBRARY_PATH,
    _library_path,  # ruff: ignore[import-private-name] Test foreign wheel layouts.
)

_TARGET = "my-qdmi-device"


def test_installed_headers_and_cmake() -> None:
    """Check the files used by C and CMake consumers."""
    assert MY_QDMI_INCLUDE_DIR.name == "include"
    assert (MY_QDMI_INCLUDE_DIR / "my_qdmi" / "device.h").is_file()
    assert MY_QDMI_CMAKE_DIR.name == "cmake"
    package = MY_QDMI_CMAKE_DIR / _TARGET
    assert (package / f"{_TARGET}-config.cmake").is_file()


def test_windows_library(tmp_path: Path) -> None:
    """Ignore debug symbols and prefer the standard DLL over the MinGW name."""
    dll = tmp_path / "bin" / f"{_TARGET}.dll"
    dll.parent.mkdir()
    dll.with_suffix(".pdb").touch()
    with pytest.raises(FileNotFoundError):
        _library_path(tmp_path, "win32")
    mingw = dll.with_name(f"lib{dll.name}")
    mingw.touch()
    assert _library_path(tmp_path, "win32") == mingw
    dll.touch()
    assert _library_path(tmp_path, "win32") == dll


@pytest.mark.parametrize(("platform", "suffix"), [("linux", "so"), ("darwin", "dylib")])
def test_unix_library(tmp_path: Path, platform: str, suffix: str) -> None:
    """Use lib64 only when lib is absent."""
    filename = f"lib{_TARGET}.{suffix}"
    fallback = tmp_path / "lib64" / filename
    fallback.parent.mkdir()
    fallback.touch()
    assert _library_path(tmp_path, platform) == fallback
    library = tmp_path / "lib" / filename
    library.parent.mkdir()
    with pytest.raises(FileNotFoundError):
        _library_path(tmp_path, platform)
    library.touch()
    assert _library_path(tmp_path, platform) == library


def test_installed_library_loads() -> None:
    """Load the exported library and resolve the device entry point."""
    assert MY_QDMI_LIBRARY_PATH.is_file()
    assert _TARGET in MY_QDMI_LIBRARY_PATH.name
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
