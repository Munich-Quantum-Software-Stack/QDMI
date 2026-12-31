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

"""Paths to the packaged QDMI device library and headers."""

# ruff: file-ignore[non-empty-init-module]

import sys
from importlib.metadata import distribution
from pathlib import Path

__all__ = [
    "CXX_QDMI_CMAKE_DIR",
    "CXX_QDMI_INCLUDE_DIR",
    "CXX_QDMI_LIBRARY_PATH",
]


def __dir__() -> list[str]:
    return __all__


_headers = distribution("cxx-qdmi").locate_file("cxx/qdmi/data/include/cxx_qdmi")
CXX_QDMI_INCLUDE_DIR = Path(str(_headers)).resolve(strict=True).parent
_DATA = CXX_QDMI_INCLUDE_DIR.parent
_TARGET = "cxx-qdmi-device"

if sys.platform == "win32":
    _library = _DATA / "bin" / f"{_TARGET}.dll"
    if not _library.is_file():
        _library = _library.with_name(f"lib{_TARGET}.dll")
else:
    _lib_dir = _DATA / "lib"
    if not _lib_dir.exists():
        _lib_dir = _DATA / "lib64"
    _suffix = "dylib" if sys.platform == "darwin" else "so"
    _library = _lib_dir / f"lib{_TARGET}.{_suffix}"

if not _library.is_file():
    msg = f"Missing QDMI library: {_library}"
    raise FileNotFoundError(msg)
CXX_QDMI_LIBRARY_PATH = _library
CXX_QDMI_CMAKE_DIR = (_DATA / "share" / "cmake").resolve(strict=True)
