#!/bin/sh
# The packages tools/release/build_linux.sh and build_windows.sh need on Ubuntu 22.04 (GitHub's
# ubuntu-22.04 runner): clang and lld 20 from apt.llvm.org, GCC 13's C++ library from Ubuntu's
# toolchain PPA (ReXGlue uses C++23's <format> and <expected>), and the headers SDL 3 builds its
# Linux backends with (it loads their libraries at run time). Run with sudo.
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -q
apt-get install -y -q wget gnupg lsb-release software-properties-common ca-certificates
add-apt-repository -y ppa:ubuntu-toolchain-r/test
wget -q https://apt.llvm.org/llvm.sh -O /tmp/llvm.sh
bash /tmp/llvm.sh 20
apt-get install -y -q clang-20 lld-20 g++-13 libstdc++-13-dev ninja-build nasm patchelf ccache \
  make pkg-config git curl unzip xz-utils file \
  libx11-dev libx11-xcb-dev libxcb1-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev \
  libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev libgles-dev \
  libdrm-dev libgbm-dev libpulse-dev libasound2-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev \
  libibus-1.0-dev libusb-1.0-0-dev
