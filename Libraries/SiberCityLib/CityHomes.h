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
#ifndef __CITY_HOMES_H__
#define __CITY_HOMES_H__
#include "ProceduralLib/BehaviourOffers.h"
#include "CityMaker.h"
#include "RoomSpots.h"
#include "WorkTables.h"


#define HOME_SPOTS_NONE		0xffffffffUL
#define HOME_NOBODYS		0xff		//The role of a bed that nobody has.
#define SHOPS_NEAR			3			//How many of each service people know of.


//What a list of offers is of.
enum EHomeArea
{
	HA_Dwelling,		//A home, or one place to sleep in a room of pods or of bunks.
	HA_Shared,			//The rooms of a lot that are everybody's.
	HA_Staff,			//What's in an office building for everyone who works there: its canteen, its guard's desk.
	HA_Firm,			//One firm's rooms.
	HA_Shop,			//One shop's rooms, or a hospital's, a police station's or a shrine's on one storey: anybody can come in.  Or a food
						//stall in the street, which has no home.
	HA_Outdoors,		//The benches and vending machines in the streets, the yards and the parks, all in one.
};


//Somewhere with offers of its own.  Its number is that of their list.
struct SHomeArea
{
	uint32		uiFirstSpot;	//Its spots are together.
	uint16		uiSpots;
	uint16		uiLot;			//CITY_NONE for what's out of doors.
	uint16		uiHome;			//CITY_NONE but for a dwelling, a firm or a shop.
	uint16		uiShared;		//The lot's area for a dwelling or for work, or BEHAVIOUR_NONE.
	uint16		uiStaff;		//The same, of what's for those who work there.
	uint16		uiToilet;		//That with the toilet nearest to a stall, or BEHAVIOUR_NONE.
	uint32		uiServices;		//What a shop's for: a bit for each EShopService.
	uint8		uiArea;			//EHomeArea.
	uint8		uiKind;			//EHomeKind.
	uint8		uiBeds;			//How many can live there, not counting
	uint8		uiCots;			//those who'd have one of these.
	bool		bLate;			//A stall by a bar or the subway, which is there until the small hours.
};


//Which of a room's spots an area has.
#define SPOTS_BEDS		0x01
#define SPOTS_POSTS		0x02	//Where someone works.  Nobody else sits there.
#define SPOTS_OTHERS	0x04
#define SPOTS_ROUND		0x08	//Somewhere on its floor for whoever does the rounds.


//The homes that people can live in and the firms they can work in, and what can be done where in each: from what stands in
//their rooms.  A home that can't be walked to isn't one.
class CCityHomes
{
protected:
	CCityMaker*					mpcCity;
	CIndoorWays*				mpcWays;
	CFootPaths*					mpcPaths;
	CArrayTemplate<SHomeArea>	masAreas;		//Dwellings first, then what's shared, then work.
	CArrayTemplate<SRoomSpot>	masSpots;
	CArrayTemplate<SRoomSpot>	masFound;		//Each room's, while they're made.
	CArrayTemplate<uint32>		mauiFound;		//Where each room's start in it, and one more: where they end.
	CArrayTemplate<uint32>		mauiOfferSpots;	//Which each offer is of.
	CArrayTemplate<uint32>		mauiNextAlike;	//By spot, once they're made, the next of its area for the same task, or HOME_SPOTS_NONE.
	CArrayTemplate<uint64>		mauiTasks;		//By area, once they're made, a bit for each task done in it, by its lowest six bits.
	CArrayTemplate<uint8>		mauiServices;	//By spot, once they're made, the service that its task is of (GetServiceOf).
	CArrayTemplate<uint8>		mauiWorkKinds;	//The same, what someone works as at it, or WORK_KIND_NONE.
	CArrayTemplate<uint32>		mauiOffices;	//The spot in each work office where work's found.
	CArrayTemplate<uint16>		mauiHomeAreas;	//By home: its area, or BEHAVIOUR_NONE.
	CArrayTemplate<uint16>		mauiSharedAreas;	//The same, by lot.
	CArrayTemplate<uint16>		mauiNear;		//By lot, SHOPS_NEAR for each service, the nearest on foot first.
	size						muiDwellings;
	uint16						muiOutdoors;	//The area of what's out of doors.
	uint16						muiStalls;		//The first that's a stall.  They're all together, up to muiOutdoors.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityMaker* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths);
	void		AddOffers(COfferTable* pcOffers);

	size		NumDwellings(void) const;
	size		NumAreas(void) const;
	SHomeArea*	GetArea(size uiArea);
	SRoomSpot*	GetSpot(uint32 uiSpot);
	size		NumSpots(void) const;
	size		NumOffices(void) const;
	uint32		GetOffice(size uiOffice);
	uint8		GetService(uint32 uiSpot);
	uint32		GetSpotOfOffer(uint32 uiOffer);
	uint32		FindSpot(uint16 uiArea, uint8 uiAt, uint32 uiAfter = HOME_SPOTS_NONE);
	uint32		FindSpotAt(uint16 uiArea, SPlace sPlace);
	uint32		FindFloorSpot(uint16 uiArea, int32 iWhich);
	uint32		FindTaskSpot(uint16 uiArea, uint16 uiTask, uint32 uiAfter = HOME_SPOTS_NONE);
	uint8		GetWorkKindOf(uint32 uiSpot);
	bool		IsWorkLot(size uiLot);
	bool		IsAllSleepers(uint16 uiLot);
	uint16		GetAreaOf(uint16 uiHome);
	uint16		GetAreaAt(SPlace sPlace);
	uint16		GetOutdoors(void) const;
	bool		IsStall(uint16 uiArea);
	uint16		GetFirstStall(void) const;
	SInt32Vec2	GetShopDoor(uint16 uiShop);
	uint16		GetNearShop(uint16 uiLot, uint8 uiService, int32 iWhich);
	uint32		PickSpot(uint16 uiArea, uint8 uiAt, uint32 uiChance);

protected:
	bool		IsReached(SCityHome* psHome);
	void		MakeLot(size uiLot, CArrayTemplate<uint16>* pauiShared);
	void		MakeHome(uint16 uiHome);
	void		MakeSleepers(uint16 uiHome, uint32 uiFridge);
	void		MakeShared(uint16 uiLot);
	void		MakeWork(uint16 uiLot, uint16 uiShared);
	uint16		MakeStaff(uint16 uiLot, uint16 uiShared);
	void		FindNextAlike(void);
	uint8		FindWorkKindOf(uint32 uiSpot);
	void		KeepMost(void);
	void		AddArea(EHomeArea eArea, size uiLot, uint16 uiHome);
	void		AddSpot(const SRoomSpot* psSpot);
	void		AddRoom(uint16 uiRoom, uint8 uiWhich);
	void		AddLarder(uint32 uiFridge);
	void		AddBedSeat(void);
	void		AddMainFloor(void);
	void		SetSeats(void);
	uint8		GetHomeKindOf(uint16 uiRoom);
	bool		SetForRoom(SRoomSpot* psSpot, uint8 uiRoom, int32 iChairs);
	void		SetServices(void);
	void		AddCorner(uint16 uiHome);
	void		AddOutdoors(void);
	void		AddStalls(void);
	uint16		FindLotBy(SInt32Vec2 sCell);
	bool		IsNearBar(SInt32Vec2 sCell);
	uint16		FindToilet(SInt32Vec2 sCell);
	void		FindShops(void);
};


bool	IsSleepersKind(uint8 uiKind);


#endif // __CITY_HOMES_H__

