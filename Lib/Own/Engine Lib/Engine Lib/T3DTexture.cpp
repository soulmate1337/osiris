#include "StdAfx.h"

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

void CT3DTexture::SaveImageFile(LPCSTR strFileName, D3DXIMAGE_FILEFORMAT destFormat, LPTTEXTURE pTEX)
{
	//	LPTTEXTURE pTEX = GetTEX();
	D3DXSaveTextureToFile(
		strFileName,
		destFormat,
		pTEX,
		NULL);
}

CT3DTexture::CT3DTexture()
{
	m_dwHD = 0;
	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}

CT3DTexture::~CT3DTexture()
{
	ReleaseDATA();
}

// Reads the files of the finer textures in a thread of its own. Until one is there the game's own
// texture is shown: reading them where they are first drawn stops the picture for a moment
// whenever a town or a crowd comes into view.
class CTHDReader
{
public:
	// FALSE while the file of this texture is not there yet; asks for it the first time. An empty
	// vDATA: it cannot be read.
	BOOL Take( DWORD dwID, std::vector<BYTE>& vDATA)
	{
		std::lock_guard<std::mutex> vLOCK(m_vMUTEX);

		std::map< DWORD, std::vector<BYTE> >::iterator itDONE = m_mapDONE.find(dwID);
		if( itDONE != m_mapDONE.end() )
		{
			LONGLONG nNow = Now();
			if( nNow < m_nNext )
				return FALSE;

			vDATA.swap((*itDONE).second);
			m_nDone -= vDATA.size();
			m_mapDONE.erase(itDONE);
			m_vORDER.erase( std::find( m_vORDER.begin(), m_vORDER.end(), dwID));
			return TRUE;
		}

		if( m_vWAIT.insert(dwID).second )
		{
			m_vQUEUE.push_back(dwID);
			if(!m_bStarted)
			{
				m_bStarted = TRUE;
				std::thread( &CTHDReader::Run, this).detach();
			}
			m_vWAKE.notify_one();
		}

		return FALSE;
	}

	static LONGLONG Now()
	{
		LARGE_INTEGER vNOW;
		QueryPerformanceCounter(&vNOW);
		return vNOW.QuadPart;
	}

	// Handing one to the device since nStart took its time. The next has to wait four times as
	// long, so that many at once are spread over some frames.
	void Pause( LONGLONG nStart)
	{
		LONGLONG nNow = Now();
		m_nNext = nNow + (nNow - nStart) * 4;
	}

	// Never destroyed: the thread sleeps in it until the process ends.
	static CTHDReader& Get()
	{
		static CTHDReader *pREADER = new CTHDReader();
		return *pREADER;
	}

private:
	CTHDReader() : m_nDone(0), m_nNext(0), m_bStarted(FALSE) {}

	void Run()
	{
		SetThreadPriority( GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);

		for(;;)
		{
			DWORD dwID;
			{
				std::unique_lock<std::mutex> vLOCK(m_vMUTEX);
				while(m_vQUEUE.empty())
					m_vWAKE.wait(vLOCK);
				dwID = m_vQUEUE.front();
				m_vQUEUE.pop_front();
			}

			std::vector<BYTE> vDATA;
			ReadHD( dwID, vDATA);

			std::lock_guard<std::mutex> vLOCK(m_vMUTEX);
			m_vWAIT.erase(dwID);
			m_nDone += vDATA.size();
			m_mapDONE[dwID].swap(vDATA);
			m_vORDER.push_back(dwID);

			// What went out of sight meanwhile is not fetched. It is asked for again when needed.
			while( m_nDone > (128 << 20) && m_vORDER.size() > 1 )
			{
				std::map< DWORD, std::vector<BYTE> >::iterator itOLD = m_mapDONE.find(m_vORDER.front());
				m_nDone -= (*itOLD).second.size();
				m_mapDONE.erase(itOLD);
				m_vORDER.pop_front();
			}
		}
	}

	static void ReadHD( DWORD dwID, std::vector<BYTE>& vDATA)
	{
		char szFILE[64];
		sprintf_s( szFILE, ".\\Data\\HD\\%08x.dds", (unsigned) dwID);

		FILE *pFILE = fopen( szFILE, "rb");
		if(!pFILE)
			return;

		fseek( pFILE, 0, SEEK_END);
		long nSize = ftell(pFILE);
		fseek( pFILE, 0, SEEK_SET);
		if( nSize > 128 && nSize < (64 << 20) )
		{
			vDATA.resize(nSize);
			if( fread( &vDATA[0], 1, nSize, pFILE) != size_t(nSize) )
				vDATA.clear();
		}
		fclose(pFILE);
	}

	std::mutex m_vMUTEX;
	std::condition_variable m_vWAKE;
	std::deque<DWORD> m_vQUEUE;					// to be read
	std::set<DWORD> m_vWAIT;					// the same and the one being read
	std::map< DWORD, std::vector<BYTE> > m_mapDONE;
	std::deque<DWORD> m_vORDER;					// of m_mapDONE, the oldest first
	size_t m_nDone;								// bytes in m_mapDONE
	LONGLONG m_nNext;
	BOOL m_bStarted;
};

// Puts the finer version of the texture in its place once it is there. When it cannot be read the
// game's own stays.
void CT3DTexture::LoadHD()
{
	std::vector<BYTE> vDATA;
	if(!CTHDReader::Get().Take( m_dwHD, vDATA))
		return;

	m_dwHD = 0;

	LONGLONG nStart = CTHDReader::Now();
	D3DXIMAGE_INFO vIMG;
	LPTTEXTURE pTEX = NULL;
	if( vDATA.empty() || FAILED(D3DXGetImageInfoFromFileInMemory( &vDATA[0], UINT(vDATA.size()), &vIMG)) )
		return;

	HRESULT hr = D3DXCreateTextureFromFileInMemoryEx(
		CTachyonRes::m_pDEVICE->m_pDevice,
		&vDATA[0],
		UINT(vDATA.size()),
		D3DX_DEFAULT,
		D3DX_DEFAULT,
		vIMG.MipLevels, 0,
		vIMG.Format,
		D3DPOOL_MANAGED,
		D3DX_FILTER_NONE,
		D3DX_DEFAULT, 0,
		NULL,
		NULL,
		&pTEX);
	CTHDReader::Get().Pause(nStart);

	if( FAILED(hr) || !pTEX )
		return;

	D3DSURFACE_DESC vOWN;
	D3DSURFACE_DESC vNEW;
	if( m_bEnabled &&
		SUCCEEDED(((LPTTEXTURE) m_pTDATA)->GetLevelDesc( 0, &vOWN)) &&
		SUCCEEDED(pTEX->GetLevelDesc( 0, &vNEW)) && vOWN.Width && vNEW.Width > vOWN.Width )
		pTEX->m_fFiner = logf( FLOAT(vNEW.Width) / FLOAT(vOWN.Width)) / logf(2.0f);

	ReleaseDATA();
	m_pTDATA = (LPBYTE) pTEX;
	m_bEnabled = TRUE;
}

LPTTEXTURE CT3DTexture::GetTEX()
{
	if( m_dwHD && m_pTDATA )
		LoadHD();

	if( !m_pTDATA || m_bEnabled )
		return (LPTTEXTURE) m_pTDATA;

	LPTTEXLOADBUF pBUF = (LPTTEXLOADBUF) m_pTDATA;
	if(!pBUF->m_pDATA)
	{
		ReleaseDATA();
		return NULL;
	}

	D3DFORMAT eFormat = D3DFMT_DXT3;
	LPBYTE pDATA = NULL;

	if(pBUF->m_dwSIZE)
	{
		pDATA = new BYTE[pBUF->m_dwSIZE];
		uLongf nSize = pBUF->m_dwSIZE;

		uncompress( pDATA, &nSize, pBUF->m_pDATA, pBUF->m_dwDATA);
		pBUF->m_dwSIZE = DWORD(nSize);
	}

	LPTTEXTURE pTEX = NULL;
	D3DXIMAGE_INFO vIMG;

	switch(pBUF->m_bFormat)
	{
	case NON_COMP	: eFormat = D3DFMT_A8R8G8B8; break;
	case DXT1		: eFormat = D3DFMT_DXT1; break;
	case DXT2		: eFormat = D3DFMT_DXT2; break;
	case DXT3		: eFormat = D3DFMT_DXT3; break;
	case DXT4		: eFormat = D3DFMT_DXT4; break;
	case DXT5		: eFormat = D3DFMT_DXT5; break;
	}

	HRESULT hr = D3DXGetImageInfoFromFileInMemory(
		pDATA ? pDATA : pBUF->m_pDATA,
		pDATA ? pBUF->m_dwSIZE : pBUF->m_dwDATA,
		&vIMG);

	if(FAILED(hr))
	{
		if(pDATA)
			delete[] pDATA;

		return NULL;
	}

	hr = D3DXCreateTextureFromFileInMemoryEx(
		CTachyonRes::m_pDEVICE->m_pDevice,
		pDATA ? pDATA : pBUF->m_pDATA,
		pDATA ? pBUF->m_dwSIZE : pBUF->m_dwDATA,
		D3DX_DEFAULT,
		D3DX_DEFAULT,
		vIMG.MipLevels, 0,
		eFormat,
		D3DPOOL_MANAGED,
		D3DX_FILTER_NONE,
		D3DX_DEFAULT, 0,
		NULL,
		NULL,
		&pTEX);

	if(pDATA)
	{
		delete[] pDATA;
		pDATA = NULL;
	}

	if( FAILED(hr) || !pTEX )
		return NULL;
	ReleaseDATA();

	m_pTDATA = (LPBYTE) pTEX;
	m_bEnabled = TRUE;

	return pTEX;
}

void CT3DTexture::LoadT3DTEX( LPBYTE pDATA,
							  DWORD dwDATA,
							  DWORD dwSIZE,
							  BYTE bFormat)
{
	LPTTEXLOADBUF pBUF = new TTEXLOADBUF();

	pBUF->m_pDATA = new BYTE[dwDATA];
	pBUF->m_bFormat = bFormat;
	pBUF->m_dwDATA = dwDATA;
	pBUF->m_dwSIZE = dwSIZE;

	memcpy( pBUF->m_pDATA, pDATA, dwDATA);
	m_pTDATA = (LPBYTE) pBUF;
}

void CT3DTexture::ReleaseDATA()
{
	if(m_pTDATA)
		if(!m_bEnabled)
		{
			LPTTEXLOADBUF pBUF = (LPTTEXLOADBUF) m_pTDATA;

			if(pBUF->m_pDATA)
			{
				delete[] pBUF->m_pDATA;
				pBUF->m_pDATA = NULL;
			}

			delete pBUF;
		}
		else
			((LPTTEXTURE) m_pTDATA)->Release();

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}


CT3DVertex::CT3DVertex()
{
	m_vTDATA.clear();

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}

CT3DVertex::~CT3DVertex()
{
	ReleaseDATA();
}

LPTVERTEXBUFFER CT3DVertex::GetVB()
{
	if(!m_pTDATA)
		return NULL;

	if(!m_bEnabled)
	{
		LPTVBLOADBUF pBUF = (LPTVBLOADBUF) m_pTDATA;

		if(!CreateVB( pBUF->m_dwSIZE, pBUF->m_dwUSE, pBUF->m_dwFVF))
			return NULL;

		delete pBUF;
	}

	while(!m_vTDATA.empty())
	{
		LPTLOADBUF pBUF = m_vTDATA.back();

		if(!UpdateT3DVB( pBUF->m_pDATA, pBUF->m_dwSIZE, pBUF->m_dwPOS))
			return NULL;

		m_vTDATA.pop_back();
		delete pBUF;
	}

	return (LPTVERTEXBUFFER) m_pTDATA;
}

BYTE CT3DVertex::CreateVB( DWORD dwSIZE,
						   DWORD dwUSE,
						   DWORD dwFVF)
{
	LPTVERTEXBUFFER pVB = NULL;

	HRESULT hr = CTachyonRes::m_pDEVICE->m_pDevice->CreateVertexBuffer(
		dwSIZE,
		dwUSE,
		dwFVF,
		D3DPOOL_MANAGED,
		&pVB,
		NULL);

	if( FAILED(hr) || !pVB )
		return FALSE;

	m_pTDATA = (LPBYTE) pVB;
	m_bEnabled = TRUE;

	return TRUE;
}

BYTE CT3DVertex::UpdateT3DVB( LPBYTE pDATA,
							  DWORD dwSIZE,
							  DWORD dwPOS)
{
	if( !m_bEnabled || !m_pTDATA )
		return FALSE;

	LPTVERTEXBUFFER pVB = (LPTVERTEXBUFFER) m_pTDATA;
	LPVOID pBUF = NULL;

	HRESULT hr = pVB->Lock( dwPOS, dwSIZE, &pBUF, 0);
	if(FAILED(hr))
		return FALSE;

	memcpy( pBUF, pDATA, dwSIZE);
	pVB->Unlock();

	return TRUE;
}

void CT3DVertex::LoadT3DVB( DWORD dwSIZE,
							DWORD dwUSE,
							DWORD dwFVF)
{
	ReleaseDATA();

	if(!CreateVB( dwSIZE, dwUSE, dwFVF))
	{
		LPTVBLOADBUF pBUF = new TVBLOADBUF();

		pBUF->m_dwSIZE = dwSIZE;
		pBUF->m_dwUSE = dwUSE;
		pBUF->m_dwFVF = dwFVF;

		m_pTDATA = (LPBYTE) pBUF;
	}
}

void CT3DVertex::LoadT3DVBDATA( LPBYTE pDATA,
							    DWORD dwSIZE,
								DWORD dwPOS)
{
	if(!UpdateT3DVB( pDATA, dwSIZE, dwPOS))
	{
		LPTLOADBUF pBUF = new TLOADBUF();

		pBUF->m_pDATA = new BYTE[dwSIZE];
		pBUF->m_dwSIZE = dwSIZE;
		pBUF->m_dwPOS = dwPOS;
		memcpy( pBUF->m_pDATA, pDATA, dwSIZE);

		m_vTDATA.push_back(pBUF);
	}
}

void CT3DVertex::ReleaseDATA()
{
	if(m_pTDATA)
		if(!m_bEnabled)
		{
			LPTVBLOADBUF pBUF = (LPTVBLOADBUF) m_pTDATA;
			delete pBUF;
		}
		else
			((LPTVERTEXBUFFER) m_pTDATA)->Release();

	while(!m_vTDATA.empty())
	{
		delete m_vTDATA.back();
		m_vTDATA.pop_back();
	}

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}


CT3DIndex::CT3DIndex()
{
	m_vTDATA.clear();

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}

CT3DIndex::~CT3DIndex()
{
	ReleaseDATA();
}

LPTINDEXBUFFER CT3DIndex::GetIB()
{
	if(!m_pTDATA)
		return NULL;

	if(!m_bEnabled)
	{
		LPTIBLOADBUF pBUF = (LPTIBLOADBUF) m_pTDATA;

		if(!CreateIB( pBUF->m_dwSIZE, pBUF->m_dwUSE, pBUF->m_nFORMAT))
			return NULL;

		delete pBUF;
	}

	while(!m_vTDATA.empty())
	{
		LPTLOADBUF pBUF = m_vTDATA.back();

		if(!UpdateT3DIB( pBUF->m_pDATA, pBUF->m_dwSIZE, pBUF->m_dwPOS))
			return NULL;

		m_vTDATA.pop_back();
		delete pBUF;
	}

	return (LPTINDEXBUFFER) m_pTDATA;
}

BYTE CT3DIndex::CreateIB( DWORD dwSIZE,
						  DWORD dwUSE,
						  D3DFORMAT nFORMAT)
{
	LPTINDEXBUFFER pIB = NULL;

	HRESULT hr = CTachyonRes::m_pDEVICE->m_pDevice->CreateIndexBuffer(
		dwSIZE,
		dwUSE,
		nFORMAT,
		D3DPOOL_MANAGED,
		&pIB,
		NULL);

	if( FAILED(hr) || !pIB )
		return FALSE;

	m_pTDATA = (LPBYTE) pIB;
	m_bEnabled = TRUE;

	return TRUE;
}

BYTE CT3DIndex::UpdateT3DIB( LPBYTE pDATA,
							 DWORD dwSIZE,
							 DWORD dwPOS)
{
	if( !m_bEnabled || !m_pTDATA )
		return FALSE;

	LPTINDEXBUFFER pIB = (LPTINDEXBUFFER) m_pTDATA;
	LPVOID pBUF = NULL;

	HRESULT hr = pIB->Lock( dwPOS, dwSIZE, &pBUF, 0);
	if(FAILED(hr))
		return FALSE;

	memcpy( pBUF, pDATA, dwSIZE);
	pIB->Unlock();

	return TRUE;
}

void CT3DIndex::LoadT3DIB( DWORD dwSIZE,
						   DWORD dwUSE,
						   D3DFORMAT nFORMAT)
{
	ReleaseDATA();

	if(!CreateIB( dwSIZE, dwUSE, nFORMAT))
	{
		LPTIBLOADBUF pBUF = new TIBLOADBUF();

		pBUF->m_dwSIZE = dwSIZE;
		pBUF->m_dwUSE = dwUSE;
		pBUF->m_nFORMAT = nFORMAT;

		m_pTDATA = (LPBYTE) pBUF;
	}
}

void CT3DIndex::LoadT3DIBDATA( LPBYTE pDATA,
							   DWORD dwSIZE,
							   DWORD dwPOS)
{
	if(!UpdateT3DIB( pDATA, dwSIZE, dwPOS))
	{
		LPTLOADBUF pBUF = new TLOADBUF();

		pBUF->m_pDATA = new BYTE[dwSIZE];
		pBUF->m_dwSIZE = dwSIZE;
		pBUF->m_dwPOS = dwPOS;
		memcpy( pBUF->m_pDATA, pDATA, dwSIZE);

		m_vTDATA.push_back(pBUF);
	}
}

void CT3DIndex::ReleaseDATA()
{
	if(m_pTDATA)
		if(!m_bEnabled)
		{
			LPTIBLOADBUF pBUF = (LPTIBLOADBUF) m_pTDATA;
			delete pBUF;
		}
		else
			((LPTINDEXBUFFER) m_pTDATA)->Release();

	while(!m_vTDATA.empty())
	{
		delete m_vTDATA.back();
		m_vTDATA.pop_back();
	}

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}


CT3DImage::CT3DImage()
{
	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}

CT3DImage::~CT3DImage()
{
	ReleaseDATA();
}

CD3DImage *CT3DImage::GetIMG()
{
	if( !m_pTDATA || m_bEnabled )
		return (CD3DImage *) m_pTDATA;

	LPTLOADBUF pBUF = (LPTLOADBUF) m_pTDATA;
	if(!pBUF->m_pDATA)
	{
		ReleaseDATA();
		return NULL;
	}
	CD3DImage *pIMG = new CD3DImage();

	if(!pIMG->LoadImageFile( CTachyonRes::m_pDEVICE->m_pDevice, pBUF->m_pDATA, pBUF->m_dwSIZE))
	{
		delete pIMG;
		return NULL;
	}
	ReleaseDATA();

	m_pTDATA = (LPBYTE) pIMG;
	m_bEnabled = TRUE;

	return pIMG;
}

void CT3DImage::LoadT3DIMG( LPBYTE pDATA,
						    DWORD dwSIZE)
{
	CD3DImage *pIMG = new CD3DImage();
	ReleaseDATA();

	if(pIMG->LoadImageFile( CTachyonRes::m_pDEVICE->m_pDevice, pDATA, dwSIZE))
	{
		m_pTDATA = (LPBYTE) pIMG;
		m_bEnabled = TRUE;
	}
	else
	{
		LPTLOADBUF pBUF = new TLOADBUF();

		pBUF->m_pDATA = new BYTE[dwSIZE];
		pBUF->m_dwSIZE = dwSIZE;
		memcpy( pBUF->m_pDATA, pDATA, dwSIZE);

		m_pTDATA = (LPBYTE) pBUF;
		delete pIMG;
	}
}

void CT3DImage::ReleaseDATA()
{
	if(m_pTDATA)
		if(m_bEnabled)
			delete (CD3DImage *) m_pTDATA;
		else
			delete (LPTLOADBUF) m_pTDATA;

	m_bEnabled = FALSE;
	m_pTDATA = NULL;
}
