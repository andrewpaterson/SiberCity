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
#include "RoomPlanner.h"
#include "HomeCutter.h"


#define STUDIOS_FOR_TWO		72		//Of 100 of them.
#define BEDS_WIDE			4		//Game cells a room of them is: two rows and what's between.
#define BEDS_WASHROOM		13		//One of so many game cells of a storey of beds is a washroom's, and
#define BEDS_COMMON			16		//of so many is somewhere to sit.
#define BEDS_SHARED_LEAST	6		//Neither's made for less than this.
#define BEDROOM_WIDE		3		//Game cells: a bed's two deep, and there's to be room round it.
#define FAMILY_NARROWEST	7		//Game cells a family's flat is wide, if there's room: most are wide enough for
#define FAMILY_WIDEST		11		//two bedrooms with the living room between them.
#define FAMILY_LIKELIER		12		//Of 100: how much likelier one is where it can have both of them, and less likely where it can't.
#define STACK_HOME_LEAST	4		//Game cells of a home in the slum.
#define STACK_TWO_LEAST		13		//With this much there are two.
#define STACK_BED_CELLS		4
#define STACK_BEDS_MOST		4


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
	muiHouse = CITY_NONE;
	miHouseStorey = 0;
	miHouseStoreys = 0;
	mbHouseBath = false;
	miWashrooms = 0;
	miCommons = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One over a shop that has room for its landing and nothing else isn't anybody's.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::DropBareHouse(void)
{
	if ((muiHouse != CITY_NONE) && (mpcPlanner->GetCityRooms()->GetHome(muiHouse)->uiRooms == 0))
	{
		mpcPlanner->GetCityRooms()->RemoveHome(muiHouse);
	}
	muiHouse = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One after another along each strip, and what's everybody's in what's left of a building that isn't a house.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::Cut(void)
{
	SPlanStrip	sStrip;
	ERoomKind	eStore;
	int32		iStores;

	while (mpcStorey->FindNextStrip(&sStrip, mpcStorey->IsHouse() ? HOUSE_STRIP_LEAST : STRIP_LEAST))
	{
		CutStrip(&sStrip);
	}
	for (iStores = 0; !mpcStorey->IsHouse() && (iStores < 2) && mpcStorey->FindStrip(&sStrip, 1, mpcStorey->GetReach(), false) && (sStrip.iCells >= 2); iStores++)
	{
		eStore = ((mpcStorey->GetNumber() == 0) && !mpcStorey->HasRoom(RK_Bins)) ? RK_Bins : (((mpcStorey->GetNumber() == 0) && !mpcStorey->HasRoom(RK_Boiler)) ? RK_Boiler : RK_Store);
		mpcStorey->FillRoom(&sStrip, 0, Lesser(sStrip.iLength, 4), 0, STRIP_LEAST, mpcStorey->AddRoom(eStore, CITY_NONE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each part of what's round the stair is a home, or two if it's large enough: one by the foot of the flights and one by the head, so
// that both are beside the way.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutStack(void)
{
	SInt32Vec2	sStair;
	uint16		uiRoom;
	int32		iCells;
	int32		iHalf;
	int32		iHalves;
	int32		iCount;
	int32		x;
	int32		y;
	int32		iX;
	int32		iY;
	bool		bAlongX;
	bool		bSecond;

	sStair = mpcStorey->GetInLot(GetStairCorner(mpcStorey->GetUnit()));
	bAlongX = IsStairAlongX(mpcStorey->GetUnit());
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			iCells = (mpcStorey->Get(x, y) == PC_Free) ? mpcStorey->Flood(x, y, PC_Free, PLAN_ONE) : 0;
			if (iCells == 0)
			{
				continue;
			}
			iCount = 0;
			for (iY = 0; iY < mpcStorey->GetLot()->cRect.GetHeight(); iY++)
			{
				for (iX = 0; iX < mpcStorey->GetLot()->cRect.GetWidth(); iX++)
				{
					iCount += ((mpcStorey->Get(iX, iY) == PLAN_ONE) && ((bAlongX ? iX - sStair.x : iY - sStair.y) > 0)) ? 1 : 0;
				}
			}
			iHalves = ((iCells >= STACK_TWO_LEAST) && (iCount >= STACK_HOME_LEAST) && (iCells - iCount >= STACK_HOME_LEAST)) ? 2 : 1;	//Each side of the stair has to be enough.
			for (iHalf = 0; (iHalf < iHalves) && (iCells >= STACK_HOME_LEAST); iHalf++)
			{
				uiRoom = mpcStorey->AddRoom(RK_Shack, mpcStorey->AddHome(HK_Shack, 0));
				iCount = 0;
				for (iY = 0; iY < mpcStorey->GetLot()->cRect.GetHeight(); iY++)
				{
					for (iX = 0; iX < mpcStorey->GetLot()->cRect.GetWidth(); iX++)
					{
						bSecond = (iHalves == 2) && ((bAlongX ? iX - sStair.x : iY - sStair.y) > 0);
						if ((mpcStorey->Get(iX, iY) == PLAN_ONE) && (bSecond == (iHalf == 1)))
						{
							mpcStorey->Set(iX, iY, uiRoom);
							iCount++;
						}
					}
				}
				mpcPlanner->GetCityRooms()->GetHome(mpcStorey->GetRooms()->Get(uiRoom - PC_Room)->uiHome)->uiBeds = (uint8)Greater(Lesser(iCount / STACK_BED_CELLS, STACK_BEDS_MOST), 1);
			}
			mpcStorey->ChangeAll(PLAN_ONE, PLAN_SEEN);
		}
	}
	mpcStorey->ChangeAll(PLAN_SEEN, PC_Free);
}


//////////////////////////////////////////////////////////////////////////
//
// What no way inside gets to is a shack on the roof, with its door out onto
// that.  On the ground, or with nowhere for a door, it's a store, and so it is
// where nobody else goes out on the roof.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::MakeShacks(void)
{
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	uint16		uiRoom;
	int32		iCells;
	int32		x;
	int32		y;
	bool		bBesideWay;

	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if (mpcStorey->Get(x, y) == PC_Free)
			{
				iCells = mpcStorey->Flood(x, y, PC_Free, PLAN_SEEN, &bBesideWay);
				if (!bBesideWay)
				{
					mpcStorey->Flood(x, y, PLAN_SEEN, PLAN_ONE);
					if (((mpcStorey->GetNumber() == 0) && (mpcStorey->GetPlan() != SP_Shanty)) || mpcStorey->IsOffices() || mpcStorey->IsShops() || !mpcPlanner->GetDoors()->FindRoofDoor(PLAN_ONE, &sPlace, &eSide))
					{
						uiRoom = mpcStorey->AddRoom(RK_Store, CITY_NONE);
						mpcStorey->GetRooms()->Get(uiRoom - PC_Room)->bReached = true;	//It's shut up.
					}
					else
					{
						uiRoom = mpcStorey->AddRoom(RK_Shack, mpcStorey->AddHome(HK_Shack, 1 + ((iCells > 4) ? 1 : 0)));
					}
					mpcStorey->Flood(x, y, PLAN_ONE, uiRoom);
				}
			}
		}
	}
	mpcStorey->ChangeAll(PLAN_SEEN, PC_Free);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutStrip(SPlanStrip* psStrip)
{
	switch (mpcStorey->GetPlan())
	{
	case SP_House:
		CutHouse(psStrip);
		break;
	case SP_Pods:
	case SP_Dormitory:
		CutBeds(psStrip);
		break;
	default:
		CutFlats(psStrip);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's next along a strip, that's no wider than iWide.
//
//////////////////////////////////////////////////////////////////////////
EHomeKind CHomeCutter::PickFlat(int32 iWide, int32 iDeep, int32* piWide)
{
	int32	iStudios;
	int32	iShared;
	int32	iOpen;
	int32	iChance;

	iChance = mpcPlanner->GetRandom()->Next(0, 99);
	*piWide = mpcPlanner->GetRandom()->Next(FLAT_NARROWEST, 4);
	if (mpcStorey->GetPlan() == SP_Hotel)
	{
		return HK_HotelRoom;
	}
	if (mpcStorey->GetPlan() == SP_Penthouses)
	{
		if ((iWide < 5) || (iDeep < 4))
		{
			return HK_Studio;
		}
		*piWide = mpcPlanner->GetRandom()->Next(6, 9);
		return HK_Penthouse;
	}

	//The rest are for families.
	iStudios = (mpcStorey->GetDistrict() == CD_DenseHousing) ? 45 : ((mpcStorey->GetDistrict() == CD_LightHousing) ? 30 : 55);
	iStudios += (iWide >= 3 * BEDROOM_WIDE) ? -FAMILY_LIKELIER : FAMILY_LIKELIER;
	iShared = iStudios + ((mpcStorey->GetDistrict() == CD_LightHousing) ? 15 : 28);
	iOpen = iShared + ((mpcStorey->GetDistrict() == CD_LightHousing) ? 13 : 2);
	if ((iChance >= iStudios) && (iChance < iShared) && (iWide >= 6) && (iDeep >= 5))
	{
		*piWide = mpcPlanner->GetRandom()->Next(6, 9);
		return HK_SharedFlat;
	}
	if ((iChance >= iShared) && (iWide >= 5) && (iDeep >= 4))
	{
		if (iChance < iOpen)
		{
			*piWide = mpcPlanner->GetRandom()->Next(6, 10);
			return HK_OpenPlan;
		}
		*piWide = mpcPlanner->GetRandom()->Next(FAMILY_NARROWEST, FAMILY_WIDEST);
		return HK_FamilyFlat;
	}
	return HK_Studio;
}


//////////////////////////////////////////////////////////////////////////
//
// One flat after another, or a single one round the back of the stair.  The
// ground storey has the bins, the boiler and the caretaker first.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutFlats(SPlanStrip* psStrip)
{
	EHomeKind	eKind;
	int32		iFrom;
	int32		iWide;

	if (psStrip->bCore)
	{
		CutFlat(psStrip, 0, psStrip->iLength, HK_Studio, psStrip->bWayFirst);
		return;
	}
	iFrom = 0;
	if ((mpcStorey->GetNumber() == 0) && !mpcStorey->HasRoom(RK_Bins) && (psStrip->iLength >= 10))
	{
		mpcStorey->FillRoom(psStrip, 0, 2, 0, PLAN_SIDE, mpcStorey->AddRoom(RK_Bins, CITY_NONE));
		mpcStorey->FillRoom(psStrip, 2, 4, 0, PLAN_SIDE, mpcStorey->AddRoom(RK_Boiler, CITY_NONE));
		CutFlat(psStrip, 4, 3, HK_Caretaker, false);
		iFrom = 7;
	}
	while (iFrom < psStrip->iLength)
	{
		eKind = PickFlat(psStrip->iLength - iFrom, mpcStorey->GetDepth(psStrip, iFrom, 5), &iWide);
		iWide = mpcStorey->FitWidth(psStrip, iFrom, iWide, FLAT_NARROWEST);
		CutFlat(psStrip, iFrom, iWide, eKind, mpcPlanner->GetRandom()->Next(0, 1) == 0);
		iFrom += iWide;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flat's rooms: from the way back, its bathroom and what it's come into,
// and then what has windows.  Its bathroom is at the end nearer the strip's
// start, or the other if it's turned.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutFlat(SPlanStrip* psStrip, int32 iFrom, int32 iWide, EHomeKind eKind, bool bTurned)
{
	struct SFlatRoom
	{
		ERoomKind	eKind;
		int32		iFrom;		//Along the flat, and
		int32		iTo;
		int32		iBack;		//back from the way.
		int32		iBackTo;
	};

	SFlatRoom	asRooms[8];
	uint16		uiHome;
	int32		iRooms;
	int32		iDeep;
	int32		iFront;
	int32		iBath;
	int32		iBeds;
	int32		iBed;
	int32		iMain;
	int32		i;

	iDeep = mpcStorey->GetDepth(psStrip, iFrom, iWide);
	iRooms = 0;
	iBeds = 0;
	switch (eKind)
	{
	case HK_FamilyFlat:
		iFront = (iDeep >= 6) ? 3 : 2;
		iBath = (iWide >= 6) ? 2 : 1;
		iMain = (iWide >= 2 * BEDROOM_WIDE) ? BEDROOM_WIDE : 2;		//How wide the first bedroom is.
		iBed = (iWide >= 3 * BEDROOM_WIDE) ? BEDROOM_WIDE : 0;		//Where the second ends.
		asRooms[iRooms++] = {RK_Hall, iBath, iBath + 1, 0, iFront};
		asRooms[iRooms++] = {RK_Living, iBed, iWide - iMain, iFront, PLAN_SIDE};
		asRooms[iRooms++] = {RK_Kitchen, iBath + 1, iWide, 0, iFront};
		asRooms[iRooms++] = {RK_Bedroom, iWide - iMain, iWide, iFront, PLAN_SIDE};
		if (iBed > 0)
		{
			asRooms[iRooms++] = {RK_Bedroom, 0, iBed, iFront, PLAN_SIDE};
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, iBath, 0, iFront};
		iBeds = (iBed > 0) ? mpcPlanner->GetRandom()->Next(3, 5) : mpcPlanner->GetRandom()->Next(2, 3);
		break;

	case HK_SharedFlat:
		asRooms[iRooms++] = {RK_SharedKitchen, 0, iWide, 0, 3};
		for (iBed = 0; (iBed == 0) || (iBed + BEDROOM_WIDE <= iWide); iBed += BEDROOM_WIDE)
		{
			asRooms[iRooms++] = {RK_Bedroom, iBed, (iBed + 2 * BEDROOM_WIDE > iWide) ? iWide : iBed + BEDROOM_WIDE, 3, PLAN_SIDE};
			iBeds++;
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, 2, 0, 2};
		break;

	case HK_OpenPlan:
	case HK_Penthouse:
		asRooms[iRooms++] = {RK_OpenPlan, 0, iWide, 0, PLAN_SIDE};
		if ((iWide >= 6) && (iDeep >= 5))
		{
			asRooms[iRooms++] = {RK_Bedroom, 0, (iWide >= 7) ? BEDROOM_WIDE : 2, 2, PLAN_SIDE};
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, 2, 0, 2};
		iBeds = mpcPlanner->GetRandom()->Next(1, (eKind == HK_Penthouse) ? 2 : 3);
		break;

	default:
		asRooms[iRooms++] = {RK_Studio, 0, iWide, 0, PLAN_SIDE};
		asRooms[iRooms++] = {RK_Bathroom, 0, (iDeep >= 4) ? 1 : 2, 0, (iDeep >= 4) ? 2 : 1};
		iBeds = (eKind == HK_Caretaker) ? 2 : (IsLikely(mpcPlanner->GetRandom(), STUDIOS_FOR_TWO) ? 2 : 1);
		break;
	}

	uiHome = mpcStorey->AddHome(eKind, iBeds);
	for (i = 0; i < iRooms; i++)
	{
		mpcStorey->FillRoom(psStrip, iFrom + (bTurned ? iWide - asRooms[i].iTo : asRooms[i].iFrom), iFrom + (bTurned ? iWide - asRooms[i].iFrom : asRooms[i].iTo), asRooms[i].iBack, asRooms[i].iBackTo, mpcStorey->AddRoom(asRooms[i].eKind, uiHome));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rooms of beds, each storey with washrooms and somewhere to sit first, as big as those who sleep there need.  A room of
// pods is a rectangle, so that they're in straight rows.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutBeds(SPlanStrip* psStrip)
{
	ERoomKind	eKind;
	int32*		piWanted;	//Game cells of what isn't for sleeping in.
	int32		iFrom;
	int32		iWide;
	int32		iDepth;
	int32		iCells;

	for (iFrom = 0; iFrom < psStrip->iLength; iFrom += iWide)
	{
		//As far as it's all as deep, or FLAT_NARROWEST if that's further.
		iDepth = psStrip->aiDepths[iFrom];
		for (iWide = 1; (iFrom + iWide < psStrip->iLength) && (psStrip->bCore || (iWide < FLAT_NARROWEST) || (psStrip->aiDepths[iFrom + iWide] == iDepth)); iWide++)
		{
			iDepth = Lesser(iDepth, psStrip->aiDepths[iFrom + iWide]);
		}
		if (iWide < FLAT_NARROWEST)
		{
			return;		//What's left is found again if there's anything to be made of it.
		}

		piWanted = (miWashrooms > 0) ? &miWashrooms : ((miCommons > 0) ? &miCommons : NULL);
		eKind = (piWanted == &miWashrooms) ? RK_Washroom : ((piWanted == &miCommons) ? RK_Common : ((mpcStorey->GetPlan() == SP_Pods) ? RK_Pods : RK_Bunks));
		if (!psStrip->bCore)
		{
			iCells = (piWanted != NULL) ? Greater((*piWanted + iDepth / 2) / iDepth, FLAT_NARROWEST) : BEDS_WIDE;
			iWide = (iWide - iCells >= ((piWanted != NULL) ? FLAT_NARROWEST : BEDS_WIDE)) ? iCells : iWide;
		}
		if (piWanted != NULL)
		{
			*piWanted -= iWide * iDepth;
			*piWanted = (*piWanted < BEDS_SHARED_LEAST) ? 0 : *piWanted;
		}
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, (eKind == RK_Pods) ? iDepth : PLAN_SIDE, mpcStorey->AddRoom(eKind, ((eKind == RK_Pods) || (eKind == RK_Bunks)) ? mpcStorey->AddHome((eKind == RK_Pods) ? HK_Pods : HK_Dormitory, 0) : CITY_NONE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A house's rooms are named once they're all there, but for its bathroom:
// that's by the way on the storey over its lowest, or on its only one, with
// the first room going round it.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::CutHouse(SPlanStrip* psStrip)
{
	int32	iFrom;
	int32	iWide;
	int32	iLeft;
	int32	iLeast;
	int32	i;

	for (iFrom = 0; iFrom < psStrip->iLength; iFrom += iWide)
	{
		//None's only two game cells each way.
		iLeft = psStrip->iLength - iFrom;
		iLeast = 2;
		for (i = iFrom; i < psStrip->iLength; i++)
		{
			iLeast = (psStrip->aiDepths[i] <= 2) ? BEDROOM_WIDE : iLeast;
		}
		iWide = ((iLeft < 2 * iLeast) || psStrip->bCore) ? iLeft : ((iLeft <= 2 * BEDROOM_WIDE) ? iLeft - iLeast : BEDROOM_WIDE);
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, mpcStorey->AddRoom(RK_Bedroom, muiHouse));
		if (!mbHouseBath && (iWide >= 2) && ((miHouseStorey == 1) || (miHouseStoreys == 1)))
		{
			mpcStorey->FillRoom(psStrip, iFrom + (psStrip->bWayFirst ? iWide - 1 : 0), iFrom + (psStrip->bWayFirst ? iWide : 1), 0, 2, mpcStorey->AddRoom(RK_Bathroom, muiHouse));
			mbHouseBath = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The largest on a house's lowest storey is its living room and the next
// its kitchen.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::NameHouseRooms(void)
{
	size	auiOrder[PLAN_SIDE];
	int32	aiCells[PLAN_SIDE];
	size	uiRooms;
	size	uiSwap;
	size	ui;
	size	uj;
	int32	iBeds;

	uiRooms = 0;
	for (ui = 0; (ui < mpcStorey->GetRooms()->NumElements()) && (ui < PLAN_SIDE); ui++)
	{
		aiCells[ui] = mpcStorey->CountCells((uint16)(PC_Room + ui));
		if ((aiCells[ui] > 0) && (mpcStorey->GetRooms()->Get(ui)->uiKind == RK_Bedroom))
		{
			auiOrder[uiRooms] = ui;
			for (uj = uiRooms; (uj > 0) && (aiCells[auiOrder[uj - 1]] < aiCells[auiOrder[uj]]); uj--)
			{
				uiSwap = auiOrder[uj];
				auiOrder[uj] = auiOrder[uj - 1];
				auiOrder[uj - 1] = uiSwap;
			}
			uiRooms++;
		}
	}

	if ((miHouseStorey == 0) && (uiRooms > 0))
	{
		mpcStorey->GetRooms()->Get(auiOrder[0])->uiKind = (uint8)(((uiRooms == 1) || ((miHouseStoreys == 1) && (uiRooms == 2))) ? RK_Studio : (IsLikely(mpcPlanner->GetRandom(), 25) ? RK_OpenPlan : RK_Living));
		if (mpcStorey->GetRooms()->Get(auiOrder[0])->uiKind == RK_Living)
		{
			mpcStorey->GetRooms()->Get(auiOrder[1])->uiKind = RK_Kitchen;
		}
	}
	iBeds = 0;
	for (ui = 0; ui < uiRooms; ui++)
	{
		iBeds += ((mpcStorey->GetRooms()->Get(auiOrder[ui])->uiKind == RK_Bedroom) || (mpcStorey->GetRooms()->Get(auiOrder[ui])->uiKind == RK_Studio)) ? 1 : 0;
	}
	iBeds += mpcPlanner->GetCityRooms()->GetHome(muiHouse)->uiBeds + (((iBeds > 0) && (mpcPlanner->GetCityRooms()->GetHome(muiHouse)->uiBeds == 0)) ? 1 : 0);
	mpcPlanner->GetCityRooms()->GetHome(muiHouse)->uiBeds = (uint8)Lesser(iBeds, 6);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat that there wasn't room for all of has its bed where it has its
// living room or its kitchen.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::MendHomes(void)
{
	SPlanRoom*	psRoom;
	SPlanRoom*	psDay;
	size		uiFirst;
	size		uiEnd;
	size		ui;
	bool		bSleep;
	bool		bKitchen;

	for (uiFirst = 0; uiFirst < mpcStorey->GetRooms()->NumElements(); uiFirst = uiEnd)
	{
		psDay = NULL;
		bSleep = false;
		bKitchen = false;
		uiEnd = uiFirst;
		for (ui = uiFirst; (ui < mpcStorey->GetRooms()->NumElements()) && (mpcStorey->GetRooms()->Get(ui)->uiHome == mpcStorey->GetRooms()->Get(uiFirst)->uiHome); ui++)
		{
			psRoom = mpcStorey->GetRooms()->Get(ui);
			uiEnd = ui + 1;
			if (mpcStorey->CountCells((uint16)(PC_Room + ui)) == 0)
			{
				continue;
			}
			psDay = ((psRoom->uiKind == RK_Living) || (psRoom->uiKind == RK_SharedKitchen)) ? psRoom : psDay;
			bKitchen = bKitchen || (psRoom->uiKind == RK_Kitchen) || (psRoom->uiKind == RK_SharedKitchen);
			bSleep = bSleep || ((psRoom->uiKind != RK_Living) && (psRoom->uiKind != RK_Kitchen) && (psRoom->uiKind != RK_SharedKitchen) && (psRoom->uiKind != RK_Bathroom) && (psRoom->uiKind != RK_Hall));
		}
		if ((mpcStorey->GetRooms()->Get(uiFirst)->uiHome != CITY_NONE) && (psDay != NULL) && (!bSleep || !bKitchen))
		{
			psDay->uiKind = RK_Studio;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's no house in a unit until one of its storeys is a house's.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::StartUnit(void)
{
	miHouseStorey = 0;
	miHouseStoreys = 0;
	muiHouse = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The next storey of a house, or the first of the next one.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::StartHouse(void)
{
	bool	bOverShop;

	miHouseStorey++;
	if (miHouseStorey >= miHouseStoreys)
	{
		bOverShop = (mpcStorey->GetLot()->eUse == LU_Shops);
		miHouseStorey = 0;
		mbHouseBath = false;
		DropBareHouse();
		miHouseStoreys = bOverShop ? Lesser(mpcStorey->GetUnit()->iStoreys - mpcStorey->GetNumber(), 2) : mpcStorey->GetUnit()->iStoreys;
		muiHouse = mpcStorey->AddHome(bOverShop ? HK_OverShop : HK_House, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey of beds has yet to have, by how much there is of it.
//
//////////////////////////////////////////////////////////////////////////
void CHomeCutter::StartBeds(void)
{
	int32	iCells;

	iCells = mpcStorey->CountCells(PC_Free);
	miWashrooms = Greater(iCells / BEDS_WASHROOM, BEDS_SHARED_LEAST);
	miCommons = Greater(iCells / BEDS_COMMON, BEDS_SHARED_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// The house that a storey is of, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHomeCutter::GetHouse(void) { return muiHouse; }

