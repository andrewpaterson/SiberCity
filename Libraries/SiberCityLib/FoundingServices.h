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
#ifndef __FOUNDING_SERVICES_H__
#define __FOUNDING_SERVICES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CBusShifts;
class CCityBehaviour;
class CCityFounding;
class CPeoplePlan;
struct SJobless;


//Those who drive and look after a city as it begins, by day and by night: drivers of vans, buses and taxis, the police, the staff of stations, park keepers, and
//ambulances and clinics.
class CFoundingServices
{
protected:
	CCityFounding*	mpcFounding;	//Whose it is.  It has this.
	CCityBehaviour*	mpcPeople;

public:
	void		Init(CCityFounding* pcFounding);

	void		AddDrivers(void);
	void		AddBusDrivers(void);
	void		AddStationStaff(void);
	void		AddMedics(CPeoplePlan* pcPlan);
	void		AddTaxis(void);
	void		AddParkKeepers(void);
	void		AddCots(void);

protected:
	bool		IsPostAt(uint16 uiArea, uint32 uiSpot);
	uint32		FindDriversSpot(uint16 uiArea);
	uint16		AddDriver(uint16 uiVehicle, int32 iShift);
	void		AddArmoured(void);
	uint16		FindLargestStation(CArrayTemplate<uint16>* pauiOfficers);
	void		AddDriversOf(CArrayTemplate<SJobless>* pasFree, uint16 uiVehicle);
	void		FindSteadyJobless(CArrayTemplate<SJobless>* pasDest);
	void		AddStationPost(CArrayTemplate<SJobless>* pasFree, uint16 uiTask, SInt32Vec2 sFoot, int32 iShift, int32 iDayOff);
	uint32		FindBoothBy(SInt32Vec2 sFoot);
	size		FindNearestTo(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sCell, int32 iMost);
	size		FindBusDriver(CArrayTemplate<SJobless>* pasFree, CBusShifts* pcShifts, size uiShift);
	bool		FindTaxiRank(uint16 uiKept, SInt32Vec2 sHome, CArrayTemplate<SInt32Vec2>* pasRanks, SPlace* psDest);
	void		FindMedics(CPeoplePlan* pcPlan, CArrayTemplate<SJobless>* pasFree);
	void		AddMedicsAt(SPlace sPlace, CArrayTemplate<SJobless>* pasFree);
	void		GiveToNearest(uint16 uiPost, CArrayTemplate<SJobless>* pasFree);
	void		AddNightClinics(CArrayTemplate<SJobless>* pasFree);
	int32		CountPlantsBy(SInt32Vec2 sCell);
	uint32		FindMedicsChair(uint16 uiClinic);
	uint16		FindClinicNear(SInt32Vec2 sMiddle);
	void		AddNightMedics(uint16 uiClinic, CArrayTemplate<SJobless>* pasFree);
	SInt32Vec2	FindRankSpot(SInt32Vec2 sFoot, CArrayTemplate<SInt32Vec2>* pasRanks);
};


#endif // __FOUNDING_SERVICES_H__

