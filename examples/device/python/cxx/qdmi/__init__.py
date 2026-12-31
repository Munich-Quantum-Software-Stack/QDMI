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


def _library_path(data: Path, platform: str) -> Path:
    target = "cxx-qdmi-device"
    if platform == "win32":
        library = data / "bin" / f"{target}.dll"
        if library.is_file():
            return library
        library = library.with_name(f"lib{target}.dll")
    else:
        directory = data / "lib"
        if not directory.exists():
            directory = data / "lib64"
        suffix = "dylib" if platform == "darwin" else "so"
        library = directory / f"lib{target}.{suffix}"

    if not library.is_file():
        msg = f"Missing QDMI library: {library}"
        raise FileNotFoundError(msg)
    return library


_headers = distribution("cxx-qdmi").locate_file("cxx/qdmi/data/include/cxx_qdmi")
CXX_QDMI_INCLUDE_DIR = Path(str(_headers)).resolve(strict=True).parent
_DATA = CXX_QDMI_INCLUDE_DIR.parent
CXX_QDMI_LIBRARY_PATH = _library_path(_DATA, sys.platform)
CXX_QDMI_CMAKE_DIR = (_DATA / "share" / "cmake").resolve(strict=True)
