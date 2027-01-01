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
#ifndef __SEEN_MOVERS_H__
#define __SEEN_MOVERS_H__
#include "AreaMover.h"
#include "BaseLib/ArrayTemplate.h"


class CAreaGlow;
struct SAreaRows;


//What moves in an area as it's drawn, each after whatever it's in front of, and which of them is at a point of it.  One person can be marked, and is outlined
//brightly, even through whatever's in front of them.
class CSeenMovers
{
protected:
	CArrayTemplate<SAreaMover>	masSeen;			//As they're drawn: each after whatever it's in front of.
	uint16						muiMarked;			//Who's outlined, or BEHAVIOUR_NONE,
	uint16						muiFollowed;		//and who's outlined in another colour, if it's somebody else.
	uint16						muiMarkedDriver;	//As SAreaMover's uiDriver.
	bool						mbOutlined;			//If not, none of those is outlined for now.

public:
	void		Init(void);
	void		Kill(void);

	void		Clear(void);
	SAreaMover*	Add(SAreaMover* psMover);
	size		Num(void) const;
	SAreaMover*	Get(size uiSeen);

	void		SetMarked(uint16 uiWho);
	void		SetFollowed(uint16 uiWho);
	void		SetMarkedDriver(uint16 uiVehicle);
	void		SetOutlined(bool bOutlined);
	ARGB32		GetMark(SAreaMover* psMover);

	uint16		FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	uint16		FindDriverAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	uint16		FindVehicleAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);

	void		DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow);

protected:
	size		FindSomebodyAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	size		FindDrivenAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);

	bool		IsSeenAt(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sPoint);
	bool		IsCovered(Ptr<CCityArea> pArea, size uiSeen, SInt32Vec2 sPoint);
	bool		IsDrawnAt(SAreaMover* psMover, int32 x, int32 y);
	int32		GetDepthAt(SAreaMover* psMover, int32 x, int32 y);

	void		DrawMover(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover);
	void		DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover, int32 x, int32 y, int32 iPixels);
};


#endif // __SEEN_MOVERS_H__

