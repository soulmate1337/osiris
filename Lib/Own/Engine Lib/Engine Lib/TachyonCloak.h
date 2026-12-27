#pragma once

// Cloaks that move like cloth: the cloak's own chain of bones swings behind the character.
// The animation stays the shape the cloak is pulled to, so attacks, sitting and riding keep
// their look. Lengths are meters of the model, times its scale in the world.

class CTCloak
{
public:
	enum { MAX_POINT = 8, MAX_CAPSULE = 6 };

	// Forgets the movement: the next Apply starts from the animation.
	void Reset() { m_bValid = FALSE; }

	// Moves the bones of the cloak. pBone is the result of GetFrameMatrix, dwTick the time in ms
	// since the last call, 0 to only repeat the last result. FALSE when nothing was changed.
	BOOL Apply(
		LPD3DXMATRIX pBone,
		CTachyonMesh *pMESH,
		CTachyonAnimation *pANI,
		CTachyonMAP *pGROUND,
		const TCLOAKFX& vFX,
		DWORD dwTick);

protected:
	struct TCAPSULE
	{
		int m_nBONE[2];
		FLOAT m_fRadius;
		D3DXVECTOR3 m_vPOS[2];	// from the root of the chain
	};

	void Init(
		CTachyonMesh *pMESH,
		CTachyonAnimation *pANI);
	void InitBody(
		const D3DXVECTOR3 *pBIND,
		const int *pPARENT,
		int nCount);

	void Step(
		const D3DXVECTOR3 *pPOSE,
		const D3DXVECTOR3& vROOTVEL,
		const TCLOAKFX& vFX,
		FLOAT fStep);
	void KeepShape( const D3DXVECTOR3 *pPOSE);
	void Collide(
		const D3DXVECTOR3 *pPOSE,
		FLOAT fStep);

	// How far the sheet at vPOS, as wide as at this point, has to move along m_vOUT to leave the capsule.
	FLOAT GetPush(
		const D3DXVECTOR3& vPOS,
		int nPOINT,
		const TCAPSULE& vCAPSULE);

protected:
	CTachyonMesh *m_pMESH = NULL;	// the cloak all of this was made for
	int m_nBone = 0;				// bones of the chain, 0 when the mesh has none
	int m_nPoint = 0;				// their joints, and the tip when the last bone has no end
	int m_nCapsule = 0;
	int m_vBONE[MAX_POINT];
	int m_nChest = -1;				// the bone the chain hangs from
	D3DXVECTOR3 m_vTIP;				// in the space of the last bone
	FLOAT m_vSIDE[MAX_POINT][2];	// the cloth beside each point, along the x axis of the model
	TCAPSULE m_vCAPSULE[MAX_CAPSULE];

	// Points are relative to the root of the chain: far out in the world a FLOAT is too coarse.
	BOOL m_bValid = FALSE;
	D3DXVECTOR3 m_vROOT;
	D3DXVECTOR3 m_vPOS[MAX_POINT];
	D3DXVECTOR3 m_vVEL[MAX_POINT];	// in the world
	D3DXVECTOR3 m_vPOSE[MAX_POINT];	// the animation at the last call

	// Of the frame at hand.
	D3DXVECTOR3 m_vBACK;
	D3DXVECTOR3 m_vACROSS[MAX_POINT];
	D3DXVECTOR3 m_vOUT[MAX_POINT];	// off the outer face of the piece above the point
	FLOAT m_vFLOOR[MAX_POINT];
	FLOAT m_vNEAR[MAX_POINT][MAX_CAPSULE][3];	// GetPush of the animation itself
	FLOAT m_fScale = 1.0f;
};
