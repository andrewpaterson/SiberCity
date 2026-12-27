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
#include "TableRows.h"
#include "LotPlans.h"


const SLotPlan	gasLotPlans[] =
{
	//Styles.		Front, side, back yards.	Fence.	Podium.	Front.		Indoors.						Roof.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Earth,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Vacant.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Grass,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Park.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Car park.
	{{0, 1, 0, 1},	0, 0, 0,	YK_Slab,		false,	2,		WO_Window,	{IT_Desk, IT_Desk},				RT_AirConditioner},		//Offices.
	{{7, 7, 0, 7},	1, 0, 2,	YK_Slab,		true,	0,		WO_Window,	{IT_Mainframe, IT_TapeDrive},	RT_AirConditioner},		//Data hall.
	{{0, 5, 5, 2},	0, 0, 0,	YK_Slab,		false,	2,		WO_Shop,	{IT_Bunk, IT_Shelf},			RT_Vent},				//Hotel.
	{{2, 5, 0, 3},	0, 0, 0,	YK_Slab,		false,	0,		WO_Shop,	{IT_Shelf, IT_Crate},			RT_Vent},				//Shops.
	{{2, 3, 4, 4},	0, 0, 0,	YK_Grass,		false,	1,		WO_Window,	{IT_Bunk, IT_Shelf},			RT_Vent},				//Apartments.
	{{2, 4, 2, 4},	3, 1, 0,	YK_Slab,		true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Vent},				//School.
	{{5, 5, 5, 5},	2, 0, 0,	YK_Tarmac,		false,	0,		WO_Window,	{IT_Bunk, IT_Desk},				RT_Vent},				//Clinic.
	{{0, 0, 0, 0},	0, 0, 3,	YK_Tarmac,		true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Dish},				//Police.
	{{6, 3, 6, 6},	3, 1, 0,	YK_Slab,		true,	0,		WO_Shutter,	{IT_Machine, IT_Crate},			RT_Skylight},			//Factory.
	{{6, 4, 6, 4},	3, 0, 0,	YK_Slab,		true,	0,		WO_Shutter,	{IT_Crate, IT_Shelf},			RT_Skylight},			//Warehouse.
	{{7, 7, 7, 7},	2, 2, 2,	YK_Gravel,		true,	0,		WO_Shutter,	{IT_Machine, IT_Machine},		RT_Vent},				//Power station.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Slab,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Yard.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Water,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Canal.
	{{2, 10, 6, 11},	0, 0, 0,	YK_Slab,			false,	0,		WO_Shutter,	{IT_None, IT_None},				RT_None},				//Railway arch.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Under the motorway.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Slip road.
};
static_assert(NUM_ROWS(gasLotPlans) == LU_Max, "A row for each use.");
