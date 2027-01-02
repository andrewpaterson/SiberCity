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
#ifndef __AREA_FANS_H__
#define __AREA_FANS_H__
#include "CityArea.h"
#include "CitySimulation.h"
#include "FanDrawer.h"


//A fan's prop on one of its turns, or a room's picture with one in its far wall, every way that it's been drawn.
struct SFanPictures
{
	size			uiPicture;							//The store's, of the room's, or SIZE_MAX.
	ECitySide		eSide;								//Of the wall.
	bool			bUpper;
	float32			fMiddle;							//How far along it the fan is.
	uint16			uiProp;
	uint8			uiTurn;
	SFanDisc		sDisc;
	CDepthPicture	cDepths;							//Of its own picture.
	CRunPicture		acRuns[FAN_SWINGS * FAN_SPINS];		//Only those that
	bool			abMade[FAN_SWINGS * FAN_SPINS];		//are.
};


//One that's on the area.
struct SAreaFan
{
	size	uiShown;		//Which of what's shown there it is.
	size	uiPictures;
	uint32	uiFan;			//Of the city's.
	CRunPicture*	pcLast;	//What was last drawn in its place.
};


//The fans on an area that stand in rooms and outside shops.  Each has its blades and its head as its switch and its speed have them, drawn from its own painting.
class CAreaFans
{
protected:
	CPictureStore*					mpcStore;		//Not held.
	CColourPicture					mcInside;		//Of one in a wall, as it's painted.
	CArrayTemplatePtr<SFanPictures>	mapsPictures;
	CArrayTemplate<SAreaFan>		masFans;

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCityFans* pcFans);
	void			Choose(Ptr<CCityArea> pArea, CFansNow* pcNow, uint32 uiTick);
	size			NumFans(void) const;
	SAreaFan*		GetFan(uint32 uiFan);		//That one of the city's, or NULL.

protected:
	size			FindPictures(SPropPicture* psProp, size uiPropPicture);
	size			FindInside(size uiPicture, ECitySide eSide, bool bUpper, float32 fMiddle);
	CRunPicture*	GetRuns(CCityArea* pcArea, SFanPictures* psPictures, int32 iSwing, int32 iSpin);
};


#endif // __AREA_FANS_H__

