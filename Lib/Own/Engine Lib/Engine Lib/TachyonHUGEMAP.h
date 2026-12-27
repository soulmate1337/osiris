#pragma once

struct tagIPOINT
{
	union
	{
		struct
		{
			SHORT m_nX;
			SHORT m_nY;
		};

		DWORD m_dwID;
	};

	tagIPOINT( SHORT nX, SHORT nY)
	{
		m_nX = nX;
		m_nY = nY;
	};

	tagIPOINT()
	{
		m_dwID = 0;
	};
};

struct tagIRECT
{
	union
	{
		SHORT m_nPOS[4];
		DWORD m_dwID;

		struct
		{
			SHORT m_nLEFT;
			SHORT m_nTOP;
			SHORT m_nRIGHT;
			SHORT m_nBOTTOM;
		};
	};

	SHORT Height()
	{
		return m_nBOTTOM - m_nTOP;
	};

	SHORT Width()
	{
		return m_nRIGHT - m_nLEFT;
	};

	IPOINT Center()
	{
		return IPOINT( m_nLEFT + Width() / 2, m_nTOP + Height() / 2);
	};

	tagIRECT()
	{
		for( int i=0; i<4; i++)
			m_nPOS[i] = 0;
	};
};

struct tagBLOCK
{
	VECTORIPOINT m_vPOINT;
	VECTORBYTE m_vPOLY;

	IRECT m_vRECT;
	WORD m_wTILE;

	FLOAT m_fRANGE;
	FLOAT m_fDIR;
	FLOAT m_fDIST;

	SHORT Height()
	{
		return m_vRECT.Height();
	};

	SHORT Width()
	{
		return m_vRECT.Width();
	};

	IPOINT Center()
	{
		return m_vRECT.Center();
	};

	DWORD GetID()
	{
		return m_vRECT.m_dwID;
	};

	tagBLOCK()
	{
		m_vPOINT.clear();
		m_vPOLY.clear();

		m_wTILE = TILE_NULL;
		m_fRANGE = 0.0f;
		m_fDIR = 0.0f;
		m_fDIST = 0.0f;
	};

	~tagBLOCK()
	{
		while(!m_vPOINT.empty())
		{
			delete m_vPOINT.back();
			m_vPOINT.pop_back();
		}

		m_vPOLY.clear();
	};
};

typedef vector<LPMAPDWORD>		VECTORMAPDWORD, *LPVECTORMAPDWORD;


// A square of the ground with the tufts of grass growing on it, for the world effects.
struct TGRASSPATCH
{
	vector<TGRASSTUFT> m_vTUFT;
	vector<TGRASSTUFT> m_vCOVER[TGROUNDCOVER_COUNT];
	D3DXVECTOR3 m_vCENTER;
	FLOAT m_fRadius;
};

class CTachyonHUGEMAP : public CTachyonMAP
{
public:
	static FLOAT m_fCullDIST;

	static int m_nDiffuseCount;
	static int m_nLODBound;
	static int m_nIndexCount;

	static int m_nMaxLength;
	static int m_nMaxLevel;

public:
	LPTVERTEXBUFFER m_pPOSVB;
	LPTVERTEXBUFFER m_pUVVB;

	LPTTEXTURE m_pSHADOWTEX;
	LPTTEXTURE m_pTILETEX;
	LPTTEXTURE m_pGEOTEX;

	LPTINDEXBUFFER m_pINDEX;
	LPVOID m_pINDEXBUF;
	LPBYTE m_pENABLE;

	CTachyonEXTMAP *m_pUNIT[9];
	CTachyonEXTMAP m_UNIT[9];
	CTachyonRes *m_pRES;

	MAPDWORD m_mapDIFFUSEINDEX;
	MAPOBJECT m_mapOBJECT[9];
	MAPDWORD m_mapMAPSFX[9];
	MAPSNDIDX m_mapMAPSND[9];

	VECTORTEXTURESET m_vDETAILDATA;
	VECTORTEXTURESET m_vDETAIL;
	VECTORBLOCK m_vBLOCK;
	LPBLOCK *m_pBLOCK;

	VECTORDWORD m_vDIFFUSELOCK;
	VECTORBYTE m_vDIFFUSEID;
	VECTORPTR m_vDIFFUSEBUF;
	VECTORPTR m_vBLENDTILE;
	VECTORVB m_vDIFFUSE;

	VECTORFLOAT m_vDETAILSDATA;
	VECTORFLOAT m_vDETAILS;

	VECTORDWORD m_vBSTART;
	VECTORDWORD m_vSTART;

	VECTORDWORD m_vBLEND;
	VECTORDWORD m_vCOUNT;

	// Cell management variable
	BYTE m_bINDEX[9];
	BYTE m_bLOCK[9];

	// Unit management variable
	BYTE m_bUPDATE[9];
	BYTE m_bUNIT[9];
	BYTE m_bLOAD[9];

	int m_nTextureSize;
	int m_nShadowPixel;
	int m_nTileLength;
	int m_nUnitLength;
	int m_nUnitCountX;
	int m_nUnitCountZ;
	int m_nBlockCount;
	int m_nCellCount;

	int m_nUnitX;
	int m_nUnitZ;

	int m_nCellX;
	int m_nCellZ;

public:
	IPOINT m_vCENTER;
	IPOINT m_vPIVOT;
	FLOAT m_fDIR;

public:
	D3DXMATRIX m_vSHADOWTRANS;
	D3DXVECTOR3 m_vLIGHT;
	DWORD m_dwID;

	FLOAT m_fIntensity;
	FLOAT m_fSpecRange;
	FLOAT m_fSpecMax;

	static BYTE m_bHideShadow;		// the world effects draw the shadows
	BYTE m_bDrawShadow;
	BYTE m_bUseSHADER;
	BYTE m_bResetVB;
	BYTE m_bSHADOW;

public:
	void InitVB( CD3DDevice *pDevice);
	void DeleteForRestore();
	void Release();

	void Restore(
		CD3DDevice *pDevice,
		CD3DCamera *pCamera);

	void Render(
		CD3DDevice *pDevice);

	void ResetVB(
		CD3DDevice *pDevice,
		CD3DCamera *pCamera,
		BYTE bCullView,
		BYTE bTargetLOD);
	void ResetUV();

	void ResetTEX(
		LPTRENDERDEVICE pDevice,
		LPIPOINT pCENTER);

	void LoadUNIT(
		LPTRENDERDEVICE pDevice,
		CTachyonEXTMAP *pUNIT,
		int nUnitID);

	void LoadVB(
		CTachyonEXTMAP *pUNIT,
		BYTE bCELL,
		int nUnitX,
		int nUnitZ,
		int nCellX,
		int nCellZ);

	void ReleaseUNIT( CTachyonEXTMAP *pUNIT);
	void FreeDIFFUSE( BYTE bINDEX);
	BYTE FindFreeUNIT();
	BYTE FindFreeCELL();

	void BuildDIFFUSE(
		LPTRENDERDEVICE pDevice,
		BYTE bCELL,
		int nCellX,
		int nCellZ);

	BYTE HitTest(
		LPD3DXVECTOR3 pResult,
		LPD3DXVECTOR3 pPOS,
		LPD3DXVECTOR3 pDIR);

	BYTE GetRegionID(
		int nTileX,
		int nTileZ);

	WORD FindDetailID(
		int nTileX,
		int nTileZ);

	BYTE PtInSHADOW(
		FLOAT fPosX,
		FLOAT fPosZ);

	void BuildBLOCKIDX(
		LPMAPDWORD pTILE,
		LPIPOINT pCENTER,
		FLOAT fRANGE,
		FLOAT fDIR,
		BYTE bCullView);

	void ResetVB32(
		CD3DDevice *pDevice,
		LPMAPDWORD pTILE,
		LPIPOINT pCENTER);

	void ResetVB16(
		CD3DDevice *pDevice,
		LPMAPDWORD pTILE,
		LPIPOINT pCENTER);

protected:
	void BuildBLOCKDIR( LPBLOCK pBLOCK);
	void BuildBLOCK( CRect rect);
	void ComplateBLOCK();
	int GetLODLevel( CRect rect);

	BYTE FindFreeDIFFUSE( LPTRENDERDEVICE pDevice);
	BYTE IsValidBLOCK(
		LPBLOCK pBLOCK,
		LPIPOINT pCENTER);

	BYTE BLOCKInVIEW(
		LPBLOCK pBLOCK,
		FLOAT fDIR,
		FLOAT fRANGE);

	LPDWORD GetDIFFUSEBUF(
		LPTRENDERDEVICE pDevice,
		BYTE bCELL,
		WORD wTileID);

	DWORD GetVBIndex32(
		LPIPOINT pCENTER,
		LPBLOCK pBLOCK,
		BYTE bPOINT);

	WORD GetVBIndex16(
		LPIPOINT pCENTER,
		LPBLOCK pBLOCK,
		BYTE bPOINT);

	void InitForNULLTILE();
	void BlendTILE(
		LPTRENDERDEVICE pDevice,
		LPIPOINT pPOINT,
		LPDWORD pDIFFUSE,
		WORD wTileID);

	void CheckVB(
		LPTRENDERDEVICE pDevice,
		LPIPOINT pPIVOT);

	// The grass of the world effects. It grows where the texture of the ground is grass.
	void RenderGRASS( LPTRENDERDEVICE pDevice);
	BYTE BuildGRASS(
		LPTRENDERDEVICE pDevice,
		TGRASSPATCH *pPATCH,
		int nTileX,
		int nTileZ);
	void BuildCOVER(
		LPTRENDERDEVICE pDevice,
		const D3DLOCKED_RECT& vGEO,
		TGRASSPATCH *pPATCH,
		int nTileX,
		int nTileZ);
	void RenderGROUND( LPTRENDERDEVICE pDevice);
	void RenderMIST( LPTRENDERDEVICE pDevice);
	void RenderROCK( LPTRENDERDEVICE pDevice);
	void GetRockCorner(
		LPTRENDERDEVICE pDevice,
		const D3DLOCKED_RECT& vGEO,
		int nX,
		int nZ,
		TROCKCORNER *pCORNER);
	int GetTileLayers(
		LPTRENDERDEVICE pDevice,
		int nX,
		int nZ,
		const FLOAT **pLAYER,
		FLOAT (*pALPHA)[4]);
	const FLOAT *GetGrassColor(
		LPTRENDERDEVICE pDevice,
		WORD wTileID);

	BYTE IsGrassTexture(
		LPTRENDERDEVICE pDevice,
		LPTEXTURESET pTEX);

	map<DWORD, TGRASSPATCH> m_mapGRASS;
	map<LPVOID, BYTE> m_mapGRASSTEX;
	map<WORD, D3DXVECTOR4> m_mapGRASSCOLOR;		// color of a ground texture, w how much of it is grass
	FLOAT m_fGrassDensity;
	FLOAT m_fCoverDensity;
	DWORD m_dwGroundID;
	DWORD m_dwMistID;
	DWORD m_dwMistTick;
	BYTE m_bMistHole;			// ground that was not loaded yet
	int m_nMistX;
	int m_nMistZ;
	DWORD m_vGROUNDKEY[64];		// patch each place of the ground map shows

public:
	virtual FLOAT GetHeight(
		FLOAT fPosX,
		FLOAT fPosY,
		FLOAT fPosZ);

public:
	CTachyonHUGEMAP();
	virtual ~CTachyonHUGEMAP();
};
