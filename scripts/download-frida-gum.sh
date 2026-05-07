#!/bin/bash
# Download frida-gum devkit for macOS ARM64

set -e

VERSION="17.9.4"
URL="https://github.com/frida/frida/releases/download/${VERSION}/frida-gum-devkit-${VERSION}-macos-arm64.tar.xz"
DEST="deps/frida-gum/devkit"

echo "Downloading frida-gum devkit ${VERSION} for macOS ARM64..."
mkdir -p ${DEST}

curl -L "${URL}" -o /tmp/frida-gum-devkit.tar.xz

echo "Extracting..."
tar -xf /tmp/frida-gum-devkit.tar.xz -C ${DEST}

echo "Done. Files extracted to ${DEST}/"
ls -la ${DEST}/
