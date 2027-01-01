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
#include "CityUnits.h"
#include "TableRows.h"
#include "VehicleKinds.h"


const SVehicleKind	gasVehicleKinds[] =
{
	{"car",				2 * TRAFFIC_CELL,	95,		21,	16, 8, 6},
	{"wedge saloon",	2 * TRAFFIC_CELL,	108,	34,	16, 8, 5},
	{"van",				2 * TRAFFIC_CELL,	94,		17,	16, 8, 8},
	{"truck",			2 * TRAFFIC_CELL,	82,		15,	16, 8, 9},
	{"police car",		2 * TRAFFIC_CELL,	108,	4,	16, 8, 7},
	{"bus",				3 * TRAFFIC_CELL,	84,		0,	24, 8, 12},
	{"ambulance",		2 * TRAFFIC_CELL,	106,	1,	16, 8, 11},
	{"rubbish truck",	2 * TRAFFIC_CELL,	72,		2,	16, 8, 10},
	{"armoured van",	2 * TRAFFIC_CELL,	96,		0,	16, 8, 10},
	{"scooter",			TRAFFIC_CELL,		100,	0,	8, 3, 9},		//As high as whoever's on it.
	{"bakkie",			2 * TRAFFIC_CELL,	98,		6,	16, 8, 8},
	{"train front",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train middle",	2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train end",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train start",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train back",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
};
static_assert(NUM_ROWS(gasVehicleKinds) == VK_Max, "A row for each kind of vehicle.");

