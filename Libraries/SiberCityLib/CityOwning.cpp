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
#include "City.h"
#include "CityPlaces.h"
#include "Props.h"
#include "Valuables.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityOwners* CCityBehaviour::GetOwners(void) { return &mcOwners; }
SOwner CCityBehaviour::GetOwnerOfLot(uint16 uiLot) { return FindResident(mcOwners.GetOfLot(uiLot), CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives in the home that's meant, where it's theirs.  A house that's empty is some corporation's that sells it, and a shack or a
// squat that is isn't anybody's.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::FindResident(SOwner sOwner, uint16 uiHome)
{
	SCityHome*	psHome;
	uint16		uiArea;
	uint16		uiHousehold;

	if ((sOwner.uiKind != OW_Resident) && (sOwner.uiKind != OW_Home))
	{
		return sOwner;
	}
	uiHome = (sOwner.uiKind == OW_Home) ? sOwner.uiWhich : uiHome;
	psHome = msParts.pcCity->GetRooms()->GetHome(uiHome);
	uiArea = msParts.pcHomes->GetAreaOf(uiHome);
	uiHousehold = (uiArea != BEHAVIOUR_NONE) ? mpHouseholds->GetDwelling(uiArea)->uiHousehold : (uint16)BEHAVIOUR_NONE;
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
SOwner CCityBehaviour::GetSellerOfHome(uint16 uiHome) { return (mcOwners.NumCorporations() == 0) ? MakeOwner(OW_Nobody) : MakeOwner(OW_Corporation, mcOwners.PickCorporation(HashMix32(muiSeed + uiHome))); }


//////////////////////////////////////////////////////////////////////////
//
// Whose what stands there is, whether it's a home, a shop, a firm or what's everybody's in a building.  Never one of those kinds of owner
// that say to look elsewhere.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::GetOwnerOfArea(uint16 uiArea)
{
	SOwner	sOwner;

	sOwner = mcOwners.GetOfArea(uiArea);
	if ((sOwner.uiKind == OW_Resident) && (mpHouseholds->GetDwelling(uiArea)->uiHousehold != BEHAVIOUR_NONE))
	{
		return MakeOwner(OW_Household, mpHouseholds->GetDwelling(uiArea)->uiHousehold);
	}
	return FindResident(sOwner, GetArea(uiArea)->uiHome);
}


//////////////////////////////////////////////////////////////////////////
//
// A squat's, which several have a place in, is nobody's of them more than the others'.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::GetOwnerOfRoom(uint16 uiRoom)
{
	SCityRoom*	psRoom;

	psRoom = msParts.pcCity->GetRooms()->GetRoom(uiRoom);
	return (psRoom->uiHome != CITY_NONE) ? FindResident(mcOwners.GetOfHome(psRoom->uiHome), psRoom->uiHome) : GetOwnerOfLot(psRoom->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// The room's there, or the land's.  A road, a pavement and what's over them are the city's.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::GetOwnerAt(SPlace sPlace)
{
	SInt32Vec2	sCell;
	uint16		uiRoom;
	uint16		uiLot;

	uiRoom = GetRoomAt(sPlace);
	if (uiRoom != CITY_NONE)
	{
		return GetOwnerOfRoom(uiRoom);
	}
	sCell = GetPlaceCell(sPlace);
	uiLot = msParts.pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	return (uiLot != CITY_NONE) ? GetOwnerOfLot(uiLot) : MakeOwner(OW_City);
}


//////////////////////////////////////////////////////////////////////////
//
// A firm's or a dealer's is whose that place of work is.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::GetOwnerOfVehicle(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mcVehicles.Get(uiVehicle);
	if (psVehicle->uiOwnerKind == VO_Household)
	{
		return MakeOwner(OW_Household, psVehicle->uiOwner);
	}
	return (((psVehicle->uiOwnerKind == VO_Work) || (psVehicle->uiOwnerKind == VO_Dealer)) && (psVehicle->uiOwner != BEHAVIOUR_NONE)) ? GetOwnerOfArea(psVehicle->uiOwner) : MakeOwner(OW_City);
}


//////////////////////////////////////////////////////////////////////////
//
// The lot that a thing's on, or that has the wall that it hangs on.  CITY_NONE for the street's.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindLotOfProp(SInt32Vec2 sCell, uint16 uiProp)
{
	static const SInt32Vec2	asSides[] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
	uint16					uiLot;
	size					ui;

	uiLot = msParts.pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	for (ui = 0; (uiLot == CITY_NONE) && (IsHung(uiProp) || IsSign(uiProp)) && (ui < 4); ui++)
	{
		uiLot = msParts.pcCity->GetRooms()->GetLotAt(sCell.x + asSides[ui].x, sCell.y + asSides[ui].y);
	}
	return uiLot;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the shop whose door is nearest to it, of those in that building.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::FindOwnerOfSign(SInt32Vec2 sCell, uint16 uiLot)
{
	SLotRooms*	psRooms;
	uint16		uiArea;
	uint16		uiNearest;
	uint16		ui;
	int32		iFar;
	int32		iNearest;

	psRooms = msParts.pcCity->GetRooms()->GetLot(uiLot);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = psRooms->uiFirstHome; ui < psRooms->uiFirstHome + psRooms->uiHomes; ui++)
	{
		uiArea = msParts.pcHomes->GetAreaOf(ui);
		if ((uiArea == BEHAVIOUR_NONE) || (GetArea(uiArea)->uiArea != HA_Shop))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, msParts.pcHomes->GetShopDoor(uiArea));
		if (iFar < iNearest)
		{
			uiNearest = uiArea;
			iNearest = iFar;
		}
	}
	return (uiNearest != BEHAVIOUR_NONE) ? GetOwnerOfArea(uiNearest) : GetOwnerOfLot(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the stall nearest to it that's sold from.  It's that one, or one of theirs that they aren't at.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::FindOwnerOfStall(SInt32Vec2 sCell)
{
	uint16	uiNearest;
	uint16	ui;
	int32	iFar;
	int32	iNearest;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = msParts.pcHomes->GetFirstStall(); ui < msParts.pcHomes->GetOutdoors(); ui++)
	{
		if ((GetArea(ui)->uiSpots == 0) || (mcOwners.GetOfArea(ui).uiKind != OW_Person))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, GetPlaceCell(GetSpot(GetArea(ui)->uiFirstSpot)->sPlace));
		if (iFar < iNearest)
		{
			uiNearest = ui;
			iNearest = iFar;
		}
	}
	return (uiNearest != BEHAVIOUR_NONE) ? GetOwnerOfArea(uiNearest) : GetOwnerAt(MakeCellPlace(sCell, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whose something that stands in the city is.  What people keep in a home is its household's, though the home may not be.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityBehaviour::GetOwnerOfProp(SInt32Vec2 sCell, const SCityProp* psProp)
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
		psVehicle = mcVehicles.FindAt(sCell);
		if (psVehicle != NULL)
		{
			return GetOwnerOfVehicle((uint16)(psVehicle - mcVehicles.Get(0)));
		}
	}
	if (IsStall(uiProp) && (GetRoomAt(GetPlaceOfProp(sCell, psProp)) == CITY_NONE))
	{
		return FindOwnerOfStall(sCell);
	}
	uiLot = FindLotOfProp(sCell, uiProp);
	if (uiLot == CITY_NONE)
	{
		return MakeOwner(OW_City);
	}
	if (IsSign(uiProp))
	{
		return FindOwnerOfSign(sCell, uiLot);
	}
	uiRoom = GetRoomAt(GetPlaceOfProp(sCell, psProp));
	if (uiRoom == CITY_NONE)
	{
		return GetOwnerOfLot(uiLot);
	}
	uiArea = (msParts.pcCity->GetRooms()->GetRoom(uiRoom)->uiHome != CITY_NONE) ? msParts.pcHomes->GetAreaOf(msParts.pcCity->GetRooms()->GetRoom(uiRoom)->uiHome) : (uint16)BEHAVIOUR_NONE;
	if ((uiArea != BEHAVIOUR_NONE) && (GetArea(uiArea)->uiArea == HA_Dwelling) && !IsSleepersKind(GetArea(uiArea)->uiKind) && (FindValuableOf(uiProp) != VALUABLE_NONE) && (mpHouseholds->GetDwelling(uiArea)->uiHousehold != BEHAVIOUR_NONE))
	{
		return MakeOwner(OW_Household, mpHouseholds->GetDwelling(uiArea)->uiHousehold);
	}
	return GetOwnerOfRoom(uiRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// In the storey that it stands in, or the one over the highest for what's on a roof.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetPlaceOfProp(SInt32Vec2 sCell, const SCityProp* psProp)
{
	uint16	uiLot;
	int32	iStoreys;
	int32	iStorey;

	uiLot = msParts.pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	iStoreys = (uiLot != CITY_NONE) ? msParts.pcCity->GetRecords()->GetLot(uiLot)->uiStoreys : 0;
	iStorey = 0;
	while ((iStorey < iStoreys) && (msParts.pcCity->GetGrid()->GetStoreyLevel(sCell.x, sCell.y, iStorey + 1) <= psProp->uiLevel))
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
EWhoMayUse CCityBehaviour::GetWhoMayUse(uint16 uiArea, bool bWork)
{
	if (uiArea == BEHAVIOUR_NONE)
	{
		return WU_Anybody;
	}
	switch (GetArea(uiArea)->uiArea)
	{
	case HA_Dwelling:	return WU_Home;
	case HA_Shared:		return WU_Building;
	case HA_Staff:		return WU_Staff;
	case HA_Firm:		return WU_Staff;
	case HA_Shop:		return bWork ? WU_Staff : WU_Anybody;
	default:			return WU_Anybody;
	}
}
