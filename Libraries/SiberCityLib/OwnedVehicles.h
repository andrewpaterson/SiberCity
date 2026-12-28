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
#ifndef __OWNED_VEHICLES_H__
#define __OWNED_VEHICLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityFormat.h"
#include "CityPeopleFormat.h"


class CCityGrid;
class CCityHomes;
class CDriveWays;
class CHouseholds;


//Whose a vehicle can be.
enum EVehicleOwner
{
	VO_Household,
	VO_Work,		//A firm's, a shop's or a works'.
	VO_City,		//The police's, a hospital's or the refuse collectors'.
};


//Every vehicle that somebody in a city owns, and the place that it stands in.  They're made when the city's founded, each near whoever
//has it where it can be driven from, and some of the places are left free.
class COwnedVehicles
{
protected:
	CCityGrid*						mpcGrid;		//Which has the places.
	CDriveWays*						mpcDriveWays;	//How they're got to, while they're made, or NULL.
	CArrayTemplate<SOwnedVehicle>	masVehicles;
	CArrayTemplate<uint16>			mauiParked;		//Which of them is in each place, or BEHAVIOUR_NONE.

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			SetGrid(CCityGrid* pcGrid);
	void			Make(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CDriveWays* pcDriveWays, uint32 uiSeed);
	void			Give(uint16 uiHousehold, uint16 uiInto);

	size			NumVehicles(void) const;
	SOwnedVehicle*	Get(size uiVehicle);
	SOwnedVehicle*	FindAt(SInt32Vec2 sCell);
	SOwnedVehicle*	FindOf(uint16 uiHousehold);
	SInt32Vec3		GetMiddle(const SOwnedVehicle* psVehicle);
	uint8			GetFacing(const SOwnedVehicle* psVehicle);
	SParkingPlace*	GetPlace(size uiPlace);
	void			Describe(CChars* pszDest, const SOwnedVehicle* psVehicle);

protected:
	void			AddCitys(uint32 uiSeed);
	void			AddWork(CCityHomes* pcHomes, uint32 uiSeed);
	void			AddHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, uint32 uiSeed);
	bool			Add(uint16 uiPlace, uint8 uiKind, EVehicleOwner eOwner, uint16 uiOwner, uint8 uiColour);
	uint16			FindPlace(SInt32Vec2 sNear, int32 iFar);
	size			NumFree(void);
	bool			IsFree(uint16 uiPlace);
};


int32		GetCarChance(uint8 uiHomeKind);


#endif // __OWNED_VEHICLES_H__

