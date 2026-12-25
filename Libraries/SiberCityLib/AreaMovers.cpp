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
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "AreaChanges.h"
#include "AreaMovers.h"


#define PERSON_DEPTH	(2 * DEPTH_UNITS)	//How much nearer than someone's feet something is before it's in front of them.
#define VEHICLE_DEPTH	(2 * DEPTH_UNITS)	//The same for each part of a vehicle.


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
	mbPlumes = true;
	masSeen.Init();
	masCovered.Init();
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
// Keeps it, in order from the farthest, if any of it is on the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover)
{
	size	uiPlace;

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
// Everyone who can be seen in the area: out of doors, and in the rooms of the storeys it shows.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SAreaMover		sMover;
	SPersonShown	sPerson;
	SPersonPicture*	psPicture;
	SInt32Vec2		sFeet;
	uint16			uiWho;

	pcPeople = pcSimulation->GetBehaviour();
	pcPeople->SetShown(pArea->GetMiddle(), pArea->GetDepths()->GetWidth() / CELL_HALF_WIDTH + pArea->GetDepths()->GetHeight() / CELL_HALF_HEIGHT);
	mcPeople.Restart();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)) && !pcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		if (pcPeople->GetShown(uiWho, &sPerson) && !sPerson.bBaby && (sPerson.iStorey * LEVELS_IN_STOREY < pArea->GetLevels()) && IsNear(pArea, sPerson.sPlace))
		{
			sFeet = GetMoverPlace(pArea, sPerson.sPlace);
			psPicture = mcPeople.Draw(sPerson.psWear, sPerson.ePose, sPerson.uiFacing, sPerson.uiWalked / PERSON_FRAME_UNITS);
			sMover.pcPicture = &psPicture->cColours;
			sMover.pcDepths = &psPicture->cDepths;
			sMover.sCorner.Init(sFeet.x - PERSON_FEET_X, sFeet.y - PERSON_FEET_Y);
			sMover.iDepth = sPerson.sPlace.x + sPerson.sPlace.y;
			AddMover(pArea, &sMover);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle that's driving in the area.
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
		if ((psVehicle->uiLane != CITY_NONE) && IsNear(pArea, psVehicle->sPlace))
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
			if (pcRailway->GetPart(ui, iPart, &sPlace, &uiKind, &uiHeading) && IsNear(pArea, sPlace))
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
	int32			iDepth;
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
				iDepth = psMover->iDepth + ((psMover->pcDepths != NULL) ? psMover->pcDepths->Get(x, y) - VEHICLE_DEPTH_MIDDLE + VEHICLE_DEPTH : PERSON_DEPTH);
				if (pArea->GetDepths()->Get(iX, iY) <= iDepth)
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
					pcColour->Set(iX, iY, auiColour);
				}
			}
		}
	}
	pcColour->Kill();
}

