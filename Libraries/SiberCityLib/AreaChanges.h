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


//One picture in the area that changes.
struct SAreaChange
{
	size				uiPicture;	//The store's number of it.
	size				uiShown;	//Which of what's shown on the area it is, or of its lights.
	uint16				uiX;		//The game cell it's in.
	uint16				uiY;
	uint16				uiLevel;	//From the ground.
	uint16				uiProp;		//PR_Max for one of a building's.
	uint16				uiRoom;		//The room it's a window of, or CITY_NONE.
	uint32				uiOwn;		//A number of its own, so that no two that are alike change together.
	int32				iFrame;		//Which it shows.
	uint32				uiSpot;		//Where whoever plays at it stands, or HOME_SPOTS_NONE for anything else.
	uint16				uiWho;		//Whoever was the last that was seen in it, of a toilet in an alley.
	SInt32Vec2			sFine;		//Its corner, if it's played at, and
	SInt32Vec2			sSize;		//how many fine cells it's across and deep as it stands.
};


//What changes in an area and stays where it is: light under glass roofs, signs, fans, screens and traffic lights, but not windows (CAreaPanes).  It
//chooses which of its frames each of them shows when the area's next drawn, and has the signs' light go with that.
class CAreaChanges
{
protected:
	CCityRooms*					mpcRooms;
	CPictureStore*				mpcStore;
	CCityGrid*					mpcGrid;
	CChangingPictures			mcPictures;
	CArrayTemplate<SAreaChange>	masChanges;
	CArrayTemplate<SAreaChange>	masLights;		//The signs and screens that light it, those that aren't shown among them.
	bool						mbPlayers;		//Whether it's known who plays at each of an arcade's machines.

public:
	void			Init(CCityGrid* pcGrid, CPictureStore* pcStore, CCityRooms* pcRooms);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea);
	int32			Choose(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);

	size			NumChanges(void) const;
	SAreaChange*	GetChange(size uiChange);
	SChangingPicture*	GetPicture(SAreaChange* psChange);

protected:
	void			FindLights(CAreaGlow* pcGlow);
	void			FindGame(SAreaChange* psChange, SAreaPicture* psShown);
	void			FindPlayers(CCitySimulation* pcSimulation);
	uint16			FindRoom(SAreaLight* psLight);
	void			FindRoomBehind(SAreaChange* psChange);
	void			FindOutside(SAreaLight* psLight);
	void			ChooseLights(CAreaGlow* pcGlow, CCitySimulation* pcSimulation, int32 iTick);
	int32			GetFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick);
	int32			GetGameFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick);
	int32			FindGoing(SAreaChange* psChange, CCityBehaviour* pcPeople);
	int32			FindBoothDoor(SAreaChange* psChange, CCityBehaviour* pcPeople);
	int32			GetFanFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick, int32 iFrames);
};


uint32	GetOwnNumber(uint16 uiX, uint16 uiY, uint16 uiLevel);
int32	GetWindowFrame(uint32 uiOwn, int32 iTick);
int32	GetShopFrame(uint32 uiOwn, int32 iTick);
int32	GetGameStep(uint32 uiOwn, int32 iTick, bool bPlayed);
int32	GetPinballFrame(uint32 uiOwn, int32 iTick, bool bPlayed);
bool	IsPlayed(EPictureChange eChange);


#endif // __AREA_CHANGES_H__
