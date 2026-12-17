#!/bin/bash
# Re-measure and re-match the preset levels (needs a QA build in build-qa with -DBP_BUILD_TESTS=ON).  Usage: tools/run_levels.sh <scratch dir>
set -e
cd "$(dirname "$0")/.."
S=${1:?scratch dir}
mkdir -p "$S"
rm -f tools/pro_gain.json
printf '#pragma once\nnamespace BPLevels { inline float trimDb(int) { return 0.0f; } }\n' > Source/PresetLevels.h
python3 -I tools/gen_presets_v27.py
cmake --build build-qa -j8 --target BassProfessorCheck > /dev/null
build-qa/BassProfessorCheck --measure "$S/m_off.csv" > /dev/null
python3 -I tools/level_match.py bake "$S/m_off.csv"
python3 -I tools/gen_presets_v27.py
cmake --build build-qa -j8 --target BassProfessorCheck > /dev/null
build-qa/BassProfessorCheck --measure "$S/m_pro.csv" --pro > /dev/null
python3 -I tools/level_match.py table "$S/m_pro.csv"
cmake --build build-qa -j8 --target BassProfessorCheck > /dev/null
build-qa/BassProfessorCheck --measure "$S/m_pro_final.csv" --pro > /dev/null
build-qa/BassProfessorCheck --measure "$S/m_off_final.csv" > /dev/null
echo done
