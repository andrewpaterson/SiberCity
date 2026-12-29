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
#include "AreaChanges.h"
#include "AreaDoors.h"
#include "OwnedVehicles.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SAreaDoor::Init(void)
{
	iOpen = 0;
	iMade = 0;
	bOld = false;
	iWanted = -DOOR_LINGERS - 1;
	asLeaf.Init();
}
void SAreaDoor::Kill(void) { asLeaf.Kill(); }
int32 SAreaDoor::GetTicks(void) const { return bRises ? SHUTTER_TICKS : DOOR_SLIDE_TICKS; }		//Until it's wide open.


//////////////////////////////////////////////////////////////////////////
//
// With no doors in it yet.
//
//////////////////////////////////////////////////////////////////////////
void SDoorPicture::Init(size uiShownPicture)
{
	int32	i;

	uiShown = uiShownPicture;
	uiLook = 0;
	bRuns = false;
	bOld = false;
	for (i = 0; i < CS_Max; i++)
	{
		aiDoors[i] = -1;
		acOpened[i].Init();
		acDepths[i].Init();
	}
}
void SDoorPicture::Kill(void)
{
	int32	i;

	if (bRuns)
	{
		cRuns.Kill();
	}
	for (i = 0; i < CS_Max; i++)
	{
		acDepths[i].Kill();
		acOpened[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
	masDoors.Init();
	masPictures.Init();
	miTick = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Kill(void)
{
	Forget();
	masPictures.Kill();
	masDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Forget(void)
{
	size	ui;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		masDoors.Get(ui)->Kill();
	}
	masDoors.ReInit();
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->Kill();
	}
	masPictures.ReInit();
	miTick = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaDoors::NumDoors(void) const { return masDoors.NumElements(); }
SAreaDoor* CAreaDoors::GetDoor(size uiDoor) { return masDoors.Get(uiDoor); }
uint8 CAreaDoors::GetSidesOf(SAreaPicture* psShown, bool bRises) { return bRises ? mpcStore->GetShutterSides(psShown->uiPicture) : mpcStore->GetDoorSides(psShown->uiPicture); }


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, whose pictures have just been chosen, and which has them shut.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Find(Ptr<CCityArea> pArea)
{
	SAreaPicture*	psShown;
	SAreaDoor*		psDoor;
	SDoorPicture*	psPicture;
	size			uiDoor;
	size			ui;
	uint8			uiSides;
	uint8			uiRise;
	int32			iSide;

	Forget();
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		uiRise = GetSidesOf(psShown, true);
		uiSides = (uint8)(GetSidesOf(psShown, false) | uiRise);
		if (uiSides == 0)
		{
			continue;
		}
		psPicture = masPictures.Add();
		psPicture->Init(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			if ((uiSides & (1 << iSide)) != 0)
			{
				uiDoor = AddDoor(psShown, (ECitySide)iSide, (uiRise & (1 << iSide)) != 0);
				psPicture->aiDoors[iSide] = (int32)uiDoor;
				psDoor = masDoors.Get(uiDoor);
				psDoor->uiFirst = Lesser(psDoor->uiFirst, masPictures.NumElements() - 1);
				psDoor->uiLast = masPictures.NumElements() - 1;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's pictures are one after another, so if it's of a door that there is already then that's one of the last.
// Returns which it is.
//
//////////////////////////////////////////////////////////////////////////
size CAreaDoors::AddDoor(SAreaPicture* psShown, ECitySide eSide, bool bRises)
{
	SAreaDoor*	psDoor;
	size		ui;

	for (ui = masDoors.NumElements(); ui > 0; ui--)
	{
		psDoor = masDoors.Get(ui - 1);
		if ((psDoor->uiX != psShown->uiX) || (psDoor->uiY != psShown->uiY))
		{
			break;
		}
		if ((psDoor->uiSide == eSide) && (psDoor->iStorey == psShown->uiLevel / LEVELS_IN_STOREY))
		{
			return ui - 1;
		}
	}
	psDoor = masDoors.Add();
	psDoor->Init();
	psDoor->uiFirst = masPictures.NumElements() - 1;
	psDoor->uiLast = psDoor->uiFirst;
	psDoor->uiX = psShown->uiX;
	psDoor->uiY = psShown->uiY;
	psDoor->iStorey = (int16)(psShown->uiLevel / LEVELS_IN_STOREY);
	psDoor->uiSide = (uint8)eSide;
	psDoor->bRises = bRises;
	psDoor->bDouble = !bRises && mpcStore->HasDoubleDoor(psShown->uiPicture, eSide);
	psDoor->bBack = (MixNumber(((uint32)psShown->uiX << 16) + ((uint32)psShown->uiY << 2) + eSide) & 1) != 0;
	return masDoors.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that a fine cell is in the doorway of, or NULL.  Nobody walks through those that go up.
//
//////////////////////////////////////////////////////////////////////////
SAreaDoor* CAreaDoors::FindDoor(SInt32Vec2 sFine, int32 iStorey)
{
	SAreaDoor*	psDoor;
	SInt32Vec2	sIn;
	size		ui;
	uint8		uiSides;

	sIn.Init(sFine.x % PATTERN_SIZE, sFine.y % PATTERN_SIZE);
	uiSides = 0;
	if ((sIn.x > 0) && (sIn.x < PATTERN_SIZE - 1))
	{
		uiSides |= (uint8)((sIn.y == 0) ? (1 << CS_North) : 0);
		uiSides |= (uint8)((sIn.y == PATTERN_SIZE - 1) ? (1 << CS_South) : 0);
	}
	if ((sIn.y > 0) && (sIn.y < PATTERN_SIZE - 1))
	{
		uiSides |= (uint8)((sIn.x == 0) ? (1 << CS_West) : 0);
		uiSides |= (uint8)((sIn.x == PATTERN_SIZE - 1) ? (1 << CS_East) : 0);
	}
	for (ui = 0; (uiSides != 0) && (ui < masDoors.NumElements()); ui++)
	{
		psDoor = masDoors.Get(ui);
		if (!psDoor->bRises && (psDoor->uiX == sFine.x / PATTERN_SIZE) && (psDoor->uiY == sFine.y / PATTERN_SIZE) && (psDoor->iStorey == iStorey) && ((uiSides & (1 << psDoor->uiSide)) != 0))
		{
			return psDoor;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Want(SInt32Vec2 sFine, int32 iStorey, int32 iTick)
{
	SAreaDoor*	psDoor;

	psDoor = FindDoor(sFine, iStorey);
	if (psDoor != NULL)
	{
		psDoor->iWanted = iTick;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever goes from one place to the other wants the doors there are in the first iFar of it open.  The places are in
// WALK_UNITS.  Returns how much of iFar is left.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDoors::WantAlong(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iStorey, int32 iFar, int32 iTick)
{
	SInt32Vec2	sBy;
	int32		iLong;
	int32		iAt;

	sBy.Init(sTo.x - sFrom.x, sTo.y - sFrom.y);
	iLong = Greater(abs(sBy.x), abs(sBy.y));
	for (iAt = 0; iAt <= Lesser(iLong, iFar); iAt += WALK_UNITS / 2)
	{
		Want(SInt32Vec2((sFrom.x + sBy.x * iAt / Greater(iLong, 1)) / WALK_UNITS, (sFrom.y + sBy.y * iAt / Greater(iLong, 1)) / WALK_UNITS), iStorey, iTick);
	}
	return iFar - iLong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetFineSpot(SInt32Vec2 sFine) { return SInt32Vec2(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2); }


//////////////////////////////////////////////////////////////////////////
//
// The doors that somebody's about to go through, is in or has only just come through.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::LookAhead(SCityWalker* psWalker, int32 iTick)
{
	SIndoorStep*	psStep;
	SInt32Vec2		sAt;
	SInt32Vec2		sTo;
	size			ui;
	int32			iFar;

	sAt = GetFlat(psWalker->sPlace);
	WantAlong(sAt, GetFlat(psWalker->sLineFrom), psWalker->iStorey, DOOR_BEHIND * WALK_UNITS, iTick);
	sTo = GetFlat(psWalker->sNext);
	iFar = WantAlong(sAt, sTo, psWalker->iStorey, ((psWalker->uiKnocks != CITY_NONE) ? DOOR_KNOCKING : DOOR_AHEAD) * WALK_UNITS, iTick);
	if (psWalker->uiLeg == WK_Indoors)
	{
		for (ui = (size)psWalker->uiStep + 1; (iFar > 0) && (ui < psWalker->asIndoors.NumElements()); ui++)
		{
			psStep = psWalker->asIndoors.Get(ui);
			if (psStep->iStorey != psWalker->iStorey)
			{
				return;
			}
			sAt = sTo;
			sTo = GetFineSpot(psStep->sPlace);
			iFar = WantAlong(sAt, sTo, psWalker->iStorey, iFar, iTick);
		}
	}
	else if ((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements())
	{
		return;
	}
	if ((iFar > 0) && ((size)psWalker->uiRoute + 1 < psWalker->asRoute.NumElements()))
	{
		WantAlong(sTo, GetFineSpot(GetPlaceFine(psWalker->asRoute.Get((size)psWalker->uiRoute + 1)->sFrom)), psWalker->iStorey, iFar, iTick);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lift's doors are open while one of its cars stands at them, until that's about to go.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::LookAtCars(CCitySimulation* pcSimulation, int32 iTick)
{
	CLiftCars*	pcLifts;
	SLiftCar*	psCar;
	SRoomCore*	psCore;
	size		ui;

	pcLifts = pcSimulation->GetBehaviour()->GetWalkers()->GetLifts();
	for (ui = 0; ui < pcLifts->NumCars(); ui++)
	{
		psCar = pcLifts->GetCar(ui);
		if ((psCar->uiCore != CITY_NONE) && (psCar->uiState == LC_Open))
		{
			psCore = pcSimulation->GetWays()->GetCore(psCar->uiCore);
			Want(GetBesideWall(psCore->sLift, psCore->eLiftSide, 0), psCar->iStorey, iTick - DOOR_LINGERS);		//They shut as soon as it says so.
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lift's doors are open for whoever's about to get in or has got out, and on its way there for whoever's in it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::LookAtLift(uint16 uiWho, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityWalkers*	pcWalkers;
	SCityWalker*	psWalker;
	SIndoorStep*	psStep;
	SRoomCore*		psCore;
	SInt32Vec2		sSpot;
	SLiftWalk		sWalk;
	int32			i;

	pcWalkers = pcSimulation->GetBehaviour()->GetWalkers();
	if (pcWalkers->FindInLift(uiWho, DOOR_SLIDE_TICKS, &sWalk))
	{
		if (!pcWalkers->IsLiftWatched(sWalk.uiCore) || (pcWalkers->Get(uiWho)->sLift.uiState == LR_None))
		{
			psCore = pcSimulation->GetWays()->GetCore(sWalk.uiCore);
			Want(GetBesideWall(psCore->sLift, psCore->eLiftSide, 0), sWalk.iStorey, iTick);
		}
		return;
	}
	psWalker = pcWalkers->Get(uiWho);
	if ((psWalker->uiLeg != WK_Indoors) || (psWalker->iHidden != 0))
	{
		return;
	}
	for (i = Greater(0, psWalker->uiStep - 1); i < Lesser(psWalker->uiStep + 2, (int32)psWalker->asIndoors.NumElements()); i++)
	{
		psStep = psWalker->asIndoors.Get(i);
		sSpot = GetFineSpot(psStep->sPlace);
		if (psStep->bLift && !pcWalkers->IsLiftWatched(psStep->uiCore) && (abs(sSpot.x - psWalker->sPlace.x) + abs(sSpot.y - psWalker->sPlace.y) <= DOOR_LIFT_NEAR))
		{
			psCore = pcSimulation->GetWays()->GetCore(psStep->uiCore);
			Want(GetBesideWall(psCore->sLift, psCore->eLiftSide, 0), psWalker->iStorey, iTick);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The part of one that goes up that's on that side of a game cell, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SAreaDoor* CAreaDoors::FindShutter(int32 x, int32 y, uint8 uiSide, int32 iStorey)
{
	SAreaDoor*	psDoor;
	size		ui;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		psDoor = masDoors.Get(ui);
		if (psDoor->bRises && (psDoor->uiX == x) && (psDoor->uiY == y) && (psDoor->uiSide == uiSide) && (psDoor->iStorey == iStorey))
		{
			return psDoor;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it: it's some game cells wide.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::WantShutter(SAreaDoor* psDoor, int32 iTick)
{
	SAreaDoor*	psNext;
	SInt32Vec2	sAlong;
	int32		iWay;
	int32		i;

	sAlong = GetSideAlong(psDoor->uiSide);
	for (iWay = -1; iWay <= 1; iWay += 2)
	{
		psNext = psDoor;
		for (i = iWay; psNext != NULL; i += iWay)
		{
			psNext->iWanted = iTick;
			psNext = FindShutter(psDoor->uiX + sAlong.x * i, psDoor->uiY + sAlong.y * i, psDoor->uiSide, psDoor->iStorey);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's nearest to whoever loads or unloads a van or a truck at its building.  That stands wherever there was room for it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::LookAtLoading(CCityBehaviour* pcPeople, int32 iTick)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SInt32Vec2		sAt;
	SAreaDoor*		psDoor;
	SAreaDoor*		psBest;
	size			uiVehicle;
	size			ui;
	uint16			uiWho;
	int32			iShift;
	int32			iFar;
	int32			iBest;

	pcVehicles = pcPeople->GetVehicles();
	for (uiVehicle = 0; uiVehicle < pcVehicles->NumVehicles(); uiVehicle++)
	{
		psVehicle = pcVehicles->Get(uiVehicle);
		if (((psVehicle->uiKind != VK_Van) && (psVehicle->uiKind != VK_Truck)) || pcVehicles->IsDriven(uiVehicle))
		{
			continue;
		}
		for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
		{
			uiWho = (psVehicle->auiPosts[iShift] != BEHAVIOUR_NONE) ? pcPeople->GetPost(psVehicle->auiPosts[iShift])->uiWho : (uint16)BEHAVIOUR_NONE;
			if (uiWho == BEHAVIOUR_NONE)
			{
				continue;
			}
			sAt = GetPlaceCell(pcPeople->GetWalkers()->IsWalking(uiWho) ? pcPeople->GetWalkers()->GetPlace(uiWho) : pcPeople->GetPlace(uiWho));
			psBest = NULL;
			iBest = SHUTTER_NEAR + 1;
			for (ui = 0; ui < masDoors.NumElements(); ui++)
			{
				psDoor = masDoors.Get(ui);
				iFar = GetCellsApart(sAt, SInt32Vec2(psDoor->uiX, psDoor->uiY));
				if (psDoor->bRises && (iFar < iBest) && pcPeople->IsLoadingAt(uiWho, SInt32Vec2(psDoor->uiX, psDoor->uiY)))
				{
					psBest = psDoor;
					iBest = iFar;
				}
			}
			if (psBest != NULL)
			{
				WantShutter(psBest, iTick);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel of a picture is the door's on one of its sides: it isn't as near once that's open.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaDoors::IsLeaf(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide, int32 x, int32 y)
{
	uint16	uiShut;

	uiShut = pArea->GetDepths()->GetPicture(pArea->GetShown(psPicture->uiShown)->uiPicture)->Get(x, y);
	return (uiShut != 0) && (uiShut != psPicture->acDepths[iSide].Get(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// A picture with the door on one of its sides wide open, the first time that it opens.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::OpenWide(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide)
{
	if (psPicture->acOpened[iSide].GetWidth() == 0)
	{
		mpcStore->DrawOpened(&psPicture->acOpened[iSide], &psPicture->acDepths[iSide], pArea->GetShown(psPicture->uiShown)->uiPicture, (ECitySide)iSide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A door's own pixels, from all the pictures that it's in as they look now.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::MakeLeaf(Ptr<CCityArea> pArea, SAreaDoor* psDoor, int32 iDoor)
{
	SDoorPicture*	psPicture;
	SAreaPicture*	psShown;
	CColourPicture	cColours;
	SInt32Vec2		sSize;
	SInt32Vec2		sEnd;
	ARGB32			sClear;
	size			ui;
	int32			x;
	int32			y;

	psDoor->sCorner.Init(pArea->GetWidth(), pArea->GetHeight());
	sEnd.Init(-pArea->GetWidth(), -pArea->GetHeight());
	for (ui = psDoor->uiFirst; ui <= psDoor->uiLast; ui++)
	{
		psPicture = masPictures.Get(ui);
		if (psPicture->aiDoors[psDoor->uiSide] == iDoor)
		{
			OpenWide(pArea, psPicture, psDoor->uiSide);
			psShown = pArea->GetShown(psPicture->uiShown);
			sSize = mpcStore->GetSize(psShown->uiPicture);
			psDoor->sCorner.Init(Lesser(psDoor->sCorner.x, psShown->sPlace.x), Lesser(psDoor->sCorner.y, psShown->sPlace.y));
			sEnd.Init(Greater(sEnd.x, psShown->sPlace.x + sSize.x), Greater(sEnd.y, psShown->sPlace.y + sSize.y));
		}
	}
	psDoor->sSize.Init(sEnd.x - psDoor->sCorner.x, sEnd.y - psDoor->sCorner.y);
	sClear = COLOUR_CLEAR;
	psDoor->asLeaf.ReInit();
	psDoor->asLeaf.AddNum((size)psDoor->sSize.x * psDoor->sSize.y);
	for (ui = 0; ui < psDoor->asLeaf.NumElements(); ui++)
	{
		*psDoor->asLeaf.Get(ui) = sClear;
	}
	for (ui = psDoor->uiFirst; ui <= psDoor->uiLast; ui++)
	{
		psPicture = masPictures.Get(ui);
		if (psPicture->aiDoors[psDoor->uiSide] != iDoor)
		{
			continue;
		}
		psShown = pArea->GetShown(psPicture->uiShown);
		cColours.Init();
		pArea->GetDrawer()->GetColours(&cColours, psShown->uiPicture, pArea->GetDrawer()->GetLook(psPicture->uiShown)->uiLook);
		for (y = 0; y < cColours.GetHeight(); y++)
		{
			for (x = 0; x < cColours.GetWidth(); x++)
			{
				if (IsLeaf(pArea, psPicture, psDoor->uiSide, x, y))
				{
					*psDoor->asLeaf.Get((size)(psShown->sPlace.y + y - psDoor->sCorner.y) * psDoor->sSize.x + psShown->sPlace.x + x - psDoor->sCorner.x) = cColours.Get(x, y);
				}
			}
		}
		cColours.Kill();
	}
	MeasureLeaf(psDoor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::MeasureLeaf(SAreaDoor* psDoor)
{
	int32	iTop;
	int32	x;
	int32	y;

	psDoor->iLeft = psDoor->sSize.x;
	psDoor->iRight = 0;
	psDoor->iTall = 0;
	for (x = 0; x < psDoor->sSize.x; x++)
	{
		iTop = -1;
		for (y = 0; y < psDoor->sSize.y; y++)
		{
			if (*psDoor->asLeaf.Get((size)y * psDoor->sSize.x + x) != COLOUR_CLEAR)
			{
				iTop = (iTop < 0) ? y : iTop;
				psDoor->iTall = Greater(psDoor->iTall, y - iTop + 1);
				psDoor->iLeft = Lesser(psDoor->iLeft, x);
				psDoor->iRight = x + 1;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was so far back along the wall from there, or below it, before the door was as far open as it is.  Clear if that's none of the door.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAreaDoors::GetSlid(SAreaDoor* psDoor, int32 x, int32 y)
{
	int32		iMiddle;	//Where its halves meet, or an end of it if it's in one.
	int32		iWide;		//Of the wider half.
	int32		iBy;		//Pixels across, two for each one that a wall goes up or down.
	int32		iDown;
	int32		iWay;

	if (psDoor->bRises)
	{
		y += psDoor->iTall * psDoor->iOpen / psDoor->GetTicks();
	}
	else
	{
		iMiddle = psDoor->bDouble ? (psDoor->iLeft + psDoor->iRight) / 2 : ((psDoor->bBack == (GetSideAlong(psDoor->uiSide).x != 0)) ? psDoor->iRight : psDoor->iLeft);
		iWide = Greater(psDoor->iRight - iMiddle, iMiddle - psDoor->iLeft);
		iBy = (iWide + 1) * psDoor->iOpen / psDoor->GetTicks() / 2 * 2;
		iDown = (GetSideAlong(psDoor->uiSide).x != 0) ? iBy / 2 : -iBy / 2;
		iWay = (x < iMiddle) ? -1 : 1;
		x -= iWay * iBy;
		y -= iWay * iDown;
		if ((iWay < 0) ? (x >= iMiddle) : (x < iMiddle))
		{
			return COLOUR_CLEAR;
		}
	}
	if ((x < 0) || (x >= psDoor->sSize.x) || (y < 0) || (y >= psDoor->sSize.y))
	{
		return COLOUR_CLEAR;
	}
	return *psDoor->asLeaf.Get((size)y * psDoor->sSize.x + x);
}


//////////////////////////////////////////////////////////////////////////
//
// The door on one side of a picture as far open as it is: each of its pixels is what has slid there, or what's behind it,
// which is clear if that's in some other picture.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::OpenSide(Ptr<CCityArea> pArea, SDoorPicture* psPicture, int32 iSide, CColourPicture* pcColours, CDepthPicture* pcDepths)
{
	SAreaDoor*	psDoor;
	SInt32Vec2	sFrom;
	ARGB32		sSlid;
	uint16		uiDepth;
	int32		x;
	int32		y;

	OpenWide(pArea, psPicture, iSide);
	psDoor = masDoors.Get((size)psPicture->aiDoors[iSide]);
	sFrom = pArea->GetShown(psPicture->uiShown)->sPlace;
	sFrom.Init(sFrom.x - psDoor->sCorner.x, sFrom.y - psDoor->sCorner.y);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			if (!IsLeaf(pArea, psPicture, iSide, x, y))
			{
				continue;
			}
			sSlid = GetSlid(psDoor, sFrom.x + x, sFrom.y + y);
			if (sSlid != COLOUR_CLEAR)
			{
				pcColours->Set(x, y, sSlid);
				continue;
			}
			uiDepth = psPicture->acDepths[iSide].Get(x, y);
			pcDepths->Set(x, y, uiDepth);
			pcColours->Set(x, y, (uiDepth != 0) ? psPicture->acOpened[iSide].Get(x, y) : COLOUR_CLEAR);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture as it is with those of its doors that are open, which the area draws in place of its own.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::MakePicture(Ptr<CCityArea> pArea, SDoorPicture* psPicture)
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;
	SAreaLook*		psLook;
	size			uiPicture;
	int32			iSide;
	bool			bOpen;

	uiPicture = pArea->GetShown(psPicture->uiShown)->uiPicture;
	psLook = pArea->GetDrawer()->GetLook(psPicture->uiShown);
	cColours.Init();
	cDepths.Init();
	pArea->GetDrawer()->GetColours(&cColours, uiPicture, psLook->uiLook);
	cDepths.Copy(pArea->GetDepths()->GetPicture(uiPicture));
	bOpen = false;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psPicture->aiDoors[iSide] != -1) && (masDoors.Get((size)psPicture->aiDoors[iSide])->iOpen > 0))
		{
			OpenSide(pArea, psPicture, iSide, &cColours, &cDepths);
			bOpen = true;
		}
	}
	if (psPicture->bRuns)
	{
		psPicture->cRuns.Kill();
	}
	psPicture->bRuns = bOpen;
	psPicture->uiLook = psLook->uiLook;
	if (bOpen)
	{
		psPicture->cRuns.Init(&cColours, &cDepths, NULL, 0, pArea->GetDrawer()->IsBlueFirst());
	}
	cDepths.Kill();
	cColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever wants any of them open.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::LookAtAll(CCitySimulation* pcSimulation, int32 iTick)
{
	CCityWalkers*	pcWalkers;
	size			ui;

	if (masDoors.NumElements() == 0)
	{
		return;
	}
	pcWalkers = pcSimulation->GetBehaviour()->GetWalkers();
	LookAtCars(pcSimulation, iTick);
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		LookAtLift(pcWalkers->GetWalking(ui), pcSimulation, iTick);
		if (pcWalkers->IsSeen(pcWalkers->GetWalking(ui)))
		{
			LookAhead(pcWalkers->Get(pcWalkers->GetWalking(ui)), iTick);
		}
	}
	LookAtLoading(pcSimulation->GetBehaviour(), iTick);
}


//////////////////////////////////////////////////////////////////////////
//
// Opens and shuts them by as long as it is since they last were, or if they've only just been found then has them as they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::MoveDoors(int32 iTick)
{
	SAreaDoor*	psDoor;
	size		ui;
	int32		iBy;

	iBy = ((miTick < 0) || (iTick < miTick)) ? SHUTTER_TICKS : iTick - miTick;
	miTick = iTick;
	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		psDoor = masDoors.Get(ui);
		psDoor->iOpen = (iTick - psDoor->iWanted <= DOOR_LINGERS) ? Lesser(psDoor->iOpen + iBy, psDoor->GetTicks()) : Greater(psDoor->iOpen - iBy, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of its doors isn't as far open as it was made with, or one's open and something else in it looks different.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaDoors::IsOld(CAreaDrawer* pcDrawer, SDoorPicture* psPicture)
{
	SAreaDoor*	psDoor;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (psPicture->aiDoors[iSide] != -1)
		{
			psDoor = masDoors.Get((size)psPicture->aiDoors[iSide]);
			if ((psDoor->iOpen != psDoor->iMade) || ((psDoor->iOpen > 0) && (psPicture->uiLook != pcDrawer->GetLook(psPicture->uiShown)->uiLook)))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those pictures, and the doors that are open in them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::FindOld(CAreaDrawer* pcDrawer)
{
	SDoorPicture*	psPicture;
	size			ui;
	int32			iSide;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		psPicture = masPictures.Get(ui);
		psPicture->bOld = IsOld(pcDrawer, psPicture);
		for (iSide = 0; psPicture->bOld && (iSide < CS_Max); iSide++)
		{
			if ((psPicture->aiDoors[iSide] != -1) && (masDoors.Get((size)psPicture->aiDoors[iSide])->iOpen > 0))
			{
				masDoors.Get((size)psPicture->aiDoors[iSide])->bOld = true;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes them again, and has the area draw them.  Returns how many pictures there were.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDoors::MakeOld(Ptr<CCityArea> pArea)
{
	SDoorPicture*	psPicture;
	SAreaDoor*		psDoor;
	size			ui;
	int32			iMade;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		psDoor = masDoors.Get(ui);
		if (psDoor->bOld)
		{
			MakeLeaf(pArea, psDoor, (int32)ui);
		}
		psDoor->bOld = false;
		psDoor->iMade = psDoor->iOpen;
	}
	iMade = 0;
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		psPicture = masPictures.Get(ui);
		if (psPicture->bOld)
		{
			MakePicture(pArea, psPicture);
			pArea->GetDrawer()->GetLook(psPicture->uiShown)->pcInstead = psPicture->bRuns ? &psPicture->cRuns : NULL;
			iMade++;
		}
	}
	return iMade;
}


//////////////////////////////////////////////////////////////////////////
//
// Which are open, and how far, when the area's next drawn.  It's asked after whatever else changes the pictures' looks.
// Returns how many pictures were made again.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDoors::Choose(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	if (iTick != miTick)
	{
		LookAtAll(pcSimulation, iTick);
		MoveDoors(iTick);
	}
	FindOld(pArea->GetDrawer());
	return MakeOld(pArea);
}
