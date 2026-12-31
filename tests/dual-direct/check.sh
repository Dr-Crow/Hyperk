#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
mkdir -p .build/host-tests
for profile in stock dual ethernet-fallback wifi-only wifi-fallback; do
 flags=""
 case "$profile" in
 stock) ;;
 dual) flags="-DHYPERK_DUAL_DIRECT=1" ;;
 ethernet-fallback) flags="-DHYPERK_DUAL_DIRECT=1 -DHYPERK_STREAM_FALLBACK=1" ;;
 wifi-only) flags="-DHYPERK_DUAL_DIRECT=1 -DHYPERK_STREAM_PREFERENCE=2" ;;
 wifi-fallback) flags="-DHYPERK_DUAL_DIRECT=1 -DHYPERK_STREAM_PREFERENCE=2 -DHYPERK_STREAM_FALLBACK=1" ;;
 esac
 if [ "${SANITIZE:-0}" = 1 ]; then flags="$flags -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"; fi
 ${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Wno-unused-function -DARDUINO_ARCH_ESP32 -DWEBSERVER_USE_ETHERNET -DGLEDOPTO_GL_C_616WL -DUSE_ASYNC_WEBSERWER -DAPP_NAME='"Hyperk"' $flags -Itests/dual-direct/stubs -Iinclude src/main.cpp tests/dual-direct/main_test.cpp -o ".build/host-tests/$profile"
 case "$profile" in
 dual) for scenario in dual late no-creds overlap; do ".build/host-tests/$profile" "$scenario"; done ;;
 wifi-only) ".build/host-tests/$profile" wifi-only; ".build/host-tests/$profile" neither ;;
 *) ".build/host-tests/$profile" "$profile" ;;
 esac
done
for invalid in '-DHYPERK_STREAM_PREFERENCE=3' '-DHYPERK_STREAM_FALLBACK=2' '-DHYPERK_STREAM_RETURN_DELAY_MS=0' '-DHYPERK_DIRECT_HOST=0' '-DHYPERK_DIRECT_A=8'; do
 if "${CXX:-c++}" -std=c++17 -DARDUINO_ARCH_ESP32 -DWEBSERVER_USE_ETHERNET -DGLEDOPTO_GL_C_616WL -DUSE_ASYNC_WEBSERWER -DAPP_NAME='"Hyperk"' -DHYPERK_DUAL_DIRECT=1 "$invalid" -Itests/dual-direct/stubs -Iinclude -fsyntax-only src/main.cpp > .build/host-tests/invalid.log 2>&1; then
  echo "Unexpected valid configuration: $invalid"; exit 1
 fi
 grep -q 'static assertion failed' .build/host-tests/invalid.log || { cat .build/host-tests/invalid.log; exit 1; }
 echo "rejected $invalid"
done
