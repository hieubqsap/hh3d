#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -Iinclude)
g++ "${flags[@]}" source/catalog.cpp tests/catalog_test.cpp -o "$tmp/catalog-test"
"$tmp/catalog-test"
g++ "${flags[@]}" source/catalog.cpp source/network.cpp tests/network_probe.cpp $(pkg-config --cflags --libs libcurl) -o "$tmp/network-probe"
echo "PASS: host network probe compiled (libcurl)"
if [[ "${1:-}" == "--live" ]]; then "$tmp/network-probe"; fi
