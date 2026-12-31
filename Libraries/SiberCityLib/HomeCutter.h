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
#ifndef __HOME_CUTTER_H__
#define __HOME_CUTTER_H__
#include "CityRooms.h"


class CRoomPlanner;
class CStoreyPlan;
struct SPlanStrip;


//Cuts homes from a storey: flats, hotel rooms, pods and bunks, houses, the slum's and the shacks on roofs.  Each flat has its bathroom and its
//kitchen by the way, and the rooms that want windows are behind them.
class CHomeCutter
{
protected:
	CRoomPlanner*	mpcPlanner;		//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;
	uint16			muiHouse;		//The home it is, if it's a house's.
	int32			miHouseStorey;	//Of the house's own, and
	int32			miHouseStoreys;	//how many of them it has.
	bool			mbHouseBath;	//Its bathroom's been made.
	int32			miWashrooms;	//Game cells of them that a storey of beds has yet to have, and
	int32			miCommons;		//of what's to sit in.

public:
	void		Init(CRoomPlanner* pcPlanner);

	void		StartUnit(void);
	void		StartHouse(void);
	void		StartBeds(void);
	uint16		GetHouse(void);
	void		DropBareHouse(void);

	void		Cut(void);
	void		CutStack(void);
	void		MakeShacks(void);
	void		NameHouseRooms(void);
	void		MendHomes(void);

protected:
	void		CutStrip(SPlanStrip* psStrip);
	EHomeKind	PickFlat(int32 iWide, int32 iDeep, int32* piWide);
	void		CutFlats(SPlanStrip* psStrip);
	void		CutFlat(SPlanStrip* psStrip, int32 iFrom, int32 iWide, EHomeKind eKind, bool bTurned);
	void		CutBeds(SPlanStrip* psStrip);
	void		CutHouse(SPlanStrip* psStrip);
};


#endif // __HOME_CUTTER_H__

