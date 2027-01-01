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
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "TableRows.h"
#include "OutdoorSpots.h"
#include "Playthings.h"
#include "CityUnits.h"


#define THING_REACH		3		//Fine cells before it that someone can use it from.
#define PLAY_AMOUNT		60		//Of the boredom of whoever plays on something.
#define TEND_AMOUNT		45		//Of the boredom of whoever sees to a plant.
#define SUBWAY_NEAR		10		//Game cells each way.
#define QUARTERS		4		//In a fine cell.
#define CELL_QUARTERS	(PATTERN_SIZE * QUARTERS)
#define STALL_IN		26		//Quarters of a fine cell from the end that whoever serves gets in by.


static const SOutdoorKind	gasOutdoorKinds[] =
{
//	 Prop					Use			Task					Need		Amount	At			Places	Apart	Out	High	Upper	Back	Table
	{{PR_ParkBench,			SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		AT_Here,	2,		6,		8,	0,		0},		2,		false},
	{{PR_StreetBench,		SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		AT_Here,	2,		6,		8,	0,		0},		0,		false},
	{{PR_CafeUmbrella,		SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		AT_Here,	2,		11,		0,	0,		0},		0,		false},	//A chair on each side of it.
	{{PR_VendingMachine,	SU_Stand,	PTA_EatFromMachine,		CN_Hunger,	110,	AT_Here,	1,		0,		0,	0,		0},		0,		false},
	{{PR_AlleyTap,			SU_Stand,	PTA_WashDressed,		CN_Dirt,	110,	AT_Here,	1,		0,		0,	0,		0},		0,		false},
	{{PR_AlleyToilet,		SU_In,		PTA_Toilet,				CN_Toilet,	240,	AT_Here,	1,		0,		0,	0,		0},		0,		false},
	{{PR_PhoneBooth,		SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Phone,	1,		0,		0,	0,		0},		0,		false},
	{{PR_EmergencyPhone,	SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Phone,	1,		0,		0,	0,		0},		0,		false},
	{{PR_WeightsBench,		SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_PrisonYard,	1,	0,		0,	0,		0},		0,		false},
	{{PR_HoldingBench,		SU_Sit,		BEHAVIOUR_NONE,			0,			0,		PAT_PrisonYard,	2,	6,		6,	0,		0},		0,		false},
	{{PR_PicnicTable,		SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		AT_Here,	2,		6,		1,	0,		0},		2,		true},
	{{PR_PicnicTable,		SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		AT_Here,	2,		6,		1,	0,		0},		0,		true},		//And across from them.
	{{PR_ChessTable,		SU_Sit,		PTA_PlayChess,			CN_Fun,		60,		AT_Here,	1,		0,		4,	0,		0},		1,		true},		//Two seats, or none (Find).
	{{PR_ChessTable,		SU_Sit,		PTA_PlayChess,			CN_Fun,		60,		AT_Here,	1,		0,		4,	0,		0},		3,		true},
	{{PR_Bin,				SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Bins,	1,		0,		0,	0,		0},		0,		false},
	{{PR_Bin2,				SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Bins,	1,		0,		0,	0,		0},		0,		false},
	{{PR_Bin3,				SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Bins,	1,		0,		0,	0,		0},		0,		false},
	{{PR_ParkBin,			SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Bins,	1,		0,		0,	0,		0},		0,		false},
	{{PR_StreetBins,		SU_Stand,	BEHAVIOUR_NONE,			0,			0,		PAT_Bins,	1,		0,		0,	0,		0},		0,		false},
};


//Those with stools are sat at.
static const SStallKind		gasStallKinds[] =
{
//	 Prop				Long	Amount	Serves					Eat
	{PR_FoodStall,		64,		150,	{32, 10, 0, SU_In},		{{12, 34, 0, SU_Stand}, {32, 34, 0, SU_Stand}, {52, 34, 0, SU_Stand}}},
	{PR_NoodleBar,		64,		165,	{32, 10, 0, SU_In},		{{12, 26, 4, SU_Sit}, {38, 26, 4, SU_Sit}, {52, 34, 0, SU_Stand}}},
	{PR_DumplingBar,	64,		160,	{32, 10, 0, SU_In},		{{10, 28, 4, SU_Sit}, {34, 28, 4, SU_Sit}, {52, 34, 0, SU_Stand}}},
	{PR_TeaCart,		32,		110,	{16, 3, 0, SU_In},		{{6, 28, 4, SU_Sit}, {26, 28, 4, SU_Sit}, {0, 0, 0, SU_Floor}}},
};


//Whoever sells tickets is at its counter, where they're seen through a window beside its corner's post.
static const SStallKind		gsBoothKind = {PR_TicketBooth, CELL_QUARTERS, 0, {CELL_QUARTERS / 2, CELL_QUARTERS * 3 / 4, 0, SU_In}, {{0, 0, 0, SU_Floor}, {0, 0, 0, SU_Floor}, {0, 0, 0, SU_Floor}}};


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Init(CCityGrid* pcGrid, CFootPaths* pcPaths)
{
	mpcGrid = pcGrid;
	mpcPaths = pcPaths;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Kill(void)
{
	mpcGrid = NULL;
	mpcPaths = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds those of each such thing on the ground that can be walked up to, and isn't in a room.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Find(CArrayTemplate<SRoomSpot>* pasDest)
{
	SCityProp*	psProp;
	SInt32Vec3	sCorner;
	uint16		uiProp;
	size		uiBefore;
	size		uiProps;
	size		ui;
	int32		x;
	int32		y;

	for (y = 0; y < mpcGrid->GetDepth(); y++)
	{
		for (x = 0; x < mpcGrid->GetWidth(); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				uiProp = GetPlainProp(psProp->uiProp);
				sCorner = mpcGrid->GetPropPlace(x, y, psProp);
				uiBefore = pasDest->NumElements();
				for (ui = 0; ui < NUM_ROWS(gasOutdoorKinds); ui++)
				{
					if ((gasOutdoorKinds[ui].sKind.uiProp == uiProp) && (sCorner.z < mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE))
					{
						AddThing(pasDest, &gasOutdoorKinds[ui], GetPropTurn(psProp), sCorner);
					}
				}
				if ((uiProp == PR_ChessTable) && (pasDest->NumElements() == uiBefore + 1))
				{
					pasDest->RemoveTail();		//Nobody plays alone.
				}
				if (IsTended(uiProp) && (sCorner.z < mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE))
				{
					AddPlant(pasDest, uiProp, GetPropTurn(psProp), sCorner);
				}
				if ((FindPlaything(uiProp) != NULL) && (sCorner.z < mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE))
				{
					AddPlaything(pasDest, FindPlaything(uiProp), GetPropTurn(psProp), SInt32Vec3(x * PATTERN_SIZE, y * PATTERN_SIZE, sCorner.z));
				}
				if (uiProp == PR_TicketBooth)
				{
					AddBooth(pasDest, GetPropTurn(psProp), SInt32Vec3(x * PATTERN_SIZE, y * PATTERN_SIZE, sCorner.z));
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of each food stall that somebody can serve at and somebody eat at: where whoever serves does it, and then where
// people eat.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::FindStalls(CArrayTemplate<SRoomSpot>* pasDest)
{
	const SPropShape*	psShape;
	SCityProp*			psProp;
	SInt32Vec3			sHome;
	size				uiProps;
	size				ui;
	uint8				uiTurn;
	int32				x;
	int32				y;

	for (y = 0; y < mpcGrid->GetDepth(); y++)
	{
		for (x = 0; x < mpcGrid->GetWidth(); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				for (ui = 0; ui < sizeof(gasStallKinds) / sizeof(SStallKind); ui++)
				{
					sHome = mpcGrid->GetPropPlace(x, y, psProp);
					if ((gasStallKinds[ui].uiProp == GetPlainProp(psProp->uiProp)) && (sHome.z < mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE))
					{
						uiTurn = GetPropTurn(psProp);
						psShape = mpcGrid->GetPropTable()->Get(psProp->uiProp);
						sHome.Init(sHome.x - psShape->asHomes[uiTurn].x, sHome.y - psShape->asHomes[uiTurn].y, sHome.z);
						AddStall(pasDest, &gasStallKinds[ui], uiTurn, sHome);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a way down to the subway within a short walk.
//
//////////////////////////////////////////////////////////////////////////
bool COutdoorSpots::IsNearSubway(SInt32Vec2 sCell)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	for (y = Greater(sCell.y - SUBWAY_NEAR, 0); y <= Lesser(sCell.y + SUBWAY_NEAR, mpcGrid->GetDepth() - 1); y++)
	{
		for (x = Greater(sCell.x - SUBWAY_NEAR, 0); x <= Lesser(sCell.x + SUBWAY_NEAR, mpcGrid->GetWidth() - 1); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiProp == PR_SubwayEntrance)
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A place at a thing in WALK_UNITS: sHome is the corner of its first game cell in fine cells, and iAlong and iOut are quarters of
// one from its left and its back when its back's to the north.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 GetAtStall(SInt32Vec3 sHome, uint8 uiTurn, int32 iAlong, int32 iOut, int32 iHigh)
{
	SInt32Vec2	sAt;

	switch (uiTurn)
	{
	case CS_North:	sAt.Init(iAlong, iOut);										break;
	case CS_East:	sAt.Init(CELL_QUARTERS - iOut, iAlong);						break;
	case CS_South:	sAt.Init(CELL_QUARTERS - iAlong, CELL_QUARTERS - iOut);		break;
	default:		sAt.Init(iOut, CELL_QUARTERS - iAlong);						break;
	}
	return SInt32Vec3(sHome.x * WALK_UNITS + sAt.x * WALK_UNITS / QUARTERS, sHome.y * WALK_UNITS + sAt.y * WALK_UNITS / QUARTERS, sHome.z * WALK_UNITS + iHigh * WALK_UNITS / QUARTERS);
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever sees to it stands: on the first side of it that there's room by, from its front.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddPlant(CArrayTemplate<SRoomSpot>* pasDest, uint16 uiProp, uint8 uiTurn, SInt32Vec3 sCorner)
{
	SRoomSpot	sSpot;
	SInt32Vec2	sStand;
	SInt32Vec2	sSize;
	ECitySide	eBack;		//The side of it that's away from them.
	uint8		ui;

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	for (ui = 0; ui < CS_Max; ui++)
	{
		eBack = (ECitySide)((uiTurn + ui) & (CS_Max - 1));
		if (FindStand(GetWalkFine(GetOnThing(sCorner, sSize, (uint8)eBack, 0, (!IsAlongX(eBack) ? sSize.y : sSize.x) * 4 + 2, 0)), GetOppositeSide(eBack), &sStand))
		{
			InitSpot(&sSpot, CITY_NONE, uiProp, SU_Stand);
			SetSpotNeed(&sSpot, PTA_Garden, CN_Fun, TEND_AMOUNT);
			sSpot.sPlace = MakeCityPlace(sStand, 0);
			sSpot.sBody = GetFineMiddle(sStand, mpcPaths->GetRoom()->GetSurface(sStand.x, sStand.y));
			sSpot.uiAt = AT_Here;
			sSpot.uiFacing = (uint8)eBack;
			sSpot.uiBodyFacing = (uint8)GetOppositeSide(eBack);
			pasDest->Add(&sSpot);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds where somebody sees to each garden on a roof that can be walked to from its building's door: up the stair, out by the door onto the roof
// and over it.  They're for those who live under them (CCityOutdoors::MayGoUpTo).
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::FindRoofGardens(CArrayTemplate<SRoomSpot>* pasDest, CIndoorWays* pcWays)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		iStorey;
	int32		x;
	int32		y;

	for (y = 0; y < mpcGrid->GetDepth(); y++)
	{
		for (x = 0; x < mpcGrid->GetWidth(); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (GetPlainProp(psProp->uiProp) == PR_RoofGarden)
				{
					for (iStorey = 0; (mpcGrid->GetStoreyLevel(x, y, iStorey + 1) <= psProp->uiLevel) && (mpcGrid->GetStoreyLevel(x, y, iStorey + 1) < mpcGrid->GetLevels(x, y)); iStorey++)
					{
					}
					AddRoofGarden(pasDest, pcWays, GetPropTurn(psProp), mpcGrid->GetPropPlace(x, y, psProp), iStorey);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever sees to it stands, as AddPlant finds it on the ground: on the first side of it that there's room by and a way to.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddRoofGarden(CArrayTemplate<SRoomSpot>* pasDest, CIndoorWays* pcWays, uint8 uiTurn, SInt32Vec3 sCorner, int32 iStorey)
{
	CArrayTemplate<SIndoorStep>	asWay;
	SRoomSpot					sSpot;
	SInt32Vec2					sNear;
	SInt32Vec2					sStand;
	SInt32Vec2					sStep;
	SInt32Vec2					sSize;
	SPlace						sPlace;
	ECitySide					eBack;		//The side of it that's away from them.
	uint16						uiDoor;
	uint8						ui;
	int32						i;
	bool						bFound;

	asWay.Init();
	sSize = mpcGrid->GetPropTable()->Get(PR_RoofGarden)->asSizes[uiTurn];
	sStand.Init(0, 0);
	sPlace = MakeCityPlace(sStand, iStorey);
	eBack = CS_North;
	bFound = false;
	for (ui = 0; (ui < CS_Max) && !bFound; ui++)
	{
		eBack = (ECitySide)((uiTurn + ui) & (CS_Max - 1));
		sNear = GetWalkFine(GetOnThing(sCorner, sSize, (uint8)eBack, 0, (!IsAlongX(eBack) ? sSize.y : sSize.x) * 4 + 2, 0));
		sStep = GetSideStep(GetOppositeSide(eBack));
		for (i = 0; (i <= THING_REACH) && !bFound; i++)
		{
			sStand.Init(sNear.x + sStep.x * i, sNear.y + sStep.y * i);
			sPlace = MakeCityPlace(sStand, iStorey);
			uiDoor = pcWays->GetFloors()->CanStand(sPlace) ? pcWays->GetDoors()->GetDoorOf(sPlace) : (uint16)CITY_NONE;
			bFound = (uiDoor != CITY_NONE) && pcWays->FindWay(&asWay, MakeCityPlace(pcWays->GetDoors()->Get(uiDoor)->sInside, 0), sPlace, false);
		}
	}
	if (bFound)
	{
		InitSpot(&sSpot, CITY_NONE, PR_RoofGarden, SU_Stand);
		SetSpotNeed(&sSpot, PTA_Garden, CN_Fun, TEND_AMOUNT);
		sSpot.sPlace = sPlace;
		sSpot.sBody = GetFineMiddle(sStand, pcWays->GetFloorHeight(sStand, iStorey));
		sSpot.uiAt = AT_Here;
		sSpot.uiFacing = (uint8)eBack;
		sSpot.uiBodyFacing = (uint8)GetOppositeSide(eBack);
		pasDest->Add(&sSpot);
	}
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those of its places that can be got to.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddPlaything(CArrayTemplate<SRoomSpot>* pasDest, const SPlaything* psPlaything, uint8 uiTurn, SInt32Vec3 sHome)
{
	const SPlayPlace*	psPlace;
	SRoomSpot			sSpot;
	SInt32Vec2			sStand;
	uint8				ui;

	for (ui = 0; ui < PLAYTHING_PLACES; ui++)
	{
		psPlace = &psPlaything->asPlaces[ui];
		if ((psPlace->uiUse == SU_Floor) || !FindStand(GetWalkFine(GetAtStall(sHome, uiTurn, psPlace->iNearAlong, psPlace->iNearOut, 0)), (ECitySide)((uiTurn + psPlace->uiNearSide) & (CS_Max - 1)), &sStand))
		{
			continue;
		}
		InitSpot(&sSpot, CITY_NONE, psPlaything->uiProp, (ESpotUse)psPlace->uiUse);
		SetSpotNeed(&sSpot, PTA_PlayOn, CN_Fun, PLAY_AMOUNT);
		sSpot.sPlace = MakeCityPlace(sStand, 0);
		sSpot.sBody = GetAtStall(sHome, uiTurn, psPlace->iAlong, psPlace->iOut, psPlace->iHigh);
		sSpot.uiAt = AT_Here;
		sSpot.uiBodyFacing = (uint8)((uiTurn + psPlace->uiFaces) & (CS_Max - 1));
		sSpot.uiFacing = sSpot.uiBodyFacing;
		sSpot.uiPlace = ui;
		pasDest->Add(&sSpot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever sells tickets does it, got to from one side of it or from behind.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddBooth(CArrayTemplate<SRoomSpot>* pasDest, uint8 uiTurn, SInt32Vec3 sHome)
{
	SRoomSpot	sSpot;
	SInt32Vec2	sStand;

	InitSpot(&sSpot, CITY_NONE, gsBoothKind.uiProp, SU_In);
	if (FindStallEnd(&gsBoothKind, uiTurn, sHome, &sStand, &sSpot.sBody))
	{
		sSpot.sPlace = MakeCityPlace(sStand, 0);
		sSpot.uiAt = CPA_TicketBooth;
		sSpot.uiFacing = (uint8)GetOppositeSide((ECitySide)uiTurn);
		sSpot.uiBodyFacing = sSpot.uiFacing;
		pasDest->Add(&sSpot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one who serves is got to by an end of it, or failing that from behind it.  One that can't be, or that nobody can eat at, is
// left out.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddStall(CArrayTemplate<SRoomSpot>* pasDest, const SStallKind* psKind, uint8 uiTurn, SInt32Vec3 sHome)
{
	const SStallPlace*	psEats;
	SRoomSpot			sServes;
	SRoomSpot			sSpot;
	SInt32Vec3			sNear;
	SInt32Vec2			sStand;
	ECitySide			eFront;
	uint8				uiEats;
	int32				i;

	eFront = GetOppositeSide((ECitySide)uiTurn);
	if (!FindStallEnd(psKind, uiTurn, sHome, &sStand, &sServes.sBody))
	{
		return;
	}
	sServes.sPlace = MakeCityPlace(sStand, 0);
	sServes.uiOffer = ITEM_NONE;
	sServes.uiRoom = CITY_NONE;
	sServes.uiProp = psKind->uiProp;
	sServes.uiTask = BEHAVIOUR_NONE;
	sServes.uiNeed = NEED_NONE;
	sServes.uiAmount = 0;
	sServes.uiAt = PAT_Post;
	sServes.uiUse = psKind->sServes.uiUse;
	sServes.uiFacing = (uint8)eFront;
	sServes.uiBodyFacing = (uint8)eFront;
	sServes.uiPlace = 0;
	sServes.uiRole = 0;
	sServes.bAtTable = false;

	uiEats = 0;
	for (i = 0; i < STALL_EATERS; i++)
	{
		psEats = &psKind->asEats[i];
		sNear = GetAtStall(sHome, uiTurn, psEats->uiAlong, CELL_QUARTERS + QUARTERS / 2, 0);
		if ((psEats->uiUse == SU_Floor) || !FindStand(SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS), eFront, &sStand))
		{
			continue;
		}
		if (uiEats == 0)
		{
			pasDest->Add(&sServes);
			sSpot = sServes;
			sSpot.uiTask = PTA_EatAtPost;
			sSpot.uiNeed = CN_Hunger;
			sSpot.uiAmount = psKind->uiAmount;
			sSpot.uiAt = AT_Here;
			pasDest->Add(&sSpot);
		}
		sSpot = sServes;
		sSpot.sPlace = MakeCityPlace(sStand, 0);
		sSpot.uiTask = PTA_EatAtStall;
		sSpot.uiNeed = CN_Hunger;
		sSpot.uiAmount = psKind->uiAmount;
		sSpot.uiAt = AT_Here;
		sSpot.uiUse = psEats->uiUse;
		sSpot.uiFacing = uiTurn;
		sSpot.uiBodyFacing = uiTurn;
		sSpot.uiPlace = uiEats;
		if (psEats->uiUse == SU_Sit)
		{
			sSpot.sBody = GetAtStall(sHome, uiTurn, psEats->uiAlong, psEats->uiOut, psEats->uiHigh);
		}
		else
		{
			sSpot.sBody.Init(sStand.x * WALK_UNITS + WALK_UNITS / 2, sStand.y * WALK_UNITS + WALK_UNITS / 2, mpcPaths->GetRoom()->GetSurface(sStand.x, sStand.y));
		}
		pasDest->Add(&sSpot);
		uiEats++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever serves goes in from, and where they then are.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool COutdoorSpots::FindStallEnd(const SStallKind* psKind, uint8 uiTurn, SInt32Vec3 sHome, SInt32Vec2* psStand, SInt32Vec3* psBody)
{
	SInt32Vec3	sNear;
	int32		iIn;
	int32		iAlong;

	iIn = Lesser((int32)psKind->sServes.uiAlong, STALL_IN);
	iAlong = iIn;
	sNear = GetAtStall(sHome, uiTurn, -QUARTERS / 2, psKind->sServes.uiOut, 0);
	if (!FindStand(SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS), (ECitySide)((uiTurn + 3) & (CS_Max - 1)), psStand))
	{
		iAlong = psKind->uiLong - iIn;
		sNear = GetAtStall(sHome, uiTurn, psKind->uiLong + QUARTERS / 2, psKind->sServes.uiOut, 0);
		if (!FindStand(SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS), (ECitySide)((uiTurn + 1) & (CS_Max - 1)), psStand))
		{
			iAlong = psKind->sServes.uiAlong;
			sNear = GetAtStall(sHome, uiTurn, iAlong, -QUARTERS / 2, 0);
			if (!FindStand(SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS), (ECitySide)uiTurn, psStand))
			{
				return false;
			}
		}
	}
	*psBody = GetAtStall(sHome, uiTurn, iAlong, psKind->sServes.uiOut, psKind->sServes.uiHigh);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its places are side by side, each with somewhere of its own before it.  One whose way's blocked is left out.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddThing(CArrayTemplate<SRoomSpot>* pasDest, const SOutdoorKind* psOutdoor, uint8 uiTurn, SInt32Vec3 sCorner)
{
	const SSpotKind*	psKind;
	SRoomSpot			sSpot;
	SInt32Vec3			sNear;
	SInt32Vec2			sStand;
	SInt32Vec2			sSize;
	ECitySide			eBack;
	ECitySide			eAway;		//From it, to where it's got on to from.
	int32				iDeep;
	int32				iAlong;
	int32				i;

	psKind = &psOutdoor->sKind;
	sSize = mpcGrid->GetPropTable()->Get(psKind->uiProp)->asSizes[uiTurn];
	eBack = (ECitySide)((uiTurn + psOutdoor->uiBack) & (CS_Max - 1));
	eAway = psOutdoor->bTable ? eBack : GetOppositeSide(eBack);
	iDeep = !IsAlongX(eBack) ? sSize.y : sSize.x;
	InitSpot(&sSpot, CITY_NONE, psKind->uiProp, psKind->eUse);
	SetSpotNeed(&sSpot, psKind->uiTask, psKind->uiNeed, psKind->uiAmount);
	sSpot.uiAt = psKind->uiAt;
	sSpot.uiFacing = (uint8)eBack;
	sSpot.uiBodyFacing = (uint8)GetOppositeSide(eBack);
	sSpot.uiFacing = psOutdoor->bTable ? sSpot.uiBodyFacing : sSpot.uiFacing;
	sSpot.bAtTable = psOutdoor->bTable;
	for (i = 0; i < psKind->uiPlaces; i++)
	{
		iAlong = (i * 2 + 1 - (int32)psKind->uiPlaces) * (int32)psKind->uiApart;
		sNear = GetOnThing(sCorner, sSize, (uint8)eBack, iAlong, psOutdoor->bTable ? -2 : iDeep * 4 + 2, 0);
		if (FindStand(GetWalkFine(sNear), eAway, &sStand, psKind->uiAt == PAT_PrisonYard))
		{
			sSpot.uiPlace = (uint8)((psOutdoor->bTable && ((psOutdoor->uiBack == 0) || (psOutdoor->uiBack == 3))) ? i + psKind->uiPlaces : i);
			sSpot.sPlace = MakeCityPlace(sStand, 0);
			if ((psKind->eUse == SU_Sit) || (psKind->eUse == SU_In))
			{
				sSpot.sBody = GetOnThing(sCorner, sSize, (uint8)eBack, iAlong, psKind->uiOut, 0);
			}
			else
			{
				sSpot.sBody = GetFineMiddle(sStand, mpcPaths->GetRoom()->GetSurface(sStand.x, sStand.y));
			}
			pasDest->Add(&sSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to it on the way out from a thing.  False if there's none within reach.
//
//////////////////////////////////////////////////////////////////////////
bool COutdoorSpots::FindStand(SInt32Vec2 sNear, ECitySide eSide, SInt32Vec2* psDest, bool bPrison)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eSide);
	for (i = 0; i <= THING_REACH; i++)
	{
		psDest->Init(sNear.x + sStep.x * i, sNear.y + sStep.y * i);
		if (bPrison ? mpcPaths->GetRoom()->CanStandInPrison(*psDest) : mpcPaths->GetRoom()->CanStand(*psDest))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What grows that somebody can see to from beside it, on the ground or on a roof: not a tree, and not a hedge that's dead.
//
//////////////////////////////////////////////////////////////////////////
bool IsTended(uint16 uiProp) { return (uiProp == PR_FlowerBed) || (uiProp == PR_Planter) || (uiProp == PR_RoofGarden) || (IsHedge(uiProp) && !IsDeadHedge(uiProp)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's something to sit on, to buy from or to play on in the street.
//
//////////////////////////////////////////////////////////////////////////
bool IsUsedOutdoors(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasOutdoorKinds); ui++)
	{
		if (gasOutdoorKinds[ui].sKind.uiProp == uiProp)
		{
			return true;
		}
	}
	for (ui = 0; ui < NUM_ROWS(gasStallKinds); ui++)
	{
		if (gasStallKinds[ui].uiProp == uiProp)
		{
			return true;
		}
	}
	return FindPlaything(uiProp) != NULL;
}
