#!/usr/bin/env bash
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd -P)"

if [ ! -d "gccBuild" ]; then
  ./gccSrc/contrib/download_prerequisites
  mkdir -p gccBuild
  mkdir -p gccBin
  cd gccBuild
  ../gccSrc/configure --prefix="${SCRIPT_DIR}/gccBin" --enable-languages=c,fortran,c++ --disable-multilib
else
  cd gccBuild
fi

make -j$(nproc)
make install
