#!/bin/bash
# Usage (from devkitPro msys2 bash): ./build.sh [make args]
export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC
export PATH=$DEVKITPPC/bin:$DEVKITPRO/tools/bin:$PATH
cd "$(dirname "$0")" && make -j8 "$@"
