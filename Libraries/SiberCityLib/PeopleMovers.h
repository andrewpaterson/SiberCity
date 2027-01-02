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
#ifndef __PEOPLE_MOVERS_H__
#define __PEOPLE_MOVERS_H__
#include "AreaMover.h"
#include "PeoplePictures.h"
#include "PersonPreview.h"


class CAreaMovers;
class CCitySimulation;
class CImage;
class CIndoorWays;
struct SPersonPicture;
struct SPersonShown;
struct SPropShown;


//The people of a city who are in an area, with what they carry, lie on or have let fall, found for CAreaMovers.
class CPeopleMovers
{
protected:
	CAreaMovers*	mpcMovers;	//Whose it is.  It has this.
	CPeoplePictures	mcPeoplePictures;
	CPersonPreview	mcPreview;

public:
	void			Init(CAreaMovers* pcMovers, const char* szDirectory);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);

	CPeoplePictures*	GetPictures(void);
	SPersonPicture*	DrawPerson(SPersonShown* psShown, int32 iTick);
	void			MakePerson(Ptr<CCityArea> pArea, SAreaMover* psDest, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer);
	void			MakeOutsider(Ptr<CCityArea> pArea, SAreaMover* psDest, uint32 uiSeed, uint16 uiOutsider, EPersonPose ePose, uint8 uiFacing, SInt32Vec3 sPlace, int32 iTwist = 0);

	void			DrawPreview(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho, ARGB32 sBackground);

protected:
	bool			IsPersonOn(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool			IsPersonSeen(Ptr<CCityArea> pArea, SPersonShown* psPerson);
	int32			GetPersonNearer(SPersonShown* psPerson);
	int32			GetBehindGlass(Ptr<CCityArea> pArea, CIndoorWays* pcWays, SPersonShown* psShown);

	void			AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho);
	void			AddFlash(Ptr<CCityArea> pArea, SPersonPicture* psWho, EPersonThing eWeapon, SInt32Vec3 sPlace, int32 iNearer);
	void			AddProp(Ptr<CCityArea> pArea, SPropShown* psShown, uint32 uiMover = MOVER_NOBODY);
};


#endif // __PEOPLE_MOVERS_H__

