#pragma once

// client.log next to the exe: when the client started, why it ended, and what broke. A client
// that is gone without a last line was ended from outside or by Windows itself.

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

inline void TClientLog( const char *pFORMAT, ...)
{
#ifdef _WIN32
	char vPATH[MAX_PATH];
	DWORD dwLength = ::GetModuleFileNameA( NULL, vPATH, MAX_PATH);

	while( dwLength && vPATH[dwLength - 1] != '\\' )
		dwLength--;
	if( !dwLength || dwLength + 16 > MAX_PATH )
		return;
	strcpy_s( &vPATH[dwLength], MAX_PATH - dwLength, "client.log");

	char vTEXT[1200];
	SYSTEMTIME t;
	::GetLocalTime(&t);
	int nHead = sprintf_s( vTEXT, "%04d-%02d-%02d %02d:%02d:%02d.%03d [%lu:%lu] ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, ::GetCurrentProcessId(), ::GetCurrentThreadId());

	va_list vARGS;
	va_start( vARGS, pFORMAT);
	_vsnprintf_s( &vTEXT[nHead], sizeof(vTEXT) - nHead - 2, _TRUNCATE, pFORMAT, vARGS);
	va_end(vARGS);
	strcat_s( vTEXT, "\r\n");

	// Windows' own calls: this also runs while the heap or the C library is broken.
	HANDLE hFILE = ::CreateFileA( vPATH, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if( hFILE == INVALID_HANDLE_VALUE )
		return;
	DWORD dwDONE;
	::WriteFile( hFILE, vTEXT, DWORD(strlen(vTEXT)), &dwDONE, NULL);
	::CloseHandle(hFILE);
#endif
}
