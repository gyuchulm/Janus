#!/bin/sh
# macOS build. Pass a SuperCollider source directory matching your installation.
set -eu
cd "$(dirname "$0")"
sc=${1:?Usage: ./build.sh /path/to/supercollider-source}
test -r "$sc/include/plugin_interface/SC_PlugIn.h" || { echo "SC headers missing" >&2; exit 1; }
mkdir -p plugins
build_dir=$(mktemp -d "$PWD/plugins/.build.XXXXXX")
trap 'rm -rf "$build_dir"' EXIT
build_plugin() {
    name="$1"
    shift
    "${CXX:-clang++}" -std=c++17 -O3 -Wall -Wextra -fvisibility=hidden -bundle \
        -isystem "$sc/include/plugin_interface" -isystem "$sc/include/common" \
        -isystem "$sc/include/server" "$@" Source/Janus.cpp -o "$build_dir/$name.scx"
    codesign --force --sign - "$build_dir/$name.scx"
}
build_plugin Janus
build_plugin Janus_supernova -DSUPERNOVA
mv "$build_dir"/*.scx plugins/
