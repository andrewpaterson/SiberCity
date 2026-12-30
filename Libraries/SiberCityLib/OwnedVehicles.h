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


//How one of a household gets to work, who has the farthest to go.
struct SCommute
{
	SInt32Vec2	sHome;		//Game cells.
	SInt32Vec2	sWork;
	int32		iFar;		//Between them, 0 if nobody goes to any,
	int32		iTicks;		//and how long it takes without a car.
	bool		bTeen;		//One of them is a teenager,
	bool		bChild;		//or a small child.
};


#define HOUSEHOLD_VEHICLES	2		//A car and a scooter at most, but for what somebody brought with them, which is sold.


//Somewhere that a dealer's cars stand.
struct SSalePlace
{
	uint16	uiPlace;
	uint16	uiDealer;	//Their shop's area.
};


//Every vehicle that somebody in a city owns, and the place that it stands in.  They're made when the city's founded, each near whoever
//has it where it can be driven from, and some of the places are left free.  A firm's or a shop's has somebody whose work it is to drive it.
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
	CArrayTemplate<SSalePlace>		masSales;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			SetGrid(CCityGrid* pcGrid, CDriveWays* pcDriveWays = NULL);
	void			MakeWork(CCityHomes* pcHomes, uint32 uiSeed);
	bool			MakeArmoured(CCityHomes* pcHomes, uint16 uiStation);
	void			MakeHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);
	uint16			AddTaxi(uint16 uiPlace, uint16 uiHousehold);
	bool			IsTaxi(const SOwnedVehicle* psVehicle);
	void			SetPost(uint16 uiVehicle, int32 iShift, uint16 uiPost);
	void			Give(uint16 uiHousehold, uint16 uiInto);
	void			SetOwner(uint16 uiVehicle, EVehicleOwner eOwner, uint16 uiOwner);
	void			Lend(uint16 uiVehicle, uint16 uiHousehold, uint8 uiDays);
	bool			IsLent(const SOwnedVehicle* psVehicle) const;

	void			FindDealers(CCityHomes* pcHomes);
	size			NumSales(void) const;
	SSalePlace*		GetSale(size ui);
	int32			NumOwnedBy(uint8 uiOwnerKind, uint16 uiOwner);
	uint16			GetDealerAt(uint16 uiPlace);
	uint16			FindPlaceToSell(uint16 uiDealer, uint8 uiKind);
	uint16			GetAsked(uint8 uiKind, uint16 uiPlace);
	uint16			AddStock(uint16 uiDealer, uint32 uiChance);

	size			NumVehicles(void) const;
	size			NumPlaces(void) const;
	size			NumOffRoads(void) const;
	SOwnedVehicle*	Get(size uiVehicle);
	SOwnedVehicle*	FindAt(SInt32Vec2 sCell);
	uint16			GetOf(uint16 uiHousehold);
	uint16			GetCarOf(uint16 uiHousehold);
	uint16			GetScooterOf(uint16 uiHousehold);
	uint16			GetOneOf(uint16 uiHousehold, int32 iOne);
	int32			NumOf(uint16 uiHousehold);
	bool			HasMoreOf(uint16 uiHousehold, bool bScooters);
	SOwnedVehicle*	FindOf(uint16 uiHousehold);
	uint16			GetOfPost(uint16 uiPost);
	bool			HasDrivers(void) const;
	uint16			FindPlace(SInt32Vec2 sNear, int32 iFar, uint8 uiFor = PARKING_FOR_ANY);
	int32			GetAway(uint16 uiPlace, SInt32Vec2 sNear);
	uint16			GetOwnerOfPlace(uint16 uiPlace);
	uint16			FindPlaceOfKind(uint8 uiKind, SInt32Vec2 sNear, int32 iFar);
	uint16			FindPlaceFor(uint16 uiVehicle, SInt32Vec2 sNear, int32 iFar, bool bBack);
	void			Keep(uint16 uiPlace, uint16 uiVehicle);
	void			Release(uint16 uiPlace);
	void			MoveTo(uint16 uiVehicle, uint16 uiPlace);
	void			SetDriven(uint16 uiVehicle, bool bDriven);
	bool			IsDriven(size uiVehicle);
	SInt32Vec3		GetMiddle(const SOwnedVehicle* psVehicle);
	uint8			GetFacing(const SOwnedVehicle* psVehicle);
	SParkingPlace*	GetPlace(size uiPlace);
	uint16			GetParked(size uiPlace);
	bool			IsFree(uint16 uiPlace, uint8 uiFor = PARKING_FOR_ANY);
	void			Describe(CChars* pszDest, const SOwnedVehicle* psVehicle);

protected:
	void			AddCitys(CCityHomes* pcHomes, uint32 uiSeed);
	uint16			FindKeeper(CCityHomes* pcHomes, uint16 uiPlace, uint8 uiKind);
	void			AddWork(CCityHomes* pcHomes, uint32 uiSeed);
	void			AddCommuters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, CArrayTemplate<uint16>* pauiAtWork, uint32 uiSeed);
	uint16			FindPlaceAtWork(uint16 uiAtHome, SCommute* psCommute);
	size			NumMayHaveCars(CHouseholds* pcHouseholds);
	void			AddCar(uint16 uiPlace, uint16 uiHousehold, bool bSaloon, uint32 uiChance);
	bool			Add(uint16 uiPlace, uint8 uiKind, EVehicleOwner eOwner, uint16 uiOwner, uint8 uiColour);
	void			FindOwners(void);
	void			AddOwner(uint16 uiVehicle);
	void			PutIn(CArrayTemplate<uint16>* pauiOf, uint16 ui, uint16 uiVehicle);
	void			AddForSale(uint32 uiSeed);
	void			AddCouriers(CCityHomes* pcHomes, uint32 uiSeed);
	void			AddSecondScooters(CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);
	bool			AddScooter(SInt32Vec2 sHome, int32 iFar, uint16 uiHousehold, uint32 uiChance);
	void			AddScooters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);
	void			AddScootersFor(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed, int32 iFar, int32 iLeast, size* puiMay);
	uint16			FindDealer(CCityHomes* pcHomes, uint16 uiPlace);
	size			NumFree(uint8 uiFor = PARKING_FOR_ANY);
};


int32		GetCarChance(uint8 uiHomeKind);
int32		GetScooterChance(uint8 uiHomeKind);


#endif // __OWNED_VEHICLES_H__

