#!/bin/sh
# Fetches what the launcher is built with, at the versions it was tested with, into launcher/build.
set -e
cd "$(dirname "$0")/../launcher"
get() { # folder, GitHub repository, commit
    [ -d "build/$1" ] && return
    rm -rf "build/$1.part"
    mkdir -p "build/$1.part"
    curl -fsSL "https://codeload.github.com/$2/tar.gz/$3" | tar -xz --strip-components 1 -C "build/$1.part"
    mv "build/$1.part" "build/$1"
}
get imgui ocornut/imgui 6d910d5487d11ca567b61c7824b0c78c569d62f0
get skeleton BlackBearRevived/ps5-native-app-boilerplate 1b8dc0181f8cbfefdea43985cdc84967f5500ee1
