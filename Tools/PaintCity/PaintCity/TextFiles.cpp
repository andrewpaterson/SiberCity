/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "TextFiles.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadText(CChars* pszDest, const char* szFileName)
{
	CFileUtil	cFileUtil;
	void*		pvText;
	size		uiSize;

	pvText = cFileUtil.ReadAll(szFileName, &uiSize);
	if (pvText == NULL)
	{
		printf("%s: can't be read\n", szFileName);
		return false;
	}
	pszDest->Init((const char*)pvText, (size)0, uiSize);
	free(pvText);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadJSON(CJSONDocument* pcDest, const char* szFileName)
{
	CFileUtil	cFileUtil;
	void*		pvText;
	size		uiSize;
	bool		bResult;

	pvText = cFileUtil.ReadAll(szFileName, &uiSize);
	bResult = (pvText != NULL) && pcDest->Parse((const char*)pvText, uiSize);
	if (!bResult)
	{
		printf("%s: can't be read\n", szFileName);
	}
	free(pvText);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool StartLibraryText(CChars* pszDest)
{
	size	uiEnd;

	if (!ReadText(pszDest, CITY_LIBRARY "PropBoxes.cpp"))
	{
		return false;
	}
	uiEnd = pszDest->Find("#include");
	pszDest->Remove(uiEnd, pszDest->Length());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WriteChanged(const char* szFileName, CChars* pszText)
{
	CFileUtil	cFileUtil;
	CChars		szOld;
	FILE*		pf;
	bool		bSame;

	bSame = false;
	if (cFileUtil.Exists(szFileName) && ReadText(&szOld, szFileName))
	{
		bSame = szOld.Equals(pszText);
		szOld.Kill();
	}
	if (!bSame)
	{
		pf = fopen(szFileName, "wb");
		if (pf == NULL)
		{
			printf("%s: can't be written\n", szFileName);
			return false;
		}
		fwrite(pszText->Text(), 1, pszText->Length(), pf);
		fclose(pf);
	}
	printf("%s %s\n", szFileName, bSame ? "is the same" : "changed");
	return true;
}

