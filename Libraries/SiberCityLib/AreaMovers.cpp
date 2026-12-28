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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageChannel.h"
#include "AreaChanges.h"
#include "AreaMovers.h"
#include "PersonClothes.h"


#define MOVER_DEPTH		(2 * DEPTH_UNITS)	//How much nearer than each pixel of someone or of a vehicle something is before it's in front of it.
#define FLAT_DEPTH		(2 * DEPTH_UNITS)	//The same for what's all as near as the place that it's drawn at: a plume, a dish.
#define MARKED_COLOUR	GetColour(0xf0d890)	//Pale yellow, as the street's lamps are.
#define FOLLOWED_COLOUR	GetColour(0x60d8e8)	//Cyan.
#define PLUMES_ONE_IN	3					//How many of the vents on roofs, and of the oil drums, have steam or a flame.
#define MARKED_NEAR		3					//How many pixels from someone still points at them.
#define PREVIEW_LIGHT			40			//How much of the light under someone in a preview is white where they stand, of 255.
#define PREVIEW_LIGHT_RADIUS	30			//Pixels along the ground.
#define MOVER_HALF		WALK_UNITS			//Half as wide as the room that someone takes, or a plume, or a dish,
#define MOVER_HIGH		(PATTERN_SIZE * WALK_UNITS)	//and how high.
#define COT_DEPTH		(4 * DEPTH_UNITS)	//For a baby to be seen through the rails of its cot, which are as if they were solid.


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
	pcWithin = NULL;
	sWithin.Init(0, 0);
	bMark = false;
	uiParts = 0;
	uiFirst = 0;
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
	mcPlumes.Init();
	mcTurning.Init(szDirectory);
	mpcStore = pcStore;
	mpcGrid = pcGrid;
	mbPlumes = true;
	masFound.Init();
	masSeen.Init();
	masParts.Init();
	mauiPut.Init();
	masCovered.Init();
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
	masCovered.Kill();
	mauiPut.Kill();
	masParts.Kill();
	masSeen.Kill();
	masFound.Kill();
	mcTurning.Kill();
	mcPlumes.Kill();
	mcVehicles.Kill();
	mcPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many people, vehicles and plumes were in the area when they were last drawn,
// those behind something too.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::NumSeen(void) const { return masSeen.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether steam and flames are drawn: they are unless this says not.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::SetPlumes(bool bPlumes)
{
	mbPlumes = bPlumes;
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

	//More than it can be is added before dividing, so that it's always rounded the same way.
	sNorth = pArea->GetPlace(0, 0, 0);
	sFeet.x = sNorth.x + ((sPlace.x - sPlace.y) + 0x1000000) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) - 0x1000000 / (PATTERN_SIZE * WALK_UNITS) * CELL_HALF_WIDTH;
	sFeet.y = sNorth.y + (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS;
	return sFeet;
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets who was drawn, as the area has been drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Forget(void)
{
	masCovered.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Puts back what was there, the last pixel first as two of them may have
// covered the same one.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Erase(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	SCoveredPixel*	psPixel;
	size			ui;

	if (!masCovered.IsEmpty())
	{
		pcColour = CreateColourAccessor(pImage);
		for (ui = masCovered.NumElements(); ui > 0; ui--)
		{
			psPixel = masCovered.Get(ui - 1);
			pcColour->Set(psPixel->uiX, psPixel->uiY, &psPixel->sColour);
		}
		pcColour->Kill();
		masCovered.ReInit();
	}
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
	return (sFeet.x > PERSON_FEET_X - PERSON_PICTURE_WIDTH) && (sFeet.x < pArea->GetWidth() + PERSON_FEET_X) &&
		(sFeet.y > PERSON_FEET_Y - PERSON_PICTURE_HEIGHT) && (sFeet.y < pArea->GetHeight() + PERSON_FEET_Y);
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
// Keeps it, by how near its middle is, if any of it is on the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho)
{
	size	uiPlace;

	psMover->uiWho = uiWho;
	if ((psMover->sCorner.x + psMover->pcPicture->GetWidth() > 0) && (psMover->sCorner.x < pArea->GetWidth()) &&
		(psMover->sCorner.y + psMover->pcPicture->GetHeight() > 0) && (psMover->sCorner.y < pArea->GetHeight()))
	{
		for (uiPlace = masFound.NumElements(); (uiPlace > 0) && (masFound.Get(uiPlace - 1)->iDepth > psMover->iDepth); uiPlace--)
		{
		}
		masFound.InsertAt(psMover, uiPlace);
	}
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
	psDest->Init();
	psDest->pcPicture = &psPicture->cColours;
	psDest->pcDepths = &psPicture->cDepths;
	psDest->sCorner.Init(sFeet.x - PERSON_FEET_X, sFeet.y - PERSON_FEET_Y);
	psDest->iDepth = sPlace.x + sPlace.y + iNearer;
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
	AddMover(pArea, &sMover, uiWho);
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
	psDest->Init();
	psDest->pcPicture = &psPicture->cColours;
	psDest->pcDepths = &psPicture->cDepths;
	psDest->sCorner.Init(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y);
	psDest->iDepth = sPlace.x + sPlace.y;
	psDest->sBox.Init(sPlace, uiHeading, psKind->iLong, psKind->iWide, psKind->iHigh);
	psDest->bLong = true;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's over another at the same place is that much higher.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle, uint16 uiDriven, int32 iOver)
{
	SAreaMover	sMover;

	MakeVehicle(pArea, &sMover, psPicture, sPlace, uiKind, uiHeading);
	sMover.sBox.sPlace.z += iOver;
	sMover.uiVehicle = uiVehicle;
	sMover.uiDriven = uiDriven;
	AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CAreaMovers::DrawPerson(SPersonShown* psShown, int32 iTick)
{
	SPersonPicture*	psPicture;

	psPicture = psShown->bBaby ? mcPeople.DrawThing(TH_BabyLying, psShown->uiFacing) : mcPeople.Draw(psShown->psWear, psShown->ePose, psShown->uiFacing, psShown->uiWalked / GetFrameUnits(psShown->ePose), psShown->eCarried);
	mcPeople.DrawTouches(psPicture, psShown, (uint32)iTick);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who can be seen in the area: out of doors, and in the rooms of the storeys it shows.  And what lies
// about there.  Whoever's riding is found with what they ride in.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SItemShown*		psItem;
	uint16			uiWho;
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
		if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson) && !sPerson.bInside && (sPerson.uiAboard == CITY_NONE) && (sPerson.iStorey * LEVELS_IN_STOREY < GetLevelsAt(pArea, sPerson.sPlace)) && (!sPerson.bRaised || IsBelowTop(pArea, sPerson.sPlace)) && IsPersonOn(pArea, sPerson.sPlace))
		{
			AddPerson(pArea, DrawPerson(&sPerson, pcSimulation->GetTicks()), sPerson.sPlace, sPerson.bBaby ? COT_DEPTH : 0, uiWho);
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
	size	uiPlace;

	psCarried->sBox = psCarrier->sBox;	//What's in front of it or behind it is of them too.
	psCarried->bLong = true;
	psCarried->pcWithin = masParts.Get(psCarrier->uiFirst)->pcPicture;
	psCarried->sWithin = masParts.Get(psCarrier->uiFirst)->sCorner;
	for (uiPlace = masParts.NumElements(); (uiPlace > psCarrier->uiFirst + 1) && (masParts.Get(uiPlace - 1)->iDepth > psCarried->iDepth); uiPlace--)
	{
	}
	masParts.InsertAt(psCarried, uiPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Something people ride in, with everyone who's in it.  It's found as one thing, its outside, and all of it's drawn when that's come to.
// False if there's no picture of its inside, or nobody rides in that kind.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::AddCarrier(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iTick)
{
	const SCarrier*		psCarrier;
	SCityVehicle*		psVehicle;
	CCarried*			pcCarried;
	SPersonShown		sPerson;
	SPersonWear			sWear;
	SAreaMover			sOutside;
	SAreaMover			sPart;
	size				uiOutside;
	size				ui;

	psVehicle = pcPeople->GetParts()->pcTraffic->GetVehicle(uiVehicle);
	psCarrier = GetCarrier(psVehicle->uiKind);
	if ((psCarrier == NULL) || (mcVehicles.GetInside(psVehicle->uiKind, psVehicle->uiHeading) == NULL))
	{
		return false;
	}
	MakeVehicle(pArea, &sOutside, mcVehicles.Get(psVehicle->uiKind, psVehicle->uiColour, psVehicle->uiHeading), psVehicle->sPlace, psVehicle->uiKind, psVehicle->uiHeading);
	sOutside.uiDriven = uiVehicle;
	sOutside.uiFirst = masParts.NumElements();
	MakeVehicle(pArea, &sPart, mcVehicles.GetInside(psVehicle->uiKind, psVehicle->uiHeading), psVehicle->sPlace, psVehicle->uiKind, psVehicle->uiHeading);
	masParts.Add(&sPart);
	for (ui = 0; ui < psCarrier->uiPlaces; ui++)
	{
		if (psCarrier->asPlaces[ui].bDriver)
		{
			MakeOutsiderWear(&sWear, pcPeople->GetSeed(), uiVehicle);
			MakePerson(pArea, &sPart, mcPeople.Draw(&sWear, (EPersonPose)psCarrier->asPlaces[ui].uiPose, GetCarrierFacing(&psCarrier->asPlaces[ui], psVehicle->uiHeading), 0), GetCarrierPlace(&psCarrier->asPlaces[ui], psVehicle->sPlace, psVehicle->uiHeading), 0);
			sPart.uiDriver = uiVehicle;
			AddCarried(&sOutside, &sPart);
		}
	}
	pcCarried = pcPeople->GetPeopleShown()->GetCarried();
	for (ui = 0; ui < pcCarried->NumCarried(); ui++)
	{
		if ((pcCarried->Get(pcCarried->GetWho(ui))->uiVehicle == uiVehicle) && pcPeople->GetPeopleShown()->GetShown(pcCarried->GetWho(ui), &sPerson))
		{
			MakePerson(pArea, &sPart, DrawPerson(&sPerson, iTick), sPerson.sPlace, 0);
			sPart.uiWho = pcCarried->GetWho(ui);
			AddCarried(&sOutside, &sPart);
		}
	}
	masParts.Add(&sOutside);
	uiOutside = masParts.NumElements() - 1;
	for (ui = sOutside.uiFirst; ui < uiOutside; ui++)
	{
		sPart = *masParts.Get(ui);
		if (GetMark(&sPart) != COLOUR_CLEAR)
		{
			sPart.bMark = true;		//Again, over all of it.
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
// Every vehicle that's driving in the area, but not on a road that's above what's shown.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	uint8			uiColour;
	size			ui;

	pcTraffic = pcSimulation->GetTraffic();
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (pcTraffic->IsAbout(psVehicle) && IsNear(pArea, psVehicle->sPlace) && IsBelowTop(pArea, psVehicle->sPlace) && !AddCarrier(pArea, pcSimulation->GetBehaviour(), (uint16)ui, pcSimulation->GetTicks()))
		{
			uiColour = HasBeacons(psVehicle->uiKind) ? GetBeaconColour(psVehicle->uiColour, pcSimulation->GetTicks() + (int32)ui * 7) : psVehicle->uiColour;
			AddVehicle(pArea, mcVehicles.Get(psVehicle->uiKind, uiColour, psVehicle->uiHeading), psVehicle->sPlace, psVehicle->uiKind, psVehicle->uiHeading, (psVehicle->uiTrip != CITY_NONE) ? pcSimulation->GetBehaviour()->GetDrives()->FindDriven((uint16)ui) : (uint16)BEHAVIOUR_NONE, (psVehicle->uiTrip != CITY_NONE) ? (uint16)BEHAVIOUR_NONE : (uint16)ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that stand in their places in the area, which aren't in its picture as they may drive off.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindParked(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles)
{
	SOwnedVehicle*	psVehicle;
	SInt32Vec3		sMiddle;
	uint8			uiHeading;
	size			ui;

	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		sMiddle = pcVehicles->GetMiddle(psVehicle);
		if (!pcVehicles->IsDriven(ui) && IsNear(pArea, sMiddle) && IsBelowTop(pArea, sMiddle))
		{
			uiHeading = (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE);
			AddVehicle(pArea, mcVehicles.Get(psVehicle->uiKind, psVehicle->uiColour, uiHeading), sMiddle, psVehicle->uiKind, uiHeading, (uint16)ui);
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
			AddVehicle(pArea, psPicture, sMiddle, psVehicle->uiKind, (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE), pcDoors->GetOpen(ui)->uiVehicle, BEHAVIOUR_NONE, 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every train's parts that are in the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindTrains(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityRailway*	pcRailway;
	SInt32Vec3	sPlace;
	uint8		uiKind;
	uint8		uiHeading;
	size		ui;
	int32		iPart;

	pcRailway = pcSimulation->GetRailway();
	for (ui = 0; ui < pcRailway->NumTrains(); ui++)
	{
		for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
		{
			if (pcRailway->GetPart(ui, iPart, &sPlace, &uiKind, &uiHeading) && IsNear(pArea, sPlace) && IsBelowTop(pArea, sPlace))
			{
				AddVehicle(pArea, mcVehicles.Get(uiKind, 0, uiHeading), sPlace, uiKind, uiHeading, BEHAVIOUR_NONE, (uint16)(pcSimulation->GetTraffic()->NumVehicles() + ui));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The steam of vents, but not of all of those on roofs, and the flames of
// some of the oil drums.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindPlumes(Ptr<CCityArea> pArea, int32 iTick)
{
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	SAreaMover			sMover;
	SInt32Vec3			sTop;
	SInt32Vec2			sPlace;
	uint32				uiOwn;
	size				ui;
	bool				bFlame;

	sMover.Init();
	for (ui = 0; mbPlumes && (ui < pArea->NumShown()); ui++)
	{
		psShown = pArea->GetShown(ui);
		psProp = mpcStore->GetProp(psShown->uiPicture);
		if (psProp == NULL)
		{
			continue;
		}
		uiOwn = GetOwnNumber(psShown);
		bFlame = psProp->uiProp == PR_OilDrum;
		if ((psProp->uiProp != PR_SteamVent) && (((psProp->uiProp != PR_RoofVent) && !bFlame) || (uiOwn % PLUMES_ONE_IN != 0)))
		{
			continue;
		}
		sTop = GetTop(mpcGrid->GetPropTable()->Get(psProp->uiProp), psProp->uiTurn);
		sPlace = GetPlaceOn(psProp, sTop);
		sPlace.Init(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y);
		sMover.pcPicture = bFlame ? mcPlumes.GetFlame((uint32)(iTick / PLUME_FRAME_TICKS) + uiOwn % FLAME_FRAMES) : mcPlumes.GetSteam((uint32)(iTick / PLUME_FRAME_TICKS) + uiOwn % STEAM_FRAMES);
		sMover.sCorner.Init(sPlace.x - sMover.pcPicture->GetWidth() / 2, sPlace.y - sMover.pcPicture->GetHeight() + (bFlame ? 3 : 1));
		sMover.iDepth = psShown->iDepth + (sTop.x + sTop.y) * DEPTH_UNITS;
		AddOnProp(pArea, &sMover, sPlace);
	}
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
		sMover.pcPicture = mcTurning.Get(psProp->uiProp, psProp->uiTurn, iTick + (int32)(GetOwnNumber(psShown) % 1000));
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
// What's on a prop, whose foot is at a pixel of the area: how near it is says where in the city that is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot)
{
	SInt32Vec2	sNorth;
	SInt32Vec3	sPlace;
	int32		iAcross;

	sNorth = pArea->GetPlace(0, 0, 0);
	iAcross = (sFoot.x - sNorth.x) * PATTERN_SIZE * WALK_UNITS / CELL_HALF_WIDTH;
	sPlace.x = (psMover->iDepth + iAcross) / 2;
	sPlace.y = (psMover->iDepth - iAcross) / 2;
	sPlace.z = (psMover->iDepth * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - (sFoot.y - sNorth.y)) * WALK_UNITS / FINE_HEIGHT;
	psMover->sBox.Init(sPlace, MOVER_HALF, MOVER_HIGH);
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
// One that was found is drawn next, after all that are behind it and
// haven't been.  If several are each behind the next all the way round,
// there's no right order, and whichever was come to first is on top.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::PutInOrder(size uiFound)
{
	SAreaMover*	psMover;
	size		ui;

	*mauiPut.Get(uiFound) = 1;
	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		if ((*mauiPut.Get(ui) == 0) && IsBehind(masFound.Get(ui), masFound.Get(uiFound)))
		{
			PutInOrder(ui);
		}
	}
	psMover = masFound.Get(uiFound);
	if (psMover->uiParts == 0)
	{
		masSeen.Add(psMover);
	}
	for (ui = 0; ui < psMover->uiParts; ui++)
	{
		masSeen.Add(masParts.Get(psMover->uiFirst + ui));
	}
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
// Whether its picture has anything at one of its pixels.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsDrawnAt(SAreaMover* psMover, int32 x, int32 y)
{
	return (psMover->pcPicture->Get(x, y) != COLOUR_CLEAR) && ((psMover->pcWithin == NULL) || (psMover->pcWithin->Get(psMover->sCorner.x + x - psMover->sWithin.x, psMover->sCorner.y + y - psMover->sWithin.y) != COLOUR_CLEAR));
}


//////////////////////////////////////////////////////////////////////////
//
// How near one of its pixels is.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetDepthAt(SAreaMover* psMover, int32 x, int32 y)
{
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
		IsDrawnAt(psMover, x, y) && (pArea->GetDepths()->Get(sPoint.x, sPoint.y) <= GetDepthAt(psMover, x, y));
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
// Who was drawn at a pixel of the area the last time, or a few pixels from it: the nearest of them.  BEHAVIOUR_NONE if
// nobody was, or it's an outsider.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	uiSeen;

	uiSeen = FindSomebodyAt(pArea, sPoint);
	return (uiSeen < masSeen.NumElements()) ? masSeen.Get(uiSeen)->uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for an outsider: which vehicle they drive.  They're at any of it that nobody's nearer at, as few of them can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindDriverAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	ui;

	ui = FindSomebodyAt(pArea, sPoint);
	if (ui < masSeen.NumElements())
	{
		return masSeen.Get(ui)->uiDriver;
	}
	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		if ((masSeen.Get(ui)->uiDriven != BEHAVIOUR_NONE) && IsSeenAt(pArea, masSeen.Get(ui), sPoint) && !IsCovered(pArea, ui, sPoint))
		{
			return masSeen.Get(ui)->uiDriven;
		}
	}
	return BEHAVIOUR_NONE;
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
// All of sBackground, and the size of a picture of someone.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> MakePreviewImage(ARGB32 sBackground)
{
	CColourPicture	cEmpty;
	Ptr<CImage>		pImage;

	cEmpty.Init(PERSON_PICTURE_WIDTH, PERSON_PICTURE_HEIGHT);
	cEmpty.Fill(sBackground);
	pImage = cEmpty.MakeImage(LT_Transient);
	cEmpty.Kill();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// sBackground with a soft light on the ground round the feet of whoever's on it: twice as wide as it's deep, as the city's
// ground is, and less of it the further from them it is.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetPreviewGround(ARGB32 sBackground, int32 x, int32 y)
{
	int32	iFar;
	int32	iLight;

	x -= PERSON_FEET_X;
	y = (y - PERSON_FEET_Y) * 2;
	iFar = x * x + y * y;
	if (iFar >= PREVIEW_LIGHT_RADIUS * PREVIEW_LIGHT_RADIUS)
	{
		return sBackground;
	}
	iLight = PREVIEW_LIGHT - PREVIEW_LIGHT * iFar / (PREVIEW_LIGHT_RADIUS * PREVIEW_LIGHT_RADIUS);
	return MixColour(Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)iLight), sBackground);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone by themselves on sBackground, lit from above, or only it for nobody, on an image of MakePreviewImage's with its
// colours in any order.  They're
// doing what they're doing in the city but are always seen from the front, and where they can't be seen there they stand.
// Whoever's washing is shown in what they'd wear at home.
//
// It's drawn after the area is, as that begins the pictures of people again.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawPreview(Ptr<CImage> pImage, CCityBehaviour* pcPeople, uint16 uiWho, ARGB32 sBackground)
{
	CImageAccessor*	pcColour;
	SPersonPicture*	psPicture;
	SPersonShown	sPerson;
	SPersonWear		sWear;
	ARGB32			sPixel;
	int32			x;
	int32			y;

	psPicture = NULL;
	if (uiWho != BEHAVIOUR_NONE)
	{
		if (!pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson))
		{
			sPerson.ePose = (sPerson.eCarried != TH_None) ? PO_StandingForward : PO_Standing;
		}
		sWear = *sPerson.psWear;
		if (sWear.auiStyles[PS_Top] == WT_Bare)
		{
			DressPerson(&sWear, uiWho, GetAgeOfWear(pcPeople->GetCreature(uiWho)->uiAge), PDR_Home);
		}
		psPicture = sPerson.bBaby ? mcPeople.DrawThing(TH_BabyLying, CS_East) : mcPeople.Draw(&sWear, sPerson.ePose, CS_East, sPerson.uiWalked / GetFrameUnits(sPerson.ePose), sPerson.eCarried);
	}
	pcColour = CreateColourAccessor(pImage);
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sPixel = (psPicture != NULL) ? MixColour(psPicture->cColours.Get(x, y), GetPreviewGround(sBackground, x, y)) : sBackground;
			pcColour->Set(x, y, &sPixel);
		}
	}
	pcColour->Kill();
	pImage->Changed();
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
// What of it isn't behind something, keeping what it covers.  The outline of whoever's marked or followed is seen through
// everything.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawMover(CImageAccessor* pcColour, Ptr<CCityArea> pArea, SAreaMover* psMover)
{
	SCoveredPixel	sCovered;
	ARGB32			sPixel;
	ARGB32			sMark;
	bool			bMark;
	int32			iX;
	int32			iY;
	int32			x;
	int32			y;

	sCovered.sColour = COLOUR_BLACK;
	sMark = GetMark(psMover);
	for (y = Greater(0, -psMover->sCorner.y); y < Lesser(psMover->pcPicture->GetHeight(), pArea->GetHeight() - psMover->sCorner.y); y++)
	{
		iY = psMover->sCorner.y + y;
		for (x = Greater(0, -psMover->sCorner.x); x < Lesser(psMover->pcPicture->GetWidth(), pArea->GetWidth() - psMover->sCorner.x); x++)
		{
			iX = psMover->sCorner.x + x;
			sPixel = psMover->pcPicture->Get(x, y);
			bMark = (sMark != COLOUR_CLEAR) && (sPixel == PERSON_OUTLINE_COLOUR);
			if ((sPixel == COLOUR_CLEAR) || !IsDrawnAt(psMover, x, y) || (!bMark && psMover->bMark) || (!bMark && (pArea->GetDepths()->Get(iX, iY) > GetDepthAt(psMover, x, y))))
			{
				continue;
			}
			sCovered.uiX = (uint16)iX;
			sCovered.uiY = (uint16)iY;
			pcColour->Get(iX, iY, &sCovered.sColour);
			masCovered.Add(&sCovered);
			if (bMark)
			{
				sPixel = MixColour(sMark, sCovered.sColour);
			}
			else if (Get8BitAlphaColour(sPixel) == 255)
			{
				sPixel = MixColour(sPixel, sCovered.sColour);
				pArea->GetGlow()->Light(iX, iY, &sPixel);
			}
			else
			{
				sPixel = MixColour(sPixel, sCovered.sColour);
			}
			pcColour->Set(iX, iY, &sPixel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Onto the area's picture or a copy of it in another order of colours,
// that nothing is drawn over.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CImageAccessor*	pcColour;
	size			ui;

	masFound.ReInit();
	masSeen.ReInit();
	masParts.ReInit();
	FindPeople(pArea, pcSimulation);
	FindVehicles(pArea, pcSimulation);
	FindParked(pArea, pcSimulation->GetBehaviour()->GetVehicles());
	FindOpenDoors(pArea, pcSimulation->GetBehaviour()->GetVehicles(), pcSimulation->GetBehaviour()->GetDrives()->GetDoors());
	FindTrains(pArea, pcSimulation);
	FindPlumes(pArea, pcSimulation->GetTicks());
	FindTurning(pArea, pcSimulation->GetTicks());
	mauiPut.ReInit();
	mauiPut.AddNum(masFound.NumElements());
	mauiPut.Zero();
	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		if (*mauiPut.Get(ui) == 0)
		{
			PutInOrder(ui);
		}
	}
	pcColour = CreateColourAccessor(pImage);
	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		DrawMover(pcColour, pArea, masSeen.Get(ui));
	}
	pcColour->Kill();
}

