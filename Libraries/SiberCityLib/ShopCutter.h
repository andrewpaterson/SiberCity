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
#ifndef __SHOP_CUTTER_H__
#define __SHOP_CUTTER_H__
#include "BaseLib/Int32Vec2.h"


class CRoomPlanner;
class CStoreyPlan;
struct SPlanStrip;


//A kind of shop there may be.
struct SShopKind
{
	uint8			uiFront;	//ERoomKind: what its customers come into.
	uint8			uiBack;		//RK_None if that's all of it.
	uint8			uiLeast;	//Game cells of all of it.
	uint16			uiMost;
	uint8			uiFrontShare;	//How much of its depth the front is, of 100.
	uint8			uiWeight;	//How many there are for those of the other kinds.
	bool			bToilets;	//It has its own where it's got a building to itself.
};


#define SHOP_KINDS		17


//Cuts shops from a storey.  One in a row has its customers in front and its back room behind, and a larger building's are along a passage from the
//street to its stair and its other doors.  Of the kinds there's space for, a shop's is the one there are fewest of so far for how many there
//should be, so a city has some of each.
class CShopCutter
{
protected:
	CRoomPlanner*	mpcPlanner;				//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;
	int32			maiShops[SHOP_KINDS];	//How many of each there are so far.
	int32			miStackShops;			//And of shops under the slum's homes.

public:
	void				Init(CRoomPlanner* pcPlanner);

	bool				IsStack(void);
	void				CutOne(void);
	void				CutAll(void);

protected:
	const SShopKind*	Pick(int32 iCells, int32 iDeep, int32 iStair);
	const SShopKind*	PickStack(void);
	const SShopKind*	PickArch(int32 iCells, int32 iDeep, int32 iStair);
	void				CutFrom(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	void				CutOffices(uint16 uiVault, uint16 uiFront, uint16 uiHome);
	bool				CutOffice(uint16 uiVault, uint16 uiFront, uint16 uiHome, ERoomKind eKind, int32 iLeft);
	int32				GetFromEnd(ECitySide eSide, int32 x, int32 y);
	void				PutToilets(SInt32Vec2 sDoor, uint16 uiBack, uint16 uiFront, uint16 uiHome);
	int32				GetFromFront(SInt32Vec2 sDoor, int32 x, int32 y);
	int32				LimitFront(const SShopKind* psKind, int32 iFront, int32 iDeep, int32 iCells);
};


#endif // __SHOP_CUTTER_H__

