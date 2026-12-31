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
#include <math.h>
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "AreaChanges.h"
#include "AreaMovers.h"
#include "CityFires.h"
#include "WeldSparks.h"
#include "VehicleColours.h"
#include "CityUnits.h"


#define MOVER_PAST		48		//Pixels past the area's edges that what moves is found in, for when it's moved before the next tick.
#define MOVER_DEPTH		(2 * DEPTH_UNITS)	//How much nearer than each pixel of someone or of a vehicle something is before it's in front of it.
#define FLAT_DEPTH		(2 * DEPTH_UNITS)	//The same for what's all as near as the place that it's drawn at: a plume, a dish.
#define MARKED_COLOUR	GetColour(0xf0d890)	//Pale yellow, as the street's lamps are.
#define FOLLOWED_COLOUR	GetColour(0x60d8e8)	//Cyan.
#define MARKED_NEAR		3					//How many pixels from someone still points at them.
#define LIGHTS_HALF		31					//How many have to have died since the city began before half of a shrine's wall is lit,
#define LIGHTS_ALL		63					//and all of it.
#define MOVER_HALF		WALK_UNITS			//Half as wide as the room that someone takes, or a plume, or a dish,
#define MOVER_HIGH		(PATTERN_SIZE * WALK_UNITS)	//and how high.
#define CRADLE_ROPE		(WALK_UNITS * 216 / 10)	//From a cradle's floor at its highest to the top of the wall.
#define CRADLE_MIDDLE	(TRAFFIC_CELL / 2)
#define SHAFT_FAR		(3 * WALK_UNITS)	//Somebody who's so near the back of a glass lift's shaft, or nearer, isn't to be seen through it.
#define COT_DEPTH		(4 * DEPTH_UNITS)	//For a baby to be seen through the rails of its cot, which are as if they were solid.
#define CHAIR_BACK_DEPTH	(2 * DEPTH_UNITS)	//How much further off whoever has the back of a small chair in front of them is.


static_assert(WALK_UNITS == DEPTH_UNITS, "How near somebody or a vehicle is, is where they are in WALK_UNITS, x and y added up.");


//////////////////////////////////////////////////////////////////////////
//
// Of nothing yet.
//
//////////////////////////////////////////////////////////////////////////
void SAreaMover::Init(void)
{
	pcPicture = NULL;
	pcDepths = NULL;
	sCorner.Init(0, 0);
	iDepth = 0;
	bLong = false;
	uiWho = BEHAVIOUR_NONE;
	uiVehicle = BEHAVIOUR_NONE;
	uiDriver = BEHAVIOUR_NONE;
	uiDriven = BEHAVIOUR_NONE;
	uiAtWheel = BEHAVIOUR_NONE;
	pcWithin = NULL;
	pcSeats = NULL;
	iSeats = 0;
	bAround = false;
	sWithin.Init(0, 0);
	pcGlass = NULL;
	iGlass = 0;
	bHangs = false;
	bMark = false;
	iRows = 0;
	uiMover = MOVER_NOBODY;
	sPlace.Init(0, 0, 0);
	sBack.Init(0, 0, 0);
	uiGlassLift = CITY_NONE;
	uiParts = 0;
	uiFirst = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a picture whose upper left is there on the area, at a place.  The room it takes is still to be said.
//
//////////////////////////////////////////////////////////////////////////
void SAreaMover::Init(CColourPicture* pcColours, CDepthPicture* pcNear, SInt32Vec2 sUpperLeft, SInt32Vec3 sAt)
{
	Init();
	pcPicture = pcColours;
	pcDepths = pcNear;
	sCorner = sUpperLeft;
	iDepth = sAt.x + sAt.y;
	sPlace = sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted people are in szDirectory, which may be NULL.  The vehicles
// are put together from the store's pictures of parked ones.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory)
{
	mcPeople.Init(szDirectory);
	mcVehicles.Init(pcGrid->GetPropTable(), pcStore->GetPropPictures(), szDirectory);
	mcFlames.Init();
	mcCandles.Init(pcStore);
	mcTurning.Init(szDirectory);
	mcPreview.Init(pcGrid, pcStore);
	mcLifts.Init(pcStore);
	mcWork.Init(pcStore, pcGrid->GetPropTable());
	mpcStore = pcStore;
	mpcGrid = pcGrid;
	mbFlames = true;
	mcPlaces.Init();
	msNorth.Init(0, 0);
	msFound.Init(0, 0);
	miLevels = -1;
	msMoved.Init(0, 0);
	masFound.Init();
	masMoved.Init();
	masLamps.Init();
	masSeen.Init();
	masParts.Init();
	masRiders.Init();
	mauiPut.Init();
	muiMarked = BEHAVIOUR_NONE;
	muiMarkedDriver = BEHAVIOUR_NONE;
	muiFollowed = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Kill(void)
{
	mauiPut.Kill();
	masRiders.Kill();
	masParts.Kill();
	masSeen.Kill();
	masLamps.Kill();
	masMoved.Kill();
	masFound.Kill();
	mcPlaces.Kill();
	mcWork.Kill();
	mcLifts.Kill();
	mcPreview.Kill();
	mcTurning.Kill();
	mcCandles.Kill();
	mcFlames.Kill();
	mcVehicles.Kill();
	mcPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many people, vehicles and flames were in the area when they were last found,
// those behind something too.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::NumSeen(void) const { return masSeen.NumElements(); }
CLiveFlames* CAreaMovers::GetFlames(void) { return &mcFlames; }


//////////////////////////////////////////////////////////////////////////
//
// Whether flames are drawn: they are unless this says not.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::SetFlames(bool bFlames)
{
	mbFlames = bFlames;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place, someone's feet or a vehicle's middle, is on the area's
// picture.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sFeet;

	sNorth = pArea->GetPlace(0, 0, 0);
	sFeet = GetWalkScreenPlace(sPlace);
	sFeet.x += sNorth.x;
	sFeet.y += sNorth.y;
	return sFeet;
}


//////////////////////////////////////////////////////////////////////////
//
// How far on the screen it is from a place to one that's sBy from it.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetScreenShift(SInt32Vec3 sPlace, SInt32Vec3 sBy)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	sFrom = GetWalkScreenPlace(sPlace);
	sTo = GetWalkScreenPlace(SInt32Vec3(sPlace.x + sBy.x, sPlace.y + sBy.y, sPlace.z + sBy.z));
	return SInt32Vec2(sTo.x - sFrom.x, sTo.y - sFrom.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How far from where it is something's drawn, fPart of the way there from where it was.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 GetPartBack(SInt32Vec3 sBack, float32 fPart)
{
	fPart = 1.0f - fPart;
	return SInt32Vec3((int32)floorf((float32)sBack.x * fPart + 0.5f), (int32)floorf((float32)sBack.y * fPart + 0.5f), (int32)floorf((float32)sBack.z * fPart + 0.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place may be in the area, without working out where.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sMiddle;
	int32		iFar;

	sMiddle = pArea->GetMiddle();
	iFar = pArea->GetReach() * PATTERN_SIZE * WALK_UNITS;
	return (abs(sPlace.x - sMiddle.x * PATTERN_SIZE * WALK_UNITS) <= iFar) && (abs(sPlace.y - sMiddle.y * PATTERN_SIZE * WALK_UNITS) <= iFar);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a person's picture would be on the area, as putting one together that wouldn't be is a waste.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsPersonOn(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sFeet;

	sFeet = GetMoverPlace(pArea, sPlace);
	return (sFeet.x > PERSON_FEET_X - PERSON_PICTURE_WIDTH - MOVER_PAST) && (sFeet.x < pArea->GetWidth() + PERSON_FEET_X + MOVER_PAST) &&
		(sFeet.y > PERSON_FEET_Y - PERSON_PICTURE_HEIGHT - MOVER_PAST) && (sFeet.y < pArea->GetHeight() + PERSON_FEET_Y + MOVER_PAST);
}


//////////////////////////////////////////////////////////////////////////
//
// How many levels the area shows of the column a place is in.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetLevelsAt(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetCellAt(sPlace);
	return pArea->GetLevelsAt(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a place is on is one of the levels the area shows: a railway's bed or a raised road may not be.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetCellAt(sPlace);
	return sPlace.z <= (mpcGrid->GetGroundHeight(sCell.x, sCell.y) + pArea->GetLevelsAt(sCell.x, sCell.y) * PATTERN_SIZE) * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell a place is in, or the nearest if it's past the city's edge.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CAreaMovers::GetCellAt(SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell.x = Greater(0, Lesser(sPlace.x / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetWidth() - 1));
	sCell.y = Greater(0, Lesser(sPlace.y / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetDepth() - 1));
	return sCell;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps it, by how near its middle is, if any of it is on the area, or not far past its edges, where it is now or where it was.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho)
{
	size	uiPlace;

	psMover->uiWho = uiWho;
	if (psMover->uiMover != MOVER_NOBODY)
	{
		mcPlaces.Keep(psMover->uiMover, psMover->sPlace);
		psMover->sBack = mcPlaces.GetBack(psMover->uiMover, psMover->sPlace);
	}
	if (IsOn(pArea, psMover, SInt32Vec2(0, 0), MOVER_PAST) || IsOn(pArea, psMover, GetScreenShift(psMover->sPlace, psMover->sBack), MOVER_PAST))
	{
		for (uiPlace = masFound.NumElements(); (uiPlace > 0) && (masFound.Get(uiPlace - 1)->iDepth > psMover->iDepth); uiPlace--)
		{
		}
		masFound.InsertAt(psMover, uiPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of its picture would be on the area, or iPast pixels past its edges, so many pixels from where it is.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsOn(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sShift, int32 iPast)
{
	return (psMover->sCorner.x + sShift.x + psMover->pcPicture->GetWidth() > -iPast) && (psMover->sCorner.x + sShift.x < pArea->GetWidth() + iPast) &&
		(psMover->sCorner.y + sShift.y + psMover->pcPicture->GetHeight() > -iPast) && (psMover->sCorner.y + sShift.y < pArea->GetHeight() + iPast);
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of someone, or of a thing, at a place, and so much nearer than it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::MakePerson(Ptr<CCityArea> pArea, SAreaMover* psDest, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer)
{
	SInt32Vec2	sFeet;

	sFeet = GetMoverPlace(pArea, sPlace);
	psDest->Init(&psPicture->cColours, &psPicture->cDepths, SInt32Vec2(sFeet.x - PERSON_FEET_X, sFeet.y - PERSON_FEET_Y), sPlace);
	psDest->iDepth += iNearer;
	psDest->sBox.Init(sPlace, MOVER_HALF, MOVER_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho)
{
	SAreaMover	sMover;

	MakePerson(pArea, &sMover, psPicture, sPlace, iNearer);
	sMover.uiMover = (uiWho != BEHAVIOUR_NONE) ? MakeMover(MVS_Person, uiWho) : MOVER_NOBODY;
	AddMover(pArea, &sMover, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen at the muzzle of the gun that somebody has just fired.  It's found after them, so it's drawn over them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddFlash(Ptr<CCityArea> pArea, SPersonPicture* psWho, EPersonThing eWeapon, SInt32Vec3 sPlace, int32 iNearer)
{
	SFlashPicture*	psFlash;
	SAreaMover		sMover;

	psFlash = mcPeople.DrawFlash(psWho, eWeapon);
	if (psFlash == NULL)
	{
		return;
	}
	MakePerson(pArea, &sMover, psWho, sPlace, iNearer);
	sMover.pcPicture = &psFlash->cColours;
	sMover.pcDepths = &psFlash->cDepths;
	sMover.sCorner.x += PERSON_FEET_X + psFlash->sCorner.x;
	sMover.sCorner.y += PERSON_FEET_Y + psFlash->sCorner.y;
	AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of a vehicle, or of some of a train, whose middle on the road is at a place.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::MakeVehicle(Ptr<CCityArea> pArea, SAreaMover* psDest, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading)
{
	const SVehicleKind*	psKind;
	SInt32Vec2			sMiddle;

	psKind = &gasVehicleKinds[uiKind];
	sMiddle = GetMoverPlace(pArea, sPlace);
	psDest->Init(&psPicture->cColours, &psPicture->cDepths, SInt32Vec2(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y), sPlace);
	psDest->sBox.Init(sPlace, uiHeading, psKind->iLong, psKind->iWide, psKind->iHigh);
	psDest->bLong = true;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's over another at the same place is that much higher.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle, uint32 uiMover, uint16 uiDriven, int32 iOver)
{
	SAreaMover	sMover;

	MakeVehicle(pArea, &sMover, psPicture, sPlace, uiKind, uiHeading);
	sMover.sBox.sPlace.z += iOver;
	sMover.uiMover = uiMover;
	sMover.uiVehicle = uiVehicle;
	sMover.uiDriven = uiDriven;
	AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's drawn by themselves in the area: on a storey that it shows, and neither inside something nor riding.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsPersonSeen(Ptr<CCityArea> pArea, SPersonShown* psPerson)
{
	return !psPerson->bInside && (psPerson->uiAboard == CITY_NONE) && (psPerson->iStorey * LEVELS_IN_STOREY < GetLevelsAt(pArea, psPerson->sPlace)) && (!psPerson->bRaised || IsBelowTop(pArea, psPerson->sPlace)) && IsPersonOn(pArea, psPerson->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone put together as they are now, with what they've in their hands.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CAreaMovers::DrawPerson(SPersonShown* psShown, int32 iTick)
{
	SPersonPicture*	psPicture;

	psPicture = psShown->bBaby ? mcPeople.DrawThing(TH_BabyLying, psShown->uiFacing) : mcPeople.Draw(psShown->psWear, psShown->ePose, psShown->uiFacing, psShown->uiWalked / GetFrameUnits(psShown->ePose), psShown->eCarried, psShown->iTwist);
	mcPeople.DrawTouches(psPicture, psShown, (uint32)iTick);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a small chair with a back, which is nearer to whoever sits on it than MOVER_DEPTH.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSmallChair(uint16 uiProp) { return (uiProp == PR_KitchenChair) || (uiProp == PR_SteelChair) || (uiProp == PR_SwivelChair) || (uiProp == PR_HighBackedChair); }


//////////////////////////////////////////////////////////////////////////
//
// How much nearer than their place they're drawn.  Whoever's seen from behind on a small chair is further, so that its back is
// in front of theirs.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetPersonNearer(SPersonShown* psPerson)
{
	if (psPerson->bBaby)
	{
		return COT_DEPTH;
	}
	return (psPerson->bOn && IsSmallChair(psPerson->uiOn) && !IsSeenSide(psPerson->uiFacing)) ? -CHAIR_BACK_DEPTH : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A prop that's no part of the city, turned as it is, whose corner is where that has it in its game cell.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddProp(Ptr<CCityArea> pArea, SPropShown* psShown, uint32 uiMover)
{
	const SPropShape*	psShape;
	SPropPicture*		psPicture;
	SAreaMover			sMover;
	SInt32Vec3			sCorner;
	SInt32Vec2			sPlace;

	psShape = mpcGrid->GetPropTable()->Get(psShown->uiProp);
	psPicture = mpcStore->GetPropPictures()->Get(mpcStore->GetPropPictures()->Find(psShown->uiProp, psShown->uiFacing));
	sCorner = psShown->sPlace;
	sCorner.x += (psShape->asHomes[psShown->uiFacing].x - PATTERN_SIZE / 2) * WALK_UNITS;
	sCorner.y += (psShape->asHomes[psShown->uiFacing].y - PATTERN_SIZE / 2) * WALK_UNITS;
	sPlace = GetMoverPlace(pArea, sCorner);
	sMover.Init();
	sMover.pcPicture = &psPicture->cColours;
	sMover.sCorner.Init(sPlace.x + psPicture->sCorner.x, sPlace.y + psPicture->sCorner.y);
	sMover.iDepth = psShown->sPlace.x + psShown->sPlace.y - 1;		//Whoever's on it is over it, and somebody under a sheet over what brings them.
	sMover.uiMover = uiMover;
	sMover.sPlace = psShown->sPlace;
	sMover.sBox.Init(psShown->sPlace, MOVER_HALF, MOVER_HIGH);
	AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// How much farther somebody is than where they stand, if they're close behind the wall of a glass lift's shaft: it's thin, and nothing else of the
// building is in front of it.  Not on the highest storey that's shown, which is looked down into.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetBehindGlass(Ptr<CCityArea> pArea, CIndoorWays* pcWays, SPersonShown* psShown)
{
	SRoomCore*	psGlass;
	uint16		uiCore;
	SInt32Vec2	sIn;		//How far it is to the shaft, to the east and to the south.

	if (((psShown->iStorey + 1) * LEVELS_IN_STOREY >= GetLevelsAt(pArea, psShown->sPlace)) || psShown->bRaised)
	{
		return 0;
	}
	uiCore = pcWays->GetCoreOf(MakeCityPlace(SInt32Vec2(psShown->sPlace.x / WALK_UNITS, psShown->sPlace.y / WALK_UNITS), psShown->iStorey));
	if ((uiCore == CITY_NONE) || (pcWays->GetCore(uiCore)->uiGlass == CITY_NONE))
	{
		return 0;
	}
	psGlass = pcWays->GetCore(pcWays->GetCore(uiCore)->uiGlass);
	sIn.Init(psGlass->sLift.x * TRAFFIC_CELL - psShown->sPlace.x, psGlass->sLift.y * TRAFFIC_CELL - psShown->sPlace.y);
	return ((sIn.x > -TRAFFIC_CELL) && (sIn.x <= SHAFT_FAR) && (sIn.y > -TRAFFIC_CELL) && (sIn.y <= SHAFT_FAR)) ? SHAFT_FAR : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who can be seen in the area: out of doors, and in the rooms of the storeys it shows.  And what lies
// about there.  Whoever's riding is found with what they ride in, and whoever's in a glass lift is kept until that is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SPropShown		sProp;
	SAreaMover		sRider;
	SItemShown*		psItem;
	SPersonPicture*	psPicture;
	uint16			uiWho;
	int32			iNearer;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcPeople->SetShown(pArea->GetMiddle(), pArea->GetReach());
	pcPeople->GetPeopleShown()->FindCarried();
	mcPeople.Restart();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)) && !pcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson) && IsPersonSeen(pArea, &sPerson))
		{
			if (sPerson.uiGlassLift != CITY_NONE)
			{
				MakePerson(pArea, &sRider, DrawPerson(&sPerson, iTick), sPerson.sPlace, 0);
				sRider.uiWho = uiWho;
				sRider.uiGlassLift = sPerson.uiGlassLift;
				masRiders.Add(&sRider);
				continue;
			}
			psPicture = DrawPerson(&sPerson, iTick);
			iNearer = GetPersonNearer(&sPerson) - (sPerson.bBaby ? 0 : GetBehindGlass(pArea, pcSimulation->GetWays(), &sPerson));
			AddPerson(pArea, psPicture, sPerson.sPlace, iNearer, uiWho);
			if (sPerson.bFires)
			{
				AddFlash(pArea, psPicture, sPerson.eCarried, sPerson.sPlace, iNearer);
			}
			if (pcPeople->GetPeopleShown()->FindBag(uiWho, &sPerson, &sProp))
			{
				AddProp(pArea, &sProp, MakeMover(MVS_Bag, uiWho));
			}
		}
	}
	for (ui = 0; ui < pcPeople->GetGivenLifts()->NumLifts(); ui++)
	{
		if (pcPeople->GetPeopleShown()->FindStretcher(pcPeople->GetGivenLifts()->GetLift(ui)->uiDriver, &sProp) && (sProp.iStorey * LEVELS_IN_STOREY < GetLevelsAt(pArea, sProp.sPlace)) && IsPersonOn(pArea, sProp.sPlace))
		{
			AddProp(pArea, &sProp, MakeMover(MVS_Stretcher, pcPeople->GetGivenLifts()->GetLift(ui)->uiDriver));
		}
	}
	pcPeople->GetPeopleShown()->FindFallen();
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumFallen(); ui++)
	{
		sProp = *pcPeople->GetPeopleShown()->GetFallen(ui);
		if ((sProp.iStorey * LEVELS_IN_STOREY < GetLevelsAt(pArea, sProp.sPlace)) && IsPersonOn(pArea, sProp.sPlace))
		{
			AddProp(pArea, &sProp);
		}
	}
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumLying(); ui++)
	{
		psItem = pcPeople->GetPeopleShown()->GetLying(ui);
		if ((psItem->iStorey * LEVELS_IN_STOREY < GetLevelsAt(pArea, psItem->sPlace)) && IsPersonOn(pArea, psItem->sPlace))
		{
			AddPerson(pArea, mcPeople.DrawThing(psItem->eThing, CS_East), psItem->sPlace, 0, BEHAVIOUR_NONE);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in it goes before those who are nearer.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddCarried(SAreaMover* psCarrier, SAreaMover* psCarried)
{
	SAreaMover*	psInside;
	size		uiPlace;

	psInside = masParts.Get(psCarrier->uiFirst);
	if ((psCarried->sCorner.x + psCarried->pcPicture->GetWidth() <= psInside->sCorner.x) || (psCarried->sCorner.x >= psInside->sCorner.x + psInside->pcPicture->GetWidth()) ||
	    (psCarried->sCorner.y + psCarried->pcPicture->GetHeight() <= psInside->sCorner.y) || (psCarried->sCorner.y >= psInside->sCorner.y + psInside->pcPicture->GetHeight()))
	{
		return;		//In the next length, too far along to be seen through the windows of this one.
	}
	psCarried->sBox = psCarrier->sBox;	//What's in front of it or behind it is of them too.
	psCarried->bLong = true;
	psCarried->pcWithin = psInside->pcPicture;
	psCarried->sWithin = psInside->sCorner;
	psCarried->pcSeats = psInside->pcSeats;
	psCarried->iSeats = psInside->iDepth;
	psCarried->bAround = psInside->bAround;
	for (uiPlace = masParts.NumElements(); (uiPlace > psCarrier->uiFirst + 1) && (masParts.Get(uiPlace - 1)->iDepth > psCarried->iDepth); uiPlace--)
	{
	}
	masParts.InsertAt(psCarried, uiPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 MakeVehicleMover(uint16 uiVehicle, int32 iPart) { return MakeMover(MVS_Vehicle, (uint32)uiVehicle * TRAIN_PARTS + (uint32)iPart); }


//////////////////////////////////////////////////////////////////////////
//
// Something people ride in, or one length of it, with everyone who's in it.  It's found as one thing, its outside, and all of it's drawn when that's
// come to.  False if there's no picture of its inside, or nobody rides in that kind.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::AddCarrier(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, int32 iTick)
{
	const SCarrierPlace*	psPlace;
	SCarrierPart			sCarrier;
	SPersonWear				sWear;
	SAreaMover				sOutside;
	SAreaMover				sPart;
	uint16					uiOwned;
	SVehiclePicture*		psInside;
	uint8					uiKind;
	size					uiOutside;
	size					ui;

	if (!GetCarrierPart(pcPeople, uiVehicle, iPart, &sCarrier))
	{
		return false;
	}
	uiKind = sCarrier.psCarrier->uiKind;
	psInside = sCarrier.psCarrier->bOpen ? mcVehicles.GetSatOn(uiKind, sCarrier.uiColour, sCarrier.uiHeading) : mcVehicles.GetInside(uiKind, sCarrier.uiHeading, sCarrier.uiDoors);
	if (psInside == NULL)
	{
		return false;
	}
	uiOwned = GetOwnedOf(pcPeople, uiVehicle);
	if ((uiOwned != BEHAVIOUR_NONE) && HasBeacons(uiKind) && pcPeople->GetVehicles()->IsDriven(uiOwned))
	{
		sCarrier.uiColour = GetBeaconColour(sCarrier.uiColour, iTick + (int32)uiOwned * 7);
	}
	MakeVehicle(pArea, &sOutside, mcVehicles.Get(uiKind, sCarrier.uiColour, sCarrier.uiHeading, sCarrier.uiDoors), sCarrier.sPlace, uiKind, sCarrier.uiHeading);
	sOutside.uiMover = MakeVehicleMover(uiVehicle, iPart);
	if (uiOwned != BEHAVIOUR_NONE)
	{
		sOutside.uiVehicle = uiOwned;	//It's pressed for itself, and whoever's in it where they're seen.
	}
	else
	{
		sOutside.uiAtWheel = pcPeople->GetPeopleShown()->GetCarried()->FindDriver(sCarrier.psCarrier, uiVehicle, iPart);
		sOutside.uiDriven = (sOutside.uiAtWheel == BEHAVIOUR_NONE) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
	}
	sOutside.uiFirst = masParts.NumElements();
	if (sCarrier.psCarrier->bOpen)
	{
		sPart = sOutside;		//It's behind them, and nothing's drawn over them.
		sPart.uiFirst = 0;
		sPart.uiMover = MOVER_NOBODY;
		sPart.bAround = true;
	}
	else
	{
		MakeVehicle(pArea, &sPart, psInside, sCarrier.sPlace, uiKind, sCarrier.uiHeading);
	}
	sPart.pcSeats = &psInside->cSeats;
	masParts.Add(&sPart);
	for (ui = 0; ui < sCarrier.psCarrier->uiPlaces; ui++)
	{
		psPlace = &sCarrier.psCarrier->asPlaces[ui];
		if (psPlace->bDriver && sCarrier.bOutsider && (sOutside.uiAtWheel == BEHAVIOUR_NONE))
		{
			MakeOutsiderWear(&sWear, pcPeople->GetSeed(), uiVehicle);
			MakePerson(pArea, &sPart, mcPeople.Draw(&sWear, (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, sCarrier.uiHeading), 0, TH_None, GetCarrierTwist(sCarrier.uiHeading)), GetCarrierPlace(psPlace, sCarrier.sPlace, sCarrier.uiHeading), 0);
			sPart.uiDriver = uiVehicle;
			AddCarried(&sOutside, &sPart);
		}
	}
	if ((uiOwned == BEHAVIOUR_NONE) || (pcPeople->GetDrives()->GetState(uiOwned) != DR_None))
	{
		AddCarriedIn(pArea, pcPeople, uiVehicle, iPart, &sOutside, iTick);
	}
	uiOutside = masParts.NumElements();
	if (!sCarrier.psCarrier->bOpen)
	{
		masParts.Add(&sOutside);
	}
	for (ui = sOutside.uiFirst; ui < uiOutside; ui++)
	{
		sPart = *masParts.Get(ui);
		if (GetMark(&sPart) != COLOUR_CLEAR)
		{
			sPart.bMark = true;		//Again, over all of it, but in a car only down to the bottom of its windows, as their legs would be in the road.
			sPart.iRows = (sCarrier.psCarrier->bWalkedIn || sCarrier.psCarrier->bOpen) ? 0 : Greater(1, sPart.sWithin.y + sPart.pcWithin->GetHeight() - sPart.sCorner.y);
			sPart.pcWithin = NULL;
			masParts.Add(&sPart);
		}
	}
	sOutside.uiParts = (uint16)(masParts.NumElements() - sOutside.uiFirst);
	AddMover(pArea, &sOutside);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in that length, and in those next to it in the same car, as they may be seen through its windows from there.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddCarriedIn(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SAreaMover* psOutside, int32 iTick)
{
	CCarried*		pcCarried;
	SCarried*		psCarried;
	SPersonShown	sPerson;
	SAreaMover		sPart;
	size			ui;

	pcCarried = pcPeople->GetPeopleShown()->GetCarried();
	for (ui = 0; ui < pcCarried->NumCarried(); ui++)
	{
		psCarried = pcCarried->Get(pcCarried->GetWho(ui));
		if ((psCarried->uiVehicle == uiVehicle) && (abs(psCarried->uiPart - iPart) <= 1) && (psCarried->uiPart / TRAIN_CAR == iPart / TRAIN_CAR) && pcPeople->GetPeopleShown()->GetShown(pcCarried->GetWho(ui), &sPerson))
		{
			MakePerson(pArea, &sPart, DrawPerson(&sPerson, iTick), sPerson.sPlace, 0);
			sPart.uiWho = pcCarried->GetWho(ui);
			AddCarried(psOutside, &sPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle that's driving in the area, but not on a road that's above what's shown.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	uint16			uiOwned;
	uint16			uiNumber;
	uint8			uiColour;
	size			ui;

	pcTraffic = pcSimulation->GetTraffic();
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (pcTraffic->IsAbout(psVehicle) && IsNear(pArea, psVehicle->sPlace) && IsBelowTop(pArea, psVehicle->sPlace))
		{
			uiOwned = (psVehicle->uiTrip != CITY_NONE) ? pcSimulation->GetBehaviour()->GetDrives()->FindDriven((uint16)ui) : (uint16)BEHAVIOUR_NONE;
			uiNumber = (uiOwned != BEHAVIOUR_NONE) ? GetOwnedNumber(pcSimulation->GetBehaviour(), uiOwned) : (uint16)ui;
			AddLamps(MakeVehicleMover(uiNumber, 0), psVehicle->sPlace, psVehicle->uiHeading, psVehicle->uiKind, true);
			if (!AddCarrier(pArea, pcSimulation->GetBehaviour(), uiNumber, 0, iTick))
			{
				uiColour = HasBeacons(psVehicle->uiKind) ? GetBeaconColour(psVehicle->uiColour, iTick + (int32)ui * 7) : psVehicle->uiColour;
				AddVehicle(pArea, mcVehicles.Get(psVehicle->uiKind, uiColour, psVehicle->uiHeading), psVehicle->sPlace, psVehicle->uiKind, psVehicle->uiHeading, uiOwned, MakeVehicleMover(uiNumber, 0), (psVehicle->uiTrip != CITY_NONE) ? (uint16)BEHAVIOUR_NONE : (uint16)ui);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that stand in their places in the area, which aren't in its picture as they may drive off.  What stands in the road is among the
// traffic, with its lights on.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindParked(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityBehaviour*	pcPeople;
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SInt32Vec3		sMiddle;
	uint8			uiHeading;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		sMiddle = pcVehicles->GetMiddle(psVehicle);
		if (pcVehicles->IsDriven(ui) || !IsNear(pArea, sMiddle) || !IsBelowTop(pArea, sMiddle) || pcSimulation->GetTraffic()->GetTrips()->IsStandingIn(psVehicle->uiPlace))
		{
			continue;
		}
		uiHeading = (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE);
		AddLamps(MakeVehicleMover(GetOwnedNumber(pcPeople, (uint16)ui), 0), sMiddle, uiHeading, psVehicle->uiKind, false);
		if (!AddCarrier(pArea, pcPeople, GetOwnedNumber(pcPeople, (uint16)ui), 0, iTick))
		{
			AddVehicle(pArea, mcVehicles.Get(psVehicle->uiKind, psVehicle->uiColour, uiHeading), sMiddle, psVehicle->uiKind, uiHeading, (uint16)ui, MakeVehicleMover(GetOwnedNumber(pcPeople, (uint16)ui), 0));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over those that stand in their places.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindOpenDoors(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles, CVehicleDoors* pcDoors)
{
	SOwnedVehicle*		psVehicle;
	SVehiclePicture*	psPicture;
	SInt32Vec3			sMiddle;
	size				ui;

	for (ui = 0; ui < pcDoors->NumOpen(); ui++)
	{
		psVehicle = pcVehicles->Get(pcDoors->GetOpen(ui)->uiVehicle);
		sMiddle = pcVehicles->GetMiddle(psVehicle);
		psPicture = mcVehicles.GetDoor(psVehicle->uiKind, psVehicle->uiColour, pcDoors->GetOpen(ui), pcVehicles->GetFacing(psVehicle));
		if ((psPicture != NULL) && !pcVehicles->IsDriven(pcDoors->GetOpen(ui)->uiVehicle) && IsNear(pArea, sMiddle) && IsBelowTop(pArea, sMiddle))
		{
			AddVehicle(pArea, psPicture, sMiddle, psVehicle->uiKind, (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE), pcDoors->GetOpen(ui)->uiVehicle, MOVER_NOBODY, BEHAVIOUR_NONE, 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every train's parts that are in the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindTrains(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityRailway*	pcRailway;
	SInt32Vec3	sPlace;
	uint16		uiVehicle;
	uint8		uiHeading;
	size		ui;
	int32		iPart;

	pcRailway = pcSimulation->GetRailway();
	for (ui = 0; ui < pcRailway->NumTrains(); ui++)
	{
		for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
		{
			uiVehicle = (uint16)(pcSimulation->GetTraffic()->NumVehicles() + ui);
			if (pcRailway->GetPart(ui, iPart, &sPlace, &uiHeading) && IsNear(pArea, sPlace) && IsBelowTop(pArea, sPlace) && !AddCarrier(pArea, pcSimulation->GetBehaviour(), uiVehicle, iPart, iTick))
			{
				AddVehicle(pArea, mcVehicles.Get(GetTrainKind(iPart), 0, uiHeading), sPlace, GetTrainKind(iPart), uiHeading, BEHAVIOUR_NONE, MakeVehicleMover(uiVehicle, iPart), uiVehicle);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The car of every glass lift in the area with a storey that's shown there, with whoever's in it.  One that nobody has called yet stands at the ground.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindGlassLifts(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CIndoorWays*	pcWays;
	SRoomCore*		psCore;
	SLiftCar*		psCar;
	SInt32Vec3		sCorner;
	size			ui;

	pcWays = pcSimulation->GetWays();
	for (ui = 0; ui < pcWays->GetDoors()->NumCores(); ui++)
	{
		psCore = pcWays->GetCore(ui);
		sCorner.Init(psCore->sLift.x * TRAFFIC_CELL, psCore->sLift.y * TRAFFIC_CELL, 0);
		if (!psCore->bGlass || !IsNear(pArea, sCorner))
		{
			continue;
		}
		psCar = pcSimulation->GetBehaviour()->GetWalkers()->GetLifts()->GetCars()->FindCar((uint16)ui);
		sCorner.z = (psCar != NULL) ? psCar->GetHeight() : 0;
		if (sCorner.z < GetLevelsAt(pArea, sCorner) * PATTERN_SIZE * WALK_UNITS)
		{
			AddGlassLift(pArea, psCore, (uint16)ui, psCar, sCorner.z);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of a glass lift's car, or of its frame, so high over the ground storey.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::MakeLiftPart(Ptr<CCityArea> pArea, SAreaMover* psDest, SRoomCore* psCore, ELiftPicture ePicture, int32 iHigh)
{
	SLiftPicture*	psPicture;
	SInt32Vec3		sPlace;
	SInt32Vec2		sCorner;

	psPicture = mcLifts.Get(psCore->eLiftSide, ePicture);
	sPlace.Init(psCore->sLift.x * TRAFFIC_CELL, psCore->sLift.y * TRAFFIC_CELL, mpcGrid->GetStoreyHeight(psCore->sLift.x, psCore->sLift.y, 0) * WALK_UNITS + iHigh);
	sCorner = GetMoverPlace(pArea, sPlace);
	psDest->Init(&psPicture->cColours, &psPicture->cDepths, SInt32Vec2(sCorner.x - LIFT_CORNER_X, sCorner.y - LIFT_CORNER_Y), sPlace);
	psDest->sBox.Init(SInt32Vec3(sPlace.x + TRAFFIC_CELL / 2, sPlace.y + TRAFFIC_CELL / 2, sPlace.z), TRAFFIC_CELL / 2, LIFT_STOREY_HIGH);
	psDest->bLong = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The car, whoever's in it from the farthest to the nearest, and what of it's in front of them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddGlassLift(Ptr<CCityArea> pArea, SRoomCore* psCore, uint16 uiCore, SLiftCar* psCar, int32 iHigh)
{
	SAreaMover	sFrame;
	SAreaMover	sPart;
	size		uiPlace;
	size		ui;

	MakeLiftPart(pArea, &sFrame, psCore, LP_Frame, iHigh);
	sFrame.uiMover = MakeMover(MVS_Lift, uiCore);
	sFrame.uiFirst = masParts.NumElements();
	MakeLiftPart(pArea, &sPart, psCore, ((psCar != NULL) && (psCar->uiState != LC_Shut)) ? LP_Open : LP_Shut, iHigh);
	masParts.Add(&sPart);
	for (ui = 0; ui < masRiders.NumElements(); ui++)
	{
		sPart = *masRiders.Get(ui);
		if (sPart.uiGlassLift != uiCore)
		{
			continue;
		}
		sPart.sBox = sFrame.sBox;
		sPart.bLong = true;
		for (uiPlace = masParts.NumElements(); (uiPlace > sFrame.uiFirst + 1) && (masParts.Get(uiPlace - 1)->iDepth > sPart.iDepth); uiPlace--)
		{
		}
		masParts.InsertAt(&sPart, uiPlace);
	}
	masParts.Add(&sFrame);
	sFrame.uiParts = (uint16)(masParts.NumElements() - sFrame.uiFirst);
	AddMover(pArea, &sFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at the COutsiderWork that's in the area, and the cradles whether there's anybody in them or not.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindOutsiders(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	COutsiderWork*	pcWork;
	SOutsiderWork*	psWork;
	size			ui;

	pcWork = pcSimulation->GetBehaviour()->GetOutsiders();
	for (ui = 0; ui < pcWork->NumWork(); ui++)
	{
		psWork = pcWork->Get(ui);
		if (!IsNear(pArea, psWork->sPlace))
		{
			continue;
		}
		if (psWork->uiKind == OJ_Cradle)
		{
			AddCradle(pArea, pcSimulation, ui);
		}
		else if (pcWork->IsAtWork(ui, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute()) && mcWork.IsSeenInto(psWork->uiKind, psWork->uiTurn) && IsBelowTop(pArea, psWork->sPlace))
		{
			AddInCab(pArea, pcSimulation->GetBehaviour(), ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at one, that's at sPlace now.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::MakeOutsider(Ptr<CCityArea> pArea, SAreaMover* psDest, CCityBehaviour* pcPeople, size uiWork, EPersonPose ePose, SInt32Vec3 sPlace)
{
	SOutsiderWork*	psWork;
	SPersonWear		sWear;
	SWorkPlace		sFeet;

	psWork = pcPeople->GetOutsiders()->Get(uiWork);
	sFeet = mcWork.GetPlace(psWork->uiKind, psWork->uiTurn);
	sPlace.Init(sPlace.x + sFeet.sFeet.x, sPlace.y + sFeet.sFeet.y, sPlace.z + sFeet.sFeet.z);
	MakeOutsiderWear(&sWear, pcPeople->GetSeed(), (uint16)(OUTSIDER_WORK_FIRST + uiWork));
	MakePerson(pArea, psDest, mcPeople.Draw(&sWear, ePose, sFeet.uiFacing, 0), sPlace, 0);
	psDest->uiDriver = (uint16)(OUTSIDER_WORK_FIRST + uiWork);
}


//////////////////////////////////////////////////////////////////////////
//
// Behind the windows that are painted on it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddInCab(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, size uiWork)
{
	SOutsiderWork*	psWork;
	SWorkPicture*	psPanes;
	SAreaMover		sMover;
	SInt32Vec2		sCorner;

	psWork = pcPeople->GetOutsiders()->Get(uiWork);
	psPanes = mcWork.Get(psWork->uiKind, psWork->uiTurn, JP_Panes);
	MakeOutsider(pArea, &sMover, pcPeople, uiWork, PO_SittingForward, psWork->sPlace);
	sCorner = GetMoverPlace(pArea, psWork->sPlace);
	sMover.pcWithin = &psPanes->cColours;
	sMover.sWithin.Init(sCorner.x + psPanes->sCorner.x, sCorner.y + psPanes->sCorner.y);
	sMover.pcGlass = &psPanes->cDepths;
	sMover.iGlass = psWork->sPlace.x + psWork->sPlace.y;
	AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a cradle whose corner's at sPlace now.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::MakeCradlePart(Ptr<CCityArea> pArea, SAreaMover* psDest, SOutsiderWork* psWork, EWorkPicture ePicture, SInt32Vec3 sPlace)
{
	SWorkPicture*	psPicture;
	SInt32Vec2		sCorner;

	psPicture = mcWork.Get(psWork->uiKind, psWork->uiTurn, ePicture);
	sCorner = GetMoverPlace(pArea, sPlace);
	psDest->Init(&psPicture->cColours, &psPicture->cDepths, SInt32Vec2(sCorner.x + psPicture->sCorner.x, sCorner.y + psPicture->sCorner.y), sPlace);
	psDest->sBox.Init(SInt32Vec3(sPlace.x + CRADLE_MIDDLE, sPlace.y + CRADLE_MIDDLE, sPlace.z), CRADLE_MIDDLE, MOVER_HIGH);
	psDest->bLong = true;
}


//////////////////////////////////////////////////////////////////////////
//
// What of a cradle is behind whoever's in it, its ropes from the top of the wall, them, and what's in front of them.  Not one whose top storey isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddCradle(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, size uiWork)
{
	COutsiderWork*	pcWork;
	SOutsiderWork*	psWork;
	SAreaMover		sFront;
	SAreaMover		sPart;
	SInt32Vec3		sPlace;
	SInt32Vec3		sFoot;
	SInt32Vec2		sAt;
	bool			bMoving;
	int32			iRope;

	pcWork = pcSimulation->GetBehaviour()->GetOutsiders();
	psWork = pcWork->Get(uiWork);
	sPlace = psWork->sPlace;
	if (!IsBelowTop(pArea, SInt32Vec3(sPlace.x, sPlace.y, sPlace.z + CRADLE_ROPE)))
	{
		return;
	}
	sPlace.z -= pcWork->GetDown(uiWork, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute(), pcSimulation->GetTicks() % TICKS_IN_MINUTE, &bMoving);
	MakeCradlePart(pArea, &sFront, psWork, JP_Front, sPlace);
	sFront.uiMover = MakeMover(MVS_Cradle, (uint32)uiWork);
	sFront.uiFirst = masParts.NumElements();
	MakeCradlePart(pArea, &sPart, psWork, JP_Back, sPlace);
	masParts.Add(&sPart);
	for (iRope = 0; iRope < CRADLE_ROPES; iRope++)
	{
		sFoot = mcWork.GetRopeFoot(psWork->uiTurn, iRope);
		sAt = GetMoverPlace(pArea, SInt32Vec3(psWork->sPlace.x + sFoot.x, psWork->sPlace.y + sFoot.y, psWork->sPlace.z + CRADLE_ROPE));
		sPart = sFront;
		sPart.pcPicture = mcWork.GetRope();
		sPart.pcDepths = NULL;
		sPart.iDepth = psWork->sPlace.x + sFoot.x + psWork->sPlace.y + sFoot.y;
		sPart.sCorner.Init(sAt.x - sPart.pcPicture->GetWidth() / 2, sAt.y);
		sPart.iRows = GetMoverPlace(pArea, SInt32Vec3(sPlace.x + sFoot.x, sPlace.y + sFoot.y, sPlace.z + sFoot.z)).y - sAt.y;
		sPart.uiParts = 0;
		sPart.bHangs = true;
		masParts.Add(&sPart);
	}
	if (pcWork->IsAtWork(uiWork, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute()))
	{
		MakeOutsider(pArea, &sPart, pcSimulation->GetBehaviour(), uiWork, bMoving ? PO_Standing : PO_StandingReaching, sPlace);
		sPart.sBox = sFront.sBox;
		sPart.bLong = true;
		masParts.Add(&sPart);
	}
	masParts.Add(&sFront);
	sFront.uiParts = (uint16)(masParts.NumElements() - sFront.uiFirst);
	AddMover(pArea, &sFront);
}


//////////////////////////////////////////////////////////////////////////
//
// The flames of some of the oil drums, and of whatever else has a fire in it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindFlames(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir, int64 iMilliseconds)
{
	const SPropFire*	psFires;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	SFloat32Vec2		sWind;
	uint32				uiOwn;
	int32				iFires;
	int32				i;
	size				ui;

	mcFlames.ClearSeen();
	mcCandles.Restart();
	for (ui = 0; mbFlames && (ui < pArea->NumShown()); ui++)
	{
		psShown = pArea->GetShown(ui);
		psProp = mpcStore->GetProp(psShown->uiPicture);
		if (psProp == NULL)
		{
			continue;
		}
		iFires = GetFires(psProp->uiProp, &psFires);
		uiOwn = GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		if (HasCandles(psProp->uiProp))
		{
			AddCandles(pArea, psShown, psProp, uiOwn, iTick, IsFlameIndoors(psProp->uiProp) ? SFloat32Vec2(0.0f, 0.0f) : GetWindAt(psShown, 0, pcAir, iMilliseconds));
			continue;
		}
		if ((iFires == 0) || !IsFlameLit(psProp->uiProp, uiOwn) || !pcSimulation->GetBehaviour()->GetRoomAir()->IsHeatOn(psShown->uiX, psShown->uiY, psProp->uiProp, psShown->uiLevel))
		{
			continue;
		}
		sWind = IsFlameIndoors(psProp->uiProp) ? SFloat32Vec2(0.0f, 0.0f) : GetWindAt(psShown, (int32)psFires->fZ, pcAir, iMilliseconds);
		for (i = 0; i < iFires; i++)
		{
			AddFlame(pArea, psShown, psProp, &psFires[i], (i == 0) ? uiOwn : MixNumber(uiOwn + (uint32)i), iTick, sWind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So many fine cells over the bottom of a prop, in pixels a second aside and up.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CAreaMovers::GetWindAt(SAreaPicture* psShown, int32 iHigh, CCityAir* pcAir, int64 iMilliseconds)
{
	SFloat32Vec2	sWind;
	SInt32Vec3		sFine;

	if (pcAir == NULL)
	{
		return SFloat32Vec2(0.0f, 0.0f);
	}
	sFine.Init(psShown->uiX * PATTERN_SIZE + PATTERN_SIZE / 2, psShown->uiY * PATTERN_SIZE + PATTERN_SIZE / 2, mpcGrid->GetGroundHeight(psShown->uiX, psShown->uiY) + psShown->uiLevel * PATTERN_SIZE + iHigh);
	sWind = pcAir->GetAir(sFine, iMilliseconds);
	return SFloat32Vec2((sWind.x - sWind.y) * CELL_HALF_WIDTH / CELL_METRES, -(sWind.x + sWind.y) * CELL_HALF_HEIGHT / CELL_METRES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddCandles(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
{
	SAreaMover		sMover;
	SCandleProp*	psCandles;
	SCandlePicture*	psPicture;
	SCandle*		psMiddle;

	psCandles = mcCandles.Find(psShown->uiPicture);
	if (psCandles->asCandles.IsEmpty())
	{
		return;
	}
	psPicture = mcCandles.Draw(psCandles, uiOwn, iTick, sWind.x);
	psMiddle = psCandles->asCandles.Get(psCandles->asCandles.NumElements() / 2);
	sMover.Init();
	sMover.pcPicture = &psPicture->cColours;
	sMover.pcDepths = &psPicture->cDepths;
	sMover.sCorner.Init(psShown->sPlace.x - CANDLE_ASIDE, psShown->sPlace.y - CANDLE_OVER);
	sMover.iDepth = psShown->iDepth + psCandles->iMiddle;
	AddOnProp(pArea, &sMover, SInt32Vec2(psShown->sPlace.x + psMiddle->sTop.x, psShown->sPlace.y + psMiddle->sTop.y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddFlame(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
{
	SAreaMover		sMover;
	SFlameSeen		sSeen;
	SFlameMouth		sMouth;
	SFloat32Vec3	sFine;
	SInt32Vec2		sPlace;
	SInt32Vec2		sFoot;

	if ((psFire->eKind == FL_Mouth) && (psProp->uiTurn != CS_North) && (psProp->uiTurn != CS_West))
	{
		return;		//It's on the other side.
	}
	sFine = GetFirePlace(psFire, mpcGrid->GetPropTable()->Get(psProp->uiProp), psProp->uiTurn);
	sPlace.x = (int32)floorf((sFine.x - sFine.y) * CELL_HALF_WIDTH / PATTERN_SIZE) - psProp->sCorner.x;
	sPlace.y = (int32)floorf((sFine.x + sFine.y) * CELL_HALF_HEIGHT / PATTERN_SIZE - sFine.z * FINE_HEIGHT) - psProp->sCorner.y;
	sMouth.pcProp = &psProp->cColours;
	sMouth.sFoot = sPlace;
	sMouth.iSlant = (psProp->uiTurn == CS_North) ? 1 : -1;
	sPlace.Init(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y);
	sMover.Init();
	if (psFire->eKind == FL_Weld)
	{
		sMover.pcPicture = &mcCandles.GetPicture(SInt32Vec2(WELD_WIDTH, WELD_HEIGHT))->cColours;
		DrawWeldSparks(sMover.pcPicture, uiOwn, iTick);
		sMover.sCorner.Init(sPlace.x - WELD_WIDTH / 2, sPlace.y - WELD_OVER);
		sMover.iDepth = psShown->iDepth + (int32)((sFine.x + sFine.y + WELD_NEARER) * DEPTH_UNITS);
		AddOnProp(pArea, &sMover, sPlace);
		return;
	}
	sSeen.uiOwn = uiOwn;
	sSeen.psFlame = mcFlames.Get(uiOwn, iTick, sWind, psFire->eKind, &sMouth);
	if (sSeen.psFlame == NULL)
	{
		return;
	}
	sFoot = GetFlameFoot(psFire->eKind);
	sMover.pcPicture = &sSeen.psFlame->cPicture;
	sMover.sCorner.Init(sPlace.x - sFoot.x, sPlace.y - sFoot.y);
	sMover.iDepth = psShown->iDepth + (int32)((sFine.x + sFine.y + GetFlameNearer(psFire->eKind)) * DEPTH_UNITS);
	AddOnProp(pArea, &sMover, sPlace);
	sSeen.sPicture = sMover.sCorner;
	sSeen.sCorner.Init(sPlace.x - sSeen.psFlame->cField.GetFoot(), sPlace.y - FLAME_FIELD_HEIGHT + 1);
	sSeen.iDepth = sMover.iDepth;
	mcFlames.AddSeen(&sSeen);
}


//////////////////////////////////////////////////////////////////////////
//
// The dishes and bars of radars, each at its own place in going round.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindTurning(Ptr<CCityArea> pArea, int32 iTick)
{
	const SPropShape*	psShape;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	SAreaMover			sMover;
	SInt32Vec3			sMiddle;
	SInt32Vec2			sPlace;
	size				ui;

	sMover.Init();
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psProp = mpcStore->GetProp(psShown->uiPicture);
		if (psProp == NULL)
		{
			continue;
		}
		sMover.pcPicture = mcTurning.Get(psProp->uiProp, psProp->uiTurn, iTick + (int32)(GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel) % 1000));
		if (sMover.pcPicture == NULL)
		{
			continue;
		}
		psShape = mpcGrid->GetPropTable()->Get(psProp->uiProp);
		sMiddle.Init(PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].x, PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].y, 0);
		sPlace = GetPlaceOn(psProp, sMiddle);
		sMover.sCorner.Init(psShown->sPlace.x + sPlace.x - TURNING_MIDDLE_X, psShown->sPlace.y + sPlace.y - TURNING_MIDDLE_Y);
		sMover.iDepth = psShown->iDepth + (psShape->asSizes[psProp->uiTurn].x + psShape->asSizes[psProp->uiTurn].y) * DEPTH_UNITS;
		AddOnProp(pArea, &sMover, SInt32Vec2(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's healing in the tank whose lowest corner is at a pixel of the area.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsTankFull(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sCorner, int32 iDepth, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SRoomSpot*			psSpot;
	SInt32Vec3			sTank;
	SInt32Vec2			sPlace;
	size				ui;

	psShape = mpcGrid->GetPropTable()->Get(PR_HealingTank);
	for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
	{
		if (!pcPeople->GetPeopleShown()->IsInTank(pcPeople->GetHurt()->Get(ui)->uiWho, &psSpot))
		{
			continue;
		}
		sTank = psSpot->sBody;
		sTank.x -= psShape->asSizes[uiTurn].x * WALK_UNITS / 2;
		sTank.y -= psShape->asSizes[uiTurn].y * WALK_UNITS / 2;
		sPlace = GetMoverPlace(pArea, sTank);
		if ((abs(sPlace.x - sCorner.x) <= 1) && (abs(sPlace.y - sCorner.y) <= 1) && (abs(sTank.x + sTank.y - iDepth) < DEPTH_UNITS))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Healing tanks that have somebody in them, and the walls of lights that more have been lit on since the city began.  Each is drawn over the
// one that's in the area's picture, which it's as big as.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindFilled(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople)
{
	const SPropShape*	psShape;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	SPropPicture*		psFull;
	SAreaMover			sMover;
	SInt32Vec3			sNone;
	SInt32Vec2			sCorner;
	SInt32Vec2			sPlace;
	SInt32Vec2			sSize;
	uint16				uiFull;
	size				ui;

	sNone.Init(0, 0, 0);
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psProp = mpcStore->GetProp(psShown->uiPicture);
		if ((psProp == NULL) || ((psProp->uiProp != PR_HealingTank) && (psProp->uiProp != PR_WallOfLights)))
		{
			continue;
		}
		sPlace = GetPlaceOn(psProp, sNone);
		sCorner.Init(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y);
		if (psProp->uiProp == PR_HealingTank)
		{
			uiFull = (uint16)(IsTankFull(pArea, pcPeople, sCorner, psShown->iDepth, psProp->uiTurn) ? PR_FullHealingTank : PR_Max);
		}
		else
		{
			uiFull = (uint16)((pcPeople->GetEstate()->NumDead() >= LIGHTS_ALL) ? PR_WallAllLit : ((pcPeople->GetEstate()->NumDead() >= LIGHTS_HALF) ? PR_WallHalfLit : PR_Max));
		}
		if (uiFull == PR_Max)
		{
			continue;
		}
		psShape = mpcGrid->GetPropTable()->Get(psProp->uiProp);
		sSize.Init(psShape->asSizes[psProp->uiTurn].x, psShape->asSizes[psProp->uiTurn].y);
		psFull = mpcStore->GetPropPictures()->Get(mpcStore->GetPropPictures()->Find(uiFull, psProp->uiTurn));
		sPlace = GetPlaceOn(psFull, sNone);
		sMover.Init();
		sMover.pcPicture = &psFull->cColours;
		sMover.sCorner.Init(sCorner.x - sPlace.x, sCorner.y - sPlace.y);
		sMover.iDepth = psShown->iDepth + (sSize.x + sSize.y - 1) * DEPTH_UNITS;
		sMover.sBox.Init(GetPlaceAt(pArea, sCorner, psShown->iDepth), 0, sSize.y, sSize.x, psShape->iHeight);	//As if it faced north.
		sMover.sBox.sPlace.x += sSize.x * WALK_UNITS / 2;
		sMover.sBox.sPlace.y += sSize.y * WALK_UNITS / 2;
		sMover.bLong = true;		//It's far wider than somebody who stands before it.
		AddMover(pArea, &sMover);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the city a pixel of the area is, by how near it is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CAreaMovers::GetPlaceAt(Ptr<CCityArea> pArea, SInt32Vec2 sFoot, int32 iDepth)
{
	SInt32Vec2	sNorth;
	SInt32Vec3	sPlace;
	int32		iAcross;

	sNorth = pArea->GetPlace(0, 0, 0);
	iAcross = (sFoot.x - sNorth.x) * PATTERN_SIZE * WALK_UNITS / CELL_HALF_WIDTH;
	sPlace.x = (iDepth + iAcross) / 2;
	sPlace.y = (iDepth - iAcross) / 2;
	sPlace.z = (iDepth * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - (sFoot.y - sNorth.y)) * WALK_UNITS / FINE_HEIGHT;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a prop, whose foot is at a pixel of the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot)
{
	psMover->sBox.Init(GetPlaceAt(pArea, sFoot, psMover->iDepth), MOVER_HALF, MOVER_HIGH);
	psMover->bLong = false;
	AddMover(pArea, psMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of one's picture is over the other's and the other is in
// front.  For two that aren't long it's by how near their middles are.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsBehind(SAreaMover* psMover, SAreaMover* psOther)
{
	if ((psMover->sCorner.x >= psOther->sCorner.x + psOther->pcPicture->GetWidth()) || (psOther->sCorner.x >= psMover->sCorner.x + psMover->pcPicture->GetWidth()) ||
		(psMover->sCorner.y >= psOther->sCorner.y + psOther->pcPicture->GetHeight()) || (psOther->sCorner.y >= psMover->sCorner.y + psMover->pcPicture->GetHeight()))
	{
		return false;
	}
	if (!psMover->bLong && !psOther->bLong)
	{
		return psMover->iDepth < psOther->iDepth;
	}
	return CompareMoverBoxes(&psMover->sBox, &psOther->sBox) < 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One of them is drawn next, after all that are behind it and
// haven't been.  If several are each behind the next all the way round,
// there's no right order, and whichever was come to first is on top.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::PutInOrder(size uiMoved, float32 fPart)
{
	SAreaMover*	psMover;
	SInt32Vec3	sBy;
	SInt32Vec2	sShift;
	size		ui;

	*mauiPut.Get(uiMoved) = 1;
	for (ui = 0; ui < masMoved.NumElements(); ui++)
	{
		if ((*mauiPut.Get(ui) == 0) && IsBehind(masMoved.Get(ui), masMoved.Get(uiMoved)))
		{
			PutInOrder(ui, fPart);
		}
	}
	psMover = masMoved.Get(uiMoved);
	if (psMover->uiParts == 0)
	{
		masSeen.Add(psMover);
		return;
	}
	sBy = GetPartBack(psMover->sBack, fPart);
	sShift = GetScreenShift(psMover->sPlace, sBy);
	sShift.Init(sShift.x + msMoved.x, sShift.y + msMoved.y);
	for (ui = 0; ui < psMover->uiParts; ui++)
	{
		masSeen.Add(masParts.Get(psMover->uiFirst + ui));
		Shift(masSeen.Get(masSeen.NumElements() - 1), sBy, sShift);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's sBy from where it was found, which is so many pixels on the area.  Whatever it's in goes with it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Shift(SAreaMover* psMover, SInt32Vec3 sBy, SInt32Vec2 sShift)
{
	if (psMover->bHangs)
	{
		psMover->sCorner.Init(psMover->sCorner.x + msMoved.x, psMover->sCorner.y + msMoved.y);
		psMover->iRows += sShift.y - msMoved.y;
		return;
	}
	psMover->sCorner.Init(psMover->sCorner.x + sShift.x, psMover->sCorner.y + sShift.y);
	psMover->sWithin.Init(psMover->sWithin.x + sShift.x, psMover->sWithin.y + sShift.y);
	psMover->iDepth += sBy.x + sBy.y;
	psMover->iSeats += sBy.x + sBy.y;
	psMover->iGlass += sBy.x + sBy.y;
	psMover->sBox.sPlace.Init(psMover->sBox.sPlace.x + sBy.x, psMover->sBox.sPlace.y + sBy.y, psMover->sBox.sPlace.z + sBy.z);
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle that's near the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddLamps(uint32 uiMover, SInt32Vec3 sPlace, uint8 uiHeading, uint8 uiKind, bool bLit)
{
	SMoverLamps	sLamps;

	sLamps.sPlace = sPlace;
	sLamps.sBack = mcPlaces.GetBack(uiMover, sPlace);
	sLamps.uiHeading = uiHeading;
	sLamps.uiKind = uiKind;
	sLamps.bLit = bLit;
	masLamps.Add(&sLamps);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::LightRoads(Ptr<CCityArea> pArea, float32 fPart)
{
	CHeadlights*	pcHeadlights;
	SMoverLamps*	psLamps;
	SInt32Vec3		sBy;
	size			ui;

	pcHeadlights = pArea->GetGlow()->GetHeadlights();
	pcHeadlights->Clear();
	for (ui = 0; ui < masLamps.NumElements(); ui++)
	{
		psLamps = masLamps.Get(ui);
		sBy = GetPartBack(psLamps->sBack, fPart);
		pcHeadlights->Add(SInt32Vec3(psLamps->sPlace.x + sBy.x, psLamps->sPlace.y + sBy.y, psLamps->sPlace.z + sBy.z), psLamps->uiHeading, psLamps->uiKind, psLamps->bLit);
	}
	pcHeadlights->Find(mpcGrid, pArea->GetPlace(0, 0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// How many times one was drawn before another that's behind it, the last
// time they were.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::NumWrong(void)
{
	size	uiWrong;
	size	uiFirst;
	size	ui;

	uiWrong = 0;
	for (uiFirst = 0; uiFirst < masSeen.NumElements(); uiFirst++)
	{
		for (ui = uiFirst + 1; ui < masSeen.NumElements(); ui++)
		{
			uiWrong += IsBehind(masSeen.Get(ui), masSeen.Get(uiFirst)) ? 1 : 0;
		}
	}
	return uiWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its picture has anything at one of its pixels.  Whoever's riding is only seen through the holes in what they're in, and not
// where a seat or a pole is nearer than they are.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsDrawnAt(SAreaMover* psMover, int32 x, int32 y)
{
	SInt32Vec2	sWithin;

	if (psMover->pcPicture->Get(x, y) == COLOUR_CLEAR)
	{
		return false;
	}
	if (psMover->pcWithin == NULL)
	{
		return true;
	}
	sWithin.Init(psMover->sCorner.x + x - psMover->sWithin.x, psMover->sCorner.y + y - psMover->sWithin.y);
	if (psMover->bAround && (psMover->pcWithin->Get(sWithin.x, sWithin.y) == COLOUR_CLEAR))
	{
		return true;
	}
	return (psMover->pcWithin->Get(sWithin.x, sWithin.y) != COLOUR_CLEAR) &&
		((psMover->pcSeats == NULL) || (psMover->iDepth + psMover->pcDepths->Get(x, y) >= psMover->iSeats + psMover->pcSeats->Get(sWithin.x, sWithin.y)));
}


//////////////////////////////////////////////////////////////////////////
//
// How near one of its pixels is.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetDepthAt(SAreaMover* psMover, int32 x, int32 y)
{
	if (psMover->pcGlass != NULL)
	{
		return psMover->iGlass + psMover->pcGlass->Get(psMover->sCorner.x + x - psMover->sWithin.x, psMover->sCorner.y + y - psMover->sWithin.y) - MOVER_DEPTH_MIDDLE + MOVER_DEPTH;
	}
	return psMover->iDepth + ((psMover->pcDepths != NULL) ? psMover->pcDepths->Get(x, y) - MOVER_DEPTH_MIDDLE + MOVER_DEPTH : FLAT_DEPTH);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's drawn at a pixel of the area, with nothing of the city in front of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsSeenAt(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sPoint)
{
	int32	x;
	int32	y;

	x = sPoint.x - psMover->sCorner.x;
	y = sPoint.y - psMover->sCorner.y;
	return (sPoint.x >= 0) && (sPoint.y >= 0) && (sPoint.x < pArea->GetWidth()) && (sPoint.y < pArea->GetHeight()) &&
		IsDrawnAt(psMover, x, y) && (pArea->GetDepths()->GetStill(sPoint.x, sPoint.y) <= GetDepthAt(psMover, x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// Whom to outline from the next time they're drawn, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::SetMarked(uint16 uiWho)
{
	muiMarked = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::SetFollowed(uint16 uiWho)
{
	muiFollowed = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// The outsider who's outlined, as whoever's marked is: which vehicle they drive, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::SetMarkedDriver(uint16 uiVehicle)
{
	muiMarkedDriver = uiVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of a vehicle that was drawn after one is over it at a pixel of the area.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsCovered(Ptr<CCityArea> pArea, size uiSeen, SInt32Vec2 sPoint)
{
	SAreaMover*	psMover;
	size		ui;

	for (ui = uiSeen + 1; ui < masSeen.NumElements(); ui++)
	{
		psMover = masSeen.Get(ui);
		if (psMover->bLong && (psMover->uiWho == BEHAVIOUR_NONE) && (psMover->uiDriver == BEHAVIOUR_NONE) && IsSeenAt(pArea, psMover, sPoint))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of masSeen is the nearest person, or outsider, who was drawn at a pixel of the area or a few pixels from it.  As many as there
// are if nobody was.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::FindSomebodyAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	SAreaMover*	psMover;
	SInt32Vec2	sNear;
	size		ui;
	int32		iFar;

	for (iFar = 0; iFar <= MARKED_NEAR; iFar++)
	{
		for (ui = masSeen.NumElements(); ui > 0; ui--)
		{
			psMover = masSeen.Get(ui - 1);
			if (((psMover->uiWho == BEHAVIOUR_NONE) && (psMover->uiDriver == BEHAVIOUR_NONE)) || psMover->bMark)
			{
				continue;
			}
			for (sNear.y = sPoint.y - iFar; sNear.y <= sPoint.y + iFar; sNear.y++)
			{
				for (sNear.x = sPoint.x - iFar; sNear.x <= sPoint.x + iFar; sNear.x++)
				{
					if (IsSeenAt(pArea, psMover, sNear) && !IsCovered(pArea, ui - 1, sNear))
					{
						return ui - 1;
					}
				}
			}
		}
	}
	return masSeen.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Who was drawn at a pixel of the area the last time, or a few pixels from it: the nearest of them.  Whoever drives is at any of their vehicle that
// nobody's nearer at, as few of them can be seen in it.  BEHAVIOUR_NONE if nobody was, or it's an outsider.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	uiSeen;

	uiSeen = FindSomebodyAt(pArea, sPoint);
	if (uiSeen < masSeen.NumElements())
	{
		return masSeen.Get(uiSeen)->uiWho;
	}
	uiSeen = FindDrivenAt(pArea, sPoint);
	return (uiSeen < masSeen.NumElements()) ? masSeen.Get(uiSeen)->uiAtWheel : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for an outsider: which vehicle they drive.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindDriverAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	uiSeen;

	uiSeen = FindSomebodyAt(pArea, sPoint);
	if (uiSeen < masSeen.NumElements())
	{
		return masSeen.Get(uiSeen)->uiDriver;
	}
	uiSeen = FindDrivenAt(pArea, sPoint);
	return (uiSeen < masSeen.NumElements()) ? masSeen.Get(uiSeen)->uiDriven : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of masSeen is a vehicle with somebody at its wheel that's seen at a pixel, or as many as there are.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::FindDrivenAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		if (((masSeen.Get(ui)->uiDriven != BEHAVIOUR_NONE) || (masSeen.Get(ui)->uiAtWheel != BEHAVIOUR_NONE)) && IsSeenAt(pArea, masSeen.Get(ui), sPoint) && !IsCovered(pArea, ui, sPoint))
		{
			return ui;
		}
	}
	return masSeen.NumElements();
}

//////////////////////////////////////////////////////////////////////////
//
// Whose vehicle was drawn at a pixel of the area the last time: the nearest, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindVehicleAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	ui;

	for (ui = masSeen.NumElements(); ui > 0; ui--)
	{
		if ((masSeen.Get(ui - 1)->uiVehicle != BEHAVIOUR_NONE) && IsSeenAt(pArea, masSeen.Get(ui - 1), sPoint))
		{
			return masSeen.Get(ui - 1)->uiVehicle;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone as they are in the area, by themselves on sBackground and lit from above, or only it for nobody, on an image of
// MakePreviewImage's.  Where they can't be seen there they stand, and are seen from the front.
//
// It's drawn after the area is, as that begins the pictures of people again.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawPreview(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho, ARGB32 sBackground)
{
	SPersonPicture*	psPicture;
	SPersonShown	sPerson;
	bool			bShown;

	if (uiWho == BEHAVIOUR_NONE)
	{
		mcPreview.Draw(pImage, pArea, NULL, NULL, 0, false, sBackground);
		return;
	}
	bShown = pcSimulation->GetBehaviour()->GetPeopleShown()->GetShown(uiWho, &sPerson);
	if (!bShown)
	{
		sPerson.sPlace.Init(0, 0, 0);
		sPerson.iStorey = 0;
		sPerson.uiFacing = CS_East;
		sPerson.uiOn = PR_Max;
		sPerson.ePose = IsWeapon(sPerson.eCarried) ? GetArmedPose(sPerson.eCarried, PO_Standing) : ((sPerson.eCarried != TH_None) ? PO_StandingForward : PO_Standing);
	}
	psPicture = DrawPerson(&sPerson, pcSimulation->GetTicks());
	mcPreview.Draw(pImage, pArea, &sPerson, psPicture, MOVER_DEPTH + GetPersonNearer(&sPerson), bShown && IsPersonSeen(pArea, &sPerson), sBackground);
}


//////////////////////////////////////////////////////////////////////////
//
// What someone's outlined in, or COLOUR_CLEAR.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAreaMovers::GetMark(SAreaMover* psMover)
{
	if (((psMover->uiWho != BEHAVIOUR_NONE) && (psMover->uiWho == muiMarked)) || ((psMover->uiDriver != BEHAVIOUR_NONE) && (psMover->uiDriver == muiMarkedDriver)))
	{
		return MARKED_COLOUR;
	}
	return ((psMover->uiWho != BEHAVIOUR_NONE) && (psMover->uiWho == muiFollowed)) ? FOLLOWED_COLOUR : COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// What of it's in those rows and isn't behind something, lit where it is.  The outline of whoever's marked or followed is
// seen through everything.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawMover(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		x;
	int32		y;

	sFrom.Init(Greater(0, -psMover->sCorner.x), Greater(0, psRows->iTop - psMover->sCorner.y));
	sTo.Init(Lesser(psMover->pcPicture->GetWidth(), psRows->iWidth - psMover->sCorner.x), Lesser(psMover->pcPicture->GetHeight(), psRows->iEnd - psMover->sCorner.y));
	if (psMover->iRows > 0)
	{
		sTo.y = Lesser(sTo.y, psMover->iRows);
	}
	if ((psMover->pcWithin != NULL) && !psMover->bAround)
	{
		sFrom.x = Greater(sFrom.x, psMover->sWithin.x - psMover->sCorner.x);
		sFrom.y = Greater(sFrom.y, psMover->sWithin.y - psMover->sCorner.y);
		sTo.x = Lesser(sTo.x, psMover->sWithin.x + psMover->pcWithin->GetWidth() - psMover->sCorner.x);
		sTo.y = Lesser(sTo.y, psMover->sWithin.y + psMover->pcWithin->GetHeight() - psMover->sCorner.y);
	}
	for (y = sFrom.y; y < sTo.y; y++)
	{
		for (x = sFrom.x; x < sTo.x; x += GLOW_PIXELS)
		{
			DrawPixels(psRows, pcGlow, psMover, x, y, Lesser(GLOW_PIXELS, sTo.x - x));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So many of a row of its picture's.  How near they are is kept apart, as whatever's drawn after it is in front of it whichever's depth is more.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover, int32 x, int32 y, int32 iPixels)
{
	ARGB32		asColours[GLOW_PIXELS];
	int32		aiDepths[GLOW_PIXELS];		//Of those that are lit, and -1.
	uint32*		puiColour;
	int32*		piDepth;
	int32*		piMoved;
	ARGB32		sMark;
	bool		bMark;
	bool		bLit;
	int32		iDepth;
	int32		i;

	sMark = GetMark(psMover);
	puiColour = psRows->puiColours + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	piDepth = psRows->piDepths + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	piMoved = psRows->piMoved + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	bLit = false;
	for (i = 0; i < iPixels; i++)
	{
		asColours[i] = psMover->pcPicture->Get(x + i, y);
		aiDepths[i] = -1;
		if (asColours[i] == COLOUR_CLEAR)
		{
			continue;
		}
		bMark = (sMark != COLOUR_CLEAR) && (asColours[i] == PERSON_OUTLINE_COLOUR);
		iDepth = GetDepthAt(psMover, x + i, y);
		if ((!bMark && (psMover->bMark || (piDepth[i] > iDepth))) || !IsDrawnAt(psMover, x + i, y))
		{
			asColours[i] = COLOUR_CLEAR;
		}
		else if (bMark)
		{
			asColours[i] = sMark;
			piMoved[i] = Greater(iDepth, Greater(piDepth[i], piMoved[i]));
		}
		else if (Get8BitAlphaColour(asColours[i]) == 255)
		{
			aiDepths[i] = iDepth;
			piMoved[i] = iDepth;
			bLit = true;
		}
	}
	if (bLit)
	{
		pcGlow->LightPixels(asColours, aiDepths, psMover->sCorner.x + x, psMover->sCorner.y + y, iPixels);
	}
	for (i = 0; i < iPixels; i++)
	{
		if (asColours[i] != COLOUR_CLEAR)
		{
			puiColour[i] = MixColour(GetOrderedColour(asColours[i], psRows->bBlueFirst), puiColour[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of them that were found, on those rows, and then how near they are is what those pixels' depths are.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		DrawMover(psRows, pcGlow, masSeen.Get(ui));
	}
	psRows->Settle();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever and whatever is in the area now, to be drawn with it from the next time.  iTick is what flames, dishes and beacons go by.
// pcAir is as it is at iMilliseconds of the same clock, and blows the flames' smoke.  It may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir, int64 iMilliseconds)
{
	mcPlaces.Begin(pcSimulation->GetTicks());
	msNorth = pArea->GetPlace(0, 0, 0);
	msFound.Init(pArea->GetWidth(), pArea->GetHeight());
	miLevels = pArea->GetLevels();
	masFound.ReInit();
	masLamps.ReInit();
	masParts.ReInit();
	masRiders.ReInit();
	FindPeople(pArea, pcSimulation, iTick);
	FindVehicles(pArea, pcSimulation, iTick);
	FindParked(pArea, pcSimulation, iTick);
	FindOpenDoors(pArea, pcSimulation->GetBehaviour()->GetVehicles(), pcSimulation->GetBehaviour()->GetDrives()->GetDoors());
	FindTrains(pArea, pcSimulation, iTick);
	FindGlassLifts(pArea, pcSimulation);
	FindOutsiders(pArea, pcSimulation);
	FindFlames(pArea, pcSimulation, iTick, pcAir, iMilliseconds);
	FindTurning(pArea, iTick);
	FindFilled(pArea, pcSimulation->GetBehaviour());
	Blend(pArea, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsFoundFor(Ptr<CCityArea> pArea)
{
	SInt32Vec2	sNorth;

	sNorth = pArea->GetPlace(0, 0, 0);
	return (miLevels == pArea->GetLevels()) && (msFound.x == pArea->GetWidth()) && (msFound.y == pArea->GetHeight()) &&
		(abs(sNorth.x - msNorth.x) <= MOVER_PAST) && (abs(sNorth.y - msNorth.y) <= MOVER_PAST);
}


//////////////////////////////////////////////////////////////////////////
//
// What moves is where it was a tick ago at 0, and where it is at 1.  Its picture is of the last tick all the way, and so is whatever stands still.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Blend(Ptr<CCityArea> pArea, float32 fPart)
{
	SAreaMover	sMover;
	SInt32Vec3	sBy;
	SInt32Vec2	sNorth;
	SInt32Vec2	sShift;
	size		ui;

	sNorth = pArea->GetPlace(0, 0, 0);
	msMoved.Init(sNorth.x - msNorth.x, sNorth.y - msNorth.y);
	masMoved.ReInit();
	masSeen.ReInit();
	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		sMover = *masFound.Get(ui);
		sBy = GetPartBack(sMover.sBack, fPart);
		sShift = GetScreenShift(sMover.sPlace, sBy);
		sShift.Init(sShift.x + msMoved.x, sShift.y + msMoved.y);
		if (IsOn(pArea, &sMover, sShift, 0))
		{
			Shift(&sMover, sBy, sShift);
			masMoved.Add(&sMover);
		}
	}
	LightRoads(pArea, fPart);
	mauiPut.ReInit();
	mauiPut.AddNum(masMoved.NumElements());
	mauiPut.Zero();
	for (ui = 0; ui < masMoved.NumElements(); ui++)
	{
		if (*mauiPut.Get(ui) == 0)
		{
			PutInOrder(ui, fPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's riding goes with what they're in.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::GetBlended(uint16 uiWho, float32 fPart, SInt32Vec3* psDest)
{
	SAreaMover*	psMover;
	SInt32Vec3	sPlace;
	SInt32Vec3	sBy;
	bool		bThem;
	size		ui;
	size		uiPart;

	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		psMover = masFound.Get(ui);
		bThem = (psMover->uiWho == uiWho);
		sPlace = psMover->sPlace;
		for (uiPart = 0; !bThem && (uiPart < psMover->uiParts); uiPart++)
		{
			bThem = (masParts.Get(psMover->uiFirst + uiPart)->uiWho == uiWho);
			sPlace = masParts.Get(psMover->uiFirst + uiPart)->sPlace;
		}
		if (bThem)
		{
			sBy = GetPartBack(psMover->sBack, fPart);
			psDest->Init(sPlace.x + sBy.x, sPlace.y + sBy.y, sPlace.z + sBy.z);
			return true;
		}
	}
	return false;
}
