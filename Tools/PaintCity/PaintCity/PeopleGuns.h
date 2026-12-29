/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PEOPLE_GUNS_H__
#define __PEOPLE_GUNS_H__
#include "FigurePoses.h"
#include "Sheet.h"


//A straight piece of a gun, from its grip: x is the way that it points, y is to its right and z is up.
struct SGunPart
{
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	float64			fFrom;		//How thick it is at each end.
	float64			fTo;
	uint8			uiTag;		//EBodyTag.
};


//A kind of gun, and how it's held.  Hands are measured on the man, and are as much nearer as whoever holds it is smaller.
struct SGunHold
{
	const char*		szName;
	const SGunPart*	asParts;
	int32			iParts;
	SFloat64Vec3	sGrip;		//Where their right hand is, from between their shoulders,
	SFloat64Vec3	sFore;		//and their left.
	float64			fDown;		//Degrees that it points down.
};


const SGunHold*	FindGunHold(const char* szName);		//NULL if there isn't one.
const SGunHold*	GetGunHold(EArmPose ePose);				//What stands for all that're held so, which IsHoldingWeapon says it is.
void			HoldGun(SFigureArms* psArms, const SFigureBuild* psBuild, const SGunHold* psHold);
SFloat64Vec3	GetOnGun(const SFigureArms* psArms, const SGunHold* psHold, const SFloat64Vec3& sFromGrip);		//Where a point of it is, on whoever holds it.
void			DrawGun(CSheet* pcSheet, const SInt32Vec2& sCorner, const SFigureArms* psArms, const SGunHold* psHold, float64 fTurn);	//Its colours, and under them white if it's in front of whoever holds it.

bool			MakePeopleWeapons(int iArguments, char** aszArguments);


#endif // __PEOPLE_GUNS_H__

