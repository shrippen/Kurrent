#!/usr/bin/env bash
# Build a relocatable plugin+plasmoid+terminal-client tree (bin/ + lib/ + share/) for ~/.local.
# Output: dist/kurrent-<version>-linux-<arch>.tar.gz
#         dist/kurrent-linux-<arch>.tar.gz  (stable name for releases/latest/download)
set -euo pipefail

ROOT="$(cd "${KURRENT_SRC:-$(dirname "${BASH_SOURCE[0]}")/..}" && pwd)"
META="${ROOT}/plasmoid/io.github.shrippen.Kurrent/metadata.json"
ARCH="$(uname -m)"
VERSION="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["KPlugin"]["Version"])' "${META}")"

STAGE="$(mktemp -d)"
trap 'rm -rf "${STAGE}"' EXIT
BUILD="${STAGE}/build"
DEST="${STAGE}/dest"

cmake -S "${ROOT}" -B "${BUILD}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="${DEST}" \
    -DCMAKE_SKIP_INSTALL_RPATH=ON \
    -DKDE_INSTALL_USE_QT_SYS_PATHS=OFF \
    -DKURRENT_DEV_BUILD=OFF \
    -DKURRENT_UPDATE_CHECK=ON \
    -DBUILD_TESTING=OFF

cmake --build "${BUILD}" --parallel "$(nproc)"
cmake --install "${BUILD}"

if command -v strip >/dev/null 2>&1; then
    find "${DEST}" -type f -name 'libkurrentplugin.so' -exec strip --strip-unneeded {} +
    if [[ -d "${DEST}/bin" ]]; then
        find "${DEST}/bin" -type f -name 'kurrent-tui' -exec strip --strip-unneeded {} +
    fi
fi

SO="$(find "${DEST}" -name 'libkurrentplugin.so' -print -quit)"
if [[ -z "${SO}" ]]; then
    echo "libkurrentplugin.so missing after install" >&2
    exit 1
fi
if [[ ! -x "${DEST}/bin/kurrent-tui" ]]; then
    echo "bin/kurrent-tui missing after install" >&2
    exit 1
fi

mkdir -p "${ROOT}/dist"
VERSIONED="${ROOT}/dist/kurrent-${VERSION}-linux-${ARCH}.tar.gz"
STABLE="${ROOT}/dist/kurrent-linux-${ARCH}.tar.gz"
rm -f "${VERSIONED}" "${STABLE}"

# Tarball root is bin/, lib/ and share/ so extracting into ~/.local overlays the prefix.
tar -C "${DEST}" -czf "${VERSIONED}" bin lib share
cp -a "${VERSIONED}" "${STABLE}"

echo "${VERSIONED}"
echo "${STABLE}"
