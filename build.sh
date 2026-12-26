#!/bin/sh
# Build the payload (src/rdr2-ps5-port.elf) inside the Linux build container (see Dockerfile).
set -eu
cd "$(dirname "$0")"
docker build -t rdr2-60fps-build .
docker run --rm -v "$PWD:/work" rdr2-60fps-build make -C src
ls -l src/*.elf
