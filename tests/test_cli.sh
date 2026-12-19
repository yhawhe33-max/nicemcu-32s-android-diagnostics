#!/bin/sh
set -eu
bin=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)/nicemcu-diag/nicemcu-diag
$bin version | grep -qx '1.0.0'
$bin help | grep -q 'never unlocks'
if "$bin" definitely-not-a-command >/dev/null 2>&1; then exit 1; fi
if "$bin" adb-log --lines nope >/dev/null 2>&1; then exit 1; fi
printf '%s\n' 'CLI tests passed'
