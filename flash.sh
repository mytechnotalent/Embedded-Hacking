#!/bin/bash

#
# FILE: flash.sh
#
# DESCRIPTION:
# Flash script for RP2350 XIP flash programming via OpenOCD.
#
# BRIEF:
# Programs a raw .bin into RP2350 XIP flash at 0x10000000 via the
# Pico Debug Probe + OpenOCD, verifies by reading the flash back,
# then resets so the new firmware runs. A raw .bin carries no
# address information, so the load address MUST be 0x10000000 (where
# the boot ROM jumps after pulling the reset vector from the XIP
# window); flashing anywhere else produces a board that enumerates
# over USB and then does nothing. The target must be running the
# stock RP2350 bootrom (power-up or BOOTSEL+UF2 state). Exactly one
# process may own the debug probe at a time.
#
# Environment variables:
#   PICO_OPENOCD   Directory containing the openocd binary AND its
#                  scripts/ directory. Default:
#                  $HOME/.pico-sdk/openocd/0.12.0+dev
#   ADAPTER_SPEED  SWD clock in kHz. Default: 5000. Deliberately
#                  conservative for this write path; lower it to
#                  1000 if verify mismatches appear.
#
# Examples:
#   ./flash.sh WEEK04/0x0005_intro-to-variables/build/0x0005_intro-to-variables.bin
#   ADAPTER_SPEED=1000 ./flash.sh build/hacked.bin
#
# Exit status: 0 = flashed, verified, core released. 1 = bad usage,
# missing input file, or OpenOCD not found. Any other status is
# propagated from OpenOCD so a failed verify is never swallowed.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 4, 2026
# UPDATE DATE: December 10, 2026
#

# Exit on any error
set -euo pipefail

# Validate the binary argument
BIN="${1:-}"
if [ -z "$BIN" ]; then
  echo "usage: $0 <path-to-file.bin>" >&2
  exit 1
fi

# Check the binary file exists
if [ ! -f "$BIN" ]; then
  echo "error: file not found: $BIN" >&2
  echo "       build it first:  cmake -B build -G Ninja -DPICO_BOARD=pico2 -DPICO_PLATFORM=rp2350 && cmake --build build" >&2
  exit 1
fi

# Resolve the OpenOCD toolchain
OCD="${PICO_OPENOCD:-$HOME/.pico-sdk/openocd/0.12.0+dev}"
if [ ! -x "$OCD/openocd" ]; then
  echo "error: OpenOCD not found at $OCD/openocd" >&2
  echo "       set PICO_OPENOCD=/path/to/openocd (the directory containing the openocd binary)" >&2
  exit 1
fi

# Set the SWD adapter speed
SPEED="${ADAPTER_SPEED:-5000}"

# Program the binary into flash
echo "Flashing $BIN -> 0x10000000 using $OCD/openocd (SWD ${SPEED} kHz)"
"$OCD/openocd" \
  -s "$OCD/scripts" \
  -f interface/cmsis-dap.cfg \
  -f target/rp2350.cfg \
  -c "adapter speed ${SPEED}" \
  -c "program $BIN 0x10000000 verify reset exit"
