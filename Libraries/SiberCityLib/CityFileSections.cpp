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
#include "CityPeopleFormat.h"
#include "TableRows.h"
#include "CityFileSections.h"


static_assert(sizeof(SCityHeader) + CITY_SECTIONS_MOST * sizeof(SCitySection) <= CITY_HEADER_SECTORS * CITY_SECTOR_BYTES, "The header and as many sections as there can be are in the file's first sectors.");


//Every section a city has, and the bytes of one of what's in it.
static const uint16	gaauiSections[][2] =
{
	{CITY_SECTION_PATTERNS, sizeof(SCityPattern)},
	{CITY_SECTION_CLASS_BLOCKS, sizeof(SClassBlock)},
	{CITY_SECTION_PICTURES, sizeof(SCityPictureEntry)},
	{CITY_SECTION_PIXELS, 1},
	{CITY_SECTION_REGION_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_REGIONS, CITY_SECTOR_BYTES},
	{CITY_SECTION_LOTS, sizeof(SCityLot)},
	{CITY_SECTION_REGION_LOTS, sizeof(uint16)},
	{CITY_SECTION_LOT_NUMBERS, sizeof(uint16)},
	{CITY_SECTION_NODES, sizeof(SCityNode)},
	{CITY_SECTION_EDGES, sizeof(SCityEdge)},
	{CITY_SECTION_LAYERS, CITY_SECTOR_BYTES},
	{CITY_SECTION_PROP_KINDS, sizeof(SCityPropKind)},
	{CITY_SECTION_PROP_PICTURES, sizeof(SCityPropPicture)},
	{CITY_SECTION_PROP_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_PROPS, CITY_SECTOR_BYTES},
	{CITY_SECTION_LINES, sizeof(SCityLine)},
	{CITY_SECTION_STATIONS, sizeof(SCityStation)},
	{CITY_SECTION_ROOMS, sizeof(SCityRoom)},
	{CITY_SECTION_HOMES, sizeof(SCityHome)},
	{CITY_SECTION_TIME, sizeof(SCityTime)},
	{CITY_SECTION_LOT_HOMES, sizeof(SCityLotHomes)},
	{CITY_SECTION_DWELLINGS, sizeof(SCityDwelling)},
	{CITY_SECTION_HOUSEHOLDS, sizeof(SCityHousehold)},
	{CITY_SECTION_PEOPLE, sizeof(SCityPerson)},
	{CITY_SECTION_TIES, sizeof(SCityTies)},
	{CITY_SECTION_POSTS, sizeof(SCityPost)},
	{CITY_SECTION_HOLDERS, sizeof(SItemHolder)},
	{CITY_SECTION_ITEM_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_ITEMS, CITY_SECTOR_BYTES},
	{CITY_SECTION_BUS_STOPS, sizeof(SCityBusStop)},
	{CITY_SECTION_BUS_LINES, sizeof(SCityBusLine)},
	{CITY_SECTION_BUS_WAYS, sizeof(uint16)},
	{CITY_SECTION_VEHICLES, sizeof(SOwnedVehicle)},
	{CITY_SECTION_CODES, sizeof(uint16)},
	{CITY_SECTION_TOLD, sizeof(SToldCode)},
	{CITY_SECTION_POCKETS, sizeof(uint16)},
	{CITY_SECTION_PARKING, sizeof(SParkingPlace)},
	{CITY_SECTION_OWNERS, sizeof(SOwner)},
	{CITY_SECTION_CORPORATIONS, sizeof(SCorporation)},
	{CITY_SECTION_PLACE_BOOKS, sizeof(SPlaceBook)},
	{CITY_SECTION_BOOKS, sizeof(SCorporationBook)},
	{CITY_SECTION_PURSE, sizeof(SCityPurse)},
};


//////////////////////////////////////////////////////////////////////////
//
// Where the items start in the file: sectors of their own hold the header
// and the sections.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetItemsStart(void)
{
	return CITY_HEADER_SECTORS * CITY_SECTOR_BYTES;
}


//////////////////////////////////////////////////////////////////////////
//
// Every section that a city's file has to have.
//
//////////////////////////////////////////////////////////////////////////
size NumSectionKinds(void) { return NUM_ROWS(gaauiSections); }
uint16 GetSectionKind(size ui) { return gaauiSections[ui][0]; }


//////////////////////////////////////////////////////////////////////////
//
// What the file says that one of a section's items is.  0 if it has no such
// section.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetSectionItemBytes(uint16 uiSection)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gaauiSections); ui++)
	{
		if (gaauiSections[ui][0] == uiSection)
		{
			return gaauiSections[ui][1];
		}
	}
	return 0;
}
