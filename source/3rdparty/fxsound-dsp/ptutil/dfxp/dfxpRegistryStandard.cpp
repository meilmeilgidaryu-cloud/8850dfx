/*
FxSound
Copyright (C) 2025 FxSound LLC

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.
*/

/*
 * Embedded-only replacement for the FxSound desktop registry helpers.
 * Plug-in settings are saved in serialized plug-in state and per-instance RAM.
 * Installation dates, last-used timestamps, desktop shared folders, and the
 * separate FxSound UI executable are intentionally not used.
 */
#include "codedefs.h"
#include "u_dfxp.h"
#include "dfxp.h"

int dfxpGetInstallationDate(PT_HANDLE*, long* date, int* exists)
{
	if (date != NULL) *date = 0;
	if (exists != NULL) *exists = IS_FALSE;
	return OKAY;
}

int dfxpGetInstallationDate_NoHandle(wchar_t*, int, long* date, int* exists)
{
	if (date != NULL) *date = 0;
	if (exists != NULL) *exists = IS_FALSE;
	return OKAY;
}

int dfxpGetLastUsedDate(PT_HANDLE*, long* date, int* exists)
{
	if (date != NULL) *date = 0;
	if (exists != NULL) *exists = IS_FALSE;
	return OKAY;
}

int dfxp_RecordLastUsedDate(PT_HANDLE*)
{
	return OKAY;
}

int dfxp_RegistryGetTopSharedFolderPath(PT_HANDLE*, wchar_t* path)
{
	if (path == NULL) return NOT_OKAY;
	path[0] = L'\0';
	return OKAY;
}

int dfxp_RegistryGetTopVendorSpecificFolderPath(PT_HANDLE*, wchar_t* path)
{
	if (path == NULL) return NOT_OKAY;
	path[0] = L'\0';
	return OKAY;
}

int dfxp_RegistryGetDfxUniversalUiFullpath(PT_HANDLE*, wchar_t* path)
{
	if (path == NULL) return NOT_OKAY;
	path[0] = L'\0';
	return OKAY;
}
