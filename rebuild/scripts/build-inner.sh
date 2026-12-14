#!/bin/bash
# Runs INSIDE the lh-msvc-wine:vs16 container. /w = build dir (tree/ = pristine upstream export),
# /fxc = DirectX SDK June 2010 fxc.exe (x64) + D3DCompiler_43.dll.
# Reproduces premake5.lua "Release" (vs2015 generator): /Ox /Oi /Gy /GF /MT /EHsc /W3 /GS /fp:precise
# /Zc:threadSafeInit-, defines NDEBUG _WINDLL _MBCS; link /DLL /OPT:REF /OPT:ICF /SAFESEH /DYNAMICBASE /NXCOMPAT.
set -euo pipefail
export WINEDEBUG=-all
export PATH=/opt/msvc/bin/x86:$PATH
cd /w/tree
mkdir -p resources/cso ../obj ../out

echo "== shaders (fxc 9.29.952.3111, ps_2_0 / vs_2_0, same commands as premake prebuild)"
for f in shaders/ps/*.hlsl; do n=$(basename "$f" .hlsl)
	wine /fxc/fxc.exe /T ps_2_0 /nologo /E main /Fo "resources\\cso\\$n.cso" "shaders\\ps\\$n.hlsl" >/dev/null
done
for f in shaders/vs/*.hlsl; do n=$(basename "$f" .hlsl)
	wine /fxc/fxc.exe /T vs_2_0 /nologo /E main /Fo "resources\\cso\\$n.cso" "shaders\\vs\\$n.hlsl" >/dev/null
done
ls resources/cso | wc -l

echo "== resources (rc.exe)"
RCDEFS=(/D 'rsc_CompanyName="aap"' /D 'rsc_LegalCopyright=""' /D 'rsc_FileVersion="4.2.0.0"' /D 'rsc_ProductVersion="4.2.0.0"'
        /D 'rsc_InternalName="skygfx"' /D 'rsc_ProductName="skygfx"' /D 'rsc_OriginalFilename="skygfx.dll"'
        /D 'rsc_FileDescription="https://github.com/aap"' /D 'rsc_UpdateUrl="https://github.com/aap/skygfx"' /D NDEBUG)
for r in Resource VersionInfo; do
	rc /nologo "${RCDEFS[@]}" /l 0x0409 /I resources /fo "..\\obj\\$r.res" "resources\\$r.rc"
done

echo "== compile (cl $(cl 2>&1 | head -1 | grep -o 'Version [0-9.]*'))"
CFLAGS=(/c /nologo /W3 /WX- /Ox /Oi /Gy /GF /Gm- /EHsc /MT /GS /fp:precise /Zc:wchar_t /Zc:forScope /Zc:inline
        /Zc:threadSafeInit- /Gd /TP /analyze- /Brepro /D NDEBUG /D _WINDLL /D _MBCS
        /I "external\\injector\\include" /I external /I resources /I shaders /I src /I "..\\rwcompat")
for f in src/*.cpp; do n=$(basename "$f" .cpp)
	cl "${CFLAGS[@]}" "/Fo..\\obj\\$n.obj" "src\\$n.cpp" | grep -v "^$n.cpp$" || true
	[ -f "../obj/$n.obj" ] || { echo "COMPILE FAILED: $n"; FAILED="${FAILED:-} $n"; }
done
[ -z "${FAILED:-}" ] || { echo "failed units:$FAILED"; exit 1; }

echo "== link"
cd /w/obj
link /nologo /Brepro /DLL /OUT:..\\out\\skygfx.dll /MACHINE:X86 /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF /SAFESEH /DYNAMICBASE /NXCOMPAT \
	/MANIFEST:EMBED "/MANIFESTUAC:level='asInvoker' uiAccess='false'" /TLBID:1 \
	*.obj Resource.res VersionInfo.res \
	kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib
ls -l /w/out
