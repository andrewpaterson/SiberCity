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
#include "CityPeopleFormat.h"


class CCityHomes;
class CCityMaker;
class CHouseholds;


//Whose a vehicle can be.
enum EVehicleOwner
{
	VO_Household,
	VO_Work,		//A firm's, a shop's or a works'.
	VO_City,		//The police's, a hospital's or the refuse collectors'.
};


//Every vehicle that stands parked in a city, and whose it is.
class COwnedVehicles
{
protected:
	CArrayTemplate<SOwnedVehicle>	masVehicles;	//By their noses' places, a row of the city at a time.

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			Find(CCityMaker* pcCity);
	void			ShareOut(CCityHomes* pcHomes, CHouseholds* pcHouseholds, uint32 uiSeed);
	void			Give(uint16 uiHousehold, uint16 uiInto);

	size			NumVehicles(void) const;
	SOwnedVehicle*	Get(size uiVehicle);
	SOwnedVehicle*	FindAt(SInt32Vec2 sCell);
	SOwnedVehicle*	FindOf(uint16 uiHousehold);
	void			Describe(CChars* pszDest, const SOwnedVehicle* psVehicle);

protected:
	void			AddParked(CCityMaker* pcCity, int32 x, int32 y);
	size			FindForHousehold(SInt32Vec2 sHome, bool bSaloon);
	uint16			FindWorkplace(CCityHomes* pcHomes, CArrayTemplate<uint8>* pauiHas, const SOwnedVehicle* psVehicle);
};


SInt32Vec2	GetTailCell(const SOwnedVehicle* psVehicle);
int32		GetCarChance(uint8 uiHomeKind);


#endif // __OWNED_VEHICLES_H__

