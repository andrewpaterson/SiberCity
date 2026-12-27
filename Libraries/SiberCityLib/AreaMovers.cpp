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
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "AreaChanges.h"
#include "AreaMovers.h"
#include "PersonClothes.h"


#define MOVER_DEPTH		(2 * DEPTH_UNITS)	//How much nearer than each pixel of someone or of a vehicle something is before it's in front of it.
#define FLAT_DEPTH		(2 * DEPTH_UNITS)	//The same for what's all as near as the place that it's drawn at: a plume, a dish.
#define MARKED_COLOUR	0xff90d8f0			//Pale yellow, as the street's lamps are: red is the lowest byte.
#define FOLLOWED_COLOUR	0xffe8d860			//Cyan.
#define MARKED_NEAR		3					//How many pixels from someone still points at them.
#define COT_DEPTH		(4 * DEPTH_UNITS)	//For a baby to be seen through the rails of its cot, which are as if they were solid.


static_assert(WALK_UNITS == DEPTH_UNITS, "How near somebody or a vehicle is, is where they are in WALK_UNITS, x and y added up.");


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
	mpcProps = pcStore->GetPropPictures();
	mpcShapes = pcGrid->GetPropTable();
	mpcStore = pcStore;
	mpcGrid = pcGrid;
	mbPlumes = true;
	masSeen.Init();
	masCovered.Init();
	muiMarked = BEHAVIOUR_NONE;
	muiFollowed = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Kill(void)
{
	masCovered.Kill();
	masSeen.Kill();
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
		pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		for (ui = masCovered.NumElements(); ui > 0; ui--)
		{
			psPixel = masCovered.Get(ui - 1);
			pcColour->Set(psPixel->uiX, psPixel->uiY, psPixel->auiColour);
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
	iFar = (pArea->GetDepths()->GetWidth() / CELL_HALF_WIDTH + pArea->GetDepths()->GetHeight() / CELL_HALF_HEIGHT) * PATTERN_SIZE * WALK_UNITS;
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
	return (sFeet.x > PERSON_FEET_X - PERSON_PICTURE_WIDTH) && (sFeet.x < pArea->GetDepths()->GetWidth() + PERSON_FEET_X) &&
		(sFeet.y > PERSON_FEET_Y - PERSON_PICTURE_HEIGHT) && (sFeet.y < pArea->GetDepths()->GetHeight() + PERSON_FEET_Y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a place is on is one of the levels the area shows: a railway's bed or a raised road may not be.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	int32	x;
	int32	y;

	x = Greater(0, Lesser(sPlace.x / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetWidth() - 1));
	y = Greater(0, Lesser(sPlace.y / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetDepth() - 1));
	return sPlace.z <= (mpcGrid->GetGroundHeight(x, y) + pArea->GetLevels() * PATTERN_SIZE) * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps it, in order from the farthest, if any of it is on the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho)
{
	size	uiPlace;

	psMover->uiWho = uiWho;
	if ((psMover->sCorner.x + psMover->pcPicture->GetWidth() > 0) && (psMover->sCorner.x < pArea->GetDepths()->GetWidth()) &&
		(psMover->sCorner.y + psMover->pcPicture->GetHeight() > 0) && (psMover->sCorner.y < pArea->GetDepths()->GetHeight()))
	{
		for (uiPlace = masSeen.NumElements(); (uiPlace > 0) && (masSeen.Get(uiPlace - 1)->iDepth > psMover->iDepth); uiPlace--)
		{
		}
		masSeen.InsertAt(psMover, uiPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of someone, or of a thing, at a place, and so much nearer than it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho)
{
	SAreaMover	sMover;
	SInt32Vec2	sFeet;

	sFeet = GetMoverPlace(pArea, sPlace);
	sMover.pcPicture = &psPicture->cColours;
	sMover.pcDepths = &psPicture->cDepths;
	sMover.sCorner.Init(sFeet.x - PERSON_FEET_X, sFeet.y - PERSON_FEET_Y);
	sMover.iDepth = sPlace.x + sPlace.y + iNearer;
	AddMover(pArea, &sMover, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who can be seen in the area: out of doors, and in the rooms of the storeys it shows.  And what lies
// about there.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SPersonPicture*	psPicture;
	SItemShown*		psItem;
	uint16			uiWho;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcPeople->SetShown(pArea->GetMiddle(), pArea->GetDepths()->GetWidth() / CELL_HALF_WIDTH + pArea->GetDepths()->GetHeight() / CELL_HALF_HEIGHT);
	mcPeople.Restart();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)) && !pcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		if (pcPeople->GetShown(uiWho, &sPerson) && !sPerson.bInside && (sPerson.iStorey * LEVELS_IN_STOREY < pArea->GetLevels()) && (!sPerson.bRaised || IsBelowTop(pArea, sPerson.sPlace)) && IsPersonOn(pArea, sPerson.sPlace))
		{
			psPicture = sPerson.bBaby ? mcPeople.DrawThing(TH_BabyLying, sPerson.uiFacing) : mcPeople.Draw(sPerson.psWear, sPerson.ePose, sPerson.uiFacing, sPerson.uiWalked / PERSON_FRAME_UNITS, sPerson.eCarried);
			mcPeople.DrawTouches(psPicture, &sPerson, (uint32)pcSimulation->GetTicks());
			AddPerson(pArea, psPicture, sPerson.sPlace, sPerson.bBaby ? COT_DEPTH : 0, uiWho);
		}
	}
	for (ui = 0; ui < pcPeople->NumLyingShown(); ui++)
	{
		psItem = pcPeople->GetLyingShown(ui);
		if ((psItem->iStorey * LEVELS_IN_STOREY < pArea->GetLevels()) && IsPersonOn(pArea, psItem->sPlace))
		{
			AddPerson(pArea, mcPeople.DrawThing(psItem->eThing, CS_East), psItem->sPlace, 0, BEHAVIOUR_NONE);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle that's driving in the area, but not on a road that's above what's shown.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindVehicles(Ptr<CCityArea> pArea, CCityTraffic* pcTraffic, int32 iTick)
{
	SAreaMover			sMover;
	SCityVehicle*		psVehicle;
	SVehiclePicture*	psPicture;
	SInt32Vec2			sMiddle;
	uint8				uiColour;
	size				ui;

	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if ((psVehicle->uiLane != CITY_NONE) && IsNear(pArea, psVehicle->sPlace) && IsBelowTop(pArea, psVehicle->sPlace))
		{
			sMiddle = GetMoverPlace(pArea, psVehicle->sPlace);
			uiColour = HasBeacons(psVehicle->uiKind) ? GetBeaconColour(psVehicle->uiColour, iTick + (int32)ui * 7) : psVehicle->uiColour;
			psPicture = mcVehicles.Get(psVehicle->uiKind, uiColour, psVehicle->uiHeading);
			sMover.pcPicture = &psPicture->cColours;
			sMover.pcDepths = &psPicture->cDepths;
			sMover.sCorner.Init(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y);
			sMover.iDepth = psVehicle->sPlace.x + psVehicle->sPlace.y;
			AddMover(pArea, &sMover);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every train's parts that are in the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindTrains(Ptr<CCityArea> pArea, CCityRailway* pcRailway)
{
	SAreaMover			sMover;
	SVehiclePicture*	psPicture;
	SInt32Vec3			sPlace;
	SInt32Vec2			sMiddle;
	uint8				uiKind;
	uint8				uiHeading;
	size				ui;
	int32				iPart;

	for (ui = 0; ui < pcRailway->NumTrains(); ui++)
	{
		for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
		{
			if (pcRailway->GetPart(ui, iPart, &sPlace, &uiKind, &uiHeading) && IsNear(pArea, sPlace) && IsBelowTop(pArea, sPlace))
			{
				sMiddle = GetMoverPlace(pArea, sPlace);
				psPicture = mcVehicles.Get(uiKind, 0, uiHeading);
				sMover.pcPicture = &psPicture->cColours;
				sMover.pcDepths = &psPicture->cDepths;
				sMover.sCorner.Init(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y);
				sMover.iDepth = sPlace.x + sPlace.y;
				AddMover(pArea, &sMover);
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
	const SPropShape*	psShape;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	SAreaMover			sMover;
	SInt32Vec3			sTop;
	SInt32Vec2			sPlace;
	uint32				uiOwn;
	size				ui;
	bool				bFlame;

	sMover.pcDepths = NULL;
	for (ui = 0; mbPlumes && (ui < pArea->NumShown()); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (!mpcStore->IsProp(psShown->uiPicture))
		{
			continue;
		}
		psProp = mpcProps->Get(psShown->uiPicture - mpcStore->NumPatternPictures());
		uiOwn = GetOwnNumber(psShown);
		bFlame = psProp->uiProp == PR_OilDrum;
		if ((psProp->uiProp != PR_SteamVent) && ((psProp->uiProp != PR_RoofVent) || (uiOwn % 3 != 0)) && (!bFlame || (uiOwn % 3 != 0)))
		{
			continue;
		}
		psShape = mpcShapes->Get(psProp->uiProp);
		sTop.Init(psShape->asSizes[psProp->uiTurn].x / 2, psShape->asSizes[psProp->uiTurn].y / 2, psShape->iHeight);
		sPlace = GetFineScreenPlace(sTop);
		sPlace.Init(psShown->sPlace.x + sPlace.x - psProp->sCorner.x, psShown->sPlace.y + sPlace.y - psProp->sCorner.y);
		sMover.pcPicture = bFlame ? mcPlumes.GetFlame((uint32)(iTick / PLUME_FRAME_TICKS) + uiOwn % FLAME_FRAMES) : mcPlumes.GetSteam((uint32)(iTick / PLUME_FRAME_TICKS) + uiOwn % STEAM_FRAMES);
		sMover.sCorner.Init(sPlace.x - sMover.pcPicture->GetWidth() / 2, sPlace.y - sMover.pcPicture->GetHeight() + (bFlame ? 3 : 1));
		sMover.iDepth = psShown->iDepth + (sTop.x + sTop.y) * DEPTH_UNITS;
		AddMover(pArea, &sMover);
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

	sMover.pcDepths = NULL;
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (!mpcStore->IsProp(psShown->uiPicture))
		{
			continue;
		}
		psProp = mpcProps->Get(psShown->uiPicture - mpcStore->NumPatternPictures());
		sMover.pcPicture = mcTurning.Get(psProp->uiProp, psProp->uiTurn, iTick + (int32)(GetOwnNumber(psShown) % 1000));
		if (sMover.pcPicture == NULL)
		{
			continue;
		}
		psShape = mpcShapes->Get(psProp->uiProp);
		sMiddle.Init(PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].x, PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].y, 0);
		sPlace = GetFineScreenPlace(sMiddle);
		sMover.sCorner.Init(psShown->sPlace.x - psProp->sCorner.x + sPlace.x - TURNING_MIDDLE_X, psShown->sPlace.y - psProp->sCorner.y + sPlace.y - TURNING_MIDDLE_Y);
		sMover.iDepth = psShown->iDepth + (psShape->asSizes[psProp->uiTurn].x + psShape->asSizes[psProp->uiTurn].y) * DEPTH_UNITS;
		AddMover(pArea, &sMover);
	}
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
	return (sPoint.x >= 0) && (sPoint.y >= 0) && (sPoint.x < pArea->GetDepths()->GetWidth()) && (sPoint.y < pArea->GetDepths()->GetHeight()) &&
		(psMover->pcPicture->Get(x, y) != COLOUR_CLEAR) && (pArea->GetDepths()->Get(sPoint.x, sPoint.y) <= GetDepthAt(psMover, x, y));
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
// Who was drawn at a pixel of the area the last time, or a few pixels from it: the nearest of them.  BEHAVIOUR_NONE if
// nobody was.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaMovers::FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	SInt32Vec2	sNear;
	size		ui;
	int32		iFar;

	for (iFar = 0; iFar <= MARKED_NEAR; iFar++)
	{
		for (ui = masSeen.NumElements(); ui > 0; ui--)
		{
			if (masSeen.Get(ui - 1)->uiWho == BEHAVIOUR_NONE)
			{
				continue;
			}
			for (sNear.y = sPoint.y - iFar; sNear.y <= sPoint.y + iFar; sNear.y++)
			{
				for (sNear.x = sPoint.x - iFar; sNear.x <= sPoint.x + iFar; sNear.x++)
				{
					if (IsSeenAt(pArea, masSeen.Get(ui - 1), sNear))
					{
						return masSeen.Get(ui - 1)->uiWho;
					}
				}
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Black, and the size of a picture of someone.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> MakePreviewImage(void)
{
	Ptr<CImage>		pImage;
	ARGB32*			psPixels;
	size			ui;

	pImage = OTMalloc<CImage>((uint32)PERSON_PICTURE_WIDTH, (uint32)PERSON_PICTURE_HEIGHT, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	psPixels = (ARGB32*)pImage->GetData();
	for (ui = 0; ui < PERSON_PICTURE_WIDTH * PERSON_PICTURE_HEIGHT; ui++)
	{
		psPixels[ui] = COLOUR_BLACK;
	}
	pImage->Changed();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone by themselves on black, or nobody, on an image of MakePreviewImage's with its colours in any order.  They're
// doing what they're doing in the city but are always seen from the front, and where they can't be seen there they stand.
// Whoever's washing is shown in what they'd wear at home.
//
// It's drawn after the area is, as that begins the pictures of people again.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawPreview(Ptr<CImage> pImage, CCityBehaviour* pcPeople, uint16 uiWho)
{
	CImageAccessor*	pcColour;
	SPersonPicture*	psPicture;
	SPersonShown	sPerson;
	SPersonWear		sWear;
	ARGB32			sPixel;
	uint8			auiColour[4];
	uint32			uiThick;
	int32			i;
	int32			x;
	int32			y;

	psPicture = NULL;
	if (uiWho != BEHAVIOUR_NONE)
	{
		if (!pcPeople->GetShown(uiWho, &sPerson))
		{
			sPerson.ePose = (sPerson.eCarried != TH_None) ? PO_StandingForward : PO_Standing;
		}
		sWear = *sPerson.psWear;
		if (sWear.auiStyles[PS_Top] == WT_Bare)
		{
			DressPerson(&sWear, uiWho, GetAgeOfWear(pcPeople->GetCreature(uiWho)->uiAge), PDR_Home);
		}
		psPicture = sPerson.bBaby ? mcPeople.DrawThing(TH_BabyLying, CS_East) : mcPeople.Draw(&sWear, sPerson.ePose, CS_East, sPerson.uiWalked / PERSON_FRAME_UNITS, sPerson.eCarried);
	}
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	auiColour[3] = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sPixel = (psPicture != NULL) ? psPicture->cColours.Get(x, y) : COLOUR_CLEAR;
			uiThick = sPixel >> 24;
			for (i = 0; i < 3; i++)
			{
				auiColour[i] = (uint8)(((sPixel >> (8 * i)) & 0xff) * uiThick / 255);
			}
			pcColour->Set(x, y, auiColour);
		}
	}
	pcColour->Kill();
	pImage->Changed();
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
	SAreaMover*		psMover;
	SCoveredPixel	sCovered;
	ARGB32			sPixel;
	uint8			auiColour[4];
	size			ui;
	uint32			uiThick;
	bool			bMark;
	int32			i;
	int32			iX;
	int32			iY;
	int32			x;
	int32			y;

	masSeen.ReInit();
	FindPeople(pArea, pcSimulation);
	FindVehicles(pArea, pcSimulation->GetTraffic(), pcSimulation->GetTicks());
	FindTrains(pArea, pcSimulation->GetRailway());
	FindPlumes(pArea, pcSimulation->GetTicks());
	FindTurning(pArea, pcSimulation->GetTicks());
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	sCovered.auiColour[3] = 0;
	auiColour[3] = 0;
	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		psMover = masSeen.Get(ui);
		for (y = 0; y < psMover->pcPicture->GetHeight(); y++)
		{
			iY = psMover->sCorner.y + y;
			for (x = 0; x < psMover->pcPicture->GetWidth(); x++)
			{
				iX = psMover->sCorner.x + x;
				sPixel = psMover->pcPicture->Get(x, y);
				if ((sPixel == COLOUR_CLEAR) || (iX < 0) || (iY < 0) || (iX >= pArea->GetDepths()->GetWidth()) || (iY >= pArea->GetDepths()->GetHeight()))
				{
					continue;
				}
				bMark = (psMover->uiWho != BEHAVIOUR_NONE) && ((psMover->uiWho == muiMarked) || (psMover->uiWho == muiFollowed)) && (sPixel == PERSON_OUTLINE_COLOUR);
				sPixel = bMark ? ((psMover->uiWho == muiMarked) ? MARKED_COLOUR : FOLLOWED_COLOUR) : sPixel;
				if (bMark || (pArea->GetDepths()->Get(iX, iY) <= GetDepthAt(psMover, x, y)))
				{
					sCovered.uiX = (uint16)iX;
					sCovered.uiY = (uint16)iY;
					pcColour->Get(iX, iY, sCovered.auiColour);
					masCovered.Add(&sCovered);
					uiThick = sPixel >> 24;
					for (i = 0; i < 3; i++)
					{
						auiColour[i] = (uint8)((((sPixel >> (8 * i)) & 0xff) * uiThick + sCovered.auiColour[i] * (255 - uiThick)) / 255);
					}
					if (!bMark && (uiThick == 255))
					{
						pArea->GetGlow()->Light(iX, iY, auiColour);
					}
					pcColour->Set(iX, iY, auiColour);
				}
			}
		}
	}
	pcColour->Kill();
}

