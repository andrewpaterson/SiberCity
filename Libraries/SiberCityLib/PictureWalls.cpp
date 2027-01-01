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
#include "PictureStore.h"
#include "PictureWalls.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureWalls::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
}


//////////////////////////////////////////////////////////////////////////
//
// What a picture's two sides that can be seen are of.
//
//////////////////////////////////////////////////////////////////////////
void CPictureWalls::GetSides(SPatternSides* psDest, size uiPicture)
{
	SFinePattern	sTurned;

	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	GetFacadeKinds(&sTurned, CS_East, psDest->auiEast);
	GetFacadeKinds(&sTurned, CS_South, psDest->auiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a building's painted walls can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasWall(size uiPicture)
{
	SPatternSides	sSides;

	GetSides(&sSides, uiPicture);
	return (mpcStore->GetFacades()->Find(sSides.auiEast) != NULL) || (mpcStore->GetFacades()->Find(sSides.auiSouth) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a painted fan can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasFan(size uiPicture)
{
	SPatternSides	sSides;

	GetSides(&sSides, uiPicture);
	return !mpcStore->IsFinished(mpcStore->GetListed(uiPicture)) && (mpcStore->GetFacades()->HasFan(sSides.auiEast) || mpcStore->GetFacades()->HasFan(sSides.auiSouth));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a room's picture shows the inside of a wall that a fan's built into.  bUpper if that's its upper half, and fMiddle is how far along the wall its middle is,
// in fine cells.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasFarFan(size uiPicture, ECitySide* peSide, bool* pbUpper, float32* pfMiddle)
{
	SFinePattern	sTurned;
	int32			iSide;
	int32			iHigh;
	int32			iFirst;
	int32			iCells;
	int32			i;

	if (mpcStore->IsProp(uiPicture) || (mpcStore->IsPart(uiPicture) && (mpcStore->GetMade(uiPicture)->uiPart != RP_Cut) && ((mpcStore->GetMade(uiPicture)->uiPart == RP_NearDoors) || !IsFarPart((ERoomPart)mpcStore->GetMade(uiPicture)->uiPart))))
	{
		return false;
	}
	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		for (iHigh = 0; !IsSeenSide(iSide) && (iHigh < PATTERN_SIZE); iHigh += PATTERN_SIZE - 1)
		{
			iFirst = PATTERN_SIZE;
			iCells = 0;
			for (i = 0; i < PATTERN_SIZE; i++)
			{
				if (sTurned.auiKinds[(iSide == CS_North) ? GetFineIndex(i, 0, iHigh) : GetFineIndex(0, i, iHigh)] == FK_VentGrille)
				{
					iFirst = (i < iFirst) ? i : iFirst;
					iCells++;
				}
			}
			if ((iCells > 0) && (iCells < PATTERN_SIZE - 1))		//Not a wall that's all grille.
			{
				*peSide = (ECitySide)iSide;
				*pbUpper = iHigh == 0;
				*pfMiddle = (float32)iFirst + (float32)iCells * 0.5f;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture with its fan turned, once for each of FAN_TURNS.
//
//////////////////////////////////////////////////////////////////////////
void CPictureWalls::DrawTurnedFans(CColourPicture* pacDest, size uiPicture)
{
	SCityPicture*	psPicture;
	SFacadeLook		sLook;

	psPicture = mpcStore->GetList()->Get(mpcStore->GetMadeLook(&sLook, uiPicture));
	DrawTurnedGuides(pacDest, FAN_TURNS, mpcStore->GetGrid()->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, mpcStore->GetFacades(), &sLook);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of one of its near walls is seen through.  A finished picture's glass is as it was painted.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasGlass(size uiPicture)
{
	SPatternSides	sSides;
	SGlazing		sGlazing;

	if (mpcStore->IsProp(uiPicture) || mpcStore->IsFinished(mpcStore->GetListed(uiPicture)))
	{
		return false;
	}
	GetSides(&sSides, uiPicture);
	return mpcStore->GetFacades()->GetGlazing(&sGlazing, sSides.auiEast) || mpcStore->GetFacades()->GetGlazing(&sGlazing, sSides.auiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a wall that's only seen from inside.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasFarGlass(size uiPicture)
{
	SFinePattern	sTurned;
	SGlazing		sGlazing;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32			iSide;

	if (mpcStore->IsProp(uiPicture) || mpcStore->IsFinished(mpcStore->GetListed(uiPicture)))
	{
		return false;
	}
	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (!IsSeenSide(iSide))
		{
			GetFacadeKinds(&sTurned, (ECitySide)iSide, auiKinds);
			if (mpcStore->GetFacades()->GetGlazing(&sGlazing, auiKinds))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where its glass is.  Nothing's added to it for a picture that has none.
//
//////////////////////////////////////////////////////////////////////////
void CPictureWalls::FindGlass(SWallGlass* psDest, size uiPicture)
{
	CColourPicture	cGuide;
	SCityPicture*	psPicture;
	SFinePattern	sTurned;
	SFinePattern	sSome;

	if (!HasGlass(uiPicture) && !HasFarGlass(uiPicture))
	{
		return;
	}
	psPicture = mpcStore->GetList()->Get(mpcStore->GetListed(uiPicture));
	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	sSome = sTurned;
	if (mpcStore->IsPart(uiPicture))
	{
		MakeRoomPart(&sSome, &sTurned, (ERoomPart)mpcStore->GetMade(uiPicture)->uiPart);
	}
	cGuide.Init();
	DrawGuide(&cGuide, &sSome, 0, psPicture->uiSlope, NULL, NULL, mpcStore->GetFacades(), &sTurned, mpcStore->IsPart(uiPicture) ? (ERoomPart)mpcStore->GetMade(uiPicture)->uiPart : RP_Max, NULL, psDest);
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A shop's shutter in one of its style's looks, GLASS_WIDTH by GLASS_HEIGHT, or NULL.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPictureWalls::GetShutter(uint8 uiStyle, uint8 uiLook) { return mpcStore->GetFacades()->GetShutter(uiStyle, GetLookSheet(uiLook)); }


//////////////////////////////////////////////////////////////////////////
//
// A bit for each side of a game cell that has a door that slides in its picture.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPictureWalls::GetDoorSides(size uiPicture)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	int32				iSide;
	int32				x;
	int32				y;
	uint8				uiSides;

	if (mpcStore->IsProp(uiPicture) || mpcStore->IsFinished(mpcStore->GetListed(uiPicture)))
	{
		return 0;
	}
	psPicture = mpcStore->GetList()->Get(mpcStore->GetListed(uiPicture));
	psPattern = mpcStore->GetGrid()->GetPatterns()->Get(psPicture->uiPattern);
	uiSides = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		GetSidePlace(iSide, PATTERN_SIZE / 2, 0, &x, &y);
		//Of the lower half of a storey or of the upper.
		if (IsSlidingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, PATTERN_SIZE / 2)) || IsSlidingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, 0)))
		{
			uiSides |= (uint8)(1 << iSide);
		}
	}
	return uiSides;
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each side that's a part of a door that lorries use, which goes up.  Those that a shop has over its window don't reach its edges,
// and are down for as long as it's shut up.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPictureWalls::GetShutterSides(size uiPicture)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	int32				iSide;
	int32				x;
	int32				y;
	uint8				uiSides;

	if (mpcStore->IsProp(uiPicture) || mpcStore->IsFinished(mpcStore->GetListed(uiPicture)))
	{
		return 0;
	}
	psPicture = mpcStore->GetList()->Get(mpcStore->GetListed(uiPicture));
	psPattern = mpcStore->GetGrid()->GetPatterns()->Get(psPicture->uiPattern);
	uiSides = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		GetSidePlace(iSide, 0, 0, &x, &y);
		if (IsRisingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, PATTERN_SIZE / 2)) || IsRisingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, 0)))
		{
			uiSides |= (uint8)(1 << iSide);
		}
	}
	return uiSides;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the door on that side of a picture is in two halves: it's wider than a single one, or it's a lift's.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureWalls::HasDoubleDoor(size uiPicture, ECitySide eSide)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	uint16				uiKind;
	int32				x;
	int32				y;
	int32				z;

	psPicture = mpcStore->GetList()->Get(mpcStore->GetListed(uiPicture));
	psPattern = mpcStore->GetGrid()->GetPatterns()->Get(psPicture->uiPattern);
	for (z = 0; z <= PATTERN_SIZE / 2; z += PATTERN_SIZE / 2)
	{
		GetSidePlace(eSide, 1, 0, &x, &y);
		uiKind = GetTurnedKind(psPattern, psPicture->uiTurn, x, y, z);
		if (IsSlidingDoorKind(uiKind))
		{
			return true;
		}
		GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &x, &y);
		if (GetTurnedKind(psPattern, psPicture->uiTurn, x, y, z) == FK_LiftDoor)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A picture as it is with nothing in the doorway on one of its sides.  The lift's there if it's that one's.
//
//////////////////////////////////////////////////////////////////////////
void CPictureWalls::DrawOpened(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture, ECitySide eSide)
{
	SFinePattern	sTurned;
	SFinePattern	sOpened;
	SFacadeLook		sLook;
	uint16*			puiKind;
	int32			i;
	int32			x;
	int32			y;
	int32			z;
	bool			bLift;

	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	sOpened = sTurned;
	bLift = false;
	if (mpcStore->IsPart(uiPicture))
	{
		MakeRoomPart(&sOpened, &sTurned, (ERoomPart)mpcStore->GetMade(uiPicture)->uiPart);
	}
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			GetSidePlace(eSide, i, 0, &x, &y);
			puiKind = &sOpened.auiKinds[GetFineIndex(x, y, z)];
			bLift = bLift || ((*puiKind == FK_LiftDoor) && (z == PATTERN_SIZE / 2));		//Only in the half that has its floor.
			*puiKind = (IsSlidingDoorKind(*puiKind) || IsRisingDoorKind(*puiKind)) ? (uint16)FK_Air : *puiKind;
		}
	}
	for (i = 0; bLift && (i < (FLOOR_SURFACE_Z + 1) * PATTERN_SIZE * PATTERN_SIZE); i++)
	{
		sOpened.auiKinds[i] = (sOpened.auiKinds[i] == FK_Air) ? (uint16)FK_FloorSlab : sOpened.auiKinds[i];
	}
	mpcStore->GetMadeLook(&sLook, uiPicture);
	DrawGuide(pcDest, &sOpened, 0, SLOPE_FLAT, NULL, pcDepths, mpcStore->GetFacades(), &sTurned, RP_Max, &sLook);
}

