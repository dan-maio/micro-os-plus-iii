#!/usr/bin/env bash
# run.sh -- the capstone on the board, with its USB transfer from the host.
#
#     platforms/aarch64-rpi4b/tests/tutor/19-capstone/run.sh [1cpu|4cpu] [file]
#
# Power-cycle the board first. The PC's cable must be on the Pi 4's USB-C
# socket (the board powered through the GPIO header or a power/data splitter).
#
#   1. builds the host tool, usb_test_host (../../usb_big_test/host/), once;
#   2. starts the board run, the CTest case tutor-19-capstone-<version>-hwd, in
#      the background;
#   3. waits for the gadget (1d6b:0104) on the host's bus;
#   4. sends the file (default: 512 KiB of random bytes) with --big and checks
#      the echo;
#   5. waits for the board's verdict.
#
# Env: BUILD (the build folder; default the debug one), UOS_HW_ADAPTER_SERIAL
# (the Pi's probe).
set -u

V="${1:-4cpu}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TESTS="$(cd "$HERE/../../../../.." && pwd)" # rtos/tests
BUILD="${BUILD:-$TESTS/build/aarch64-rpi4b-cmake-gcc-debug}"
GADGET=1d6b:0104
WORK="${TMPDIR:-/tmp}/uos-capstone-usb"
mkdir -p "$WORK"

# 1. The host tool.
HOST="$WORK/usb_test_host"
if [[ ! -x "$HOST" ]]; then
  g++ -std=c++23 -O2 $(pkg-config --cflags libusb-1.0) \
    "$HERE/../../usb_big_test/host/usb_test_host.cpp" \
    $(pkg-config --libs libusb-1.0) -o "$HOST" || exit 2
fi

# The file to send.
FILE="${2:-$WORK/usbfile.bin}"
[[ -f "$FILE" ]] || head -c 524288 /dev/urandom > "$FILE"
rm -f "$FILE.bak"

# 2. The board run.
LOG="$WORK/hw-tutor-19-capstone-$V.log"
PATH="$TESTS/xpacks/.bin:$BUILD/xpacks/.bin:$PATH" ctest --test-dir "$BUILD" -V \
  -R "^aarch64-rpi4b-tutor-19-capstone-$V-hwd\$" > "$LOG" 2>&1 &
BOARD=$!

# 3. The gadget on the bus -- this run's: only once the runner has started the
# new image (after its reset, which removes a gadget a previous run left on
# the bus; looking earlier found that old one, just as it went away).
for _ in $(seq 1 120); do
  grep -q "stage: resume" "$LOG" 2>/dev/null && break
  kill -0 "$BOARD" 2>/dev/null || break
  sleep 1
done
for _ in $(seq 1 90); do
  lsusb | grep -q "$GADGET" && break
  kill -0 "$BOARD" 2>/dev/null || break
  sleep 1
done

# 4. The transfer.
HOST_OK=1
if lsusb | grep -q "$GADGET"; then
  sleep 2
  (cd "$(dirname "$FILE")" && timeout 120 "$HOST" --big "$(basename "$FILE")") && HOST_OK=0
else
  echo "run.sh: the gadget did not appear on the bus" >&2
fi

# 5. The board's verdict.
wait "$BOARD"
BOARD_OK=$?
grep -E "(USB:|tests/tutor19)|RESULT:" "$LOG"
echo "host: $([[ $HOST_OK == 0 ]] && echo PASS || echo FAIL); board: $([[ $BOARD_OK == 0 ]] && echo PASS || echo FAIL) (log: $LOG)"
[[ $HOST_OK == 0 && $BOARD_OK == 0 ]]
