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
    "MY_QDMI_CMAKE_DIR",
    "MY_QDMI_INCLUDE_DIR",
    "MY_QDMI_LIBRARY_PATH",
]


def __dir__() -> list[str]:
    return __all__


def _resolve_library_path(data: Path) -> Path:
    """Return the packaged QDMI library path.

    Raises:
        FileNotFoundError: If the library or its directory is missing.
    """
    subdirs = ("bin",) if sys.platform == "win32" else ("lib", "lib64")
    for name in subdirs:
        directory = data / name
        if not directory.exists():
            continue
        library = next(directory.glob("*my-qdmi-device*"), None)
        if library is not None:
            return library
        msg = f"No QDMI library found in {directory}"
        raise FileNotFoundError(msg)

    msg = f"Missing {' or '.join(subdirs)} directory in {data}"
    raise FileNotFoundError(msg)


_headers = distribution("my-qdmi").locate_file("my/qdmi/data/include/my_qdmi")
_DATA = Path(str(_headers)).resolve(strict=True).parents[1]

MY_QDMI_LIBRARY_PATH = _resolve_library_path(_DATA)
MY_QDMI_INCLUDE_DIR = _DATA / "include"
assert MY_QDMI_INCLUDE_DIR.exists(), f"Missing include directory: {MY_QDMI_INCLUDE_DIR}"

MY_QDMI_CMAKE_DIR = _DATA / "share" / "cmake"
assert MY_QDMI_CMAKE_DIR.exists(), f"Missing CMake directory: {MY_QDMI_CMAKE_DIR}"
