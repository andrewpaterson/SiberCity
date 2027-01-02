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
#ifndef __PROP_MOVERS_H__
#define __PROP_MOVERS_H__
#include "AreaMover.h"
#include "CandleFlames.h"
#include "LiveFlames.h"
#include "SwingSeats.h"
#include "TurningPictures.h"
#include "WindLitter.h"


class CAreaMovers;
class CCityAir;
class CCityBehaviour;
class CCitySimulation;
class SFloat32Vec2;
struct SAreaPicture;
struct SPropFire;
struct SPropPicture;


//What moves on an area's own props, found for CAreaMovers: their flames and candles, the dishes that turn, the seats of swings, those that are drawn as another when they're
//in use, and the litter that blows about between them.
class CPropMovers
{
protected:
	CAreaMovers*		mpcMovers;	//Whose it is.  It has this.
	CLiveFlames			mcFlames;
	CCandleFlames		mcCandles;
	CTurningPictures	mcTurning;
	CSwingSeats			mcSeats;
	CWindLitter			mcLitter;
	bool				mbFlames;

public:
	void			Init(CAreaMovers* pcMovers, const char* szDirectory);
	void			Kill(void);

	void			SetFlames(bool bFlames);
	CLiveFlames*	GetFlames(void);
	CWindLitter*	GetLitter(void);
	CSwingSeats*	GetSeats(void);

	void			FindFlames(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir, int64 iMilliseconds);
	void			FindTurning(Ptr<CCityArea> pArea, int32 iTick);
	void			FindSeats(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople);
	void			FindFilled(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople);

protected:
	SInt32Vec2		GetFlamePlace(SPropPicture* psProp, SFloat32Vec3 sFine);
	void			AddWeld(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, CCityBehaviour* pcPeople);
	void			AddFlame(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind);
	void			AddCandles(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind);
	SFloat32Vec2	GetWindAt(SAreaPicture* psShown, int32 iHigh, CCityAir* pcAir, int64 iMilliseconds);

	bool			IsTankFull(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sCorner, int32 iDepth, uint8 uiTurn);

	void			AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot);
	SInt32Vec3		GetPlaceAt(Ptr<CCityArea> pArea, SInt32Vec2 sFoot, int32 iDepth);
};


#endif // __PROP_MOVERS_H__

