#!/bin/sh
# Fetches what the port is built with, at the versions it was tested with, into launcher/build.
set -e
cd "$(dirname "$0")/../launcher"
get() { # folder, GitHub repository, commit
    [ -d "build/$1" ] && return
    rm -rf "build/$1.part"
    mkdir -p "build/$1.part"
    curl -fsSL "https://codeload.github.com/$2/tar.gz/$3" | tar -xz --strip-components 1 -C "build/$1.part"
    mv "build/$1.part" "build/$1"
}
# SQLite 3.46.1, for the payload (src/shelf.h)
if [ ! -d build/sqlite ]; then
    rm -rf build/sqlite.part
    mkdir -p build/sqlite.part
    curl -fsSL -o build/sqlite.part/a.zip https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
    python3 - build/sqlite.part <<'EOF'
import hashlib, io, os, sys, zipfile
folder = sys.argv[1]
data = open(os.path.join(folder, "a.zip"), "rb").read()
if hashlib.sha256(data).hexdigest() != "77823cb110929c2bcb0f5d48e4833b5c59a8a6e40cdea3936b99e199dbbe5784":
    sys.exit("get_deps.sh: this isn't the SQLite it should be")
files = zipfile.ZipFile(io.BytesIO(data))
for name in ("sqlite3.c", "sqlite3.h"):
    with open(os.path.join(folder, name), "wb") as out:
        out.write(files.read("sqlite-amalgamation-3460100/" + name))
EOF
    rm build/sqlite.part/a.zip
    mv build/sqlite.part build/sqlite
fi
[ "$1" = sqlite ] && exit
get imgui ocornut/imgui 6d910d5487d11ca567b61c7824b0c78c569d62f0
get skeleton BlackBearRevived/ps5-native-app-boilerplate 1b8dc0181f8cbfefdea43985cdc84967f5500ee1
