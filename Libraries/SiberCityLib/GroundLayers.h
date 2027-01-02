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
#ifndef __GROUND_LAYERS_H__
#define __GROUND_LAYERS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "CityFormat.h"


#define GROUND_PAVED		0		//A surface that's under any there is, where nothing's open.


//What's in the ground that the city's on, from the land as it was down to the rock, as its file has it.  It's kept for every
//GROUND_SAMPLE_SIZE game cells, and between those it's straight from one to the next, with a little roughness that's worked out from the
//place.  So any fine cell of it can be asked for, however deep, and none of them is kept.
//
//What's over the land is what the city was built up on, and where the land was dug away what's there is what was under it.  Whoever makes
//the ground says what its layers are (CCityGround), and nothing here knows one of them from another.  A grid whose ground hasn't been
//made has no layers, and is all earth.
class CGroundLayers
{
protected:
	SInt32Vec2							msSamples;
	CArrayTemplate<SCityGroundLayer>	masTable;	//The top one first.
	CArrayTemplate<SCityGround>			masSamples;

public:
	void			Init(void);
	void			Kill(void);

	void			Begin(int32 iWidth, int32 iDepth, const SCityGroundLayer* pasTable, size uiLayers);
	SInt32Vec2		GetSampleCounts(void) const;
	SCityGround*	GetSample(int32 x, int32 y);

	CArrayTemplate<SCityGroundLayer>*	GetTable(void);
	CArrayTemplate<SCityGround>*		GetSamples(void);

	bool			IsMade(void) const;
	uint16			GetKind(int32 iFineX, int32 iFineY, int32 iFineZ, int32 iSurface);	//iSurface: the bottom of what's on open ground there, or GROUND_PAVED.
	int32			GetLand(int32 iFineX, int32 iFineY);
	int32			GetWater(int32 iFineX, int32 iFineY);
	int32			GetLastTop(int32 iFineX, int32 iFineY);		//How high the last layer comes, which is rock.

protected:
	int32			GetThickness(int32 iFineX, int32 iFineY, size uiLayer);
	int32			GetRoughness(int32 iFineX, int32 iFineY, size uiLayer);
	size			FindPart(int32 iFineX, int32 iFineY, SInt32Vec2* psPart);
};


int32	CountGroundSamples(int32 iCells);


#endif // __GROUND_LAYERS_H__

