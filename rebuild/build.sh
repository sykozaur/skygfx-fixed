#!/bin/bash
# Reproducible build of UNMODIFIED aap/skygfx 4.2b (v4.2b = 926616a) -> out/skygfx.asi
# Toolchain: real MSVC (VS2019 16.11, cl 19.29.30133) + Windows SDK 10.0.19041 under Wine
# (docker image lh-msvc-wine:vs16 built from docker/msvc via mstorsjo/msvc-wine),
# shaders: fxc 9.29.952.3111 (DirectX SDK June 2010, same compiler as the official release).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
# usage: ./build.sh            -> builds tag v4.2b (= master) into out/skygfx.asi
#        ./build.sh <commit>   -> builds that upstream commit into out/skygfx-<short>.asi
#        <commit> can be any commit-ish of $UPSTREAM_DIR (e.g. a branch of the skygfx-fixed fork);
#        OUT_NAME=<file> sets the output name under out/ (default as above)
V42B_COMMIT=926616a3f31deaf0d300b3752383314db28994f0       # tag v4.2b (master), 2020-06-06
UPSTREAM_COMMIT=${1:-$V42B_COMMIT}
IMAGE=lh-msvc-wine:vs16
DXSDK_URL=https://download.microsoft.com/download/A/E/7/AE743F1F-632B-4809-87A9-AA1BB3458E31/DXSDK_Jun10.exe

cd "$ROOT"
UPSTREAM_DIR=${UPSTREAM_DIR:-upstream}   # a clone of aap/skygfx (in the skygfx-fixed repo: UPSTREAM_DIR=..)

# 1. sources (third-party code stays in upstream/ and third_party/, never executed on the host)
[ -e "$UPSTREAM_DIR/.git" ] || git clone -q https://github.com/aap/skygfx.git "$UPSTREAM_DIR"
[ -d third_party/injector/.git ] || git clone -q https://github.com/thelink2012/injector.git third_party/injector
[ -d third_party/msvc-wine/.git ] || git clone -q https://github.com/mstorsjo/msvc-wine.git third_party/msvc-wine
UPSTREAM_COMMIT=$(git -C "$UPSTREAM_DIR" rev-parse "$UPSTREAM_COMMIT^{commit}")
INJECTOR_COMMIT=$(git -C "$UPSTREAM_DIR" ls-tree "$UPSTREAM_COMMIT" external/injector | awk '{print $3}')   # submodule pin
echo "upstream $UPSTREAM_COMMIT, injector $INJECTOR_COMMIT"

# 2. toolchain image (MSVC + WinSDK under Wine), built inside docker only
if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
	cp -r third_party/msvc-wine/{lowercase,fixinclude,install.sh,vsdownload.py,msvctricks.cpp,wrappers,msvcenv-native.sh,patches} docker/msvc/
	docker build -t "$IMAGE" docker/msvc
fi

# 3. DirectX SDK June 2010 fxc (x64 build + D3DCompiler_43), extracted inside docker
if [ ! -f third_party/dxsdk/fxc64/fxc.exe ]; then
	mkdir -p third_party/dxsdk
	[ -f third_party/dxsdk/DXSDK_Jun10.exe ] || curl -fsSL -o third_party/dxsdk/DXSDK_Jun10.exe "$DXSDK_URL"
	docker run --rm -v "$ROOT/third_party/dxsdk:/d" -w /d "$IMAGE" sh -c '
		7z x -y -oextract DXSDK_Jun10.exe DXSDK/Utilities/bin/x64/fxc.exe DXSDK/Redist/Jun2010_D3DCompiler_43_x64.cab >/dev/null &&
		mkdir -p fxc64 && cp extract/DXSDK/Utilities/bin/x64/fxc.exe fxc64/ &&
		cabextract -q -d fxc64 extract/DXSDK/Redist/Jun2010_D3DCompiler_43_x64.cab'
fi

# 4. fresh build tree = pristine upstream export + injector submodule + compat headers
rm -rf build && mkdir -p build/tree out
git -C "$UPSTREAM_DIR" archive "$UPSTREAM_COMMIT" | tar -x -C build/tree
git -C third_party/injector archive "$INJECTOR_COMMIT" | tar -x -C build/tree/external/injector
cp -r rwcompat build/rwcompat
cp scripts/build-inner.sh build/

# 5. compile shaders, resources, C++ and link inside the container
docker run --rm -v "$ROOT/build:/w" -v "$ROOT/third_party/dxsdk/fxc64:/fxc:ro" -w /w "$IMAGE" bash /w/build-inner.sh

if [ -n "${OUT_NAME:-}" ]; then OUT=out/$OUT_NAME
elif [ "$UPSTREAM_COMMIT" = "$V42B_COMMIT" ]; then OUT=out/skygfx.asi; else OUT=out/skygfx-${UPSTREAM_COMMIT:0:7}.asi; fi
cp build/out/skygfx.dll "$OUT"
sha256sum "$OUT"
ls -l "$OUT"
