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
#include "StandardLib/Objects.h"
#include "CityMap.h"


struct SMapColour
{
	uint8	uiRed;
	uint8	uiGreen;
	uint8	uiBlue;
};


static const SMapColour	gasGroundColours[] =
{
	{96,	96,		104},	//Arterial.
	{72,	72,		80},	//Street.
	{52,	50,		54},	//Alley.
	{132,	132,	136},	//Pavement.
};


static const SMapColour	gasDistrictColours[] =
{
	{196,	92,		236},	//Dense commerce.
	{244,	176,	60},	//Light commerce.
	{44,	132,	208},	//Dense housing.
	{84,	204,	176},	//Light housing.
	{212,	148,	124},	//Light industry.
	{216,	64,		44},	//Industry.
};


static const SMapColour	gasUseColours[] =
{
	{92,	84,		72},	//Vacant.
	{72,	168,	72},	//Park.
	{120,	120,	132},	//Car park.
	{120,	132,	244},	//Offices.
	{84,	232,	232},	//Data hall.
	{232,	116,	196},	//Hotel.
	{244,	196,	72},	//Shops.
	{84,	164,	204},	//Apartments.
	{244,	244,	164},	//School.
	{244,	244,	244},	//Clinic.
	{60,	84,		196},	//Police.
	{212,	92,		52},	//Factory.
	{156,	104,	68},	//Warehouse.
	{244,	52,		52},	//Power station.
	{176,	168,	148},	//Yard.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 ScaleMapColour(const SMapColour* psColour, int32 iPercent)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;

	iRed = Lesser(psColour->uiRed * iPercent / 100, 255);
	iGreen = Lesser(psColour->uiGreen * iPercent / 100, 255);
	iBlue = Lesser(psColour->uiBlue * iPercent / 100, 255);
	return Set32BitColour((uint32)iRed, (uint32)iGreen, (uint32)iBlue, (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetCityMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours)
{
	SLayoutCell*		psCell;
	SLayoutCell*		psWest;
	SLayoutCell*		psNorth;
	SLayoutLot*			psLot;
	const SMapColour*	psColour;
	int32				iPercent;

	psCell = pcLayout->GetCell(x, y);
	if (psCell->uiGround != CG_Lot)
	{
		return ScaleMapColour(&gasGroundColours[psCell->uiGround], ((psCell->uiMarks & LAYOUT_CROSSING) != 0) ? 170 : 100);
	}
	if (psCell->uiLot == CITY_NONE)
	{
		return ScaleMapColour(&gasUseColours[LU_Vacant], 60);
	}

	psLot = pcLayout->GetLots()->Get(psCell->uiLot);
	if ((eColours == CMC_District) && (psLot->uiDistrict != CITY_NONE) && (psLot->eUse != LU_Yard))
	{
		psColour = &gasDistrictColours[pcLayout->GetDistricts()->Get(psLot->uiDistrict)->eKind];
	}
	else
	{
		psColour = &gasUseColours[psLot->eUse];
	}

	iPercent = 34 + psLot->iStoreys * 11;
	iPercent = (psLot->iStoreys > 5) ? 150 : iPercent;
	psWest = pcLayout->GetCell(x - 1, y);
	psNorth = pcLayout->GetCell(x, y - 1);
	if (((psWest != NULL) && (psWest->uiLot != psCell->uiLot)) || ((psNorth != NULL) && (psNorth->uiLot != psCell->uiLot)))
	{
		iPercent = iPercent / 2;
	}
	return ScaleMapColour(psColour, iPercent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> DrawCityMap(CCityLayout* pcLayout, ECityMapColours eColours, int32 iScale, ELifetime eLifetime)
{
	Ptr<CImage>		pImage;
	ARGB32*			psPixels;
	int32			iWidth;
	int32			iHeight;
	int32			x;
	int32			y;

	iWidth = pcLayout->GetWidth() * iScale;
	iHeight = pcLayout->GetDepth() * iScale;
	pImage = OLMalloc<CImage>(eLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	psPixels = (ARGB32*)pImage->GetData();
	for (y = 0; y < iHeight; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			psPixels[(size)y * iWidth + x] = GetCityMapColour(pcLayout, x / iScale, y / iScale, eColours);
		}
	}
	pImage->Changed();
	return pImage;
}

