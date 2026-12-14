# Rebuilding SkyGfx 4.2b from unmodified source

Goal: a Windows build of **unmodified** aap/skygfx at tag `v4.2b` (= master,
`926616a3f31deaf0d300b3752383314db28994f0`, 2020-06-06) that behaves like the official release, as the
baseline for later bug fixes.

## Result

| | official v4.2b (`SkyGfx_SA_4.2b.zip`) | this build (`out/skygfx.asi`) |
|---|---|---|
| sha256 | `c9fe5abc33b5e4548756ea4014b1323245bc7cdf1e018390154679681c342daa` | `bc78e271175e45a504f42a328f967963430c6fcad3a984630ce352c975658eba` |
| size | 303 616 | 294 400 |
| compiler | VS2015 Update 2 (link 14.0, Rich build 23918) | VS2019 16.11 (cl 19.29.30159, link 14.29) |
| exports | `GetConfig` | `GetConfig` |
| imported DLLs | KERNEL32, USER32, ADVAPI32 | KERNEL32, USER32 |
| USER32 imports | GetAsyncKeyState, MessageBoxA | same |
| resources | 28 RCDATA shaders, VERSIONINFO, manifest | same ids; 27/28 shaders + VERSIONINFO + manifest byte-identical |

The build is deterministic (`/Brepro`): rebuilding gives the same sha256.
`./build.sh 988fc5f` additionally builds the previous commit (2020-03-26) as `out/skygfx-988fc5f.asi`
(sha256 `9499e05643502dc8cf053007a33b8e8d361adde70ef606bd0e12da54c15ef213`), see "official binary ≠ tag" below.

## Toolchain and why

* **Real MSVC under Wine** (mstorsjo/msvc-wine, `docker/msvc/Dockerfile`, image `lh-msvc-wine:vs16`):
  VS2019 16.11 build tools (MSVC 14.29.30133) + Windows SDK 10.0.19041, licence accepted by
  `vsdownload.py --accept-license`, everything inside docker. Chosen over MinGW/clang because skygfx is
  full of MSVC-only constructs (`__declspec(naked)` wrappers, `_asm` blocks that grab caller registers,
  `/Zc:threadSafeInit-`), and MSVC compiles them verbatim: **zero source rewrites**. VS2015 itself is not
  downloadable through the VS installer manifests; VS2019 (v142) is the closest available.
* **Shaders: fxc 9.29.952.3111** from the DirectX SDK June 2010 (downloaded from download.microsoft.com,
  x64 `fxc.exe` + `D3DCompiler_43.dll` extracted inside docker) — the very compiler named in the official
  binary's shader blobs. Same commands as premake's prebuild (`/T ps_2_0|vs_2_0 /E main`).
* **Resources:** `rc.exe` from the Windows SDK with premake's `rsc_*` defines.
* Compiler/linker flags reproduce premake5's vs2015 "Release": `/Ox /Oi /Gy /GF /MT /EHsc /W3 /GS
  /fp:precise /Zc:threadSafeInit- /D NDEBUG _WINDLL _MBCS`, `link /DLL /OPT:REF /OPT:ICF /SAFESEH
  /DYNAMICBASE /NXCOMPAT /MANIFESTUAC:asInvoker` + msbuild default libs (see `scripts/build-inner.sh`).

## RenderWare SDK replacement

`rwcompat/` is a clean-room header written for this build (no Criterion SDK file used; plugin-sdk's
`rw/*.h` turned out to be the original Criterion headers, so they were not used either).
Per-symbol provenance: `rwcompat/README.md`. In short: librw (MIT) for the D3D9 instance structures and
Im2D vertex, GTA SA 1.0 US runtime layouts for RW objects (static_asserted), signatures copied from
skygfx's own WRAPPER definitions.

## Source deviations

None — the upstream tree is exported with `git archive` and compiled as is. Build-level shims only:
`rwcompat/` stands in for `%RWSDK36%`; it also includes `<math.h>` (skygfx expects M_PI via the RW
headers) and `<string>/<utility>` (VS2015 STL transitive includes that VS2019 dropped).

## Verification done (no Windows/GTA here — in-game test is the owner's)

* 27 of 28 shader blobs byte-identical with the official DLL. The odd one, `envCarVS` (RCDATA 132):
  the official blob has one extra output (`oT3` = normalized reflection vector) that is **not in the git
  source** and is not read by `envCarPS` (whose blob is identical) → no visible difference expected.
* RW struct layouts: histogram of every `[reg+disp]` operand in both binaries matches (no displacement
  present only in the official one); pipeline-ID compares (`0x53F2009C`…) identical; render-state
  numbers of all `RwRenderStateSet/Get` call sites identical; `RwRGBARealFromRwRGBA` multiplies by 1/255
  in both; the inline-asm register grabs (`CSprite…Rotate_Aspect` hook) and the texdb naked hook + helper
  compile to the same instructions. Tools: `tools/*.py` (run in `docker/analyze`).

## Official binary ≠ tag v4.2b

The official `skygfx.asi` is dated 2020-04-30, older than the v4.2b commit (2020-06-06). Compared
instruction by instruction with the official **4.2a** binary (`SkyGfx_SA_4.2a.zip`, built from 988fc5f),
the only code difference is the NULL UV-matrix check in the three building pipe callbacks, i.e. the
buildingPipe.cpp half of 926616a (= upstream PR #20); all 28 shader blobs, the inis and the other files of
the two zips are identical (so the extra `oT3` in envCarVS was already in 4.2a). The `0x49F01F`
"prt_blood" water-drop hook that 926616a removed is still there. Hence `out/skygfx.asi` (v4.2b) differs
from the official only in (1) no screen blood/water drops from the 0x49F01F particle (wood hits).
`out/skygfx-988fc5f.asi` is the closest match to the official 4.2a binary for A/B tests.

## Build

```
./build.sh            # v4.2b -> out/skygfx.asi
./build.sh 988fc5f    # any upstream commit -> out/skygfx-<short>.asi
# a branch/commit of the skygfx-fixed fork, named output:
UPSTREAM_DIR=/path/to/skygfx-fixed OUT_NAME=skygfx-fixes.asi ./build.sh origin/fixes
# inside the skygfx-fixed repo checkout: cd rebuild && UPSTREAM_DIR=.. ./build.sh
```
Needs docker + git + curl. First run builds the MSVC image (~2 GB download) and fetches the DirectX SDK
(572 MB). Third-party code is only executed inside containers.
