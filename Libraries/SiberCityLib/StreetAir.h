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
#ifndef __STREET_AIR_H__
#define __STREET_AIR_H__
#include "CityWind.h"


#define STREET_AIR_CELLS	32			//Game cells a side: more than are in view.
#define STREET_AIR_PARTS	4			//Squares in a game cell, each way.
#define STREET_AIR_SQUARES	(STREET_AIR_CELLS * STREET_AIR_PARTS)
#define STREET_AIR_STEP		50			//Milliseconds.


//Something in the street that takes air along with it, or that air goes round if it stands.
struct SAirPusher
{
	SFloat32Vec2	sPlace;		//Its middle, in game cells.
	SFloat32Vec2	sAhead;		//Which way it points, one long.
	SFloat32Vec2	sHalf;		//Half its length and half its width, in game cells.
	SFloat32Vec2	sSpeed;		//Metres a second.
};


//The lowest few metres of air round what's looked at, finely: it goes round what stands in the street, and is stirred by what
//goes by.  What it comes from, and goes back to, is the city's wind.
//
//It's only there where somebody looks, so nothing that happens to the city may go by it.
class CStreetAir
{
protected:
	CCityGrid*				mpcGrid;		//Neither's held.
	CCityWind*				mpcWind;
	CAirSheet				mcSheet;
	SInt32Vec2				msCorner;		//The game cell at its north west corner.
	bool					mbBegun;
	int64					miBlown;		//The step of the city's wind that's around it.
	CArrayTemplate<float32>	mafKept;		//The last step's air that may be asked for, both ways' sides, and
	SInt32Vec2				msKeptCorner;	//where that is.
	bool					mbKept;

public:
	void			Init(CCityGrid* pcGrid, CCityWind* pcWind);
	void			Kill(void);

	void			Step(SInt32Vec2 sMiddle, CArrayTemplate<SAirPusher>* pasPushers, int64 iMilliseconds);	//As CCityWind's, for a
	void			Keep(void);																				//thread of its own.  pasPushers may be NULL.

	bool			IsIn(float32 x, float32 y);			//In game cells, of what's kept.
	SFloat32Vec2	GetAir(float32 x, float32 y);
	SInt32Vec2		GetCorner(void);

protected:
	void			MoveTo(SInt32Vec2 sMiddle, int64 iMilliseconds);
	void			BlowAround(int64 iMilliseconds);
	void			OpenSides(void);
	bool			IsInTheWay(int32 iFineX, int32 iFineY);
};


#endif // __STREET_AIR_H__

