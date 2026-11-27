#!/usr/bin/env bash
# Runs every offline test and writes the reports. usage: tests/run_all.sh <buildDir>
set -euo pipefail
B="${1:-build-linux}"
cd "$(dirname "$0")/.."
mkdir -p reports
A="$B/XoxicoaVoxAudit_artefacts/Release/XoxicoaVoxAudit"
U="$B/XoxicoaVoxUISnapshot_artefacts/Release/XoxicoaVoxUISnapshot"
(cd reports && "../$A" unit UNIT_TESTS.txt > /dev/null) && u=ok || u=FAIL
(cd reports && "../$A" knobs KNOB_AUDIBILITY.txt > /dev/null) && k=ok || k=FAIL
"$U" uitest > reports/UI_TESTS.txt && ui=ok || ui=FAIL
{
  echo "Xoxicoa Vox test summary ($(date '+%Y-%m-%d %H:%M %Z'))"
  echo "unit tests:  $(tail -1 reports/UNIT_TESTS.txt)"
  echo "UI tests:    $(tail -1 reports/UI_TESTS.txt)"
  echo "knob test:   $(tail -1 reports/KNOB_AUDIBILITY.txt)"
  grep -q "10.15" CMakeLists.txt && echo "deployment target: 10.15 (CMakeLists.txt + CI check)"
} | tee reports/TEST_SUMMARY.txt
[ "$u$k$ui" = "okokok" ]
