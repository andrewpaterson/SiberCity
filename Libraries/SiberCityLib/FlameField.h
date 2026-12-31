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


#define BURNING_HALF		7.6f	//Cells to each side of the middle.
#define FLAME_FIELD_WIDTH	60
#define FLAME_FIELD_HEIGHT	50
#define FLAME_FIELD_ACROSS	64		//From one row to the next, with a border that's not all used,
#define FLAME_FIELD_ROWS	(FLAME_FIELD_HEIGHT + 2)		//and one under it and over it.
#define FLAME_SPARKS		6
#define FLAME_BURNING		44		//Columns, whether or not all of them have anything that burns.
#define FLAME_SPARK_ASIDE	62.0f	//How far a spark is seen for from the middle of what burns, and
#define FLAME_SPARK_UP		58.0f	//how high.


//A spark, in cells from the middle of the bottom of what burns.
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
//Where the flame cools it turns to smoke, that goes with the same air.  None of the rest depends on it.
//
//Wind comes in at one side and goes out at the other, but for the lowest rows, that what it burns in shelters.  What burns is moved towards the side that
//the wind comes from, so that there's room for the flame on the other: it stays where it is on the screen, and the field moves.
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
	float32			mafBurning[FLAME_BURNING];		//How strongly each column does.
	int32			miFoot;		//How many cells are to the left of the middle of what burns.
	bool			mbBegun;
	float32			mfWind;		//Aside, as much of it as a flame feels.
	float32			mfWindUp;
	float32			mfGust;
	float32			mfStep;
	float32			mfStrength;		//How much of what burns does.
	uint32			muiChance;
	SFlameSpark		masSparks[FLAME_SPARKS];

public:
	void			Init(uint32 uiSeed, float32 fStep);
	void			Step(SFloat32Vec2 sWind, float32 fStrength = 1.0f);		//How far it goes aside and up in a time of 1, in cells.

	float32			GetHeat(int32 x, int32 y);
	float32			GetSmoke(int32 x, int32 y);
	SFlameSpark*	GetSpark(int32 iSpark);
	int32			GetFoot(void);

protected:
	void			Blow(SFloat32Vec2 sWind);
	void			MoveFoot(int32 iBy);
	float32			GetFree(int32 y);
	float32			GetChance(void);
	bool			IsOneIn(float32 fTimes);
	float32			GetPart(float32 fPart);
	void			Burn(void);
	void			Push(void);
	void			Stir(void);
	void			Turn(void);
	void			Press(void);
	void			Smoke(void);
	void			Carry(void);
	void			CarrySparks(void);
};


#endif // __FLAME_FIELD_H__

