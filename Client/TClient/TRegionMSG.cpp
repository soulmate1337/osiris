#include "StdAfx.h"
#include "TRegionMSG.h"

#ifndef NOMINMAX
#undef min
#undef max
#endif
#include "TRegionArt.h"

CTRegionMSG::CTRegionMSG( TComponent *pParent, const TComponent& vSRC, BOOL bSmall)
:TComponent( pParent, vSRC), m_bSmall(bSmall), m_pABOVE(NULL), m_nBottom(0), m_nPush(0), m_dwScreenY(0), m_pART(NULL), m_nWidth(0), m_nHeight(0), m_nTextTop(0)
{
}

CTRegionMSG::~CTRegionMSG()
{
	ReleaseArt();
}

TComponent *CTRegionMSG::Replace( TComponent *pParent, TComponent *pPLAIN, BOOL bSmall)
{
	pParent->RemoveKid(pPLAIN);

	TComponent *pMSG = new CTRegionMSG( pParent, *pPLAIN, bSmall);
	pMSG->m_bUseImageClrForText = pPLAIN->m_bUseImageClrForText;
	delete pPLAIN;

	return pMSG;
}

void CTRegionMSG::SetLines( const CString& strTITLE, const CString& strSUB)
{
	m_strLINETEXT = m_strText;
	m_strLINE1 = strTITLE;
	m_strLINE2 = strSUB;
}

void CTRegionMSG::ShowComponent( BOOL bVisible)
{
	if(!bVisible)
	{
		m_nBottom = 0;
		m_nPush = 0;
	}
	TComponent::ShowComponent(bVisible);
}

int CTRegionMSG::GetBottom() const
{
	return std::max( m_nBottom, m_pABOVE ? m_pABOVE->GetBottom() : 0);
}

void CTRegionMSG::ReleaseArt()
{
	if(m_pART)
		m_pART->Release();
	m_pART = NULL;
	m_dwScreenY = 0;
}

void CTRegionMSG::OnLostDevice()
{
	ReleaseArt();
	TComponent::OnLostDevice();
}

BOOL CTRegionMSG::MakeArt()
{
	if( m_dwScreenY == CD3DImage::m_dwScreenY && m_strART == m_strText )
		return m_pART != NULL;

	ReleaseArt();
	m_strART = m_strText;
	m_dwScreenY = CD3DImage::m_dwScreenY;

	static std::vector<unsigned char> vFONT;
	static BOOL bLoaded = FALSE;
	if(!bLoaded)
	{
		bLoaded = TRUE;

		FILE *pFILE = TFileOpen( TREGIONMSG_FONT, _T("rb"));
		if(pFILE)
		{
			fseek( pFILE, 0, SEEK_END);
			long nSize = ftell(pFILE);
			fseek( pFILE, 0, SEEK_SET);

			if( nSize > 0 && nSize < (16 << 20) )
			{
				vFONT.resize(nSize);
				if( fread( &vFONT[0], 1, nSize, pFILE) != size_t(nSize) )
					vFONT.clear();
			}
			fclose(pFILE);
		}
	}

	// "Arianrod Gate(Derion)": what stands in brackets goes on a line of its own.
	CString strTITLE = m_strText;
	CString strSUB;
	strTITLE.Trim();
	while( strTITLE.Right(1) == _T(")") )
	{
		int nOPEN = strTITLE.ReverseFind(_T('('));
		if( nOPEN <= 0 )
			break;

		CString strPART = strTITLE.Mid( nOPEN + 1, strTITLE.GetLength() - nOPEN - 2);
		strPART.Trim();
		if( !strPART.IsEmpty() && !strSUB.IsEmpty() )
			strPART += _T(" - ");
		strSUB = strPART + strSUB;
		strTITLE = strTITLE.Left(nOPEN);
		strTITLE.Trim();
	}

	if( !m_strLINE1.IsEmpty() && m_strLINETEXT == m_strText )
	{
		strTITLE = m_strLINE1;
		strSUB = m_strLINE2;
	}

	CTRegionArt vART;
	CStringW strTITLEW(strTITLE);
	CStringW strSUBW(strSUB);
	float fSIZE = m_bSmall ? std::max( 11.0f, float(m_dwScreenY) * 0.0160f) : std::max( 16.0f, float(m_dwScreenY) * 0.0265f);
	if( !vART.Draw( vFONT, std::wstring((LPCWSTR) strTITLEW), std::wstring((LPCWSTR) strSUBW), fSIZE, int(CD3DImage::m_dwScreenX), !m_bSmall) )
		return FALSE;

	LPTRENDERDEVICE pDEVICE = CTachyonRes::m_pDEVICE->m_pDevice;
	D3DLOCKED_RECT vRECT;
	if(FAILED(pDEVICE->CreateTexture( vART.m_nWidth, vART.m_nHeight, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &m_pART, NULL)))
	{
		m_pART = NULL;
		return FALSE;
	}
	if(FAILED(m_pART->LockRect( 0, &vRECT, NULL, 0)))
	{
		m_pART->Release();
		m_pART = NULL;
		return FALSE;
	}
	for( int y=0; y<vART.m_nHeight; y++)
		memcpy( (LPBYTE) vRECT.pBits + y * vRECT.Pitch, &vART.m_vPIXEL[size_t(y) * vART.m_nWidth], vART.m_nWidth * sizeof(DWORD));
	m_pART->UnlockRect(0);

	m_nWidth = vART.m_nWidth;
	m_nHeight = vART.m_nHeight;
	m_nTextTop = vART.m_nTextTop;

	return TRUE;
}

HRESULT CTRegionMSG::Render( DWORD dwTickCount )
{
	LPIMAGESET pIMAGE = GetDefaultImage();

	if( !m_bVisible || !CTachyonRes::m_pDEVICE || !pIMAGE || m_strText.IsEmpty() || !MakeArt() )
		return TComponent::Render(dwTickCount);

	// Moves the fade on.
	HRESULT hr = DrawDefault(dwTickCount);
	if(FAILED(hr))
		return hr;

	DWORD dwALPHA = pIMAGE->GetColor() >> 24;
	if(!dwALPHA)
	{
		m_nBottom = 0;
		return S_OK;
	}

	CPoint pt( m_rc.left, m_rc.top);
	ComponentToScreen(&pt);
	float fX = float(int(CD3DImage::m_dwScreenX) - m_nWidth) / 2;
	fX = floorf(fX) - 0.5f;

	// The margins of the pictures may overlap, what is written on them not.
	int nTOP = pt.y - m_nTextTop;
	if(m_pABOVE)
		m_nPush = std::max( m_nPush, m_pABOVE->GetBottom() - nTOP);
	nTOP += m_nPush;
	m_nBottom = nTOP + m_nHeight - m_nTextTop / 2;
	float fY = float(nTOP) - 0.5f;

	TVERTEX vVERTEX[4] = {
		{ fX, fY, 0.0f, 1.0f, 0.0f, 0.0f },
		{ fX + m_nWidth, fY, 0.0f, 1.0f, 1.0f, 0.0f },
		{ fX, fY + m_nHeight, 0.0f, 1.0f, 0.0f, 1.0f },
		{ fX + m_nWidth, fY + m_nHeight, 0.0f, 1.0f, 1.0f, 1.0f }};

	// As CD3DImage::Render.
	LPTRENDERDEVICE pDEVICE = CTachyonRes::m_pDEVICE->m_pDevice;
	pDEVICE->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	pDEVICE->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	pDEVICE->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	pDEVICE->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
	pDEVICE->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	pDEVICE->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	pDEVICE->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
	pDEVICE->SetTextureStageState( 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	pDEVICE->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	pDEVICE->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	pDEVICE->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	pDEVICE->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	pDEVICE->SetRenderState( D3DRS_ALPHAFUNC, D3DCMP_GREATER);
	pDEVICE->SetRenderState( D3DRS_ALPHAREF, 0x00000000);
	pDEVICE->SetRenderState( D3DRS_ALPHATESTENABLE, TRUE);
	pDEVICE->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	pDEVICE->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	pDEVICE->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID);
	pDEVICE->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);
	pDEVICE->SetRenderState( D3DRS_TEXTUREFACTOR, (dwALPHA << 24) | 0x00FFFFFF);
	pDEVICE->SetRenderState( D3DRS_ZWRITEENABLE, FALSE);
	pDEVICE->SetRenderState( D3DRS_ZENABLE, FALSE);
	pDEVICE->SetFVF(T3DFVF_TVERTEX);
	pDEVICE->SetTexture( 0, m_pART);
	pDEVICE->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, vVERTEX, sizeof(TVERTEX));
	pDEVICE->SetTexture( 0, NULL);

	return S_OK;
}
