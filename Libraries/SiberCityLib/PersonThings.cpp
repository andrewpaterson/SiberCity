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
#include "PeopleTables.h"
#include "PersonThings.h"


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL.  What's wrong with the sheet is added to pszProblems.
//
//////////////////////////////////////////////////////////////////////////
void CPersonThings::Init(const char* szDirectory, CChars* pszProblems)
{
	CChars		szFileName;

	mcSheet.Init();
	mbLoaded = false;
	if (szDirectory == NULL)
	{
		return;
	}
	GetPaintedFileName(&szFileName, szDirectory, "People", "Things");
	mbLoaded = mcSheet.LoadSized(szFileName.Text(), THING_WIDTH * TH_Max * 2, THING_HEIGHT * PERSON_FACES, pszProblems);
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
	*puiNear = Get8BitRedColour(mcSheet.Get(x + TH_Max * THING_WIDTH, y));
	return *psColour != COLOUR_CLEAR;
}
