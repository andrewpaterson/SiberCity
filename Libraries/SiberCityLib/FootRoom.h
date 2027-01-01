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
#ifndef __FOOT_ROOM_H__
#define __FOOT_ROOM_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"


class CCityThreads;
class CFootPaths;


//Which of a pattern's eight layers have anything solid in them, a bit for each, and which are solid all over.
struct SSolidLayers
{
	uint8	uiAny;
	uint8	uiAll;
};


//Where there's room to stand on a city's streets and how high it is there, by the fine cell, and whether somebody can go straight from one place to another.
//What's kept of it is found once.
class CFootRoom
{
protected:
	CFootPaths*						mpcPaths;	//Whose it is.  It has this.
	CArrayTemplate<uint8>			mauiRoad;	//Whether each game cell's a road (IsRoad), as that's asked for everybody who's out in every tick.
	CArrayTemplate<uint8>			mauiKept;	//Whether what's in the next two is known for each game cell: only for those that people walk and vehicles drive on.
	CArrayTemplate<uint64>			mauiStand;	//A bit for each fine cell of it that there's room for someone in.
	CArrayTemplate<uint8>			mauiBays;	//For each game cell, the ECitySide of the kerb that a scooter stands by in it, and CS_Max if none does.
	CArrayTemplate<SSolidLayers>	masLayers;	//Each of the grid's patterns', only while it's being made.
	CArrayTemplate<int32>			maiHigh;	//Its surface, or SURFACE_VARIES if it isn't the same all over.

public:
	void		Init(CFootPaths* pcPaths);
	void		Kill(void);

	void		Make(void);
	void		Fill(CCityThreads* pcThreads);

	int32		GetSurface(int32 iFineX, int32 iFineY);
	bool		IsRoad(int32 x, int32 y);
	bool		IsClear(int32 iFineX, int32 iFineY);
	bool		HasSpot(int32 x, int32 y);
	SInt32Vec3	GetSpot(SInt32Vec2 sCell, SInt32Vec2 sKeep);

	bool		CanStand(SInt32Vec2 sFine);
	bool		CanStandInRoad(SInt32Vec2 sFine);
	bool		CanStandInPrison(SInt32Vec2 sFine);
	bool		IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo);

protected:
	void		FindRoads(void);
	void		FindBays(void);
	bool		IsInBay(int32 iFineX, int32 iFineY);

	void		FindLayers(void);
	bool		IsLayerEven(int32 x, int32 y, int32 iFineZ, bool* pbSolid);
	bool		IsAir(int32 x, int32 y, int32 iFineZ, int32 iHigh);

	static void	ShareRows(void* pvRoom, size uiFrom, size uiEnd);
	void		FindRow(int32 y);
	uint64		FindOnLevel(int32 x, int32 y, int32 iHigh);

	int32		FindSurface(int32 iFineX, int32 iFineY);
	bool		IsWater(int32 iFineX, int32 iFineY);
	int32		FindDeck(int32 iFineX, int32 iFineY);
	int32		FindHigh(int32 x, int32 y);
	bool		HasRoom(int32 iFineX, int32 iFineY);

	bool		IsOpen(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iHigh);
	bool		IsStretchOpen(SInt32Vec2 sOne, SInt32Vec2 sOther, bool bAcross, int32 iHigh);
};


#endif // __FOOT_ROOM_H__

