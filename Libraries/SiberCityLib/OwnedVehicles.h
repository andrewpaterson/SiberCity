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
#ifndef __OWNED_VEHICLES_H__
#define __OWNED_VEHICLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityFormat.h"
#include "CityPeopleFormat.h"
#include "VehicleSales.h"


class CFileReader;
class CFileWriter;
class CCityGrid;
class CCityHomes;
class CDriveWays;
class CHouseholds;


//Whose a vehicle can be.
enum EVehicleOwner
{
	VO_Household,
	VO_Work,		//A firm's, a shop's or a works'.
	VO_City,		//The police's, a hospital's or the refuse collectors'.
	VO_Dealer,		//For sale, in one of the places that are kept for that.
};


#define HOUSEHOLD_VEHICLES	2		//A car and a scooter at most, but for what somebody brought with them, which is sold.


//Every vehicle that somebody in a city owns, and the place that it stands in.  They're made when the city's founded (CFoundingVehicles).  A firm's or a shop's
//has somebody whose work it is to drive it.  What's for sale stands in the dealers' places (CVehicleSales).
class COwnedVehicles
{
protected:
	CCityGrid*						mpcGrid;		//Which has the places.
	CDriveWays*						mpcDriveWays;	//How they're got to, or NULL.
	CArrayTemplate<SOwnedVehicle>	masVehicles;
	CArrayTemplate<uint16>			mauiParked;		//Which of them is in each place or has it kept for it, or BEHAVIOUR_NONE.
	CArrayTemplate<uint16>			mauiOwned;		//By place: whose own place it is, or BEHAVIOUR_NONE.
	size							muiOffRoads;	//The places before those that are PARKING_IN_ROAD.
	CArrayTemplate<uint8>			mauiDriven;		//By vehicle: 1 while it's on its way to its place.
	CArrayTemplate<uint16>			mauiCarOf;		//By household, as far as any has one: its first car, or BEHAVIOUR_NONE,
	CArrayTemplate<uint16>			mauiScooterOf;	//and its first scooter.
	CArrayTemplate<uint16>			mauiMore;		//The vehicles of a household that aren't the first of their kind.
	CArrayTemplate<uint16>			mauiOfPosts;	//By post, the same: what whoever has it drives.
	CVehicleSales					mcSales;

public:
	void			Init(void);
	void			Kill(void);
	bool			WriteNow(CFileWriter* pcFile);
	bool			ReadNow(CFileReader* pcFile);		//Once it's made.
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			SetGrid(CCityGrid* pcGrid, CDriveWays* pcDriveWays = NULL);
	void			Clear(void);
	bool			Add(uint16 uiPlace, uint8 uiKind, EVehicleOwner eOwner, uint16 uiOwner, uint8 uiColour);

	size			NumVehicles(void) const;
	SOwnedVehicle*	Get(size uiVehicle);
	SOwnedVehicle*	FindAt(SInt32Vec2 sCell);
	bool			IsTaxi(const SOwnedVehicle* psVehicle);
	SInt32Vec3		GetMiddle(const SOwnedVehicle* psVehicle);
	uint8			GetFacing(const SOwnedVehicle* psVehicle);
	void			Describe(CChars* pszDest, const SOwnedVehicle* psVehicle);

	uint16			GetOf(uint16 uiHousehold);
	uint16			GetCarOf(uint16 uiHousehold);
	uint16			GetScooterOf(uint16 uiHousehold);
	uint16			GetOneOf(uint16 uiHousehold, int32 iOne);
	int32			NumOf(uint16 uiHousehold);
	bool			HasMoreOf(uint16 uiHousehold, bool bScooters);
	SOwnedVehicle*	FindOf(uint16 uiHousehold);
	int32			NumOwnedBy(uint8 uiOwnerKind, uint16 uiOwner);

	void			SetPost(uint16 uiVehicle, int32 iShift, uint16 uiPost);
	uint16			GetOfPost(uint16 uiPost);
	bool			HasDrivers(void) const;

	void			SetOwner(uint16 uiVehicle, EVehicleOwner eOwner, uint16 uiOwner);
	void			Give(uint16 uiHousehold, uint16 uiInto);
	void			Lend(uint16 uiVehicle, uint16 uiHousehold, uint8 uiDays);
	bool			IsLent(const SOwnedVehicle* psVehicle) const;

	size			NumPlaces(void) const;
	size			NumOffRoads(void) const;
	SParkingPlace*	GetPlace(size uiPlace);
	uint16			GetParked(size uiPlace);
	uint16			GetOwnerOfPlace(uint16 uiPlace);
	bool			IsOutside(const SOwnedVehicle* psVehicle);
	int32			GetAway(uint16 uiPlace, SInt32Vec2 sNear);

	bool			IsFree(uint16 uiPlace, uint8 uiFor = PARKING_FOR_ANY);
	bool			IsFreeForKind(uint16 uiPlace, uint8 uiKind);
	size			NumFree(uint8 uiFor = PARKING_FOR_ANY);
	uint16			FindPlace(SInt32Vec2 sNear, int32 iFar, uint8 uiFor = PARKING_FOR_ANY);
	uint16			FindPlaceOfKind(uint8 uiKind, SInt32Vec2 sNear, int32 iFar);
	uint16			FindPlaceFor(uint16 uiVehicle, SInt32Vec2 sNear, int32 iFar, bool bBack);
	bool			IsAnyInRoadBy(uint16 uiPlace);
	uint16			FindLeastWalk(SInt32Vec2 sNear, int32 iFar, uint8 uiFor, int32* piWalk);

	void			Keep(uint16 uiPlace, uint16 uiVehicle);
	void			Release(uint16 uiPlace);
	void			MoveTo(uint16 uiVehicle, uint16 uiPlace);
	void			SetDriven(uint16 uiVehicle, bool bDriven);
	bool			IsDriven(size uiVehicle);

	CDriveWays*		GetDriveWays(void);
	CVehicleSales*	GetSales(void);

protected:
	void			FindOwners(void);
	void			AddOwner(uint16 uiVehicle);
	void			PutIn(CArrayTemplate<uint16>* pauiOf, uint16 ui, uint16 uiVehicle);
};


#endif // __OWNED_VEHICLES_H__

