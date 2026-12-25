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
#ifndef __AREA_MOVERS_H__
#define __AREA_MOVERS_H__
#include "CityArea.h"
#include "PeoplePictures.h"
#include "PlumePictures.h"
#include "TurningPictures.h"
#include "VehiclePictures.h"


//Someone, a vehicle or a plume in the area, as it's to be drawn.
struct SAreaMover
{
	CColourPicture*	pcPicture;
	CDepthPicture*	pcDepths;	//A vehicle's, or NULL: anything else is all as near as what it stands on.
	SInt32Vec2		sCorner;	//Where the picture's upper left is on the area.
	int32			iDepth;		//As CAreaDepths'.
};


//A pixel of the area that one is drawn over, as it was.
struct SCoveredPixel
{
	uint16		uiX;
	uint16		uiY;
	uint8		auiColour[4];
};


//What moves in a city, its people, its vehicles, steam, flames and radar dishes that turn, drawn over a picture of an area of it, behind whatever is in front of
//them.  Only the pixels they cover are kept, and put back before they're drawn again, so the area itself is still drawn
//only once.
class CAreaMovers
{
protected:
	CPeoplePictures					mcPeople;
	CVehiclePictures				mcVehicles;
	CPlumePictures					mcPlumes;
	CTurningPictures				mcTurning;
	CPropPictures*					mpcProps;
	CPropTable*						mpcShapes;
	size							muiFirstProp;	//Of the store's pictures.
	bool							mbPlumes;
	CArrayTemplate<SAreaMover>		masSeen;		//The farthest first.
	CArrayTemplate<SCoveredPixel>	masCovered;

public:
	void	Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory);
	void	Kill(void);

	void	SetPlumes(bool bPlumes);

	void	Forget(void);
	void	Erase(Ptr<CImage> pImage);
	void	Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	size	NumSeen(void) const;

protected:
	void	FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void	FindVehicles(Ptr<CCityArea> pArea, CCityTraffic* pcTraffic, int32 iTick);
	void	FindTrains(Ptr<CCityArea> pArea, CCityRailway* pcRailway);
	void	FindPlumes(Ptr<CCityArea> pArea, int32 iTick);
	void	FindTurning(Ptr<CCityArea> pArea, int32 iTick);
	void	AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover);
	bool	IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
};


SInt32Vec2	GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);


#endif // __AREA_MOVERS_H__

