#!/bin/bash
# build-probe.sh: compila SDL3 3.4.12 + probe.c para x86_64 (host, para validar) e aarch64 (R36S).
# Variaveis: R36S_SYSROOT (rootfs aarch64 montado), R36S_GCCLIB (dir .../lib/gcc/aarch64-linux-gnu/14),
#            CROSS_PREFIX_BIN (clang/lld no PATH).  Saida: probe-host, probe-arm64 e *.log.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); cd "$HERE"
: "${R36S_SYSROOT:?defina R36S_SYSROOT (rootfs aarch64 montado, ex.: /mnt/r36s-rootfs)}"
: "${R36S_GCCLIB:?defina R36S_GCCLIB (ex.: .../gccroot/usr/lib/gcc/aarch64-linux-gnu/14)}"
mkdir -p work && cd work
[ -f SDL3-3.4.12.tar.gz ] || curl -sL -o SDL3-3.4.12.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-3.4.12/SDL3-3.4.12.tar.gz
[ -d SDL3-3.4.12 ] || tar xzf SDL3-3.4.12.tar.gz
[ -d vulkan-inc ] || { curl -sL -o vh.tar.gz https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.3.296.tar.gz; mkdir -p vh vulkan-inc; tar xzf vh.tar.gz -C vh --strip-components=1; cp -r vh/include/vulkan vulkan-inc/; rm vh.tar.gz; }
cat > tc-arm64.cmake <<EOF2
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_SYSROOT $R36S_SYSROOT)
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_C_FLAGS_INIT "--sysroot=$R36S_SYSROOT --gcc-install-dir=$R36S_GCCLIB -fuse-ld=lld -I$PWD/vulkan-inc")
set(CMAKE_EXE_LINKER_FLAGS_INIT "--sysroot=$R36S_SYSROOT --gcc-install-dir=$R36S_GCCLIB -fuse-ld=lld -L$R36S_GCCLIB -L$R36S_SYSROOT/usr/lib/aarch64-linux-gnu")
set(CMAKE_FIND_ROOT_PATH $R36S_SYSROOT)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
EOF2
cmake -S SDL3-3.4.12 -B b-arm64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/tc-arm64.cmake -DCMAKE_BUILD_TYPE=Release \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
  -DSDL_VULKAN=ON -DSDL_X11=ON -DSDL_WAYLAND=OFF -DSDL_X11_XTEST=OFF -DSDL_LIBTHAI=OFF > cfg-arm64.log
cmake --build b-arm64 -j"$(nproc)" > build-arm64.log
mkdir -p xlibs; ln -sf "$R36S_SYSROOT/usr/lib/aarch64-linux-gnu/libfribidi.so.0" xlibs/libfribidi.so
clang --target=aarch64-linux-gnu --sysroot="$R36S_SYSROOT" --gcc-install-dir="$R36S_GCCLIB" -fuse-ld=lld \
  -L"$R36S_GCCLIB" -L"$R36S_SYSROOT/usr/lib/aarch64-linux-gnu" -L"$PWD/xlibs" \
  "$HERE/probe.c" -I SDL3-3.4.12/include -I "$HERE" b-arm64/libSDL3.a -lm -lpthread -ldl -lfribidi \
  -o "$HERE/../probe-arm64"
echo "probe-arm64: $HERE/../probe-arm64"
# host (valida a logica do probe com X11+Vulkan do PC)
cmake -S SDL3-3.4.12 -B b-host -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON \
  -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_VULKAN=ON -DSDL_X11_XTEST=OFF \
  -DSDL_LIBTHAI=OFF -DSDL_X11_XSCRNSAVER=OFF -DCMAKE_C_FLAGS="-I$PWD/vulkan-inc" > cfg-host.log
cmake --build b-host -j"$(nproc)" > build-host.log
clang "$HERE/probe.c" -I SDL3-3.4.12/include -I "$HERE" b-host/libSDL3.a -lm -lpthread -ldl -o "$HERE/../probe-host"
echo "probe-host: $HERE/../probe-host"
