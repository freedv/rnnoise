#!/bin/sh
# Run this to set up the build system: configure, makefiles, etc.
set -e

srcdir=`dirname $0`
test -n "$srcdir" && cd "$srcdir"

# The model sources are kept in this repository (see scripts/vendor_model.py),
# so the model only has to be downloaded from media.xiph.org without them.
if [ ! -f src/rnnoise_data.c ] || [ ! -f src/rnnoise_data.h ]; then
    ./download_model.sh
fi

echo "Updating build configuration files for rnnoise, please wait...."

autoreconf -isf
