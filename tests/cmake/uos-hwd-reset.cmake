# -----------------------------------------------------------------------------
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
# -----------------------------------------------------------------------------

# A board reset that drops the debug link, before a hardware test: one OpenOCD
# session that runs the reset, then a wait for the board to come back (the
# Pi's firmware to boot and re-enable JTAG). A CTest fixture of the test
# (uos_tests_add_hwd's RESET), run as:
#
#   cmake -D OPENOCD=<openocd> -D ARGS=<openocd arguments, joined with '|'>
#         -D EXPECT=<regex the session's output must match>
#         -D WAIT=<seconds> -D LOG=<log file>
#         [-D REJECT=<regex>] [-D TRIES=<n>] -P uos-hwd-reset.cmake
#
# A session fails when its output does not match EXPECT (OpenOCD did not reach
# the board: off, not booted, the wrong probe), or when it matches REJECT: it
# reached the board but could not drive it, so the reset may not have happened,
# and the test would be loaded over the previous one, still running. REJECT
# (the default below) names what only a failed session prints: a core not
# examined, the probe's USB link losing commands, the probe held by another
# OpenOCD, a dead scan chain. Not what a good reset prints once it has dropped
# the debug link: "Invalid ACK (7)" and "JTAG-DP STICKY ERROR" (the Pi boards'
# watchdog), "Could not read DSCR register" (the Lyra's global reset). A failed session is started again, up to TRIES times
# (default 3), 3 s apart; the log keeps every attempt. When none succeeds the
# fixture fails, and the test is not run.

foreach (_v OPENOCD ARGS EXPECT WAIT LOG)
  if (NOT DEFINED ${_v})
    message (FATAL_ERROR "uos-hwd-reset.cmake: ${_v} is not set.")
  endif ()
endforeach ()
if (NOT DEFINED REJECT)
  set (
    REJECT
    "Examination failed|Could not initialize the APB-AP|error (reading|writing|submitting) USB|CMSIS-DAP command [A-Z_]+ failed|Resource busy|could not claim interface|scan chain interrogation failed"
  )
endif ()
if (NOT DEFINED TRIES OR TRIES LESS 1)
  set (TRIES 3)
endif ()

string (REPLACE "|" ";" _args "${ARGS}")
file (WRITE "${LOG}" "")
foreach (_try RANGE 1 ${TRIES})
  execute_process (
    COMMAND "${OPENOCD}" ${_args}
    OUTPUT_VARIABLE _out ERROR_VARIABLE _out
    TIMEOUT 60)
  file (APPEND "${LOG}" "===== attempt ${_try} of ${TRIES}\n${_out}\n")

  if (NOT _out MATCHES "${EXPECT}")
    set (_why "did not reach the board")
  elseif (_out MATCHES "${REJECT}")
    set (_why "reached the board but could not drive it (${CMAKE_MATCH_0})")
  else ()
    set (_why "")
    break ()
  endif ()
  message (STATUS "reset attempt ${_try} of ${TRIES} ${_why}")
  if (_try LESS TRIES)
    execute_process (COMMAND "${CMAKE_COMMAND}" -E sleep 3)
  endif ()
endforeach ()

if (_why)
  message (FATAL_ERROR
    "The reset session ${_why}, ${TRIES} times (see ${LOG}): power-cycle the "
    "board, check its probe, its USB connection and its wiring.")
endif ()

message (STATUS "reset done; waiting ${WAIT} s for the board")
execute_process (COMMAND "${CMAKE_COMMAND}" -E sleep "${WAIT}")
