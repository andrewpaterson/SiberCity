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
#ifndef __STATION_STAFF_H__
#define __STATION_STAFF_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
class CCityRides;


//A post at the foot of a platform's stairs.
struct SStationDuty
{
	uint16	uiPost;
	uint16	uiStop;		//The CCityRides's, of the platform.
	uint16	uiUp;		//Who's up on it, or on their way there, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SStationDuty, 6);


//Those who mind the platforms are up on them, where nobody else gets to but by waiting for a train.  They walk to the foot of the stairs as
//to any other work, and are sent up and down from here.  Whoever sells tickets stays down, in a booth.
class CStationStaff
{
protected:
	CCityBehaviour*					mpcPeople;
	CCityRides*						mpcRides;		//NULL if the city has none.
	CArrayTemplate<SStationDuty>	masDuties;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCityBehaviour* pcPeople, CCityRides* pcRides);
	void			Tick(void);

	size			NumDuties(void) const;
	SStationDuty*	GetDuty(size uiDuty);
	bool			IsMinded(uint16 uiStop);

protected:
	uint16			FindPlatform(SInt32Vec2 sFoot);
	bool			IsReady(uint16 uiWho);
};


#endif // __STATION_STAFF_H__

