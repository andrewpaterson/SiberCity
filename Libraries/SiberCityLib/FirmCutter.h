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
#ifndef __FIRM_CUTTER_H__
#define __FIRM_CUTTER_H__
#include "CityRooms.h"


class CRoomPlanner;
class CStoreyPlan;
struct SPlanStrip;


//One of the rooms that a storey of offices has, in the order they're cut.  A firm's come after everybody's.
struct SOfficeRoom
{
	uint8			uiPlan;		//EStoreyPlan.
	uint8			uiRoom;		//ERoomKind.
	uint8			uiWide;		//Game cells.
	uint8			uiChance;	//Of 100.
	bool			bFirm;
};


//A storey with firms on it: whose it is, and what's in it but the rooms that it's to have.
struct SFirmStorey
{
	uint8			uiPlan;		//EStoreyPlan.
	uint8			uiHome;		//EHomeKind, or HK_None if it's nobody's.
	uint8			uiRoom;		//ERoomKind: all that's left, or one after another along the corridors.
	uint8			uiNarrowest;	//Game cells, if it's one after another.
	uint8			uiWidest;
};


//Cuts a storey of offices, works and what the city runs: a room at a time along its corridors, or one big room round the stair with small ones
//against its corridor.
class CFirmCutter
{
protected:
	CRoomPlanner*	mpcPlanner;	//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;
	uint16			muiFirm;	//Whose rooms are being cut.  CITY_NONE if it has none yet.

public:
	void				Init(CRoomPlanner* pcPlanner);

	void				StartStorey(void);
	void				Cut(void);
	void				CutBesideBig(void);
	void				FillRest(void);
	ERoomKind			GetBigRoom(void);

protected:
	bool				IsOfficeRoom(const SOfficeRoom* psRoom);
	uint16				GetFirm(void);
	const SFirmStorey*	GetFirmStorey(void);
	void				CutOffice(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	int32				GetWidth(const SOfficeRoom* psRoom, SPlanStrip* psStrip, int32 iFrom);
};


#endif // __FIRM_CUTTER_H__

