/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "PeopleTables.h"
#include "PersonThings.h"


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL.  What's wrong with the sheet is added to pszProblems.
//
//////////////////////////////////////////////////////////////////////////
void CPersonThings::Init(const char* szDirectory, CChars* pszProblems)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;

	mcSheet.Init();
	mbLoaded = false;
	if (szDirectory == NULL)
	{
		return;
	}
	szFileName.Init(szDirectory);
	cFileUtil.AppendToPath(&szFileName, "People");
	cFileUtil.AppendToPath(&szFileName, "Things.png");
	if (!cFileUtil.Exists(szFileName.Text()) || !mcSheet.Load(szFileName.Text()))
	{
		pszProblems->Append(szFileName.Text())->Append(": can't be read\n");
	}
	else if ((mcSheet.GetWidth() != THING_WIDTH * TH_Max * 2) || (mcSheet.GetHeight() != THING_HEIGHT * PERSON_FACES))
	{
		pszProblems->Append(szFileName.Text())->Append(": isn't the size of its things\n");
	}
	else
	{
		mbLoaded = true;
	}
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonThings::Kill(void)
{
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of one, and how near it is as a part's is (SPartPixel).  False if there's nothing there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonThings::Get(EPersonThing eThing, uint8 uiFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear)
{
	if (!mbLoaded || (eThing >= TH_Max))
	{
		return false;
	}
	x += eThing * THING_WIDTH;
	y += uiFace * THING_HEIGHT;
	*psColour = mcSheet.Get(x, y);
	*puiNear = (uint8)(mcSheet.Get(x + TH_Max * THING_WIDTH, y) & 0xff);
	return *psColour != COLOUR_CLEAR;
}
