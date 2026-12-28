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
#include "SupportLib/ImageAccessor.h"
#include "AreaChanges.h"
#include "AreaDoors.h"
#include "OwnedVehicles.h"


#define DOOR_PICTURES	8		//The most of one door: a half of a storey's in each, whole and in part.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SAreaDoor::Init(void)
{
	bMade = false;
	iOpen = 0;
	iDrawn = 0;
	iWanted = -DOOR_LINGERS - 1;
	asPixels.Init();
}
void SAreaDoor::Kill(void) { asPixels.Kill(); }
int32 SAreaDoor::GetTicks(void) const { return bRises ? SHUTTER_TICKS : DOOR_SLIDE_TICKS; }		//Until it's wide open.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
	masDoors.Init();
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
bool CAreaDoors::IsOf(SAreaDoor* psDoor, SAreaPicture* psShown)
{
	return (psShown->uiX == psDoor->uiX) && (psShown->uiY == psDoor->uiY) && (psShown->uiLevel / LEVELS_IN_STOREY == psDoor->iStorey) && ((GetSidesOf(psShown, psDoor->bRises) & (1 << psDoor->uiSide)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, which has just been drawn with them shut.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::Find(Ptr<CCityArea> pArea)
{
	SAreaPicture*	psShown;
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
		for (iSide = 0; (uiSides != 0) && (iSide < CS_Max); iSide++)
		{
			if ((uiSides & (1 << iSide)) != 0)
			{
				AddDoor(psShown, (ECitySide)iSide, (uiRise & (1 << iSide)) != 0);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's pictures are one after another, so if it's of a door that there is already then that's one of the last.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::AddDoor(SAreaPicture* psShown, ECitySide eSide, bool bRises)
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
			return;
		}
	}
	psDoor = masDoors.Add();
	psDoor->Init();
	psDoor->uiX = psShown->uiX;
	psDoor->uiY = psShown->uiY;
	psDoor->iStorey = (int16)(psShown->uiLevel / LEVELS_IN_STOREY);
	psDoor->uiSide = (uint8)eSide;
	psDoor->bRises = bRises;
	psDoor->bDouble = !bRises && mpcStore->HasDoubleDoor(psShown->uiPicture, eSide);
	psDoor->bBack = (MixNumber(((uint32)psShown->uiX << 16) + ((uint32)psShown->uiY << 2) + eSide) & 1) != 0;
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
// Its pixels in one of the pictures that it's in: those that aren't as near once it's open.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::AddLeaf(SAreaDoor* psDoor, Ptr<CCityArea> pArea, SAreaPicture* psShown, CDepthPicture* pcOpened)
{
	CDepthPicture*	pcShut;
	CColourPicture*	pcColours;
	SDoorPixel*		psPixel;
	uint16			uiShut;
	int32			x;
	int32			y;

	pcShut = pArea->GetDepths()->GetPicture(psShown->uiPicture);
	pcColours = mpcStore->GetColours(psShown->uiPicture);
	for (y = 0; y < pcShut->GetHeight(); y++)
	{
		for (x = 0; x < pcShut->GetWidth(); x++)
		{
			uiShut = pcShut->Get(x, y);
			if ((uiShut == 0) || (uiShut == pcOpened->Get(x, y)))
			{
				continue;
			}
			psPixel = psDoor->asPixels.Get((size)(psShown->sPlace.y + y - psDoor->sCorner.y) * psDoor->sSize.x + psShown->sPlace.x + x - psDoor->sCorner.x);
			psPixel->bLeaf = true;
			psPixel->sLeaf = pcColours->Get(x, y);
			psPixel->iLeaf = psShown->iDepth + uiShut - 1;
			psPixel->bSeen = pArea->GetDepths()->IsSeen(psShown->uiPicture, psShown->sPlace.x, psShown->sPlace.y, psShown->iDepth, x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen of a picture through it, if that's nearer than what's been found so far.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::AddBehind(SAreaDoor* psDoor, SAreaPicture* psShown, CColourPicture* pcColours, CDepthPicture* pcDepths)
{
	SDoorPixel*	psPixel;
	SInt32Vec2	sFrom;
	ARGB32		sColour;
	uint16		uiDepth;
	int32		iDepth;
	int32		x;
	int32		y;

	sFrom.Init(psShown->sPlace.x - psDoor->sCorner.x, psShown->sPlace.y - psDoor->sCorner.y);
	for (y = Greater(0, -sFrom.y); y < Lesser(pcDepths->GetHeight(), psDoor->sSize.y - sFrom.y); y++)
	{
		for (x = Greater(0, -sFrom.x); x < Lesser(pcDepths->GetWidth(), psDoor->sSize.x - sFrom.x); x++)
		{
			psPixel = psDoor->asPixels.Get((size)(sFrom.y + y) * psDoor->sSize.x + sFrom.x + x);
			uiDepth = pcDepths->Get(x, y);
			if (!psPixel->bLeaf || (uiDepth == 0))
			{
				continue;
			}
			iDepth = psShown->iDepth + uiDepth - 1;
			sColour = pcColours->Get(x, y);
			if ((iDepth < psPixel->iLeaf) && (iDepth >= psPixel->iGap) && (sColour != COLOUR_CLEAR))
			{
				psPixel->iGap = iDepth;
				psPixel->sGap = sColour;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::MakePixels(SAreaDoor* psDoor, Ptr<CCityArea> pArea)
{
	CColourPicture	acColours[DOOR_PICTURES];
	CDepthPicture	acDepths[DOOR_PICTURES];
	SAreaPicture*	apsShown[DOOR_PICTURES];
	SAreaPicture*	psShown;
	CDepthPicture*	pcDepths;
	SInt32Vec2		sSize;
	SInt32Vec2		sEnd;
	size			uiShown;
	size			ui;
	int32			iPictures;
	int32			iTop;
	int32			i;

	psDoor->bMade = true;
	iPictures = 0;
	for (uiShown = 0; (uiShown < pArea->NumShown()) && (iPictures < DOOR_PICTURES); uiShown++)
	{
		psShown = pArea->GetShown(uiShown);
		if (!IsOf(psDoor, psShown) || (pArea->GetDepths()->GetPicture(psShown->uiPicture) == NULL))
		{
			continue;
		}
		apsShown[iPictures] = psShown;
		sSize = mpcStore->GetSize(psShown->uiPicture);
		if (iPictures == 0)
		{
			psDoor->sCorner = psShown->sPlace;
			sEnd = psShown->sPlace;
		}
		psDoor->sCorner.Init(Lesser(psDoor->sCorner.x, psShown->sPlace.x), Lesser(psDoor->sCorner.y, psShown->sPlace.y));
		sEnd.Init(Greater(sEnd.x, psShown->sPlace.x + sSize.x), Greater(sEnd.y, psShown->sPlace.y + sSize.y));
		acColours[iPictures].Init();
		acDepths[iPictures].Init();
		mpcStore->DrawOpened(&acColours[iPictures], &acDepths[iPictures], psShown->uiPicture, (ECitySide)psDoor->uiSide);
		iPictures++;
	}
	psDoor->sSize.Init(0, 0);
	if (iPictures == 0)
	{
		return;
	}
	psDoor->sSize.Init(sEnd.x - psDoor->sCorner.x, sEnd.y - psDoor->sCorner.y);
	psDoor->asPixels.AddNum((size)psDoor->sSize.x * psDoor->sSize.y);
	memset(psDoor->asPixels.GetData(), 0, psDoor->asPixels.NumElements() * sizeof(SDoorPixel));
	for (i = 0; i < iPictures; i++)
	{
		AddLeaf(psDoor, pArea, apsShown[i], &acDepths[i]);
	}
	psDoor->iLeft = psDoor->sSize.x;
	psDoor->iRight = 0;
	psDoor->iTall = 0;
	for (ui = 0; ui < psDoor->asPixels.NumElements(); ui++)
	{
		if (psDoor->asPixels.Get(ui)->bLeaf)
		{
			psDoor->iLeft = Lesser(psDoor->iLeft, (int32)(ui % psDoor->sSize.x));
			psDoor->iRight = Greater(psDoor->iRight, (int32)(ui % psDoor->sSize.x) + 1);
		}
	}
	for (i = 0; i < psDoor->sSize.x; i++)
	{
		iTop = -1;
		for (ui = i; ui < psDoor->asPixels.NumElements(); ui += psDoor->sSize.x)
		{
			if (psDoor->asPixels.Get(ui)->bLeaf)
			{
				iTop = (iTop < 0) ? (int32)(ui / psDoor->sSize.x) : iTop;
				psDoor->iTall = Greater(psDoor->iTall, (int32)(ui / psDoor->sSize.x) - iTop + 1);
			}
		}
	}
	for (uiShown = 0; uiShown < pArea->NumShown(); uiShown++)
	{
		psShown = pArea->GetShown(uiShown);
		sSize = mpcStore->GetSize(psShown->uiPicture);
		pcDepths = pArea->GetDepths()->GetPicture(psShown->uiPicture);
		if ((pcDepths == NULL) || (psShown->sPlace.x >= sEnd.x) || (psShown->sPlace.y >= sEnd.y) || (psShown->sPlace.x + sSize.x <= psDoor->sCorner.x) || (psShown->sPlace.y + sSize.y <= psDoor->sCorner.y))
		{
			continue;
		}
		for (i = 0; (i < iPictures) && (apsShown[i] != psShown); i++)
		{
		}
		AddBehind(psDoor, psShown, (i < iPictures) ? &acColours[i] : mpcStore->GetColours(psShown->uiPicture), (i < iPictures) ? &acDepths[i] : pcDepths);
	}
	for (i = 0; i < iPictures; i++)
	{
		acColours[i].Kill();
		acDepths[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was so far back along the wall from there, or below it, before the door was as far open as it is.  NULL if that's none of the door.
//
//////////////////////////////////////////////////////////////////////////
SDoorPixel* CAreaDoors::GetSlid(SAreaDoor* psDoor, int32 x, int32 y)
{
	SDoorPixel*	psFrom;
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
			return NULL;
		}
	}
	if ((x < 0) || (x >= psDoor->sSize.x) || (y < 0) || (y >= psDoor->sSize.y))
	{
		return NULL;
	}
	psFrom = psDoor->asPixels.Get((size)y * psDoor->sSize.x + x);
	return psFrom->bLeaf ? psFrom : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// As far open as it is: each pixel's what has slid there, or what's behind it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDoors::DrawDoor(SAreaDoor* psDoor, Ptr<CCityArea> pArea, CImageAccessor* pcColour)
{
	SDoorPixel*	psPixel;
	SDoorPixel*	psFrom;
	ARGB32		sColour;
	int32		x;
	int32		y;

	for (y = 0; y < psDoor->sSize.y; y++)
	{
		for (x = 0; x < psDoor->sSize.x; x++)
		{
			psPixel = psDoor->asPixels.Get((size)y * psDoor->sSize.x + x);
			if (!psPixel->bSeen || (psPixel->iGap == 0))
			{
				continue;
			}
			psFrom = GetSlid(psDoor, x, y);
			sColour = (psFrom != NULL) ? psFrom->sLeaf : psPixel->sGap;
			pArea->GetGlow()->Light(psDoor->sCorner.x + x, psDoor->sCorner.y + y, &sColour);
			pcColour->Set(psDoor->sCorner.x + x, psDoor->sCorner.y + y, &sColour);
			pArea->GetDepths()->GetRow(psDoor->sCorner.y + y)[psDoor->sCorner.x + x] = (psFrom != NULL) ? psPixel->iLeaf : psPixel->iGap;
		}
	}
	psDoor->iDrawn = psDoor->iOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// Opens and shuts them by as long as it is since they were last drawn, or if they've only just been found then has them as
// they'd be.  Returns how many were drawn again.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDoors::Draw(Ptr<CCityArea> pArea, Ptr<CImage> pImage, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityWalkers*	pcWalkers;
	CImageAccessor*	pcColour;
	SAreaDoor*		psDoor;
	size			ui;
	int32			iBy;
	int32			iDrawn;

	if ((masDoors.NumElements() == 0) || (iTick == miTick))
	{
		return 0;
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
	iBy = ((miTick < 0) || (iTick < miTick)) ? SHUTTER_TICKS : iTick - miTick;
	miTick = iTick;
	iDrawn = 0;
	pcColour = CreateColourAccessor(pImage);
	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		psDoor = masDoors.Get(ui);
		psDoor->iOpen = (iTick - psDoor->iWanted <= DOOR_LINGERS) ? Lesser(psDoor->iOpen + iBy, psDoor->GetTicks()) : Greater(psDoor->iOpen - iBy, 0);
		if (psDoor->iOpen == psDoor->iDrawn)
		{
			continue;
		}
		if (!psDoor->bMade)
		{
			MakePixels(psDoor, pArea);
		}
		DrawDoor(psDoor, pArea, pcColour);
		iDrawn++;
	}
	pcColour->Kill();
	return iDrawn;
}

