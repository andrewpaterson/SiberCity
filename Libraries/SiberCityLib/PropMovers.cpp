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
#include "AreaChanges.h"
#include "AreaMover.h"
#include "AreaMovers.h"
#include "PropMovers.h"
#include "CityFires.h"
#include "WeldSparks.h"
#include "CityUnits.h"


#define LIGHTS_HALF		31					//How many have to have died since the city began before half of a shrine's wall is lit,
#define LIGHTS_ALL		63					//and all of it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::Init(CAreaMovers* pcMovers, const char* szDirectory)
{
	mpcMovers = pcMovers;
	mcFlames.Init();
	mcCandles.Init(pcMovers->GetStore());
	mcTurning.Init(szDirectory);
	mcSeats.Init(szDirectory);
	mcLitter.Init(mpcMovers);
	mbFlames = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::Kill(void)
{
	mcLitter.Kill();
	mcSeats.Kill();
	mcTurning.Kill();
	mcCandles.Kill();
	mcFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CLiveFlames* CPropMovers::GetFlames(void) { return &mcFlames; }
CWindLitter* CPropMovers::GetLitter(void) { return &mcLitter; }
CSwingSeats* CPropMovers::GetSeats(void) { return &mcSeats; }


//////////////////////////////////////////////////////////////////////////
//
// Whether flames are drawn: they are unless this says not.
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::SetFlames(bool bFlames)
{
	mbFlames = bFlames;
}


//////////////////////////////////////////////////////////////////////////
//
// The flames of some of the oil drums, and of whatever else has a fire in it.
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::FindFlames(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir, int64 iMilliseconds)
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
		psProp = mpcMovers->GetStore()->GetProp(psShown->uiPicture);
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
		if ((iFires > 0) && (psFires->eKind == FL_Weld))
		{
			AddWeld(pArea, psShown, psProp, psFires, pcSimulation->GetBehaviour());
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
SFloat32Vec2 CPropMovers::GetWindAt(SAreaPicture* psShown, int32 iHigh, CCityAir* pcAir, int64 iMilliseconds)
{
	SFloat32Vec2	sWind;
	SInt32Vec3		sFine;

	if (pcAir == NULL)
	{
		return SFloat32Vec2(0.0f, 0.0f);
	}
	sFine.Init(psShown->uiX * PATTERN_SIZE + PATTERN_SIZE / 2, psShown->uiY * PATTERN_SIZE + PATTERN_SIZE / 2, mpcMovers->GetGrid()->GetGroundHeight(psShown->uiX, psShown->uiY) + psShown->uiLevel * PATTERN_SIZE + iHigh);
	sWind = pcAir->GetAir(sFine, iMilliseconds);
	return SFloat32Vec2((sWind.x - sWind.y) * CELL_HALF_WIDTH / CELL_METRES, -(sWind.x + sWind.y) * CELL_HALF_HEIGHT / CELL_METRES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::AddCandles(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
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
// Where so many fine cells from a prop's corner are in its picture.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CPropMovers::GetFlamePlace(SPropPicture* psProp, SFloat32Vec3 sFine)
{
	SInt32Vec2	sPlace;

	sPlace.x = (int32)floorf((sFine.x - sFine.y) * CELL_HALF_WIDTH / PATTERN_SIZE) - psProp->sCorner.x;
	sPlace.y = (int32)floorf((sFine.x + sFine.y) * CELL_HALF_HEIGHT / PATTERN_SIZE - sFine.z * FINE_HEIGHT) - psProp->sCorner.y;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The sparks of a bench that somebody's welding at.
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::AddWeld(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, CCityBehaviour* pcPeople)
{
	SAreaMover		sMover;
	SFloat32Vec3	sFine;
	SInt32Vec2		sPlace;
	uint16			uiWelder;

	uiWelder = pcPeople->GetRoomAir()->GetWelder(psShown->uiX, psShown->uiY, psShown->uiLevel);
	if (uiWelder == STANDING_NOBODY)
	{
		return;
	}
	sFine = GetFirePlace(psFire, mpcMovers->GetGrid()->GetPropTable()->Get(psProp->uiProp), psProp->uiTurn);
	sPlace = GetFlamePlace(psProp, sFine);
	sPlace.Init(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y);
	sMover.Init();
	sMover.pcPicture = &mcCandles.GetPicture(SInt32Vec2(WELD_WIDTH, WELD_HEIGHT))->cColours;
	DrawWeldSparks(sMover.pcPicture, uiWelder, pcPeople->GetTicks());
	sMover.sCorner.Init(sPlace.x - WELD_WIDTH / 2, sPlace.y - WELD_OVER);
	sMover.iDepth = psShown->iDepth + (int32)((sFine.x + sFine.y + WELD_NEARER) * DEPTH_UNITS);
	AddOnProp(pArea, &sMover, sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::AddFlame(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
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
	sFine = GetFirePlace(psFire, mpcMovers->GetGrid()->GetPropTable()->Get(psProp->uiProp), psProp->uiTurn);
	sPlace = GetFlamePlace(psProp, sFine);
	sMouth.pcProp = &psProp->cColours;
	sMouth.sFoot = sPlace;
	sMouth.iSlant = (psProp->uiTurn == CS_North) ? 1 : -1;
	sPlace.Init(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y);
	sMover.Init();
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
void CPropMovers::FindTurning(Ptr<CCityArea> pArea, int32 iTick)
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
		psProp = mpcMovers->GetStore()->GetProp(psShown->uiPicture);
		if (psProp == NULL)
		{
			continue;
		}
		sMover.pcPicture = mcTurning.Get(psProp->uiProp, psProp->uiTurn, iTick + (int32)(GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel) % 1000));
		if (sMover.pcPicture == NULL)
		{
			continue;
		}
		psShape = mpcMovers->GetGrid()->GetPropTable()->Get(psProp->uiProp);
		sMiddle.Init(PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].x, PATTERN_SIZE / 2 - psShape->asHomes[psProp->uiTurn].y, 0);
		sPlace = GetPlaceOn(psProp, sMiddle);
		sMover.sCorner.Init(psShown->sPlace.x + sPlace.x - TURNING_MIDDLE_X, psShown->sPlace.y + sPlace.y - TURNING_MIDDLE_Y);
		sMover.iDepth = psShown->iDepth + (psShape->asSizes[psProp->uiTurn].x + psShape->asSizes[psProp->uiTurn].y) * DEPTH_UNITS;
		AddOnProp(pArea, &sMover, SInt32Vec2(psShown->sPlace.x + sPlace.x, psShown->sPlace.y + sPlace.y));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The seats of swings, each just behind whoever's on it and going with them.  Who's on any is only asked if there are swings to be seen.
//
//////////////////////////////////////////////////////////////////////////
void CPropMovers::FindSeats(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople)
{
	CArrayTemplate<SInt32Vec3>	asPlayers;
	SAreaPicture*				psShown;
	SPropPicture*				psPicture;
	SCityProp*					psProp;
	SAreaMover					sMover;
	SSwingSeat					sSeat;
	SInt32Vec3					sHome;
	SInt32Vec2					sAt;
	size						uiProps;
	size						ui;
	uint8						uiPlace;
	bool						bAsked;

	if (mcSeats.Get(0, 0) == NULL)
	{
		return;
	}
	asPlayers.Init();
	sMover.Init();
	bAsked = false;
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psPicture = mpcMovers->GetStore()->GetProp(psShown->uiPicture);
		if ((psPicture == NULL) || !IsSwings(psPicture->uiProp))
		{
			continue;
		}
		if (!bAsked)
		{
			pcPeople->GetPeopleShown()->FindSwinging(&asPlayers);
			bAsked = true;
		}
		for (uiProps = mpcMovers->GetGrid()->GetProps(psShown->uiX, psShown->uiY, &psProp); uiProps > 0; uiProps--, psProp++)
		{
			if (psProp->uiProp != psPicture->uiProp)
			{
				continue;
			}
			sHome = GetSwingsHome(SInt32Vec2(psShown->uiX, psShown->uiY), mpcMovers->GetGrid()->GetPropPlace(psShown->uiX, psShown->uiY, psProp).z, psProp->uiProp, GetPropTurn(psProp));
			for (uiPlace = 0; uiPlace < PLAYTHING_PLACES; uiPlace++)
			{
				if (IsSeatOnPart(uiPlace, psProp->uiProp))
				{
					sSeat = GetSwingSeat(sHome, GetPropTurn(psProp), uiPlace, asPlayers.GetData(), asPlayers.NumElements());
					sAt = GetMoverPlace(pArea, sSeat.sRest);
					sMover.pcPicture = mcSeats.Get(GetPropTurn(psProp), sSeat.iOut);
					sMover.sCorner.Init(sAt.x - TURNING_MIDDLE_X, sAt.y - TURNING_MIDDLE_Y);
					sMover.iDepth = sSeat.iDepth;
					sMover.sPlace = sSeat.sPlace;
					sMover.sBox.Init(sSeat.sPlace, MOVER_HALF, MOVER_HIGH);
					mpcMovers->AddMover(pArea, &sMover);
				}
			}
		}
	}
	asPlayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's healing in the tank whose lowest corner is at a pixel of the area.
//
//////////////////////////////////////////////////////////////////////////
bool CPropMovers::IsTankFull(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sCorner, int32 iDepth, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SRoomSpot*			psSpot;
	SInt32Vec3			sTank;
	SInt32Vec2			sPlace;
	size				ui;

	psShape = mpcMovers->GetGrid()->GetPropTable()->Get(PR_HealingTank);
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
void CPropMovers::FindFilled(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople)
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
		psProp = mpcMovers->GetStore()->GetProp(psShown->uiPicture);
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
		psShape = mpcMovers->GetGrid()->GetPropTable()->Get(psProp->uiProp);
		sSize.Init(psShape->asSizes[psProp->uiTurn].x, psShape->asSizes[psProp->uiTurn].y);
		psFull = mpcMovers->GetStore()->GetPropPictures()->Get(mpcMovers->GetStore()->GetPropPictures()->Find(uiFull, psProp->uiTurn));
		sPlace = GetPlaceOn(psFull, sNone);
		sMover.Init();
		sMover.pcPicture = &psFull->cColours;
		sMover.sCorner.Init(sCorner.x - sPlace.x, sCorner.y - sPlace.y);
		sMover.iDepth = psShown->iDepth + (sSize.x + sSize.y - 1) * DEPTH_UNITS;
		sMover.sBox.Init(GetPlaceAt(pArea, sCorner, psShown->iDepth), 0, sSize.y, sSize.x, psShape->iHeight);	//As if it faced north.
		sMover.sBox.sPlace.x += sSize.x * WALK_UNITS / 2;
		sMover.sBox.sPlace.y += sSize.y * WALK_UNITS / 2;
		sMover.bLong = true;		//It's far wider than somebody who stands before it.
		mpcMovers->AddMover(pArea, &sMover);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the city a pixel of the area is, by how near it is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CPropMovers::GetPlaceAt(Ptr<CCityArea> pArea, SInt32Vec2 sFoot, int32 iDepth)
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
void CPropMovers::AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot)
{
	psMover->sBox.Init(GetPlaceAt(pArea, sFoot, psMover->iDepth), MOVER_HALF, MOVER_HIGH);
	psMover->bLong = false;
	mpcMovers->AddMover(pArea, psMover);
}

