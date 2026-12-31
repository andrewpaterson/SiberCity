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
#include <string.h>
#include "CityNumbers.h"
#include "FinePattern.h"


#define PICTURE_HASH_START		0xcbf29ce484222325ull	//64 bit FNV-1a's.
#define PICTURE_HASH_PRIME		0x100000001b3ull


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size GetFineIndex(int32 x, int32 y, int32 z)
{
	return (size)(x + (y << PATTERN_SHIFT) + (z << (PATTERN_SHIFT + PATTERN_SHIFT)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ClearPattern(SFinePattern* psPattern)
{
	memset(psPattern, 0, sizeof(SFinePattern));
}


//////////////////////////////////////////////////////////////////////////
//
// A box of one kind: from (iLeft, iTop, iBottom) as far as (iRight, iFar,
// iHigh), which are left out.
//
//////////////////////////////////////////////////////////////////////////
void FillPattern(SFinePattern* psPattern, int32 iLeft, int32 iTop, int32 iBottom, int32 iRight, int32 iFar, int32 iHigh, uint16 uiKind)
{
	int32	x;
	int32	y;
	int32	z;

	for (z = iBottom; z < iHigh; z++)
	{
		for (y = iTop; y < iFar; y++)
		{
			for (x = iLeft; x < iRight; x++)
			{
				psPattern->auiKinds[GetFineIndex(x, y, z)] = uiKind;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The place in a pattern, seen with one of its sides to the north, that
// is iAlong cells along that side and iIn cells in from it.  North's
// order is x, y; a quarter turn takes it to the next side.
//
//////////////////////////////////////////////////////////////////////////
void GetSidePlace(int32 iSide, int32 iAlong, int32 iIn, int32* px, int32* py)
{
	switch (iSide)
	{
	case CS_North:	*px = iAlong;						*py = iIn;							break;
	case CS_East:	*px = PATTERN_SIZE - 1 - iIn;		*py = iAlong;						break;
	case CS_South:	*px = PATTERN_SIZE - 1 - iAlong;	*py = PATTERN_SIZE - 1 - iIn;		break;
	default:		*px = iIn;							*py = PATTERN_SIZE - 1 - iAlong;	break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box of one kind placed by a side: iFrom to iTo along it, iIn to iInTo
// in from it.  What is made with eSide north and with it east are the
// same pattern a quarter turn apart.
//
//////////////////////////////////////////////////////////////////////////
void FillSide(SFinePattern* psPattern, ECitySide eSide, int32 iFrom, int32 iTo, int32 iIn, int32 iInTo, int32 iBottom, int32 iHigh, uint16 uiKind)
{
	int32	iAlong;
	int32	iDepth;
	int32	x;
	int32	y;
	int32	z;

	for (z = iBottom; z < iHigh; z++)
	{
		for (iDepth = iIn; iDepth < iInTo; iDepth++)
		{
			for (iAlong = iFrom; iAlong < iTo; iAlong++)
			{
				GetSidePlace(eSide, iAlong, iDepth, &x, &y);
				psPattern->auiKinds[GetFineIndex(x, y, z)] = uiKind;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// psDest is another pattern than psSource.
//
//////////////////////////////////////////////////////////////////////////
void TurnPattern(SFinePattern* psDest, const SFinePattern* psSource, uint8 uiTurn)
{
	int32	x;
	int32	y;
	int32	z;
	int32	iX;
	int32	iY;

	for (y = 0; y < PATTERN_SIZE; y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			GetSidePlace(uiTurn, x, y, &iX, &iY);
			for (z = 0; z < PATTERN_SIZE; z++)
			{
				psDest->auiKinds[GetFineIndex(iX, iY, z)] = psSource->auiKinds[GetFineIndex(x, y, z)];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The kind at a place in the pattern once it has been turned, without
// turning it.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetTurnedKind(const SFinePattern* psPattern, uint8 uiTurn, int32 x, int32 y, int32 z)
{
	int32	iX;
	int32	iY;

	GetSidePlace((PATTERN_TURNS - uiTurn) & (PATTERN_TURNS - 1), x, y, &iX, &iY);
	return psPattern->auiKinds[GetFineIndex(iX, iY, z)];
}


//////////////////////////////////////////////////////////////////////////
//
// How high a dropped kerb is at a place in one of its fine cells, of iFull: nothing at the road and all of it KERB_RAMP fine cells in.
// The place is in iUnit to a fine cell, and z is the fine cell's.
//
//////////////////////////////////////////////////////////////////////////
int32 GetRampRise(const SFinePattern* psPattern, uint8 uiTurn, int32 iX, int32 iY, int32 z, int32 iUnit, int32 iFull)
{
	int32	iRise;
	int32	iIn;
	int32	iSide;
	int32	x;
	int32	y;

	iRise = iFull;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		GetSidePlace(iSide, PATTERN_SIZE / 2, 0, &x, &y);
		if (GetTurnedKind(psPattern, uiTurn, x, y, z) == FK_DroppedKerb)
		{
			switch (iSide)
			{
			case CS_North:	iIn = iY;							break;
			case CS_East:	iIn = PATTERN_SIZE * iUnit - iX;	break;
			case CS_South:	iIn = PATTERN_SIZE * iUnit - iY;	break;
			default:		iIn = iX;							break;
			}
			iRise = Lesser(iRise, iIn * iFull / (KERB_RAMP * iUnit));
		}
	}
	return iRise;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsPatternEmpty(const SFinePattern* psPattern)
{
	size	ui;

	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		if (psPattern->auiKinds[ui] != FK_Air)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a pattern is reduced to for the W65C816.
//
//////////////////////////////////////////////////////////////////////////
void MakeClassBlock(const SFinePattern* psPattern, SClassBlock* psDest)
{
	size	ui;

	for (ui = 0; ui < CLASS_BLOCK_BYTES; ui++)
	{
		psDest->auiClasses[ui] = (uint8)(GetFineKind(psPattern->auiKinds[ui * 2])->eClass | (GetFineKind(psPattern->auiKinds[ui * 2 + 1])->eClass << 4));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class every one of its cells is, FC_Max if they aren't all one.
//
//////////////////////////////////////////////////////////////////////////
EFineClass GetOnlyClass(const SFinePattern* psPattern)
{
	EFineClass	eClass;
	size		ui;

	eClass = GetFineKind(psPattern->auiKinds[0])->eClass;
	for (ui = 1; ui < PATTERN_CELLS; ui++)
	{
		if (GetFineKind(psPattern->auiKinds[ui])->eClass != eClass)
		{
			return FC_Max;
		}
	}
	return eClass;
}


//////////////////////////////////////////////////////////////////////////
//
// What a picture of the pattern in that turn, on ground of that slope, is
// named by.  It's of the cells as turned, so a pattern that looks the
// same in two turns has one picture for both.
//
//////////////////////////////////////////////////////////////////////////
uint64 GetPictureHash(const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope)
{
	SFinePattern	sTurned;
	uint64			uiHash;
	size			ui;

	TurnPattern(&sTurned, psPattern, uiTurn);
	uiHash = PICTURE_HASH_START;
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		uiHash = (uiHash ^ (sTurned.auiKinds[ui] & 0xff)) * PICTURE_HASH_PRIME;
		uiHash = (uiHash ^ (sTurned.auiKinds[ui] >> 8)) * PICTURE_HASH_PRIME;
	}
	return (uiHash ^ uiSlope) * PICTURE_HASH_PRIME;
}


//////////////////////////////////////////////////////////////////////////
//
// With the pattern of all air as its first.
//
//////////////////////////////////////////////////////////////////////////
void CPatternTable::Init(void)
{
	SFinePattern	sAir;

	masPatterns.Init();
	mauiLeans.Init();
	mcIndices.Init();
	ClearPattern(&sAir);
	Add(&sAir);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPatternTable::Kill(void)
{
	mcIndices.Kill();
	mauiLeans.Kill();
	masPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The table's pattern that is this one, and the turn that makes it so,
// the least of them if there are several.
//
//////////////////////////////////////////////////////////////////////////
bool CPatternTable::Find(const SFinePattern* psPattern, STurnedPattern* psDest)
{
	SFinePattern	sTurned;
	uint16*			puiPattern;
	uint8			uiTurn;

	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		//Turned back by uiTurn it's the one kept.
		TurnPattern(&sTurned, psPattern, (uint8)((PATTERN_TURNS - uiTurn) & (PATTERN_TURNS - 1)));
		puiPattern = mcIndices.Get(&sTurned);
		if (puiPattern != NULL)
		{
			psDest->uiPattern = *puiPattern;
			psDest->uiTurn = uiTurn;
			psDest->uiLook = 0;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CPatternTable::Add(const SFinePattern* psPattern)
{
	STurnedPattern	sTurned;
	SFinePattern	sPattern;
	uint8			uiLean;

	if (!Find(psPattern, &sTurned))
	{
		sPattern = *psPattern;
		sTurned.uiPattern = (uint16)masPatterns.NumElements();
		sTurned.uiTurn = 0;
		sTurned.uiLook = 0;
		uiLean = SLOPE_FLAT;
		masPatterns.Add(&sPattern);
		mauiLeans.Add(&uiLean);
		mcIndices.Put(&sPattern, &sTurned.uiPattern);
	}
	return sTurned;
}


//////////////////////////////////////////////////////////////////////////
//
// There are few of them, so they're looked through.
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CPatternTable::AddLeaning(const SFinePattern* psPattern, uint8 uiLean)
{
	STurnedPattern	sTurned;
	SFinePattern	sPattern;
	size			ui;

	sTurned.uiTurn = 0;
	sTurned.uiLook = 0;
	for (ui = 0; ui < masPatterns.NumElements(); ui++)
	{
		if ((*mauiLeans.Get(ui) == uiLean) && (memcmp(masPatterns.Get(ui), psPattern, sizeof(SFinePattern)) == 0))
		{
			sTurned.uiPattern = (uint16)ui;
			return sTurned;
		}
	}
	sPattern = *psPattern;
	sTurned.uiPattern = (uint16)masPatterns.NumElements();
	masPatterns.Add(&sPattern);
	mauiLeans.Add(&uiLean);
	return sTurned;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SFinePattern* CPatternTable::Get(uint16 uiPattern) { return masPatterns.Get(uiPattern); }
uint8 CPatternTable::GetLean(uint16 uiPattern) { return *mauiLeans.Get(uiPattern); }
size CPatternTable::NumPatterns(void) const { return masPatterns.NumElements(); }

