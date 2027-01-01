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
#ifndef __CITY_MAP_H__
#define __CITY_MAP_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "CityLayers.h"
#include "CityLayout.h"


enum ECityMapColours
{
	CMC_District,
	CMC_Use,
	CMC_Traffic,		//This and the rest are one of the simulation's layers.
	CMC_Pollution,
	CMC_Crime,
	CMC_LandValue,
	CMC_Gangs,			//Whose streets they are.

	CMC_Max,
};


//What one of the map's colours is, at its usual brightness.
struct SCityMapKey
{
	ARGB32		sColour;
	const char*	szName;
};


//The layout seen from above, iScale pixels to a game cell and north at the top.  Roads are greys, people's crossings
//lighter; a lot has the colour of its district or its use, brighter the higher it's built, and a darker line round it.
//Schools, clinics, police and power stations and train stations have their own bright colours whichever it is.
//With pcLayers, a layer's square is the brighter the more there is, and the roads show through.
Ptr<CImage>	DrawCityMap(CCityLayout* pcLayout, ECityMapColours eColours, int32 iScale, ELifetime eLifetime, CCityLayers* pcLayers = NULL);
ARGB32		GetCityMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours);
void		GetCityMapKey(ECityMapColours eColours, CArrayTemplate<SCityMapKey>* pasDest);
ARGB32		GetCityMapKeyColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours);
const char*	GetCityMapNote(ECityMapColours eColours);
uint32		GetCityMapChanges(ECityMapColours eColours, CCityLayers* pcLayers);

//What's at a game cell, for whoever points at it: what it is and how high, what it's among, and what the map's colours say of it.  Nothing's
//added for one that's off the map.
void		AppendLotName(CChars* pszDest, CCity* pcCity, uint16 uiLot);
void		AppendCityMapTip(CChars* pszDest, CCity* pcCity, SInt32Vec2 sCell, ECityMapColours eColours, CCityLayers* pcLayers);

extern const char* const	gaszMapColourNames[CMC_Max];


#endif // __CITY_MAP_H__

