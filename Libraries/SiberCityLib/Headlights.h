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
#ifndef __HEADLIGHTS_H__
#define __HEADLIGHTS_H__
#include "AreaDepths.h"
#include "CityGrid.h"


#define HEADLIGHT_RAYS		15		//Across a vehicle's beam, each of which goes as far as the first thing in its way.
#define HEADLIGHT_REACH		40.0f	//Fine cells: 8.8 m.


//A vehicle that's on the area or near it, in fine cells.
struct SHeadlightVehicle
{
	SFloat32Vec2	sMiddle;	//In the city.
	SFloat32Vec2	sAhead;		//1 long, the way it's going.
	float32			fHalfLong;
	float32			fHalfWide;
	float32			fRoad;		//How high the road is under it.
	float32			fLampFar;	//How far to each side of its middle its lamps are: 0 for a scooter's, which has one.
	bool			bLamps;		//They're on.
};


//The light in front of one of them.
struct SHeadlightBeam
{
	SInt32Vec2		sPlace;		//Between its lamps, on the area.
	int32			iDepth;
	SFloat32Vec2	sAhead;
	float32			afReach[HEADLIGHT_RAYS];	//From its left to its right.
	float32			fReach;		//The most of those.
	float32			fLampFar;	//Its vehicle's.
	CInt32Rect		cBox;		//The pixels that it may light.
};


//The light that vehicles' headlights throw on the road in front of them, and on whoever and whatever is in it.  It stops at
//walls, at what stands in its way and at the next vehicle, whose back it lights.  Which vehicles there are is said again for
//each frame: Clear, Add for each, and then Find.
class CHeadlights
{
protected:
	int32								miWidth;
	int32								miHeight;
	CArrayTemplate<SHeadlightVehicle>	masVehicles;
	CArrayTemplate<SHeadlightBeam>		masBeams;

public:
	void			Init(int32 iWidth, int32 iHeight);
	void			Kill(void);

	void			Clear(void);
	void			Add(SInt32Vec3 sPlace, uint8 uiHeading, uint8 uiKind, bool bLamps);
	void			Find(CCityGrid* pcGrid, SInt32Vec2 sNorth);

	size			NumBeams(void) const;
	SHeadlightBeam*	GetBeam(size uiBeam);

	void			LightRow(uint8* puiLight, const int32* piDepths, int32 x, int32 y, int32 iPixels);

protected:
	bool			FindBox(SHeadlightBeam* psBeam);
	void			FindReach(SHeadlightBeam* psBeam, SHeadlightVehicle* psVehicle, CCityGrid* pcGrid, int32 iRay);
	void			StopAtVehicles(SHeadlightBeam* psBeam, SHeadlightVehicle* psVehicle);
	void			LightAcross(uint8* puiLight, const int32* piDepths, SHeadlightBeam* psBeam, int32 x, int32 y, int32 iPixels);
};


#endif // __HEADLIGHTS_H__
