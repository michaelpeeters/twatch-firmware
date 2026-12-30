#!/usr/bin/env bash
# Builds a variant next to the normal build:
#   tools/build-variant.sh test      controlled over USB, in build-test/    see docs/testing.md
#   tools/build-variant.sh iphone    trial for the iPhone, in build-iphone/ see docs/iphone.md
# TW_TEST_VERSION=0.33.1-v3.0 makes the test variant pretend to be older, to test updating.
set -euo pipefail
cd "$(dirname "$0")/.."
v=${1:-}
[ "$v" = test ] || [ "$v" = iphone ] || { sed -n '2,5p' "$0"; exit 2; }
idf.py -B "build-$v" -D "SDKCONFIG=build-$v/sdkconfig" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.$v" reconfigure build
