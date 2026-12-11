#!/bin/sh
# Expand the bitmap include for editors that accept a single C source file.
set -eu
cd "$(dirname "$0")/.."
test -r assets/bitmaps.inc
sed '/^#include "assets\/bitmaps\.inc"$/{
r assets/bitmaps.inc
d
}' main.c
