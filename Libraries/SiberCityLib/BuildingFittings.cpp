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
#include "BaseLib/IntegerHelper.h"
#include "BuildingFittings.h"
#include "CityChance.h"
#include "LotPlans.h"
#include "IndoorWays.h"
#include "PropBoxes.h"


#define CRADLE_HEIGHT		22	//With the ropes it hangs by.
#define CRADLE_STOREYS		4
#define CRADLE_CLEAR		2		//Storeys that it goes down at the least, if the wall's that high.
#define SCREEN_STOREYS		4	//The least a building with a screen has.
#define LAW_STAR_UP			3	//The law's star, in the storey over a police station's door.
#define SHOP_SIGN_UP		3	//One shop's own neon, in the storey over its window.
#define DEALER_SIGN_UP		4	//A car in neon, in the storey over the windows.
#define ALLEY_EVERY			6	//Game cells between the places something may cross an alley.


static const SDistrictWalls	gasDistrictWalls[CD_Max] =
{
	{100,	8,		4},		//CD_DenseCommerce
	{100,	6,		16},	//CD_LightCommerce
	{55,	18,		16},	//CD_DenseHousing
	{35,	26,		9},		//CD_LightHousing
	{22,	45,		16},	//CD_LightIndustry
	{8,		55,		9},		//CD_Industry
	{30,	40,		18},	//CD_Slum
};


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The ground has its heights and the shops their
// signs.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcPlan = pcBuildings->GetPlan();
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
	mpsLot = NULL;
	mpsBuilding = NULL;
	mcHanger.Init(this, pcRooms);
	mcWalls.Init(this);
	mcRuns.Init(this);
	mcFans.Init(this);
	mpcRooms = pcRooms;
	mcFloor.Init(pcGrid, pcRooms);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Kill(void)
{
	mcFloor.Kill();
	mpcRooms = NULL;
	mcRuns.Kill();
	mcHanger.Kill();
	mpsBuilding = NULL;
	mpsLot = NULL;
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcPlan = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The largest things first, as whatever comes after goes where there's
// still room.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangAll(void)
{
	size	ui;
	int32	iStorey;
	int32	x;
	int32	y;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		mpsLot = mpcLayout->GetLots()->Get(ui);
		mpsBuilding = mpcPlan->GetBuilding(ui);
		if (mpsBuilding->iUnits == 0)
		{
			continue;
		}
		mcHanger.Start();
		if (mpsBuilding->eKind == BK_Stack)
		{
			FitStack();
			continue;
		}
		HangLawStar();
		HangDealerSigns();
		HangShopSigns(CS_South);
		HangShopSigns(CS_East);
		HangScreen();
		HangTallSign();
		HangFireEscape(CS_South);
		HangFireEscape(CS_East);
		HangCradle();
		HangGalleries();
		PutWorks();
		mcRuns.HangServices();
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				mcWalls.ShapeWall(x, y, CS_South);
				mcWalls.ShapeWall(x, y, CS_East);
				for (iStorey = 0; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
				{
					mcWalls.FitWall(x, y, CS_South, iStorey);
					mcWalls.FitWall(x, y, CS_East, iStorey);
				}
			}
		}
		mcRuns.HangEdges();
	}

	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		Cross(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetLotChance(int32 iWhat)
{
	return GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), iWhat);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsHome(void) { return IsLivedIn(mpsLot->eUse); }
bool CBuildingFittings::IsIndustry(void) { return (mpsLot->eUse == LU_Factory) || (mpsLot->eUse == LU_Warehouse) || (mpsLot->eUse == LU_PowerStation) || (mpsLot->eUse == LU_DataHall); }


//////////////////////////////////////////////////////////////////////////
//
// Of the lot's district.
//
//////////////////////////////////////////////////////////////////////////
const SDistrictWalls* CBuildingFittings::GetDistrictWalls(void) { return &gasDistrictWalls[mpcLayout->GetDistrictOf(mpsLot)]; }


//////////////////////////////////////////////////////////////////////////
//
// How likely this building is to have some neon, of 100: iMost where shops
// and hotels are thickest, less among homes, and nearly none in works.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetNeonChance(int32 iMost)
{
	int32	iPart;

	iPart = GetDistrictWalls()->iNeon;
	switch (mpsLot->eUse)
	{
	case LU_Shops:
	case LU_Hotel:		iPart = Greater(iPart, 60);	break;
	case LU_Offices:	iPart = iPart * 8 / 10;		break;
	case LU_Apartments:	iPart = iPart * 5 / 10;		break;
	case LU_School:
	case LU_Clinic:
	case LU_Police:		iPart = 0;					break;
	default:			iPart = iPart * 3 / 10;		break;
	}
	return iMost * iPart / 100;
}


//////////////////////////////////////////////////////////////////////////
//
// A neon sign or tube in a colour of the street's: each street, all the way
// across the city, has three that it leans to, the first of them most.  Or
// it's one that has gone out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBuildingFittings::GetNeon(const SWallCell* psWall, ENeon eNeon, int32 iWhat) { return GetNeon(psWall->x, psWall->y, psWall->eSide, eNeon, iWhat); }


uint16 CBuildingFittings::GetNeon(int32 x, int32 y, ECitySide eSide, ENeon eNeon, int32 iWhat)
{
	static const uint8	aauiStreets[8][3] = {{0, 1, 2}, {1, 0, 5}, {2, 1, 0}, {4, 5, 0}, {1, 3, 2}, {0, 4, 2}, {5, 1, 4}, {3, 0, 1}};
	SInt32Vec2			sStep;
	SInt32Vec2			sPlace;
	SLayoutRoad*		psRoad;
	int32				iStreet;
	int32				iChance;
	int32				i;

	sStep = GetSideStep(eSide);
	sPlace.Init(x, y);
	iStreet = mpsLot->uiBlock;
	for (i = 1; i < 8; i++)
	{
		sPlace.Init(x + sStep.x * i, y + sStep.y * i);
		if (!mpcLayout->IsInside(sPlace.x, sPlace.y))
		{
			break;
		}
		if (mpcLayout->GetCell(sPlace.x, sPlace.y)->uiRoad != CITY_NONE)
		{
			psRoad = mpcLayout->GetRoads()->Get(mpcLayout->GetCell(sPlace.x, sPlace.y)->uiRoad);
			iStreet = psRoad->bAlongX ? psRoad->cRect.GetTop() * 2 : psRoad->cRect.GetLeft() * 2 + 1;
			break;
		}
	}
	iChance = GetLotChance(iWhat);
	if (GetChance(x, y, CH_DeadSign + eNeon) < GetDistrictWalls()->iDead)
	{
		switch (eNeon)
		{
		case NE_Bowl:
		case NE_Glass:		return PR_DeadBowl;
		case NE_Words:
		case NE_MoreWords:	return PR_DeadWords;
		case NE_Arrow:		return PR_DeadArrow;
		case NE_BladeWords:
		case NE_BladeBowl:	return PR_DeadBladeWords;
		case NE_BladeBars:
		case NE_BladeLong:	return PR_DeadBladeBars;
		default:			break;
		}
	}
	return (uint16)(PR_NeonBowlPink + eNeon * NEON_COLOURS + aauiStreets[GetChance(iStreet, 7, CH_NeonStreet) % 8][(iChance < 50) ? 0 : ((iChance < 82) ? 1 : 2)]);
}


//////////////////////////////////////////////////////////////////////////
//
// For whoever washes the windows, or was mending something, on ropes from
// the top of a high wall that has nothing hung on it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangCradle(void)
{
	ECitySide	eSide;

	if (IsIndustry() || (mpsLot->iStoreys < CRADLE_STOREYS) || (GetLotChance(CH_Cradle) >= 40))
	{
		return;
	}
	eSide = (GetLotChance(CH_CradleSide) < 50) ? CS_South : CS_East;
	if (!HangCradle(eSide))
	{
		HangCradle((eSide == CS_South) ? CS_East : CS_South);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same on one of its sides, if there's a wall there for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangCradle(ECitySide eSide)
{
	int32	iStoreys;
	int32	iPlaces;
	int32	iPlace;
	int32	x;
	int32	y;

	iPlace = 1 + GetLotChance(CH_CradlePlace) % ((eSide == CS_South) ? mpsLot->cRect.GetWidth() : mpsLot->cRect.GetHeight());
	iPlaces = 0;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iStoreys = mpcPlan->GetStoreys(x, y);
			if ((iStoreys >= CRADLE_STOREYS) && mcHanger.IsWall(x, y, eSide, iStoreys - 1) && mcHanger.IsWall(x, y, eSide, iStoreys - 2) &&
				mcHanger.IsClearWall(x, y, eSide, Greater(1, iStoreys - 2 - CRADLE_CLEAR)))
			{
				iPlaces++;
				if ((iPlaces >= iPlace) && mcHanger.Hang(x, y, eSide, iStoreys - 2, 2 * STOREY_HEIGHT - CRADLE_HEIGHT, PR_WallCradle))
				{
					mcHanger.SetCradle(x, y, eSide);
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Along every storey over the ground of the walls round a court.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangGalleries(void)
{
	SInt32Vec2	sBeside;
	ECitySide	eSide;
	int32		iStorey;
	int32		iPass;
	int32		x;
	int32		y;

	if (mpsBuilding->eKind != BK_Court)
	{
		return;
	}

	//Where two walls meet it goes round the corner.
	for (iPass = 0; iPass < 3; iPass++)
	{
		eSide = (iPass == 2) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				sBeside = GetBeside(x, y, eSide);
				if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || (mpcLayout->GetCell(sBeside.x, sBeside.y)->uiLot != mpcLayout->GetCell(x, y)->uiLot))
				{
					continue;
				}
				for (iStorey = 1; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
				{
					if (mcHanger.IsWall(x, y, eSide, iStorey) && ((iPass > 0) || (mpcPlan->IsBuilt(sBeside.x - 1, sBeside.y, iStorey) && (mpcLayout->GetCell(sBeside.x - 1, sBeside.y)->uiLot == mpcLayout->GetCell(x, y)->uiLot))))
					{
						mcHanger.Hang(x, y, eSide, iStorey, 0, (iPass == 0) ? PR_GalleryCorner : PR_Gallery);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One down the side walls of what's higher than a storey, from its top to the ground, at a place along the wall that's the same for every storey.
// Of the places there's room for it, it's where it has a flight to the ground, and then where most storeys have a door to it.  Where they're as good as
// each other it's by chance.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangFireEscape(ECitySide eSide)
{
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SInt32Vec2					sPlace;
	SInt32Vec2					sBest;
	size						uiFirst;
	size						ui;
	int32						iWorth;
	int32						iBest;
	int32						x;
	int32						y;

	if (((mpsLot->eFront == eSide) && (mpsBuilding->eKind != BK_Court)) || (GetLotChance(CH_FireEscape + eSide) >= 75) || (mpsBuilding->eKind == BK_Capsules) || (mpsBuilding->eKind == BK_MachineHall))
	{
		return;
	}

	asPlaces.Init();
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			if ((mpcPlan->GetStoreys(x, y) >= 2) && mcHanger.IsWallAbove(x, y, eSide))
			{
				sPlace.Init(x, y);
				asPlaces.Add(&sPlace);
			}
		}
	}
	iBest = 0;
	uiFirst = asPlaces.NumElements() * (30 + GetLotChance(CH_FireEscapePlace) % 40) / 100;
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		sPlace = *asPlaces.Get((uiFirst + ui) % asPlaces.NumElements());
		iWorth = GetEscapeWorth(sPlace.x, sPlace.y, eSide);
		if (iWorth > iBest)
		{
			iBest = iWorth;
			sBest = sPlace;
		}
	}
	if (iBest > 0)
	{
		PutFireEscape(sBest.x, sBest.y, eSide);
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// 0 if there isn't room for one.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetEscapeWorth(int32 x, int32 y, ECitySide eSide)
{
	int32	iStoreys;
	int32	iStorey;
	int32	iWorth;

	iStoreys = mpcPlan->GetStoreys(x, y);
	for (iStorey = 1; iStorey < iStoreys; iStorey++)
	{
		if (!mcHanger.CanHang(x, y, eSide, iStorey, 0, (iStorey == iStoreys - 1) ? PR_FireEscapeTop : PR_FireEscape))
		{
			return 0;
		}
	}
	iWorth = 1 + (HasRoomForFlight(x, y, eSide) ? CITY_LEVELS_MAX : 0);
	for (iStorey = 1; iStorey < iStoreys; iStorey++)
	{
		iWorth += CanHaveEscapeDoor(x, y, eSide, iStorey) ? 1 : 0;
	}
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one can come down to the ground: that's a yard or an alley as high as the floor inside, and people can still get by it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HasRoomForFlight(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sFoot;
	SInt32Vec2	sBeyond;
	SInt32Vec2	sBefore;

	sFoot = GetBeside(x, y, eSide);
	sBeyond = GetBeside(sFoot.x, sFoot.y, eSide);
	sBefore = GetBeside(sFoot.x, sFoot.y, (ECitySide)((eSide + 1) & 3));		//Its first step is at that side.
	if (!mpcLayout->IsInside(sBeyond.x, sBeyond.y) || !mpcLayout->IsInside(sBefore.x, sBefore.y) || mpcPlan->IsBuilt(sBefore.x, sBefore.y, 0) || ((mpcLayout->GetGround(sFoot.x, sFoot.y) != CG_Alley) && (mpcLayout->GetGround(sFoot.x, sFoot.y) != CG_Lot)) || mpcPlan->IsBuilt(sBeyond.x, sBeyond.y, 0))
	{
		return false;
	}
	return (mpcGrid->GetGroundHeight(sFoot.x, sFoot.y) == mpcGrid->GetStoreyHeight(x, y, 0)) && mpcBuildings->CanMakeSolid(x, y, eSide, 0) && mcHanger.CanHang(x, y, eSide, 0, PROP_FOOT, PR_FireEscapeFoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there might be a door out to one in place of a window: into a room that isn't a cell, where nothing's in the way of it.  A game cell has one
// at most, so the other side of a corner that has one can't.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::CanHaveEscapeDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SBuildingFeatures	sFeatures;
	uint16				uiRoom;
	uint8				uiKind;

	uiRoom = mpcRooms->GetRoomAt(x, y, iStorey);
	if ((uiRoom == CITY_NONE) || !mpcBuildings->CanMakeSolid(x, y, eSide, iStorey) || !mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures) || (sFeatures.uiOpening == WO_Door) || ((sFeatures.uiBlank & (1 << eSide)) != 0))
	{
		return false;
	}
	uiKind = mpcRooms->GetRoom(uiRoom)->uiKind;
	if (IsCellKind(uiKind) || (uiKind == RK_Vault) || (uiKind == RK_Evidence) || (uiKind == RK_Bathroom) || (uiKind == RK_Toilets) || (uiKind == RK_Washroom))
	{
		return false;
	}
	mcFloor.Load(uiRoom);
	if (mcFloor.NumDoors() == 0)
	{
		return false;
	}
	mcFloor.Reach(mcFloor.GetDoor(0));
	return mcFloor.IsReached(GetBesideWall(SInt32Vec2(x, y), eSide, -2));
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's no room for a flight to the ground its lowest platform has a ladder under it that ends over the heads of those who walk by, if there's room for that.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::PutFireEscape(int32 x, int32 y, ECitySide eSide)
{
	int32	iStoreys;
	int32	iStorey;
	bool	bFlight;

	bFlight = HasRoomForFlight(x, y, eSide);
	iStoreys = mpcPlan->GetStoreys(x, y);
	for (iStorey = 1; iStorey < iStoreys; iStorey++)
	{
		if (CanHaveEscapeDoor(x, y, eSide, iStorey))
		{
			mpcBuildings->PutDoor(x, y, eSide, iStorey);
		}
		mcHanger.Hang(x, y, eSide, iStorey, 0, (iStorey == iStoreys - 1) ? PR_FireEscapeTop : PR_FireEscape);
	}
	if (bFlight)
	{
		mcHanger.Hang(x, y, eSide, 0, PROP_FOOT, PR_FireEscapeFoot);
	}
	else
	{
		mcHanger.Hang(x, y, eSide, 0, STOREY_HEIGHT - mpcGrid->GetPropTable()->Get(PR_DropLadder)->iHeight, PR_DropLadder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With a door out to it where there was a window.  False if there can't be one, or there's no room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangBalcony(int32 x, int32 y, ECitySide eSide, int32 iStorey, uint16 uiProp)
{
	if (!mcHanger.CanHang(x, y, eSide, iStorey, 0, uiProp) || !CanHaveEscapeDoor(x, y, eSide, iStorey))
	{
		return false;
	}
	mpcBuildings->PutDoor(x, y, eSide, iStorey);
	return mcHanger.Hang(x, y, eSide, iStorey, 0, uiProp);
}


//////////////////////////////////////////////////////////////////////////
//
// A sign higher than a storey at the end of the front: a hotel's, a corner
// building's, a market's, and a few others'.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangTallSign(void)
{
	SInt32Vec2	sNext;
	ECitySide	eSide;
	int32		x;
	int32		y;

	if ((mpsLot->eUse != LU_Hotel) && (mpsBuilding->eKind != BK_Corner) && (mpsBuilding->eKind != BK_MarketHall) && ((GetLotChance(CH_TallSign) >= 70) || ((mpsLot->eUse != LU_Offices) && (mpsLot->eUse != LU_Shops))))
	{
		return;
	}
	eSide = IsSeenSide(mpsLot->eFront) ? mpsLot->eFront : ((GetLotChance(CH_TallSignSide) < 50) ? CS_East : CS_South);
	for (y = mpsLot->cRect.GetBottom() - 1; y >= mpsLot->cRect.GetTop(); y--)
	{
		for (x = mpsLot->cRect.GetRight() - 1; x >= mpsLot->cRect.GetLeft(); x--)
		{
			sNext = GetBeside(x, y, GetAlongSeen(eSide));
			if (mcHanger.IsWall(x, y, eSide, 1) && mcHanger.IsWall(x, y, eSide, 2) && !mpcPlan->IsBuilt(sNext.x, sNext.y, 1) &&
				mcHanger.Hang(x, y, eSide, 1, 4, (GetLotChance(CH_TallSignNeon) < 65) ? GetNeon(x, y, eSide, (ENeon)(NE_BladeLong + GetLotChance(CH_TallSignKind) % NEON_LONG), CH_TallSignColour) : (uint16)(PR_TallSign + GetLotChance(CH_TallSignKind) % PROP_TALL_SIGNS)))
			{
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a police station's main door, on wall that's kept blank for it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangLawStar(void)
{
	SInt32Vec2	sPlace;

	if ((mpsLot->eUse == LU_Police) && IsSeenSide(mpsLot->eFront))
	{
		sPlace = mpcPlan->GetWallPlace(mpsLot, mpsBuilding->asUnits[0].iDoorAlong);
		mcHanger.Hang(sPlace.x, sPlace.y, mpsLot->eFront, 1, LAW_STAR_UP, PR_LawStar);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A car in neon over a car dealer's windows, on each side that's seen.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangDealerSigns(void)
{
	uint16	uiProp;

	if ((mpsBuilding->eKind == BK_Showroom) && (mpsLot->eDealer != DL_Scooters))
	{
		uiProp = (uint16)((mpsLot->eDealer == DL_Cheap) ? PR_NeonOldCar : PR_NeonCar);
		HangDealerSign(CS_South, uiProp);
		HangDealerSign(CS_East, uiProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As near the middle of that side as there's a flat wall for both halves of it.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangDealerSign(ECitySide eSide, uint16 uiProp)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sBest;
	uint16		uiFirst;
	uint16		uiSecond;
	uint8		uiTurn;
	int32		iFar;
	int32		iBest;
	int32		x;
	int32		y;

	uiTurn = (uint8)GetOppositeSide(eSide);
	sStep.Init(IsAlongX(eSide) ? 0 : 1, IsAlongX(eSide) ? 1 : 0);
	uiFirst = GetThingPart(uiProp, uiTurn, 0, 0);
	uiSecond = GetThingPart(uiProp, uiTurn, sStep.x, sStep.y);
	iBest = INT32_MAX;
	sBest.Init(0, 0);
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iFar = IsAlongX(eSide) ? abs(y * 2 + 2 - mpsLot->cRect.GetTop() - mpsLot->cRect.GetBottom()) : abs(x * 2 + 2 - mpsLot->cRect.GetLeft() - mpsLot->cRect.GetRight());
			if ((iFar < iBest) && mcHanger.IsWall(x, y, eSide, 1) && mcHanger.IsWall(x + sStep.x, y + sStep.y, eSide, 1) && mcHanger.CanHang(x, y, eSide, 1, DEALER_SIGN_UP, uiFirst) && mcHanger.CanHang(x + sStep.x, y + sStep.y, eSide, 1, DEALER_SIGN_UP, uiSecond))
			{
				iBest = iFar;
				sBest.Init(x, y);
			}
		}
	}
	return (iBest != INT32_MAX) && mcHanger.Hang(sBest.x, sBest.y, eSide, 1, DEALER_SIGN_UP, uiFirst) && mcHanger.Hang(sBest.x + sStep.x, sBest.y + sStep.y, eSide, 1, DEALER_SIGN_UP, uiSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// A supermarket's trolley or a toy shop's robot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBuildingFittings::GetShopSign(int32 x, int32 y, int32 iStorey)
{
	uint16	uiRoom;

	uiRoom = mpcRooms->GetRoomAt(x, y, iStorey);
	if (uiRoom == CITY_NONE)
	{
		return PR_Max;
	}
	switch (mpcRooms->GetRoom(uiRoom)->uiKind)
	{
	case RK_Supermarket:	return PR_NeonTrolley;
	case RK_ToyShop:		return PR_NeonRobot;
	default:				return PR_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells of a wall on the street are one shop's from there on, or 0 if none of them has a shop's window or it starts before there.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetShopFront(int32 x, int32 y, ECitySide eSide, SInt32Vec2 sStep)
{
	SBuildingFeatures	sFeatures;
	uint16				uiRoom;
	int32				iLong;
	bool				bWindow;

	uiRoom = mpcRooms->GetRoomAt(x, y, 0);
	if (mcHanger.IsWall(x - sStep.x, y - sStep.y, eSide, 0) && (mpcRooms->GetRoomAt(x - sStep.x, y - sStep.y, 0) == uiRoom))
	{
		return 0;
	}
	bWindow = false;
	for (iLong = 0; mcHanger.IsWall(x, y, eSide, 0) && (mpcRooms->GetRoomAt(x, y, 0) == uiRoom); iLong++)
	{
		bWindow = bWindow || (mpcBuildings->GetFeatures(x, y, 0, &sFeatures) && (sFeatures.uiOpening == WO_Shop) && (sFeatures.uiSide == eSide));
		x += sStep.x;
		y += sStep.y;
	}
	return bWindow ? iLong : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Over the front of each shop that has a sign of its own, as near the middle as there's room.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangShopSigns(ECitySide eSide)
{
	SInt32Vec2	sStep;
	uint16		uiProp;
	int32		iLong;
	int32		iAt;
	int32		i;
	int32		x;
	int32		y;

	sStep.Init(IsAlongX(eSide) ? 0 : 1, IsAlongX(eSide) ? 1 : 0);
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			uiProp = GetShopSign(x, y, 0);
			iLong = (uiProp != PR_Max) ? GetShopFront(x, y, eSide, sStep) : 0;
			for (i = 0; i <= iLong; i++)
			{
				iAt = iLong / 2 + (((i & 1) != 0) ? -(i + 1) / 2 : i / 2);
				if ((iAt >= 0) && (iAt < iLong) && mcHanger.Hang(x + sStep.x * iAt, y + sStep.y * iAt, eSide, 1, SHOP_SIGN_UP, uiProp))
				{
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two halves side by side, high on a wall that's flat for all of it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangScreen(void)
{
	SInt32Vec2	sNext;
	ECitySide	eSide;
	uint16		uiProp;
	uint16		uiHere;
	uint16		uiThere;
	int32		iStorey;
	int32		iPass;
	int32		x;
	int32		y;

	if ((mpsLot->iStoreys < SCREEN_STOREYS) || ((mpsLot->iStoreys < 6) && (GetLotChance(CH_Screen) >= 55)) || (mpsBuilding->eKind == BK_Capsules) || (mpsLot->eUse == LU_School))
	{
		return;
	}
	uiProp = (uint16)(PR_BigScreen + GetLotChance(CH_ScreenShow) % SCREEN_SHOWS * 2);
	for (iPass = 0; iPass < 2; iPass++)
	{
		eSide = ((iPass == 0) == (GetLotChance(CH_ScreenSide) < 50)) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop() + 1; y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft() + 1; x < mpsLot->cRect.GetRight(); x++)
			{
				//The half to the left, seen from outside, is this one's to the south and the next one's to the east.
				sNext = GetBeside(x, y, GetAlongSeen(eSide));
				iStorey = Lesser(mpcPlan->GetStoreys(x, y), mpcPlan->GetStoreys(sNext.x, sNext.y)) - 2;
				if ((iStorey > 0) && mcHanger.IsWall(x, y, eSide, iStorey) && mcHanger.IsWall(sNext.x, sNext.y, eSide, iStorey) && mcHanger.IsWall(x, y, eSide, iStorey + 1) && mcHanger.IsWall(sNext.x, sNext.y, eSide, iStorey + 1) &&
					(mpcLayout->GetCell(sNext.x, sNext.y)->uiLot == mpcLayout->GetCell(x, y)->uiLot))
				{
					uiHere = (uint16)(uiProp + ((eSide == CS_South) ? 0 : 1));
					uiThere = (uint16)(uiProp + ((eSide == CS_South) ? 1 : 0));
					if (mcHanger.CanHang(x, y, eSide, iStorey, 6, uiHere) && mcHanger.CanHang(sNext.x, sNext.y, eSide, iStorey, 6, uiThere))		//Never one without the other.
					{
						mcHanger.Hang(x, y, eSide, iStorey, 6, uiHere);
						mcHanger.Hang(sNext.x, sNext.y, eSide, iStorey, 6, uiThere);
						return;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Industry's chimneys on its roofs, and tanks on its open ground.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::PutWorks(void)
{
	SBuildingFeatures	sFeatures;
	int32				iChimneys;
	int32				iTanks;
	int32				iChance;
	int32				iHeight;
	int32				iHalf;			//A chimney is two of them.
	int32				x;
	int32				y;

	if (!IsIndustry() || (mpsLot->eUse == LU_DataHall))
	{
		return;
	}
	iChimneys = (mpsLot->eUse == LU_PowerStation) ? 3 : ((mpsLot->eUse == LU_Factory) ? 1 + GetLotChance(CH_Chimneys) % 2 : 0);
	iHalf = mpcGrid->GetPropTable()->Get(PR_Chimney)->iHeight;
	iTanks = 1 + GetLotChance(CH_Tanks) % 3;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iChance = GetChance(x, y, CH_WorksThing);
			if ((mpcPlan->GetStoreys(x, y) > 0) && (iChimneys > 0) && (iChance < 8))
			{
				mpcBuildings->GetFeatures(x, y, mpcPlan->GetStoreys(x, y) * LEVELS_IN_STOREY, &sFeatures);
				iHeight = mpcGrid->GetStoreyHeight(x, y, mpcPlan->GetStoreys(x, y)) + 2;
				if ((sFeatures.uiWalls == 0) && (sFeatures.uiStyle != BS_WorksPanels) && !IsPitchedRoof(sFeatures.uiThing) && mcPlacer.CanPut(x, y, iHeight, PR_Chimney, CS_North) && mcPlacer.CanPut(x, y, iHeight + iHalf, PR_Chimney, CS_North))
				{
					mcPlacer.Put(x, y, iHeight, PR_Chimney, CS_North);
					mcPlacer.Put(x, y, iHeight + iHalf, PR_Chimney, CS_North);
					iChimneys--;
				}
			}
			else if ((mpcPlan->GetStoreys(x, y) == 0) && (iTanks > 0) && (iChance < 12) && !mpcPlan->IsWay(x, y))
			{
				iTanks -= mcPlacer.Put(x, y, mpcGrid->GetGroundHeight(x, y) + 2, PR_Tank, CS_North) ? 1 : 0;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cables and lamps over an alley, where nobody walks over it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Cross(size uiRoad)
{
	SLayoutRoad*	psRoad;
	int32			iLength;
	int32			iAlong;
	int32			iChance;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	if (IsSlumAlley(psRoad))
	{
		CrossSlum(uiRoad);
		return;
	}
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	for (iAlong = 2; (psRoad->eKind == CG_Alley) && (iAlong < iLength - 2); iAlong += ALLEY_EVERY)
	{
		iChance = GetChance((int32)uiRoad, iAlong, CH_OverRoad);
		if ((iChance >= 35) && (iChance < 90))
		{
			CrossAt(psRoad, iAlong, 1, 8, PR_CablesAcross);
			CrossAt(psRoad, iAlong + 1 + iChance % 3, 1, 2 + iChance % 4, (iChance < 72) ? PR_LampsAcross : PR_CablesAcross);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the building on one side of a road to the one on the other, if both
// have a wall there that high and nothing is between them.  uiFirst is what's
// in the first game cell of it, if that isn't PR_Max.  False if there's no
// room for all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp, uint16 uiFirst)
{
	SInt32Vec2	sPlace;
	uint16		uiCell;
	uint8		uiTurn;
	int32		iWidth;
	int32		iHeight;
	int32		iAcross;
	int32		iPass;

	iWidth = GetBreadth(&psRoad->cRect, psRoad->bAlongX);
	uiTurn = psRoad->bAlongX ? CS_East : CS_North;
	iHeight = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (iAcross = -1; iAcross <= iWidth; iAcross++)
		{
			sPlace = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, iAcross);
			uiCell = ((iAcross == 0) && (uiFirst != PR_Max)) ? uiFirst : uiProp;
			if ((iAcross < 0) || (iAcross == iWidth))
			{
				if (!mpcPlan->IsBuilt(sPlace.x, sPlace.y, iStorey))
				{
					return false;
				}
				iHeight = (iAcross < 0) ? mpcGrid->GetStoreyHeight(sPlace.x, sPlace.y, iStorey) + iUp : iHeight;
				if (Absolute(mpcGrid->GetStoreyHeight(sPlace.x, sPlace.y, iStorey) + iUp - iHeight) > 2)
				{
					return false;
				}
			}
			else if (iPass == 0)
			{
				if (mcHanger.IsOnCrossing(sPlace.x, sPlace.y, iHeight, uiCell) || !mcPlacer.CanPut(sPlace.x, sPlace.y, iHeight, uiCell, uiTurn))
				{
					return false;
				}
			}
			else
			{
				mcPlacer.Put(sPlace.x, sPlace.y, iHeight, uiCell, uiTurn);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityLayout* CBuildingFittings::GetLayout(void) { return mpcLayout; }
CBuildingBuilder* CBuildingFittings::GetBuildings(void) { return mpcBuildings; }
CBuildingPlan* CBuildingFittings::GetPlan(void) { return mpcPlan; }
CCityGrid* CBuildingFittings::GetGrid(void) { return mpcGrid; }
CPropPlacer* CBuildingFittings::GetPlacer(void) { return &mcPlacer; }
CWallHanger* CBuildingFittings::GetHanger(void) { return &mcHanger; }
CWallFittings* CBuildingFittings::GetWalls(void) { return &mcWalls; }
CFanFittings* CBuildingFittings::GetFans(void) { return &mcFans; }
SLayoutLot* CBuildingFittings::GetLot(void) { return mpsLot; }
SLotBuilding* CBuildingFittings::GetBuilding(void) { return mpsBuilding; }


