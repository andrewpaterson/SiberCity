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
#ifndef __AREA_CHANGES_H__
#define __AREA_CHANGES_H__
#include "ChangingPictures.h"
#include "CityArea.h"
#include "CityRooms.h"
#include "CitySimulation.h"


//One picture in the area that changes, where it is and which of its pixels are seen.
struct SAreaChange
{
	size				uiPicture;	//The store's number of it.
	SInt32Vec2			sPlace;		//Its upper left on the area.
	uint16				uiX;		//The game cell it's in.
	uint16				uiY;
	uint16				uiRoom;		//The room it's a window of, or CITY_NONE.
	uint32				uiOwn;		//A number of its own, so that no two that are alike change together.
	size				uiFirst;	//Of the pixels seen.
	int32				iPixels;
	int32				iFrame;		//Which it shows.
};


//What changes in an area and stays where it is: windows, lit while somebody's up in the room behind, signs, fans, screens and traffic lights.  These
//are pixels of the area's own picture, changed in it when they're to be another colour, so whatever is drawn over them, as
//those who walk and drive are (CAreaMovers), must be taken off first and put back after.
class CAreaChanges
{
protected:
	CCityRooms*					mpcRooms;
	CAreaGlow*					mpcGlow;		//The area's that they were last found in.
	CChangingPictures			mcPictures;
	CArrayTemplate<SAreaChange>	masChanges;
	CArrayTemplate<uint16>		mauiPixels;		//Which of their pictures' pixels each has that are seen.

public:
	void			Init(CCityGrid* pcGrid, CPictureStore* pcStore, CCityRooms* pcRooms);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea);
	int32			Draw(Ptr<CImage> pImage, CCitySimulation* pcSimulation, int32 iTick);

	size			NumChanges(void) const;
	SAreaChange*	GetChange(size uiChange);
	SChangingPicture*	GetPicture(SAreaChange* psChange);

protected:
	int32			GetFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick);
};


uint32	MixNumber(uint32 uiNumber);
uint32	GetOwnNumber(SAreaPicture* psShown);


#endif // __AREA_CHANGES_H__
