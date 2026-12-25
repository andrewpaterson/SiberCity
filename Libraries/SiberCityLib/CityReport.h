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
#ifndef __CITY_REPORT_H__
#define __CITY_REPORT_H__
#include "BaseLib/Chars.h"
#include "CityGrid.h"
#include "PictureList.h"


//How big a city is, by what it's kept as.
struct SCitySizes
{
	size	uiPatterns;			//Air is one.
	size	uiClassBlocks;		//The different blocks of classes they come to, but those all one class, which need none.
	size	uiPictures;
	size	uiPictureGroundOnly;	//Those of the level the ground is in.
	size	uiCells;			//Game cells that aren't air.
	size	uiRuns;
	size	uiColumnBytes;
	size	uiRunBytes;
	size	uiLargestRegion;	//Its columns and runs, in bytes.
	size	uiProps;
	size	uiMostProps;		//In a region.
};


void	GetCitySizes(CCityGrid* pcGrid, CPictureList* pcPictures, SCitySizes* psDest);
void	ReportCity(CCityGrid* pcGrid, CPictureList* pcPictures, CChars* pszDest);


#endif // __CITY_REPORT_H__

