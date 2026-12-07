#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
for feature in tatl_reminders bomber_approach camera_timing difficulty fast_time owl_intro owl_sword; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -I"$root/src" \
        "$root/tools/mm3d/${feature}_check.cpp" -o "$temp/$feature"
    "$temp/$feature"
done
