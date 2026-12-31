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
#ifndef __CITY_FOUNDING_H__
#define __CITY_FOUNDING_H__
#include "BusShifts.h"
#include "CityBehaviour.h"


//Somewhere that still wants people: a lot that isn't gone into, or places of one kind in one firm.
struct SCityWork
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint8	uiKind;		//Of work, or WORK_KIND_NONE.
	uint32	uiSpot;		//The last of its spots that's taken, or HOME_SPOTS_NONE.
	uint8	uiShift;	//How many shifts of that one are, 0 for all of them.
	uint16	uiPlaces;	//That are left,
	uint16	uiFilled;	//and that aren't.
	uint16	uiLast;		//The last post there that somebody got, or BEHAVIOUR_NONE.
};


//Somebody who could work and has nowhere to.
struct SJobless
{
	uint16		uiWho;
	SInt32Vec2	sHome;	//The street by their door.
};


//How far it is to everyone's work from everyone's home, in game cells.
struct SWorkWays
{
	CArrayTemplate<uint16>	auiHome;	//By person: the row that they live at,
	CArrayTemplate<uint16>	auiWork;	//and the column that they work at.
	CArrayTemplate<uint16>	auiMost;	//How far a ride can be for their work's hours,
	CArrayTemplate<uint16>	auiFar;		//By row, then by column, on foot,
	CArrayTemplate<uint16>	auiRide;	//and by bus or train while they run.
	size					uiAcross;

	void	Init(size uiWhos);
	void	Kill(void);

	int32	Get(uint16 uiWho, uint16 uiWorks);
	int32	GetSquared(uint16 uiWho, uint16 uiWorks);
};


//Two posts at one place of work, whose people know each other.
struct SWorkmates
{
	uint16	uiPost;
	uint16	uiBefore;
};


//Where children go: the rooms of one storey of a school, or a whole one that isn't gone into.
struct SCitySchool
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint32	uiDesk;		//The spot of the next that nobody has, HOME_SPOTS_NONE when there are no more.
};


//Puts the first people in a city: their homes, work, schools, ties and belongings, and has them in the middle of a day.  It's
//made for that and dropped (CCityBehaviour::Init): whatever happens to them after it is CCityBehaviour's.
class CCityFounding
{
protected:
	CCityBehaviour*	mpcPeople;
	SCityParts		msParts;
	SInt32Vec2		msRidesFrom;	//The front door that maiRides are from: most who look for work leave by the same one as whoever did before.
	CArrayTemplate<int32>	maiRides;	//How long it takes from there to each workplace by bus or train (GetRideTicks).

public:
	void		Make(CCityBehaviour* pcPeople, CPeoplePlan* pcPlan, uint16 uiMinute);

protected:
	void		AddDwellings(void);
	void		AddGangs(void);
	void		AddGang(uint8 uiKind, uint16 uiFrom);
	void		AddStreets(void);
	void		FillGangs(void);
	void		AddGrudges(void);
	void		AddFamilies(void);
	bool		FindFront(SFamily* psFamily, uint16* puiBoss);
	bool		IsFront(uint16 uiArea);
	uint16		FindWorkshop(void);
	void		AddSlumStreets(uint8 uiGang);
	bool		FindShopStreets(CArrayTemplate<SInt32Vec2>* pasMiddles, SInt32Vec2* psDest);
	void		AddStreetsAround(uint8 uiGang, SInt32Vec2 sMiddle, int32 iSquares);
	void		AddPeople(CPeoplePlan* pcPlan);
	void		AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason);
	uint16		GetNearInNumber(uint16 uiWho, int16 iFar);
	uint16		FindFriend(uint16 uiWho);
	void		AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho);
	void		AddTies(CPeoplePlan* pcPlan);
	void		AddBelongings(void);
	void		AddVehicles(void);
	void		MakeLoans(void);
	void		AddThings(uint16 uiHousehold);
	bool		IsGoneInto(size uiLot);
	void		FindWorkplaces(CArrayTemplate<SCityWork>* pasWork);
	void		FindSchools(CArrayTemplate<SCitySchool>* pasSchools);
	uint16		AddPostAt(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank, uint32 uiSpot);
	uint16		AddPostIn(SCityWork* psWork, uint16 uiWage);
	bool		IsShortOfStaff(SCityWork* psWork);
	bool		IsPoliceWork(SCityWork* psWork);
	bool		IsPrisonWork(SCityWork* psWork);
	bool		IsStallWork(SCityWork* psWork);
	void		FindRides(SInt32Vec2 sHome, CArrayTemplate<SCityWork>* pasWork);
	bool		IsRareWork(SCityWork* psWork);
	bool		AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SWorkmates>* pasWorkmates, uint8 uiHomeKind);
	void		AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools);
	void		FillShop(SCityWork* psWork, CArrayTemplate<SJobless>* pasFree);
	void		FillShops(CArrayTemplate<SCityWork>* pasWork);
	void		FindJobless(CArrayTemplate<SJobless>* pasFree);
	int32		GetRideMostIn(SCityWork* psWork);
	size		FindNearestFree(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sDoor, int32 iRideMost);
	SInt32Vec2	GetDoorOf(uint16 uiLot);
	void		FillNightWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers);
	void		FillHardWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost);
	bool		FillPlace(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers);
	bool		FillByAnother(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost);
	size		FindNearestSeeker(CArrayTemplate<SJobless>* pasSeekers, SInt32Vec2 sWork, int32 iRideMost);
	void		FindDayWorkers(SCityWork* psWork, int32 iRideMost, CArrayTemplate<uint16>* pauiDest);
	void		AddDrivers(void);
	void		AddArmoured(void);
	void		AddDriversOf(CArrayTemplate<SJobless>* pasFree, uint16 uiVehicle);
	uint16		FindLargestStation(CArrayTemplate<uint16>* pauiOfficers);
	void		AddBusDrivers(void);
	void		FindSteadyJobless(CArrayTemplate<SJobless>* pasDest);
	void		AddStationStaff(void);
	void		AddStationPost(CArrayTemplate<SJobless>* pasFree, uint16 uiTask, SInt32Vec2 sFoot, int32 iShift, int32 iDayOff);
	uint32		FindBoothBy(SInt32Vec2 sFoot);
	size		FindNearestTo(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sCell, int32 iMost);
	size		FindBusDriver(CArrayTemplate<SJobless>* pasFree, CBusShifts* pcShifts, size uiShift);
	bool		FindTaxiRank(uint16 uiKept, SInt32Vec2 sHome, CArrayTemplate<SInt32Vec2>* pasRanks, SPlace* psDest);
	void		AddMedics(CPeoplePlan* pcPlan);
	void		FindMedics(CPeoplePlan* pcPlan, CArrayTemplate<SJobless>* pasFree);
	void		AddMedicsAt(SPlace sPlace, CArrayTemplate<SJobless>* pasFree);
	SInt32Vec2	FindRankSpot(SInt32Vec2 sFoot, CArrayTemplate<SInt32Vec2>* pasRanks);
	void		GiveToNearest(uint16 uiPost, CArrayTemplate<SJobless>* pasFree);
	void		AddNightClinics(CArrayTemplate<SJobless>* pasFree);
	uint16		FindClinicNear(SInt32Vec2 sMiddle);
	uint32		FindMedicsChair(uint16 uiClinic);
	void		AddNightMedics(uint16 uiClinic, CArrayTemplate<SJobless>* pasFree);
	void		AddTaxis(void);
	bool		IsPostAt(uint16 uiArea, uint32 uiSpot);
	uint32		FindDriversSpot(uint16 uiArea);
	uint16		AddDriver(uint16 uiVehicle, int32 iShift);
	void		ShareOutWork(void);
	void		MeasureWays(SWorkWays* psDest, CArrayTemplate<uint16>* pauiWorkers);
	uint16		AddCellOnce(CArrayTemplate<SInt32Vec2>* pasCells, SInt32Vec2 sCell);
	uint16		FindSwap(uint16 uiWho, CArrayTemplate<uint16>* pauiWorkers, SWorkWays* psWays, size uiFirst, size uiEvery);
	void		SwapPosts(uint16 uiWho, uint16 uiOther);
	void		AddWorkmates(CArrayTemplate<SWorkmates>* pasWorkmates);
	void		AddVacancies(CArrayTemplate<SCityWork>* pasWork);
	void		AddCots(void);
	void		AddPosts(CPeoplePlan* pcPlan);
	void		MeasureEveryWay(void);
	void		PutWhereTheyAre(uint16 uiWho);
	void		PassTime(uint16 uiMinutes);
	void		Begin(uint16 uiMinute);
};


#endif // __CITY_FOUNDING_H__

