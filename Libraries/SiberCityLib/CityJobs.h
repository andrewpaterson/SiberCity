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
#ifndef __CITY_JOBS_H__
#define __CITY_JOBS_H__
#include "ProceduralLib/PersonJobs.h"


class CCityBehaviour;


//The same in a city: which bank or home it's to be, whose car they take, and where each of them stands and goes.
class CCityJobs : public CPersonJobs
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	bool	FindHomeRobbery(SJob* psDest);
	bool	FindBankJob(SJob* psDest);
	uint16	FindJobCar(uint16 uiDriver, SPlace sBy);
	bool	StartCar(uint16 uiWho) override;
	uint16	GetCarOf(uint16 uiWho, bool bDrives);
	bool	IsCrewComing(uint16 uiDriver);
	bool	FindForJob(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	bool	FindForGetaway(uint16 uiWho, uint8 uiAt, SStepAt* psAt);

protected:
	bool	Find(SJob* psDest) override;
	uint8	OpenFor(SJob* psJob) override;
	SPlace	FindInVault(uint16 uiBank);
	bool	FindJobCrew(SJob* psJob) override;
	bool	IsCarFor(SJob* psJob) override;
	bool	IsOn(SJob* psJob) override;
	void	GoesIn(SJob* psJob) override;
	void	FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest) override;
	void	TakeFor(SJob* psJob) override;
	int32	GetWorthRobbing(uint16 uiDwelling, uint8 uiGang, uint8* puiWhy);
	void	FindCrew(uint8 uiGang, SPlace sBy, int32 iMost, int32 iComes, int32 iWalks, CArrayTemplate<uint16>* pauiDest);
	void	IsAway(SJob* psJob) override;
};


#endif // __CITY_JOBS_H__

