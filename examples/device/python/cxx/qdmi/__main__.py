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

"""Command line interface for the CXX QDMI device library."""

import argparse
from importlib.metadata import version

from . import (
    CXX_QDMI_CMAKE_DIR,
    CXX_QDMI_INCLUDE_DIR,
    CXX_QDMI_LIBRARY_PATH,
)


def main() -> None:
    """Print the requested path or the device package version."""
    parser = argparse.ArgumentParser(prog="cxx-qdmi", description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--version", action="version", version=version("cxx-qdmi"))
    for option, path, help_text in (
        ("--include_dir", CXX_QDMI_INCLUDE_DIR, "Print the path to the cxx-qdmi C/C++ include directory"),
        ("--cmake_dir", CXX_QDMI_CMAKE_DIR, "Print the path to the cxx-qdmi CMake module directory"),
        ("--lib_path", CXX_QDMI_LIBRARY_PATH, "Print the path to the cxx-qdmi shared library"),
    ):
        group.add_argument(option, action="store_const", dest="path", const=path, help=help_text)

    args = parser.parse_args()
    if args.path is None:
        parser.print_help()
    else:
        print(args.path)


if __name__ == "__main__":
    main()
