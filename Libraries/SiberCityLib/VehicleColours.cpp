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
#include <math.h>
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "Guide.h"
#include "CityTraffic.h"
#include "Props.h"
#include "VehicleColours.h"


#define TAXI_SIGN_LONG		1.7f	//Half of it, across the car, in fine cells.
#define TAXI_SIGN_DEEP		0.45f
#define TAXI_SIGN_HIGH		7		//Pixels.
#define TAXI_SIGN_STEPS		16


//What of a painted vehicle is its body: the hues it's painted in, how strong and how bright.
struct SVehicleBody
{
	int32		iHueFrom;
	int32		iHueTo;
	int32		iStrengthFrom;
	int32		iStrengthTo;
	int32		iBrightnessTo;
	int32		iGiven;			//How bright its top is painted: a colour is as given there.
};


static const SVehicleBody	gasVehicleBodies[VEHICLE_KINDS] =
{
	{160, 205,	28, 64,	135,	84},
	{325, 359,	18, 50,	135,	86},
	{15, 62,	18, 50,	118,	82},
	{85, 178,	4, 26,	130,	92},
};


static const SVehicleColour	gasVehicleColours[VEHICLE_KINDS][VEHICLE_COLOURS] =
{
	{{0x000000, false, 26},		{0x5c5f68, false, 24},	{0x6e6654, false, 22},	{0x9c7230, false, 28}},
	{{0x000000, false, 26},		{0x434f5e, true, 26},	{0x62645f, false, 26},	{0x33363d, true, 22}},
	{{0x000000, false, 30},		{0x48605f, true, 26},	{0x6c6a68, false, 24},	{0x4a465c, true, 20}},
	{{0x000000, false, 28},		{0x6a5a42, false, 26},	{0x4b5664, true, 24},	{0x706f69, false, 22}},
};


//////////////////////////////////////////////////////////////////////////
//
// iChance is 0 to 99.
//
//////////////////////////////////////////////////////////////////////////
uint8 PickVehicleColour(uint8 uiKind, int32 iChance)
{
	uint8	uiColour;

	if (uiKind >= VEHICLE_KINDS)
	{
		return (HasBeacons(uiKind) && (iChance >= BEACON_CALLS)) ? BEACON_OUT : 0;
	}
	for (uiColour = 0; (uiColour < VEHICLE_COLOURS - 1) && (iChance >= gasVehicleColours[uiKind][uiColour].iPick); uiColour++)
	{
		iChance -= gasVehicleColours[uiKind][uiColour].iPick;
	}
	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
// A painted picture of a vehicle, or of some of one, in another of its
// colours, its shading kept.  What isn't its body is as it was, but for a
// line of light.
//
//////////////////////////////////////////////////////////////////////////
void ColourVehicle(CColourPicture* pcPicture, uint8 uiKind, uint8 uiColour)
{
	const SVehicleBody*		psBody;
	const SVehicleColour*	psColour;
	SColourHue				sHue;
	ARGB32					sPixel;
	int32					x;
	int32					y;

	if (uiKind >= VEHICLE_KINDS)
	{
		if (HasBeacons(uiKind))
		{
			SetBeacons(pcPicture, uiColour);
		}
		return;
	}
	psBody = &gasVehicleBodies[uiKind];
	psColour = &gasVehicleColours[uiKind][uiColour];
	if (psColour->uiBody == 0)
	{
		return;
	}
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			sPixel = pcPicture->Get(x, y);
			sHue = GetColourHue(sPixel);
			if ((sPixel == COLOUR_CLEAR) || (sHue.iStrength == 0))
			{
				continue;
			}
			if ((sHue.iHue >= psBody->iHueFrom) && (sHue.iHue <= psBody->iHueTo) && (sHue.iStrength >= psBody->iStrengthFrom) && (sHue.iStrength <= psBody->iStrengthTo) && (sHue.iBrightness <= psBody->iBrightnessTo))
			{
				pcPicture->Set(x, y, ShadeColour(psColour->uiBody, sHue.iBrightness, psBody->iGiven));
			}
			else if (psColour->bAmber && (sHue.iHue >= 170) && (sHue.iHue <= 195) && (sHue.iStrength >= 30) && (sHue.iBrightness > 135))
			{
				pcPicture->Set(x, y, ShadeColour(0xe0aa62, sHue.iBrightness, 212));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool HasBeacons(uint8 uiKind)
{
	return (uiKind == VK_Police) || (uiKind == VK_Ambulance);
}


//////////////////////////////////////////////////////////////////////////
//
// The red and the blue by turns, for one that has them on.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetBeaconColour(uint8 uiColour, int32 iTick)
{
	if (uiColour == BEACON_OUT)
	{
		return BEACON_OUT;
	}
	return (iTick / BEACON_TICKS % 2 == 0) ? BEACON_RED : BEACON_BLUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SetBeacons(CColourPicture* pcPicture, uint8 uiColour)
{
	ARGB32	sRed;
	ARGB32	sBlue;
	ARGB32	sPixel;
	int32	x;
	int32	y;

	if (uiColour == 0)
	{
		return;
	}
	sRed = Set32BitColour((uint32)224, (uint32)74, (uint32)60, (uint32)255);
	sBlue = Set32BitColour((uint32)90, (uint32)176, (uint32)232, (uint32)255);
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			sPixel = pcPicture->Get(x, y);
			if (sPixel == sRed)
			{
				pcPicture->Set(x, y, (uiColour == BEACON_RED) ? Set32BitColour((uint32)255, (uint32)96, (uint32)74, (uint32)255) : Set32BitColour((uint32)84, (uint32)32, (uint32)34, (uint32)255));
			}
			else if (sPixel == sBlue)
			{
				pcPicture->Set(x, y, (uiColour == BEACON_BLUE) ? Set32BitColour((uint32)132, (uint32)214, (uint32)255, (uint32)255) : Set32BitColour((uint32)30, (uint32)56, (uint32)84, (uint32)255));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lit box across the roof of a car that's going forward that way.  sFoot
// is the middle of its bottom.
//
//////////////////////////////////////////////////////////////////////////
void DrawTaxiSign(CColourPicture* pcPicture, SInt32Vec2 sFoot, float fForwardX, float fForwardY)
{
	ARGB32	sColour;
	float	fAcross;
	float	fAlong;
	float	fX;
	float	fY;
	float	fNear;
	int32	iAcross;
	int32	iAlong;
	int32	iUp;
	int32	iX;
	int32	iY;

	//Everything of it from the bottom up, and the farthest first.
	fNear = (fForwardX + fForwardY >= 0.0f) ? 1.0f : -1.0f;
	for (iUp = 0; iUp <= TAXI_SIGN_HIGH; iUp++)
	{
		for (iAlong = -4; iAlong <= 4; iAlong++)
		{
			fAlong = fNear * TAXI_SIGN_DEEP * (float)iAlong / 4.0f;
			for (iAcross = -TAXI_SIGN_STEPS; iAcross <= TAXI_SIGN_STEPS; iAcross++)
			{
				fAcross = TAXI_SIGN_LONG * (float)iAcross / (float)TAXI_SIGN_STEPS;
				fX = fForwardX * fAlong - fForwardY * fAcross;
				fY = fForwardY * fAlong + fForwardX * fAcross;
				iX = sFoot.x + (int32)floorf((fX - fY) * (float)CELL_HALF_WIDTH / (float)PATTERN_SIZE + 0.5f);
				iY = sFoot.y + (int32)floorf((fX + fY) * (float)CELL_HALF_HEIGHT / (float)PATTERN_SIZE + 0.5f) - iUp;
				if ((iX < 0) || (iY < 0) || (iX >= pcPicture->GetWidth()) || (iY >= pcPicture->GetHeight()))
				{
					continue;
				}
				sColour = ((iAlong == 4) && (abs(iAcross) < TAXI_SIGN_STEPS - 1)) ? Set32BitColour((uint32)246, (uint32)204, (uint32)112, (uint32)255) : Set32BitColour((uint32)176, (uint32)130, (uint32)62, (uint32)255);
				sColour = (iUp <= 1) ? Set32BitColour((uint32)30, (uint32)26, (uint32)22, (uint32)255) : sColour;
				sColour = (iUp == TAXI_SIGN_HIGH) ? Set32BitColour((uint32)255, (uint32)236, (uint32)178, (uint32)255) : sColour;
				pcPicture->Set(iX, iY, sColour);
			}
		}
	}
}

