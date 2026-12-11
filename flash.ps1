# FILE: flash.ps1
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
# process may own the debug probe at a time. The binary path is
# handed to OpenOCD as an absolute forward-slash path inside braces,
# because OpenOCD parses -c strings as Tcl, which eats backslashes.
# This is the Windows equivalent of flash.sh; the two must stay in
# lockstep: same base address, same verify, same conservative clock.
#
# Environment variables:
#   PICO_OPENOCD   Directory containing openocd.exe AND its scripts\
#                  directory. Default:
#                  $env:USERPROFILE\.pico-sdk\openocd\0.12.0+dev
#   ADAPTER_SPEED  SWD clock in kHz. Default: 5000. Deliberately
#                  conservative for this write path; lower it to
#                  1000 if verify mismatches appear.
#
# Requirements:
#   The Debug Probe must use the WinUSB driver. If OpenOCD reports
#   "unable to open CMSIS-DAP device", install it with Zadig
#   (https://zadig.akeo.ie/), selecting "Debug Probe (CMSIS-DAP)"
#   -> WinUSB.
#
# Examples:
#   .\flash.ps1 WEEK04\0x0005_intro-to-variables\build\0x0005_intro-to-variables.bin
#   $env:ADAPTER_SPEED=1000; .\flash.ps1 build\hacked.bin
#
# Exit status: 0 = flashed, verified, core released. 1 = input file
# missing or OpenOCD not found. Any other status is propagated from
# OpenOCD so a failed verify is never swallowed.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 4, 2026
# UPDATE DATE: December 10, 2026
#

# Declare the binary path parameter
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateNotNullOrEmpty()]
    [string]$Bin
)

# Require strict execution
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Check the binary file exists
if (-not (Test-Path -PathType Leaf $Bin)) {
    Write-Error "file not found: $Bin"
    Write-Host "build it first: cmake -B build -G Ninja -DPICO_BOARD=pico2 -DPICO_PLATFORM=rp2350 ; cmake --build build"
    exit 1
}

# Resolve the OpenOCD toolchain
$OCD = if ($env:PICO_OPENOCD) { $env:PICO_OPENOCD } else { "$env:USERPROFILE\.pico-sdk\openocd\0.12.0+dev" }
if (-not (Test-Path "$OCD\openocd.exe")) {
    Write-Error "OpenOCD not found at $OCD\openocd.exe (set PICO_OPENOCD to the directory containing openocd.exe)"
    exit 1
}

# Set the SWD adapter speed
$SPEED = if ($env:ADAPTER_SPEED) { $env:ADAPTER_SPEED } else { "5000" }

# Print the flashing message
Write-Host "Flashing $Bin -> 0x10000000 using $OCD\openocd.exe (SWD $SPEED kHz)"

# Resolve the binary path for OpenOCD
$BinTcl = (Resolve-Path $Bin).Path -replace '\\', '/'

# Program the binary into flash
& "$OCD\openocd.exe" `
  -s "$OCD\scripts" `
  -f interface/cmsis-dap.cfg `
  -f target/rp2350.cfg `
  -c "adapter speed $SPEED" `
  -c "program {$BinTcl} 0x10000000 verify reset exit"

# Exit with the OpenOCD status
exit $LASTEXITCODE
