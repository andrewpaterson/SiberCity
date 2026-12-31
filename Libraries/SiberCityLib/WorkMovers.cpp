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
#include "WorkMovers.h"
#include "CityUnits.h"


#define CRADLE_ROPE		(WALK_UNITS * 216 / 10)	//From a cradle's floor at its highest to the top of the wall.
#define CRADLE_MIDDLE	(TRAFFIC_CELL / 2)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::Init(CAreaMovers* pcMovers)
{
	mpcMovers = pcMovers;
	mcLiftPictures.Init(pcMovers->GetStore());
	mcWorkPictures.Init(pcMovers->GetStore(), pcMovers->GetGrid()->GetPropTable());
	masRiders.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::Kill(void)
{
	masRiders.Kill();
	mcWorkPictures.Kill();
	mcLiftPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The car of every glass lift in the area with a storey that's shown there, with whoever's in it.  One that nobody has called yet stands at the ground.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::FindGlassLifts(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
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
		if (!psCore->bGlass || !mpcMovers->IsNear(pArea, sCorner))
		{
			continue;
		}
		psCar = pcSimulation->GetBehaviour()->GetWalkers()->GetLifts()->GetCars()->FindCar((uint16)ui);
		sCorner.z = (psCar != NULL) ? psCar->GetHeight() : 0;
		if (sCorner.z < mpcMovers->GetLevelsAt(pArea, sCorner) * PATTERN_SIZE * WALK_UNITS)
		{
			AddGlassLift(pArea, psCore, (uint16)ui, psCar, sCorner.z);
		}
	}
	masRiders.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of a glass lift's car, or of its frame, so high over the ground storey.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::MakeLiftPart(Ptr<CCityArea> pArea, SAreaMover* psDest, SRoomCore* psCore, ELiftPicture ePicture, int32 iHigh)
{
	SLiftPicture*	psPicture;
	SInt32Vec3		sPlace;
	SInt32Vec2		sCorner;

	psPicture = mcLiftPictures.Get(psCore->eLiftSide, ePicture);
	sPlace.Init(psCore->sLift.x * TRAFFIC_CELL, psCore->sLift.y * TRAFFIC_CELL, mpcMovers->GetGrid()->GetStoreyHeight(psCore->sLift.x, psCore->sLift.y, 0) * WALK_UNITS + iHigh);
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
void CWorkMovers::AddGlassLift(Ptr<CCityArea> pArea, SRoomCore* psCore, uint16 uiCore, SLiftCar* psCar, int32 iHigh)
{
	SAreaMover	sFrame;
	SAreaMover	sPart;
	size		ui;

	MakeLiftPart(pArea, &sFrame, psCore, LP_Frame, iHigh);
	sFrame.uiMover = MakeMover(MVS_Lift, uiCore);
	sFrame.uiFirst = mpcMovers->NumParts();
	MakeLiftPart(pArea, &sPart, psCore, ((psCar != NULL) && (psCar->uiState != LC_Shut)) ? LP_Open : LP_Shut, iHigh);
	mpcMovers->AddPart(&sPart);
	for (ui = 0; ui < masRiders.NumElements(); ui++)
	{
		sPart = *masRiders.Get(ui);
		if (sPart.uiGlassLift != uiCore)
		{
			continue;
		}
		sPart.sBox = sFrame.sBox;
		sPart.bLong = true;
		mpcMovers->PutPart(&sPart, sFrame.uiFirst + 1);
	}
	mpcMovers->AddPart(&sFrame);
	mpcMovers->AddWithParts(pArea, &sFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at the COutsiderWork that's in the area, and the cradles whether there's anybody in them or not.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::FindOutsiders(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	COutsiderWork*	pcWork;
	SOutsiderWork*	psWork;
	size			ui;

	pcWork = pcSimulation->GetBehaviour()->GetOutsiders();
	for (ui = 0; ui < pcWork->NumWork(); ui++)
	{
		psWork = pcWork->Get(ui);
		if (!mpcMovers->IsNear(pArea, psWork->sPlace))
		{
			continue;
		}
		if (psWork->uiKind == OJ_Cradle)
		{
			AddCradle(pArea, pcSimulation, ui);
		}
		else if (pcWork->IsAtWork(ui, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute()) && mcWorkPictures.IsSeenInto(psWork->uiKind, psWork->uiTurn) && mpcMovers->IsBelowTop(pArea, psWork->sPlace))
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
void CWorkMovers::MakeWorker(Ptr<CCityArea> pArea, SAreaMover* psDest, CCityBehaviour* pcPeople, size uiWork, EPersonPose ePose, SInt32Vec3 sPlace)
{
	SOutsiderWork*	psWork;
	SWorkPlace		sFeet;

	psWork = pcPeople->GetOutsiders()->Get(uiWork);
	sFeet = mcWorkPictures.GetPlace(psWork->uiKind, psWork->uiTurn);
	sPlace.Init(sPlace.x + sFeet.sFeet.x, sPlace.y + sFeet.sFeet.y, sPlace.z + sFeet.sFeet.z);
	mpcMovers->GetPeople()->MakeOutsider(pArea, psDest, pcPeople->GetSeed(), (uint16)(OUTSIDER_WORK_FIRST + uiWork), ePose, sFeet.uiFacing, sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Behind the windows that are painted on it.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::AddInCab(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, size uiWork)
{
	SOutsiderWork*	psWork;
	SWorkPicture*	psPanes;
	SAreaMover		sMover;
	SInt32Vec2		sCorner;

	psWork = pcPeople->GetOutsiders()->Get(uiWork);
	psPanes = mcWorkPictures.Get(psWork->uiKind, psWork->uiTurn, JP_Panes);
	MakeWorker(pArea, &sMover, pcPeople, uiWork, PO_SittingForward, psWork->sPlace);
	sCorner = GetMoverPlace(pArea, psWork->sPlace);
	sMover.pcWithin = &psPanes->cColours;
	sMover.sWithin.Init(sCorner.x + psPanes->sCorner.x, sCorner.y + psPanes->sCorner.y);
	sMover.pcGlass = &psPanes->cDepths;
	sMover.iGlass = psWork->sPlace.x + psWork->sPlace.y;
	mpcMovers->AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a cradle whose corner's at sPlace now.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::MakeCradlePart(Ptr<CCityArea> pArea, SAreaMover* psDest, SOutsiderWork* psWork, EWorkPicture ePicture, SInt32Vec3 sPlace)
{
	SWorkPicture*	psPicture;
	SInt32Vec2		sCorner;

	psPicture = mcWorkPictures.Get(psWork->uiKind, psWork->uiTurn, ePicture);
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
void CWorkMovers::AddCradle(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, size uiWork)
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
	if (!mpcMovers->IsBelowTop(pArea, SInt32Vec3(sPlace.x, sPlace.y, sPlace.z + CRADLE_ROPE)))
	{
		return;
	}
	sPlace.z -= pcWork->GetDown(uiWork, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute(), pcSimulation->GetTicks() % TICKS_IN_MINUTE, &bMoving);
	MakeCradlePart(pArea, &sFront, psWork, JP_Front, sPlace);
	sFront.uiMover = MakeMover(MVS_Cradle, (uint32)uiWork);
	sFront.uiFirst = mpcMovers->NumParts();
	MakeCradlePart(pArea, &sPart, psWork, JP_Back, sPlace);
	mpcMovers->AddPart(&sPart);
	for (iRope = 0; iRope < CRADLE_ROPES; iRope++)
	{
		sFoot = mcWorkPictures.GetRopeFoot(psWork->uiTurn, iRope);
		sAt = GetMoverPlace(pArea, SInt32Vec3(psWork->sPlace.x + sFoot.x, psWork->sPlace.y + sFoot.y, psWork->sPlace.z + CRADLE_ROPE));
		sPart = sFront;
		sPart.pcPicture = mcWorkPictures.GetRope();
		sPart.pcDepths = NULL;
		sPart.iDepth = psWork->sPlace.x + sFoot.x + psWork->sPlace.y + sFoot.y;
		sPart.sCorner.Init(sAt.x - sPart.pcPicture->GetWidth() / 2, sAt.y);
		sPart.iRows = GetMoverPlace(pArea, SInt32Vec3(sPlace.x + sFoot.x, sPlace.y + sFoot.y, sPlace.z + sFoot.z)).y - sAt.y;
		sPart.uiParts = 0;
		sPart.bHangs = true;
		mpcMovers->AddPart(&sPart);
	}
	if (pcWork->IsAtWork(uiWork, pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetMinute()))
	{
		MakeWorker(pArea, &sPart, pcSimulation->GetBehaviour(), uiWork, bMoving ? PO_Standing : PO_StandingReaching, sPlace);
		sPart.sBox = sFront.sBox;
		sPart.bLong = true;
		mpcMovers->AddPart(&sPart);
	}
	mpcMovers->AddPart(&sFront);
	mpcMovers->AddWithParts(pArea, &sFront);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a glass lift is drawn with it, once it's found.
//
//////////////////////////////////////////////////////////////////////////
void CWorkMovers::AddRider(SAreaMover* psRider)
{
	masRiders.Add(psRider);
}

