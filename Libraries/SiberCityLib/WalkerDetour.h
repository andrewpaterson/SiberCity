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
#ifndef __WALKER_DETOUR_H__
#define __WALKER_DETOUR_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"


class CCityWalkers;
struct SCityWalker;
struct SPassed;


#define DETOUR_FAR		6						//Game cells to each side of them that somebody looks for a way round in.
#define DETOUR_WIDE		(2 * DETOUR_FAR + 1)


//A game cell that they may go round by.
struct SDetourSpot
{
	SInt32Vec2	sCell;
	SInt32Vec3	sPlace;		//Where they'd walk in it.
	int32		iFar;		//How far it is to there, or DETOUR_NONE.
	int16		iFrom;		//Which spot it's come to from, or -1 if it's from where they are.
	bool		bDone;		//There's no shorter way to it.
};


//A short way along the streets round whoever's in somebody's way, over any ground that's open to walk on, and back to the way that they were on.
class CWalkerDetour
{
protected:
	CCityWalkers*				mpcWalkers;		//Whose it is.  It has this.
	CArrayTemplate<SInt32Vec3>	masInWay;		//Where those are who are in the way.
	CArrayTemplate<SInt32Vec2>	masWay;
	int32						miClear;		//How far the way that's looked for keeps from them.
	SDetourSpot					masSpots[DETOUR_WIDE * DETOUR_WIDE];

public:
	void	Init(CCityWalkers* pcWalkers);
	void	Kill(void);

	bool	GoRound(uint16 uiWho);
	void	FindInWay(uint16 uiWho);
	bool	IsClear(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iClear);

protected:
	bool	FindRound(SCityWalker* psWalker);
	bool	IsOutside(SInt32Vec3 sPlace);
	bool	IsInWay(SPassed* psMe, SPassed* psOther);
	bool	IsClearAt(SInt32Vec3 sPlace);
	bool	FindRejoin(SCityWalker* psWalker, size* puiStep, int32* piFar);
	void	FindSpots(SCityWalker* psWalker);
	int32	FindNext(SInt32Vec3 sTo);
	void	Spread(int32 iSpot);
	void	Reach(int32 iSpot, int32 iFrom, SInt32Vec3 sFrom, int32 iFar);
	bool	CanGo(SInt32Vec3 sFrom, SInt32Vec3 sTo);
	void	Take(SCityWalker* psWalker, int32 iSpot, size uiStep);
};


#endif // __WALKER_DETOUR_H__

