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
#include "MoverOrder.h"
#include "PeoplePictures.h"
#include "PlumePictures.h"
#include "TurningPictures.h"
#include "VehiclePictures.h"


class CImageAccessor;


//Someone, a vehicle or a plume in the area, as it's to be drawn.
struct SAreaMover
{
	CColourPicture*	pcPicture;
	CDepthPicture*	pcDepths;	//Someone's or a vehicle's.  NULL for what's all as near as the place that it's drawn at.
	SInt32Vec2		sCorner;	//Where the picture's upper left is on the area.
	int32			iDepth;		//As CAreaDepths'.
	SMoverBox		sBox;		//The room it takes, which says what else that moves is behind it.
	bool			bLong;		//It's longer than it's wide, and its iDepth isn't enough to say.
	uint16			uiWho;		//BEHAVIOUR_NONE for whatever's no person,
	uint16			uiVehicle;	//and for whatever isn't somebody's vehicle, which this is the COwnedVehicles' number of.
};


//A pixel of the area that one is drawn over, as it was.
struct SCoveredPixel
{
	uint16		uiX;
	uint16		uiY;
	ARGB32		sColour;
};


//What moves in a city, its people, its vehicles, steam, flames and radar dishes that turn, drawn over a picture of an
//area of it, behind whatever is in front of them.  Only the pixels they cover are kept, and put back before they're
//drawn again, so the area itself is still drawn only once.  One person can be marked, and is outlined brightly, even
//through whatever's in front of them.
class CAreaMovers
{
protected:
	CPeoplePictures					mcPeople;
	CVehiclePictures				mcVehicles;
	CPlumePictures					mcPlumes;
	CTurningPictures				mcTurning;
	CPictureStore*					mpcStore;
	CCityGrid*						mpcGrid;
	bool							mbPlumes;
	CArrayTemplate<SAreaMover>		masFound;		//By iDepth.
	CArrayTemplate<SAreaMover>		masSeen;		//The same, as they're drawn: each after whatever it's in front of.
	CArrayTemplate<uint8>			mauiPut;		//Which of those found are in it already, or about to be.
	CArrayTemplate<SCoveredPixel>	masCovered;
	uint16							muiMarked;		//Who's outlined, or BEHAVIOUR_NONE,
	uint16							muiFollowed;	//and who's outlined in another colour, if it's somebody else.

public:
	void	Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory);
	void	Kill(void);

	void	SetPlumes(bool bPlumes);

	void	Forget(void);
	void	Erase(Ptr<CImage> pImage);
	void	Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	size	NumSeen(void) const;
	size	NumWrong(void);

	void	SetMarked(uint16 uiWho);
	void	SetFollowed(uint16 uiWho);
	uint16	FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	uint16	FindVehicleAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	void	DrawPreview(Ptr<CImage> pImage, CCityBehaviour* pcPeople, uint16 uiWho, ARGB32 sBackground);

protected:
	void	FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void	AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho);
	void	AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle = BEHAVIOUR_NONE, int32 iOver = 0);
	void	FindVehicles(Ptr<CCityArea> pArea, CCityTraffic* pcTraffic, CCityDrives* pcDrives, int32 iTick);
	void	FindParked(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles);
	void	FindOpenDoors(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles, CVehicleDoors* pcDoors);
	void	FindTrains(Ptr<CCityArea> pArea, CCityRailway* pcRailway);
	void	FindPlumes(Ptr<CCityArea> pArea, int32 iTick);
	void	FindTurning(Ptr<CCityArea> pArea, int32 iTick);
	void	AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot);
	void	AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho = BEHAVIOUR_NONE);
	bool	IsBehind(SAreaMover* psMover, SAreaMover* psOther);
	void	PutInOrder(size uiFound);
	void	DrawMover(CImageAccessor* pcColour, Ptr<CCityArea> pArea, SAreaMover* psMover);
	int32	GetDepthAt(SAreaMover* psMover, int32 x, int32 y);
	bool	IsSeenAt(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sPoint);
	bool	IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool	IsPersonOn(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	SInt32Vec2	GetCellAt(SInt32Vec3 sPlace);
	int32	GetLevelsAt(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool	IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
};


Ptr<CImage>	MakePreviewImage(ARGB32 sBackground);
SInt32Vec2	GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);


#endif // __AREA_MOVERS_H__

