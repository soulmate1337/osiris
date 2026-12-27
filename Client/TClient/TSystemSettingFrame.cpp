#include "Stdafx.h"
#include "TSystemSettingFrame.h"
#include "TClientGame.h"
#include "TSettingFrame.h"
#include "TClient.h"

// A piece of a picture that others draw as a whole. TComponent::SetSrcRect would move the
// corners of the shared picture, and the whole one would then be drawn in the wrong place.
// Here the viewport cuts the piece out and the picture itself is left alone.
class CTPicturePiece : public TComponent
{
public:
	CRect m_rcPIECE;

	CTPicturePiece( TComponent *pParent, FRAMEDESC_SHAREDPTR pDesc, CRect rcPIECE)
		: TComponent( pParent, pDesc, false), m_rcPIECE(rcPIECE)
	{
	}

	virtual HRESULT Render( DWORD dwTickCount)
	{
		CD3DImage *pIMG = m_pEnable ? m_pEnable->GetImage() : NULL;
		if( !m_bVisible || !pIMG || !CTachyonRes::m_pDEVICE )
			return S_OK;

		LPTRENDERDEVICE pDevice = CTachyonRes::m_pDEVICE->m_pDevice;
		D3DVIEWPORT9 vVIEW;
		D3DVIEWPORT9 vPIECE;
		CPoint pt( m_rc.left, m_rc.top);

		ComponentToScreen(&pt);
		pDevice->GetViewport(&vVIEW);

		CRect rcVIEW( CPoint( vVIEW.X, vVIEW.Y), CSize( vVIEW.Width, vVIEW.Height));
		CRect rc;
		if(!rc.IntersectRect( &rcVIEW, CRect(m_rcPIECE + pt)))
			return S_OK;

		vPIECE = vVIEW;
		vPIECE.X = rc.left;
		vPIECE.Y = rc.top;
		vPIECE.Width = rc.Width();
		vPIECE.Height = rc.Height();

		DWORD dwScreenX = CD3DImage::m_dwScreenX;
		DWORD dwScreenY = CD3DImage::m_dwScreenY;
		CD3DImage::m_dwScreenX = vPIECE.Width;
		CD3DImage::m_dwScreenY = vPIECE.Height;
		pDevice->SetViewport(&vPIECE);

		pIMG->SetScaleX(1.0f);
		pIMG->SetScaleY(1.0f);
		pIMG->Render( pDevice, m_pEnable->GetColor(), pt.x - rc.left, pt.y - rc.top, NULL);

		pDevice->SetViewport(&vVIEW);
		CD3DImage::m_dwScreenX = dwScreenX;
		CD3DImage::m_dwScreenY = dwScreenY;

		return S_OK;
	}
};

// ===============================================================================
CTSystemSettingFrame::CTSystemSettingFrame(TComponent *pParent, FRAMEDESC_SHAREDPTR pDesc, CD3DDevice *pDevice)
	: ITInnerFrame(pParent, pDesc, TSETTING_FRAME_SYSTEM), m_pDevice(pDevice)
{
	static_cast<CTSettingFrame*>(pParent)->m_pSYSTEM = this;
	static const DWORD dwTSYSCHECK[TSYSTEM_CHECK_COUNT] = {
		ID_CTRLINST_WINDOW_MODE,
		ID_CTRLINST_MAP_SHADOW,
		ID_CTRLINST_MAP_SFX,
		ID_CTRLINST_D_LIGHTMAP,
		ID_CTRLINST_F_LIGHTMAP,
		ID_CTRLINST_FARIMAGE};

	static const DWORD dwMAPDETAIL[TOPTIONLEVEL_COUNT] = {
		ID_CTRLINST_MAPDETAIL_LOW,
		ID_CTRLINST_MAPDETAIL_MED,
		ID_CTRLINST_MAPDETAIL_HI};

	static const DWORD dwOBJDETAIL[TOPTIONLEVEL_COUNT] = {
		ID_CTRLINST_OBJDETAIL_LOW,
		ID_CTRLINST_OBJDETAIL_MED,
		ID_CTRLINST_OBJDETAIL_HI};

	static const DWORD dwTEXDETAIL[TEXTURE_DETAIL_COUNT] = {
		ID_CTRLINST_TEXTUREDET_LOW,
		ID_CTRLINST_TEXTUREDET_MED,
		ID_CTRLINST_TEXTUREDET_HI};

	static const DWORD dwSFXDETAIL[TOPTIONLEVEL_COUNT] = {
		ID_CTRLINST_EFFECT_LOW,
		ID_CTRLINST_EFFECT_MED,
		ID_CTRLINST_EFFECT_HI};

	static const DWORD dwTSNDCHECK[] = {
		ID_CTRLINST_CHK_MAIN_VOL,
		ID_CTRLINST_CHK_BGM_VOL,
		ID_CTRLINST_CHK_SFX_VOL};

	static const DWORD dwTSNDSLIDE[] = {
		ID_CTRLINST_MAIN_VOL,
		ID_CTRLINST_BGM_VOL,
		ID_CTRLINST_SFX_VOL};

	static LPBYTE pTOPTION[TSYSTEM_CHECK_COUNT] = {
		&pDevice->m_option.m_bWindowedMode,
		&CTClientGame::m_vTOPTION.m_bMapSHADOW,
		&CTClientGame::m_vTOPTION.m_bMapSFX,
		&CTClientGame::m_vTOPTION.m_bDungeonLIGHTMAP,
		&CTClientGame::m_vTOPTION.m_bFieldLIGHTMAP,
		&CTClientGame::m_vTOPTION.m_bFarIMAGE};

	static LPBYTE pTSNDVOLUME[] = {
		&CTachyonMedia::m_bMasterVolume,
		&CT3DMusic::m_bMasterVolume,
		&CD3DSound::m_bMasterVolume};

	static LPBYTE pTSNDCHECK[] = {
		&CTachyonMedia::m_bON,
		&CT3DMusic::m_bON,
		&CD3DSound::m_bON};

	m_pTMAPDETAILOPTION = &CTClientGame::m_vTOPTION.m_bMapDETAIL;
	m_pTOBJDETAILOPTION = &CTClientGame::m_vTOPTION.m_bObjDETAIL;
	m_bTSFXDETAILOPTION = CTachyonSFX::GetSystemOptionLOD();
	m_pTRANGEOPTION = &CTClientGame::m_vTOPTION.m_fOBJRange;
	m_pResolutionListPopup = NULL;

	for( BYTE i=0; i<TOPTIONLEVEL_COUNT; i++)
	{
		m_pTMAPDETAIL[i] = (TButton *) FindKid(dwMAPDETAIL[i]);
		m_pTOBJDETAIL[i] = (TButton *) FindKid(dwOBJDETAIL[i]);
		m_pTSFXDETAIL[i] = (TButton *) FindKid(dwSFXDETAIL[i]);
	}

	for(auto i=0; i<TEXTURE_DETAIL_COUNT; i++)
	{
		m_pTTEXDETAIL[i] = (TButton *) FindKid(dwTEXDETAIL[i]);
		m_pTTEXDETAIL[i]->m_menu[TNM_LCLICK] = GM_SELECT_TEXTURE_DETAIL;
	}

	for(auto i=0; i<TSYSTEM_CHECK_COUNT; i++)
	{
		m_pTSYSCHECK[i] = (TButton *) FindKid(dwTSYSCHECK[i]);
		m_pTSYSCHECKOPTION[i] = pTOPTION[i];
	}

	m_pTRANGESLIDE = (TScroll *) FindKid(ID_CTRLINST_OBJ_RANGE);
	m_pTRANGESLIDE->SetScrollType(FALSE);
	m_pTRANGETEXT = FindKid(ID_CTRLINST_TXT_9);

	// The fog: beside the button in the foot of the settings. The groove of the sliders is part
	// of this frame's picture, a piece of it is shown there.
	TComponent *pGROOVE = new CTPicturePiece( pParent, pDesc, CRect( 142, 217, 252, 224));
	pGROOVE->m_id = GetUniqueID();
	pGROOVE->m_bNoHIT = TRUE;
	pGROOVE->MoveComponent(CPoint( 78 - 142, 411 - 217));
	pParent->AddKid(pGROOVE);

	m_pTFOGTEXT = new TComponent( pParent, m_pTRANGETEXT->m_pDESC);
	m_pTFOGTEXT->m_id = GetUniqueID();
	m_pTFOGTEXT->SetComponentRect(CRect( 13, 406, 75, 422));
	pParent->AddKid(m_pTFOGTEXT);

	m_pTFOGSLIDE = new TScroll( pParent, m_pTRANGESLIDE->m_pDESC);
	m_pTFOGSLIDE->m_id = GetUniqueID();
	m_pTFOGSLIDE->SetComponentRect(CRect( 77, 410, 189, 419));
	m_pTFOGSLIDE->SetScrollType(FALSE);
	pParent->AddKid(m_pTFOGSLIDE);

	for(auto i=0; i<TSOUND_OPTION_COUNT; i++)
	{
		m_pTSNDCHECK[i] = (TButton *) FindKid(dwTSNDCHECK[i]);
		m_pTSNDSLIDE[i] = (TScroll *) FindKid(dwTSNDSLIDE[i]);

		m_pTSNDVOLUME[i] = pTSNDVOLUME[i];
		m_pTSNDENABLE[i] = pTSNDCHECK[i];

		m_pTSNDSLIDE[i]->SetScrollType(FALSE);
	}

	UpdateUI(pDevice);
}
// -------------------------------------------------------------------------------
CTSystemSettingFrame::~CTSystemSettingFrame()
{
}
// ===============================================================================
void CTSystemSettingFrame::UpdateUI( CD3DDevice *pDevice)
{
	for( BYTE i=0; i<TOPTIONLEVEL_COUNT; i++)
	{
		m_pTMAPDETAIL[i]->Select(i == (*m_pTMAPDETAILOPTION) ? TRUE : FALSE);
		m_pTOBJDETAIL[i]->Select(i == (*m_pTOBJDETAILOPTION) ? TRUE : FALSE);
		m_pTSFXDETAIL[i]->Select(i == m_bTSFXDETAILOPTION ? TRUE : FALSE);
	}

	for(auto i=0; i<TEXTURE_DETAIL_COUNT; i++)
		m_pTTEXDETAIL[i]->Select((i == pDevice->m_option.m_nTextureDetail) ? TRUE : FALSE);

	for(auto i=0; i<TSYSTEM_CHECK_COUNT; i++)
		m_pTSYSCHECK[i]->Select((*m_pTSYSCHECKOPTION[i]) ? TRUE : FALSE);
	m_pTRANGESLIDE->SetScrollPos( 100, INT(((*m_pTRANGEOPTION) - TMIN_RANGEOPTION) * 100.0f / (TMAX_RANGEOPTION - TMIN_RANGEOPTION)));
	m_pTFOGSLIDE->SetScrollPos( 100, INT(CTClientGame::m_fFogOPTION * 100.0f + 0.5f));
	UpdateRangeTEXT();

	for(auto i=0; i<TSOUND_OPTION_COUNT; i++)
	{
		m_pTSNDSLIDE[i]->SetScrollPos( VOLUME_MAX, (*m_pTSNDVOLUME[i]));
		m_pTSNDCHECK[i]->Select((*m_pTSNDENABLE[i]) ? TRUE : FALSE);
	}
}
// -------------------------------------------------------------------------------
void CTSystemSettingFrame::UpdateRangeTEXT()
{
	CString strTEXT;

	strTEXT.Format( _T("View %d m"), max( 75, INT(CTClientGame::GetViewDistance() + 0.5f)));
	if( m_pTRANGETEXT->m_strText != strTEXT )
		m_pTRANGETEXT->m_strText = strTEXT;

	strTEXT.Format( _T("Fog %d%%"), INT(CTClientGame::m_fFogOPTION * 100.0f + 0.5f));
	if( m_pTFOGTEXT->m_strText != strTEXT )
		m_pTFOGTEXT->m_strText = strTEXT;
}
// -------------------------------------------------------------------------------
void CTSystemSettingFrame::ApplyFOG()
{
	if(m_pTFOGSLIDE->IsVisible())
	{
		int nRange;
		int nPos;

		m_pTFOGSLIDE->GetScrollPos( nRange, nPos);
		CTClientGame::m_fFogOPTION = FLOAT(nPos) / FLOAT(nRange);
		UpdateRangeTEXT();
	}
}
// ===============================================================================
void CTSystemSettingFrame::OnLButtonDown( UINT nFlags, CPoint pt)
{
	ITInnerFrame::OnLButtonDown( nFlags, pt);

	if(IsVisible())
	{
		BYTE bTMAPDETAIL = (*m_pTMAPDETAILOPTION);
		BYTE bTOBJDETAIL = (*m_pTOBJDETAILOPTION);
		BYTE bTSFXDETAIL = m_bTSFXDETAILOPTION;

		for( BYTE i=0; i<TOPTIONLEVEL_COUNT; i++)
		{
			if( (*m_pTMAPDETAILOPTION) != i && m_pTMAPDETAIL[i]->IsStateDown() )
				bTMAPDETAIL = i;

			if( (*m_pTOBJDETAILOPTION) != i && m_pTOBJDETAIL[i]->IsStateDown() )
				bTOBJDETAIL = i;

			if( m_bTSFXDETAILOPTION != i && m_pTSFXDETAIL[i]->IsStateDown() )
				bTSFXDETAIL = i;
		}

		(*m_pTMAPDETAILOPTION) = bTMAPDETAIL;
		(*m_pTOBJDETAILOPTION) = bTOBJDETAIL;
		m_bTSFXDETAILOPTION = bTSFXDETAIL;
		CTachyonSFX::SetOptionLOD( m_bTSFXDETAILOPTION );

		for(auto i=0; i<TOPTIONLEVEL_COUNT; i++)
		{
			m_pTMAPDETAIL[i]->Select(i == (*m_pTMAPDETAILOPTION) ? TRUE : FALSE);
			m_pTOBJDETAIL[i]->Select(i == (*m_pTOBJDETAILOPTION) ? TRUE : FALSE);
			m_pTSFXDETAIL[i]->Select(i == m_bTSFXDETAILOPTION ? TRUE : FALSE);
		}

		if( (*m_pTSYSCHECKOPTION[TSYSTEM_CHECK_SCREEN_MODE]) != m_pTSYSCHECK[TSYSTEM_CHECK_SCREEN_MODE]->IsStateDown() )
			m_pCommandHandler->m_vCOMMAND.push_back(GM_TOGGLE_SCREEN_MODE);

		for(auto i=0; i<TSYSTEM_CHECK_COUNT; i++)
			(*m_pTSYSCHECKOPTION[i]) = m_pTSYSCHECK[i]->IsStateDown() ? TRUE : FALSE;

		for(auto i=0; i<TSOUND_OPTION_COUNT; i++)
			(*m_pTSNDENABLE[i]) = m_pTSNDCHECK[i]->IsStateDown() ? TRUE : FALSE;

		if((*m_pTSNDENABLE[TSOUND_OPTION_MASTER]))
		{
			if(!(*m_pTSNDENABLE[TSOUND_OPTION_SFX]))
				CTachyonRes::m_MEDIA.Stop(MEDIA_TSOUND);

			if(!(*m_pTSNDENABLE[TSOUND_OPTION_BGM]))
				CTachyonRes::m_MEDIA.Stop(MEDIA_TMUSIC);
		}
		else
		{
			CTachyonRes::m_MEDIA.Stop(MEDIA_TSOUND);
			CTachyonRes::m_MEDIA.Stop(MEDIA_TMUSIC);
		}

		theApp.SaveStdProfileSettings();
	}
}
// -------------------------------------------------------------------------------
void CTSystemSettingFrame::OnMouseMove( UINT nFlags, CPoint pt)
{
	ITInnerFrame::OnMouseMove( nFlags, pt);

	if(IsVisible())
	{
		int nRange;
		int nPos;

		m_pTRANGESLIDE->GetScrollPos( nRange, nPos);
		(*m_pTRANGEOPTION) = TMIN_RANGEOPTION + (TMAX_RANGEOPTION - TMIN_RANGEOPTION) * FLOAT(nPos) / FLOAT(nRange);

		UpdateRangeTEXT();

		for( BYTE i=0; i<TSOUND_OPTION_COUNT; i++)
		{
			m_pTSNDSLIDE[i]->GetScrollPos( nRange, nPos);
			(*m_pTSNDVOLUME[i]) = BYTE(nPos);
		}

		CTachyonRes::m_MEDIA.ResetVolume(MEDIA_TSOUND);
		CTachyonRes::m_MEDIA.ResetVolume(MEDIA_TMUSIC);
	}
}
// ===============================================================================
void CTSystemSettingFrame::ShowComponent( BOOL bVisible)
{
	if( m_bVisible != bVisible && m_bSND )
		if( bVisible && m_dwOPENSND )
			CTachyonRes::m_MEDIA.Play( MEDIA_TSOUND, m_dwOPENSND);
		else if( !bVisible && m_dwCLOSESND )
			CTachyonRes::m_MEDIA.Play( MEDIA_TSOUND, m_dwCLOSESND);

	TCOMP_LIST::iterator it = GetFirstKidsFinder();
	m_bVisible = bVisible;

	while( !EndOfKids( it ) )
	{
		TComponent* pKid = GetNextKid( it );

		if( pKid && !pKid->m_blIsCaret && (pKid != m_pResolutionListPopup || !bVisible) )
			pKid->ShowComponent( bVisible );
	}
}
