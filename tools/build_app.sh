#!/bin/sh
# Builds the launcher into launcher/build/PPSA91899 and a .zip of it. Needs the payload (make -C src),
# clang 18 and PS5_PAYLOAD_SDK. The steps are those of ps5-native-app-boilerplate's build.sh.
#   IMGUI, SKELETON   copies of what tools/get_deps.sh fetches
set -e
cd "$(dirname "$0")/../launcher"
: "${PS5_PAYLOAD_SDK:?points to the PS5 payload SDK}"
IMGUI=${IMGUI:-build/imgui}
SKELETON=${SKELETON:-build/skeleton}
CLANG=${CLANG:-clang++-18}
HOST_CXX=${HOST_CXX:-c++}
native=$SKELETON/tooling/native
sdk=$PS5_PAYLOAD_SDK
title=PPSA91899
o=build/ps5
app=build/$title
payload=../src/rdr2-ps5-port.elf
[ -f "$payload" ] || { echo "build the payload first: make -C src" >&2; exit 2; }
mkdir -p "$o/host"
all() { for job in "$@"; do wait "$job"; done; }

# the tools that turn an ELF file into a PS5 program, and the C library that goes with it
if [ ! -f "$o/libc.prx" ]; then
    jobs=
    for n in native_app_builder self_container elf_object sce_module_writer libc_builder; do
        "$HOST_CXX" -std=c++20 -O2 -c "$native/$n.cpp" -o "$o/host/$n.o" &
        jobs="$jobs $!"
    done
    all $jobs
    (cd "$o/host" && "$HOST_CXX" native_app_builder.o self_container.o elf_object.o sce_module_writer.o -lz -o native-tool &&
        "$HOST_CXX" libc_builder.o -o libc-builder)
    "$o/host/libc-builder" "$native/runtime/api-surface.txt" "$native/runtime/imports.txt" "$o/libc.raw.elf"
    "$o/host/native-tool" self --sign --in "$o/libc.raw.elf" --out "$o/libc.part"
    want=$(cut -d ' ' -f 1 "$SKELETON/runtime/libc.prx.sha256")
    [ "$(shasum -a 256 "$o/libc.part" | cut -d ' ' -f 1)" = "$want" ] || { echo "the C library came out different" >&2; exit 1; }
    mv "$o/libc.part" "$o/libc.prx"
fi

# the program
cc() { # source, object, more flags
    src=$1 obj=$2
    shift 2
    "$CLANG" -target x86_64-sie-ps5 -fvisibility-nodllstorageclass=default -isysroot "$sdk" \
        -isystem "$sdk/target/include/c++/v1" -isystem "$sdk/target/include" -isystem "$IMGUI" \
        -fno-stack-protector -fno-plt -femulated-tls -std=c++20 -O2 -ffunction-sections -fdata-sections \
        -fno-exceptions -fno-rtti -DNDEBUG -DIMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS -ffile-prefix-map="$IMGUI=imgui" -ffile-prefix-map="$SKELETON=skeleton" \
        "$@" -c "$src" -o "$o/$obj.o"
}
jobs=
for n in imgui imgui_draw imgui_tables imgui_widgets; do cc "$IMGUI/$n.cpp" $n -w & jobs="$jobs $!"; done
for n in app_crt; do cc "$native/$n.cpp" $n & jobs="$jobs $!"; done
cc ui.cpp ui -Wall -Wextra -Werror & jobs="$jobs $!"
cc console/cxx.cpp cxx -Wall -Wextra & jobs="$jobs $!"
cc console/heap.cpp heap -Wall -Wextra -Werror & jobs="$jobs $!"
cc console/main.cpp main -Wall -Wextra -Werror & jobs="$jobs $!"
all $jobs
objects=
for n in app_crt heap main cxx ui imgui imgui_draw imgui_tables imgui_widgets; do objects="$objects $o/$n.o"; done
lib=$sdk/target/lib
"$sdk/bin/prospero-lld" -T "$native/ps5-pie.ld" --eh-frame-hdr --version-script "$native/app-symbols.map" --gc-sections \
    -e _start -o "$o/pie.elf" $objects --as-needed "$lib/libkernel.so" "$lib/libSceLibcInternal.so" "$lib/libSceVideoOut.so" \
    "$lib/libScePad.so" "$lib/libSceUserService.so" "$lib/libSceSystemService.so" $EXTRA_LIBS
"$o/host/native-tool" link --in "$o/pie.elf" --out "$o/eboot.elf" --stub-dir "$lib" --module-sdk 0x02000009 \
    --companion-sdk 0x08050001 --file-name eboot.elf

# the folder
rm -rf "$app"
mkdir -p "$app/sce_sys" "$app/sce_module" "$app/assets"
"$o/host/native-tool" self --sign --in "$o/eboot.elf" --out "$app/eboot.bin" --magic 0x1D3D154F
cp "$o/libc.prx" "$app/sce_module/"
cp sce_sys/param.json "$app/sce_sys/"
cp fonts/* "$payload" "$app/assets/"
cp ../LICENSE "$app/assets/LICENSE.txt"
cp ../NOTICE.md "$app/assets/NOTICE.txt"
cp ../THIRD_PARTY_NOTICES.md "$app/assets/THIRD_PARTY_NOTICES.txt"
mkdir "$app/assets/game"
cp game/* "$app/assets/game/" # for the game's own tile, which the payload makes (src/tile.h)
make -s IMGUI="$IMGUI" CXX="$HOST_CXX" build/preview
build/preview label fonts "$app/assets/game/label"
build/preview icon fonts 512 "$o/icon.ppm"
build/preview splash fonts "$app/sce_sys/pic0.dds"
cp "$app/sce_sys/pic0.dds" "$app/sce_sys/pic1.dds"
python3 - "$o/icon.ppm" "$app/sce_sys/icon0.png" <<'P'
import struct, sys, zlib
px = open(sys.argv[1], "rb").read()[-512 * 512 * 3:]
rows = b"".join(b"\0" + px[i:i + 1536] for i in range(0, len(px), 1536))
def part(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
open(sys.argv[2], "wb").write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", 512, 512, 8, 2, 0, 0, 0)) +
                              part(b"IDAT", zlib.compress(rows, 9)) + part(b"IEND", b""))
P
python3 "$SKELETON/tools/package-app.py" "$app" "build/$title.zip"
