/*
 * skygfx_rw_compat.h -- clean-room RenderWare 3.6 (D3D9) compatibility header for building
 * aap/skygfx 4.2b WITHOUT the proprietary RenderWare SDK.
 *
 * Written for skygfx-fixed. It is NOT derived from the Criterion SDK headers (rwcore.h /
 * rwplcore.h / rpworld.h / rpmatfx.h) and none of their text is copied here.
 *
 * It provides only the subset of types, enum values, macros and function declarations that
 * the skygfx sources use. skygfx itself never links against RenderWare: every RW function it
 * calls is a __declspec(naked) jump into gta_sa.exe 1.0 US (see src/gta.cpp etc.), so this
 * header only has to describe the in-memory layout of the RW objects inside the game and the
 * numeric values of RW enums.
 *
 * Sources of the layout/value knowledge (see rwcompat/README for the per-symbol table):
 *  - aap/librw (MIT): src/rwobjects.h, src/d3d/rwd3d9.h (D3D9 instance header/instance data/
 *    vertex stream layout, Im2D vertex), src/rwbase.h (matrix layout).
 *  - publicly documented GTA SA 1.0 US runtime layout (struct sizes/offsets that the game code
 *    itself uses), cross-checked against the official skygfx 4.2b binary (operand offsets and
 *    immediates), see BUILD.md "verification".
 *  - the skygfx sources themselves (function signatures are copied from skygfx's own WRAPPER
 *    definitions so declarations and definitions match).
 *
 * Every struct whose offsets matter has static_asserts below.
 */
#pragma once
#ifndef SKYGFX_RW_COMPAT_H
#define SKYGFX_RW_COMPAT_H

#include <stddef.h>
#include <math.h>   /* skygfx relies on M_PI/fabs arriving via the RW headers (skygfx.h sets _USE_MATH_DEFINES first) */

/* ---------------------------------------------------------------- basic types */
typedef int             RwInt32;
typedef unsigned int    RwUInt32;
typedef short           RwInt16;
typedef unsigned short  RwUInt16;
typedef signed char     RwInt8;
typedef unsigned char   RwUInt8;
typedef char            RwChar;
typedef float           RwReal;
typedef RwInt32         RwBool;
typedef RwUInt16        RwImVertexIndex;
typedef RwUInt16        RxVertexIndex;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MACRO_START do
#define MACRO_STOP  while(0)

/* plugin data lives at a byte offset inside an RW object */
#define RWPLUGINOFFSET(_type, _base, _offset) \
	((_type *)((RwUInt8 *)(_base) + (_offset)))

/* ---------------------------------------------------------------- math */
typedef struct RwV2d { RwReal x, y; } RwV2d;
typedef struct RwV3d { RwReal x, y, z; } RwV3d;
typedef struct RwV4d { RwReal x, y, z, w; } RwV4d;
typedef struct RwRect { RwInt32 x, y, w, h; } RwRect;
typedef struct RwSphere { RwV3d center; RwReal radius; } RwSphere;
typedef struct RwBBox { RwV3d sup; RwV3d inf; } RwBBox;
typedef struct RwPlane { RwV3d normal; RwReal distance; } RwPlane;
typedef struct RwTexCoords { RwReal u, v; } RwTexCoords;

/* 4x4 with the 4th column used for flags/padding; 0x40 bytes, no extra alignment
 * (GTA's CMatrix = RwMatrix + 8 bytes = 0x48). */
typedef struct RwMatrix
{
	RwV3d    right;
	RwUInt32 flags;
	RwV3d    up;
	RwUInt32 pad1;
	RwV3d    at;
	RwUInt32 pad2;
	RwV3d    pos;
	RwUInt32 pad3;
} RwMatrix;

typedef struct RwMatrixTolerance
{
	RwReal Normal;
	RwReal Orthogonal;
	RwReal Identity;
} RwMatrixTolerance;

enum RwMatrixType
{
	rwMATRIXTYPENORMAL      = 0x00000001,
	rwMATRIXTYPEORTHOGONAL  = 0x00000002,
	rwMATRIXTYPEORTHONORMAL = 0x00000003,
	rwMATRIXTYPEMASK        = 0x00000003,
};
#define rwMATRIXINTERNALIDENTITY 0x00020000

#define rwMatrixGetFlags(m)        ((m)->flags)
#define rwMatrixSetFlags(m, f)     ((m)->flags = (f))
#define RwMatrixGetRight(m)        (&(m)->right)
#define RwMatrixGetUp(m)           (&(m)->up)
#define RwMatrixGetAt(m)           (&(m)->at)
#define RwMatrixGetPos(m)          (&(m)->pos)
#define RwMatrixSetIdentity(m)                                              \
MACRO_START {                                                               \
	(m)->right.x = (m)->up.y = (m)->at.z = (RwReal)(1.0);                   \
	(m)->right.y = (m)->right.z = (m)->up.x = (RwReal)(0.0);                \
	(m)->up.z = (m)->at.x = (m)->at.y = (RwReal)(0.0);                      \
	(m)->pos.x = (m)->pos.y = (m)->pos.z = (RwReal)(0.0);                   \
	rwMatrixSetFlags((m), rwMatrixGetFlags(m) |                             \
		(rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL));              \
} MACRO_STOP

#define RwV3dSub(o, a, b)                                                   \
MACRO_START {                                                               \
	(o)->x = (a)->x - (b)->x;                                               \
	(o)->y = (a)->y - (b)->y;                                               \
	(o)->z = (a)->z - (b)->z;                                               \
} MACRO_STOP
#define RwV3dAdd(o, a, b)                                                   \
MACRO_START {                                                               \
	(o)->x = (a)->x + (b)->x;                                               \
	(o)->y = (a)->y + (b)->y;                                               \
	(o)->z = (a)->z + (b)->z;                                               \
} MACRO_STOP
#define RwV3dScale(o, a, s)                                                 \
MACRO_START {                                                               \
	(o)->x = (a)->x * (s);                                                  \
	(o)->y = (a)->y * (s);                                                  \
	(o)->z = (a)->z * (s);                                                  \
} MACRO_STOP
#define RwV3dDotProduct(a, b) \
	((((a)->x) * ((b)->x)) + (((a)->y) * ((b)->y)) + (((a)->z) * ((b)->z)))

typedef enum RwOpCombineType
{
	rwCOMBINEREPLACE    = 0,
	rwCOMBINEPRECONCAT  = 1,
	rwCOMBINEPOSTCONCAT = 2,
} RwOpCombineType;

/* ---------------------------------------------------------------- colours */
typedef struct RwRGBA { RwUInt8 red, green, blue, alpha; } RwRGBA;
typedef struct RwRGBAReal { RwReal red, green, blue, alpha; } RwRGBAReal;

#define RwRGBARealFromRwRGBA(o, i)                                          \
MACRO_START {                                                               \
	(o)->red   = ((RwReal)((i)->red))   * ((RwReal)(1.0/255.0));            \
	(o)->green = ((RwReal)((i)->green)) * ((RwReal)(1.0/255.0));            \
	(o)->blue  = ((RwReal)((i)->blue))  * ((RwReal)(1.0/255.0));            \
	(o)->alpha = ((RwReal)((i)->alpha)) * ((RwReal)(1.0/255.0));            \
} MACRO_STOP

typedef struct RwSurfaceProperties
{
	RwReal ambient;
	RwReal specular;
	RwReal diffuse;
} RwSurfaceProperties;

/* ---------------------------------------------------------------- linked lists / objects */
typedef struct RwLLLink { struct RwLLLink *next, *prev; } RwLLLink;
typedef struct RwLinkList { RwLLLink link; } RwLinkList;

typedef struct RwObject
{
	RwUInt8 type;
	RwUInt8 subType;
	RwUInt8 flags;
	RwUInt8 privateFlags;
	void   *parent;
} RwObject;

#define rwObjectGetParent(o)       (((const RwObject *)(o))->parent)
#define RwObjectGetType(o)         (((const RwObject *)(o))->type)
#define RwObjectGetSubType(o)      (((const RwObject *)(o))->subType)
#define RwObjectGetFlags(o)        (((const RwObject *)(o))->flags)

struct RwObjectHasFrame;
typedef struct RwObjectHasFrame *(*RwObjectHasFrameSyncFunction)(struct RwObjectHasFrame *object);
typedef struct RwObjectHasFrame
{
	RwObject                     object;
	RwLLLink                     lFrame;
	RwObjectHasFrameSyncFunction sync;
} RwObjectHasFrame;

/* ---------------------------------------------------------------- forward decls */
typedef struct RwFrame RwFrame;
typedef struct RwRaster RwRaster;
typedef struct RwTexture RwTexture;
typedef struct RwTexDictionary RwTexDictionary;   /* opaque */
typedef struct RwCamera RwCamera;
typedef struct RwStream RwStream;                 /* opaque */
typedef struct RwResEntry RwResEntry;
typedef struct RxPipeline RxPipeline;
typedef RxPipeline RxLockedPipe;
typedef struct RxPipelineNode RxPipelineNode;     /* opaque */
typedef struct RxNodeDefinition RxNodeDefinition;
typedef struct RpMaterial RpMaterial;
typedef struct RpGeometry RpGeometry;
typedef struct RpMorphTarget RpMorphTarget;
typedef struct RpAtomic RpAtomic;
typedef struct RpClump RpClump;
typedef struct RpLight RpLight;
typedef struct RpWorld RpWorld;                   /* opaque */

/* ---------------------------------------------------------------- frame */
struct RwFrame
{
	RwObject   object;
	RwLLLink   inDirtyListLink;
	RwMatrix   modelling;
	RwMatrix   ltm;
	RwLinkList objectList;
	RwFrame   *child;
	RwFrame   *next;
	RwFrame   *root;
};
#define RwFrameGetMatrix(f)        (&(f)->modelling)
#define RwFrameGetParent(f)        ((RwFrame *)rwObjectGetParent(f))

/* ---------------------------------------------------------------- raster / texture */
struct RwRaster
{
	RwRaster *parent;
	RwUInt8  *cpPixels;
	RwUInt8  *palette;
	RwInt32   width, height, depth;
	RwInt32   stride;
	RwInt16   nOffsetX, nOffsetY;
	RwUInt8   cType;
	RwUInt8   cFlags;
	RwUInt8   privateFlags;
	RwUInt8   cFormat;
	RwUInt8  *originalPixels;
	RwInt32   originalWidth;
	RwInt32   originalHeight;
	RwInt32   originalStride;
};
#define RwRasterGetWidth(r)        ((r)->width)
#define RwRasterGetHeight(r)       ((r)->height)
#define RwRasterGetDepth(r)        ((r)->depth)

enum RwRasterType
{
	rwRASTERTYPENORMAL        = 0x00,
	rwRASTERTYPEZBUFFER       = 0x01,
	rwRASTERTYPECAMERA        = 0x02,
	rwRASTERTYPETEXTURE       = 0x04,
	rwRASTERTYPECAMERATEXTURE = 0x05,
	rwRASTERTYPEMASK          = 0x07,
	rwRASTERDONTALLOCATE      = 0x80,
};
enum RwRasterFormat
{
	rwRASTERFORMATDEFAULT    = 0x0000,
	rwRASTERFORMAT1555       = 0x0100,
	rwRASTERFORMAT565        = 0x0200,
	rwRASTERFORMAT4444       = 0x0300,
	rwRASTERFORMATLUM8       = 0x0400,
	rwRASTERFORMAT8888       = 0x0500,
	rwRASTERFORMAT888        = 0x0600,
	rwRASTERFORMAT16         = 0x0700,
	rwRASTERFORMAT24         = 0x0800,
	rwRASTERFORMAT32         = 0x0900,
	rwRASTERFORMAT555        = 0x0a00,
	rwRASTERFORMATAUTOMIPMAP = 0x1000,
	rwRASTERFORMATPAL8       = 0x2000,
	rwRASTERFORMATPAL4       = 0x4000,
	rwRASTERFORMATMIPMAP     = 0x8000,
};

typedef enum RwTextureFilterMode
{
	rwFILTERNAFILTERMODE     = 0,
	rwFILTERNEAREST          = 1,
	rwFILTERLINEAR           = 2,
	rwFILTERMIPNEAREST       = 3,
	rwFILTERMIPLINEAR        = 4,
	rwFILTERLINEARMIPNEAREST = 5,
	rwFILTERLINEARMIPLINEAR  = 6,
} RwTextureFilterMode;

typedef enum RwTextureAddressMode
{
	rwTEXTUREADDRESSNATEXTUREADDRESS = 0,
	rwTEXTUREADDRESSWRAP             = 1,
	rwTEXTUREADDRESSMIRROR           = 2,
	rwTEXTUREADDRESSCLAMP            = 3,
	rwTEXTUREADDRESSBORDER           = 4,
} RwTextureAddressMode;

struct RwTexture
{
	RwRaster        *raster;
	RwTexDictionary *dict;
	RwLLLink         lInDictionary;
	RwChar           name[32];
	RwChar           mask[32];
	RwUInt32         filterAddressing;  /* bits 0-7 filter, 8-11 U address, 12-15 V address */
	RwInt32          refCount;
};
#define rwTEXTUREFILTERMODEMASK 0x000000FF
#define RwTextureGetRaster(t)      ((t)->raster)
#define RwTextureSetFilterMode(t, f)                                         \
	((t)->filterAddressing = ((t)->filterAddressing & ~rwTEXTUREFILTERMODEMASK) | \
		(((RwUInt32)(f)) & rwTEXTUREFILTERMODEMASK))

/* ---------------------------------------------------------------- camera */
typedef struct RwFrustumPlane
{
	RwPlane plane;
	RwUInt8 closestX, closestY, closestZ, pad;
} RwFrustumPlane;

typedef RwCamera *(*RwCameraBeginUpdateFunc)(RwCamera *camera);
typedef RwCamera *(*RwCameraEndUpdateFunc)(RwCamera *camera);

struct RwCamera
{
	RwObjectHasFrame        object;
	RwInt32                 projectionType;
	RwCameraBeginUpdateFunc beginUpdate;
	RwCameraEndUpdateFunc   endUpdate;
	RwMatrix                viewMatrix;
	RwRaster               *frameBuffer;
	RwRaster               *zBuffer;
	RwV2d                   viewWindow;
	RwV2d                   recipViewWindow;
	RwV2d                   viewOffset;
	RwReal                  nearPlane;
	RwReal                  farPlane;
	RwReal                  fogPlane;
	RwReal                  zScale, zShift;
	RwFrustumPlane          frustumPlanes[6];
	RwBBox                  frustumBoundBox;
	RwV3d                   frustumCorners[8];
};
#define RwCameraGetFrame(c)          ((RwFrame *)rwObjectGetParent(c))
#define RwCameraGetRaster(c)         ((c)->frameBuffer)
#define RwCameraSetRaster(c, r)      (((c)->frameBuffer = (r)), (c))
#define RwCameraGetZRaster(c)        ((c)->zBuffer)
#define RwCameraSetZRaster(c, r)     (((c)->zBuffer = (r)), (c))
#define RwCameraGetNearClipPlane(c)  ((c)->nearPlane)
#define RwCameraGetFarClipPlane(c)   ((c)->farPlane)
#define RwCameraGetFogDistance(c)    ((c)->fogPlane)
#define RwCameraSetFogDistance(c, d) (((c)->fogPlane = (d)), (c))
#define RwCameraSetFrame(c, f)       (_rwObjectHasFrameSetFrame((c), (f)), (c))

enum RwCameraClearMode
{
	rwCAMERACLEARIMAGE   = 0x1,
	rwCAMERACLEARZ       = 0x2,
	rwCAMERACLEARSTENCIL = 0x4,
};

/* ---------------------------------------------------------------- render states / Im2D */
typedef enum RwRenderState
{
	rwRENDERSTATENARENDERSTATE        = 0,
	rwRENDERSTATETEXTURERASTER        = 1,
	rwRENDERSTATETEXTUREADDRESS       = 2,
	rwRENDERSTATETEXTUREADDRESSU      = 3,
	rwRENDERSTATETEXTUREADDRESSV      = 4,
	rwRENDERSTATETEXTUREPERSPECTIVE   = 5,
	rwRENDERSTATEZTESTENABLE          = 6,
	rwRENDERSTATESHADEMODE            = 7,
	rwRENDERSTATEZWRITEENABLE         = 8,
	rwRENDERSTATETEXTUREFILTER        = 9,
	rwRENDERSTATESRCBLEND             = 10,
	rwRENDERSTATEDESTBLEND            = 11,
	rwRENDERSTATEVERTEXALPHAENABLE    = 12,
	rwRENDERSTATEBORDERCOLOR          = 13,
	rwRENDERSTATEFOGENABLE            = 14,
	rwRENDERSTATEFOGCOLOR             = 15,
	rwRENDERSTATEFOGTYPE              = 16,
	rwRENDERSTATEFOGDENSITY           = 17,
	rwRENDERSTATECULLMODE             = 20,
	rwRENDERSTATESTENCILENABLE        = 21,
	rwRENDERSTATESTENCILFAIL          = 22,
	rwRENDERSTATESTENCILZFAIL         = 23,
	rwRENDERSTATESTENCILPASS          = 24,
	rwRENDERSTATESTENCILFUNCTION      = 25,
	rwRENDERSTATESTENCILFUNCTIONREF   = 26,
	rwRENDERSTATESTENCILFUNCTIONMASK  = 27,
	rwRENDERSTATESTENCILFUNCTIONWRITEMASK = 28,
	rwRENDERSTATEALPHATESTFUNCTION    = 29,
	rwRENDERSTATEALPHATESTFUNCTIONREF = 30,
} RwRenderState;

typedef enum RwBlendFunction
{
	rwBLENDNABLEND      = 0,
	rwBLENDZERO         = 1,
	rwBLENDONE          = 2,
	rwBLENDSRCCOLOR     = 3,
	rwBLENDINVSRCCOLOR  = 4,
	rwBLENDSRCALPHA     = 5,
	rwBLENDINVSRCALPHA  = 6,
	rwBLENDDESTALPHA    = 7,
	rwBLENDINVDESTALPHA = 8,
	rwBLENDDESTCOLOR    = 9,
	rwBLENDINVDESTCOLOR = 10,
	rwBLENDSRCALPHASAT  = 11,
} RwBlendFunction;

typedef enum RwCullMode
{
	rwCULLMODENACULLMODE = 0,
	rwCULLMODECULLNONE   = 1,
	rwCULLMODECULLBACK   = 2,
	rwCULLMODECULLFRONT  = 3,
} RwCullMode;

typedef enum RwAlphaTestFunction
{
	rwALPHATESTFUNCTIONNAALPHATESTFUNCTION = 0,
	rwALPHATESTFUNCTIONNEVER        = 1,
	rwALPHATESTFUNCTIONLESS         = 2,
	rwALPHATESTFUNCTIONEQUAL        = 3,
	rwALPHATESTFUNCTIONLESSEQUAL    = 4,
	rwALPHATESTFUNCTIONGREATER      = 5,
	rwALPHATESTFUNCTIONNOTEQUAL     = 6,
	rwALPHATESTFUNCTIONGREATEREQUAL = 7,
	rwALPHATESTFUNCTIONALWAYS       = 8,
} RwAlphaTestFunction;

typedef enum RwFogType
{
	rwFOGTYPENAFOGTYPE   = 0,
	rwFOGTYPELINEAR      = 1,
	rwFOGTYPEEXPONENTIAL = 2,
	rwFOGTYPEEXPONENTIAL2 = 3,
} RwFogType;

typedef enum RwPrimitiveType
{
	rwPRIMTYPENAPRIMTYPE = 0,
	rwPRIMTYPELINELIST   = 1,
	rwPRIMTYPEPOLYLINE   = 2,
	rwPRIMTYPETRILIST    = 3,
	rwPRIMTYPETRISTRIP   = 4,
	rwPRIMTYPETRIFAN     = 5,
	rwPRIMTYPEPOINTLIST  = 6,
} RwPrimitiveType;

/* D3D9 immediate-mode 2D vertex: pre-transformed (XYZRHW | DIFFUSE | TEX1), 28 bytes */
typedef struct RwD3D9Vertex
{
	RwReal   x, y, z;
	RwReal   rhw;
	RwUInt32 emissiveColor;
	RwReal   u, v;
} RwD3D9Vertex;
typedef RwD3D9Vertex RwIm2DVertex;

#define RwIm2DVertexSetScreenX(vert, v)        ((vert)->x = (v))
#define RwIm2DVertexSetScreenY(vert, v)        ((vert)->y = (v))
#define RwIm2DVertexSetScreenZ(vert, v)        ((vert)->z = (v))
#define RwIm2DVertexSetCameraZ(vert, v)        /* not stored by the D3D9 driver */
#define RwIm2DVertexSetRecipCameraZ(vert, v)   ((vert)->rhw = (v))
#define RwIm2DVertexSetU(vert, tu, recipz)     ((vert)->u = (tu))
#define RwIm2DVertexSetV(vert, tv, recipz)     ((vert)->v = (tv))
#define RwIm2DVertexGetU(vert)                 ((vert)->u)
#define RwIm2DVertexGetV(vert)                 ((vert)->v)
/* D3DCOLOR (A8R8G8B8) */
#define RwIm2DVertexSetIntRGBA(vert, r, g, b, a)                            \
	((vert)->emissiveColor = (RwUInt32)((((RwUInt32)(a)) << 24) |           \
	                                    (((RwUInt32)(r)) << 16) |           \
	                                    (((RwUInt32)(g)) << 8)  |           \
	                                    (((RwUInt32)(b)))))

/* ---------------------------------------------------------------- engine globals */
typedef RwBool (*RwSystemFunc)(RwInt32 nOption, void *pOut, void *pInOut, RwInt32 nIn);
typedef RwBool (*RwRenderStateSetFunction)(RwRenderState nState, void *pParam);
typedef RwBool (*RwRenderStateGetFunction)(RwRenderState nState, void *pParam);
typedef RwBool (*RwIm2DRenderLineFunction)(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);
typedef RwBool (*RwIm2DRenderTriangleFunction)(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
typedef RwBool (*RwIm2DRenderPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices);
typedef RwBool (*RwIm2DRenderIndexedPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices, RwImVertexIndex *indices, RwInt32 numIndices);

/* the device block embedded in the engine globals (only the part skygfx touches is named) */
typedef struct RwDevice
{
	RwReal                               gammaCorrection;
	RwSystemFunc                         fpSystem;
	RwReal                               zBufferNear;
	RwReal                               zBufferFar;
	RwRenderStateSetFunction             fpRenderStateSet;
	RwRenderStateGetFunction             fpRenderStateGet;
	RwIm2DRenderLineFunction             fpIm2DRenderLine;
	RwIm2DRenderTriangleFunction         fpIm2DRenderTriangle;
	RwIm2DRenderPrimitiveFunction        fpIm2DRenderPrimitive;
	RwIm2DRenderIndexedPrimitiveFunction fpIm2DRenderIndexedPrimitive;
	void                                *fpIm3DRenderLine;
	void                                *fpIm3DRenderTriangle;
	void                                *fpIm3DRenderPrimitive;
	void                                *fpIm3DRenderIndexedPrimitive;
} RwDevice;

/* head of the engine instance (RwEngineInstance, 0xC97B24 in gta_sa 1.0 US). Only the
 * leading members are described; skygfx never allocates or copies this. */
typedef struct RwGlobals
{
	void    *curCamera;
	void    *curWorld;
	RwUInt16 renderFrame;
	RwUInt16 lightFrame;
	RwUInt16 pad[2];
	RwDevice dOpenDevice;
} RwGlobals;

/* skygfx defines RwEngineInstance itself (gta.h: #define RwEngineInstance (*rwengine)) */
#define RWSRCGLOBAL(variable) (((RwGlobals *)RwEngineInstance)->variable)

#define RwRenderStateSet(_state, _value) \
	(RWSRCGLOBAL(dOpenDevice).fpRenderStateSet(_state, _value))
#define RwRenderStateGet(_state, _value) \
	(RWSRCGLOBAL(dOpenDevice).fpRenderStateGet(_state, _value))
#define RwIm2DGetNearScreenZ()  (RWSRCGLOBAL(dOpenDevice).zBufferNear)
#define RwIm2DGetFarScreenZ()   (RWSRCGLOBAL(dOpenDevice).zBufferFar)
#define RwIm2DRenderPrimitive(_primType, _vertices, _numVertices) \
	(RWSRCGLOBAL(dOpenDevice).fpIm2DRenderPrimitive(_primType, _vertices, _numVertices))
#define RwIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices) \
	(RWSRCGLOBAL(dOpenDevice).fpIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices))

/* ---------------------------------------------------------------- streams */
typedef enum RwStreamType
{
	rwNASTREAM       = 0,
	rwSTREAMFILE     = 1,
	rwSTREAMFILENAME = 2,
	rwSTREAMMEMORY   = 3,
	rwSTREAMCUSTOM   = 4,
} RwStreamType;

typedef enum RwStreamAccessType
{
	rwNASTREAMACCESS = 0,
	rwSTREAMREAD     = 1,
	rwSTREAMWRITE    = 2,
	rwSTREAMAPPEND   = 3,
} RwStreamAccessType;

#define rwID_TEXDICTIONARY 0x16

/* ---------------------------------------------------------------- plugins */
typedef void *(*RwPluginObjectConstructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectDestructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectCopy)(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwBool (*RwPluginDataChunkRightsCallBack)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject, RwUInt32 extraData);

/* ---------------------------------------------------------------- resource entries / pipelines */
typedef void (*RwResEntryDestroyNotify)(RwResEntry *resEntry);
struct RwResEntry
{
	RwLLLink                link;
	RwInt32                 size;
	void                   *owner;
	RwResEntry            **ownerRef;
	RwResEntryDestroyNotify destroyNotify;
	/* platform data follows (RxD3D9ResEntryHeader for D3D9 atomics) */
};

struct RxPipeline
{
	RwBool          locked;
	RwUInt32        numNodes;
	RxPipelineNode *nodes;
	RwUInt32        packetNumClusterSlots;
	RwInt32         embeddedPacketState;
	void           *embeddedPacket;
	RwUInt32        numInputRequirements;
	void           *inputRequirements;
	void           *superBlock;
	RwUInt32        superBlockSize;
	RwUInt32        entryPoint;
	RwUInt32        pluginId;
	RwUInt32        pluginData;
};

/* only the leading name member is accessed by skygfx */
struct RxNodeDefinition
{
	RwChar *name;
};

/* D3D9 instanced geometry (layout as librw src/d3d/rwd3d9.h, which mirrors the RW D3D9 driver) */
typedef struct RxD3D9VertexStream
{
	void    *vertexBuffer;
	RwUInt32 offset;
	RwUInt32 stride;
	RwUInt16 geometryFlags;
	RwUInt8  managed;
	RwUInt8  dynamicLock;
} RxD3D9VertexStream;

typedef struct RxD3D9ResEntryHeader
{
	RwUInt32           serialNumber;
	RwUInt32           numMeshes;
	void              *indexBuffer;
	RwUInt32           primType;
	RxD3D9VertexStream vertexStream[2];
	RwBool             useOffsets;
	void              *vertexDeclaration;
	RwUInt32           totalNumIndex;
	RwUInt32           totalNumVertex;
} RxD3D9ResEntryHeader;

typedef struct RxD3D9InstanceData
{
	RwUInt32    numIndex;
	RwUInt32    minVert;
	RpMaterial *material;
	RwBool      vertexAlpha;
	void       *vertexShader;
	RwUInt32    baseIndex;
	RwUInt32    numVertices;
	RwUInt32    startIndex;
	RwUInt32    numPrimitives;
} RxD3D9InstanceData;

typedef RwBool (*RxD3D9AllInOneInstanceCallBack)(void *object, RxD3D9ResEntryHeader *resEntryHeader, RwBool reinstance);
typedef RwBool (*RxD3D9AllInOneReinstanceCallBack)(void *object, RwResEntry *resEntry, RxD3D9AllInOneInstanceCallBack instanceCallback);
typedef void   (*RxD3D9AllInOneLightingCallBack)(void *object);
typedef void   (*RxD3D9AllInOneRenderCallBack)(RwResEntry *repEntry, void *object, RwUInt8 type, RwUInt32 flags);

/* ---------------------------------------------------------------- world: material/geometry/atomic/clump/light */
struct RpMaterial
{
	RwTexture          *texture;
	RwRGBA              color;
	RxPipeline         *pipeline;
	RwSurfaceProperties surfaceProps;
	RwInt16             refCount;
	RwInt16             pad;
};

typedef struct RpMaterialList
{
	RpMaterial **materials;
	RwInt32      numMaterials;
	RwInt32      space;
} RpMaterialList;

typedef struct RpTriangle
{
	RwUInt16 vertIndex[3];
	RwUInt16 matIndex;
} RpTriangle;

struct RpMorphTarget
{
	RpGeometry *parentGeom;
	RwSphere    boundingSphere;
	RwV3d      *verts;
	RwV3d      *normals;
};

typedef struct RpMeshHeader
{
	RwUInt32 flags;
	RwUInt16 numMeshes;
	RwUInt16 serialNum;
	RwUInt32 totalIndicesInMesh;
	RwUInt32 firstMeshOffset;
} RpMeshHeader;

typedef struct RpMesh
{
	RxVertexIndex *indices;
	RwUInt32       numIndices;
	RpMaterial    *material;
} RpMesh;

struct RpGeometry
{
	RwObject        object;
	RwUInt32        flags;
	RwUInt16        lockedSinceLastInst;
	RwInt16         refCount;
	RwInt32         numTriangles;
	RwInt32         numVertices;
	RwInt32         numMorphTargets;
	RwInt32         numTexCoordSets;
	RpMaterialList  matList;
	RpTriangle     *triangles;
	RwRGBA         *preLitLum;
	RwTexCoords    *texCoords[8];
	RpMeshHeader   *mesh;
	RwResEntry     *repEntry;
	RpMorphTarget  *morphTarget;
};
#define RpGeometryGetPreLightColors(g)  ((g)->preLitLum)
#define RpGeometryGetFlags(g)           ((g)->flags)

enum RpGeometryFlag
{
	rpGEOMETRYTRISTRIP              = 0x00000001,
	rpGEOMETRYPOSITIONS             = 0x00000002,
	rpGEOMETRYTEXTURED              = 0x00000004,
	rpGEOMETRYPRELIT                = 0x00000008,
	rpGEOMETRYNORMALS               = 0x00000010,
	rpGEOMETRYLIGHT                 = 0x00000020,
	rpGEOMETRYMODULATEMATERIALCOLOR = 0x00000040,
	rpGEOMETRYTEXTURED2             = 0x00000080,
	rpGEOMETRYNATIVE                = 0x01000000,
};

/* flags passed to D3D9 render callbacks (same bit values as the geometry flags) */
enum RxGeometryFlag
{
	rxGEOMETRY_TRISTRIP  = 0x01,
	rxGEOMETRY_POSITIONS = 0x02,
	rxGEOMETRY_TEXTURED  = 0x04,
	rxGEOMETRY_PRELIT    = 0x08,
	rxGEOMETRY_NORMALS   = 0x10,
	rxGEOMETRY_LIGHT     = 0x20,
	rxGEOMETRY_MODULATE  = 0x40,
	rxGEOMETRY_TEXTURED2 = 0x80,
};

enum RpGeometryLockMode
{
	rpGEOMETRYLOCKPOLYGONS     = 0x01,
	rpGEOMETRYLOCKVERTICES     = 0x02,
	rpGEOMETRYLOCKNORMALS      = 0x04,
	rpGEOMETRYLOCKPRELIGHT     = 0x08,
	rpGEOMETRYLOCKTEXCOORDS    = 0x10,
	rpGEOMETRYLOCKTEXCOORDS1   = 0x10,
	rpGEOMETRYLOCKTEXCOORDS2   = 0x20,
	rpGEOMETRYLOCKTEXCOORDSALL = 0xff0,
	rpGEOMETRYLOCKALL          = 0xfff,
};

typedef struct RpInterpolator
{
	RwInt32 flags;
	RwInt16 startMorphTarget;
	RwInt16 endMorphTarget;
	RwReal  time;
	RwReal  recipTime;
	RwReal  position;
} RpInterpolator;

typedef RpAtomic *(*RpAtomicCallBackRender)(RpAtomic *atomic);

struct RpAtomic
{
	RwObjectHasFrame       object;
	RwResEntry            *repEntry;
	RpGeometry            *geometry;
	RwSphere               boundingSphere;
	RwSphere               worldBoundingSphere;
	RpClump               *clump;
	RwLLLink               inClumpLink;
	RpAtomicCallBackRender renderCallBack;
	RpInterpolator         interpolator;
	RwUInt16               renderFrame;
	RwUInt16               pad;
	RwLinkList             llWorldSectorsInAtomic;
	RxPipeline            *pipeline;
};
#define RpAtomicGetFrame(a)        ((RwFrame *)rwObjectGetParent(a))
#define RpAtomicGetGeometry(a)     ((a)->geometry)
#define RpAtomicGetClump(a)        ((a)->clump)
#define RpAtomicGetPipeline(a, p)  ((*(p) = (a)->pipeline), (a))
#define RpAtomicSetPipeline(a, p)  (((a)->pipeline = (p)), (a))

struct RpClump
{
	RwObject object;
	RwLinkList atomicList;
	RwLinkList lightList;
	RwLinkList cameraList;
	RwLLLink inWorldLink;
	void *callback;
};
#define RpClumpGetFrame(c)         ((RwFrame *)rwObjectGetParent(c))

struct RpLight
{
	RwObjectHasFrame object;
	RwReal           radius;
	RwRGBAReal       color;
	RwReal           minusCosAngle;
	RwLinkList       WorldSectorsInLight;
	RwLLLink         inWorld;
	RwUInt16         lightFrame;
	RwUInt16         pad;
};
#define RpLightGetFrame(l)         ((RwFrame *)rwObjectGetParent(l))
#define RpLightGetType(l)          ((RpLightType)RwObjectGetSubType(l))
#define RpLightGetFlags(l)         (RwObjectGetFlags(l))
#define RpLightGetColor(l)         (&(l)->color)
#define RpLightGetRadius(l)        ((l)->radius)

typedef enum RpLightType
{
	rpNALIGHTTYPE     = 0,
	rpLIGHTDIRECTIONAL = 1,
	rpLIGHTAMBIENT    = 2,
	rpLIGHTPOINT      = 0x80,
	rpLIGHTSPOT       = 0x81,
	rpLIGHTSPOTSOFT   = 0x82,
} RpLightType;

enum RpLightFlag
{
	rpLIGHTLIGHTATOMICS = 0x01,
	rpLIGHTLIGHTWORLD   = 0x02,
};

/* ---------------------------------------------------------------- MatFX */
typedef enum RpMatFXMaterialFlags
{
	rpMATFXEFFECTNULL            = 0,
	rpMATFXEFFECTBUMPMAP         = 1,
	rpMATFXEFFECTENVMAP          = 2,
	rpMATFXEFFECTBUMPENVMAP      = 3,
	rpMATFXEFFECTDUAL            = 4,
	rpMATFXEFFECTUVTRANSFORM     = 5,
	rpMATFXEFFECTDUALUVTRANSFORM = 6,
} RpMatFXMaterialFlags;

/* ---------------------------------------------------------------- D3D9 driver entry points
 * The non-underscore names forward to the driver functions that skygfx wraps (gta.cpp). */
#define RwD3D9SetVertexShaderConstant(r, d, c) _rwD3D9SetVertexShaderConstant((r), (d), (c))
#define RwD3D9SetPixelShaderConstant(r, d, c)  _rwD3D9SetPixelShaderConstant((r), (d), (c))
#define RwD3D9SetVertexShader(s)               _rwD3D9SetVertexShader(s)
#define RwD3D9SetPixelShader(s)                _rwD3D9SetPixelShader(s)
#define RwD3D9SetIndices(ib)                   _rwD3D9SetIndices(ib)
#define RwD3D9SetStreams(s, o)                 _rwD3D9SetStreams((s), (o))
#define RwD3D9SetVertexDeclaration(vd)         _rwD3D9SetVertexDeclaration(vd)
#define RwD3D9DrawIndexedPrimitive(pt, bvi, mi, nv, si, pc) \
	_rwD3D9DrawIndexedPrimitive((pt), (bvi), (mi), (nv), (si), (pc))
#define RwD3D9DrawPrimitive(pt, sv, pc)        _rwD3D9DrawPrimitive((pt), (sv), (pc))
#define RwD3D9DrawIndexedPrimitiveUP(pt, mi, nv, pc, id, vd, st) \
	_rwD3D9DrawIndexedPrimitiveUP((pt), (mi), (nv), (pc), (id), (vd), (st))

/* ---------------------------------------------------------------- function declarations
 * Signatures copied from skygfx's own WRAPPER definitions (src/gta.cpp, src/main.cpp,
 * src/neoWaterdrops.cpp, src/texdb.cpp), which jump into gta_sa.exe. */
#ifdef __cplusplus
extern "C" {
#endif

RwMatrix *RwFrameGetLTM(RwFrame *frame);
RpMaterial *RpMaterialSetTexture(RpMaterial *mat, RwTexture *tex);
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);
RwBool RwRasterDestroy(RwRaster *raster);
RwRaster *RwRasterPushContext(RwRaster *raster);
RwRaster *RwRasterPopContext(void);
RwRaster *RwRasterRenderScaled(RwRaster *raster, RwRect *rect);
RwRaster *RwRasterRenderFast(RwRaster *raster, RwInt32 x, RwInt32 y);
RwUInt8 *RwRasterLock(RwRaster*, RwUInt8, RwInt32);
RwRaster *RwRasterUnlock(RwRaster*);
RwCamera *RwCameraBeginUpdate(RwCamera *camera);
RwCamera *RwCameraEndUpdate(RwCamera *camera);
RwTexture *RwTextureCreate(RwRaster*);
RwTexture *RwTextureSetRaster(RwTexture*, RwRaster*);
RwInt32 RpMaterialRegisterPlugin(RwInt32, RwUInt32, RwPluginObjectConstructor, RwPluginObjectDestructor, RwPluginObjectCopy);
RwInt32 RpMaterialSetStreamRightsCallBack(RwUInt32, RwPluginDataChunkRightsCallBack);
RwInt32 RpAtomicRegisterPlugin(RwInt32, RwUInt32, RwPluginObjectConstructor, RwPluginObjectDestructor, RwPluginObjectCopy);
RwInt32 RpAtomicSetStreamRightsCallBack(RwUInt32, RwPluginDataChunkRightsCallBack);
RwInt32 RwTextureRegisterPlugin(RwInt32, RwUInt32, RwPluginObjectConstructor, RwPluginObjectDestructor, RwPluginObjectCopy);
RpMatFXMaterialFlags RpMatFXMaterialGetEffects(const RpMaterial*);
const RpMaterial *RpMatFXMaterialGetUVTransformMatrices(const RpMaterial*, RwMatrix**, RwMatrix**);

RwBool RwD3D9CreatePixelShader(const RwUInt32 *function, void **shader);
RwBool RwD3D9CreateVertexShader(const RwUInt32 *function, void **shader);
void _rwD3D9SetPixelShaderConstant(RwUInt32 i, const void *data, RwUInt32 size);
void _rwD3D9VSSetActiveWorldMatrix(const RwMatrix *worldMatrix);
void _rwD3D9VSGetInverseWorldMatrix(void *inverseWorldMatrix);
void _rwD3D9VSGetComposedTransformMatrix(void *transformMatrix);   /* defined by skygfx (pipelinecommon.cpp) */
void RwD3D9GetRenderState(RwUInt32 state, void *value);
void RwD3D9SetRenderState(RwUInt32 state, RwUInt32 value);
RwBool RwD3D9SetTexture(RwTexture *texture, RwUInt32 stage);
void RwD3D9SetTextureStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value);
RwBool RwD3D9SetSurfaceProperties(const RwSurfaceProperties *surfaceProps, const RwRGBA *color, RwUInt32 flags);
void RwD3D9GetTransform(RwUInt32 state, void *matrix);
RwBool RwD3D9SetTransform(RwUInt32 state, const void *matrix);
void _rwD3D9SetVertexShaderConstant(RwUInt32 registerAddress, const void *constantData, RwUInt32 constantCount);
void _rwD3D9SetVertexShader(void *shader);
void _rwD3D9SetPixelShader(void *shader);
void _rwD3D9SetIndices(void *indexBuffer);
void _rwD3D9SetStreams(const RxD3D9VertexStream *streams, RwBool useOffsets);
void _rwD3D9SetVertexDeclaration(void *vertexDeclaration);
void _rwD3D9DrawIndexedPrimitive(RwUInt32 primitiveType, RwInt32 baseVertexIndex, RwUInt32 minIndex,
		RwUInt32 numVertices, RwUInt32 startIndex, RwUInt32 primitiveCount);
void _rwD3D9DrawPrimitive(RwUInt32 primitiveType, RwUInt32 startVertex, RwUInt32 primitiveCount);
void _rwD3D9DrawIndexedPrimitiveUP(RwUInt32 primitiveType, RwUInt32 minIndex, RwUInt32 numVertices, RwUInt32 primitiveCount,
		const void *indexData, const void *vertexStreamZeroData, RwUInt32 VertexStreamZeroStride);
RwBool RwD3D9SetLight(RwInt32 index, const void *light);
RwBool RwD3D9EnableLight(RwInt32 index, RwBool enable);
RwBool RwD3D9CreateVertexDeclaration(const void *elements, void **vertexdeclaration);
void RwD3D9DestroyVertexBuffer(RwUInt32 stride, RwUInt32 size, void *vertexBuffer, RwUInt32 offset);
RwBool RwD3D9CreateVertexBuffer(RwUInt32 stride, RwUInt32 size, void **vertexBuffer, RwUInt32 *offset);
RwUInt32 _rpD3D9VertexDeclarationInstV3d(RwUInt32 type, RwUInt8 *mem, const RwV3d *src, RwInt32 numVerts, RwUInt32 stride);
RwUInt32 _rpD3D9VertexDeclarationInstV2d(RwUInt32 type, RwUInt8 *mem, const RwV2d *src, RwInt32 numVerts, RwUInt32 stride);
RwBool _rpD3D9VertexDeclarationInstColor(RwUInt8 *mem, const RwRGBA *color, RwInt32 numVerts, RwUInt32 stride);
RwBool RwD3D9SetRenderTarget(RwUInt32 index, RwRaster *raster);
void RwD3D9SetStreamSource(RwUInt32, void*, RwUInt32, RwUInt32);
void RwD3D9SetFVF(RwUInt32);
void _rwD3D9RenderStateFlushCache(void);
void _rwD3D9EnableClippingIfNeeded(void *object, RwUInt32 type);

void _rxPipelineDestroy(RxPipeline *Pipeline);
#define RxPipelineDestroy(p) _rxPipelineDestroy(p)
RxPipeline *RxPipelineCreate(void);
RxPipeline *RxPipelineExecute(RxPipeline *pipeline, void *data, RwBool heapReset);
RxLockedPipe *RxPipelineLock(RxPipeline *pipeline);
RxPipeline *RxLockedPipeUnlock(RxLockedPipe *pipeline);
RxNodeDefinition *RxNodeDefinitionGetD3D9AtomicAllInOne(void);
RxPipelineNode *RxPipelineFindNodeByName(RxPipeline *pipeline, const RwChar *name, RxPipelineNode *start, RwInt32 *nodeIndex);
RxLockedPipe *RxLockedPipeAddFragment(RxLockedPipe *pipeline, RwUInt32 *firstIndex, RxNodeDefinition *nodeDef0, ...);
RxD3D9AllInOneInstanceCallBack RxD3D9AllInOneGetInstanceCallBack(RxPipelineNode *node);
RxD3D9AllInOneReinstanceCallBack RxD3D9AllInOneGetReinstanceCallBack(RxPipelineNode *node);
void RxD3D9AllInOneSetInstanceCallBack(RxPipelineNode *node, RxD3D9AllInOneInstanceCallBack callback);
void RxD3D9AllInOneSetReinstanceCallBack(RxPipelineNode *node, RxD3D9AllInOneReinstanceCallBack callback);
void RxD3D9AllInOneSetRenderCallBack(RxPipelineNode *node, RxD3D9AllInOneRenderCallBack callback);

RwReal RwV3dLength(const RwV3d*);
RwReal RwV3dNormalize(RwV3d*, const RwV3d*);
RwV3d *RwV3dTransformVector(RwV3d*, const RwV3d*, const RwMatrix*);
RwV3d *RwV3dTransformPoint(RwV3d*, const RwV3d*, const RwMatrix*);
RwMatrix *RwMatrixCreate(void);
RwMatrix *RwMatrixInvert(RwMatrix*, const RwMatrix*);
RwMatrix *RwMatrixUpdate(RwMatrix* matrix);
RwMatrix *RwMatrixMultiply(RwMatrix*, const RwMatrix*, const RwMatrix*);
RwMatrix *RwMatrixRotate(RwMatrix*, const RwV3d*, RwReal, RwOpCombineType);
RwMatrix *RwMatrixOrthoNormalize(RwMatrix*, const RwMatrix*);
RwMatrix *RwMatrixTransform(RwMatrix*, const RwMatrix*, RwOpCombineType);
RwMatrix *RwMatrixOptimize(RwMatrix*, const RwMatrixTolerance*);
RwFrame *RwFrameTransform(RwFrame*, const RwMatrix*, RwOpCombineType);
RwFrame *RwFrameCreate(void);
RwFrame *RwFrameUpdateObjects(RwFrame*);
RwFrame *RwFrameSetIdentity(RwFrame*);
void _rwObjectHasFrameSetFrame(void*, RwFrame*);
RwCamera *RwCameraClear(RwCamera*, RwRGBA*, RwInt32);
RwCamera *RwCameraCreate(void);
RwCamera *RwCameraSetViewWindow(RwCamera*, const RwV2d*);
RwCamera *RwCameraSetNearClipPlane(RwCamera*, RwReal);
RwCamera *RwCameraSetFarClipPlane(RwCamera*, RwReal);
RpWorld *RpWorldAddCamera(RpWorld*, RwCamera*);
RpLight *RpLightSetColor(RpLight *light, const RwRGBAReal *color);

RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void* pData);
RwBool RwStreamFindChunk(RwStream* stream, RwUInt32 type, RwUInt32* lengthOut, RwUInt32* versionOut);
RwTexDictionary *RwTexDictionaryStreamRead(RwStream* stream);
RwBool RwStreamClose(RwStream* stream, void* pData);
RwTexDictionary *RwTexDictionarySetCurrent(RwTexDictionary* pDict);
RwTexture *RwTextureRead(const char *name, const char *maskName);

#ifdef __cplusplus
}
#endif

/* ---------------------------------------------------------------- layout checks (gta_sa 1.0 US, 32-bit) */
#ifdef __cplusplus
#define RWC_SIZE(T, n)      static_assert(sizeof(T) == (n), "rwcompat: sizeof(" #T ")")
#define RWC_OFF(T, m, n)    static_assert(offsetof(T, m) == (n), "rwcompat: offsetof(" #T ", " #m ")")
RWC_SIZE(RwV3d, 12);            RWC_SIZE(RwMatrix, 0x40);       RWC_OFF(RwMatrix, pos, 0x30);
RWC_SIZE(RwObject, 8);          RWC_SIZE(RwObjectHasFrame, 0x14);
RWC_OFF(RwFrame, modelling, 0x10); RWC_OFF(RwFrame, ltm, 0x50); RWC_SIZE(RwFrame, 0xA4);
RWC_SIZE(RwRaster, 0x34);       RWC_OFF(RwRaster, width, 0x0C); RWC_OFF(RwRaster, depth, 0x14); RWC_OFF(RwRaster, cType, 0x20);
RWC_SIZE(RwTexture, 0x58);      RWC_OFF(RwTexture, name, 0x10); RWC_OFF(RwTexture, filterAddressing, 0x50);
RWC_OFF(RwCamera, viewMatrix, 0x20); RWC_OFF(RwCamera, frameBuffer, 0x60); RWC_OFF(RwCamera, zBuffer, 0x64);
RWC_OFF(RwCamera, viewWindow, 0x68); RWC_OFF(RwCamera, nearPlane, 0x80); RWC_OFF(RwCamera, farPlane, 0x84);
RWC_OFF(RwCamera, fogPlane, 0x88);
RWC_SIZE(RwD3D9Vertex, 28);
RWC_OFF(RwGlobals, renderFrame, 0x08); RWC_OFF(RwGlobals, dOpenDevice, 0x10);
RWC_OFF(RwGlobals, dOpenDevice.zBufferNear, 0x18);
RWC_OFF(RwGlobals, dOpenDevice.fpRenderStateSet, 0x20); RWC_OFF(RwGlobals, dOpenDevice.fpRenderStateGet, 0x24);
RWC_OFF(RwGlobals, dOpenDevice.fpIm2DRenderIndexedPrimitive, 0x34);
RWC_SIZE(RwResEntry, 0x18);
RWC_OFF(RxPipeline, pluginId, 0x2C); RWC_OFF(RxPipeline, pluginData, 0x30);
RWC_SIZE(RxD3D9VertexStream, 0x10); RWC_SIZE(RxD3D9ResEntryHeader, 0x40); RWC_SIZE(RxD3D9InstanceData, 0x24);
RWC_SIZE(RpMaterial, 0x1C);     RWC_OFF(RpMaterial, surfaceProps, 0x0C);
RWC_OFF(RpGeometry, flags, 0x08); RWC_OFF(RpGeometry, lockedSinceLastInst, 0x0C); RWC_OFF(RpGeometry, matList, 0x20);
RWC_OFF(RpGeometry, preLitLum, 0x30); RWC_OFF(RpGeometry, texCoords, 0x34); RWC_OFF(RpGeometry, morphTarget, 0x5C);
RWC_SIZE(RpGeometry, 0x60);
RWC_SIZE(RpMorphTarget, 0x1C);
RWC_OFF(RpAtomic, geometry, 0x18); RWC_OFF(RpAtomic, clump, 0x3C); RWC_OFF(RpAtomic, renderCallBack, 0x48);
RWC_OFF(RpAtomic, pipeline, 0x6C); RWC_SIZE(RpAtomic, 0x70);
RWC_OFF(RpLight, color, 0x18);  RWC_SIZE(RpLight, 0x40);
#undef RWC_SIZE
#undef RWC_OFF
#endif

#include "vs2015_transitive_includes.h"

#endif /* SKYGFX_RW_COMPAT_H */
