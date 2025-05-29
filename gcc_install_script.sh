#!/bin/bash
set -e

# === CONFIGURATION ===
TARGET=i386-elf
PREFIX="$HOME/opt/cross"
PATH="$PREFIX/bin:$PATH"
NUM_CORES=1  # safer default for low-RAM machines

# === VERSIONS ===
GCC_VERSION=10.2.0
BINUTILS_VERSION=2.36.1
GMP_VERSION=6.2.1
MPFR_VERSION=4.1.0
MPC_VERSION=1.2.1
ISL_VERSION=0.24

# === SOURCE AND BUILD DIRS ===
SRC_DIR="$HOME/src"
BUILD_DIR="$SRC_DIR/build-gcc"
mkdir -p "$SRC_DIR"

# === DOWNLOAD AND EXTRACT ===
cd "$SRC_DIR"

download_and_extract() {
    local url=$1
    local tarname=$(basename "$url")
    local dirname=${tarname%.tar.*}

    if [ ! -d "$dirname" ]; then
        echo "Downloading $tarname..."
        curl -LO "$url"
        echo "Extracting $tarname..."
        tar -xf "$tarname"
    fi
}

download_and_extract "https://ftp.gnu.org/gnu/binutils/binutils-$BINUTILS_VERSION.tar.xz"
download_and_extract "https://ftp.gnu.org/gnu/gcc/gcc-$GCC_VERSION/gcc-$GCC_VERSION.tar.xz"
download_and_extract "https://ftp.gnu.org/gnu/gmp/gmp-$GMP_VERSION.tar.xz"
download_and_extract "https://ftp.gnu.org/gnu/mpfr/mpfr-$MPFR_VERSION.tar.xz"
download_and_extract "https://ftp.gnu.org/gnu/mpc/mpc-$MPC_VERSION.tar.gz"
download_and_extract "http://isl.gforge.inria.fr/isl-$ISL_VERSION.tar.xz"

# === LINK DEPENDENCIES INTO GCC TREE ===
cd gcc-$GCC_VERSION
ln -sf "../gmp-$GMP_VERSION" gmp
ln -sf "../mpfr-$MPFR_VERSION" mpfr
ln -sf "../mpc-$MPC_VERSION" mpc
ln -sf "../isl-$ISL_VERSION" isl

# === BUILD BINUTILS ===
mkdir -p "$BUILD_DIR/build-binutils"
cd "$BUILD_DIR/build-binutils"

../../binutils-$BINUTILS_VERSION/configure --target=$TARGET --prefix="$PREFIX" --with-sysroot --disable-nls --disable-werror
make -j"$NUM_CORES"
make install

# === BUILD GCC (only C) ===
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

../../gcc-$GCC_VERSION/configure --target=$TARGET --prefix="$PREFIX" --disable-nls --enable-languages=c --without-headers
make -j"$NUM_CORES" all-gcc
make install-gcc
make -j"$NUM_CORES" all-target-libgcc
make install-target-libgcc

echo
echo "✅ i386-elf GCC cross-compiler installed at: $PREFIX"
echo "👉 Add this to your shell config to use it:"
echo "export PATH=\"$PREFIX/bin:\$PATH\""

