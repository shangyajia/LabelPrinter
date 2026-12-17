#pragma once

#include <string>
#include <memory>

#include <Windows.h>
#include <DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")

namespace Surer
{
class Dmp
{
public:
	static Dmp* Instance()
	{
		static Dmp instance;
		return &instance;
	}
	static long __stdcall UnhandleExceptionFilter(_EXCEPTION_POINTERS* ExceptionInfo)
	{
		std::wstring wDumpFile(m_strDumpFile.begin(), m_strDumpFile.end());
		HANDLE hFile = CreateFileW(wDumpFile.c_str(), GENERIC_WRITE, FILE_SHARE_WRITE, NULL, CREATE_ALWAYS,
		                           FILE_ATTRIBUTE_NORMAL, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			MINIDUMP_EXCEPTION_INFORMATION ExInfo;
			ExInfo.ThreadId = ::GetCurrentThreadId();
			ExInfo.ExceptionPointers = ExceptionInfo;
			ExInfo.ClientPointers = FALSE;
			//   write   the   dump
			BOOL bOK = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, MiniDumpNormal, &ExInfo,
			                             NULL, NULL);
			CloseHandle(hFile);
			if (!bOK)
			{
				DWORD dw = GetLastError();
				// дdump�ļ���������,�쳣����windows����
				return EXCEPTION_CONTINUE_SEARCH;
			}
			else
			{ // ���쳣������
				return EXCEPTION_EXECUTE_HANDLER;
			}
		}
		else
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}
	}
	// ����Dump�ļ����쳣ʱ���Զ����ɡ����Զ�����.dmp�ļ�����׺
	void DeclarDumpFile(std::string dmpFileName = "")
	{
		SYSTEMTIME syt;
		GetLocalTime(&syt);
		char szTime[MAX_PATH];
		sprintf_s(szTime, MAX_PATH, "%04d-%02d-%02d_%02d-%02d-%02d", syt.wYear, syt.wMonth, syt.wDay, syt.wHour,
		          syt.wMinute, syt.wSecond);
		m_strDumpFile = dmpFileName + std::string(szTime);
		m_strDumpFile += std::string(".dmp");
		SetUnhandledExceptionFilter(UnhandleExceptionFilter);
	}

private:
	inline static std::string m_strDumpFile = "";
};

} // namespace Surer