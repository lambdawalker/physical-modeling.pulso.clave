#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../Source"
mkdir -p build
"${CXX:-g++}" -std=c++20 -O2 -I. -Istandalone tools/compare.cpp -o build/compare
"${PYTHON:-python3}" tools/demo.py
