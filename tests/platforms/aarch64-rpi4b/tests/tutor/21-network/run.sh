#!/usr/bin/env bash
# run.sh -- lesson 21 on the board, with its clients on this computer.
#
#     platforms/aarch64-rpi4b/tests/tutor/21-network/run.sh [1cpu|4cpu]
#
# The Pi's Ethernet cable must be on a network with DHCP that this computer can
# reach. Starts the CTest case, waits for the address the board reports to the
# runner, runs host/tutor_net_host.py against it, then waits for the verdict.
#
# Env: BUILD (the build folder; default the debug one), UOS_HW_ADAPTER_SERIAL
# (the Pi's probe).
set -u

V="${1:-4cpu}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TESTS="$(cd "$HERE/../../../../.." && pwd)" # rtos/tests
BUILD="${BUILD:-$TESTS/build/aarch64-rpi4b-cmake-gcc-debug}"
WORK="${TMPDIR:-/tmp}/uos-tutor-network"
mkdir -p "$WORK"
LOG="$WORK/tutor-21-network-$V.log"
: > "$LOG"

PATH="$TESTS/xpacks/.bin:$BUILD/xpacks/.bin:$PATH" ctest --test-dir "$BUILD" -V \
  -R "^aarch64-rpi4b-tutor-21-network-$V-hwd\$" > "$LOG" 2>&1 &
BOARD=$!

ADDRESS=""
while [[ -z "$ADDRESS" ]] && kill -0 "$BOARD" 2>/dev/null; do
  sleep 0.5
  ADDRESS="$(sed -n 's/.*TCP service ready at \([0-9.]*:[0-9]*\).*/\1/p' "$LOG" | head -1)"
done
HOST_OK=1
if [[ -n "$ADDRESS" ]]; then
  python3 "$HERE/host/tutor_net_host.py" "$ADDRESS" && HOST_OK=0
else
  echo "run.sh: the board never reported its address" >&2
fi
wait "$BOARD"
BOARD_OK=$?
grep -E "RESULT:" "$LOG"
echo "host: $([[ $HOST_OK == 0 ]] && echo PASS || echo FAIL); board: $([[ $BOARD_OK == 0 ]] && echo PASS || echo FAIL) (log: $LOG)"
[[ $HOST_OK == 0 && $BOARD_OK == 0 ]]
