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
#ifndef __TRAFFIC_LIGHTS_H__
#define __TRAFFIC_LIGHTS_H__
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct STrafficJunction;
struct STrafficLane;


enum ETrafficLight
{
	TL_Green,
	TL_Amber,
	TL_Red,
};


//The lights at a city's junctions.  They change sooner for a bus and for whatever has its own lights on, and let everybody on foot across when
//somebody has asked.
class CTrafficLights
{
protected:
	CCityTraffic*		mpcTraffic;	//Whose it is.  It has this.
	CTrafficNetwork*	mpcNetwork;
	bool				mbUrgent;	//Something has its lights on, or isn't back from making way for that yet.

public:
	void			Init(CCityTraffic* pcTraffic);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	ETrafficLight	Get(STrafficJunction* psJunction, ECitySide eSide);
	bool			Find(int32 x, int32 y, ECitySide eSide, ETrafficLight* peLight);
	void			AskToWalk(SInt32Vec2 sCell);
	bool			IsHeldUp(STrafficJunction* psJunction, STrafficLane* psLane);
	void			NoticeWhoComes(void);
	bool			CanWalk(STrafficJunction* psJunction);
	bool			IsAnyUrgent(void);
};


#endif // __TRAFFIC_LIGHTS_H__

