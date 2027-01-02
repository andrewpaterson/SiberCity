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
#include "AreaMover.h"
#include "AreaMovers.h"
#include "PeopleMovers.h"
#include "CityUnits.h"


#define SHAFT_FAR		(3 * WALK_UNITS)	//Somebody who's so near the back of a glass lift's shaft, or nearer, isn't to be seen through it.
#define COT_DEPTH		(4 * DEPTH_UNITS)	//For a baby to be seen through the rails of its cot, which are as if they were solid.
#define CHAIR_BACK_DEPTH	(2 * DEPTH_UNITS)	//How much further off whoever has the back of a small chair in front of them is.


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a small chair with a back, which is nearer to whoever sits on it than MOVER_DEPTH.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSmallChair(uint16 uiProp) { return (uiProp == PR_KitchenChair) || (uiProp == PR_SteelChair) || (uiProp == PR_SwivelChair) || (uiProp == PR_HighBackedChair); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::Init(CAreaMovers* pcMovers, const char* szDirectory)
{
	mpcMovers = pcMovers;
	mcPeoplePictures.Init(szDirectory);
	mcPreview.Init(pcMovers->GetGrid(), pcMovers->GetStore(), pcMovers->GetProps()->GetSeats());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::Kill(void)
{
	mcPreview.Kill();
	mcPeoplePictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a person's picture would be on the area, as putting one together that wouldn't be is a waste.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleMovers::IsPersonOn(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sFeet;

	sFeet = GetMoverPlace(pArea, sPlace);
	return (sFeet.x > PERSON_FEET_X - PERSON_PICTURE_WIDTH - MOVER_PAST) && (sFeet.x < pArea->GetWidth() + PERSON_FEET_X + MOVER_PAST) &&
		(sFeet.y > PERSON_FEET_Y - PERSON_PICTURE_HEIGHT - MOVER_PAST) && (sFeet.y < pArea->GetHeight() + PERSON_FEET_Y + MOVER_PAST);
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of someone, or of a thing, at a place, and so much nearer than it.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::MakePerson(Ptr<CCityArea> pArea, SAreaMover* psDest, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer)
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
void CPeopleMovers::AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho)
{
	SAreaMover	sMover;

	MakePerson(pArea, &sMover, psPicture, sPlace, iNearer);
	sMover.uiMover = (uiWho != BEHAVIOUR_NONE) ? MakeMover(MVS_Person, uiWho) : MOVER_NOBODY;
	mpcMovers->AddMover(pArea, &sMover, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen at the muzzle of the gun that somebody has just fired.  It's found after them, so it's drawn over them.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::AddFlash(Ptr<CCityArea> pArea, SPersonPicture* psWho, EPersonThing eWeapon, SInt32Vec3 sPlace, int32 iNearer)
{
	SFlashPicture*	psFlash;
	SAreaMover		sMover;

	psFlash = mcPeoplePictures.DrawFlash(psWho, eWeapon);
	if (psFlash == NULL)
	{
		return;
	}
	MakePerson(pArea, &sMover, psWho, sPlace, iNearer);
	sMover.pcPicture = &psFlash->cColours;
	sMover.pcDepths = &psFlash->cDepths;
	sMover.sCorner.x += PERSON_FEET_X + psFlash->sCorner.x;
	sMover.sCorner.y += PERSON_FEET_Y + psFlash->sCorner.y;
	mpcMovers->AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's drawn by themselves in the area: on a storey that it shows, and neither inside something nor riding.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleMovers::IsPersonSeen(Ptr<CCityArea> pArea, SPersonShown* psPerson)
{
	return !psPerson->bInside && (psPerson->uiAboard == CITY_NONE) && (psPerson->iStorey * LEVELS_IN_STOREY < mpcMovers->GetLevelsAt(pArea, psPerson->sPlace)) && (!psPerson->bRaised || mpcMovers->IsBelowTop(pArea, psPerson->sPlace)) && IsPersonOn(pArea, psPerson->sPlace);
}


CPeoplePictures* CPeopleMovers::GetPictures(void) { return &mcPeoplePictures; }


//////////////////////////////////////////////////////////////////////////
//
// Someone put together as they are now, with what they've in their hands.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CPeopleMovers::DrawPerson(SPersonShown* psShown, int32 iTick)
{
	SPersonPicture*	psPicture;

	psPicture = psShown->bBaby ? mcPeoplePictures.DrawThing(TH_BabyLying, psShown->uiFacing) : mcPeoplePictures.Draw(psShown->psWear, psShown->ePose, psShown->uiFacing, psShown->uiWalked / GetFrameUnits(psShown->ePose), psShown->eCarried, psShown->iTwist);
	mcPeoplePictures.DrawTouches(psPicture, psShown, (uint32)iTick);
	if (psShown->iWater > 0)
	{
		mcPeoplePictures.CutAtWater(psPicture, psShown->iWater * LEVEL_HEIGHT / (PATTERN_SIZE * WALK_UNITS));
	}
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// How much nearer than their place they're drawn.  Whoever's seen from behind on a small chair is further, so that its back is
// in front of theirs.
//
//////////////////////////////////////////////////////////////////////////
int32 CPeopleMovers::GetPersonNearer(SPersonShown* psPerson)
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
void CPeopleMovers::AddProp(Ptr<CCityArea> pArea, SPropShown* psShown, uint32 uiMover)
{
	const SPropShape*	psShape;
	SPropPicture*		psPicture;
	SAreaMover			sMover;
	SInt32Vec3			sCorner;
	SInt32Vec2			sPlace;

	psShape = mpcMovers->GetGrid()->GetPropTable()->Get(psShown->uiProp);
	psPicture = mpcMovers->GetStore()->GetPropPictures()->Get(mpcMovers->GetStore()->GetPropPictures()->Find(psShown->uiProp, psShown->uiFacing));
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
	mpcMovers->AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// How much farther somebody is than where they stand, if they're close behind the wall of a glass lift's shaft: it's thin, and nothing else of the
// building is in front of it.  Not on the highest storey that's shown, which is looked down into.
//
//////////////////////////////////////////////////////////////////////////
int32 CPeopleMovers::GetBehindGlass(Ptr<CCityArea> pArea, CIndoorWays* pcWays, SPersonShown* psShown)
{
	SRoomCore*	psGlass;
	uint16		uiCore;
	SInt32Vec2	sIn;		//How far it is to the shaft, to the east and to the south.

	if (((psShown->iStorey + 1) * LEVELS_IN_STOREY >= mpcMovers->GetLevelsAt(pArea, psShown->sPlace)) || psShown->bRaised)
	{
		return 0;
	}
	uiCore = pcWays->GetCoreOf(MakeCityPlace(SInt32Vec2(psShown->sPlace.x / WALK_UNITS, psShown->sPlace.y / WALK_UNITS), psShown->iStorey));
	uiCore = (uiCore != CITY_NONE) ? pcWays->GetRooms()->FindGlass(uiCore) : uiCore;
	if (uiCore == CITY_NONE)
	{
		return 0;
	}
	psGlass = pcWays->GetCore(uiCore);
	sIn.Init(psGlass->sLift.x * TRAFFIC_CELL - psShown->sPlace.x, psGlass->sLift.y * TRAFFIC_CELL - psShown->sPlace.y);
	return ((sIn.x > -TRAFFIC_CELL) && (sIn.x <= SHAFT_FAR) && (sIn.y > -TRAFFIC_CELL) && (sIn.y <= SHAFT_FAR)) ? SHAFT_FAR : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who can be seen in the area: out of doors, and in the rooms of the storeys it shows.  And what lies
// about there.  Whoever's riding is found with what they ride in, and whoever's in a lift's car is kept until that is.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SPropShown		sProp;
	SAreaMover		sRider;
	SItemShown		sItem;
	SItemShown*		psItem;
	SPersonPicture*	psPicture;
	uint16			uiWho;
	int32			iNearer;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcPeople->SetShown(pArea->GetMiddle(), pArea->GetReach());
	pcPeople->GetPeopleShown()->FindCarried();
	mcPeoplePictures.Restart();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)) && !pcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson) && IsPersonSeen(pArea, &sPerson))
		{
			if (sPerson.uiLiftCar != LIFT_CAR_NONE)
			{
				MakePerson(pArea, &sRider, DrawPerson(&sPerson, iTick), sPerson.sPlace, 0);
				sRider.uiWho = uiWho;
				sRider.uiLiftCar = sPerson.uiLiftCar;
				mpcMovers->GetWorks()->AddRider(&sRider);
				continue;
			}
			psPicture = DrawPerson(&sPerson, iTick);
			iNearer = GetPersonNearer(&sPerson) - (sPerson.bBaby ? 0 : GetBehindGlass(pArea, pcSimulation->GetWays(), &sPerson));
			AddPerson(pArea, psPicture, sPerson.sPlace, iNearer, uiWho);
			if (sPerson.bFires)
			{
				AddFlash(pArea, psPicture, sPerson.eCarried, sPerson.sPlace, iNearer);
			}
			if (pcPeople->GetPeopleShown()->FindBall(uiWho, &sItem))
			{
				AddPerson(pArea, mcPeoplePictures.DrawThing(sItem.eThing, CS_East), sItem.sPlace, 0, BEHAVIOUR_NONE);
			}
			if (pcPeople->GetPeopleShown()->FindBag(uiWho, &sPerson, &sProp))
			{
				AddProp(pArea, &sProp, MakeMover(MVS_Bag, uiWho));
			}
			if (pcPeople->GetPeopleShown()->FindTrolley(uiWho, &sPerson, &sProp))
			{
				AddProp(pArea, &sProp, MakeMover(MVS_Trolley, uiWho));
			}
		}
	}
	for (ui = 0; ui < pcPeople->GetGivenLifts()->NumLifts(); ui++)
	{
		if (pcPeople->GetPeopleShown()->FindStretcher(pcPeople->GetGivenLifts()->GetLift(ui)->uiDriver, &sProp) && (sProp.iStorey * LEVELS_IN_STOREY < mpcMovers->GetLevelsAt(pArea, sProp.sPlace)) && IsPersonOn(pArea, sProp.sPlace))
		{
			AddProp(pArea, &sProp, MakeMover(MVS_Stretcher, pcPeople->GetGivenLifts()->GetLift(ui)->uiDriver));
		}
	}
	pcPeople->GetPeopleShown()->FindFallen();
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumFallen(); ui++)
	{
		sProp = *pcPeople->GetPeopleShown()->GetFallen(ui);
		if ((sProp.iStorey * LEVELS_IN_STOREY < mpcMovers->GetLevelsAt(pArea, sProp.sPlace)) && IsPersonOn(pArea, sProp.sPlace))
		{
			AddProp(pArea, &sProp);
		}
	}
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumLying(); ui++)
	{
		psItem = pcPeople->GetPeopleShown()->GetLying(ui);
		if ((psItem->iStorey * LEVELS_IN_STOREY < mpcMovers->GetLevelsAt(pArea, psItem->sPlace)) && IsPersonOn(pArea, psItem->sPlace))
		{
			AddPerson(pArea, mcPeoplePictures.DrawThing(psItem->eThing, CS_East), psItem->sPlace, 0, BEHAVIOUR_NONE);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Someone as they are in the area, by themselves on sBackground and lit from above, or only it for nobody, on an image of
// MakePreviewImage's.  Where they can't be seen there they stand, and are seen from the front.
//
// It's drawn after the area is, as that begins the pictures of people again.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::DrawPreview(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho, ARGB32 sBackground)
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
		sPerson.iWater = 0;
		sPerson.ePose = IsWeapon(sPerson.eCarried) ? GetArmedPose(sPerson.eCarried, PO_Standing) : ((sPerson.eCarried != TH_None) ? PO_StandingForward : PO_Standing);
	}
	psPicture = DrawPerson(&sPerson, pcSimulation->GetTicks());
	mcPreview.Draw(pImage, pArea, &sPerson, psPicture, MOVER_DEPTH + GetPersonNearer(&sPerson), bShown && IsPersonSeen(pArea, &sPerson), sBackground);
}


//////////////////////////////////////////////////////////////////////////
//
// Who the outsider at some work or at a wheel is, by uiOutsider, is always the same.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleMovers::MakeOutsider(Ptr<CCityArea> pArea, SAreaMover* psDest, uint32 uiSeed, uint16 uiOutsider, EPersonPose ePose, uint8 uiFacing, SInt32Vec3 sPlace, int32 iTwist)
{
	SPersonWear	sWear;

	MakeOutsiderWear(&sWear, uiSeed, uiOutsider);
	MakePerson(pArea, psDest, mcPeoplePictures.Draw(&sWear, ePose, uiFacing, 0, TH_None, iTwist), sPlace, 0);
	psDest->uiDriver = uiOutsider;
}

