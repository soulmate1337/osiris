#pragma once
#include "SpellFX.h"

// The render layer: every draw call, render state and resource of the engine
// goes through these interfaces instead of the D3D9 ones. They keep the D3D9
// methods, signatures and types, so the engine code did not change. Two
// implementations exist: TRenderD3D9.cpp forwards to Direct3D 9, and
// TRenderBGFX.cpp draws with bgfx (Settings/Renderer=BGFX in config.ini).

class CTSurface
{
public:
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;

	virtual HRESULT GetDesc( D3DSURFACE_DESC *pDesc) = 0;
	virtual HRESULT LockRect( D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) = 0;
	virtual HRESULT UnlockRect() = 0;

protected:
	virtual ~CTSurface() {}
};

class CTTexture
{
public:
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;

	virtual HRESULT GetLevelDesc( UINT Level, D3DSURFACE_DESC *pDesc) = 0;
	virtual HRESULT GetSurfaceLevel( UINT Level, CTSurface **ppSurface) = 0;
	virtual HRESULT LockRect( UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) = 0;
	virtual HRESULT UnlockRect( UINT Level) = 0;
	virtual void GenerateMipSubLevels() = 0;

	// For a texture in place of a coarser one of the game (CT3DTexture::LoadHD): how often its
	// size was doubled. The relief is made for the coarser one.
	FLOAT m_fFiner = 0.0f;

protected:
	virtual ~CTTexture() {}
};

class CTVertexBuffer
{
public:
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;

	virtual HRESULT GetDesc( D3DVERTEXBUFFER_DESC *pDesc) = 0;
	virtual HRESULT Lock( UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) = 0;
	virtual HRESULT Unlock() = 0;

protected:
	virtual ~CTVertexBuffer() {}
};

class CTIndexBuffer
{
public:
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;

	virtual HRESULT GetDesc( D3DINDEXBUFFER_DESC *pDesc) = 0;
	virtual HRESULT Lock( UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) = 0;
	virtual HRESULT Unlock() = 0;

protected:
	virtual ~CTIndexBuffer() {}
};

typedef CTSurface *LPTSURFACE;
typedef CTTexture *LPTTEXTURE;
typedef CTVertexBuffer *LPTVERTEXBUFFER;
typedef CTIndexBuffer *LPTINDEXBUFFER;


// The frame of the world effects (TPostFX.h).
struct TWORLDFX
{
	SpellFX::Frame spells;
	D3DMATRIX m_vVIEW;
	D3DMATRIX m_vPROJ;
	D3DXVECTOR3 m_vFOCUS;		// the character: the shadow map is centered around it
	D3DXVECTOR3 m_vSUN;			// the direction the light of the sun travels
	BOOL m_bSun;				// outdoors
	BOOL m_bTown;				// a place of peace: hardly any mist
	FLOAT m_fSand;				// 0 to 1: how much sand the wind carries here
	FLOAT m_fFog;				// the fog setting of the game: 0 none, 1 as in GraphicsPoC.ini
};

// What moves the cloaks (TachyonCloak.h).
struct TCLOAKFX
{
	D3DXVECTOR3 m_vCAMERA;
	FLOAT m_fTime;				// seconds
	FLOAT m_fWind;				// LeafWind of GraphicsPoC.ini, 0 in houses
};

// What draw calls do for the shadow map of the world effects.
enum TSHADOWCAST
{
	TSHADOWCAST_NONE = 0,
	TSHADOWCAST_DRAW,			// solid ones cast a shadow too
	TSHADOWCAST_ONLY			// nothing but the shadow: objects out of view
};

// What the draw calls of the world are, for the relief of the world effects.
enum TWORLDSURFACE
{
	TWORLDSURFACE_OBJECT = 0,
	TWORLDSURFACE_TERRAIN,
	TWORLDSURFACE_GRASS,		// terrain too, but flat: the blades stand on it
	TWORLDSURFACE_NONE,			// no relief
	TWORLDSURFACE_WATER			// after ShadeWorldFX: flat parts become real water
};

// A tuft of grass of the world effects, as post_grass_vs.sc reads it.
struct TGRASSTUFT
{
	D3DXVECTOR3 m_vPOS;
	FLOAT m_fHeight;			// 1 is the height set in GraphicsPoC.ini
	FLOAT m_vCOLOR[3];
	FLOAT m_fRank;				// 0-1: high ones end closer to the camera
};

// What lies on ground without grass, as post_cover_vs.sc reads it: a TGRASSTUFT whose height is
// the size.
enum TGROUNDCOVER
{
	TGROUNDCOVER_STONE = 0,
	TGROUNDCOVER_FLATSTONE,
	TGROUNDCOVER_LEAF,
	TGROUNDCOVER_TWIG,
	TGROUNDCOVER_COUNT
};

// A corner of the terrain's tiles, for the rock of the world effects. A patch has TROCK_TILES
// tiles along a side and one more around it: TROCK_TILES + 3 corners in a row.
#define TROCK_TILES		8

struct TROCKCORNER
{
	D3DXVECTOR3 m_vPOS;
	D3DXVECTOR3 m_vNORMAL;
	FLOAT m_vROCK[3];
	FLOAT m_vSOIL[3];
	FLOAT m_fRock;				// 0 none, 1 rock
};

#define TMIST_SIZE		64
#define TMIST_STEP		8

struct TTREEPART
{
	LPTTEXTURE texture;
	const BYTE *vertices;
	DWORD count;
	const WORD *indices;
	DWORD indexCount;
};

class CTRenderDevice
{
public:
	// The device the D3DX helpers below without a device argument work with.
	static CTRenderDevice *m_pCURRENT;

	// Releases the device and deletes the layer (it has a single owner).
	virtual ULONG Release() = 0;

	virtual HRESULT TestCooperativeLevel() = 0;
	virtual UINT GetAvailableTextureMem() = 0;
	virtual HRESULT GetDeviceCaps( D3DCAPS9 *pCaps) = 0;
	virtual HRESULT Reset( D3DPRESENT_PARAMETERS *pPresentationParameters) = 0;
	virtual HRESULT Present( const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride, const RGNDATA *pDirtyRegion) = 0;
	virtual void SetGammaRamp( UINT iSwapChain, DWORD Flags, const D3DGAMMARAMP *pRamp) = 0;

	virtual HRESULT CreateTexture( UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, LPTTEXTURE *ppTexture, HANDLE *pSharedHandle) = 0;
	virtual HRESULT CreateVertexBuffer( UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, LPTVERTEXBUFFER *ppVertexBuffer, HANDLE *pSharedHandle) = 0;
	virtual HRESULT CreateIndexBuffer( UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, LPTINDEXBUFFER *ppIndexBuffer, HANDLE *pSharedHandle) = 0;
	virtual HRESULT CreateDepthStencilSurface( UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Discard, LPTSURFACE *ppSurface, HANDLE *pSharedHandle) = 0;
	virtual HRESULT CreateOffscreenPlainSurface( UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, LPTSURFACE *ppSurface, HANDLE *pSharedHandle) = 0;

	virtual HRESULT GetRenderTargetData( LPTSURFACE pRenderTarget, LPTSURFACE pDestSurface) = 0;
	virtual HRESULT SetRenderTarget( DWORD RenderTargetIndex, LPTSURFACE pRenderTarget) = 0;
	virtual HRESULT GetRenderTarget( DWORD RenderTargetIndex, LPTSURFACE *ppRenderTarget) = 0;
	virtual HRESULT SetDepthStencilSurface( LPTSURFACE pNewZStencil) = 0;
	virtual HRESULT GetDepthStencilSurface( LPTSURFACE *ppZStencilSurface) = 0;

	virtual HRESULT BeginScene() = 0;
	virtual HRESULT EndScene() = 0;
	virtual HRESULT Clear( DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil) = 0;
	virtual HRESULT SetTransform( D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) = 0;
	virtual HRESULT SetViewport( const D3DVIEWPORT9 *pViewport) = 0;
	virtual HRESULT GetViewport( D3DVIEWPORT9 *pViewport) = 0;
	virtual HRESULT SetMaterial( const D3DMATERIAL9 *pMaterial) = 0;
	virtual HRESULT GetMaterial( D3DMATERIAL9 *pMaterial) = 0;
	virtual HRESULT SetLight( DWORD Index, const D3DLIGHT9 *pLight) = 0;
	virtual HRESULT GetLight( DWORD Index, D3DLIGHT9 *pLight) = 0;
	virtual HRESULT LightEnable( DWORD Index, BOOL Enable) = 0;
	virtual HRESULT GetLightEnable( DWORD Index, BOOL *pEnable) = 0;
	virtual HRESULT SetRenderState( D3DRENDERSTATETYPE State, DWORD Value) = 0;
	virtual HRESULT GetRenderState( D3DRENDERSTATETYPE State, DWORD *pValue) = 0;
	virtual HRESULT SetTexture( DWORD Stage, LPTTEXTURE pTexture) = 0;
	virtual HRESULT SetTextureStageState( DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) = 0;
	virtual HRESULT SetSamplerState( DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value) = 0;
	virtual HRESULT SetSoftwareVertexProcessing( BOOL bSoftware) = 0;

	virtual HRESULT DrawPrimitive( D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount) = 0;
	virtual HRESULT DrawIndexedPrimitive( D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount) = 0;
	virtual HRESULT DrawPrimitiveUP( D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride) = 0;

	virtual HRESULT CreateVertexDeclaration( const D3DVERTEXELEMENT9 *pVertexElements, IDirect3DVertexDeclaration9 **ppDecl) = 0;
	virtual HRESULT SetVertexDeclaration( IDirect3DVertexDeclaration9 *pDecl) = 0;
	virtual HRESULT SetFVF( DWORD FVF) = 0;
	virtual HRESULT CreateVertexShader( const DWORD *pFunction, IDirect3DVertexShader9 **ppShader) = 0;
	virtual HRESULT SetVertexShader( IDirect3DVertexShader9 *pShader) = 0;
	virtual HRESULT SetVertexShaderConstantF( UINT StartRegister, const float *pConstantData, UINT Vector4fCount) = 0;
	virtual HRESULT SetVertexShaderConstantI( UINT StartRegister, const int *pConstantData, UINT Vector4iCount) = 0;
	virtual HRESULT SetVertexShaderConstantB( UINT StartRegister, const BOOL *pConstantData, UINT BoolCount) = 0;
	virtual HRESULT SetStreamSource( UINT StreamNumber, LPTVERTEXBUFFER pStreamData, UINT OffsetInBytes, UINT Stride) = 0;
	virtual HRESULT SetIndices( LPTINDEXBUFFER pIndexData) = 0;
	virtual HRESULT CreatePixelShader( const DWORD *pFunction, IDirect3DPixelShader9 **ppShader) = 0;
	virtual HRESULT SetPixelShader( IDirect3DPixelShader9 *pShader) = 0;
	virtual HRESULT SetPixelShaderConstantF( UINT StartRegister, const float *pConstantData, UINT Vector4fCount) = 0;

	// The D3DX helpers used by the engine (see the inline functions below).
	virtual HRESULT CreateTextureD3DX( UINT Width, UINT Height, UINT MipLevels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, LPTTEXTURE *ppTexture) = 0;
	virtual HRESULT CreateTextureFromFile( LPCSTR pSrcFile, LPTTEXTURE *ppTexture) = 0;
	virtual HRESULT CreateTextureFromFileInMemoryEx( LPCVOID pSrcData, UINT SrcDataSize, UINT Width, UINT Height, UINT MipLevels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, DWORD Filter, DWORD MipFilter, D3DCOLOR ColorKey, D3DXIMAGE_INFO *pSrcInfo, PALETTEENTRY *pPalette, LPTTEXTURE *ppTexture) = 0;
	virtual HRESULT LoadSurfaceFromSurface( LPTSURFACE pDestSurface, const PALETTEENTRY *pDestPalette, const RECT *pDestRect, LPTSURFACE pSrcSurface, const PALETTEENTRY *pSrcPalette, const RECT *pSrcRect, DWORD Filter, D3DCOLOR ColorKey) = 0;
	virtual HRESULT LoadSurfaceFromFileInMemory( LPTSURFACE pDestSurface, const PALETTEENTRY *pDestPalette, const RECT *pDestRect, LPCVOID pSrcData, UINT SrcDataSize, const RECT *pSrcRect, DWORD Filter, D3DCOLOR ColorKey, D3DXIMAGE_INFO *pSrcInfo) = 0;
	virtual HRESULT SaveSurfaceToFile( LPCSTR pDestFile, D3DXIMAGE_FILEFORMAT DestFormat, LPTSURFACE pSrcSurface, const PALETTEENTRY *pSrcPalette, const RECT *pSrcRect) = 0;
	virtual HRESULT SaveSurfaceToFileInMemory( LPD3DXBUFFER *ppDestBuf, D3DXIMAGE_FILEFORMAT DestFormat, LPTSURFACE pSrcSurface, const PALETTEENTRY *pSrcPalette, const RECT *pSrcRect) = 0;
	virtual HRESULT SaveTextureToFile( LPCSTR pDestFile, D3DXIMAGE_FILEFORMAT DestFormat, LPTTEXTURE pSrcTexture, const PALETTEENTRY *pSrcPalette) = 0;

	// The world effects, on bgfx only: from BeginWorldFX to EndWorldFX the back buffer is
	// an HDR picture. ShadeWorldFX darkens what is drawn so far (ambient occlusion, shadows).
	virtual void ToggleWorldFX() {}
	virtual BOOL BeginWorldFX( const TWORLDFX& vWORLD) { return FALSE; }
	virtual BOOL HasShadowFX() { return FALSE; }
	virtual void SetShadowCast( BYTE bCAST) {}
	virtual void ShadeWorldFX() {}
	virtual void EndWorldFX() {}

	// FALSE when cloaks keep the animation of the game (TachyonCloak.h).
	virtual BOOL GetCloakFX( TCLOAKFX *pFX) { return FALSE; }

	// The air of the world effects: mist, shafts of light. After the water and before the
	// effects of skills, which stay clear. EndWorldFX does it when it was not called.
	virtual void MistWorldFX() {}

	// The lie of the land for the mist: TMIST_SIZE x TMIST_SIZE places of TMIST_STEP units, the
	// first one at nX, nZ units: the height the mist lies at, and how far the ground rises
	// above it nearby. GetMistArea is 0 when none is wanted, else like GetGroundArea.
	virtual DWORD GetMistArea( D3DXVECTOR3 *pCENTER) { return 0; }
	virtual void SetMist( int nX, int nZ, const FLOAT *pDATA) {}
	virtual void SetWorldSurface( BYTE bSURFACE) {}
	virtual void SetTreeParts( const TTREEPART *parts, FLOAT distance, FLOAT scale, BYTE *detail) {}

	// The grass of the world effects. GetGrassArea is FALSE when none is wanted, else where
	// it grows and how many tufts a square unit holds. AddGrass takes a round patch sorted by
	// rank, whose memory has to stay until ShadeWorldFX draws it in the light of now.
	virtual BOOL GetGrassArea( D3DXVECTOR3 *pCENTER, FLOAT *pRADIUS, FLOAT *pDENSITY) { return FALSE; }
	virtual void AddGrass( const TGRASSTUFT *pTUFT, UINT nCount, const D3DXVECTOR3& vCENTER, FLOAT fRADIUS) {}

	// What lies on bare ground, in the same way; density is 1 for the usual amount.
	virtual BOOL GetCoverArea( D3DXVECTOR3 *pCENTER, FLOAT *pRADIUS, FLOAT *pDENSITY) { return FALSE; }
	virtual void AddCover( BYTE bKIND, const TGRASSTUFT *pTUFT, UINT nCount, const D3DXVECTOR3& vCENTER, FLOAT fRADIUS) {}

	// The ground around the camera, so objects can grow out of it: 64 x 64 corners of the
	// terrain's tiles, repeating. GetGroundArea is 0 when it is not wanted, else a number that
	// changes when all of it has to be sent again. SetGround takes 8 x 8 corners: color, height.
	virtual DWORD GetGroundArea( D3DXVECTOR3 *pCENTER) { return 0; }
	virtual void SetGround( int nX, int nZ, const FLOAT *pDATA, FLOAT fTile) {}

	// The rock of the world effects. GetRockArea is FALSE when none is wanted. DrawRock draws a
	// patch in the light of now; it is FALSE when it does not know the patch and needs pCORNER.
	virtual BOOL GetRockArea( D3DXVECTOR3 *pCENTER, FLOAT *pRADIUS) { return FALSE; }
	virtual BOOL DrawRock( UINT64 qwPATCH, const TROCKCORNER *pCORNER, FLOAT fTile) { return TRUE; }

	// The average color of a texture, 0-1.
	virtual BOOL GetTextureColor( LPTTEXTURE pTexture, FLOAT *pRGB) { return FALSE; }

protected:
	CTRenderDevice() { m_pCURRENT = this; }
	virtual ~CTRenderDevice() { if( m_pCURRENT == this ) m_pCURRENT = NULL; }
};

typedef CTRenderDevice *LPTRENDERDEVICE;

// The two backends. CreateRenderDeviceBGFX exists only in the CMake build (TCLIENT_BGFX).
#ifndef TCLIENT_NO_D3D9
LPTRENDERDEVICE CreateRenderDeviceD3D9( LPDIRECT3DDEVICE9 pD3D9);
#endif
LPTRENDERDEVICE CreateRenderDeviceBGFX( HWND hWnd, const D3DPRESENT_PARAMETERS *pPresent, const D3DCAPS9 *pCaps);
// bgfx's renderer: Auto (default), D3D11, D3D12, Vulkan or OpenGL (Settings/BGFXRenderer).
void SetRenderDeviceBGFXType( LPCSTR lpszRenderer);


// The D3DX helpers used by the engine, on the layer types, so their call sites do not change.

inline HRESULT D3DXCreateTexture( LPTRENDERDEVICE pDevice, UINT Width, UINT Height, UINT MipLevels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, LPTTEXTURE *ppTexture)
{
	return pDevice->CreateTextureD3DX( Width, Height, MipLevels, Usage, Format, Pool, ppTexture);
}

inline HRESULT D3DXCreateTextureFromFileA( LPTRENDERDEVICE pDevice, LPCSTR pSrcFile, LPTTEXTURE *ppTexture)
{
	return pDevice->CreateTextureFromFile( pSrcFile, ppTexture);
}

inline HRESULT D3DXCreateTextureFromFileInMemoryEx(
	LPTRENDERDEVICE pDevice,
	LPCVOID pSrcData,
	UINT SrcDataSize,
	UINT Width,
	UINT Height,
	UINT MipLevels,
	DWORD Usage,
	D3DFORMAT Format,
	D3DPOOL Pool,
	DWORD Filter,
	DWORD MipFilter,
	D3DCOLOR ColorKey,
	D3DXIMAGE_INFO *pSrcInfo,
	PALETTEENTRY *pPalette,
	LPTTEXTURE *ppTexture)
{
	return pDevice->CreateTextureFromFileInMemoryEx(
		pSrcData,
		SrcDataSize,
		Width,
		Height,
		MipLevels,
		Usage,
		Format,
		Pool,
		Filter,
		MipFilter,
		ColorKey,
		pSrcInfo,
		pPalette,
		ppTexture);
}

inline HRESULT D3DXLoadSurfaceFromSurface(
	LPTSURFACE pDestSurface,
	const PALETTEENTRY *pDestPalette,
	const RECT *pDestRect,
	LPTSURFACE pSrcSurface,
	const PALETTEENTRY *pSrcPalette,
	const RECT *pSrcRect,
	DWORD Filter,
	D3DCOLOR ColorKey)
{
	return CTRenderDevice::m_pCURRENT->LoadSurfaceFromSurface(
		pDestSurface,
		pDestPalette,
		pDestRect,
		pSrcSurface,
		pSrcPalette,
		pSrcRect,
		Filter,
		ColorKey);
}

inline HRESULT D3DXLoadSurfaceFromFileInMemory(
	LPTSURFACE pDestSurface,
	const PALETTEENTRY *pDestPalette,
	const RECT *pDestRect,
	LPCVOID pSrcData,
	UINT SrcDataSize,
	const RECT *pSrcRect,
	DWORD Filter,
	D3DCOLOR ColorKey,
	D3DXIMAGE_INFO *pSrcInfo)
{
	return CTRenderDevice::m_pCURRENT->LoadSurfaceFromFileInMemory(
		pDestSurface,
		pDestPalette,
		pDestRect,
		pSrcData,
		SrcDataSize,
		pSrcRect,
		Filter,
		ColorKey,
		pSrcInfo);
}

inline HRESULT D3DXSaveSurfaceToFileA( LPCSTR pDestFile, D3DXIMAGE_FILEFORMAT DestFormat, LPTSURFACE pSrcSurface, const PALETTEENTRY *pSrcPalette, const RECT *pSrcRect)
{
	return CTRenderDevice::m_pCURRENT->SaveSurfaceToFile( pDestFile, DestFormat, pSrcSurface, pSrcPalette, pSrcRect);
}

inline HRESULT D3DXSaveSurfaceToFileInMemory( LPD3DXBUFFER *ppDestBuf, D3DXIMAGE_FILEFORMAT DestFormat, LPTSURFACE pSrcSurface, const PALETTEENTRY *pSrcPalette, const RECT *pSrcRect)
{
	return CTRenderDevice::m_pCURRENT->SaveSurfaceToFileInMemory( ppDestBuf, DestFormat, pSrcSurface, pSrcPalette, pSrcRect);
}

inline HRESULT D3DXSaveTextureToFileA( LPCSTR pDestFile, D3DXIMAGE_FILEFORMAT DestFormat, LPTTEXTURE pSrcTexture, const PALETTEENTRY *pSrcPalette)
{
	return CTRenderDevice::m_pCURRENT->SaveTextureToFile( pDestFile, DestFormat, pSrcTexture, pSrcPalette);
}

#ifdef TCLIENT_NO_D3D9
// Without D3DX: the header reader of TImageInfo.h, and d3dx9tex.h's names for the functions above.
#include "TImageInfo.h"

inline HRESULT D3DXGetImageInfoFromFileInMemory( LPCVOID pSrcData, UINT SrcDataSize, D3DXIMAGE_INFO *pSrcInfo)
{
	return TImageInfo::Get( pSrcData, SrcDataSize, pSrcInfo);
}

#define D3DXCreateTextureFromFile	D3DXCreateTextureFromFileA
#define D3DXSaveSurfaceToFile		D3DXSaveSurfaceToFileA
#define D3DXSaveTextureToFile		D3DXSaveTextureToFileA
#endif
