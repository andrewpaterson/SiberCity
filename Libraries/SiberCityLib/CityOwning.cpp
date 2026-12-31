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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityOwning.h"
#include "City.h"
#include "CityPlaces.h"
#include "Props.h"
#include "Valuables.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOwning::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}
SOwner CCityOwning::GetOfLot(uint16 uiLot) { return FindResident(mpcPeople->GetOwners()->GetOfLot(uiLot), CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives in the home that's meant, where it's theirs.  A house that's empty is some corporation's that sells it, and a shack or a
// squat that is isn't anybody's.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::FindResident(SOwner sOwner, uint16 uiHome)
{
	SCityHome*	psHome;
	uint16		uiArea;
	uint16		uiHousehold;

	if ((sOwner.uiKind != OW_Resident) && (sOwner.uiKind != OW_Home))
	{
		return sOwner;
	}
	uiHome = (sOwner.uiKind == OW_Home) ? sOwner.uiWhich : uiHome;
	psHome = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiHome);
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaOf(uiHome);
	uiHousehold = (uiArea != BEHAVIOUR_NONE) ? mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold : (uint16)BEHAVIOUR_NONE;
	if (uiHousehold != BEHAVIOUR_NONE)
	{
		return MakeOwner(OW_Household, uiHousehold);
	}
	return ((psHome->uiKind == HK_Shack) || (psHome->uiKind == HK_Squat)) ? MakeOwner(OW_Nobody) : GetSellerOfHome(uiHome);
}


//////////////////////////////////////////////////////////////////////////
//
// The corporation that has it when nobody lives there, if it's of a kind that's sold.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetSellerOfHome(uint16 uiHome) { return (mpcPeople->GetOwners()->NumCorporations() == 0) ? MakeOwner(OW_Nobody) : MakeOwner(OW_Corporation, mpcPeople->GetOwners()->PickCorporation(HashMix32(mpcPeople->GetSeed() + uiHome))); }


//////////////////////////////////////////////////////////////////////////
//
// Whose what stands there is, whether it's a home, a shop, a firm or what's everybody's in a building.  Never one of those kinds of owner
// that say to look elsewhere.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetOfArea(uint16 uiArea)
{
	SOwner	sOwner;

	sOwner = mpcPeople->GetOwners()->GetOfArea(uiArea);
	if ((sOwner.uiKind == OW_Resident) && (mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold != BEHAVIOUR_NONE))
	{
		return MakeOwner(OW_Household, mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold);
	}
	return FindResident(sOwner, mpcPeople->GetArea(uiArea)->uiHome);
}


//////////////////////////////////////////////////////////////////////////
//
// A squat's, which several have a place in, is nobody's of them more than the others'.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetOfRoom(uint16 uiRoom)
{
	SCityRoom*	psRoom;

	psRoom = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom);
	return (psRoom->uiHome != CITY_NONE) ? FindResident(mpcPeople->GetOwners()->GetOfHome(psRoom->uiHome), psRoom->uiHome) : GetOfLot(psRoom->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// The room's there, or the land's.  A road, a pavement and what's over them are the city's.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetAt(SPlace sPlace)
{
	SInt32Vec2	sCell;
	uint16		uiRoom;
	uint16		uiLot;

	uiRoom = mpcPeople->GetRoomAt(sPlace);
	if (uiRoom != CITY_NONE)
	{
		return GetOfRoom(uiRoom);
	}
	sCell = GetPlaceCell(sPlace);
	uiLot = mpcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	return (uiLot != CITY_NONE) ? GetOfLot(uiLot) : MakeOwner(OW_City);
}


//////////////////////////////////////////////////////////////////////////
//
// A firm's or a dealer's is whose that place of work is.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetOfVehicle(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (psVehicle->uiOwnerKind == VO_Household)
	{
		return MakeOwner(OW_Household, psVehicle->uiOwner);
	}
	return (((psVehicle->uiOwnerKind == VO_Work) || (psVehicle->uiOwnerKind == VO_Dealer)) && (psVehicle->uiOwner != BEHAVIOUR_NONE)) ? GetOfArea(psVehicle->uiOwner) : MakeOwner(OW_City);
}


//////////////////////////////////////////////////////////////////////////
//
// The lot that a thing's on, or that has the wall that it hangs on.  CITY_NONE for the street's.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwning::FindLotOfProp(SInt32Vec2 sCell, uint16 uiProp)
{
	static const SInt32Vec2	asSides[] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
	uint16					uiLot;
	size					ui;

	uiLot = mpcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	for (ui = 0; (uiLot == CITY_NONE) && (IsHung(uiProp) || IsSign(uiProp)) && (ui < 4); ui++)
	{
		uiLot = mpcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x + asSides[ui].x, sCell.y + asSides[ui].y);
	}
	return uiLot;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the shop whose door is nearest to it, of those in that building.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::FindOfSign(SInt32Vec2 sCell, uint16 uiLot)
{
	SLotRooms*	psRooms;
	uint16		uiArea;
	uint16		uiNearest;
	uint16		ui;
	int32		iFar;
	int32		iNearest;

	psRooms = mpcPeople->GetParts()->pcCity->GetRooms()->GetLot(uiLot);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = psRooms->uiFirstHome; ui < psRooms->uiFirstHome + psRooms->uiHomes; ui++)
	{
		uiArea = mpcPeople->GetParts()->pcHomes->GetAreaOf(ui);
		if ((uiArea == BEHAVIOUR_NONE) || (mpcPeople->GetArea(uiArea)->uiArea != HA_Shop))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, mpcPeople->GetParts()->pcHomes->GetShopDoor(uiArea));
		if (iFar < iNearest)
		{
			uiNearest = uiArea;
			iNearest = iFar;
		}
	}
	return (uiNearest != BEHAVIOUR_NONE) ? GetOfArea(uiNearest) : GetOfLot(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the stall nearest to it that's sold from.  It's that one, or one of theirs that they aren't at.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::FindOfStall(SInt32Vec2 sCell)
{
	uint16	uiNearest;
	uint16	ui;
	int32	iFar;
	int32	iNearest;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = mpcPeople->GetParts()->pcHomes->GetFirstStall(); ui < mpcPeople->GetParts()->pcHomes->GetOutdoors(); ui++)
	{
		if ((mpcPeople->GetArea(ui)->uiSpots == 0) || (mpcPeople->GetOwners()->GetOfArea(ui).uiKind != OW_Person))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, GetPlaceCell(mpcPeople->GetSpot(mpcPeople->GetArea(ui)->uiFirstSpot)->sPlace));
		if (iFar < iNearest)
		{
			uiNearest = ui;
			iNearest = iFar;
		}
	}
	return (uiNearest != BEHAVIOUR_NONE) ? GetOfArea(uiNearest) : GetAt(MakeCellPlace(sCell, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whose something that stands in the city is.  What people keep in a home is its household's, though the home may not be.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwning::GetOfProp(SInt32Vec2 sCell, const SCityProp* psProp)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiProp;
	uint16			uiLot;
	uint16			uiRoom;
	uint16			uiArea;

	uiProp = GetPlainProp(psProp->uiProp);
	if (IsNobodys(uiProp))
	{
		return MakeOwner(OW_Nobody);
	}
	if (IsVehicle(uiProp))
	{
		psVehicle = mpcPeople->GetVehicles()->FindAt(sCell);
		if (psVehicle != NULL)
		{
			return GetOfVehicle((uint16)(psVehicle - mpcPeople->GetVehicles()->Get(0)));
		}
	}
	if (IsStall(uiProp) && (mpcPeople->GetRoomAt(GetPlaceOfProp(sCell, psProp)) == CITY_NONE))
	{
		return FindOfStall(sCell);
	}
	uiLot = FindLotOfProp(sCell, uiProp);
	if (uiLot == CITY_NONE)
	{
		return MakeOwner(OW_City);
	}
	if (IsSign(uiProp))
	{
		return FindOfSign(sCell, uiLot);
	}
	uiRoom = mpcPeople->GetRoomAt(GetPlaceOfProp(sCell, psProp));
	if (uiRoom == CITY_NONE)
	{
		return GetOfLot(uiLot);
	}
	uiArea = (mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiHome != CITY_NONE) ? mpcPeople->GetParts()->pcHomes->GetAreaOf(mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiHome) : (uint16)BEHAVIOUR_NONE;
	if ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiArea)->uiArea == HA_Dwelling) && !IsSleepersKind(mpcPeople->GetArea(uiArea)->uiKind) && (FindValuableOf(uiProp) != VALUABLE_NONE) && (mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold != BEHAVIOUR_NONE))
	{
		return MakeOwner(OW_Household, mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold);
	}
	return GetOfRoom(uiRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// In the storey that it stands in, or the one over the highest for what's on a roof.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityOwning::GetPlaceOfProp(SInt32Vec2 sCell, const SCityProp* psProp)
{
	uint16	uiLot;
	int32	iStoreys;
	int32	iStorey;

	uiLot = mpcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	iStoreys = (uiLot != CITY_NONE) ? mpcPeople->GetParts()->pcCity->GetRecords()->GetLot(uiLot)->uiStoreys : 0;
	iStorey = 0;
	while ((iStorey < iStoreys) && (mpcPeople->GetParts()->pcCity->GetGrid()->GetStoreyLevel(sCell.x, sCell.y, iStorey + 1) <= psProp->uiLevel))
	{
		iStorey++;
	}
	return MakeCellPlace(sCell, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// bWork: of what's worked at, such as a counter, which in a shop isn't what's for whoever comes in.  BEHAVIOUR_NONE is out of doors.
//
//////////////////////////////////////////////////////////////////////////
EWhoMayUse CCityOwning::GetWhoMayUse(uint16 uiArea, bool bWork)
{
	if (uiArea == BEHAVIOUR_NONE)
	{
		return WU_Anybody;
	}
	switch (mpcPeople->GetArea(uiArea)->uiArea)
	{
	case HA_Dwelling:	return WU_Home;
	case HA_Shared:		return WU_Building;
	case HA_Staff:		return WU_Staff;
	case HA_Firm:		return WU_Staff;
	case HA_Shop:		return bWork ? WU_Staff : WU_Anybody;
	default:			return WU_Anybody;
	}
}

