/*
 * FxSound file-open helper adapted for the embedded DSP build.
 * Upstream: https://github.com/fxsound2/fxsound-app
 * Pinned revision: 7d854a228120aaa425f40215816bd79309d27cf9
 *
 * This contains only the two file-open entry points used by the embedded
 * FxSound DSP. It intentionally excludes the desktop application's wider
 * file-management and driver dependencies.
 */
#include "codedefs.h"
#include "File.h"
#include "pt_defs.h"

#include <cwchar>

FILE PT_DECLSPEC *fileOpen_Wide(wchar_t* path, const wchar_t* mode, CSlout* logger)
{
	if (path == nullptr || mode == nullptr)
		return nullptr;

	FILE* stream = nullptr;
	const errno_t result = _wfopen_s(&stream, path, mode);
	if (result != 0)
	{
		if (logger != nullptr)
			logger->Error_Wide(FIRST_LINE, L"FxSound DSP could not open its settings file.");
		return nullptr;
	}

	return stream;
}

int PT_DECLSPEC fileExist_Wide(wchar_t* path, int* exists)
{
	if (path == nullptr || exists == nullptr)
		return NOT_OKAY;

	const DWORD attributes = GetFileAttributesW(path);
	*exists = attributes == INVALID_FILE_ATTRIBUTES ? IS_FALSE : IS_TRUE;
	return OKAY;
}

int PT_DECLSPEC fileExist(char* path, int* exists)
{
	if (path == nullptr || exists == nullptr)
		return NOT_OKAY;

	wchar_t widePath[PT_MAX_PATH_STRLEN]{};
	if (MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, path, -1, widePath, PT_MAX_PATH_STRLEN) == 0)
		return NOT_OKAY;

	return fileExist_Wide(widePath, exists);
}

FILE PT_DECLSPEC *fileOpen(char* path, char* mode, CSlout* logger)
{
	if (path == nullptr || mode == nullptr)
		return nullptr;

	wchar_t widePath[PT_MAX_PATH_STRLEN]{};
	wchar_t wideMode[PT_MAX_GENERIC_STRLEN]{};
	if (MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, path, -1, widePath, PT_MAX_PATH_STRLEN) == 0)
		return nullptr;
	if (MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, mode, -1, wideMode, PT_MAX_GENERIC_STRLEN) == 0)
		return nullptr;

	return fileOpen_Wide(widePath, wideMode, logger);
}
