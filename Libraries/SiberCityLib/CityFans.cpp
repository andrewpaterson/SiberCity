/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "BuildingBuilder.h"
#include "CityFans.h"
#include "CityGrid.h"
#include "CityRooms.h"
#include "CitySides.h"
#include "Props.h"


#define FAN_FASTEST_WALL	190		//Of FAN_ROUND in a tick, and up to
#define FAN_FASTEST_MORE	90		//so much more, so that no two go together.
#define FAN_FASTEST_COOLER	230
#define FAN_FASTEST_SMALL	330
#define STREET_FAN_FAR		2		//Game cells from a shop's fan in the street to it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::Init(void)
{
	masFans.Init();
	mauiByRoom.Init();
	mauiFirst.Init();
}
void CCityFans::Kill(void)
{
	mauiFirst.Kill();
	mauiByRoom.Kill();
	masFans.Kill();
}
size CCityFans::NumFans(void) const { return masFans.NumElements(); }
SCityFan* CCityFans::Get(size uiFan) { return masFans.Get(uiFan); }
uint32 CCityFans::NumIn(uint16 uiRoom) { return *mauiFirst.Get((size)uiRoom + 1) - *mauiFirst.Get(uiRoom); }
uint32 CCityFans::GetIn(uint16 uiRoom, uint32 uiWhich) { return *mauiByRoom.Get((size)*mauiFirst.Get(uiRoom) + uiWhich); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CBuildingBuilder* pcBuildings)
{
	int32	x;
	int32	y;

	masFans.ReInit();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			AddInWalls(pcRooms, pcBuildings, x, y);
			AddProps(pcGrid, pcRooms, x, y);
		}
	}
	RemoveDucts(pcRooms->NumRooms());
	Finish(pcRooms->NumRooms());
}


//////////////////////////////////////////////////////////////////////////
//
// What puts one on, by the kind of room that it's in.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetFanSwitch(uint8 uiKind, uint8 uiRoomKind)
{
	switch (uiKind)
	{
	case FN_Cooler:
		return FS_InUse;
	case FN_Chiller:
		return FS_Hot;
	case FN_Street:
		return FS_Shop;
	default:
		break;
	}
	switch (uiRoomKind)
	{
	case RK_Bathroom:
	case RK_Washroom:
	case RK_Toilets:
		return FS_Light;
	case RK_Machines:
	case RK_Exchange:
	case RK_Boiler:
	case RK_PlantRoom:
		return FS_Hot;
	case RK_FactoryFloor:
	case RK_Assembly:
	case RK_Foreman:
	case RK_Workshop:
	case RK_PartsStore:
	case RK_Warehouse:
	case RK_Dispatch:
	case RK_Garage:
	case RK_Turbines:
	case RK_ControlRoom:
	case RK_Pumps:
		return (uiKind == FN_Wall) ? FS_Work : FS_Hand;
	default:
		return FS_Hand;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::Add(SCityRoom* psRoom, EFanKind eKind, int32 x, int32 y, int32 iLevel, uint16 uiRoom, int32 iSide)
{
	SCityFan	sFan;

	sFan.uiX = (uint16)x;
	sFan.uiY = (uint16)y;
	sFan.uiLevel = (uint16)iLevel;
	sFan.uiRoom = uiRoom;
	sFan.uiKind = (uint8)eKind;
	sFan.uiSwitch = GetFanSwitch(sFan.uiKind, (psRoom != NULL) ? psRoom->uiKind : (uint8)RK_None);
	sFan.uiSide = (uint8)iSide;
	sFan.uiPad = 0;
	sFan.uiVentX = 0;
	sFan.uiVentY = 0;
	masFans.Add(&sFan);
}


//////////////////////////////////////////////////////////////////////////
//
// One for each storey of a game cell whose walls have one, by whichever of those is seen.
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::AddInWalls(CCityRooms* pcRooms, CBuildingBuilder* pcBuildings, int32 x, int32 y)
{
	SBuildingFeatures	sFeatures;
	SRoomCell*			psCell;
	int32				iStorey;
	int32				iSide;
	int32				i;
	uint16				uiRoom;

	for (iStorey = 0; iStorey < pcBuildings->GetStoreys(x, y); iStorey++)
	{
		if (!pcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures) || (sFeatures.uiPart != BP_Storey) || (sFeatures.uiFront != WF_Fan))
		{
			continue;
		}
		for (i = 0; i < CS_Max; i++)
		{
			iSide = (i + CS_East) % CS_Max;		//Those that are seen from the street first.
			if (((sFeatures.uiWalls & (1 << iSide)) != 0) && ((sFeatures.uiBlank & (1 << iSide)) == 0) && ((sFeatures.uiSide != iSide) || (sFeatures.uiOpening == WO_Window)))
			{
				psCell = pcRooms->GetCell(x, y, iStorey);
				uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
				Add((uiRoom != CITY_NONE) ? pcRooms->GetRoom(uiRoom) : NULL, FN_Wall, x, y, iStorey * LEVELS_IN_STOREY, uiRoom, iSide);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that stand in rooms, on roofs and outside shops.
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::AddProps(CCityGrid* pcGrid, CCityRooms* pcRooms, int32 x, int32 y)
{
	SCityProp*	psProp;
	SRoomCell*	psCell;
	SInt32Vec2	sVent;
	EFanKind	eKind;
	uint16		uiRoom;
	size		uiProps;
	int32		iLevel;
	int32		iStorey;
	int32		i;

	sVent.Init(0, 0);
	for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		iLevel = Greater(psProp->uiLevel - pcGrid->GetGroundLevel(x, y), 0);
		iStorey = iLevel / LEVELS_IN_STOREY;
		uiRoom = CITY_NONE;
		switch (psProp->uiProp)
		{
		case PR_StandingFan:
		case PR_Chiller:
			eKind = (psProp->uiProp == PR_Chiller) ? FN_Chiller : FN_Standing;
			psCell = pcRooms->GetCell(x, y, iStorey);
			uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
			break;
		case PR_AirConditioner:
			eKind = FN_Cooler;
			for (; (iStorey >= 0) && (uiRoom == CITY_NONE); iStorey--)
			{
				psCell = pcRooms->GetCell(x, y, iStorey);
				uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
			}
			break;
		case PR_AirDuct:
			eKind = FN_Duct;
			psCell = pcRooms->GetCell(x, y, iStorey);
			uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
			if ((uiRoom == CITY_NONE) || (pcRooms->GetRoom(uiRoom)->uiKind != RK_Galley) || !FindVent(pcGrid, pcRooms, uiRoom, SInt32Vec2(x, y), &sVent))
			{
				continue;
			}
			break;
		case PR_StreetFan:
			eKind = FN_Street;
			for (i = 1; (i <= CS_Max * STREET_FAN_FAR) && (uiRoom == CITY_NONE); i++)
			{
				psCell = pcRooms->GetCell(x + GetSideStep((ECitySide)(i % CS_Max)).x * ((i + CS_Max - 1) / CS_Max), y + GetSideStep((ECitySide)(i % CS_Max)).y * ((i + CS_Max - 1) / CS_Max), 0);
				uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
			}
			break;
		default:
			continue;
		}
		Add((uiRoom != CITY_NONE) ? pcRooms->GetRoom(uiRoom) : NULL, eKind, x, y, iLevel, uiRoom, CS_Max);
		if (eKind == FN_Duct)
		{
			masFans.Tail()->uiVentX = (uint16)sVent.x;
			masFans.Tail()->uiVentY = (uint16)sVent.y;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The extractor that stands in a room.
//
//////////////////////////////////////////////////////////////////////////
bool FindDuct(CCityGrid* pcGrid, CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2* psDest)
{
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	psRoom = pcRooms->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = pcRooms->GetCell(x, y, psRoom->uiStorey);
			if ((psCell == NULL) || (psCell->uiRoom != uiRoom))
			{
				continue;
			}
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((psProp->uiProp == PR_AirDuct) && ((psProp->uiLevel - pcGrid->GetGroundLevel(x, y)) / LEVELS_IN_STOREY == psRoom->uiStorey))
				{
					psDest->Init(x, y);
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest vent to an extractor that's on the roof of the same building.
//
//////////////////////////////////////////////////////////////////////////
bool FindVent(CCityGrid* pcGrid, CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, SInt32Vec2* psDest)
{
	SCityRoom*	psRoom;
	SCityProp*	psProp;
	size		uiProps;
	int32		iFar;
	int32		iNearest;
	int32		x;
	int32		y;

	psRoom = pcRooms->GetRoom(uiRoom);
	iNearest = INT32_MAX;
	for (y = sDuct.y - DUCT_FAR; y <= sDuct.y + DUCT_FAR; y++)
	{
		for (x = sDuct.x - DUCT_FAR; x <= sDuct.x + DUCT_FAR; x++)
		{
			iFar = abs(x - sDuct.x) + abs(y - sDuct.y);
			if ((iFar >= iNearest) || !pcGrid->IsInside(x, y) || (pcRooms->GetLotAt(x, y) != psRoom->uiLot))
			{
				continue;
			}
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((psProp->uiProp == PR_RoofVent) && (psProp->uiLevel - pcGrid->GetGroundLevel(x, y) > psRoom->uiStorey * LEVELS_IN_STOREY))
				{
					iNearest = iFar;
					psDest->Init(x, y);
				}
			}
		}
	}
	return iNearest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// The duct of a galley with a fan in its wall isn't used, and only stands there.
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::RemoveDucts(size uiRooms)
{
	CArrayTemplate<uint8>	auiWalls;
	SCityFan*				psFan;
	size					ui;

	auiWalls.Init();
	auiWalls.Resize(uiRooms);
	auiWalls.Zero();
	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		psFan = masFans.Get(ui);
		if ((psFan->uiKind == FN_Wall) && (psFan->uiRoom != CITY_NONE))
		{
			*auiWalls.Get(psFan->uiRoom) = 1;
		}
	}
	for (ui = masFans.NumElements(); ui > 0; ui--)
	{
		psFan = masFans.Get(ui - 1);
		if ((psFan->uiKind == FN_Duct) && (*auiWalls.Get(psFan->uiRoom) != 0))
		{
			masFans.RemoveAt(ui - 1);
		}
	}
	auiWalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Counted by their rooms, and put in where each room's come.
//
//////////////////////////////////////////////////////////////////////////
void CCityFans::Finish(size uiRooms)
{
	CArrayTemplate<uint32>	auiNext;
	uint32*					puiNext;
	size					ui;

	mauiFirst.ReInit();
	mauiFirst.AddNum(uiRooms + 1);
	mauiFirst.Zero();
	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		if (masFans.Get(ui)->uiRoom != CITY_NONE)
		{
			(*mauiFirst.Get((size)masFans.Get(ui)->uiRoom + 1))++;
		}
	}
	auiNext.Init();
	*auiNext.Add() = 0;
	for (ui = 1; ui <= uiRooms; ui++)
	{
		*mauiFirst.Get(ui) += *mauiFirst.Get(ui - 1);
		*auiNext.Add() = *mauiFirst.Get(ui);
	}
	mauiByRoom.ReInit();
	mauiByRoom.AddNum(*mauiFirst.Get(uiRooms));
	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		if (masFans.Get(ui)->uiRoom != CITY_NONE)
		{
			puiNext = auiNext.Get(masFans.Get(ui)->uiRoom);
			*mauiByRoom.Get(*puiNext) = (uint32)ui;
			(*puiNext)++;
		}
	}
	auiNext.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Such a one in a game cell at a level, or CITY_FAN_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityFans::Find(uint16 uiX, uint16 uiY, uint8 uiKind, uint16 uiLevel)
{
	SCityFan*	psFan;
	size		uiFirst;
	size		uiEnd;
	size		uiMiddle;

	uiFirst = 0;
	uiEnd = masFans.NumElements();
	while (uiFirst < uiEnd)
	{
		uiMiddle = (uiFirst + uiEnd) / 2;
		psFan = masFans.Get(uiMiddle);
		if ((psFan->uiY < uiY) || ((psFan->uiY == uiY) && (psFan->uiX < uiX)))
		{
			uiFirst = uiMiddle + 1;
		}
		else
		{
			uiEnd = uiMiddle;
		}
	}
	for (; uiFirst < masFans.NumElements(); uiFirst++)
	{
		psFan = masFans.Get(uiFirst);
		if ((psFan->uiX != uiX) || (psFan->uiY != uiY))
		{
			break;
		}
		if ((psFan->uiKind == uiKind) && (psFan->uiLevel == uiLevel))
		{
			return (uint32)uiFirst;
		}
	}
	return CITY_FAN_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFansNow::Init(void)
{
	mpcFans = NULL;
	masNow.Init();
	mauiSaved.Init();
}
void CFansNow::Kill(void)
{
	mauiSaved.Kill();
	masNow.Kill();
	mpcFans = NULL;
}
CCityFans* CFansNow::GetFans(void) { return mpcFans; }
bool CFansNow::IsOn(uint32 uiFan) { return masNow.Get(uiFan)->bOn; }
uint32 CFansNow::GetMoved(uint32 uiFan) { return masNow.Get(uiFan)->uiMoved; }


//////////////////////////////////////////////////////////////////////////
//
// How fast each goes once it's under way, of FAN_ROUND in a tick.
//
//////////////////////////////////////////////////////////////////////////
int32 GetFanFastest(uint32 uiFan, uint8 uiKind)
{
	int32	iFastest;

	iFastest = (uiKind == FN_Wall) ? FAN_FASTEST_WALL : ((uiKind == FN_Cooler) ? FAN_FASTEST_COOLER : FAN_FASTEST_SMALL);
	return iFastest + (int32)((uiFan * 37) % FAN_FASTEST_MORE);
}


//////////////////////////////////////////////////////////////////////////
//
// Those that were on when it was saved have been for long enough to go as fast as they do.
//
//////////////////////////////////////////////////////////////////////////
void CFansNow::Make(CCityFans* pcFans, uint32 uiTick)
{
	SFanNow*	psNow;
	size		ui;
	bool		bSaved;

	mpcFans = pcFans;
	bSaved = mauiSaved.NumElements() == pcFans->NumFans();
	masNow.ReInit();
	for (ui = 0; ui < pcFans->NumFans(); ui++)
	{
		psNow = masNow.Add();
		psNow->bOn = bSaved && (*mauiSaved.Get(ui) != 0);
		psNow->uiMoved = uiTick;
		psNow->uiSpeed = (uint16)(psNow->bOn ? GetFanFastest((uint32)ui, pcFans->Get(ui)->uiKind) : 0);
		psNow->uiAt = (uint32)((ui * 99991) % (FAN_ROUND * FAN_SWEEP));
		psNow->uiPad = 0;
	}
	mauiSaved.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CFansNow::Write(CObjectWriter* pcFile)
{
	size	ui;
	bool	bResult;

	mauiSaved.ReInit();
	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		*mauiSaved.Add() = masNow.Get(ui)->bOn ? 1 : 0;
	}
	bResult = mauiSaved.Write(pcFile);
	mauiSaved.ReInit();
	return bResult;
}
bool CFansNow::Read(CObjectReader* pcFile) { return mauiSaved.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// One that's still speeding up or slowing down goes on from there.
//
//////////////////////////////////////////////////////////////////////////
void CFansNow::Switch(uint32 uiFan, bool bOn, uint32 uiTick)
{
	SFanNow*	psNow;
	int32		iSpeed;
	uint32		uiAt;

	psNow = masNow.Get(uiFan);
	if (psNow->bOn != bOn)
	{
		iSpeed = GetSpeed(uiFan, uiTick);
		uiAt = GetGone(uiFan, uiTick);
		psNow->uiSpeed = (uint16)iSpeed;
		psNow->uiAt = uiAt;
		psNow->uiMoved = uiTick;
		psNow->bOn = bOn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It changes evenly until it's as fast as it goes, or stands still.
//
//////////////////////////////////////////////////////////////////////////
int32 CFansNow::GetSpeed(uint32 uiFan, uint32 uiTick)
{
	SFanNow*	psNow;
	int32		iFastest;
	int32		iTicks;

	psNow = masNow.Get(uiFan);
	iFastest = GetFanFastest(uiFan, mpcFans->Get(uiFan)->uiKind);
	iTicks = (int32)Lesser(uiTick - psNow->uiMoved, (uint32)(FAN_UP + FAN_DOWN));
	return psNow->bOn ? Lesser(psNow->uiSpeed + iFastest * iTicks / FAN_UP, iFastest) : Greater(psNow->uiSpeed - iFastest * iTicks / FAN_DOWN, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// All that it's gone while its speed changed, and since.
//
//////////////////////////////////////////////////////////////////////////
int32 CFansNow::GetTurned(uint32 uiFan, uint32 uiTick) { return (int32)(GetGone(uiFan, uiTick) % FAN_ROUND); }
uint32 CFansNow::GetGone(uint32 uiFan, uint32 uiTick)
{
	SFanNow*	psNow;
	int32		iFastest;
	int32		iTicks;
	int32		iChanges;
	int32		iEnd;
	int64		iGone;

	psNow = masNow.Get(uiFan);
	iFastest = GetFanFastest(uiFan, mpcFans->Get(uiFan)->uiKind);
	iTicks = (int32)(uiTick - psNow->uiMoved);
	iEnd = psNow->bOn ? iFastest : 0;
	iChanges = Lesser(abs(iEnd - (int32)psNow->uiSpeed) * (psNow->bOn ? FAN_UP : FAN_DOWN) / iFastest, iTicks);
	iGone = (int64)psNow->uiSpeed * iChanges + (psNow->bOn ? (int64)iFastest * iChanges * iChanges / (2 * FAN_UP) : -((int64)iFastest * iChanges * iChanges / (2 * FAN_DOWN)));
	iGone += (int64)iEnd * (iTicks - iChanges);
	return (uint32)((psNow->uiAt + iGone) % (FAN_ROUND * FAN_SWEEP));
}


//////////////////////////////////////////////////////////////////////////
//
// It's slowest at either side.
//
//////////////////////////////////////////////////////////////////////////
int32 CFansNow::GetSwing(uint32 uiFan, uint32 uiTick, int32 iSwings)
{
	float32	fAt;

	fAt = sinf((float32)GetGone(uiFan, uiTick) * 6.2831853f / (float32)(FAN_ROUND * FAN_SWEEP));
	return Lesser((int32)((fAt + 1.0f) * 0.5f * (float32)iSwings), iSwings - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CFansNow::NumOn(void)
{
	size	ui;
	size	uiOn;

	uiOn = 0;
	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		uiOn += masNow.Get(ui)->bOn ? 1 : 0;
	}
	return uiOn;
}

