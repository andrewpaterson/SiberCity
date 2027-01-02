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
#include <math.h>
#include "CityFormat.h"
#include "CityNumbers.h"
#include "FanDrawer.h"
#include "Props.h"


#define FAN_SWING_MOST		0.44f	//Radians to either side.
#define FAN_NECK			4		//Pixels across that a pole is, at the most.
#define FAN_HUB_ACROSS		1.0f	//Pixels from the middle of its cage to where its blades meet, as it's painted: across, to the side that its face goes up to,
#define FAN_HUB_DOWN		0.75f	//and down.
#define FAN_RIM				0.70f	//How far out the blades go on a standing one.  Its cage doesn't turn.
#define FAN_BAR_BRIGHT		150		//What's brighter than this on a street one's face is the bars over it.
#define STREET_FAN_RADIUS	2.3f	//Fine cells.
#define FAN_ACROSS			((float32)(CELL_HALF_WIDTH) / PATTERN_SIZE)		//Pixels that a fine cell is across, along a wall.
#define INSIDE_HUB			0.45f	//Where the hub of one in a wall ends, in fine cells.
#define INSIDE_SAMPLES		3		//Each way, of its painting for a pixel.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsDrawnFan(uint16 uiProp) { return (uiProp == PR_StandingFan) || (uiProp == PR_StreetFan); }


//////////////////////////////////////////////////////////////////////////
//
// A standing one's head is what's wider than its pole, from the top of its picture.  It's a slanted round, so the way it slants is that of the pixels it has.
//
//////////////////////////////////////////////////////////////////////////
static bool FindHead(SPropPicture* psProp, SFanDisc* psDest)
{
	CColourPicture*	pcColours;
	int32			iFirst;
	int32			iLast;
	int32			iWide;
	int32			iLeft;
	int32			iRight;
	int32			iTop;
	int64			iSlants;
	int32			x;
	int32			y;

	pcColours = &psProp->cColours;
	iLeft = pcColours->GetWidth();
	iRight = 0;
	iTop = -1;
	psDest->iNeck = 0;
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		iFirst = pcColours->GetWidth();
		iLast = -1;
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			if (pcColours->Get(x, y) != COLOUR_CLEAR)
			{
				iFirst = (iLast < 0) ? x : iFirst;
				iLast = x;
			}
		}
		iWide = iLast - iFirst + 1;
		iTop = ((iTop < 0) && (iLast >= 0)) ? y : iTop;
		if ((iTop >= 0) && (y > iTop + FAN_NECK) && (iWide <= FAN_NECK))
		{
			psDest->iNeck = y;
			break;
		}
		if (iLast >= 0)
		{
			iLeft = (iFirst < iLeft) ? iFirst : iLeft;
			iRight = (iLast > iRight) ? iLast : iRight;
		}
	}
	if (psDest->iNeck == 0)
	{
		return false;
	}
	psDest->sMiddle.Init((float32)(iLeft + iRight + 1) * 0.5f, (float32)(iTop + psDest->iNeck) * 0.5f);
	iSlants = 0;
	for (y = iTop; y < psDest->iNeck; y++)
	{
		for (x = iLeft; x <= iRight; x++)
		{
			iSlants += (pcColours->Get(x, y) != COLOUR_CLEAR) ? (int64)(2 * x - iLeft - iRight) * (2 * y - iTop - psDest->iNeck + 1) : 0;
		}
	}
	psDest->fSlope = (iSlants > 0) ? 0.5f : -0.5f;
	psDest->sMiddle.Init(psDest->sMiddle.x - psDest->fSlope * 2.0f * FAN_HUB_ACROSS, psDest->sMiddle.y + FAN_HUB_DOWN);
	psDest->fRadius = (float32)(iRight - iLeft + 1) * 0.5f / FAN_ACROSS;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A street one's is where its bars cross, as it's painted, and it's only seen on two of its turns.
//
//////////////////////////////////////////////////////////////////////////
bool FindFanDisc(SPropPicture* psProp, SFanDisc* psDest)
{
	if (psProp->uiProp == PR_StandingFan)
	{
		return FindHead(psProp, psDest);
	}
	if ((psProp->uiTurn != CS_North) && (psProp->uiTurn != CS_West))
	{
		return false;
	}
	psDest->sMiddle = (psProp->uiTurn == CS_North) ? SFloat32Vec2(27.5f, 49.5f) : SFloat32Vec2(40.5f, 48.5f);
	psDest->fRadius = STREET_FAN_RADIUS;
	psDest->fSlope = (psProp->uiTurn == CS_North) ? 0.5f : -0.5f;
	psDest->iNeck = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBar(ARGB32 sColour) { return (Get8BitRedColour(sColour) + Get8BitGreenColour(sColour) + Get8BitBlueColour(sColour)) > 3 * FAN_BAR_BRIGHT; }
static ARGB32 GetAt(CColourPicture* pcColours, int32 x, int32 y) { return ((x >= 0) && (y >= 0) && (x < pcColours->GetWidth()) && (y < pcColours->GetHeight())) ? pcColours->Get(x, y) : COLOUR_CLEAR; }


//////////////////////////////////////////////////////////////////////////
//
// The prop as it's painted, with its head faced iSwing of FAN_SWINGS and its blades iSpin of FAN_SPINS round.  Each pixel of that is where it comes from in the
// painting: back from how the head's swung to how it's painted, and then round its middle in its own plane.
//
//////////////////////////////////////////////////////////////////////////
void DrawFan(SPropPicture* psProp, CDepthPicture* pcFromDepths, SFanDisc* psDisc, int32 iSwing, int32 iSpin, CColourPicture* pcColours, CDepthPicture* pcDepths)
{
	CColourPicture*	pcFrom;
	ARGB32			sColour;
	float32			fSwing;
	float32			fAcross;	//Pixels to the right for each of those along the head as it's painted, and
	float32			fDown;		//down for those.
	float32			fCos;
	float32			fSin;
	float32			fAlong;		//In fine cells from its middle, along it,
	float32			fUp;		//and down it.
	float32			fTurned;
	float32			fFar;
	int32			iFromX;
	int32			iFromY;
	int32			iSpunX;
	int32			iSpunY;
	int32			x;
	int32			y;
	bool			bHead;

	pcFrom = &psProp->cColours;
	pcColours->Fill(COLOUR_CLEAR);
	pcDepths->Fill(0);
	fSwing = ((float32)iSwing / (float32)(FAN_SWINGS / 2) - 1.0f) * FAN_SWING_MOST;
	fAcross = cosf(fSwing) - sinf(fSwing);
	fDown = (cosf(fSwing) + sinf(fSwing)) * psDisc->fSlope;
	fCos = cosf((float32)iSpin * ONCE_ROUND / FAN_SPINS);
	fSin = sinf((float32)iSpin * ONCE_ROUND / FAN_SPINS);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			iFromX = x - FAN_BESIDE;
			iFromY = y - FAN_BESIDE;
			sColour = GetAt(pcFrom, iFromX, iFromY);
			bHead = (psDisc->iNeck == 0) || (iFromY < psDisc->iNeck + FAN_BESIDE);
			if (bHead)
			{
				fAlong = (float32)iFromX + 0.5f - psDisc->sMiddle.x;
				fUp = (float32)iFromY + 0.5f - psDisc->sMiddle.y;
				if (psDisc->iNeck != 0)
				{
					fAlong /= fAcross;
					fUp -= fAlong * fDown;
					iFromX = (int32)floorf(psDisc->sMiddle.x + fAlong);
					iFromY = (int32)floorf(psDisc->sMiddle.y + fUp + fAlong * psDisc->fSlope);
					//What's under the head is its pole, which stays where it is.
					if ((iFromY < psDisc->iNeck) && (GetAt(pcFrom, iFromX, iFromY) != COLOUR_CLEAR))
					{
						sColour = GetAt(pcFrom, iFromX, iFromY);
					}
					else
					{
						iFromX = x - FAN_BESIDE;
						iFromY = y - FAN_BESIDE;
						sColour = (iFromY >= psDisc->iNeck) ? sColour : (ARGB32)COLOUR_CLEAR;
						fUp = 1000.0f;
					}
				}
				else
				{
					fUp -= fAlong * psDisc->fSlope;
				}
				fAlong /= FAN_ACROSS;
				fUp /= (float32)FINE_HEIGHT;
				fFar = sqrtf(fAlong * fAlong + fUp * fUp);
				if ((fFar < psDisc->fRadius * ((psDisc->iNeck != 0) ? FAN_RIM : 1.0f)) && (sColour != COLOUR_CLEAR) && ((psDisc->iNeck != 0) || !IsBar(sColour)))
				{
					fTurned = (fAlong * fCos + fUp * fSin) * FAN_ACROSS;
					iSpunX = (int32)floorf(psDisc->sMiddle.x + fTurned);
					iSpunY = (int32)floorf(psDisc->sMiddle.y + (fUp * fCos - fAlong * fSin) * (float32)FINE_HEIGHT + fTurned * psDisc->fSlope);
					if ((GetAt(pcFrom, iSpunX, iSpunY) != COLOUR_CLEAR) && ((psDisc->iNeck != 0) || !IsBar(GetAt(pcFrom, iSpunX, iSpunY))))
					{
						sColour = GetAt(pcFrom, iSpunX, iSpunY);
					}
				}
			}
			if (sColour != COLOUR_CLEAR)
			{
				pcColours->Set(x, y, sColour);
				pcDepths->Set(x, y, pcFromDepths->Get(iFromX, iFromY));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its frame and its blades side by side, straight on.
//
//////////////////////////////////////////////////////////////////////////
void LoadFanInside(CColourPicture* pcDest, const char* szDirectory)
{
	CChars	szFileName;

	pcDest->Init();
	if (szDirectory != NULL)
	{
		GetPaintedFileName(&szFileName, szDirectory, "Insides", FAN_INSIDE_SHEET);
		if (!pcDest->LoadSized(szFileName.Text(), FAN_INSIDE_SIZE * FIP_Max, FAN_INSIDE_SIZE, NULL))
		{
			pcDest->Kill();
			pcDest->Init();
		}
		szFileName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetInsidePart(CColourPicture* pcPainted, EFanInsidePart ePart, float32 fAlong, float32 fUp)
{
	int32	x;
	int32	y;

	x = (int32)floorf(fAlong * FAN_INSIDE_FINE + FAN_INSIDE_SIZE * 0.5f);
	y = (int32)floorf(FAN_INSIDE_SIZE * 0.5f - fUp * FAN_INSIDE_FINE);
	return ((x >= 0) && (x < FAN_INSIDE_SIZE) && (y >= 0) && (y < FAN_INSIDE_SIZE)) ? pcPainted->Get(ePart * FAN_INSIDE_SIZE + x, y) : COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// Blades that have turned so far behind a frame that hasn't, as all that a pixel has of them.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetPaintedInside(CColourPicture* pcPainted, float32 fAlong, float32 fUp, float32 fTurned)
{
	ARGB32	sColour;
	float32	fOverAlong;
	float32	fOverUp;
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iNum;
	int32	i;

	iRed = 0;
	iGreen = 0;
	iBlue = 0;
	iNum = 0;
	for (i = 0; i < INSIDE_SAMPLES * INSIDE_SAMPLES; i++)
	{
		fOverAlong = fAlong + ((i % INSIDE_SAMPLES + 0.5f) / INSIDE_SAMPLES - 0.5f) / FAN_ACROSS;
		fOverUp = fUp + ((i / INSIDE_SAMPLES + 0.5f) / INSIDE_SAMPLES - 0.5f) / FINE_HEIGHT;
		sColour = GetInsidePart(pcPainted, FIP_Frame, fOverAlong, fOverUp);
		if (sColour == COLOUR_CLEAR)
		{
			sColour = GetInsidePart(pcPainted, FIP_Blades, fOverAlong * cosf(fTurned) - fOverUp * sinf(fTurned), fOverAlong * sinf(fTurned) + fOverUp * cosf(fTurned));
		}
		if (sColour != COLOUR_CLEAR)
		{
			iRed += Get8BitRedColour(sColour);
			iGreen += Get8BitGreenColour(sColour);
			iBlue += Get8BitBlueColour(sColour);
			iNum++;
		}
	}
	return (iNum != 0) ? Set32BitColour((uint8)(iRed / iNum), (uint8)(iGreen / iNum), (uint8)(iBlue / iNum)) : GetColour(0x0b1114);
}


//////////////////////////////////////////////////////////////////////////
//
// The wall's hole is there, and dark.  A level's picture has half of it: its middle is where the two halves of the storey meet.
//
//////////////////////////////////////////////////////////////////////////
void DrawFanInside(CColourPicture* pcDest, CColourPicture* pcPainted, ECitySide eSide, bool bUpper, float32 fMiddle, int32 iSpin)
{
	ARGB32	sColour;
	float32	fAlong;		//Fine cells from its middle, along the wall
	float32	fUp;		//and up it.
	float32	fFar;
	float32	fRound;
	float32	fSign;
	int32	x;
	int32	y;

	fSign = (eSide == CS_North) ? 1.0f : -1.0f;
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (pcDest->Get(x, y) == COLOUR_CLEAR)
			{
				continue;
			}
			//Its wall is a fine cell thick, and what's seen is the inside of that.
			fAlong = fSign * ((float32)x + 0.5f - CELL_HALF_WIDTH) / FAN_ACROSS + 1.0f;
			fUp = ((float32)(PATTERN_SIZE * FINE_HEIGHT) + (fAlong + 1.0f) * (float32)CELL_HALF_HEIGHT / PATTERN_SIZE - (float32)y - 0.5f) / FINE_HEIGHT - (bUpper ? 0.0f : (float32)PATTERN_SIZE);
			fAlong -= fMiddle;
			fFar = sqrtf(fAlong * fAlong + fUp * fUp);
			if ((fFar >= FAN_INSIDE_RADIUS) || (bUpper != (fUp >= 0.0f)))
			{
				continue;
			}
			if (pcPainted->GetWidth() != 0)
			{
				pcDest->Set(x, y, GetPaintedInside(pcPainted, fAlong, fUp, (float32)iSpin * ONCE_ROUND / FAN_SPINS));
				continue;
			}
			fRound = (atan2f(fUp, fAlong) + fFar * FAN_INSIDE_LEAN) / ONCE_ROUND + (float32)iSpin / FAN_SPINS + 1.0f;
			fRound = fRound * FAN_INSIDE_BLADES - floorf(fRound * FAN_INSIDE_BLADES);
			sColour = GetColour(0x0b1114);
			sColour = ((fFar < FAN_INSIDE_RING) && (fRound < 0.55f)) ? GetColour((fRound < 0.2f) ? 0x54706c : 0x36504f) : sColour;
			sColour = (fFar < INSIDE_HUB) ? GetColour(0x7f948c) : sColour;
			sColour = (fFar >= FAN_INSIDE_RING) ? GetColour((fUp > 0.0f) ? 0x66807a : 0x455c58) : sColour;
			pcDest->Set(x, y, sColour);
		}
	}
}

