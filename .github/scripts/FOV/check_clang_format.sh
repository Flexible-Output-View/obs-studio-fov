#!/bin/bash

# Check the formatting of the files written by the FOV team only (debt item
# D9). The rest of the fork is upstream OBS Studio code and follows its own
# history, so it is deliberately left out.
set -euo pipefail

files=(
  "frontend/utility/FOVSystem.cpp"
  "frontend/utility/FOVSystem.hpp"
)

while IFS= read -r -d '' file; do
  files+=("$file")
done < <(find plugins/flexible-output-view -type f \
  \( -name '*.c' -o -name '*.cpp' -o -name '*.h' -o -name '*.hpp' \) -print0)

if (( ${#files[@]} == 0 )); then
  echo "No FOV C/C++ files found."
  exit 0
fi

echo "Checking ${#files[@]} FOV files with $(clang-format --version)"
clang-format --dry-run --Werror --style=file "${files[@]}"
echo "All FOV files are correctly formatted."
