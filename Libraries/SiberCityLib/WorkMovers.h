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
#ifndef __WORK_MOVERS_H__
#define __WORK_MOVERS_H__
#include "AreaMover.h"
#include "LiftPictures.h"
#include "WorkPictures.h"
#include "BaseLib/ArrayTemplate.h"


class CAreaMovers;
class CCityBehaviour;
class CCitySimulation;
struct SOutsiderWork;
struct SRoomCore;
class CLiftCars;


//What goes up and down buildings in an area, their lifts and the cradles that windows are cleaned from, and the outsiders at work in it, found for
//CAreaMovers.
class CWorkMovers
{
protected:
	CAreaMovers*				mpcMovers;	//Whose it is.  It has this.
	CLiftPictures				mcLiftPictures;
	CWorkPictures				mcWorkPictures;
	CArrayTemplate<SAreaMover>	masRiders;	//Whoever's in a lift's car, until it's found.
	CArrayTemplate<uint16>		mauiWithCars;	//The cores that have cars now.

public:
	void	Init(CAreaMovers* pcMovers);
	void	Kill(void);

	void	AddRider(SAreaMover* psRider);

	void	FindLifts(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void	FindOutsiders(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);

protected:
	int32	GetStoreyInto(Ptr<CCityArea> pArea, SRoomCore* psCore);
	bool	IsCarSeen(Ptr<CCityArea> pArea, SRoomCore* psCore, int32 iHigh);
	bool	IsBehindCar(Ptr<CCityArea> pArea, SRoomCore* psCore, CLiftCars* pcCars, size uiCar);
	void	AddLift(Ptr<CCityArea> pArea, SRoomCore* psCore, uint16 uiCore, uint16 uiCar, bool bOpen, int32 iHigh);
	void	MakeLiftPart(Ptr<CCityArea> pArea, SAreaMover* psDest, SRoomCore* psCore, ELiftPicture ePicture, int32 iHigh);

	void	AddCradle(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, size uiWork);
	void	MakeCradlePart(Ptr<CCityArea> pArea, SAreaMover* psDest, SOutsiderWork* psWork, EWorkPicture ePicture, SInt32Vec3 sPlace);

	void	AddInCab(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, size uiWork);
	void	MakeWorker(Ptr<CCityArea> pArea, SAreaMover* psDest, CCityBehaviour* pcPeople, size uiWork, EPersonPose ePose, SInt32Vec3 sPlace);
};


#endif // __WORK_MOVERS_H__

