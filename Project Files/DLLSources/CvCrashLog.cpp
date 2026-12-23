#include "CvGameCoreDLL.h"
#include "CvCrashLog.h"
#include <stdio.h>

extern const char* szGitVersion;

namespace
{
	LPTOP_LEVEL_EXCEPTION_FILTER s_pPrevious = NULL;
	bool s_bWritten = false;

#pragma pack(push, 4)
	struct CrashDumpInfo // MINIDUMP_EXCEPTION_INFORMATION
	{
		DWORD ThreadId;
		PEXCEPTION_POINTERS ExceptionPointers;
		BOOL ClientPointers;
	};
#pragma pack(pop)
	typedef BOOL (WINAPI *WriteDumpFunction)(HANDLE, DWORD, HANDLE, int, void*, void*, void*);

	void write(EXCEPTION_POINTERS* pInfo)
	{
		char szFolder[MAX_PATH];
		char szFile[MAX_PATH + 32];
		const DWORD iLength = GetTempPathA(MAX_PATH, szFolder);
		if (iLength == 0 || iLength >= MAX_PATH)
		{
			return;
		}

		const DWORD iBase = (DWORD)GetModuleHandleA("CvGameCoreDLL.dll");
		DWORD iSize = 0;
		if (iBase != 0)
		{
			const IMAGE_DOS_HEADER* pDos = (const IMAGE_DOS_HEADER*)iBase;
			iSize = ((const IMAGE_NT_HEADERS*)(iBase + pDos->e_lfanew))->OptionalHeader.SizeOfImage;
		}

		sprintf(szFile, "%sMenfolkCrash.txt", szFolder);
		FILE* pFile = fopen(szFile, "w");
		if (pFile != NULL)
		{
			const EXCEPTION_RECORD& kRecord = *pInfo->ExceptionRecord;
			const CONTEXT& kContext = *pInfo->ContextRecord;
			SYSTEMTIME kTime;
			GetLocalTime(&kTime);
			fprintf(pFile, "%04d-%02d-%02d %02d:%02d version %s\n", kTime.wYear, kTime.wMonth, kTime.wDay, kTime.wHour, kTime.wMinute, szGitVersion);
			fprintf(pFile, "code %08X address %08X dll %08X size %08X\n", kRecord.ExceptionCode, (DWORD)kRecord.ExceptionAddress, iBase, iSize);
			for (DWORD i = 0; i < kRecord.NumberParameters && i < 4; ++i)
			{
				fprintf(pFile, "parameter %08X\n", kRecord.ExceptionInformation[i]);
			}
			fprintf(pFile, "eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X ebp %08X esp %08X\n",
				kContext.Eax, kContext.Ebx, kContext.Ecx, kContext.Edx, kContext.Esi, kContext.Edi, kContext.Ebp, kContext.Esp);
			fflush(pFile);
			// everything on the stack which may be a return address into the DLL, as offsets
			const DWORD* pStack = (const DWORD*)kContext.Esp;
			for (int i = 0, iFound = 0; i < 4096 && iFound < 200; ++i)
			{
				if (IsBadReadPtr(pStack + i, 4))
				{
					break;
				}
				if (pStack[i] > iBase && pStack[i] < iBase + iSize)
				{
					fprintf(pFile, "stack %04X %08X\n", i * 4, pStack[i] - iBase);
					++iFound;
				}
			}
			fclose(pFile);
		}

		HMODULE hDebug = LoadLibraryA("dbghelp.dll");
		WriteDumpFunction pWriteDump = hDebug == NULL ? NULL : (WriteDumpFunction)GetProcAddress(hDebug, "MiniDumpWriteDump");
		if (pWriteDump != NULL)
		{
			sprintf(szFile, "%sMenfolkCrash.dmp", szFolder);
			HANDLE hFile = CreateFileA(szFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
			if (hFile != INVALID_HANDLE_VALUE)
			{
				CrashDumpInfo kInfo;
				kInfo.ThreadId = GetCurrentThreadId();
				kInfo.ExceptionPointers = pInfo;
				kInfo.ClientPointers = FALSE;
				pWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, 0, &kInfo, NULL, NULL);
				CloseHandle(hFile);
			}
		}
	}

	LONG WINAPI filter(EXCEPTION_POINTERS* pInfo)
	{
		if (!s_bWritten)
		{
			s_bWritten = true;
			write(pInfo);
		}
		return s_pPrevious != NULL ? s_pPrevious(pInfo) : EXCEPTION_CONTINUE_SEARCH;
	}
}

void CvCrashLog::install()
{
	LPTOP_LEVEL_EXCEPTION_FILTER pPrevious = SetUnhandledExceptionFilter(filter);
	if (pPrevious != filter)
	{
		s_pPrevious = pPrevious;
	}
}
