/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/ArrayTemplate.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/VehiclePictures.h"
#include "PythonMath.h"
#include "LawStar.h"


#define STAR_POINTS		8
#define STAR_NOTCHES	(1.0 / 1.95)	//Of how far out its points are,
#define STAR_RING		(.72 / 1.95)
#define STAR_MIDDLE		(.4 / 1.95)
#define STAR_TALLER		1.08		//It's drawn wider than it's high, and would look squat.
#define STAR_FINE		8			//Each pixel is looked at in so many places, each way.
#define STAR_ROUND		2			//Pixels more than it needs, each way.
#define WALL_ALONG_X	5.0			//Pixels for a fine cell along a wall that faces south.  One that faces east is its mirror image.
#define WALL_ALONG_Y	2.5

//In fine cells from the car's middle on the road.
#define CAR_STAR_ALONG	1.05
#define CAR_STAR_WIDE	3.9
#define CAR_STAR_HIGH	2.35
#define CAR_STAR_SIZE	1.2


enum EStarPart
{
	SR_None,
	SR_Gold,
	SR_Ring,
	SR_Middle,
};


static const SPaint	gsStarEdge = {30, 26, 24, false};
static const SPaint	gsStarGold = {206, 172, 88, false};
static const SPaint	gsStarLit = {238, 212, 136, false};
static const SPaint	gsStarRing = {120, 92, 44, false};


//////////////////////////////////////////////////////////////////////////
//
// By how far along and up something is from its middle.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInStar(float64 fAlong, float64 fHigh, float64 fSize)
{
	const float64	fHalf = PyRadians(180.0 / STAR_POINTS);
	float64			fTurned;
	float64			fFar;
	float64			fEdgeX;
	float64			fEdgeY;

	//As far round as it is from the nearest point, and which side of the edge from there to the next notch.
	fTurned = PyMod(atan2(fAlong, fHigh), 2 * fHalf);
	fTurned = PyLesser(fTurned, 2 * fHalf - fTurned);
	fFar = hypot(fAlong, fHigh);
	fEdgeX = fSize * STAR_NOTCHES * sin(fHalf);
	fEdgeY = fSize * STAR_NOTCHES * cos(fHalf) - fSize;
	return (fFar <= fSize) && (fEdgeX * (fFar * cos(fTurned) - fSize) - fEdgeY * fFar * sin(fTurned) <= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What most of a pixel is.
//
//////////////////////////////////////////////////////////////////////////
static EStarPart GetStarPart(float64 x, float64 y, float64 fAlongX, float64 fAlongY, float64 fSize)
{
	float64	fAlong;
	float64	fHigh;
	float64	fFar;
	int32	iIn;
	int32	iRing;
	int32	iMiddle;
	int32	i;

	iIn = 0;
	iRing = 0;
	iMiddle = 0;
	for (i = 0; i < STAR_FINE * STAR_FINE; i++)
	{
		fAlong = (x + (i % STAR_FINE + .5) / STAR_FINE) / fAlongX;
		fHigh = (fAlong * fAlongY - (y + (i / STAR_FINE + .5) / STAR_FINE)) / FINE_HEIGHT * STAR_TALLER;
		fFar = hypot(fAlong, fHigh);
		iIn += IsInStar(fAlong, fHigh, fSize) ? 1 : 0;
		iRing += (fFar < fSize * STAR_RING) ? 1 : 0;
		iMiddle += (fFar < fSize * STAR_MIDDLE) ? 1 : 0;
	}
	i = STAR_FINE * STAR_FINE / 2;
	return (iIn < i) ? SR_None : ((iMiddle >= i) ? SR_Middle : ((iRing >= i) ? SR_Ring : SR_Gold));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetPartPaint(EStarPart ePart, bool bEdge)
{
	switch (ePart)
	{
	case SR_Ring:	return gsStarRing;
	case SR_Middle:	return gsStarLit;
	default:		return bEdge ? gsStarLit : gsStarGold;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Gold, lit from the upper left, with a dark edge and a dark ring in its middle.
//
//////////////////////////////////////////////////////////////////////////
void DrawLawStar(CSheet* pcSheet, float64 x, float64 y, float64 fAlongX, float64 fAlongY, float64 fSize)
{
	CArrayTemplate<uint8>	auiParts;		//EStarPart of each pixel in a box round it.
	uint8*					puiPart;
	int32					iWide;
	int32					iHigh;
	int32					iLeft;
	int32					iTop;
	int32					i;
	int32					j;

	iWide = ((int32)ceil(fSize * fabs(fAlongX)) + STAR_ROUND) * 2 + 1;
	iHigh = ((int32)ceil(fSize * (fabs(fAlongY) + FINE_HEIGHT)) + STAR_ROUND) * 2 + 1;
	iLeft = (int32)floor(x) - iWide / 2;
	iTop = (int32)floor(y) - iHigh / 2;
	auiParts.Init();
	auiParts.Resize(iWide * iHigh);
	for (j = 0; j < iHigh; j++)
	{
		for (i = 0; i < iWide; i++)
		{
			*auiParts.Get(j * iWide + i) = (uint8)GetStarPart(iLeft + i - x, iTop + j - y, fAlongX, fAlongY, fSize);
		}
	}
	for (j = 1; j < iHigh - 1; j++)
	{
		for (i = 1; i < iWide - 1; i++)
		{
			puiPart = auiParts.Get(j * iWide + i);
			if (*puiPart != SR_None)
			{
				pcSheet->SetPaint(iLeft + i, iTop + j, GetPartPaint((EStarPart)*puiPart, (puiPart[-iWide] == SR_None) || (puiPart[-1] == SR_None)));
			}
			else if ((puiPart[-1] | puiPart[1] | puiPart[-iWide] | puiPart[iWide]) != SR_None)
			{
				pcSheet->SetPaint(iLeft + i, iTop + j, gsStarEdge);
			}
		}
	}
	auiParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As DrawLawStar has it, by the pixel that it's the middle of and the four beside that.
//
//////////////////////////////////////////////////////////////////////////
SPaint GetLawStarPaint(float64 fAlong, float64 fHigh, float64 fSize, const SPaint& sBehind)
{
	EStarPart	aeParts[4];		//Above, to the left, below and to the right.
	EStarPart	ePart;
	float64		x;
	float64		y;
	int32		i;

	x = fAlong * WALL_ALONG_X - .5;
	y = fAlong * WALL_ALONG_Y - fHigh * FINE_HEIGHT - .5;
	ePart = GetStarPart(x, y, WALL_ALONG_X, WALL_ALONG_Y, fSize);
	for (i = 0; i < 4; i++)
	{
		aeParts[i] = GetStarPart(x + ((i == 1) ? -1 : ((i == 3) ? 1 : 0)), y + ((i == 0) ? -1 : ((i == 2) ? 1 : 0)), WALL_ALONG_X, WALL_ALONG_Y, fSize);
	}
	if (ePart != SR_None)
	{
		return GetPartPaint(ePart, (aeParts[0] == SR_None) || (aeParts[1] == SR_None));
	}
	return ((aeParts[0] | aeParts[1] | aeParts[2] | aeParts[3]) != SR_None) ? gsStarEdge : sBehind;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawPoliceCar(int iArguments, char** aszArguments)
{
	CSheet	cSheet;
	float64	fForwardX;
	float64	fForwardY;
	float64	fAlongX;
	float64	fAlongY;
	float64	fEast;
	float64	fSouth;
	int32	iHeading;
	int32	iSide;
	bool	bResult;

	if (!cSheet.LoadWhole(PAINTED_FOLDER "police car.png"))
	{
		return false;
	}
	for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
	{
		fForwardX = sin(PyRadians(iHeading * 360.0 / VEHICLE_HEADINGS));
		fForwardY = -cos(PyRadians(iHeading * 360.0 / VEHICLE_HEADINGS));
		fAlongX = (fForwardX - fForwardY) * 5;
		fAlongY = (fForwardX + fForwardY) * 2.5;
		iSide = (fAlongX > 0) ? 1 : -1;		//Its right side is seen, or its left.
		fEast = CAR_STAR_ALONG * fForwardX - iSide * CAR_STAR_WIDE * fForwardY;
		fSouth = CAR_STAR_ALONG * fForwardY + iSide * CAR_STAR_WIDE * fForwardX;
		DrawLawStar(&cSheet, iHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_X + (fEast - fSouth) * 5,
					iHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_Y + (fEast + fSouth) * 2.5 - CAR_STAR_HIGH * FINE_HEIGHT, fAlongX, fAlongY, CAR_STAR_SIZE);
	}
	bResult = cSheet.SaveChanged(PICTURES_FOLDER "Vehicles/police car.png");
	cSheet.Kill();
	return bResult;
}

