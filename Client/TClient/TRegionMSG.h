// TRegionMSG.h: the message that names the region the player walks into (ID_CTRLINST_REGION_MSG),
// and those of chapters (ID_CTRLINST_CHAPTER_MSG) and quests (ID_CTRLINST_QUEST_MSG).
//
// It fades as the UI file says, but is drawn with CTRegionArt. Without the font file, or for a
// name with letters the font lacks, it is the plain text it was.
//////////////////////////////////////////////////////////////////////

#pragma once

#define TREGIONMSG_FONT				_T(".\\Data\\Fonts\\Cinzel.ttf")

class CTRegionMSG : public TComponent
{
public:
	CTRegionMSG( TComponent *pParent, const TComponent& vSRC, BOOL bSmall = FALSE);
	virtual ~CTRegionMSG();

	virtual HRESULT Render( DWORD dwTickCount );
	virtual void ShowComponent( BOOL bVisible = TRUE);
	virtual void OnLostDevice();

	// Takes the place of pPLAIN among the kids of pParent, and deletes it.
	static TComponent *Replace( TComponent *pParent, TComponent *pPLAIN, BOOL bSmall = FALSE);

	// The first line and the smaller second one. m_strText stays what is drawn without the font.
	void SetLines( const CString& strTITLE, const CString& strSUB);

	// Messages shown at once keep clear of each other: this one stays below pABOVE.
	void SetAbove( CTRegionMSG *pABOVE) { m_pABOVE = pABOVE; }

private:
	int GetBottom() const;
	BOOL MakeArt();
	void ReleaseArt();

	BOOL m_bSmall;
	CTRegionMSG *m_pABOVE;
	int m_nBottom;					// of what was drawn last, 0 while it is hidden
	int m_nPush;					// how far down pABOVE has pushed it; kept until it is hidden

	CString m_strLINETEXT;			// the m_strText that the two lines belong to
	CString m_strLINE1;
	CString m_strLINE2;

	CString m_strART;				// the text m_pART shows
	DWORD m_dwScreenY;				// for a screen of this height
	LPTTEXTURE m_pART;
	int m_nWidth;
	int m_nHeight;
	int m_nTextTop;
};
