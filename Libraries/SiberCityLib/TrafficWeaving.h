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
#ifndef __TRAFFIC_WEAVING_H__
#define __TRAFFIC_WEAVING_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct SCityVehicle;


//What a vehicle covers, along a lane from its start, and to the lane's left from its middle.
struct SLaneExtent
{
	int32	iBack;
	int32	iFront;
	int32	iRight;
	int32	iLeft;
};


//Whether a scooter goes past what stands or crawls before it.
enum EWeaving
{
	PW_None,
	PW_Past,			//It's beside its lane's line, and not in it.  Nobody in the line knows of it.
	PW_Back,			//It's in the line again, but still to one side until nothing's between.
};


//The scooters that go past those that stand or crawl on a main road, to the right of their lane's line, and come back into that before the
//first of them or where there's a gap.
class CTrafficWeaving
{
protected:
	CCityTraffic*			mpcTraffic;		//Whose it is.  It has this.
	CTrafficNetwork*		mpcNetwork;
	CArrayTemplate<uint16>	mauiWeaving;	//Those that are out of their lane's line, or not quite back in it.

public:
	void	Init(CCityTraffic* pcTraffic);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);

	void	FindAll(void);
	int32	GetRoomToOneAcross(SCityVehicle* psVehicle, SCityVehicle* psOther);
	int32	GetRoomBeside(SCityVehicle* psVehicle, int32 iTo);
	bool	CanWeave(SCityVehicle* psVehicle);
	void	Start(SCityVehicle* psVehicle);
	void	Weave(SCityVehicle* psVehicle);
	bool	IsBesideLine(SCityVehicle* psVehicle);
	void	GetBackInLine(SCityVehicle* psVehicle);
	bool	IsBy(SCityVehicle* psVehicle, int32 iAside);
	int32	GetRoomTo(SCityVehicle* psVehicle, int32 iAside);
	bool	IsAny(void);
	bool	IsNear(SCityVehicle* psVehicle, int32 iFar);

protected:
	int32	NumIn(uint16 uiLane);
	bool	GetExtent(SCityVehicle* psVehicle, SCityVehicle* psBeside, SLaneExtent* psDest);
	bool	IsTowards(SCityVehicle* psVehicle, bool bStarts);
	uint16	GetFirstBefore(uint16 uiLane, int32 iAlong);
	bool	ComeBackIntoLine(SCityVehicle* psVehicle);
};


#endif // __TRAFFIC_WEAVING_H__

