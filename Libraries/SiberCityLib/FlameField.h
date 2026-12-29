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
#ifndef __FLAME_FIELD_H__
#define __FLAME_FIELD_H__
#include "BaseLib/Float32Vec2.h"


#define FLAME_FIELD_WIDTH	44
#define FLAME_FIELD_HEIGHT	50
#define FLAME_FIELD_ACROSS	48		//From one row to the next, with a border that's not all used,
#define FLAME_FIELD_ROWS	(FLAME_FIELD_HEIGHT + 2)		//and one under it and over it.
#define FLAME_SPARKS		6


//A spark, in cells from the field's lower left.
struct SFlameSpark
{
	float32	x;
	float32	y;
	float32	fLeft;		//How much longer it's seen for.
};


//The air over something that burns, as a fluid: it's pushed up by its heat, cools as it goes, turns and is pulled in at the
//sides.  A cell is a pixel, and row 0 is the lowest.  How fast it goes sideways is kept on the left of each cell and how fast
//it goes up on its bottom, so that the pressure takes out exactly what would make or lose air.
//
//Where the flame cools it turns to smoke, that goes with the same air and with the wind.  None of the rest depends on it.
//
//However long a step is it costs as much, so a faster flame takes longer steps and not more of them.
class CFlameField
{
protected:
	float32			maafAside[FLAME_FIELD_ROWS][FLAME_FIELD_ACROSS];
	float32			maafUp[FLAME_FIELD_ROWS][FLAME_FIELD_ACROSS];
	float32			maafHeat[FLAME_FIELD_ROWS][FLAME_FIELD_ACROSS];
	float32			maafPressure[FLAME_FIELD_ROWS][FLAME_FIELD_ACROSS];		//One further up and to the right, with a border of open air that's always 0.
	float32			maafSmoke[FLAME_FIELD_ROWS][FLAME_FIELD_ACROSS];		//As CCitySmoke counts how thick it is.
	float32			mafBurning[FLAME_FIELD_WIDTH];		//How strongly each column does.
	float32			mfGust;
	float32			mfStep;
	uint32			muiChance;
	SFlameSpark		masSparks[FLAME_SPARKS];

public:
	void			Init(uint32 uiSeed, float32 fStep);
	void			Step(SFloat32Vec2 sWind);		//How far it carries smoke aside and up in a time of 1, in cells.

	float32			GetHeat(int32 x, int32 y);
	float32			GetSmoke(int32 x, int32 y);
	SFlameSpark*	GetSpark(int32 iSpark);

protected:
	float32			GetChance(void);
	bool			IsOneIn(float32 fTimes);
	float32			GetPart(float32 fPart);
	void			Burn(void);
	void			Push(void);
	void			Stir(void);
	void			Turn(void);
	void			Press(void);
	void			Smoke(SFloat32Vec2 sWind);
	void			Carry(void);
	void			CarrySparks(void);
};


#endif // __FLAME_FIELD_H__

