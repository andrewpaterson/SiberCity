/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __CITY_ACCIDENTS_H__
#define __CITY_ACCIDENTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"
#include "VehicleKinds.h"


class CFileReader;
class CFileWriter;


struct SCityVehicle;
struct SCityWalker;
class CCityBehaviour;


//Somebody who has run out in front of something that can't stop for them any more.
struct SMisjudged
{
	uint16	uiWho;
	uint16	uiTraffic;		//Which of the traffic's vehicles.
	uint16	uiTicks;		//Since they stepped off the kerb.
};

DATA_OF_FIXED_WIDTH(SMisjudged, 6);


//Those who cross the road without leave and misjudge what's coming, once in a while: whoever's hit goes down by the kerb, and
//what hit them stands there for some minutes, with whatever's behind it.
class CCityAccidents
{
protected:
	CCityBehaviour*				mpcPeople;		//Whose they are.  It has this.
	CArrayTemplate<SMisjudged>	masMisjudged;
	int32						miNearly;		//How many have been able to since it began, whether they did or not,
	int32						miHit;			//and how many were hit.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.

	void	Tick(void);

	uint16	FindDanger(uint16 uiWho);
	void	Misjudge(uint16 uiWho, uint16 uiTraffic);
	int32	NumNearly(void) const;
	int32	NumHit(void) const;
	int32	GetGraveOneIn(EVehicleKind eKind, int32 iSpeed);

protected:
	void	LookForGaps(void);
	bool	MightMisjudge(uint16 uiWho, SCityWalker* psWalker);
	bool	PassMisjudged(SMisjudged* psMisjudged);
	void	Hit(uint16 uiWho, SCityVehicle* psVehicle);
	bool	FindLanding(SCityWalker* psWalker, SCityVehicle* psVehicle, SInt32Vec2* psDest);
};


#endif // __CITY_ACCIDENTS_H__

