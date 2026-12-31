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

"""Command line interface for the QDMI device library."""

import argparse
import sys
from importlib.metadata import version

from . import (
    MY_QDMI_CMAKE_DIR,
    MY_QDMI_INCLUDE_DIR,
    MY_QDMI_LIBRARY_PATH,
)


def main() -> None:
    """Print the requested path or the device package version."""
    parser = argparse.ArgumentParser(
        prog="my-qdmi",
        description="Command line interface for the QDMI device library.",
    )
    if sys.version_info >= (3, 14):
        parser.suggest_on_error = True

    group = parser.add_mutually_exclusive_group()
    group.add_argument("--version", action="version", version=version("my-qdmi"))
    for option, path, help_text in (
        ("--include_dir", MY_QDMI_INCLUDE_DIR, "Print the C/C++ include directory"),
        ("--cmake_dir", MY_QDMI_CMAKE_DIR, "Print the CMake module directory"),
        ("--lib_path", MY_QDMI_LIBRARY_PATH, "Print the shared library path"),
    ):
        group.add_argument(option, action="store_const", dest="path", const=path, help=help_text)

    args = parser.parse_args()
    if args.path is None:
        parser.print_help()
    else:
        print(args.path)


if __name__ == "__main__":
    main()
