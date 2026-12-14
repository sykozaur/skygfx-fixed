# rwcompat — clean-room RenderWare 3.6 (D3D9) headers for skygfx

skygfx's premake file adds `%RWSDK36%` (the proprietary RenderWare 3.6 SDK include dir) to the
include path. This directory replaces it. **No Criterion/RenderWare SDK file was used or copied**
(DK22Pac/plugin-sdk was looked at and deliberately *not* used: its `game_sa/rw/*.h` are the original
Criterion SDK headers, "Copyright (c) 1999 Criterion Software Ltd", not a reimplementation).

| file | purpose |
|---|---|
| `rwcore.h`, `rwplcore.h`, `rpworld.h`, `rpmatfx.h` | 3-line forwarders, so `#include <rwcore.h>` etc. in `src/skygfx.h` resolve |
| `skygfx_rw_compat.h` | the actual header (only what skygfx uses) |
| `vs2015_transitive_includes.h` | `<string>`, `<utility>`: VS2015's STL pulled them in via `<vector>`/`<map>`; texdb.cpp and ModuleList.hpp rely on it |

skygfx never links against RenderWare: every RW function it calls is a `__declspec(naked)` jump into
gta_sa.exe 1.0 US (src/gta.cpp, main.cpp, neoWaterdrops.cpp, texdb.cpp). So the header only has to get
three things right: **struct layouts of RW objects inside the game, enum values, and macro semantics.**

## Where each part comes from

| symbols | source of the knowledge |
|---|---|
| `RwInt32/RwUInt32/RwInt16/RwUInt16/RwInt8/RwUInt8/RwChar/RwReal/RwBool/RwImVertexIndex` | standard 32-bit Win32 RW type sizes (RwBool = 32-bit int) |
| `RwV2d RwV3d RwV4d RwRect RwSphere RwBBox RwPlane RwTexCoords RwRGBA RwRGBAReal RwSurfaceProperties` | plain value types; member order as in aap/librw `src/rwbase.h`, `src/rwobjects.h` (MIT) |
| `RwMatrix` (right/flags/up/pad/at/pad/pos/pad, 0x40, no extra alignment), `rwMATRIXTYPE*`, `rwMATRIXINTERNALIDENTITY` | librw `RawMatrix` row layout + GTA SA `CMatrix` = 0x48 |
| `RxD3D9VertexStream`, `RxD3D9ResEntryHeader` (0x40), `RxD3D9InstanceData` (0x24) | librw `src/d3d/rwd3d9.h` `VertexStream`/`InstanceDataHeader`/`InstanceData` (MIT; written by skygfx's author to mirror the RW D3D9 driver) |
| `RwD3D9Vertex` = `RwIm2DVertex` (x,y,z,rhw,ARGB,u,v = 28 bytes) and `RwIm2DVertexSet*` | librw `src/d3d/rwd3d.h` `Im2DVertex`; D3D `XYZRHW|DIFFUSE|TEX1` layout |
| `RwObject RwObjectHasFrame RwLLLink RwLinkList RwFrame RwRaster RwTexture RwCamera RwResEntry RxPipeline RpMaterial RpMaterialList RpTriangle RpMorphTarget RpMeshHeader RpMesh RpGeometry RpInterpolator RpAtomic RpClump RpLight` | GTA SA 1.0 US runtime layout (offsets used by the game's own code, as documented publicly by the GTA modding community), guarded by `static_assert`s, verified against the official skygfx 4.2b binary (see BUILD.md "verification") |
| `RwGlobals` head + `RwDevice` (`renderFrame` +0x08, `dOpenDevice` +0x10, `zBufferNear` +0x18, `fpRenderStateSet` +0x20, `fpRenderStateGet` +0x24, `fpIm2DRenderIndexedPrimitive` +0x34), `RWSRCGLOBAL`, `RwRenderStateSet/Get`, `RwIm2DRenderIndexedPrimitive`, `RwIm2DGetNearScreenZ` | GTA SA engine-instance layout (0xC97B24); verified against the official binary |
| enums `RwRenderState RwBlendFunction RwCullMode RwAlphaTestFunction RwFogType RwPrimitiveType RwTextureFilterMode RwTextureAddressMode RwRasterType/Format RwCameraClearMode RwOpCombineType RwStreamType RwStreamAccessType RpGeometryFlag RxGeometryFlag RpGeometryLockMode RpLightType RpLightFlag RpMatFXMaterialFlags rwID_TEXDICTIONARY` | public RW 3.x API numeric values (blend/compare values equal the D3D ones); render-state numbers verified against the official binary's `RwRenderStateSet/Get` call sites |
| accessor macros (`RpAtomicGetFrame`, `RwCameraGetRaster`, `RwFrameGetMatrix`, `RwMatrixSetIdentity`, `RwV3dSub/Scale/DotProduct`, `RwRGBARealFromRwRGBA` (×1/255), `RwTextureSetFilterMode`, `RpAtomicGet/SetPipeline`, `RpLightGet*`, `RWPLUGINOFFSET` …) | written from their documented semantics (field access / trivial arithmetic) |
| `RwD3D9SetVertexShaderConstant` & co. → `_rwD3D9*` forwarders | skygfx wraps only the `_rwD3D9*` driver entry points (gta.cpp), so the public names must forward to them |
| all function prototypes | copied from skygfx's own `WRAPPER` definitions so declarations and definitions match exactly (declared `extern "C"` like the RW SDK does) |
| `#include <math.h>` | skygfx.h defines `_USE_MATH_DEFINES` and then needs `M_PI`/`fabs` without including math.h itself, so the RW headers must have provided it |

Layouts deliberately left incomplete (never allocated/copied by skygfx, only used through pointers):
`RwGlobals` (head only), `RxNodeDefinition` (`name` only), opaque `RwTexDictionary RwStream RxPipelineNode RpWorld`.
