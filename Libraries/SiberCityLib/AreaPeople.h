/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __AREA_PEOPLE_H__
#define __AREA_PEOPLE_H__
#include "CityArea.h"
#include "PeoplePictures.h"


struct SAreaPerson
{
	SCityPerson*	psPerson;
	int32			iDepth;		//As CAreaDepths'.
};


//A pixel of the area that someone is drawn over, as it was.
struct SCoveredPixel
{
	uint16		uiX;
	uint16		uiY;
	uint8		auiColour[4];
};


//The people of a city drawn over a picture of an area of it, behind whatever is in front of them.  Only the pixels they
//cover are kept, and put back before they're drawn again, so the area itself is still drawn only once.
class CAreaPeople
{
protected:
	CPeoplePictures					mcPictures;
	CArrayTemplate<SAreaPerson>		masSeen;		//The farthest first.
	CArrayTemplate<SCoveredPixel>	masCovered;

public:
	void	Init(const char* szDirectory);
	void	Kill(void);

	void	Forget(void);
	void	Erase(Ptr<CImage> pImage);
	void	Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	size	NumSeen(void) const;

protected:
	void	Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
};


SInt32Vec2	GetPersonPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);


#endif // __AREA_PEOPLE_H__

