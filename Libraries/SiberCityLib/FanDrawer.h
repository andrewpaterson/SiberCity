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
#ifndef __FAN_DRAWER_H__
#define __FAN_DRAWER_H__
#include "BaseLib/Float32Vec2.h"
#include "CitySides.h"
#include "PropPictures.h"


#define FAN_SWINGS		9		//How a standing one's head faces, from one side to the other,
#define FAN_SPINS		16		//and how far round its blades are.
#define FAN_BESIDE		8		//Pixels more than its own picture has on each side of it.

//One in a wall, seen from its room.
#define FAN_INSIDE_BLADES	5
#define FAN_INSIDE_RADIUS	2.1f	//Fine cells,
#define FAN_INSIDE_RING		1.75f	//that its ring starts at.
#define FAN_INSIDE_LEAN		0.55f	//How far round a blade's tip is from its root, in radians for each fine cell.
#define FAN_INSIDE_FINE		8		//Pixels for each fine cell on its painted sheet, and
#define FAN_INSIDE_SIZE		34		//that each of its parts is there.
#define FAN_INSIDE_SHEET	"wall fan"


//What that sheet has, from the left.
enum EFanInsidePart
{
	FIP_Frame,		//Open between its struts.
	FIP_Blades,		//And the hole behind them.

	FIP_Max,
};


//Where a fan is on its prop's picture.
struct SFanDisc
{
	SFloat32Vec2	sMiddle;	//What it turns round, in pixels.
	float32			fRadius;	//That its blades reach, in fine cells.
	float32			fSlope;		//How far down the screen it goes for each pixel to the right, along a level line.
	int32			iNeck;		//The first row that isn't its head's.  0 if it has none that swings.
};


//Whether a prop is a fan that's drawn like this.
bool	IsDrawnFan(uint16 uiProp);

void	DrawFanInside(CColourPicture* pcDest, CColourPicture* pcPainted, ECitySide eSide, bool bUpper, float32 fMiddle, int32 iSpin);		//Over a room's picture.  Without the painting if it's empty.
void	LoadFanInside(CColourPicture* pcDest, const char* szDirectory);		//Empty if there's none.
bool	FindFanDisc(SPropPicture* psProp, SFanDisc* psDest);
void	DrawFan(SPropPicture* psProp, CDepthPicture* pcFromDepths, SFanDisc* psDisc, int32 iSwing, int32 iSpin, CColourPicture* pcColours, CDepthPicture* pcDepths);


#endif // __FAN_DRAWER_H__

