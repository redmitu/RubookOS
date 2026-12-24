#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make clean
make check
make iso
printf '\nRubookOS ISO: %s\n' "$(pwd)/$(make -s print-iso)"
