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
#ifndef __STATION_BUSKERS_H__
#define __STATION_BUSKERS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "ProceduralLib/BehaviourPlace.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
class CCityRides;


//Somewhere by the foot of a platform's stairs.
struct SBuskersPitch
{
	SPlace	sPlace;
	uint16	uiWho;		//Who sings there or is on their way to, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SBuskersPitch, 6);


//Those who've no work and little money, and sing at the stations.  Some of those who go by give them something.  Who's at it is known from what
//everybody's doing, so nothing's saved.
class CStationBuskers
{
protected:
	CCityBehaviour*					mpcPeople;
	CArrayTemplate<SBuskersPitch>	masPitches;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCityBehaviour* pcPeople, CCityRides* pcRides);
	void			Tick(void);

	size			FindFree(uint16 uiWho, SInt32Vec2 sCell);
	bool			Take(uint16 uiWho, size uiPitch);
	bool			CanGive(uint16 uiWho);
	bool			IsHeardAt(SInt32Vec2 sCell);

	size			NumPitches(void) const;
	SBuskersPitch*	GetPitch(size uiPitch);

protected:
	bool			FindPlace(SInt32Vec2 sFoot, SPlace* psDest);
	void			FindWho(void);
	bool			IsSinging(SBuskersPitch* psPitch);
	void			Hear(SBuskersPitch* psPitch);
};


#endif // __STATION_BUSKERS_H__

