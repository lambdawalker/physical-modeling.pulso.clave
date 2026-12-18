#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++20 -O2 -I Source docs/sounds.cpp -o "$work/sounds"
"$work/sounds" "$work" > "$work/voices.tsv"
python3 docs/build.py "$work"
