#pragma once

// World effects of the bgfx backend (proof of concept): the world is drawn into an HDR
// picture, darkened by ambient occlusion and the shadow of the sun, then brought to the
// screen with bloom, a grade and smoothed edges. Names and the interface are drawn after it.
// Included by TRenderBGFX.cpp only, inside its namespace. The shaders are shaders/post_*.sc.
//
// The shadow map needs no pass of its own over the scene: a solid draw call of the world is
// submitted a second time, with the view of the sun (SubmitShadow).
//
// The settings come from GraphicsPoC.ini next to the exe, read again whenever it changes, so
// the look can be tuned while the game runs. Without the file, or with Enabled=0, the effects
// are off until they are switched on (ToggleWorldFX, the Pause key).

#include "TPostShaders.h"

struct TPOSTFXOPTION
{
	int m_nEnabled = 0;
	int m_nMaxFPS = 0;					// 0: no limit
	int m_nPerfLog = 0;
	FLOAT m_fSpellEffects = 1.f;
	FLOAT m_fSpellRefraction = 1.f;
	int m_nShadows = 1;
	int m_nSmoothEdges = 2;				// 0 off, 1 on the finished picture (FXAA), 2 over time (TAA)
	FLOAT m_fScale = 100.0f;				// size of the world picture in percent of the screen
	int m_nDebug = 0;

	FLOAT m_fAO = 0.75f;
	FLOAT m_fAORadius = 0.9f;
	FLOAT m_fShadow = 0.55f;
	FLOAT m_fShadowSoftness = 0.06f;
	FLOAT m_fShadowDistance = 105.0f;
	FLOAT m_fBloom = 0.35f;
	FLOAT m_fBloomThreshold = 0.85f;
	FLOAT m_fExposure = 1.04f;
	FLOAT m_fContrast = 0.25f;
	FLOAT m_fSaturation = 1.12f;
	FLOAT m_fWarmth = 0.05f;

	int m_nGrass = 1;
	FLOAT m_fSharpen = 0.45f;
	FLOAT m_fRelief = 0.9f;
	FLOAT m_fObjectRelief = 0.55f;
	FLOAT m_fParallax = 0.16f;
	FLOAT m_fGroundShadow = 0.45f;
	FLOAT m_fBuildingDepth = 0.05f;
	FLOAT m_fGroundBlend = 0.85f;
	FLOAT m_fDetail = 0.3f;
	FLOAT m_fTextureSharp = 0.6f;
	FLOAT m_fMipBias = -0.4f;
	FLOAT m_fGrassHeight = 0.42f;
	FLOAT m_fGrassWidth = 0.045f;
	FLOAT m_fGrassDensity = 8.0f;
	FLOAT m_fGrassDistance = 50.0f;
	FLOAT m_fGrassWind = 0.22f;

	int m_nCover = 1;
	FLOAT m_fCoverDensity = 1.0f;
	FLOAT m_fCoverSize = 1.0f;
	FLOAT m_fCoverDistance = 38.0f;

	int m_nRocks = 1;
	int m_nSolid = 1;
	FLOAT m_fRockHeight = 1.0f;
	FLOAT m_fRockDistance = 160.0f;
	FLOAT m_fSolidRound = 1.0f;
	FLOAT m_fSolidDepth = 1.0f;
	FLOAT m_fSolidDistance = 45.0f;

	int m_nBodies = 1;
	FLOAT m_fBodyRound = 1.0f;
	FLOAT m_fBodyDistance = 35.0f;
	FLOAT m_fBodyShine = 1.0f;
	int m_nCloaks = 1;

	int m_nLeaves = 1;
	int m_nTreeModels = 1;
	FLOAT m_fLeafLight = 1.0f;
	FLOAT m_fLeafWind = 0.25f;
	FLOAT m_fLeafFull = 1.0f;
	FLOAT m_fLeafDistance = 60.0f;

	int m_nWater = 1;
	FLOAT m_fWaterWaves = 1.0f;
	FLOAT m_fWaterClarity = 1.0f;
	FLOAT m_fWaterMirror = 1.0f;
	FLOAT m_fWaterFoam = 1.0f;
	int m_nFalls = 1;
	FLOAT m_fFallFoam = 0.9f;

	int m_nMist = 1;
	FLOAT m_fMist = 1.0f;
	FLOAT m_fMistHeight = 5.0f;
	FLOAT m_fMistClear = 28.0f;
	FLOAT m_fMistTown = 0.2f;
	FLOAT m_fMistFall = 1.0f;
	FLOAT m_fSand = 1.0f;
	FLOAT m_fShafts = 1.0f;
	FLOAT m_fRim = 1.0f;
	FLOAT m_fRockRim = 0.6f;

	FLOAT m_fTone = 1.0f;
	FLOAT m_fBounce = 1.0f;

	void Load( const char *pFILENAME)
	{
		*this = TPOSTFXOPTION();

		FILE *pFILE = TFileOpen( pFILENAME, "r");
		if(!pFILE)
			return;

		const struct { const char *m_pName; FLOAT *m_pFloat; int *m_pInt; } vKEY[] = {
			{ "Enabled", NULL, &m_nEnabled },
			{ "MaxFPS", NULL, &m_nMaxFPS },
			{ "PerfLog", NULL, &m_nPerfLog },
			{ "SpellEffects", &m_fSpellEffects, NULL },
			{ "SpellRefraction", &m_fSpellRefraction, NULL },
			{ "Shadows", NULL, &m_nShadows },
			{ "SmoothEdges", NULL, &m_nSmoothEdges },
			{ "RenderScale", &m_fScale, NULL },
			{ "Debug", NULL, &m_nDebug },
			{ "AmbientOcclusion", &m_fAO, NULL },
			{ "AmbientOcclusionRadius", &m_fAORadius, NULL },
			{ "ShadowStrength", &m_fShadow, NULL },
			{ "ShadowSoftness", &m_fShadowSoftness, NULL },
			{ "ShadowDistance", &m_fShadowDistance, NULL },
			{ "Bloom", &m_fBloom, NULL },
			{ "BloomThreshold", &m_fBloomThreshold, NULL },
			{ "Exposure", &m_fExposure, NULL },
			{ "Contrast", &m_fContrast, NULL },
			{ "Saturation", &m_fSaturation, NULL },
			{ "Warmth", &m_fWarmth, NULL },
			{ "Sharpen", &m_fSharpen, NULL },
			{ "AreaLight", &m_fTone, NULL },
			{ "BouncedLight", &m_fBounce, NULL },
			{ "GroundRelief", &m_fRelief, NULL },
			{ "ObjectRelief", &m_fObjectRelief, NULL },
			{ "GroundDepth", &m_fParallax, NULL },
			{ "GroundShadow", &m_fGroundShadow, NULL },
			{ "BuildingDepth", &m_fBuildingDepth, NULL },
			{ "GroundBlend", &m_fGroundBlend, NULL },
			{ "GroundCover", NULL, &m_nCover },
			{ "GroundCoverDensity", &m_fCoverDensity, NULL },
			{ "GroundCoverSize", &m_fCoverSize, NULL },
			{ "GroundCoverDistance", &m_fCoverDistance, NULL },
			{ "Waterfalls", NULL, &m_nFalls },
			{ "WaterfallFoam", &m_fFallFoam, NULL },
			{ "VolumetricFog", NULL, &m_nMist },
			{ "FogStrength", &m_fMist, NULL },
			{ "FogHeight", &m_fMistHeight, NULL },
			{ "FogClearance", &m_fMistClear, NULL },
			{ "FogInTown", &m_fMistTown, NULL },
			{ "FogAtWaterfalls", &m_fMistFall, NULL },
			{ "SandDrift", &m_fSand, NULL },
			{ "SunShafts", &m_fShafts, NULL },
			{ "RimLight", &m_fRim, NULL },
			{ "RockRimLight", &m_fRockRim, NULL },
			{ "FineDetail", &m_fDetail, NULL },
			{ "TextureSharpness", &m_fTextureSharp, NULL },
			{ "MipBias", &m_fMipBias, NULL },
			{ "Grass", NULL, &m_nGrass },
			{ "GrassHeight", &m_fGrassHeight, NULL },
			{ "GrassWidth", &m_fGrassWidth, NULL },
			{ "GrassDensity", &m_fGrassDensity, NULL },
			{ "GrassDistance", &m_fGrassDistance, NULL },
			{ "GrassWind", &m_fGrassWind, NULL },
			{ "Rocks", NULL, &m_nRocks },
			{ "RockHeight", &m_fRockHeight, NULL },
			{ "RockDistance", &m_fRockDistance, NULL },
			{ "SolidObjects", NULL, &m_nSolid },
			{ "ObjectRounding", &m_fSolidRound, NULL },
			{ "ObjectDepth", &m_fSolidDepth, NULL },
			{ "ObjectDistance", &m_fSolidDistance, NULL },
			{ "Characters", NULL, &m_nBodies },
			{ "CharacterRounding", &m_fBodyRound, NULL },
			{ "CharacterDistance", &m_fBodyDistance, NULL },
			{ "CharacterShine", &m_fBodyShine, NULL },
			{ "CloakPhysics", NULL, &m_nCloaks },
			{ "Leaves", NULL, &m_nLeaves },
			{ "TreeModels", NULL, &m_nTreeModels },
			{ "LeafLight", &m_fLeafLight, NULL },
			{ "LeafWind", &m_fLeafWind, NULL },
			{ "LeafFullness", &m_fLeafFull, NULL },
			{ "LeafDistance", &m_fLeafDistance, NULL },
			{ "Water", NULL, &m_nWater },
			{ "WaterWaves", &m_fWaterWaves, NULL },
			{ "WaterClarity", &m_fWaterClarity, NULL },
			{ "WaterReflection", &m_fWaterMirror, NULL },
			{ "WaterFoam", &m_fWaterFoam, NULL }};

		char vLINE[256];
		while(fgets( vLINE, sizeof(vLINE), pFILE))
		{
			char *pVALUE = strchr( vLINE, '=');
			if( !pVALUE || vLINE[0] == ';' )
				continue;
			*pVALUE++ = 0;

			for( size_t i=0; i<sizeof(vKEY) / sizeof(vKEY[0]); i++)
				if(!_stricmp( vLINE, vKEY[i].m_pName))
				{
					if(vKEY[i].m_pFloat)
						*vKEY[i].m_pFloat = FLOAT(atof(pVALUE));
					else
						*vKEY[i].m_pInt = atoi(pVALUE);
				}
		}
		fclose(pFILE);

		m_fScale = Limit( m_fScale, 50.0f, 200.0f);
		m_fSpellEffects = Limit( m_fSpellEffects, 0.f, 1.5f);
		m_fSpellRefraction = Limit( m_fSpellRefraction, 0.f, 1.f);
		m_fAORadius = Limit( m_fAORadius, 0.05f, 10.0f);
		m_fShadowDistance = Limit( m_fShadowDistance, 30.0f, 400.0f);
		m_fRockHeight = Limit( m_fRockHeight, 0.1f, 3.0f);
		m_fRockDistance = Limit( m_fRockDistance, 20.0f, 220.0f);
		m_fSolidRound = Limit( m_fSolidRound, 0.0f, 1.5f);
		m_fSolidDepth = Limit( m_fSolidDepth, 0.0f, 4.0f);
		m_fSolidDistance = Limit( m_fSolidDistance, 5.0f, 100.0f);
		m_fBodyRound = Limit( m_fBodyRound, 0.0f, 1.5f);
		m_fBodyDistance = Limit( m_fBodyDistance, 5.0f, 100.0f);
		m_fBodyShine = Limit( m_fBodyShine, 0.0f, 2.0f);
		m_fLeafLight = Limit( m_fLeafLight, 0.0f, 1.0f);
		m_fLeafWind = Limit( m_fLeafWind, 0.0f, 2.0f);
		m_fLeafFull = Limit( m_fLeafFull, 0.0f, 1.0f);
		m_fLeafDistance = Limit( m_fLeafDistance, 5.0f, 150.0f);
		m_fWaterWaves = Limit( m_fWaterWaves, 0.0f, 3.0f);
		m_fWaterClarity = Limit( m_fWaterClarity, 0.1f, 10.0f);
		m_fWaterMirror = Limit( m_fWaterMirror, 0.0f, 1.5f);
		m_fWaterFoam = Limit( m_fWaterFoam, 0.0f, 1.0f);
		m_fSharpen = Limit( m_fSharpen, 0.0f, 1.0f);
		m_fTone = Limit( m_fTone, 0.0f, 1.5f);
		m_fBounce = Limit( m_fBounce, 0.0f, 3.0f);
		m_fParallax = Limit( m_fParallax, 0.0f, 0.5f);
		m_fGroundShadow = Limit( m_fGroundShadow, 0.0f, 1.0f);
		m_fBuildingDepth = Limit( m_fBuildingDepth, 0.0f, 0.3f);
		m_fGroundBlend = Limit( m_fGroundBlend, 0.0f, 1.0f);
		m_fCoverDensity = Limit( m_fCoverDensity, 0.0f, 3.0f);
		m_fCoverSize = Limit( m_fCoverSize, 0.2f, 3.0f);
		m_fCoverDistance = Limit( m_fCoverDistance, 5.0f, 80.0f);
		m_fFallFoam = Limit( m_fFallFoam, 0.0f, 1.0f);
		m_fMist = Limit( m_fMist, 0.0f, 5.0f);
		m_fMistHeight = Limit( m_fMistHeight, 0.5f, 60.0f);
		m_fMistClear = Limit( m_fMistClear, 0.0f, 150.0f);
		m_fMistTown = Limit( m_fMistTown, 0.0f, 1.0f);
		m_fMistFall = Limit( m_fMistFall, 0.0f, 3.0f);
		m_fSand = Limit( m_fSand, 0.0f, 3.0f);
		m_fShafts = Limit( m_fShafts, 0.0f, 5.0f);
		m_fRim = Limit( m_fRim, 0.0f, 2.0f);
		m_fRockRim = Limit( m_fRockRim, 0.0f, 2.0f);
		m_fMipBias = Limit( m_fMipBias, -2.0f, 1.0f);
		m_fGrassDensity = Limit( m_fGrassDensity, 0.0f, 12.0f);
		m_fGrassDistance = Limit( m_fGrassDistance, 10.0f, 120.0f);
	}

	static FLOAT Limit( FLOAT f, FLOAT fMin, FLOAT fMax) { return f < fMin ? fMin : f > fMax ? fMax : f; }
};


class CTPostFX
{
public:
	enum { TUFT_BLADES = 6, GRASS_NEAR = 16 };
	enum { GROUND_SIZE = 64 };		// tiles along the ground map, as in CTachyonHUGEMAP::RenderGROUND
	enum { CASCADES = 2, SHADOW_SIZE = 2048, BLOOM_LEVELS = 5, MAX_BONES = 256 };

	// Opens the next view of the frame on a target of this size.
	typedef std::function<bgfx::ViewId( bgfx::FrameBufferHandle hTarget, UINT nX, UINT nY, UINT nWidth, UINT nHeight)> NEXTVIEW;

	// Whether the effects are wanted. Looks for a changed settings file twice a second.
	BOOL IsWanted()
	{
		DWORD dwNow = GetTickCount();

		if( !m_dwPoll || dwNow - m_dwPoll > 500 )
		{
			struct stat vSTAT;
			const char *pFILE = getenv("TCLIENT_GRAPHICS_INI");		// another one for tests
			if(!pFILE)
				pFILE = "GraphicsPoC.ini";
			time_t nTime = stat( pFILE, &vSTAT) ? 0 : vSTAT.st_mtime;

			if( !m_dwPoll || nTime != m_nTime )
			{
				m_nTime = nTime;
				m_vOPT.Load(pFILE);
				m_bOn = m_vOPT.m_nEnabled != 0;
			}
			m_dwPoll = dwNow | 1;
		}

		return m_bOn;
	}

	void Toggle() { IsWanted(); m_bOn = !m_bOn; }

	// Starts the world picture. FALSE when this GPU can not do it.
	BOOL Begin( const TWORLDFX& vWORLD, UINT nWidth, UINT nHeight, const NEXTVIEW& vNEXT)
	{
		FLOAT fScale = m_vOPT.m_fScale * 0.01f;
		m_nOutWidth = nWidth;
		m_nOutHeight = nHeight;
		nWidth = TMin( UINT(nWidth * fScale + 0.5f), 8192U);
		nHeight = TMin( UINT(nHeight * fScale + 0.5f), 8192U);
		if( !Init() || !Resize( nWidth, nHeight) )
			return FALSE;

		m_vWORLD = vWORLD;
		m_bShadow = vWORLD.m_bSun && m_vOPT.m_nShadows && m_vOPT.m_fShadow > 0.0f;
		m_vGRASS.clear();
		m_vCOVER.clear();
		m_bCopied = FALSE;

		LARGE_INTEGER vNow;
		LARGE_INTEGER vFreq;
		QueryPerformanceCounter(&vNow);
		QueryPerformanceFrequency(&vFreq);
		m_fTime = FLOAT(fmod( double(vNow.QuadPart) / double(vFreq.QuadPart), 3600.0));

		if(!D3DXMatrixInverse( &m_vINVVIEW, NULL, (const D3DXMATRIX *) &m_vWORLD.m_vVIEW))
			D3DXMatrixIdentity(&m_vINVVIEW);
		BeginSmooth(vNEXT);

		if(vWORLD.m_bSun)
			SetLight();
		else
			m_vSUN = D3DXVECTOR3( -0.30f, -0.86f, -0.41f);

		if(m_bShadow)
		{
			for( int i=0; i<(m_bFarNow ? CASCADES : 1); i++)
			{
				m_vSHADOWVIEW[i] = vNEXT( m_hShadowFB, i * SHADOW_SIZE, 0, SHADOW_SIZE, SHADOW_SIZE);
				bgfx::setViewClear( m_vSHADOWVIEW[i], BGFX_CLEAR_DEPTH, 0, 1.0f, 0);
				bgfx::setViewTransform( m_vSHADOWVIEW[i], &m_vLIGHTVIEW[i], &m_vLIGHTPROJ[i]);
				bgfx::touch(m_vSHADOWVIEW[i]);
			}
		}
		else
			m_bFarValid = FALSE;

		bgfx::ViewId nView = vNEXT( m_hWorldFB, 0, 0, nWidth, nHeight);
		bgfx::setViewClear( nView, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL, 0x000000FF, 1.0f, 0);
		bgfx::touch(nView);

		return TRUE;
	}

	struct TSHADOWDRAW
	{
		const D3DMATRIX *m_pWORLD;
		UINT m_nWorld;
		FLOAT m_fBlend;
		FLOAT m_fWeights;
		bool m_bB4;
		bool m_bTex;
		const D3DMATRIX *m_pTexMatrix;		// NULL without one
		bgfx::TextureHandle m_hTexture;
		FLOAT m_fAlphaRef;
		uint64_t m_dwPrimitive;				// BGFX_STATE_PT_*
		FLOAT m_vWIND[4];					// leaf_wind.sh, 0 without
		D3DXVECTOR3 m_vMOVE;				// added to every world matrix
	};

	// Submits the vertices and indices bound in bgfx into the shadow map. They stay bound.
	void SubmitShadow( const TSHADOWDRAW& vDRAW)
	{
		int nFirst = 0;
		const D3DMATRIX& m = vDRAW.m_pWORLD[0];

		// Far from the near cascade. Not for geometry given in world coordinates.
		if( !vDRAW.m_bB4 && (m._41 != 0.0f || m._43 != 0.0f) )
		{
			FLOAT fX = m._41 - m_vCENTER[0].x;
			FLOAT fZ = m._43 - m_vCENTER[0].z;

			if( fX * fX + fZ * fZ > (m_vHALF[0] * 1.5f + 60.0f) * (m_vHALF[0] * 1.5f + 60.0f) )
				nFirst = 1;

			// With a far view many objects lie outside of the far one too.
			fX = m._41 - m_vCENTER[1].x;
			fZ = m._43 - m_vCENTER[1].z;
			if( nFirst && (!m_bFarNow || fX * fX + fZ * fZ > (m_vHALF[1] * 1.5f + 60.0f) * (m_vHALF[1] * 1.5f + 60.0f)) )
				return;
		}

		// The world matrices are sent each time: the views run one after the other, so what
		// the draw before sent for another view is not there.
		static FLOAT vWORLD[MAX_BONES * 12];
		UINT nWorld = vDRAW.m_nWorld < UINT(MAX_BONES) ? vDRAW.m_nWorld : UINT(MAX_BONES);

		for( UINT i=0; i<nWorld; i++)
		{
			Rows( vDRAW.m_pWORLD[i], &vWORLD[i * 12], 3);
			vWORLD[i * 12 + 3] += vDRAW.m_vMOVE.x;
			vWORLD[i * 12 + 7] += vDRAW.m_vMOVE.y;
			vWORLD[i * 12 + 11] += vDRAW.m_vMOVE.z;
		}

		for( int i=nFirst; i<(m_bFarNow ? CASCADES : 1); i++)
		{
			FLOAT vVS[8] = { vDRAW.m_fBlend, vDRAW.m_fWeights, 0.0f, 0.0f, vDRAW.m_vWIND[0], vDRAW.m_vWIND[1], vDRAW.m_vWIND[2], vDRAW.m_vWIND[3] };
			FLOAT vTEX[12] = { 0.0f };
			FLOAT vPS[4] = { bgfx::isValid(vDRAW.m_hTexture) ? 1.0f : 0.0f, vDRAW.m_fAlphaRef, 0.0f, 0.0f };

			if(vDRAW.m_pTexMatrix)
			{
				Rows( *vDRAW.m_pTexMatrix, vTEX, 2);
				vTEX[8] = 1.0f;
			}

			bgfx::setUniform( m_hSWORLD, vWORLD, uint16_t(nWorld * 3));
			bgfx::setUniform( m_hSVS, vVS, 2);
			bgfx::setUniform( m_hSTEX, vTEX, 3);
			bgfx::setUniform( m_hSPS, vPS);

			if(bgfx::isValid(vDRAW.m_hTexture))
				bgfx::setTexture( 0, m_hSTEXTURE, vDRAW.m_hTexture, BGFX_SAMPLER_MIP_POINT);

			bgfx::setState( BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS | vDRAW.m_dwPrimitive);
			bgfx::submit( m_vSHADOWVIEW[i], m_vSHADOWPROGRAM[(vDRAW.m_bB4 ? 2 : 0) + (vDRAW.m_bTex ? 1 : 0)], 0, BGFX_DISCARD_STATE | BGFX_DISCARD_BINDINGS);
		}
	}

	// Darkens what is drawn so far.
	void Shade( FLOAT fFogMode, FLOAT fFogStart, FLOAT fFogEnd, FLOAT fFogDensity, const NEXTVIEW& vNEXT)
	{
		const D3DMATRIX& p = m_vWORLD.m_vPROJ;
		FLOAT *c = m_vCAM;
		Set( &c[0], p._11, p._22, p._33, p._43);
		Rows( m_vINVVIEW, &c[4], 3);
		Set( &c[16], FLOAT(m_nWidth), FLOAT(m_nHeight), 1.0f / m_nWidth, 1.0f / m_nHeight);
		Set( &c[20], fFogMode, fFogStart, fFogEnd, fFogDensity);

		SetTone();

		if( m_vOPT.m_fAO > 0.0f || m_vOPT.m_fTone > 0.0f )
		{
			FLOAT vAO[4] = { m_vOPT.m_fAORadius, 1.0f, m_vOPT.m_fTone > 0.0f ? m_vOPT.m_fBounce : 0.0f, 0.0f };

			bgfx::setUniform( m_hAO, vAO);
			bgfx::setUniform( m_hCAM, m_vCAM, 6);
			bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
			bgfx::setTexture( 1, m_hSCOLOR, m_hColor, POINT_CLAMP);
			Pass( vNEXT( m_hAOFB, 0, 0, m_nWidth / 2, m_nHeight / 2), m_hAOPROGRAM, BGFX_STATE_WRITE_RGB);
		}

		FLOAT *vAPPLY = m_vAPPLY;
		FLOAT *vLIGHT = m_vLIGHTROW;
		ZeroMemory( m_vLIGHTROW, sizeof(m_vLIGHTROW));

		FLOAT fHalf0 = m_bShadow ? m_vHALF[0] : 1.0f;
		FLOAT fHalf1 = m_bShadow ? m_vHALF[1] : 1.0f;

		Set( &vAPPLY[0], m_vOPT.m_fAO, m_bShadow ? m_vOPT.m_fShadow : 0.0f, fHalf1 * 0.75f, fHalf1 * 0.95f);
		Set( &vAPPLY[4], -m_vSUN.x, -m_vSUN.y, -m_vSUN.z, 1.0f / SHADOW_SIZE);
		Set( &vAPPLY[8], 0.10f, 0.14f, 0.24f, m_vOPT.m_fShadowSoftness * SHADOW_SIZE / (2.0f * fHalf0));
		Set( &vAPPLY[12], m_vCENTER[1].x, m_vCENTER[1].y, m_vCENTER[1].z, fHalf0);
		Set( &vAPPLY[16], fHalf1, 0.0f, 0.0f, 0.0f);

		if(m_bShadow)
			for( int i=0; i<CASCADES; i++)
				Rows( m_vLIGHTVIEW[i] * m_vLIGHTPROJ[i], &vLIGHT[i * 12], 3);

		bgfx::setUniform( m_hAPPLY, vAPPLY, 5);
		bgfx::setUniform( m_hLIGHT, vLIGHT, 6);
		bgfx::setUniform( m_hCAM, m_vCAM, 6);
		bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSAO, m_hAOTex, POINT_CLAMP);
		bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
		bgfx::setTexture( 3, m_hSBOUNCE, m_hBounceTex, POINT_CLAMP);
		bgfx::setUniform( m_hTONE, m_vTONE, 3);

		// Debug 1 shows the darkening alone.
		uint64_t dwBlend = m_vOPT.m_nDebug == 1 ? 0 : BGFX_STATE_BLEND_FUNC( BGFX_STATE_BLEND_DST_COLOR, BGFX_STATE_BLEND_ZERO);
		Pass( vNEXT( m_hColorFB, 0, 0, m_nWidth, m_nHeight), m_hAPPLYPROGRAM, BGFX_STATE_WRITE_RGB | dwBlend);

		if( !m_vOPT.m_nDebug && (!m_vGRASS.empty() || !m_vCOVER.empty()) )
			DrawGrass( vAPPLY, vLIGHT, vNEXT);
	}

	void SetFogColor( D3DCOLOR dwCOLOR) { m_dwFogColor = dwCOLOR; }

	// What ffp_relief.sh does to a draw call. FALSE for nothing.
	BOOL GetRelief( BYTE bSurface, BOOL bSkin, BOOL bBuilding, D3DCOLOR dwLight, FLOAT *pOut)
	{
		BOOL bGrass = bSurface == TWORLDSURFACE_GRASS;
		FLOAT fRelief = bGrass ? m_vOPT.m_fRelief * 0.35f :
			bSurface == TWORLDSURFACE_TERRAIN ? m_vOPT.m_fRelief : m_vOPT.m_fObjectRelief * (bSkin ? 0.4f : 1.0f);

		if( fRelief <= 0.0f && m_vOPT.m_fDetail <= 0.0f && m_vOPT.m_fTextureSharp <= 0.0f )
			return FALSE;

		Set( &pOut[0], fRelief, bSurface == TWORLDSURFACE_TERRAIN ? m_vOPT.m_fParallax : bBuilding ? m_vOPT.m_fBuildingDepth : 0.0f, m_vOPT.m_fDetail * (bSkin || bGrass ? 0.5f : 1.0f), m_vOPT.m_fTextureSharp);
		Set( &pOut[4], -m_vSUN.x, -m_vSUN.y, -m_vSUN.z, m_vOPT.m_fMipBias + TMin( log2f( FLOAT(m_nWidth) / m_nOutWidth), 0.0f));
		Set( &pOut[8], 40.0f, 0.0f, bSkin ? m_vOPT.m_fRim * (m_vWORLD.m_bSun ? 1.0f : 0.4f) : 0.0f, bSkin && m_vOPT.m_nBodies ? m_vOPT.m_fBodyShine : 0.0f);
		// Bodies: the horizon and the sky as metal mirrors them. For leaves these are set anew.
		FLOAT fTone = TMin( m_vOPT.m_fTone, 1.0f);
		Set( &pOut[12], 0.95f + (m_vAREA.x - 0.95f) * fTone, 0.97f + (m_vAREA.y - 0.97f) * fTone, 0.98f + (m_vAREA.z - 0.98f) * fTone, 1.0f);
		Set( &pOut[16], 0.42f * (1.0f + (m_vAREA.x - 1.0f) * fTone * 0.6f), 0.55f * (1.0f + (m_vAREA.y - 1.0f) * fTone * 0.6f), 0.78f * (1.0f + (m_vAREA.z - 1.0f) * fTone * 0.6f), 0.0f);

		// Characters stand on the ground, they do not grow out of it.
		FLOAT vLIGHT[4];
		Color( dwLight, vLIGHT);
		BOOL bGround = bSurface == TWORLDSURFACE_OBJECT && !bSkin && m_fGroundTile > 0.0f && GetTickCount() - m_dwGround < 500;
		Set( &pOut[20], m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43, bGround ? m_vOPT.m_fGroundBlend : 0.0f);
		Set( &pOut[24], m_fGroundTile > 0.0f ? 1.0f / m_fGroundTile : 1.0f, 1.0f / GROUND_SIZE,
			vLIGHT[0] * 0.3f + vLIGHT[1] * 0.59f + vLIGHT[2] * 0.11f, m_vWORLD.m_bSun ? m_vOPT.m_fGroundShadow : 0.0f);

		return TRUE;
	}

	// The map of the ground around the camera for ffp_relief.sh. GetGround is a number that
	// changes when the map is new and empty, 0 when none is wanted.
	DWORD GetGround()
	{
		if( m_vOPT.m_fGroundBlend <= 0.0f || !bgfx::isValid(m_hGround) )
			return 0;

		m_dwGround = GetTickCount();
		return m_dwGroundID;
	}

	// 8 x 8 corners from corner nX, nZ on: color and height.
	void SetGround( int nX, int nZ, const FLOAT *pDATA, FLOAT fTile)
	{
		m_fGroundTile = fTile;

		// What the ground here is like: the mist over sand is dust.
		FLOAT vSUM[3] = { 0.0f, 0.0f, 0.0f };
		for( int i=0; i<64; i++)
			for( int j=0; j<3; j++)
				vSUM[j] += pDATA[i * 4 + j] / 64.0f;
		for( int j=0; j<3; j++)
			m_vSOIL[j] += (vSUM[j] - m_vSOIL[j]) * 0.04f;

		bgfx::updateTexture2D( m_hGround, 0, 0, uint16_t(nX % GROUND_SIZE), uint16_t(nZ % GROUND_SIZE), 8, 8, bgfx::copy( pDATA, 8 * 8 * 16));
	}

	bgfx::TextureHandle GetGroundMap() { return m_hGround; }

	// A waterfall, with the vertices and indices bound in bgfx, into a view on GetColorFB.
	// pSCALE: world units per unit of u and v, whether it falls along v, the direction;
	// then the height of its top and its foot, and its two sides, across; the middle of its foot
	// and half its width.
	void DrawFall( bgfx::ViewId nView, const D3DMATRIX& mWORLD, const FLOAT *pSCALE, bgfx::TextureHandle hTexture, D3DCOLOR dwLight)
	{
		FLOAT vWORLD[12];
		FLOAT vVP[16];
		FLOAT vFALL[20];
		FLOAT vLIGHT[4];

		// Spray at its foot. The sheets of one waterfall make one cloud.
		D3DXVECTOR3 vFOOT( pSCALE[8], pSCALE[9], pSCALE[10]);
		FLOAT fRadius = TPOSTFXOPTION::Limit( 3.0f + pSCALE[11] * 0.9f + (pSCALE[4] - pSCALE[5]) * 0.12f, 4.0f, 22.0f);
		BOOL bKnown = FALSE;
		for( TSPRAY& s : m_vSPRAY)
		{
			D3DXVECTOR3 vTO = s.m_vPOS - vFOOT;
			if( D3DXVec3Length(&vTO) < TPOSTFXOPTION::Limit( s.m_fRadius, 8.0f, 22.0f) )
			{
				s.m_dwSeen = GetTickCount();
				bKnown = TRUE;
				break;
			}
		}
		if(!bKnown)
		{
			TSPRAY s = { vFOOT, fRadius, 0.0f, GetTickCount(), pSCALE[4], 1.0e6f };
			m_vSPRAY.push_back(s);
		}

		D3DXMATRIX mVP = *(const D3DXMATRIX *) &m_vWORLD.m_vVIEW * *(const D3DXMATRIX *) &m_vWORLD.m_vPROJ;

		Color( dwLight, vLIGHT);
		Rows( mWORLD, vWORLD, 3);
		Rows( mVP, vVP, 4);
		Set( &vFALL[0], m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43, m_fTime);
		Set( &vFALL[4], pSCALE[0], pSCALE[1], pSCALE[2], pSCALE[3]);
		Set( &vFALL[8], pSCALE[4], pSCALE[5], TPOSTFXOPTION::Limit( vLIGHT[0] * 0.3f + vLIGHT[1] * 0.59f + vLIGHT[2] * 0.11f, 0.15f, 1.0f), m_vOPT.m_fFallFoam);
		Color( m_dwFogColor, &vFALL[12]);
		Set( &vFALL[16], pSCALE[6], pSCALE[7], 0.0f, 0.0f);
		vFALL[15] = m_vWORLD.m_bSun ? 1.0f : 0.0f;

		bgfx::setUniform( m_hWWORLD, vWORLD, 3);
		bgfx::setUniform( m_hWVP, vVP, 4);
		bgfx::setUniform( m_hWFALL, vFALL, 5);
		bgfx::setUniform( m_hCAM, m_vCAM, 6);
		bgfx::setUniform( m_hAPPLY, m_vAPPLY, 5);
		bgfx::setUniform( m_hLIGHT, m_vLIGHTROW, 6);
		bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSTEXTURE, hTexture);
		bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
		bgfx::setTexture( 3, m_hSNOISE, m_hNoise);
		bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ALPHA);
		bgfx::submit( nView, m_hFALLPROGRAM);
	}

	// The map of the lie of the land for the mist, like GetGround and SetGround.
	DWORD GetMistMap()
	{
		return m_vOPT.m_nMist && m_vWORLD.m_bSun && bgfx::isValid(m_hMistMap) ? m_dwGroundID : 0;
	}

	void SetMistMap( int nX, int nZ, const FLOAT *pDATA)
	{
		bgfx::updateTexture2D( m_hMistMap, 0, 0, 0, 0, TMIST_SIZE, TMIST_SIZE, bgfx::copy( pDATA, TMIST_SIZE * TMIST_SIZE * 16));
		m_vMISTFROM[0] = FLOAT(nX);
		m_vMISTFROM[1] = FLOAT(nZ);
		m_bMistMap = TRUE;
	}

	// The air over all that is drawn so far. FALSE for none.
	BOOL Mist( D3DCOLOR dwLight, const NEXTVIEW& vNEXT)
	{
		// The town begins and ends slowly.
		FLOAT fStep = TPOSTFXOPTION::Limit( m_fTime - m_fMistTime, 0.0f, 0.1f) * 0.4f;
		m_fMistTime = m_fTime;
		m_fTown = TPOSTFXOPTION::Limit( m_fTown + (m_vWORLD.m_bTown ? fStep : -fStep), 0.0f, 1.0f);
		m_fSand += TPOSTFXOPTION::Limit( m_vWORLD.m_fSand - m_fSand, -fStep, fStep);

		// The spray stays for a while when its waterfall is out of view.
		DWORD dwNow = GetTickCount();
		for( size_t i=0; i<m_vSPRAY.size(); )
		{
			TSPRAY& s = m_vSPRAY[i];
			s.m_fStrength = TPOSTFXOPTION::Limit( s.m_fStrength + (dwNow - s.m_dwSeen < 8000 ? fStep : -fStep) * 2.0f, 0.0f, 1.0f);
			if( s.m_fStrength <= 0.0f && dwNow - s.m_dwSeen > 8000 )
				m_vSPRAY.erase(m_vSPRAY.begin() + i);
			else
				i++;
		}

		if( !m_vOPT.m_nMist || !m_vWORLD.m_bSun || !m_bMistMap || m_vOPT.m_nDebug )
			return FALSE;

		// Its color is the one of the game's fog, in a desert also that of the sand.
		FLOAT vMIST[44] = { 0.0f };
		FLOAT vFOG[4];
		FLOAT vLIGHT[4];
		Color( m_dwFogColor, vFOG);
		Color( dwLight, vLIGHT);
		FLOAT fFog = Luma(vFOG);
		FLOAT fDay = TPOSTFXOPTION::Limit( Luma(vLIGHT) * 1.15f, 0.15f, 1.0f);
		FLOAT fSoil = Luma(m_vSOIL);
		FLOAT fDust = Smooth( 0.18f, 0.36f, (m_vSOIL[0] - m_vSOIL[2]) / (m_vSOIL[0] + 0.01f)) * Smooth( 0.30f, 0.50f, fSoil) * Smooth( -0.02f, 0.05f, m_vSOIL[0] - m_vSOIL[1]) * 0.65f;
		static const FLOAT vWARM[3] = { 1.10f, 0.98f, 0.80f };
		static const FLOAT vSANDY[3] = { 1.15f, 0.98f, 0.76f };
		FLOAT fSand = m_fSand * m_vOPT.m_fSand;
		FLOAT vSAND[3];
		fDust = TPOSTFXOPTION::Limit( fDust + m_fSand * 0.7f, 0.0f, 0.85f);
		FLOAT fClear = TPOSTFXOPTION::Limit( m_vWORLD.m_fFog, 0.0f, 1.0f);
		FLOAT fScale = m_vWORLD.m_fFog * m_vOPT.m_fMist * (1.0f + (m_vOPT.m_fMistTown - 1.0f) * m_fTown);

		Set( &vMIST[0], 0.012f * fScale, 0.0060f * fClear * m_vOPT.m_fShafts * (0.5f + 0.5f * (1.0f - m_fTown)), 250.0f, m_vOPT.m_fMistClear + 0.01f);
		for( int i=0; i<3; i++)
		{
			FLOAT fTone = m_vSOIL[i] / (fSoil + 0.01f);
			fTone += (vSANDY[i] - fTone) * m_fSand * 0.7f;
			FLOAT c = vFOG[i] * (1.0f - fDust) + fTone * fFog * fDust;
			vSAND[i] = fTone * 0.66f * fDay;
			vMIST[4 + i] = c * 0.80f * (0.4f + 0.6f * fDay);
			vMIST[8 + i] = (c * 0.5f + fFog * vWARM[i] * 0.5f) * 0.55f * fDay;
		}
		vMIST[7] = m_fTime;
		vMIST[11] = m_bShadow ? 1.0f : 0.0f;
		Set( &vMIST[12], m_vMISTFROM[0], m_vMISTFROM[1], 1.0f / (TMIST_SIZE * TMIST_STEP), m_vOPT.m_fMistHeight * (1.0f + fDust));

		// Sand in the wind.
		static const FLOAT vWIND[2] = { 0.83f, 0.558f };
		Set( &vMIST[36], 0.16f * fClear * fSand, 0.0032f * fClear * fSand, vWIND[0], vWIND[1]);
		Set( &vMIST[40], vSAND[0], vSAND[1], vSAND[2], 7.0f);

		// The four nearest waterfalls.
		D3DXVECTOR3 vCAM = GetCamera();
		std::sort( m_vSPRAY.begin(), m_vSPRAY.end(), [&vCAM]( const TSPRAY& a, const TSPRAY& b)
		{
			D3DXVECTOR3 vA = a.m_vPOS - vCAM;
			D3DXVECTOR3 vB = b.m_vPOS - vCAM;
			return D3DXVec3LengthSq(&vA) < D3DXVec3LengthSq(&vB);
		});
		for( size_t i=0; i<4 && i<m_vSPRAY.size(); i++)
		{
			const TSPRAY& s = m_vSPRAY[i];
			Set( &vMIST[16 + i * 4], s.m_vPOS.x, s.m_fWater < s.m_fTop ? s.m_fWater : s.m_vPOS.y, s.m_vPOS.z, s.m_fRadius);
			vMIST[32 + i] = s.m_fStrength * m_vOPT.m_fMistFall * 0.8f / (s.m_fRadius + 4.0f);
		}

		bgfx::setUniform( m_hMIST, vMIST, 11);
		bgfx::setUniform( m_hCAM, m_vCAM, 6);
		bgfx::setUniform( m_hAPPLY, m_vAPPLY, 5);
		bgfx::setUniform( m_hLIGHT, m_vLIGHTROW, 6);
		bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSMISTMAP, m_hMistMap, LINEAR_CLAMP);
		bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
		bgfx::setTexture( 3, m_hSNOISE, m_hNoise);
		Pass( vNEXT( m_hMistFB, 0, 0, m_nWidth / 2, m_nHeight / 2), m_hMISTPROGRAM, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);

		bgfx::setUniform( m_hMIST, vMIST, 11);
		bgfx::setUniform( m_hCAM, m_vCAM, 6);
		bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSCOLOR, m_hMistTex, POINT_CLAMP);
		Pass( vNEXT( m_hColorFB, 0, 0, m_nWidth, m_nHeight), m_hMISTUPPROGRAM, BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_FUNC( BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_SRC_ALPHA));

		if( fSand > 0.01f )
		{
			bgfx::ViewId nView = vNEXT( m_hColorFB, 0, 0, m_nWidth, m_nHeight);
			bgfx::setViewTransform( nView, &m_vWORLD.m_vVIEW, &m_vWORLD.m_vPROJ);

			FLOAT vGRAIN[16];
			Set( &vGRAIN[0], vCAM.x, vCAM.y, vCAM.z, m_fTime);
			Set( &vGRAIN[4], vWIND[0], vWIND[1], 8.0f, fSand);
			Set( &vGRAIN[8], vSAND[0] * 1.22f, vSAND[1] * 1.22f, vSAND[2] * 1.22f, 0.6f / (m_vWORLD.m_vPROJ._22 * m_nHeight));
			Set( &vGRAIN[12], m_vMISTFROM[0], m_vMISTFROM[1], 1.0f / (TMIST_SIZE * TMIST_STEP), 44.0f);

			bgfx::setUniform( m_hSAND, vGRAIN, 4);
			bgfx::setUniform( m_hCAM, m_vCAM, 6);
			bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
			bgfx::setTexture( 1, m_hSMISTMAP, m_hMistMap, LINEAR_CLAMP);
			bgfx::setVertexBuffer( 0, m_hSandVB);
			bgfx::setIndexBuffer( m_hSandIB, 0, UINT(SAND_GRAINS * TPOSTFXOPTION::Limit( fSand / 3.0f + 0.2f, 0.0f, 1.0f)) * 6);
			bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ALPHA);
			bgfx::submit( nView, m_hSANDPROGRAM);
		}

		return TRUE;
	}

	FLOAT GetTime() { return m_fTime; }
	const D3DXVECTOR3& GetSun() { return m_vSUN; }
	BOOL HasSun() { return m_vWORLD.m_bSun; }

	// Water over the darkened world, with the vertices and indices bound in bgfx. The first of
	// a frame copies the picture to look through and to mirror. The view has to be on
	// GetColorFB: water reads the depth, so it can not test against it.
	void DrawWater( bgfx::ViewId nView, const D3DMATRIX& mWORLD, const FLOAT *pCOLOR, D3DCOLOR dwLight)
	{
		if(!m_bCopied)
		{
			bgfx::TextureRegion vTO;
			bgfx::TextureRegion vFROM;
			vTO.init(m_hCopy);
			vFROM.init(m_hColor);
			bgfx::blit( nView, vTO, vFROM);
			m_bCopied = TRUE;
		}

		FLOAT vWORLD[12];
		FLOAT vVP[16];
		FLOAT vWATER[16];
		FLOAT vLIGHT[4];

		// The nearest water above the foot of a waterfall is what it falls into.
		for( TSPRAY& s : m_vSPRAY)
		{
			FLOAT fX = mWORLD._41 - s.m_vPOS.x;
			FLOAT fZ = mWORLD._43 - s.m_vPOS.z;
			if( mWORLD._42 > s.m_vPOS.y && mWORLD._42 < s.m_fWater && fX * fX + fZ * fZ < 130.0f * 130.0f )
				s.m_fWater = mWORLD._42;
		}

		D3DXMATRIX mVP = *(const D3DXMATRIX *) &m_vWORLD.m_vVIEW * *(const D3DXMATRIX *) &m_vWORLD.m_vPROJ;

		// The hue of the game's water, as dark as deep water is.
		FLOAT fLuma = pCOLOR[0] * 0.3f + pCOLOR[1] * 0.59f + pCOLOR[2] * 0.11f;
		FLOAT fScale = 0.15f / (fLuma > 0.03f ? fLuma : 0.03f);
		static const FLOAT vDEEP[3] = { 0.035f, 0.150f, 0.165f };

		Color( dwLight, vLIGHT);
		Rows( mWORLD, vWORLD, 3);
		Rows( mVP, vVP, 4);
		Set( &vWATER[0], m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43, m_fTime);
		for( int i=0; i<3; i++)
			vWATER[4 + i] = TPOSTFXOPTION::Limit( pCOLOR[i] * fScale, 0.0f, 0.4f) * 0.45f + vDEEP[i] * 0.55f;
		vWATER[7] = 0.42f / m_vOPT.m_fWaterClarity;
		Set( &vWATER[8], m_vOPT.m_fWaterWaves, m_vOPT.m_fWaterMirror, m_vOPT.m_fWaterFoam,
			TPOSTFXOPTION::Limit( vLIGHT[0] * 0.3f + vLIGHT[1] * 0.59f + vLIGHT[2] * 0.11f, 0.15f, 1.0f));
		Color( m_dwFogColor, &vWATER[12]);
		vWATER[15] = m_vWORLD.m_bSun ? 1.0f : 0.0f;

		bgfx::setUniform( m_hWWORLD, vWORLD, 3);
		bgfx::setUniform( m_hWVP, vVP, 4);
		bgfx::setUniform( m_hWWATER, vWATER, 4);
		bgfx::setUniform( m_hCAM, m_vCAM, 6);
		bgfx::setUniform( m_hAPPLY, m_vAPPLY, 5);
		bgfx::setUniform( m_hLIGHT, m_vLIGHTROW, 6);
		bgfx::setTexture( 0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSCOLOR, m_hCopy, LINEAR_CLAMP);
		bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
		bgfx::setTexture( 3, m_hSNOISE, m_hNoise);
		bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ALPHA);
		bgfx::submit( nView, m_hWATERPROGRAM);
	}

	bgfx::FrameBufferHandle GetColorFB() { return m_hColorFB; }
	bgfx::TextureHandle GetNoise() { return m_hNoise; }
	// Moves a projection by the offset of this picture.
	void Jitter( D3DXMATRIX *pPROJ)
	{
		if( m_bSmooth && pPROJ->_34 == 1.0f )
		{
			pPROJ->_31 += 2.0f * m_vOFFSET[0] / m_nWidth;
			pPROJ->_32 -= 2.0f * m_vOFFSET[1] / m_nHeight;
		}
	}

	BOOL IsSmooth() { return m_bSmooth; }
	UINT GetWidth() { return m_nWidth; }
	UINT GetHeight() { return m_nHeight; }

	// A rectangle of the screen in the world picture.
	void ScaleRect( D3DVIEWPORT9 *pRECT)
	{
		UINT nX = pRECT->X * m_nWidth / m_nOutWidth;
		UINT nY = pRECT->Y * m_nHeight / m_nOutHeight;
		pRECT->Width = (pRECT->X + pRECT->Width) * m_nWidth / m_nOutWidth - nX;
		pRECT->Height = (pRECT->Y + pRECT->Height) * m_nHeight / m_nOutHeight - nY;
		pRECT->X = nX;
		pRECT->Y = nY;
	}

	// Submits the vertices and indices bound in bgfx into the motion picture: pOLD are the
	// world matrices of the picture before. They stay bound.
	void SubmitMotion( const TSHADOWDRAW& vDRAW, const D3DMATRIX *pOLD)
	{
		static FLOAT vNOW[MAX_BONES * 12];
		static FLOAT vOLD[MAX_BONES * 12];
		UINT nWorld = TMin( vDRAW.m_nWorld, UINT(MAX_BONES));
		FLOAT vVS[8] = { vDRAW.m_fBlend, vDRAW.m_fWeights };
		FLOAT vTEX[12] = { 0.0f };
		FLOAT vPS[4] = { bgfx::isValid(vDRAW.m_hTexture) ? 1.0f : 0.0f, vDRAW.m_fAlphaRef, 0.0f, 0.0f };

		for( UINT i=0; i<nWorld; i++)
		{
			Rows( vDRAW.m_pWORLD[i], &vNOW[i * 12], 3);
			Rows( pOLD[i], &vOLD[i * 12], 3);
		}
		if(vDRAW.m_pTexMatrix)
		{
			Rows( *vDRAW.m_pTexMatrix, vTEX, 2);
			vTEX[8] = 1.0f;
		}

		bgfx::setUniform( m_hSWORLD, vNOW, uint16_t(nWorld * 3));
		bgfx::setUniform( m_hMWORLD, vOLD, uint16_t(nWorld * 3));
		bgfx::setUniform( m_hMVIEW, m_vMOVEVIEW, 13);
		bgfx::setUniform( m_hSVS, vVS, 2);
		bgfx::setUniform( m_hSTEX, vTEX, 3);
		bgfx::setUniform( m_hSPS, vPS);
		if(bgfx::isValid(vDRAW.m_hTexture))
			bgfx::setTexture( 0, m_hSTEXTURE, vDRAW.m_hTexture, BGFX_SAMPLER_MIP_POINT);

		bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS | vDRAW.m_dwPrimitive);
		bgfx::submit( m_nMoveView, m_vMOVEPROGRAM[(vDRAW.m_bB4 ? 2 : 0) + (vDRAW.m_bTex ? 1 : 0)], 0, BGFX_DISCARD_STATE | BGFX_DISCARD_BINDINGS);
	}

	const D3DXVECTOR3 GetCamera() { return D3DXVECTOR3( m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43); }

	BOOL InView( const D3DXVECTOR3& vCENTER, FLOAT fRADIUS)
	{
		D3DXVECTOR3 vPOS;
		D3DXVec3TransformCoord( &vPOS, &vCENTER, (const D3DXMATRIX *) &m_vWORLD.m_vVIEW);
		const D3DMATRIX& p = m_vWORLD.m_vPROJ;

		return vPOS.z >= -fRADIUS &&
			(fabsf(vPOS.x) * p._11 - vPOS.z) <= fRADIUS * sqrtf( 1.0f + p._11 * p._11) &&
			(fabsf(vPOS.y) * p._22 - vPOS.z) <= fRADIUS * sqrtf( 1.0f + p._22 * p._22);
	}

	// A patch of rock (TGeoFX.h) into the open view of the world. pFOG: mode, start, end, density.
	void DrawRock( bgfx::ViewId nView, bgfx::VertexBufferHandle hVB, bgfx::IndexBufferHandle hIB, D3DCOLOR dwLight, D3DCOLOR dwFog, const FLOAT *pFOG)
	{
		FLOAT vVIEW[20];
		FLOAT vROCK[12];
		FLOAT vFOG[12];
		D3DXVECTOR3 vCAM = GetCamera();
		const D3DMATRIX& v = m_vWORLD.m_vVIEW;
		D3DXMATRIX vVP = *(const D3DXMATRIX *) &m_vWORLD.m_vVIEW * *(const D3DXMATRIX *) &m_vWORLD.m_vPROJ;

		Rows( vVP, vVIEW, 4);
		Set( &vVIEW[16], vCAM.x, vCAM.y, vCAM.z, 0.0f);
		Set( &vROCK[0], vCAM.x, vCAM.y, vCAM.z, m_vOPT.m_fRockDistance);
		Set( &vROCK[4], -m_vSUN.x, -m_vSUN.y, -m_vSUN.z, m_vOPT.m_fRockRim);
		Color( dwLight, &vROCK[8]);
		Color( dwFog, &vFOG[0]);
		vFOG[3] = pFOG[0];
		Set( &vFOG[4], pFOG[1], pFOG[2], pFOG[3], 0.0f);
		Set( &vFOG[8], v._13, v._23, v._33, v._43);

		bgfx::setUniform( m_hRVIEW, vVIEW, 5);
		bgfx::setUniform( m_hRROCK, vROCK, 3);
		bgfx::setUniform( m_hGFOG, vFOG, 3);
		bgfx::setTexture( 0, m_hSROCK, m_hRock);
		bgfx::setVertexBuffer( 0, hVB);
		bgfx::setIndexBuffer(hIB);
		bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL | BGFX_STATE_CULL_CCW | BGFX_STATE_BLEND_ALPHA);
		bgfx::submit( nView, m_hROCKPROGRAM, 0, BGFX_DISCARD_STATE | BGFX_DISCARD_BINDINGS);
	}

	BOOL GetGrassArea( D3DXVECTOR3 *pCENTER, FLOAT *pRADIUS, FLOAT *pDENSITY)
	{
		if( !m_vOPT.m_nGrass || m_vOPT.m_fGrassHeight <= 0.0f || m_vOPT.m_fGrassDensity <= 0.0f )
			return FALSE;

		*pCENTER = D3DXVECTOR3( m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43);
		*pRADIUS = m_vOPT.m_fGrassDistance;
		*pDENSITY = m_vOPT.m_fGrassDensity;

		return TRUE;
	}

	BOOL GetCoverArea( FLOAT *pRADIUS, FLOAT *pDENSITY)
	{
		if( !m_vOPT.m_nCover || m_vOPT.m_fCoverDensity <= 0.0f )
			return FALSE;

		*pRADIUS = m_vOPT.m_fCoverDistance;
		*pDENSITY = m_vOPT.m_fCoverDensity;
		return TRUE;
	}

	// nKind: TGROUNDCOVER, or -1 for grass.
	void AddGrass( int nKind, const TGRASSTUFT *pTUFT, UINT nCount, const D3DXVECTOR3& vCENTER, FLOAT fRADIUS, D3DCOLOR dwLight)
	{
		if( nKind < 0 && !m_vOPT.m_nGrass )
			return;

		D3DXVECTOR3 vPOS;
		D3DXVec3TransformCoord( &vPOS, &vCENTER, (const D3DXMATRIX *) &m_vWORLD.m_vVIEW);

		// Out of view: behind the camera or beyond a side of the picture.
		const D3DMATRIX& p = m_vWORLD.m_vPROJ;
		if( vPOS.z < -fRADIUS ||
			(fabsf(vPOS.x) * p._11 - vPOS.z) > fRADIUS * sqrtf( 1.0f + p._11 * p._11) ||
			(fabsf(vPOS.y) * p._22 - vPOS.z) > fRADIUS * sqrtf( 1.0f + p._22 * p._22) )
			return;

		// The tufts that shrink into the ground at this distance (post_grass_vs.sc) are left out.
		TGRASSDRAW vDRAW;
		vDRAW.m_fDist = D3DXVec3Length(&vPOS) - fRADIUS;
		if( vDRAW.m_fDist < 0.0f )
			vDRAW.m_fDist = 0.0f;

		vDRAW.m_nKind = nKind;
		FLOAT fRank = (1.0f - vDRAW.m_fDist / (nKind < 0 ? m_vOPT.m_fGrassDistance : m_vOPT.m_fCoverDistance)) * 1.35f / 0.82f;
		UINT nEnd = nCount;

		if( fRank <= 0.0f )
			return;
		if( fRank < 1.0f )
		{
			UINT nStart = 0;
			while( nStart < nEnd )
			{
				UINT nMid = (nStart + nEnd) / 2;
				if( pTUFT[nMid].m_fRank < fRank )
					nStart = nMid + 1;
				else
					nEnd = nMid;
			}
		}

		if(!nEnd)
			return;

		vDRAW.m_pTUFT = pTUFT;
		vDRAW.m_nCount = nEnd;
		(nKind < 0 ? m_vGRASS : m_vCOVER).push_back(vDRAW);
		m_dwGrassLight = dwLight;
	}

	// Brings the finished world picture and its depth to the back buffer.
	void End( const NEXTVIEW& vNEXT)
	{
		SpellFX::shown() = m_bSpellBook && m_vOPT.m_fSpellEffects > 0.f && !m_vOPT.m_nDebug;
		DrawSpells(vNEXT);
		bgfx::FrameBufferHandle hScreen = BGFX_INVALID_HANDLE;
		bgfx::TextureHandle hPicture = m_hColor;

		if(m_bSmooth)
		{
			// The camera may have been set again since the picture began.
			const D3DMATRIX& p = m_vWORLD.m_vPROJ;
			Set( &m_vCAM[0], p._11, p._22, p._33, p._43);
			Set( &m_vCAM[16], FLOAT(m_nWidth), FLOAT(m_nHeight), 1.0f / m_nWidth, 1.0f / m_nHeight);
			Set( &m_vTAA[16], m_vOFFSET[0], m_vOFFSET[1], 0.1f, m_bHistory ? 1.0f : 0.0f);

			bgfx::setUniform( m_hCAM, m_vCAM, 6);
			bgfx::setUniform( m_hTAA, m_vTAA, 5);
			bgfx::setTexture( 0, m_hSCOLOR, m_hColor, POINT_CLAMP);
			bgfx::setTexture( 1, m_hSDEPTH, m_hDepth, POINT_CLAMP);
			bgfx::setTexture( 2, m_hSHISTORY, m_vHISTORYTEX[m_nHistory ^ 1], LINEAR_CLAMP);
			bgfx::setTexture( 3, m_hSMOVE, m_hMoveTex, POINT_CLAMP);
			Pass( vNEXT( m_vHISTORYFB[m_nHistory], 0, 0, m_nWidth, m_nHeight), m_hTAAPROGRAM, BGFX_STATE_WRITE_RGB);
			hPicture = m_vHISTORYTEX[m_nHistory];
		}

		if( m_vOPT.m_fBloom > 0.0f )
		{
			for( int i=0; i<BLOOM_LEVELS; i++)
			{
				UINT nW = i ? Level( m_nWidth, i) : m_nWidth;
				UINT nH = i ? Level( m_nHeight, i) : m_nHeight;
				FLOAT v[4] = { 1.0f / nW, 1.0f / nH, i ? 0.0f : m_vOPT.m_fBloomThreshold * (1.0f + 0.4f * m_vOPT.m_fTone), 0.15f };

				bgfx::setUniform( m_hBLOOM, v);
				bgfx::setTexture( 0, m_hSCOLOR, i ? m_vBLOOMTEX[i - 1] : hPicture, LINEAR_CLAMP);
				Pass( vNEXT( m_vBLOOMFB[i], 0, 0, Level( m_nWidth, i + 1), Level( m_nHeight, i + 1)), m_hDOWNPROGRAM, BGFX_STATE_WRITE_RGB);
			}

			for( int i=BLOOM_LEVELS - 1; i>0; i--)
			{
				FLOAT v[4] = { 1.0f / Level( m_nWidth, i + 1), 1.0f / Level( m_nHeight, i + 1), 0.85f, 0.0f };

				bgfx::setUniform( m_hBLOOM, v);
				bgfx::setTexture( 0, m_hSCOLOR, m_vBLOOMTEX[i], LINEAR_CLAMP);
				Pass( vNEXT( m_vBLOOMFB[i - 1], 0, 0, Level( m_nWidth, i), Level( m_nHeight, i)), m_hUPPROGRAM, BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
			}
		}

		FLOAT vGRADE[8];
		Set( &vGRADE[0], m_vOPT.m_fBloom / BLOOM_LEVELS * 2.0f, m_vOPT.m_fExposure, m_vOPT.m_fContrast, m_vOPT.m_fSaturation);
		Set( &vGRADE[4], m_vOPT.m_fWarmth, 0.8f - 0.18f * TMin( m_vOPT.m_fTone, 1.0f), 0.0f, 0.0f);

		bgfx::setUniform( m_hGRADE, vGRADE, 2);
		bgfx::setTexture( 0, m_hSCOLOR, hPicture, POINT_CLAMP);
		bgfx::setTexture( 1, m_hSBLOOM, m_vBLOOMTEX[0], LINEAR_CLAMP);
		Pass( vNEXT( m_hGradeFB, 0, 0, m_nWidth, m_nHeight), m_hGRADEPROGRAM, BGFX_STATE_WRITE_RGB);

		FLOAT vFINAL[8] = { 1.0f / m_nWidth, 1.0f / m_nHeight, m_vOPT.m_nSmoothEdges == 1 ? 1.0f : m_bSmooth ? 0.75f : 0.0f, m_bSmooth ? TMin( m_vOPT.m_fSharpen + 0.35f, 1.0f) : m_vOPT.m_fSharpen, 1.0f / m_nOutWidth, 1.0f / m_nOutHeight, FLOAT(m_nWidth) / m_nOutWidth, 0.0f };
		bgfx::setUniform( m_hFINAL, vFINAL, 2);
		bgfx::setTexture( 0, m_hSCOLOR, m_hGradeTex, LINEAR_CLAMP);
		bgfx::setTexture( 1, m_hSDEPTH, m_hDepth, POINT_CLAMP);
		Pass( vNEXT( hScreen, 0, 0, m_nOutWidth, m_nOutHeight), m_hFINALPROGRAM, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_ALWAYS);
	}

	void Release()
	{
		ReleaseTargets();

		for( size_t i=0; i<m_vPROGRAM.size(); i++)
			bgfx::destroy(m_vPROGRAM[i]);
		m_vPROGRAM.clear();

		for( size_t i=0; i<m_vUNIFORM.size(); i++)
			bgfx::destroy(m_vUNIFORM[i]);
		m_vUNIFORM.clear();

		if(bgfx::isValid(m_hSpellVB)) bgfx::destroy(m_hSpellVB);
		if(bgfx::isValid(m_hSpellAtlas)) bgfx::destroy(m_hSpellAtlas);
		if(bgfx::isValid(m_hCrystalVB)) bgfx::destroy(m_hCrystalVB);
		if(bgfx::isValid(m_hSpellBook)) bgfx::destroy(m_hSpellBook);
		m_hCrystalVB = BGFX_INVALID_HANDLE;
		m_hSpellBook = BGFX_INVALID_HANDLE;
		m_hSpellVB = BGFX_INVALID_HANDLE;
		m_hSpellAtlas = BGFX_INVALID_HANDLE;
		if(bgfx::isValid(m_hTriangle))
			bgfx::destroy(m_hTriangle);
		if(bgfx::isValid(m_hTuftVB))
			bgfx::destroy(m_hTuftVB);
		if(bgfx::isValid(m_hTuftIB))
			bgfx::destroy(m_hTuftIB);
		if(bgfx::isValid(m_hNoise))
			bgfx::destroy(m_hNoise);
		if(bgfx::isValid(m_hRock))
			bgfx::destroy(m_hRock);
		if(bgfx::isValid(m_hSandVB))
			bgfx::destroy(m_hSandVB);
		if(bgfx::isValid(m_hSandIB))
			bgfx::destroy(m_hSandIB);
		m_hSandVB = BGFX_INVALID_HANDLE;
		m_hSandIB = BGFX_INVALID_HANDLE;
		if(bgfx::isValid(m_hCoverVB))
			bgfx::destroy(m_hCoverVB);
		if(bgfx::isValid(m_hCoverIB))
			bgfx::destroy(m_hCoverIB);
		if(bgfx::isValid(m_hGround))
			bgfx::destroy(m_hGround);
		if(bgfx::isValid(m_hMistMap))
			bgfx::destroy(m_hMistMap);
		m_hMistMap = BGFX_INVALID_HANDLE;
		m_hCoverVB = BGFX_INVALID_HANDLE;
		m_hCoverIB = BGFX_INVALID_HANDLE;
		m_hGround = BGFX_INVALID_HANDLE;
		m_hRock = BGFX_INVALID_HANDLE;
		m_hTriangle = BGFX_INVALID_HANDLE;
		m_hTuftVB = BGFX_INVALID_HANDLE;
		m_hTuftIB = BGFX_INVALID_HANDLE;
		m_hNoise = BGFX_INVALID_HANDLE;
		m_nInit = 0;
	}

	bgfx::FrameBufferHandle GetWorldFB() { return m_hWorldFB; }
	BOOL HasShadow() { return m_bShadow; }
	UINT m_vSPELLS[SpellFX::phases] = {};		// pictures drawn of each SpellFX::Phase, for PerfLog

private:
	// Three instanced draws before TAA and bloom. No scene copy or draw on idle frames.
	void DrawSpells(const NEXTVIEW& next)
	{
		const auto& frame = m_vWORLD.spells;
		if (!frame.count || m_vOPT.m_fSpellEffects <= 0.f || m_vOPT.m_nDebug ||
			!bgfx::isValid(m_hSpellAtlas) || !bgfx::isValid(m_hSpellVB) || !bgfx::isValid(m_hSpellBook)) return;

		// Indexed by SpellFX::School. Leave headroom for the original SFX and bloom.
		static constexpr float tint[][3] = {
			{0,0,0}, {1.95f,.62f,.12f}, {.21f,.91f,1.65f}, {.47f,.36f,1.75f},
			{1.46f,1.04f,.36f}, {.76f,.16f,1.39f}, {1.56f,.12f,.29f},
			{.08f,1.18f,1.45f}, {1.03f,.32f,1.64f}, {.15f,1.39f,.68f}, {1.29f,.65f,.2f} };
		const unsigned quality = TMin(frame.quality, 2u);
		const float bend = quality ? m_vOPT.m_fSpellRefraction : 0.f;
		unsigned lights = 2 + quality * 2;
		unsigned cores = 4 + quality * 4;

		const D3DXVECTOR3 eye = GetCamera();
		const D3DMATRIX& m = m_vWORLD.m_vVIEW;
		const SpellFX::View look = {{eye.x, eye.y, eye.z}, {m._11, m._21, m._31}, {m._12, m._22, m._32},
			m_fTime, m_vOPT.m_fSpellEffects, quality};
		auto& batch = m_vSpells;
		batch.clear();
		for (unsigned i = 0; i < frame.count && cores; ++i)
		{
			const auto& e = frame.events[i];
			const bool rain = e.phase == SpellFX::Phase::Rain;
			const D3DXVECTOR3 pos(e.x, e.y + (rain ? 4.f : 0.f), e.z);
			if (rain)
			{
				// Include the full shaft, lateral drift and glowing tails even when the floor is off-screen.
				const float half = .5f * (e.rainHeight() + 5.f);
				const float reach = e.radius + 3.5f;
				if (!InView(D3DXVECTOR3(e.x, e.y + half, e.z), sqrtf(half * half + reach * reach))) continue;
			}
			else if (!InView(pos, e.radius * 2.4f)) continue;
			const bool real = e.element == SpellFX::School::Fire || e.element == SpellFX::School::Frost;
			const auto& rgb = tint[unsigned(e.element)];
			const auto delta = pos - eye;
			const float dist = D3DXVec3LengthSq(&delta);
			const bool seal = (e.painted && e.phase == SpellFX::Phase::Charge) ||
				(e.skillID == SpellFX::whirlwindSkill && e.phase == SpellFX::Phase::Ground);
			const bool eruption = e.phase == SpellFX::Phase::Eruption;
			const int sparks = real ? 0 : dist > 28.f*28.f ? 3 : int(4 + 7 * quality);
			const int first = lights && dist < 40.f*40.f ? SpellFX::Light : SpellFX::Air;
			if (first == SpellFX::Light) --lights;
			--cores;
			++m_vSPELLS[unsigned(e.phase)];
			// A seal is the entire cast visual. Neither it nor the eruption needs an air layer.
			const int end = seal || eruption ? SpellFX::Air : sparks;
			for (int layer = seal ? SpellFX::Light : first; layer < end; ++layer)
			{
				SpellFX::Card item;
				// The ground of a real spell is at the feet, not at the hands.
				const bool feet = real && layer == SpellFX::Light && e.phase == SpellFX::Phase::Charge;
				Set(item.pos, e.x, e.y - (feet ? e.floor : 0.f), e.z, e.radius);
				Set(item.color, rgb[0], rgb[1], rgb[2], e.strength * m_vOPT.m_fSpellEffects);
				if (eruption) item.color[0] = SpellFX::Batches::opening(e.progress * e.seconds);
				else if (e.painted) Set(item.color, 2.f, .035f, .075f, item.color[3]);
				Set(item.params, float(e.phase), e.progress, float(e.element), float(seal ? SpellFX::Seal : layer) + fmodf(e.seed,251.f)/252.f);
				batch.ground.push_back(item);
			}
			if (real) batch.add(e, look);
		}
		if (batch.ground.empty() && batch.front.empty() && batch.ice.empty()) return;
		batch.sort(look);

		const auto view = next(m_hColorFB, 0, 0, m_nWidth, m_nHeight);
		bgfx::setViewTransform(view, &m_vWORLD.m_vVIEW, &m_vWORLD.m_vPROJ);
		const bool copy = bend > 0.f || !batch.ice.empty();
		if (copy)
		{
			bgfx::TextureRegion dest, src;
			dest.init(m_hCopy);
			src.init(m_hColor);
			bgfx::blit(view, dest, src);
		}
		const D3DXVECTOR3 sun = -GetSun();
		const float params[] = {frame.aimX, frame.aimY, m_fTime, bend, sun.x, sun.y, sun.z, 0.f};
		auto submit = [&](const auto& items, bgfx::VertexBufferHandle mesh, bgfx::ProgramHandle program)
		{
			const uint32_t size = sizeof(items[0]);
			const uint32_t count = bgfx::getAvailInstanceDataBuffer(uint32_t(items.size()), size);
			if (!count) return;
			bgfx::InstanceDataBuffer instances;
			bgfx::allocInstanceDataBuffer(&instances, count, size);
			memcpy(instances.data, items.data(), size_t(count) * size);
			bgfx::setUniform(m_hSpell, params, 2);
			bgfx::setUniform(m_hCAM, m_vCAM, 6);
			bgfx::setUniform(m_hTONE, m_vTONE, 3);
			bgfx::setTexture(0, m_hSDEPTH, m_hDepth, POINT_CLAMP);
			bgfx::setTexture(1, m_hSCOLOR, copy ? m_hCopy : m_hSpellAtlas, LINEAR_CLAMP);
			bgfx::setTexture(2, m_hSSpell, m_hSpellAtlas, LINEAR_CLAMP);
			bgfx::setTexture(3, m_hSSpellBook, m_hSpellBook, BGFX_SAMPLER_UVW_CLAMP);
			bgfx::setVertexBuffer(0, mesh);
			bgfx::setInstanceDataBuffer(&instances);
			bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA));
			bgfx::submit(view, program);
		};
		// Marks on the ground and bent air, then the ice, then fire, mist and sparks in front of it.
		submit(batch.ground, m_hSpellVB, m_hSpellProgram);
		submit(batch.ice, m_hCrystalVB, m_hIceProgram);
		submit(batch.front, m_hSpellVB, m_hFlowProgram);
	}

	// Fire, smoke and mist as Tools/SpellSim burnt them: 3 layers of 2048 x 2048 in BC5 with all
	// mipmaps, light and temperature first, then sunlight and opacity.
	// An empty picture takes their place if the file is not there.
	void LoadSpellBook()
	{
		constexpr uint16_t side = 2048;
		uint32_t bytes = 0;
		for (uint32_t s = side; s; s /= 2)
			bytes += 6 * TMax(1u, s / 4) * TMax(1u, s / 4) * 16;

		const char* path = "Data\\SFX\\SpellFX.bc5";
		const bgfx::Memory* data = nullptr;
		if (FILE* file = fopen(path, "rb"))
		{
			data = bgfx::alloc(bytes);
			const bool whole = fread(data->data, 1, bytes, file) == bytes;
			fclose(file);
			if (whole && bgfx::isTextureValid(0, false, 6, bgfx::TextureFormat::BC5, BGFX_TEXTURE_NONE))
			{
				m_hSpellBook = bgfx::createTexture2D(side, side, true, 6, bgfx::TextureFormat::BC5, BGFX_TEXTURE_NONE, data);
				m_bSpellBook = true;
				return;
			}
		}
		m_bSpellBook = false;
		data = bgfx::alloc(6 * 4);
		memset(data->data, 0, data->size);
		m_hSpellBook = bgfx::createTexture2D(1, 1, false, 6, bgfx::TextureFormat::RGBA8, BGFX_TEXTURE_NONE, data);
	}

	static constexpr uint32_t LINEAR_CLAMP = BGFX_SAMPLER_UVW_CLAMP | BGFX_SAMPLER_MIP_POINT;
	static constexpr uint32_t POINT_CLAMP = BGFX_SAMPLER_UVW_CLAMP | BGFX_SAMPLER_POINT;

	static void Set( FLOAT *p, FLOAT x, FLOAT y, FLOAT z, FLOAT w) { p[0] = x; p[1] = y; p[2] = z; p[3] = w; }
	static UINT Level( UINT nSize, int nLevel) { return (nSize >> nLevel) ? (nSize >> nLevel) : 1; }

	// Row j holds column j of a D3D matrix, so p * M is dot(p, row j).
	static void Rows( const D3DMATRIX& m, FLOAT *pOut, int nRows)
	{
		for( int j=0; j<nRows; j++)
			Set( pOut + j * 4, m.m[0][j], m.m[1][j], m.m[2][j], m.m[3][j]);
	}

	// Where this picture is drawn a little beside the pixels, and how it lies to the one before.
	void BeginSmooth( const NEXTVIEW& vNEXT)
	{
		DWORD dwNow = GetTickCount();
		m_bSmooth = m_vOPT.m_nSmoothEdges > 1 && m_vWORLD.m_vPROJ._34 == 1.0f;
		if(!m_bSmooth)
		{
			m_bHistory = FALSE;
			return;
		}

		D3DXVECTOR3 vCAM = GetCamera();
		D3DXMATRIX vTURN = *(const D3DXMATRIX *) &m_vWORLD.m_vVIEW;
		D3DXMATRIX vPROJ = *(const D3DXMATRIX *) &m_vWORLD.m_vPROJ;
		vTURN._41 = vTURN._42 = vTURN._43 = 0.0f;

		// Not after a pause, a jump or in a new size.
		D3DXVECTOR3 vSTEP = vCAM - m_vOLDCAM;
		m_bHistory = m_bOldView && dwNow - m_dwSmoothTick < 500 && D3DXVec3Length(&vSTEP) < 20.0f;
		m_dwSmoothTick = dwNow;
		if(!m_bHistory)
		{
			m_vOLDTURN = vTURN;
			m_vOLDPROJ = vPROJ;
			m_vOLDCAM = vCAM;
			vSTEP = D3DXVECTOR3( 0, 0, 0);
		}
		m_nHistory ^= 1;

		// Halton's points for 2 and 3: they fill the pixel evenly.
		m_nPhase = (m_nPhase + 1) % (m_vOPT.m_fScale < 100.0f ? 16 : 8);
		for( int k=0; k<2; k++)
		{
			FLOAT f = 1.0f;
			FLOAT r = 0.0f;
			for( int i=m_nPhase + 1; i>0; i/=k + 2)
			{
				f /= k + 2;
				r += f * (i % (k + 2));
			}
			m_vOFFSET[k] = r - 0.5f;
		}

		// Relative to the camera: far from the origin of the map the numbers are too large.
		D3DXMATRIX vMOVE;
		D3DXMATRIX vBACK;
		D3DXMatrixTranslation( &vMOVE, vSTEP.x, vSTEP.y, vSTEP.z);
		if(!D3DXMatrixInverse( &vBACK, NULL, &vTURN))
			D3DXMatrixIdentity(&vBACK);
		D3DXMATRIX vOLD = vMOVE * m_vOLDTURN * m_vOLDPROJ;
		D3DXMATRIX vJITTER = vPROJ;
		Jitter(&vJITTER);

		Rows( vTURN * vJITTER, &m_vMOVEVIEW[0], 4);
		Rows( vTURN * vPROJ, &m_vMOVEVIEW[16], 4);
		Rows( vOLD, &m_vMOVEVIEW[32], 4);
		Set( &m_vMOVEVIEW[48], vCAM.x, vCAM.y, vCAM.z, 0.0f);
		Rows( vBACK * vOLD, &m_vTAA[0], 4);

		m_vOLDTURN = vTURN;
		m_vOLDPROJ = vPROJ;
		m_vOLDCAM = vCAM;
		m_bOldView = TRUE;
		m_vWORLD.m_vPROJ = vJITTER;

		m_nMoveView = vNEXT( m_hMoveFB, 0, 0, m_nWidth, m_nHeight);
		bgfx::setViewClear( m_nMoveView, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x00000000, 1.0f, 0);
		bgfx::touch(m_nMoveView);
	}

	// The two cascades: a small box around the character and a large one, both moved toward
	// where the camera looks. They move in whole texels, or the edges of the shadows would crawl.
	// The light of the area: its color is that of the fog, which is that of the far sky.
	void SetTone()
	{
		FLOAT vFOG[4];
		Color( m_dwFogColor, vFOG);
		FLOAT fLuma = vFOG[0] * 0.3f + vFOG[1] * 0.59f + vFOG[2] * 0.11f;

		D3DXVECTOR3 vAREA( 1.0f, 1.0f, 1.0f);
		if( fLuma > 0.03f )
			for( int i=0; i<3; i++)
				vAREA[i] = TPOSTFXOPTION::Limit( vFOG[i] / fLuma, 0.6f, 1.5f);

		// Turns slowly at the border of two areas, as the sun does.
		DWORD dwNow = GetTickCount();
		m_vAREA += (vAREA - m_vAREA) * (dwNow - m_dwToneTick > 1000 ? 1.0f : TMin( FLOAT(dwNow - m_dwToneTick) * 0.002f, 1.0f));
		m_dwToneTick = dwNow;

		const FLOAT vSKY[3] = { 0.94f, 0.99f, 1.10f };
		const FLOAT vGROUND[3] = { 0.98f, 0.89f, 0.76f };
		const FLOAT vSUN[3] = { 0.60f, 0.50f, 0.33f };
		FLOAT fSun = m_vWORLD.m_bSun ? 1.0f : 0.0f;
		for( int i=0; i<3; i++)
		{
			// Indoors no sky, only a little less light from below.
			m_vTONE[i] = fSun ? vSKY[i] * (1.0f + (m_vAREA[i] - 1.0f) * 0.45f) : 1.04f;
			m_vTONE[4 + i] = vGROUND[i] * (1.0f + (m_vAREA[i] - 1.0f) * 0.25f);
			m_vTONE[8 + i] = vSUN[i] * fSun;
		}
		m_vTONE[3] = m_vOPT.m_fTone;
		m_vTONE[7] = m_vTONE[11] = 0.0f;
	}

	void SetLight()
	{
		D3DXVECTOR3 vSUN = m_vWORLD.m_vSUN;
		FLOAT fLength = D3DXVec3Length(&vSUN);

		if( fLength < 0.0001f || vSUN.y >= 0.0f )
			vSUN = D3DXVECTOR3( 0.5f, -0.8f, 0.35f);
		else
			vSUN /= fLength;

		// A very low sun would stretch the shadows over the whole view.
		if( vSUN.y > -0.55f )
			vSUN.y = -0.55f;
		D3DXVec3Normalize( &vSUN, &vSUN);

		// The light changes from region to region: the shadows turn slowly instead of jumping.
		DWORD dwNow = GetTickCount();
		if( dwNow - m_dwSunTick > 1000 )
			m_vSUN = vSUN;
		else
		{
			FLOAT fStep = TPOSTFXOPTION::Limit( FLOAT(dwNow - m_dwSunTick) * 0.002f, 0.0f, 1.0f);
			m_vSUN += (vSUN - m_vSUN) * fStep;
			D3DXVec3Normalize( &m_vSUN, &m_vSUN);
		}
		m_dwSunTick = dwNow;

		// The far cascade is drawn anew every other frame only: in between the old one is read
		// with the matrices it was drawn with. At once after a jump or a pause.
		D3DXVECTOR3 vGONE = m_vWORLD.m_vFOCUS - m_vFARFOCUS;
		m_bFarNow = !m_bFarNow || !m_bFarValid || dwNow - m_dwFarTick > 100 || m_vHALF[1] != m_vOPT.m_fShadowDistance || D3DXVec3Length(&vGONE) > 3.0f;
		if(m_bFarNow)
		{
			m_bFarValid = m_bShadow;
			m_dwFarTick = dwNow;
			m_vFARFOCUS = m_vWORLD.m_vFOCUS;
		}

		m_vHALF[0] = 20.0f;
		m_vHALF[1] = m_vOPT.m_fShadowDistance;

		// The camera's forward direction, on the ground.
		D3DXVECTOR3 vLOOK( m_vWORLD.m_vVIEW._13, 0.0f, m_vWORLD.m_vVIEW._33);
		FLOAT fLook = D3DXVec3Length(&vLOOK);
		if( fLook > 0.0001f )
			vLOOK /= fLook;

		D3DXVECTOR3 vUP( 0.0f, 0.0f, 1.0f);
		D3DXVECTOR3 vZERO( 0.0f, 0.0f, 0.0f);
		D3DXMATRIX vROT;
		D3DXMATRIX vBACK;
		D3DXMatrixLookAtLH( &vROT, &vZERO, &m_vSUN, &vUP);
		D3DXMatrixInverse( &vBACK, NULL, &vROT);

		for( int i=0; i<(m_bFarNow ? CASCADES : 1); i++)
		{
			FLOAT fTexel = 2.0f * m_vHALF[i] / SHADOW_SIZE;
			D3DXVECTOR3 vCENTER = m_vWORLD.m_vFOCUS + vLOOK * (m_vHALF[i] * (i ? 0.35f : 0.55f));
			D3DXVECTOR3 vLOCAL;

			D3DXVec3TransformCoord( &vLOCAL, &vCENTER, &vROT);
			vLOCAL.x = floorf( vLOCAL.x / fTexel) * fTexel;
			vLOCAL.y = floorf( vLOCAL.y / fTexel) * fTexel;
			D3DXVec3TransformCoord( &vCENTER, &vLOCAL, &vBACK);

			D3DXVECTOR3 vEYE = vCENTER - m_vSUN * 250.0f;
			D3DXMatrixLookAtLH( &m_vLIGHTVIEW[i], &vEYE, &vCENTER, &vUP);
			D3DXMatrixOrthoLH( &m_vLIGHTPROJ[i], 2.0f * m_vHALF[i], 2.0f * m_vHALF[i], 0.0f, 500.0f);
			m_vCENTER[i] = vCENTER;
		}
	}

	// How many of them fit into bgfx's transient buffer, and leave half of it to the game. In a
	// full one bgfx's number wraps around to a huge one.
	static UINT RoomForTufts( UINT nTotal)
	{
		UINT nKeep = (bgfx::getCaps()->limits.maxTransientVbSize / 2) / sizeof(TGRASSTUFT);
		UINT nRoom = bgfx::getAvailInstanceDataBuffer( nTotal + nKeep, sizeof(TGRASSTUFT));

		if( nRoom > nTotal + nKeep || nRoom <= nKeep )
			return 0;
		return TMin( nTotal, nRoom - nKeep);
	}

	// The grass, into the darkened world picture: it looks up the shadow itself. The near
	// patches with the whole tuft, the others with a simpler one.
	void DrawGrass( const FLOAT *pAPPLY, const FLOAT *pLIGHT, const NEXTVIEW& vNEXT)
	{
		bgfx::ViewId nView = vNEXT( m_hWorldFB, 0, 0, m_nWidth, m_nHeight);
		bgfx::setViewTransform( nView, &m_vWORLD.m_vVIEW, &m_vWORLD.m_vPROJ);

		FLOAT vGRASS[20];
		FLOAT vFOG[12];
		Set( &vGRASS[0], m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43, m_fTime);
		Set( &vGRASS[4], m_vWORLD.m_vFOCUS.x, m_vWORLD.m_vFOCUS.y, m_vWORLD.m_vFOCUS.z, 0.9f);
		Set( &vGRASS[8], m_vOPT.m_fGrassDistance, m_vOPT.m_fGrassWidth, m_vOPT.m_fGrassWind, 2.0f / (m_vWORLD.m_vPROJ._22 * m_nHeight));
		Color( m_dwGrassLight, &vGRASS[12]);
		Set( &vGRASS[16], -m_vSUN.x, -m_vSUN.y, -m_vSUN.z, 0.0f);

		const D3DMATRIX& v = m_vWORLD.m_vVIEW;
		Color( m_dwFogColor, &vFOG[0]);
		vFOG[3] = m_vCAM[20];
		Set( &vFOG[4], m_vCAM[21], m_vCAM[22], m_vCAM[23], 0.0f);
		Set( &vFOG[8], v._13, v._23, v._33, v._43);

		for( int i=0; i<2; i++)
		{
			UINT nTotal = 0;
			for( size_t j=0; j<m_vGRASS.size(); j++)
				if( (m_vGRASS[j].m_fDist < GRASS_NEAR) == (i == 0) )
					nTotal += m_vGRASS[j].m_nCount;

			nTotal = RoomForTufts(nTotal);
			if(!nTotal)
				continue;

			bgfx::InstanceDataBuffer vIDB;
			bgfx::allocInstanceDataBuffer( &vIDB, nTotal, sizeof(TGRASSTUFT));
			TGRASSTUFT *pOut = (TGRASSTUFT *) vIDB.data;
			UINT nLeft = nTotal;

			for( size_t j=0; j<m_vGRASS.size() && nLeft; j++)
				if( (m_vGRASS[j].m_fDist < GRASS_NEAR) == (i == 0) )
				{
					UINT nCount = m_vGRASS[j].m_nCount < nLeft ? m_vGRASS[j].m_nCount : nLeft;

					for( UINT k=0; k<nCount; k++)
					{
						*pOut = m_vGRASS[j].m_pTUFT[k];
						pOut->m_fHeight *= m_vOPT.m_fGrassHeight;
						pOut++;
					}
					nLeft -= nCount;
				}

			bgfx::setUniform( m_hGRASS, vGRASS, 5);
			bgfx::setUniform( m_hGFOG, vFOG, 3);
			bgfx::setUniform( m_hAPPLY, pAPPLY, 5); bgfx::setUniform( m_hTONE, m_vTONE, 3);
			bgfx::setUniform( m_hLIGHT, pLIGHT, 6);
			bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
			bgfx::setVertexBuffer( 0, m_hTuftVB);
			bgfx::setIndexBuffer( m_hTuftIB, i ? TUFT_BLADES * 21 : 0, TUFT_BLADES * (i ? 9 : 21));
			bgfx::setInstanceDataBuffer(&vIDB);
			bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL);
			bgfx::submit( nView, m_hGRASSPROGRAM);
		}

		// Stones, leaves and twigs: tilt, depth in the ground.
		static const FLOAT vLIE[TGROUNDCOVER_COUNT][2] = { { 0.7f, 0.22f }, { 0.7f, 0.12f }, { 0.55f, -0.02f }, { 0.25f, -0.015f } };

		for( int nKind=0; nKind<TGROUNDCOVER_COUNT; nKind++)
		{
			UINT nTotal = 0;
			for( size_t j=0; j<m_vCOVER.size(); j++)
				if( m_vCOVER[j].m_nKind == nKind )
					nTotal += m_vCOVER[j].m_nCount;

			nTotal = RoomForTufts(nTotal);
			if(!nTotal)
				continue;

			bgfx::InstanceDataBuffer vIDB;
			bgfx::allocInstanceDataBuffer( &vIDB, nTotal, sizeof(TGRASSTUFT));
			TGRASSTUFT *pOut = (TGRASSTUFT *) vIDB.data;
			UINT nLeft = nTotal;

			for( size_t j=0; j<m_vCOVER.size() && nLeft; j++)
				if( m_vCOVER[j].m_nKind == nKind )
				{
					UINT nCount = TMin( m_vCOVER[j].m_nCount, nLeft);
					for( UINT k=0; k<nCount; k++)
					{
						*pOut = m_vCOVER[j].m_pTUFT[k];
						pOut->m_fHeight *= m_vOPT.m_fCoverSize;
						pOut++;
					}
					nLeft -= nCount;
				}

			FLOAT vCOVER[16];
			Set( &vCOVER[0], m_vINVVIEW._41, m_vINVVIEW._42, m_vINVVIEW._43, 0.0f);
			Set( &vCOVER[4], vLIE[nKind][0], vLIE[nKind][1], m_vOPT.m_fCoverDistance, nKind == TGROUNDCOVER_LEAF ? 1.0f : 0.0f);
			Color( m_dwGrassLight, &vCOVER[8]);
			Set( &vCOVER[12], -m_vSUN.x, -m_vSUN.y, -m_vSUN.z, 0.0f);

			bgfx::setUniform( m_hCOVER, vCOVER, 4);
			bgfx::setUniform( m_hGFOG, vFOG, 3);
			bgfx::setUniform( m_hAPPLY, pAPPLY, 5); bgfx::setUniform( m_hTONE, m_vTONE, 3);
			bgfx::setUniform( m_hLIGHT, pLIGHT, 6);
			bgfx::setTexture( 2, m_hSSHADOW, m_hShadowTex);
			bgfx::setVertexBuffer( 0, m_hCoverVB);
			bgfx::setIndexBuffer( m_hCoverIB, m_vCOVERSTART[nKind], m_vCOVERSTART[nKind + 1] - m_vCOVERSTART[nKind]);
			bgfx::setInstanceDataBuffer(&vIDB);
			bgfx::setState( BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL);
			bgfx::submit( nView, m_hCOVERPROGRAM);
		}
	}

	// Grains of sand: a seed, then the corner of the quad and two more random numbers.
	void MakeSand()
	{
		std::vector<FLOAT> vVB;
		std::vector<uint16_t> vIB;
		DWORD dwSeed = 12345;
		auto Random = [&dwSeed]() { dwSeed = dwSeed * 1664525 + 1013904223; return FLOAT(dwSeed >> 16) / 65536.0f; };

		for( int i=0; i<SAND_GRAINS; i++)
		{
			FLOAT r[5];
			for( int j=0; j<5; j++)
				r[j] = Random();

			static const FLOAT vCORNER[4][2] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
			for( int j=0; j<4; j++)
				vVB.insert( vVB.end(), { r[0], r[1], r[2], vCORNER[j][0], vCORNER[j][1], r[3], r[4] });

			uint16_t n = uint16_t(i * 4);
			vIB.insert( vIB.end(), { n, uint16_t(n + 1), uint16_t(n + 2), n, uint16_t(n + 2), uint16_t(n + 3) });
		}

		bgfx::VertexLayout vLAYOUT;
		vLAYOUT.begin().add( bgfx::Attrib::Position, 3, bgfx::AttribType::Float).add( bgfx::Attrib::Normal, 4, bgfx::AttribType::Float).end();
		m_hSandVB = bgfx::createVertexBuffer( bgfx::copy( &vVB[0], uint32_t(vVB.size() * sizeof(FLOAT))), vLAYOUT);
		m_hSandIB = bgfx::createIndexBuffer(bgfx::copy( &vIB[0], uint32_t(vIB.size() * sizeof(uint16_t))));
	}

	// The meshes of what lies on the ground, about 1 unit in size: position and normal.
	void MakeCover()
	{
		struct TV { D3DXVECTOR3 p; D3DXVECTOR3 n; };
		std::vector<TV> vVB;
		std::vector<uint16_t> vIB;

		auto Tri = [&]( const D3DXVECTOR3& a, const D3DXVECTOR3& b, const D3DXVECTOR3& c, FLOAT fRound)
		{
			// Between the face and a ball: broken, but worn.
			D3DXVECTOR3 e1 = b - a, e2 = c - a, n;
			D3DXVec3Cross( &n, &e1, &e2);
			D3DXVec3Normalize( &n, &n);
			D3DXVECTOR3 vMID = (a + b + c) / 3.0f;
			if( D3DXVec3Dot( &n, &vMID) < 0.0f )
				n = -n;
			const D3DXVECTOR3 *v[3] = { &a, &b, &c };
			for( int i=0; i<3; i++)
			{
				D3DXVECTOR3 o;
				D3DXVec3Normalize( &o, v[i]);
				TV t = { *v[i], n * (1.0f - fRound) + o * fRound };
				vIB.push_back(uint16_t(vVB.size()));
				vVB.push_back(t);
			}
		};

		// Two stones: an icosahedron split once, its corners pushed in and out.
		for( int nStone=0; nStone<2; nStone++)
		{
			m_vCOVERSTART[nStone] = UINT(vIB.size());
			const FLOAT g = 1.618034f;
			const FLOAT vI[12][3] = { {-1,g,0},{1,g,0},{-1,-g,0},{1,-g,0},{0,-1,g},{0,1,g},{0,-1,-g},{0,1,-g},{g,0,-1},{g,0,1},{-g,0,-1},{-g,0,1} };
			static const BYTE vF[20][3] = { {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1} };

			auto Shape = [&]( D3DXVECTOR3 p) -> D3DXVECTOR3
			{
				D3DXVec3Normalize( &p, &p);
				FLOAT f = 0.86f + 0.13f * sinf( p.x * 3.7f + nStone * 2.1f + p.z * 1.9f) + 0.10f * sinf( p.y * 5.3f - p.z * 4.1f + nStone) + 0.07f * sinf( p.x * 8.3f + p.y * 7.1f + nStone * 4.0f);
				return D3DXVECTOR3( p.x * f, p.y * f * (nStone ? 0.55f : 0.8f), p.z * f);
			};
			for( int i=0; i<20; i++)
			{
				D3DXVECTOR3 a( vI[vF[i][0]]), b( vI[vF[i][1]]), c( vI[vF[i][2]]);
				D3DXVECTOR3 ab = a + b, bc = b + c, ca = c + a;
				a = Shape(a); b = Shape(b); c = Shape(c); ab = Shape(ab); bc = Shape(bc); ca = Shape(ca);
				Tri( a, ab, ca, 0.45f);
				Tri( ab, b, bc, 0.45f);
				Tri( ca, bc, c, 0.45f);
				Tri( ab, bc, ca, 0.45f);
			}
		}

		// A leaf: folded along its rib and curled up at its ends.
		m_vCOVERSTART[TGROUNDCOVER_LEAF] = UINT(vIB.size());
		static const FLOAT vWIDE[5] = { 0.0f, 0.30f, 0.36f, 0.20f, 0.0f };
		uint16_t nBase = uint16_t(vVB.size());
		for( int i=0; i<5; i++)
			for( int j=-1; j<=1; j++)
			{
				FLOAT t = i / 4.0f;
				FLOAT x = t - 0.5f;
				TV v = { D3DXVECTOR3( x, 0.05f + 0.55f * x * x + (j ? 0.10f : 0.0f) * vWIDE[i] / 0.36f, j * vWIDE[i]), D3DXVECTOR3( -1.1f * x, 1.0f, -0.55f * j) };
				vVB.push_back(v);
			}
		for( int i=0; i<4; i++)
			for( int j=0; j<2; j++)
			{
				uint16_t n = uint16_t(nBase + i * 3 + j);
				uint16_t v[6] = { n, uint16_t(n + 1), uint16_t(n + 3), uint16_t(n + 1), uint16_t(n + 4), uint16_t(n + 3) };
				vIB.insert( vIB.end(), v, v + 6);
			}

		// A twig: a bent stick that gets thinner, with one side branch.
		m_vCOVERSTART[TGROUNDCOVER_TWIG] = UINT(vIB.size());
		for( int nPart=0; nPart<2; nPart++)
		{
			const int nRing = 5;
			nBase = uint16_t(vVB.size());
			for( int i=0; i<nRing; i++)
				for( int j=0; j<4; j++)
				{
					FLOAT t = FLOAT(i) / (nRing - 1);
					FLOAT fThick = (nPart ? 0.012f : 0.022f) * (1.0f - 0.7f * t);
					D3DXVECTOR3 c = nPart ? D3DXVECTOR3( 0.02f + t * 0.24f, 0.02f + 0.07f * t, 0.05f + t * 0.24f - 0.06f * t * t) :
						D3DXVECTOR3( t - 0.5f, 0.02f + 0.05f * sinf(t * 3.1f), 0.07f * sinf( t * 5.0f + 0.4f));
					D3DXVECTOR3 n( nPart ? -0.6f * cosf( j * 1.5708f) : 0.0f, sinf( j * 1.5708f), cosf( j * 1.5708f));
					TV v = { c + n * fThick, n };
					vVB.push_back(v);
				}
			for( int i=0; i<nRing - 1; i++)
				for( int j=0; j<4; j++)
				{
					uint16_t a = uint16_t(nBase + i * 4 + j);
					uint16_t b = uint16_t(nBase + i * 4 + (j + 1) % 4);
					uint16_t v[6] = { a, b, uint16_t(a + 4), b, uint16_t(b + 4), uint16_t(a + 4) };
					vIB.insert( vIB.end(), v, v + 6);
				}
		}
		m_vCOVERSTART[TGROUNDCOVER_COUNT] = UINT(vIB.size());

		bgfx::VertexLayout vLAYOUT;
		vLAYOUT.begin().add( bgfx::Attrib::Position, 3, bgfx::AttribType::Float).add( bgfx::Attrib::Normal, 3, bgfx::AttribType::Float).end();
		m_hCoverVB = bgfx::createVertexBuffer( bgfx::copy( &vVB[0], uint32_t(vVB.size() * sizeof(TV))), vLAYOUT);
		m_hCoverIB = bgfx::createIndexBuffer(bgfx::copy( &vIB[0], uint32_t(vIB.size() * sizeof(uint16_t))));
	}

	static FLOAT Luma( const FLOAT *p) { return p[0] * 0.3f + p[1] * 0.59f + p[2] * 0.11f; }
	static FLOAT Smooth( FLOAT fMin, FLOAT fMax, FLOAT f)
	{
		f = TPOSTFXOPTION::Limit( (f - fMin) / (fMax - fMin), 0.0f, 1.0f);
		return f * f * (3.0f - 2.0f * f);
	}

	void MakeGround()
	{
		static DWORD s_dwID = 0;
		std::vector<FLOAT> vDATA( GROUND_SIZE * GROUND_SIZE * 4, 0.0f);
		for( size_t i=3; i<vDATA.size(); i+=4)
			vDATA[i] = -1.0e5f;

		m_hGround = bgfx::createTexture2D( GROUND_SIZE, GROUND_SIZE, false, 1, bgfx::TextureFormat::RGBA32F, 0);
		bgfx::updateTexture2D( m_hGround, 0, 0, 0, 0, GROUND_SIZE, GROUND_SIZE, bgfx::copy( &vDATA[0], uint32_t(vDATA.size() * sizeof(FLOAT))));
		m_hMistMap = bgfx::createTexture2D( TMIST_SIZE, TMIST_SIZE, false, 1, bgfx::TextureFormat::RGBA32F, 0);
		m_bMistMap = FALSE;
		m_dwGroundID = ++s_dwID;
		m_fGroundTile = 0.0f;
	}

	static void Color( D3DCOLOR dw, FLOAT *p)
	{
		Set( p, ((dw >> 16) & 0xFF) / 255.0f, ((dw >> 8) & 0xFF) / 255.0f, (dw & 0xFF) / 255.0f, 0.0f);
	}

	// Four curved segments nearby, two in the distance. Both share the same tip.
	void MakeTuft()
	{
		static const FLOAT vHEIGHT[] = { 0.0f, 0.28f, 0.55f, 0.79f, 1.0f };
		std::vector<FLOAT> vVB;
		std::vector<uint16_t> vIB;
		for( int i=0; i<TUFT_BLADES; i++)
			for( int j=0; j<9; j++)
			{
				vVB.push_back( j == 8 ? 0.0f : (j & 1) ? 1.0f : -1.0f);
				vVB.push_back(vHEIGHT[j / 2]);
				vVB.push_back(FLOAT(i));
			}
		for( int step : { 2, 4 } )
			for( int i=0; i<TUFT_BLADES; i++)
				for( int j=0; j<8; j+=step )
				{
					int a = i * 9 + j, b = a + step;
					for( int k : { a, a+1, b } )
						vIB.push_back(uint16_t(k));
					if( j + step < 8 )
						for( int k : { b, a+1, b+1 } )
							vIB.push_back(uint16_t(k));
				}

		bgfx::VertexLayout vLAYOUT;
		vLAYOUT.begin().add( bgfx::Attrib::Position, 3, bgfx::AttribType::Float).end();
		m_hTuftVB = bgfx::createVertexBuffer( bgfx::copy( &vVB[0], uint32_t(vVB.size() * sizeof(FLOAT))), vLAYOUT);
		m_hTuftIB = bgfx::createIndexBuffer(bgfx::copy( &vIB[0], uint32_t(vIB.size() * sizeof(uint16_t))));
	}

	// A tile of noise for ffp_relief.sh: x the brightness, y and z its slope, 0.5 neutral.
	void MakeNoise()
	{
		const int nSize = 256;
		std::vector<FLOAT> vH( nSize * nSize, 0.0f);
		std::vector<FLOAT> vCELL;
		DWORD dwSeed = 12345;
		FLOAT fGain = 0.5f;

		for( int nCells = 32; nCells <= 256; nCells *= 2, fGain *= 0.8f)
		{
			vCELL.resize(nCells * nCells);
			for( size_t i=0; i<vCELL.size(); i++)
			{
				dwSeed = dwSeed * 1664525 + 1013904223;
				vCELL[i] = FLOAT(dwSeed >> 16) / 65535.0f - 0.5f;
			}

			for( int y=0; y<nSize; y++)
				for( int x=0; x<nSize; x++)
				{
					FLOAT fX = FLOAT(x) * nCells / nSize;
					FLOAT fY = FLOAT(y) * nCells / nSize;
					int nX = int(fX);
					int nY = int(fY);
					fX -= nX;
					fY -= nY;
					fX = fX * fX * (3.0f - 2.0f * fX);
					fY = fY * fY * (3.0f - 2.0f * fY);

					int nX1 = (nX + 1) % nCells;
					int nY1 = (nY + 1) % nCells;
					FLOAT fTop = vCELL[nY * nCells + nX] * (1.0f - fX) + vCELL[nY * nCells + nX1] * fX;
					FLOAT fLow = vCELL[nY1 * nCells + nX] * (1.0f - fX) + vCELL[nY1 * nCells + nX1] * fX;

					vH[y * nSize + x] += (fTop * (1.0f - fY) + fLow * fY) * fGain;
				}
		}

		std::vector<BYTE> vLEVEL( nSize * nSize * 4);

		for( int y=0; y<nSize; y++)
			for( int x=0; x<nSize; x++)
			{
				BYTE *p = &vLEVEL[(y * nSize + x) * 4];
				FLOAT fDX = vH[y * nSize + (x + 1) % nSize] - vH[y * nSize + (x + nSize - 1) % nSize];
				FLOAT fDY = vH[((y + 1) % nSize) * nSize + x] - vH[((y + nSize - 1) % nSize) * nSize + x];

				p[0] = BYTE(TPOSTFXOPTION::Limit( vH[y * nSize + x] * 0.8f + 0.5f, 0.0f, 1.0f) * 255.0f);
				p[1] = BYTE(TPOSTFXOPTION::Limit( fDX * 0.7f + 0.5f, 0.0f, 1.0f) * 255.0f);
				p[2] = BYTE(TPOSTFXOPTION::Limit( fDY * 0.7f + 0.5f, 0.0f, 1.0f) * 255.0f);
				p[3] = 255;
			}

		m_hNoise = MakeTexture( vLEVEL, nSize);
	}

	// Rock for post_rock_fs.sc: broken faces with cracks between them, and grain. x the
	// brightness, y and z the slope.
	void MakeRock()
	{
		const int nSize = 512;
		std::vector<FLOAT> vH( nSize * nSize, 0.0f);

		for( int nPass=0; nPass<3; nPass++)
		{
			int nCells = nPass == 0 ? 7 : nPass == 1 ? 19 : 53;
			FLOAT fGain = nPass == 0 ? 0.50f : nPass == 1 ? 0.30f : 0.16f;

			for( int y=0; y<nSize; y++)
				for( int x=0; x<nSize; x++)
				{
					FLOAT fX = FLOAT(x) * nCells / nSize;
					FLOAT fY = FLOAT(y) * nCells / nSize;
					fX += 0.22f * sinf( 6.28319f * (3.0f * y / nSize + 0.3f * nPass)) + 0.1f * sinf( 6.28319f * 11.0f * y / nSize);
					fY += 0.22f * sinf( 6.28319f * (2.0f * x / nSize + 0.7f * nPass)) + 0.1f * sinf( 6.28319f * 13.0f * x / nSize);
					int nX = int(floorf(fX));
					int nY = int(floorf(fY));
					FLOAT fBest = 9.0f;
					FLOAT fNext = 9.0f;
					FLOAT fValue = 0.0f;

					for( int j=nY-1; j<=nY+1; j++)
						for( int i=nX-1; i<=nX+1; i++)
						{
							int nI = (i + nCells * 2) % nCells;
							int nJ = (j + nCells * 2) % nCells;
							FLOAT fDX = fX - i - CTRock::Rand( nI, nJ, nPass, 1);
							FLOAT fDY = fY - j - CTRock::Rand( nI, nJ, nPass, 2);
							FLOAT fDist = fDX * fDX + fDY * fDY;
							if( fDist < fBest )
							{
								fNext = fBest;
								fBest = fDist;
								fValue = 0.6f * CTRock::Rand( nI, nJ, nPass, 3) + 0.2f +
									fDX * (CTRock::Rand( nI, nJ, nPass, 4) - 0.5f) * 1.3f + fDY * (CTRock::Rand( nI, nJ, nPass, 5) - 0.5f) * 1.3f;
							}
							else if( fDist < fNext )
								fNext = fDist;
						}

					FLOAT fCrack = TPOSTFXOPTION::Limit( (sqrtf(fNext) - sqrtf(fBest)) / 0.10f, 0.0f, 1.0f);
					vH[y * nSize + x] += (fValue - 0.5f - 0.35f * (1.0f - fCrack)) * fGain;
				}
		}

		std::vector<BYTE> vLEVEL( nSize * nSize * 4);
		for( int y=0; y<nSize; y++)
			for( int x=0; x<nSize; x++)
			{
				BYTE *p = &vLEVEL[(y * nSize + x) * 4];
				FLOAT fGrain = (CTRock::Rand( x, y, 0, 9) - 0.5f) * 0.05f;
				FLOAT fH = vH[y * nSize + x];
				FLOAT fDX = vH[y * nSize + (x + 1) % nSize] - vH[y * nSize + (x + nSize - 1) % nSize];
				FLOAT fDY = vH[((y + 1) % nSize) * nSize + x] - vH[((y + nSize - 1) % nSize) * nSize + x];

				p[0] = BYTE(TPOSTFXOPTION::Limit( fH * 1.1f + fGrain + 0.54f, 0.0f, 1.0f) * 255.0f);
				p[1] = BYTE(TPOSTFXOPTION::Limit( fDX * 3.5f + fGrain + 0.5f, 0.0f, 1.0f) * 255.0f + 0.5f);
				p[2] = BYTE(TPOSTFXOPTION::Limit( fDY * 3.5f - fGrain + 0.5f, 0.0f, 1.0f) * 255.0f + 0.5f);
				p[3] = 255;
			}

		m_hRock = MakeTexture( vLEVEL, nSize);
	}

	static bgfx::TextureHandle MakeTexture( std::vector<BYTE> vLEVEL, int nSize)
	{
		std::vector<BYTE> vDATA;

		for( int n=nSize; ; n/=2)
		{
			vDATA.insert( vDATA.end(), vLEVEL.begin(), vLEVEL.end());
			if( n == 1 )
				break;

			std::vector<BYTE> vNEXT( n * n);
			for( int y=0; y<n/2; y++)
				for( int x=0; x<n/2; x++)
					for( int c=0; c<4; c++)
					{
						const BYTE *p = &vLEVEL[(y * 2 * n + x * 2) * 4 + c];
						vNEXT[(y * (n / 2) + x) * 4 + c] = BYTE((p[0] + p[4] + p[n * 4] + p[n * 4 + 4] + 2) / 4);
					}
			vLEVEL.swap(vNEXT);
		}

		return bgfx::createTexture2D( uint16_t(nSize), uint16_t(nSize), true, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_MIN_ANISOTROPIC, bgfx::copy( &vDATA[0], uint32_t(vDATA.size())));
	}

	void Pass( bgfx::ViewId nView, bgfx::ProgramHandle hProgram, uint64_t dwState)
	{
		bgfx::setVertexBuffer( 0, m_hTriangle);
		bgfx::setState(dwState);
		bgfx::submit( nView, hProgram);
	}

	bgfx::UniformHandle Uniform( const char *pName, uint16_t nCount, bgfx::UniformType::Enum nType = bgfx::UniformType::Vec4)
	{
		bgfx::UniformHandle h = bgfx::createUniform( pName, nType, nCount);
		m_vUNIFORM.push_back(h);
		return h;
	}

	bgfx::ProgramHandle Program( const char *pVS, const char *pFS)
	{
		bgfx::ProgramHandle h = bgfx::createProgram( Shader(pVS), Shader(pFS), true);
		m_vPROGRAM.push_back(h);
		return h;
	}

	static bgfx::ShaderHandle Shader( const char *pName)
	{
		for( size_t i=0; i<sizeof(g_vPOSTSHADER) / sizeof(g_vPOSTSHADER[0]); i++)
			if(!strcmp( pName, g_vPOSTSHADER[i].m_pName))
			{
				const TPOSTSHADER& s = g_vPOSTSHADER[i];
				bool bVulkan = bgfx::getRendererType() == bgfx::RendererType::Vulkan;

				return bgfx::createShader(bgfx::makeRef( bVulkan ? s.m_pSPIRV : s.m_pDX11, bVulkan ? s.m_nSPIRV : s.m_nDX11));
			}

		return BGFX_INVALID_HANDLE;
	}

	// Once per device: 0 not tried, 1 ready, 2 not possible here.
	BOOL Init()
	{
		if(m_nInit)
			return m_nInit == 1;
		m_nInit = 2;

		bgfx::RendererType::Enum nType = bgfx::getRendererType();
		if( nType != bgfx::RendererType::Direct3D11 && nType != bgfx::RendererType::Direct3D12 && nType != bgfx::RendererType::Vulkan )
			return FALSE;

		m_nDepthFormat = bgfx::TextureFormat::D24S8;
		if(!bgfx::isTextureValid( 0, false, 1, m_nDepthFormat, BGFX_TEXTURE_RT))
			m_nDepthFormat = bgfx::TextureFormat::D32F;

		if( !bgfx::isTextureValid( 0, false, 1, m_nDepthFormat, BGFX_TEXTURE_RT) ||
			!bgfx::isTextureValid( 0, false, 1, bgfx::TextureFormat::RGBA16F, BGFX_TEXTURE_RT) ||
			!bgfx::isTextureValid( 0, false, 1, bgfx::TextureFormat::RG16F, BGFX_TEXTURE_RT) ||
			!bgfx::isTextureValid( 0, false, 1, bgfx::TextureFormat::D32F, BGFX_TEXTURE_RT | BGFX_SAMPLER_COMPARE_LEQUAL) )
			return FALSE;

		static const FLOAT vTRIANGLE[] = { -1.0f, 1.0f, 0.0f, 3.0f, 1.0f, 0.0f, -1.0f, -3.0f, 0.0f };
		bgfx::VertexLayout vLAYOUT;
		vLAYOUT.begin().add( bgfx::Attrib::Position, 3, bgfx::AttribType::Float).end();
		m_hTriangle = bgfx::createVertexBuffer( bgfx::makeRef( vTRIANGLE, sizeof(vTRIANGLE)), vLAYOUT);

		MakeTuft();
		MakeNoise();
		MakeRock();
		MakeCover();
		MakeSand();
		static const float quad[] = {
			-1,-1,0, 1,-1,0, 1,1,0, -1,-1,0, 1,1,0, -1,1,0 };
		m_hSpellVB = bgfx::createVertexBuffer(bgfx::makeRef(quad, sizeof(quad)), vLAYOUT);
		const auto* pixels = bgfx::alloc(SpellFX::atlasSize * SpellFX::atlasSize);
		SpellFX::makeAtlas(pixels->data);
		m_hSpellAtlas = bgfx::createTexture2D(SpellFX::atlasSize, SpellFX::atlasSize, false, 1,
			bgfx::TextureFormat::R8, 0, pixels);
		const auto crystal = SpellFX::crystalMesh();
		m_hCrystalVB = bgfx::createVertexBuffer(bgfx::copy(crystal.data(), uint32_t(crystal.size() * sizeof(float))), vLAYOUT);
		LoadSpellBook();
		m_hSSpellBook = Uniform("s_spellBook", 1, bgfx::UniformType::Sampler);
		m_hSpell = Uniform("u_spell", 2);
		m_hSSpell = Uniform("s_spellAtlas", 1, bgfx::UniformType::Sampler);
		MakeGround();

		m_hCOVER = Uniform( "u_cCover", 4);
		m_hWFALL = Uniform( "u_wFall", 5);
		m_hMIST = Uniform( "u_mMist", 11);
		m_hSAND = Uniform( "u_sSand", 4);
		m_hSMISTMAP = Uniform( "s_ground", 1, bgfx::UniformType::Sampler);
		m_hRVIEW = Uniform( "u_rView", 5);
		m_hRROCK = Uniform( "u_rRock", 3);
		m_hSROCK = Uniform( "s_rock", 1, bgfx::UniformType::Sampler);
		m_hGRASS = Uniform( "u_gGrass", 5);
		m_hGFOG = Uniform( "u_gFog", 3);
		m_hSWORLD = Uniform( "u_sWorld", MAX_BONES * 3);
		m_hSVS = Uniform( "u_sVS", 2);
		m_hSTEX = Uniform( "u_sTex", 3);
		m_hSPS = Uniform( "u_sPS", 1);
		m_hCAM = Uniform( "u_pCam", 6);
		m_hAO = Uniform( "u_pAO", 1);
		m_hAPPLY = Uniform( "u_pApply", 5);
		m_hLIGHT = Uniform( "u_pLight", 6);
		m_hTONE = Uniform( "u_pTone", 3);
		m_hSBOUNCE = Uniform( "s_pBounce", 1, bgfx::UniformType::Sampler);
		m_hBLOOM = Uniform( "u_pBloom", 1);
		m_hGRADE = Uniform( "u_pGrade", 2);
		m_hFINAL = Uniform( "u_pFinal", 2);
		m_hTAA = Uniform( "u_pTaa", 5);
		m_hMWORLD = Uniform( "u_mWorld", MAX_BONES * 3);
		m_hMVIEW = Uniform( "u_mView", 13);
		m_hSHISTORY = Uniform( "s_pHistory", 1, bgfx::UniformType::Sampler);
		m_hSMOVE = Uniform( "s_pMove", 1, bgfx::UniformType::Sampler);
		m_hWWORLD = Uniform( "u_wWorld", 3);
		m_hWVP = Uniform( "u_wVP", 4);
		m_hWWATER = Uniform( "u_wWater", 4);
		m_hSNOISE = Uniform( "s_noise", 1, bgfx::UniformType::Sampler);
		m_hSTEXTURE = Uniform( "s_sTex", 1, bgfx::UniformType::Sampler);
		m_hSDEPTH = Uniform( "s_pDepth", 1, bgfx::UniformType::Sampler);
		m_hSAO = Uniform( "s_pAO", 1, bgfx::UniformType::Sampler);
		m_hSSHADOW = Uniform( "s_pShadow", 1, bgfx::UniformType::Sampler);
		m_hSCOLOR = Uniform( "s_pColor", 1, bgfx::UniformType::Sampler);
		m_hSBLOOM = Uniform( "s_pBloom", 1, bgfx::UniformType::Sampler);

		m_hAOPROGRAM = Program( "post_vs", "post_ao_fs");
		m_hAPPLYPROGRAM = Program( "post_vs", "post_apply_fs");
		m_hDOWNPROGRAM = Program( "post_vs", "post_down_fs");
		m_hUPPROGRAM = Program( "post_vs", "post_up_fs");
		m_hGRADEPROGRAM = Program( "post_vs", "post_grade_fs");
		m_hFINALPROGRAM = Program( "post_vs", "post_final_fs");
		m_hTAAPROGRAM = Program( "post_vs", "post_taa_fs");
		m_vMOVEPROGRAM[0] = Program( "post_move_vs_00", "post_move_fs");
		m_vMOVEPROGRAM[1] = Program( "post_move_vs_01", "post_move_fs");
		m_vMOVEPROGRAM[2] = Program( "post_move_vs_10", "post_move_fs");
		m_vMOVEPROGRAM[3] = Program( "post_move_vs_11", "post_move_fs");
		m_hROCKPROGRAM = Program( "post_rock_vs", "post_rock_fs");
		m_hWATERPROGRAM = Program( "post_water_vs", "post_water_fs");
		m_hCOVERPROGRAM = Program( "post_cover_vs", "post_grass_fs");
		m_hMISTPROGRAM = Program( "post_vs", "post_mist_fs");
		m_hMISTUPPROGRAM = Program( "post_vs", "post_mistup_fs");
		m_hSANDPROGRAM = Program( "post_sand_vs", "post_sand_fs");
		m_hSpellProgram = Program("post_spell_vs", "post_spell_fs");
		m_hIceProgram = Program("post_ice_vs", "post_ice_fs");
		m_hFlowProgram = Program("post_flow_vs", "post_flow_fs");
		m_hFALLPROGRAM = Program( "post_fall_vs", "post_fall_fs");
		m_hGRASSPROGRAM = Program( "post_grass_vs", "post_grass_fs");
		m_vSHADOWPROGRAM[0] = Program( "post_shadow_vs_00", "post_shadow_fs");
		m_vSHADOWPROGRAM[1] = Program( "post_shadow_vs_01", "post_shadow_fs");
		m_vSHADOWPROGRAM[2] = Program( "post_shadow_vs_10", "post_shadow_fs");
		m_vSHADOWPROGRAM[3] = Program( "post_shadow_vs_11", "post_shadow_fs");

		for( size_t i=0; i<m_vPROGRAM.size(); i++)
			if(!bgfx::isValid(m_vPROGRAM[i]))
				return FALSE;

		m_nInit = 1;
		return TRUE;
	}

	bgfx::TextureHandle Texture( UINT nW, UINT nH, bgfx::TextureFormat::Enum nFormat, uint64_t dwFlags = 0)
	{
		bgfx::TextureHandle h = bgfx::createTexture2D( uint16_t(nW), uint16_t(nH), false, 1, nFormat, BGFX_TEXTURE_RT | dwFlags);
		m_vTEXTURE.push_back(h);
		return h;
	}

	bgfx::FrameBufferHandle Target( bgfx::TextureHandle h1, bgfx::TextureHandle h2 = BGFX_INVALID_HANDLE)
	{
		bgfx::TextureHandle v[2] = { h1, h2 };
		bgfx::FrameBufferHandle h = bgfx::createFrameBuffer( bgfx::isValid(h2) ? 2 : 1, v, false);
		m_vTARGET.push_back(h);
		return h;
	}

	BOOL Resize( UINT nWidth, UINT nHeight)
	{
		if( nWidth == m_nWidth && nHeight == m_nHeight && !m_vTARGET.empty() )
			return TRUE;

		ReleaseTargets();
		if( nWidth < 64 || nHeight < 64 )
			return FALSE;

		m_nWidth = nWidth;
		m_nHeight = nHeight;

		m_hColor = Texture( nWidth, nHeight, bgfx::TextureFormat::RGBA16F);
		m_hDepth = Texture( nWidth, nHeight, m_nDepthFormat);
		m_hCopy = bgfx::createTexture2D( uint16_t(nWidth), uint16_t(nHeight), false, 1, bgfx::TextureFormat::RGBA16F, BGFX_TEXTURE_BLIT_DST);
		m_vTEXTURE.push_back(m_hCopy);
		m_hWorldFB = Target( m_hColor, m_hDepth);
		m_hColorFB = Target(m_hColor);
		m_hMoveTex = Texture( nWidth, nHeight, bgfx::TextureFormat::RGBA16F);
		m_hMoveFB = Target( m_hMoveTex, Texture( nWidth, nHeight, m_nDepthFormat, BGFX_TEXTURE_RT_WRITE_ONLY));
		for( int i=0; i<2; i++)
		{
			m_vHISTORYTEX[i] = Texture( nWidth, nHeight, bgfx::TextureFormat::RGBA16F);
			m_vHISTORYFB[i] = Target(m_vHISTORYTEX[i]);
		}
		m_bOldView = FALSE;
		m_hAOTex = Texture( nWidth / 2, nHeight / 2, bgfx::TextureFormat::RGBA16F);
		m_hBounceTex = Texture( nWidth / 2, nHeight / 2, bgfx::TextureFormat::RGBA16F);
		m_hAOFB = Target( m_hAOTex, m_hBounceTex);
		m_hMistTex = Texture( nWidth / 2, nHeight / 2, bgfx::TextureFormat::RGBA16F);
		m_hMistFB = Target(m_hMistTex);
		m_hGradeTex = Texture( nWidth, nHeight, bgfx::TextureFormat::BGRA8);
		m_hGradeFB = Target(m_hGradeTex);
		m_hShadowTex = Texture( SHADOW_SIZE * CASCADES, SHADOW_SIZE, bgfx::TextureFormat::D32F, BGFX_SAMPLER_COMPARE_LEQUAL | BGFX_SAMPLER_UVW_CLAMP);
		m_hShadowFB = Target(m_hShadowTex);

		for( int i=0; i<BLOOM_LEVELS; i++)
		{
			m_vBLOOMTEX[i] = Texture( Level( nWidth, i + 1), Level( nHeight, i + 1), bgfx::TextureFormat::RGBA16F);
			m_vBLOOMFB[i] = Target(m_vBLOOMTEX[i]);
		}

		for( size_t i=0; i<m_vTARGET.size(); i++)
			if(!bgfx::isValid(m_vTARGET[i]))
			{
				ReleaseTargets();
				m_nInit = 2;
				return FALSE;
			}

		return TRUE;
	}

	void ReleaseTargets()
	{
		m_bFarValid = FALSE;
		for( size_t i=0; i<m_vTARGET.size(); i++)
			if(bgfx::isValid(m_vTARGET[i]))
				bgfx::destroy(m_vTARGET[i]);
		m_vTARGET.clear();

		for( size_t i=0; i<m_vTEXTURE.size(); i++)
			if(bgfx::isValid(m_vTEXTURE[i]))
				bgfx::destroy(m_vTEXTURE[i]);
		m_vTEXTURE.clear();

		m_nWidth = m_nHeight = 0;
	}

public:
	TPOSTFXOPTION m_vOPT;

private:
	BOOL m_bOn = FALSE;
	DWORD m_dwPoll = 0;
	time_t m_nTime = 0;
	int m_nInit = 0;

	TWORLDFX m_vWORLD = {};
	BOOL m_bShadow = FALSE;
	D3DXVECTOR3 m_vSUN = D3DXVECTOR3( 0.0f, -1.0f, 0.0f);
	DWORD m_dwSunTick = 0;
	FLOAT m_vHALF[CASCADES] = {};
	D3DXVECTOR3 m_vCENTER[CASCADES];
	D3DXMATRIX m_vLIGHTVIEW[CASCADES];
	D3DXMATRIX m_vLIGHTPROJ[CASCADES];
	bgfx::ViewId m_vSHADOWVIEW[CASCADES] = {};
	BOOL m_bFarNow = TRUE;			// the far cascade is drawn in this frame
	BOOL m_bFarValid = FALSE;
	DWORD m_dwFarTick = 0;
	D3DXVECTOR3 m_vFARFOCUS = D3DXVECTOR3( 0, 0, 0);
	FLOAT m_vCAM[24] = {};
	FLOAT m_vAPPLY[20] = {};
	FLOAT m_vTONE[12] = {};
	D3DXVECTOR3 m_vAREA = D3DXVECTOR3( 1.0f, 1.0f, 1.0f);
	DWORD m_dwToneTick = 0;
	bgfx::TextureHandle m_hBounceTex;
	bgfx::UniformHandle m_hTONE, m_hSBOUNCE;
	FLOAT m_vLIGHTROW[24] = {};
	FLOAT m_fTime = 0.0f;
	BOOL m_bCopied = FALSE;
	bgfx::TextureHandle m_hCopy = BGFX_INVALID_HANDLE;
	bgfx::ProgramHandle m_hWATERPROGRAM;
	bgfx::UniformHandle m_hWWORLD, m_hWVP, m_hWWATER, m_hSNOISE;
	D3DXMATRIX m_vINVVIEW;

	struct TGRASSDRAW
	{
		const TGRASSTUFT *m_pTUFT;
		UINT m_nCount;
		FLOAT m_fDist;
		int m_nKind;
	};

	std::vector<TGRASSDRAW> m_vCOVER;
	bgfx::VertexBufferHandle m_hCoverVB = BGFX_INVALID_HANDLE;
	bgfx::IndexBufferHandle m_hCoverIB = BGFX_INVALID_HANDLE;
	UINT m_vCOVERSTART[TGROUNDCOVER_COUNT + 1] = {};
	bgfx::ProgramHandle m_hCOVERPROGRAM, m_hFALLPROGRAM;
	bgfx::UniformHandle m_hCOVER, m_hWFALL;
	bgfx::TextureHandle m_hGround = BGFX_INVALID_HANDLE;
	DWORD m_dwGroundID = 0;
	DWORD m_dwGround = 0;
	FLOAT m_fGroundTile = 0.0f;

	struct TSPRAY
	{
		D3DXVECTOR3 m_vPOS;
		FLOAT m_fRadius;
		FLOAT m_fStrength;
		DWORD m_dwSeen;
		FLOAT m_fTop;
		FLOAT m_fWater;				// the waterfall goes on below the water it falls into
	};

	std::vector<TSPRAY> m_vSPRAY;
	FLOAT m_vSOIL[3] = { 0.3f, 0.3f, 0.3f };
	FLOAT m_vMISTFROM[2] = {};
	FLOAT m_fMistTime = 0.0f;
	FLOAT m_fTown = 0.0f;
	enum { SAND_GRAINS = 12000 };
	FLOAT m_fSand = 0.0f;
	bgfx::VertexBufferHandle m_hSandVB = BGFX_INVALID_HANDLE;
	bgfx::IndexBufferHandle m_hSandIB = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle m_hSAND;
	bgfx::ProgramHandle m_hSANDPROGRAM;
	SpellFX::Batches m_vSpells;
	bool m_bSpellBook = false;
	bgfx::ProgramHandle m_hSpellProgram, m_hIceProgram, m_hFlowProgram;
	bgfx::VertexBufferHandle m_hCrystalVB = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle m_hSpellBook = BGFX_INVALID_HANDLE;
	bgfx::VertexBufferHandle m_hSpellVB = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle m_hSpellAtlas = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle m_hSpell, m_hSSpell, m_hSSpellBook;
	BOOL m_bMistMap = FALSE;
	bgfx::TextureHandle m_hMistMap = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle m_hMistTex;
	bgfx::FrameBufferHandle m_hMistFB;
	bgfx::ProgramHandle m_hMISTPROGRAM, m_hMISTUPPROGRAM;
	bgfx::UniformHandle m_hMIST, m_hSMISTMAP;

	std::vector<TGRASSDRAW> m_vGRASS;
	D3DCOLOR m_dwGrassLight = 0xFFFFFFFF;
	D3DCOLOR m_dwFogColor = 0;
	bgfx::VertexBufferHandle m_hTuftVB = BGFX_INVALID_HANDLE;
	bgfx::IndexBufferHandle m_hTuftIB = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle m_hNoise = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle m_hRock = BGFX_INVALID_HANDLE;
	bgfx::ProgramHandle m_hROCKPROGRAM;
	bgfx::UniformHandle m_hRVIEW, m_hRROCK, m_hSROCK;
	bgfx::UniformHandle m_hGRASS, m_hGFOG;
	bgfx::ProgramHandle m_hGRASSPROGRAM;

	UINT m_nWidth = 0;
	UINT m_nHeight = 0;
	UINT m_nOutWidth = 1;		// of the screen
	UINT m_nOutHeight = 1;

	// Smoothing over time.
	BOOL m_bSmooth = FALSE;
	BOOL m_bHistory = FALSE;
	BOOL m_bOldView = FALSE;
	DWORD m_dwSmoothTick = 0;
	int m_nHistory = 0;
	int m_nPhase = 0;
	FLOAT m_vOFFSET[2] = {};
	D3DXVECTOR3 m_vOLDCAM = D3DXVECTOR3( 0, 0, 0);
	D3DXMATRIX m_vOLDTURN;
	D3DXMATRIX m_vOLDPROJ;
	FLOAT m_vMOVEVIEW[52] = {};
	FLOAT m_vTAA[20] = {};
	bgfx::ViewId m_nMoveView = 0;
	bgfx::TextureHandle m_hMoveTex, m_vHISTORYTEX[2];
	bgfx::FrameBufferHandle m_hMoveFB, m_vHISTORYFB[2];
	bgfx::UniformHandle m_hTAA, m_hMWORLD, m_hMVIEW, m_hSHISTORY, m_hSMOVE;
	bgfx::ProgramHandle m_hTAAPROGRAM, m_vMOVEPROGRAM[4];
	bgfx::TextureFormat::Enum m_nDepthFormat = bgfx::TextureFormat::D24S8;

	std::vector<bgfx::ProgramHandle> m_vPROGRAM;
	std::vector<bgfx::UniformHandle> m_vUNIFORM;
	std::vector<bgfx::TextureHandle> m_vTEXTURE;
	std::vector<bgfx::FrameBufferHandle> m_vTARGET;

	bgfx::VertexBufferHandle m_hTriangle = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle m_hSWORLD, m_hSVS, m_hSTEX, m_hSPS, m_hCAM, m_hAO, m_hAPPLY, m_hLIGHT, m_hBLOOM, m_hGRADE, m_hFINAL;
	bgfx::UniformHandle m_hSTEXTURE, m_hSDEPTH, m_hSAO, m_hSSHADOW, m_hSCOLOR, m_hSBLOOM;
	bgfx::ProgramHandle m_hAOPROGRAM, m_hAPPLYPROGRAM, m_hDOWNPROGRAM, m_hUPPROGRAM, m_hGRADEPROGRAM, m_hFINALPROGRAM;
	bgfx::ProgramHandle m_vSHADOWPROGRAM[4];
	bgfx::TextureHandle m_hColor, m_hDepth, m_hAOTex, m_hGradeTex, m_hShadowTex, m_vBLOOMTEX[BLOOM_LEVELS];
	bgfx::FrameBufferHandle m_hWorldFB, m_hColorFB, m_hAOFB, m_hGradeFB, m_hShadowFB, m_vBLOOMFB[BLOOM_LEVELS];
};
