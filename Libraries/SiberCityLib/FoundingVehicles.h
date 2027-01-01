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
#ifndef __FOUNDING_VEHICLES_H__
#define __FOUNDING_VEHICLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CCityHomes;
class CHouseholds;
class COwnedVehicles;


//How one of a household gets to work, who has the farthest to go.
struct SCommute
{
	SInt32Vec2	sHome;		//Game cells.
	SInt32Vec2	sWork;
	int32		iFar;		//Between them, 0 if nobody goes to any,
	int32		iTicks;		//and how long it takes without a car.
	bool		bTeen;		//One of them is a teenager,
	bool		bChild;		//or a small child.
};


//The vehicles that a city begins with: its own, its workplaces' and its households', each near whoever has it where it can be driven from.  Some of the
//places are left free.
class CFoundingVehicles
{
protected:
	COwnedVehicles*	mpcVehicles;	//That they're put in.

public:
	void	Init(COwnedVehicles* pcVehicles);

	void	MakeWork(CCityHomes* pcHomes, uint32 uiSeed);
	void	MakeHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);

	bool	MakeArmoured(CCityHomes* pcHomes, uint16 uiStation);
	uint16	AddTaxi(uint16 uiPlace, uint16 uiHousehold);

protected:
	void	AddCitys(CCityHomes* pcHomes, uint32 uiSeed);
	uint16	FindKeeper(CCityHomes* pcHomes, uint16 uiPlace, uint8 uiKind);
	void	AddWork(CCityHomes* pcHomes, uint32 uiSeed);
	void	AddCouriers(CCityHomes* pcHomes, uint32 uiSeed);

	void	AddCommuters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, CArrayTemplate<uint16>* pauiAtWork, uint32 uiSeed);
	uint16	FindPlaceAtWork(uint16 uiAtHome, SCommute* psCommute);
	void	AddCar(uint16 uiPlace, CHouseholds* pcHouseholds, uint16 uiHousehold, bool bSaloon, uint32 uiChance);
	size	NumMayHaveCars(CHouseholds* pcHouseholds);

	void	AddSecondScooters(CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);
	void	AddScooters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed);
	void	AddScootersFor(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed, int32 iFar, int32 iLeast, size* puiMay);
	bool	AddScooter(SInt32Vec2 sHome, int32 iFar, uint16 uiHousehold, uint32 uiChance);
};


int32	GetCarChance(uint8 uiHomeKind);
int32	GetScooterChance(uint8 uiHomeKind);


#endif // __FOUNDING_VEHICLES_H__

