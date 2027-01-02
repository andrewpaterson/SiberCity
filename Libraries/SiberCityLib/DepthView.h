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
#ifndef __DEPTH_VIEW_H__
#define __DEPTH_VIEW_H__
#include "CityArea.h"


#define DEPTH_VIEW_HUES		256		//From the farthest that's seen to the nearest,
#define DEPTH_VIEW_STEPS	32		//and across a game cell.


//How near what each pixel of an area shows is (CAreaDepths), in place of what it looks like, to see what the drawing takes to be in front of what.
//
//What's far is blue and what's near is red, over what there is of the ground in the area.  Within that each game cell goes from dark at its far side to light at
//its near one, along x + y as the depths do, so that what's only a few fine cells apart can be told apart too.  It's black where nothing is.
class CDepthView : public CAreaOver
{
protected:
	CAreaOver*	mpcUnder;		//What else goes over the area, and is drawn before this, as its depths are seen as well.  Not held, and may be NULL.
	uint32		maauiColours[DEPTH_VIEW_HUES][DEPTH_VIEW_STEPS];
	int32		miFar;			//What's as far as this or farther is the bluest,
	int32		miNear;			//and as near as this or nearer the reddest.

public:
	void	Init(void);
	void	Kill(void);

	void	Find(CCityArea* pcArea, CAreaOver* pcUnder);
	void	DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	int32	GetFar(void) const;
	int32	GetNear(void) const;
	uint32	GetColourAt(int32 iDepth);
};


#endif // __DEPTH_VIEW_H__

