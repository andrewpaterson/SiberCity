/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CITY_WIND_H__
#define __CITY_WIND_H__
#include "BaseLib/Int32Vec3.h"
#include "AirSheet.h"
#include "CityGrid.h"
#include "CityWeather.h"


#define FINE_CELL_METRES	0.21875f	//A game cell is 1.75 m.
#define CELL_METRES			(FINE_CELL_METRES * PATTERN_SIZE)
#define WIND_SQUARE			4			//Game cells a side.
#define WIND_STEP			200			//Milliseconds.
#define WIND_KEPT			50			//Steps that can still be asked about: 10 seconds.


//The wind over a whole city, coarsely.  It blows down the streets, faster through gaps, and leaves yards and what's behind
//buildings sheltered.  Gusts come from outside and roll over the city.  Rooms have none.
//
//It goes by a clock that whoever has it gives, in steps of one length, so that it's the same however often it's asked.  It's
//always worked out up to a step after that, so that it can be asked about any moment up to now.
//
//Where it goes and how hard it blows without its gusts is the weather's, which changes slowly and is the usual until it's said.
class CCityWind
{
protected:
	CCityGrid*				mpcGrid;		//Not held.
	SWindNow				msNow;
	CAirSheet				mcSheet;
	CArrayTemplate<bool>	mabStreets;		//Game cells that aren't in a building.
	CArrayTemplate<float32>	mafKept;		//The last WIND_KEPT steps' air, both ways' sides.
	CArrayTemplate<float32>	mafGusts;		//How hard it blows, by how far downwind.
	int64					miStep;			//The last one that's kept.
	int64					miLate;			//How far behind the clock it is, in milliseconds, for the times that it couldn't keep up.

public:
	void			Init(CCityGrid* pcGrid);
	void			Kill(void);

	void			SetWeather(SWindNow sNow);		//Not while a step's being worked out.
	SWindNow		GetWeather(void);
	void			MoveTo(int64 iMilliseconds);
	int32			GetDue(int64 iMilliseconds);
	void			Step(void);				//Works the next one out, without touching what may be asked for.  For a thread of its own.
	void			Keep(void);				//What that came to may be asked for from now on.

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
	SFloat32Vec2	GetStreetWind(float32 x, float32 y, int64 iMilliseconds);
	bool			IsStreet(int32 x, int32 y);
	CAirSheet*		GetSheet(void);

protected:
	void			FindStreets(void);
	bool			IsRimClear(int32 x, int32 y);
	void			OpenSides(void);
	float32			GetOpen(int32 x, int32 y, bool bAlongX);
	void			BlowAround(int64 iMilliseconds);
	float32*		GetKept(int64 iStep);
	SFloat32Vec2	GetKeptAir(int64 iStep, float32 x, float32 y);
};


SFloat32Vec2	GetWindDirection(int64 iMilliseconds, SWindNow sNow);
float32			GetGust(float32 fDownwind, int64 iMilliseconds, SWindNow sNow);
SFloat32Vec2	GetOpenWind(float32 x, float32 y, int64 iMilliseconds, SWindNow sNow);


#endif // __CITY_WIND_H__

