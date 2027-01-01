/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PARKING_PLACES_H__
#define __PARKING_PLACES_H__
#include "CityGrid.h"
#include "CityLayout.h"


//A car park's bays: across its rows, two of them take up three game cells, with room to walk between each and the next.
#define PARKING_BAY_CELLS	3
#define PARKING_BAY_ASIDE	4		//Fine cells further along that the second of the two is than its game cell.
#define CAR_PARK_LANE		2		//Game cells wide.
#define SCOOTER_BAY_DEEP	4		//Fine cells of a pavement, from its kerb, that scooters stand in.
#define SCOOTERS_ABREAST	2		//Fine cells from the middle of a place in the road that each of the two in it is.
#define IN_ROAD_EVERY		4		//Game cells along a road from one PARKING_IN_ROAD to the next.
#define OUTSIDE_EVERY		16		//Places that anybody may park in for each PARKING_OUTSIDE,
#define OUTSIDE_WIDE		4		//and how many game cells of a road's width have them in turn.


size		NumPlacesOutside(CCityGrid* pcGrid);
void		FindParkingPlaces(CCityLayout* pcLayout, CCityGrid* pcGrid, CArrayTemplate<SParkingPlace>* pasBays);
SInt32Vec2	GetTailCell(const SParkingPlace* psPlace);
SInt32Vec3	GetParkedMiddle(CCityGrid* pcGrid, const SParkingPlace* psPlace);
bool		IsInScooterBay(CCityLayout* pcLayout, const SParkingPlace* psPlace);
bool		IsKeptForSale(uint8 uiKeptFor);
bool		IsForScooters(uint8 uiKeptFor);


#endif // __PARKING_PLACES_H__

