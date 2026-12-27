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
#ifndef __VEHICLE_COLOURS_H__
#define __VEHICLE_COLOURS_H__
#include "ColourPicture.h"


#define VEHICLE_COLOURS		4		//How many each kind that also stands parked has: the one it's painted in is the first.
#define TAXI_COLOUR			3		//A car's last.
#define TAXI_SIGN_PLACE		2		//Fine cells in front of the middle of its tail.
#define TAXI_ROOF			38		//Pixels over the road.


//Vehicles with a red and a blue lamp on their roofs have the lamps' own two colours in their pictures.  In place of colours
//they have their lamps as painted, both out, only the red one lit, and only the blue.
#define BEACON_OUT			1
#define BEACON_RED			2
#define BEACON_BLUE			3
#define BEACON_TICKS		10		//Each is lit, in turn.
#define BEACON_CALLS		55		//Of 100 of those driving have them on.


//One of a kind's colours: its body's, as red, green and blue from the highest, or 0 as it's painted.  A cool one has amber
//where the painted one has a line of cyan.
struct SVehicleColour
{
	uint32		uiBody;
	bool		bAmber;
	int32		iPick;			//Of 100 of its kind that are driving.
};


uint8	PickVehicleColour(uint8 uiKind, int32 iChance);
void	ParkVehicle(class CCityGrid* pcGrid, int32 x, int32 y, uint8 uiKind, int32 iChance, ECitySide eSide);
void	ColourVehicle(CColourPicture* pcPicture, uint8 uiKind, uint8 uiColour);
bool	HasBeacons(uint8 uiKind);
uint8	GetBeaconColour(uint8 uiColour, int32 iTick);
void	SetBeacons(CColourPicture* pcPicture, uint8 uiColour);
void	DrawTaxiSign(CColourPicture* pcPicture, SInt32Vec2 sFoot, float fForwardX, float fForwardY);


#endif // __VEHICLE_COLOURS_H__

