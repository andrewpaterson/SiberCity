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
	//Styles.																Yards.					Fence.	Podium.	Front.		Indoors.						Roof.				Pitched.	Glass.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Earth,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Vacant.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Grass,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Park.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Tarmac,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Car park.
	{{BS_ConcreteSlab, BS_GlassTower, BS_ConcreteSlab, BS_GlassTower},		0, 0, 0,	YK_Slab,	false,	2,		WO_Window,	{IT_Desk, IT_Desk},				RT_AirConditioner,	10,			80},	//Offices.
	{{BS_ArmouredHall, BS_ArmouredHall, BS_ConcreteSlab, BS_ArmouredHall},	1, 0, 2,	YK_Slab,	true,	0,		WO_Window,	{IT_Mainframe, IT_TapeDrive},	RT_AirConditioner,	0,			0},		//Data hall.
	{{BS_ConcreteSlab, BS_GlazedTile, BS_GlazedTile, BS_RustedSheet},		0, 0, 0,	YK_Slab,	false,	2,		WO_Shop,	{IT_Bunk, IT_Shelf},			RT_Vent,			0,			0},		//Hotel.
	{{BS_RustedSheet, BS_GlazedTile, BS_ConcreteSlab, BS_RivetedPanels},	0, 0, 0,	YK_Slab,	false,	0,		WO_Shop,	{IT_Shelf, IT_Crate},			RT_Vent,			34,			45},	//Shops.
	{{BS_RustedSheet, BS_RivetedPanels, BS_PanelBlock, BS_PanelBlock},		0, 0, 0,	YK_Grass,	false,	1,		WO_Window,	{IT_Bunk, IT_Shelf},			RT_Vent,			24,			15},	//Apartments.
	{{BS_RustedSheet, BS_PanelBlock, BS_RustedSheet, BS_PanelBlock},		3, 1, 0,	YK_Slab,	true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Vent,			46,			30},	//School.
	{{BS_GlazedTile, BS_GlazedTile, BS_GlazedTile, BS_GlazedTile},			2, 0, 0,	YK_Tarmac,	false,	0,		WO_Window,	{IT_Bunk, IT_Desk},				RT_Vent,			16,			40},	//Clinic.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	2, 0, 0,	YK_Tarmac,	true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Dish,			0,			0},		//Police.
	{{BS_SheetSteel, BS_RivetedPanels, BS_SheetSteel, BS_SheetSteel},		3, 1, 0,	YK_Slab,	true,	0,		WO_Shutter,	{IT_Machine, IT_Crate},			RT_Skylight,		30,			20},	//Factory.
	{{BS_SheetSteel, BS_PanelBlock, BS_SheetSteel, BS_PanelBlock},			3, 0, 0,	YK_Slab,	true,	0,		WO_Shutter,	{IT_Crate, IT_Shelf},			RT_Skylight,		46,			15},	//Warehouse.
	{{BS_ArmouredHall, BS_ArmouredHall, BS_ArmouredHall, BS_ArmouredHall},	2, 2, 2,	YK_Gravel,	true,	0,		WO_Shutter,	{IT_Machine, IT_Machine},		RT_Vent,			0,			0},		//Power station.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Slab,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Yard.
	{{BS_Container, BS_WeldedPlate, BS_Container, BS_OldCapsule},			0, 0, 0,	YK_Earth,	false,	0,		WO_Window,	{IT_Bunk, IT_Shelf},			RT_None,			0,			0},		//Stack.
	{{BS_RibbedConcrete, BS_RibbedConcrete, BS_RibbedConcrete, BS_RibbedConcrete},	5, 5, 13,	YK_Slab,	false,	0,	WO_Window,	{IT_Bunk, IT_Shelf},			RT_Vent,			0,			0},		//Prison.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Water,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Canal.
	{{BS_RustedSheet, BS_PatchedSheet, BS_SheetSteel, BS_WorksPanels},		0, 0, 0,	YK_Slab,	false,	0,		WO_Shutter,	{IT_None, IT_None},				RT_None,			0,			0},		//Railway arch.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Tarmac,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Under the motorway.
	{{BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab, BS_ConcreteSlab},	0, 0, 0,	YK_Tarmac,	false,	0,		WO_Window,	{IT_None, IT_None},				RT_None,			0,			0},		//Slip road.
};
static_assert(NUM_ROWS(gasLotPlans) == LU_Max, "A row for each use.");
