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
	mcWeapons.Init();
	mcFlashes.Init();
	mbLoaded = false;
	mbArmed = false;
	mbFlashes = false;
	if (szDirectory == NULL)
	{
		return;
	}
	GetPaintedFileName(&szFileName, szDirectory, "People", "Things");
	mbLoaded = mcSheet.LoadSized(szFileName.Text(), THING_WIDTH * TH_Weapons * 2, THING_HEIGHT * PERSON_FACES, pszProblems);
	szFileName.Kill();
	GetPaintedFileName(&szFileName, szDirectory, "People", "Weapons");
	mbArmed = mcWeapons.LoadSized(szFileName.Text(), WEAPON_WIDTH * (TH_Max - TH_Weapons) * 2, WEAPON_HEIGHT * WEAPON_FACES, pszProblems);
	szFileName.Kill();
	GetPaintedFileName(&szFileName, szDirectory, "People", "Flashes");
	mbFlashes = mcFlashes.LoadSized(szFileName.Text(), FLASH_WIDTH * (TH_Max - TH_Weapons) * 2, FLASH_HEIGHT * WEAPON_FACES, pszProblems);
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonThings::Kill(void)
{
	mcFlashes.Kill();
	mcWeapons.Kill();
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of one, and how near it is as a part's is (SPartPixel).  False if there's nothing there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonThings::Get(EPersonThing eThing, uint8 uiFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear)
{
	if (!mbLoaded || (eThing >= TH_Weapons))
	{
		return false;
	}
	x += eThing * THING_WIDTH;
	y += uiFace * THING_HEIGHT;
	*psColour = mcSheet.Get(x, y);
	*puiNear = Get8BitRedColour(mcSheet.Get(x + TH_Weapons * THING_WIDTH, y));
	return *psColour != COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a weapon, and whether that's the line round it.  iFace is a person's face, or PERSON_FACES more than one of TURNED_FACES.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonThings::GetWeapon(EPersonThing eWeapon, int32 iFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear, bool* pbLine)
{
	ARGB32	sNear;

	if (!mbArmed || !IsWeapon(eWeapon))
	{
		return false;
	}
	x += (eWeapon - TH_Weapons) * WEAPON_WIDTH;
	y += iFace * WEAPON_HEIGHT;
	*psColour = mcWeapons.Get(x, y);
	sNear = mcWeapons.Get(x + (TH_Max - TH_Weapons) * WEAPON_WIDTH, y);
	*puiNear = Get8BitRedColour(sNear);
	*pbLine = Get8BitBlueColour(sNear) == WEAPON_LINE;
	return *psColour != COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of its flash, and whether that's in front of whoever fires.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonThings::GetFlash(EPersonThing eWeapon, int32 iFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear, bool* pbOver)
{
	ARGB32	sNear;

	if (!mbFlashes || !IsWeapon(eWeapon))
	{
		return false;
	}
	x += (eWeapon - TH_Weapons) * FLASH_WIDTH;
	y += iFace * FLASH_HEIGHT;
	*psColour = mcFlashes.Get(x, y);
	sNear = mcFlashes.Get(x + (TH_Max - TH_Weapons) * FLASH_WIDTH, y);
	*puiNear = Get8BitRedColour(sNear);
	*pbOver = Get8BitBlueColour(sNear) == FLASH_OVER;
	return *psColour != COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsWeapon(EPersonThing eThing) { return (eThing >= TH_Weapons) && (eThing < TH_Max); }
