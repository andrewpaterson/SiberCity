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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "Carriers.h"
#include "CityNumbers.h"
#include "Facades.h"
#include "VehiclePictures.h"
#include "VehicleColours.h"


#define VEHICLE_NEAREST		(3 * PATTERN_SIZE)	//Fine cells, more than any part of a vehicle is from its middle.


static const SVehicleSheet	gsTurnsSheet = {VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT, VEHICLE_BOX_X, VEHICLE_BOX_Y, VEHICLE_SHEET_DOWN, {1, 2, 4, 5, 7, 8, 10, 11}};
static const SVehicleSheet	gsWholeSheet = {VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y, VEHICLE_WHOLE_DOWN, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SVehiclePicture::Init(void)
{
	cColours.Init();
	cDepths.Init();
	cSeats.Init();
	sCorner.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SVehiclePicture::Kill(void)
{
	cSeats.Kill();
	cDepths.Kill();
	cColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The way a vehicle goes, a step long.
//
//////////////////////////////////////////////////////////////////////////
static void GetForward(uint8 uiHeading, float* pfX, float* pfY)
{
	*pfX = sinf((float)uiHeading * ONCE_ROUND / (float)VEHICLE_HEADINGS);
	*pfY = -cosf((float)uiHeading * ONCE_ROUND / (float)VEHICLE_HEADINGS);
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL.  Without bSeenInto the windows of what isn't walked in are as they're painted, as PaintCity needs them.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::Init(CPropTable* pcProps, CPropPictures* pcPictures, const char* szDirectory, bool bSeenInto)
{
	SVehiclePicture*	psPicture;
	int32				iKind;
	int32				iColour;
	int32				i;

	psPicture = &maaaasDoors[0][0][0][0];
	for (i = 0; i < VEHICLE_DOOR_KINDS * VEHICLE_COLOURS * VD_Max * VEHICLE_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Init();
	}
	psPicture = &maaaasOpen[0][0][0][0];
	for (i = 0; i < VK_Max * VEHICLE_COLOURS * CARRIER_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Init();
	}
	psPicture = &maaasOpenInsides[0][0][0];
	for (i = 0; i < VK_Max * CARRIER_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Init();
	}
	for (iKind = 0; (iKind < VEHICLE_DOOR_KINDS) && (szDirectory != NULL); iKind++)
	{
		if (!GetCarrier((uint8)iKind)->bWalkedIn && !GetCarrier((uint8)iKind)->bOpen)
		{
			LoadDoors(szDirectory, (uint8)iKind);
		}
	}
	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			for (i = 0; i < VEHICLE_HEADINGS; i++)
			{
				psPicture = &maaasPictures[iKind][iColour][i];
				psPicture->Init();
			}
			for (i = 0; (i < CS_Max) && (iKind < VEHICLE_KINDS); i++)
			{
				JoinHalves(pcProps, pcPictures, (uint8)iKind, (uint8)iColour, (ECitySide)i);
			}
		}
		if (szDirectory != NULL)
		{
			LoadSheet(szDirectory, (uint8)iKind, (iKind >= VEHICLE_KINDS) ? &gsWholeSheet : &gsTurnsSheet);
		}
		if (iKind >= VEHICLE_KINDS)
		{
			DrawBoxes((uint8)iKind);
		}
		for (i = 0; i < VEHICLE_HEADINGS; i++)
		{
			psPicture = &maasInsides[iKind][i];
			psPicture->Init();
		}
		if ((szDirectory != NULL) && (bSeenInto || GetCarrier((uint8)iKind)->bWalkedIn))
		{
			if (GetCarrier((uint8)iKind)->bOpen)
			{
				LoadNear(szDirectory, (uint8)iKind);
			}
			else
			{
				LoadInside(szDirectory, (uint8)iKind);
			}
		}
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			for (i = 0; i < VEHICLE_HEADINGS; i++)
			{
				psPicture = &maaasPictures[iKind][iColour][i];
				if (psPicture->cColours.GetWidth() == 0)
				{
					continue;
				}
				if ((iColour > 0) && ((iKind != VK_Car) || (iColour != TAXI_COLOUR)))
				{
					psPicture->cDepths.Copy(&maaasPictures[iKind][0][i].cDepths);	//They're all as near as the painted one.
				}
				else
				{
					DrawDepths(psPicture, (uint8)iKind, (uint8)i);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::Kill(void)
{
	SVehiclePicture*	psPicture;
	int32				iKind;
	int32				iColour;
	int32				i;

	psPicture = &maaaasDoors[0][0][0][0];
	for (i = 0; i < VEHICLE_DOOR_KINDS * VEHICLE_COLOURS * VD_Max * VEHICLE_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Kill();
	}
	psPicture = &maaaasOpen[0][0][0][0];
	for (i = 0; i < VK_Max * VEHICLE_COLOURS * CARRIER_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Kill();
	}
	psPicture = &maaasOpenInsides[0][0][0];
	for (i = 0; i < VK_Max * CARRIER_DOOR_STAGES * CS_Max; i++, psPicture++)
	{
		psPicture->Kill();
	}
	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (i = 0; i < VEHICLE_HEADINGS; i++)
		{
			maasInsides[iKind][i].Kill();
		}
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			for (i = 0; i < VEHICLE_HEADINGS; i++)
			{
				maaasPictures[iKind][iColour][i].Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A heading there's no picture of is shown as the nearest there is.  uiDoors is what GetCarrierDoors has.
//
//////////////////////////////////////////////////////////////////////////
SVehiclePicture* CVehiclePictures::Get(uint8 uiKind, uint8 uiColour, uint8 uiHeading, uint8 uiDoors)
{
	SVehiclePicture*	psOpen;

	psOpen = &maaaasOpen[uiKind][uiColour][Greater(uiDoors, 1) - 1][uiHeading / VEHICLE_HEADINGS_A_SIDE];
	if ((uiDoors > 0) && (uiHeading % VEHICLE_HEADINGS_A_SIDE == 0) && (psOpen->cColours.GetWidth() != 0))
	{
		return psOpen;
	}
	if (maaasPictures[uiKind][uiColour][uiHeading].cColours.GetWidth() == 0)
	{
		uiHeading = (uint8)((uiHeading + VEHICLE_HEADINGS_A_SIDE / 2) / VEHICLE_HEADINGS_A_SIDE * VEHICLE_HEADINGS_A_SIDE % VEHICLE_HEADINGS);
	}
	return &maaasPictures[uiKind][uiColour][uiHeading];
}


//////////////////////////////////////////////////////////////////////////
//
// What's behind the holes in its own picture.  NULL if it has none and isn't seen into.
//
//////////////////////////////////////////////////////////////////////////
SVehiclePicture* CVehiclePictures::GetInside(uint8 uiKind, uint8 uiHeading, uint8 uiDoors)
{
	SVehiclePicture*	psOpen;

	psOpen = &maaasOpenInsides[uiKind][Greater(uiDoors, 1) - 1][uiHeading / VEHICLE_HEADINGS_A_SIDE];
	if ((uiDoors > 0) && (uiHeading % VEHICLE_HEADINGS_A_SIDE == 0) && (psOpen->cColours.GetWidth() != 0))
	{
		return psOpen;
	}
	return (maasInsides[uiKind][uiHeading].cColours.GetWidth() != 0) ? &maasInsides[uiKind][uiHeading] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What whoever's on it is seen against, itself.  NULL for a kind that people get into, or if it isn't known how near it is.
//
//////////////////////////////////////////////////////////////////////////
SVehiclePicture* CVehiclePictures::GetSatOn(uint8 uiKind, uint8 uiColour, uint8 uiHeading)
{
	SVehiclePicture*	psPicture;

	psPicture = &maaasPictures[uiKind][uiColour][uiHeading];
	return (GetCarrier(uiKind)->bOpen && (psPicture->cSeats.GetWidth() != 0)) ? psPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a door that's open changes of a vehicle that stands pointing to that side.  NULL if none of it's seen, or there's no picture.  They
// get in at its left, which is only seen of those that point south or west.
//
//////////////////////////////////////////////////////////////////////////
SVehiclePicture* CVehiclePictures::GetDoor(uint8 uiKind, uint8 uiColour, const SVehicleDoor* psDoor, uint8 uiSide)
{
	SVehiclePicture*	psPicture;

	if ((uiKind >= VEHICLE_DOOR_KINDS) || (psDoor->uiOpen < VEHICLE_DOOR_HALF) || ((psDoor->uiDoor == VD_Side) && ((uiSide == CS_North) || (uiSide == CS_East))))
	{
		return NULL;
	}
	psPicture = &maaaasDoors[uiKind][uiColour][psDoor->uiDoor * VEHICLE_DOOR_STAGES + ((psDoor->uiOpen >= VEHICLE_DOOR_WIDE) ? 1 : 0)][uiSide];
	return (psPicture->cColours.GetWidth() != 0) ? psPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// In all of the kind's colours.  Some have no doors at their back.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadDoors(const char* szDirectory, uint8 uiKind)
{
	CColourPicture		cSheet;
	CChars				szName;
	CChars				szFileName;
	CInt32Rect			cBox;
	SVehiclePicture		sCut;
	SVehiclePicture*	psPicture;
	uint8				uiColour;
	int32				iDown;
	int32				i;

	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(" doors");
	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", szName.Text());
	iDown = (HasBackDoors(uiKind) ? (int32)VD_Max : 1) * VEHICLE_DOOR_STAGES;
	cSheet.Init();
	if (cSheet.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_BOX_WIDTH, iDown * VEHICLE_BOX_HEIGHT))
	{
		for (i = 0; i < CS_Max * iDown; i++)
		{
			sCut.cColours.Init();
			GetSheetBox(&cBox, i, VEHICLE_SHEET_ACROSS, VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			CutTurn(&cSheet, &sCut, &cBox, VEHICLE_BOX_X, VEHICLE_BOX_Y);
			for (uiColour = 0; (uiColour < VEHICLE_COLOURS) && (sCut.cColours.GetWidth() != 0); uiColour++)
			{
				psPicture = &maaaasDoors[uiKind][uiColour][i / CS_Max][i % CS_Max];
				psPicture->sCorner = sCut.sCorner;
				psPicture->cColours.Copy(&sCut.cColours);
				ColourVehicle(&psPicture->cColours, uiKind, uiColour);
				DrawDepths(psPicture, uiKind, (uint8)(i % CS_Max * VEHICLE_HEADINGS_A_SIDE));
			}
			sCut.cColours.Kill();
		}
	}
	cSheet.Kill();
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the sheet's ways in all of the kind's colours.  None is if the sheet isn't there or isn't the right size.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadSheet(const char* szDirectory, uint8 uiKind, const SVehicleSheet* psSheet)
{
	CColourPicture		cSheet;
	CChars				szFileName;
	SVehiclePicture		sCut;
	SVehiclePicture*	psPicture;
	CInt32Rect			cBox;
	uint8				uiHeading;
	uint8				uiColour;
	int32				i;

	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", gasVehicleKinds[uiKind].szName);
	cSheet.Init();
	if (cSheet.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * psSheet->iWidth, psSheet->iDown * psSheet->iHeight))
	{
		for (i = 0; i < VEHICLE_SHEET_ACROSS * psSheet->iDown; i++)
		{
			uiHeading = psSheet->auiHeadings[i];
			sCut.cColours.Init();
			GetSheetBox(&cBox, i, VEHICLE_SHEET_ACROSS, psSheet->iWidth, psSheet->iHeight);
			CutTurn(&cSheet, &sCut, &cBox, psSheet->iMiddleX, psSheet->iMiddleY);
			for (uiColour = 0; (uiColour < VEHICLE_COLOURS) && (sCut.cColours.GetWidth() != 0); uiColour++)
			{
				psPicture = &maaasPictures[uiKind][uiColour][uiHeading];
				psPicture->sCorner = sCut.sCorner;
				psPicture->cColours.Copy(&sCut.cColours);
				ColourVehicle(&psPicture->cColours, uiKind, uiColour);
				if ((uiKind == VK_Car) && (uiColour == TAXI_COLOUR))
				{
					AddTaxiSign(psPicture, uiHeading);
				}
			}
			sCut.cColours.Kill();
		}
	}
	cSheet.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same in all of the kind's colours, and as near as the outside is, so that whatever hides that hides it too.  Only what's behind a
// hole is kept, as the outside is drawn over the rest.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadInside(const char* szDirectory, uint8 uiKind)
{
	CColourPicture		cSheet;
	CColourPicture		cNear;
	CChars				szName;
	CChars				szFileName;
	CInt32Rect			cBox;
	uint8				uiHeading;

	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(" inside near");
	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", szName.Text());
	cNear.Init();
	cNear.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	szFileName.Kill();
	szName.Kill();
	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(" inside");
	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", szName.Text());
	cSheet.Init();
	if (cSheet.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX))
	{
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			if (!GetCarrier(uiKind)->bWalkedIn)
			{
				GetSheetBox(&cBox, uiHeading, VEHICLE_SHEET_ACROSS, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
				CutTurn(&cSheet, &maasInsides[uiKind][uiHeading], &cBox, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
				CutWindows(uiKind, uiHeading);
				ReadSeats(&maasInsides[uiKind][uiHeading], &cNear, uiHeading);
				continue;
			}
			CutInside(&cSheet, &maasInsides[uiKind][uiHeading], &maaasPictures[uiKind][0][uiHeading], uiKind, uiHeading);
			ReadSeats(&maasInsides[uiKind][uiHeading], &cNear, uiHeading);
		}
		if (GetCarrier(uiKind)->bWalkedIn)
		{
			LoadOpen(szDirectory, uiKind, &cSheet, &cNear);
		}
	}
	cSheet.Kill();
	cNear.Kill();
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How near each of what people sit on is, in all of its colours.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadNear(const char* szDirectory, uint8 uiKind)
{
	CColourPicture	cNear;
	CChars			szName;
	CChars			szFileName;
	uint8			uiHeading;
	uint8			uiColour;

	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(" near");
	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", szName.Text());
	cNear.Init();
	if (cNear.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX))
	{
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			for (uiColour = 0; uiColour < VEHICLE_COLOURS; uiColour++)
			{
				ReadSeats(&maaasPictures[uiKind][uiColour][uiHeading], &cNear, uiHeading);
			}
		}
	}
	cNear.Kill();
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How near its seats, its poles and the rest of it are, from the sheet that says so.  Without one nobody's behind any of them.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::ReadSeats(SVehiclePicture* psInside, CColourPicture* pcNear, uint8 uiHeading)
{
	CInt32Rect	cBox;
	int32		iGrey;
	int32		x;
	int32		y;

	if ((pcNear->GetWidth() == 0) || (psInside->cColours.GetWidth() == 0))
	{
		return;
	}
	GetSheetBox(&cBox, uiHeading, VEHICLE_SHEET_ACROSS, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	psInside->cSeats.Init(psInside->cColours.GetWidth(), psInside->cColours.GetHeight());
	for (y = 0; y < psInside->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psInside->cColours.GetWidth(); x++)
		{
			iGrey = Get8BitRedColour(pcNear->Get(cBox.GetLeft() + VEHICLE_WHOLE_BOX_X + psInside->sCorner.x + x, cBox.GetTop() + VEHICLE_WHOLE_BOX_Y + psInside->sCorner.y + y));
			psInside->cSeats.Set(x, y, (uint16)((iGrey == 0) ? 0 : (MOVER_DEPTH_MIDDLE + (iGrey - INSIDE_NEAR_MIDDLE) * DEPTH_UNITS / INSIDE_NEAR_UNITS)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Holes in its picture, in all of its colours, wherever its inside is seen.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CutWindows(uint8 uiKind, uint8 uiHeading)
{
	SVehiclePicture*	psInside;
	SVehiclePicture*	psOutside;
	SInt32Vec2			sFrom;
	uint8				uiColour;
	int32				x;
	int32				y;

	psInside = &maasInsides[uiKind][uiHeading];
	if (psInside->cColours.GetWidth() == 0)
	{
		return;
	}
	DrawDepths(psInside, uiKind, uiHeading);
	for (uiColour = 0; uiColour < VEHICLE_COLOURS; uiColour++)
	{
		psOutside = &maaasPictures[uiKind][uiColour][uiHeading];
		sFrom.Init(psInside->sCorner.x - psOutside->sCorner.x, psInside->sCorner.y - psOutside->sCorner.y);
		for (y = Greater(0, -sFrom.y); y < Lesser(psInside->cColours.GetHeight(), psOutside->cColours.GetHeight() - sFrom.y); y++)
		{
			for (x = Greater(0, -sFrom.x); x < Lesser(psInside->cColours.GetWidth(), psOutside->cColours.GetWidth() - sFrom.x); x++)
			{
				if (psInside->cColours.Get(x, y) != COLOUR_CLEAR)
				{
					psOutside->cColours.Set(x + sFrom.x, y + sFrom.y, COLOUR_CLEAR);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CutInside(CColourPicture* pcInsides, SVehiclePicture* psInside, SVehiclePicture* psOutside, uint8 uiKind, uint8 uiHeading)
{
	CInt32Rect	cBox;
	int32		x;
	int32		y;

	GetSheetBox(&cBox, uiHeading, VEHICLE_SHEET_ACROSS, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	CutTurn(pcInsides, psInside, &cBox, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
	for (y = 0; y < psInside->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psInside->cColours.GetWidth(); x++)
		{
			if (psOutside->cColours.Get(x + psInside->sCorner.x - psOutside->sCorner.x, y + psInside->sCorner.y - psOutside->sCorner.y) != COLOUR_CLEAR)
			{
				psInside->cColours.Set(x, y, COLOUR_CLEAR);
			}
		}
	}
	if (psInside->cColours.GetWidth() != 0)
	{
		DrawDepths(psInside, uiKind, uiHeading);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With its doors open.  Where they aren't seen the boxes are empty, and it's shown as if they were shut.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadOpen(const char* szDirectory, uint8 uiKind, CColourPicture* pcInsides, CColourPicture* pcNear)
{
	CColourPicture		cSheet;
	CChars				szName;
	CChars				szFileName;
	CInt32Rect			cBox;
	SVehiclePicture*	psFirst;
	SVehiclePicture*	psPicture;
	uint8				uiColour;
	uint8				uiHeading;
	int32				i;

	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(" doors");
	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", szName.Text());
	cSheet.Init();
	if (cSheet.LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, CARRIER_DOOR_STAGES * VEHICLE_WHOLE_BOX))
	{
		for (i = 0; i < CARRIER_DOOR_STAGES * CS_Max; i++)
		{
			uiHeading = (uint8)(i % CS_Max * VEHICLE_HEADINGS_A_SIDE);
			psFirst = &maaaasOpen[uiKind][0][i / CS_Max][i % CS_Max];
			GetSheetBox(&cBox, i, VEHICLE_SHEET_ACROSS, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
			CutTurn(&cSheet, psFirst, &cBox, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
			if (psFirst->cColours.GetWidth() == 0)
			{
				continue;
			}
			CutInside(pcInsides, &maaasOpenInsides[uiKind][i / CS_Max][i % CS_Max], psFirst, uiKind, uiHeading);
			ReadSeats(&maaasOpenInsides[uiKind][i / CS_Max][i % CS_Max], pcNear, uiHeading);
			for (uiColour = VEHICLE_COLOURS; uiColour > 0; uiColour--)
			{
				psPicture = &maaaasOpen[uiKind][uiColour - 1][i / CS_Max][i % CS_Max];
				if (psPicture != psFirst)
				{
					psPicture->sCorner = psFirst->sCorner;
					psPicture->cColours.Copy(&psFirst->cColours);
				}
				ColourVehicle(&psPicture->cColours, uiKind, (uint8)(uiColour - 1));
				DrawDepths(psPicture, uiKind, uiHeading);
			}
		}
	}
	cSheet.Kill();
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The ways there's still no picture of are boxes, the same in all of the kind's colours.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::DrawBoxes(uint8 uiKind)
{
	SVehiclePicture*	psPicture;
	uint8				uiHeading;
	uint8				uiColour;

	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		psPicture = maaasPictures[uiKind][0] + uiHeading;
		if (psPicture->cColours.GetWidth() != 0)
		{
			continue;
		}
		DrawBox(psPicture, uiKind, uiHeading);
		for (uiColour = 1; uiColour < VEHICLE_COLOURS; uiColour++)
		{
			maaasPictures[uiKind][uiColour][uiHeading].sCorner = psPicture->sCorner;
			maaasPictures[uiKind][uiColour][uiHeading].cColours.Copy(&psPicture->cColours);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As big as the vehicle, and lighter where it's higher.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::DrawBox(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading)
{
	CColourPicture	cPicture;
	CInt32Rect		cBox;
	float			fForwardX;
	float			fForwardY;
	int32			iNear;
	int32			x;
	int32			y;

	cPicture.Init(VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	GetForward(uiHeading, &fForwardX, &fForwardY);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			if (FindNearest(uiKind, fForwardX, fForwardY, x - VEHICLE_WHOLE_BOX_X, y - VEHICLE_WHOLE_BOX_Y, &iNear))
			{
				cPicture.Set(x, y, ScaleColour(GetColour(0x5c6f74), 200 - y, 160));
			}
		}
	}
	cBox.Init(VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	CutTurn(&cPicture, psPicture, &cBox, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On its roof, a little behind the middle of the car.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::AddTaxiSign(SVehiclePicture* psPicture, uint8 uiHeading)
{
	SInt32Vec2	sFoot;
	float		fForwardX;
	float		fForwardY;
	float		fBack;

	GetForward(uiHeading, &fForwardX, &fForwardY);
	fBack = (float)(PATTERN_SIZE / 2 - TAXI_SIGN_PLACE);
	sFoot.x = (int32)floorf((fForwardY - fForwardX) * fBack * (float)CELL_HALF_WIDTH / (float)PATTERN_SIZE + 0.5f) - psPicture->sCorner.x;
	sFoot.y = (int32)floorf((-fForwardX - fForwardY) * fBack * (float)CELL_HALF_HEIGHT / (float)PATTERN_SIZE + 0.5f) - TAXI_ROOF - psPicture->sCorner.y;
	DrawTaxiSign(&psPicture->cColours, sFoot, fForwardX, fForwardY);
}


//////////////////////////////////////////////////////////////////////////
//
// A box of the sheet without the clear edges round what's in it.  An empty
// one stays no picture.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CutTurn(CColourPicture* pcSheet, SVehiclePicture* psPicture, CInt32Rect* pcBox, int32 iMiddleX, int32 iMiddleY)
{
	CInt32Rect	cDrawn;

	if (pcSheet->FindDrawn(&cDrawn, pcBox))
	{
		psPicture->sCorner.Init(cDrawn.GetLeft() - pcBox->GetLeft() - iMiddleX, cDrawn.GetTop() - pcBox->GetTop() - iMiddleY);
		psPicture->cColours.Kill();
		psPicture->cColours.Init(cDrawn.GetWidth(), cDrawn.GetHeight());
		psPicture->cColours.Draw(pcSheet, &cDrawn, 0, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nose is turned to the side it's going to, and the tail, in the game
// cell behind, the other way.  The nearer of the two is drawn last.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::JoinHalves(CPropTable* pcProps, CPropPictures* pcPictures, uint8 uiKind, uint8 uiColour, ECitySide eSide)
{
	const SPropShape*	psShape;
	SPropPicture*		apsHalves[2];
	SVehiclePicture*	psPicture;
	SInt32Vec3			sFine;
	SInt32Vec2			asPlaces[2];
	SInt32Vec2			sStep;
	SInt32Vec2			sHigh;
	uint8				uiTurn;
	int32				i;
	int32				iFirst;

	psPicture = &maaasPictures[uiKind][uiColour][eSide * VEHICLE_HEADINGS_A_SIDE];
	sStep = GetSideStep(eSide);
	for (i = 0; i < 2; i++)
	{
		uiTurn = (uint8)((eSide + i * 2) & 3);
		psShape = pcProps->Get((uint16)(GetVehicleProp(uiKind, uiColour) + i));
		apsHalves[i] = pcPictures->Get(pcPictures->Find((uint16)(GetVehicleProp(uiKind, uiColour) + i), uiTurn));

		//The middle is where the two cells meet, half way along that side.
		sFine.Init(psShape->asHomes[uiTurn].x - PATTERN_SIZE / 2, psShape->asHomes[uiTurn].y - PATTERN_SIZE / 2, 0);
		sFine.x += ((i == 0) ? sStep.x : -sStep.x) * PATTERN_SIZE / 2;
		sFine.y += ((i == 0) ? sStep.y : -sStep.y) * PATTERN_SIZE / 2;
		asPlaces[i] = GetFineScreenPlace(sFine);
		asPlaces[i].Init(asPlaces[i].x + apsHalves[i]->sCorner.x, asPlaces[i].y + apsHalves[i]->sCorner.y);
	}

	psPicture->sCorner.Init(Lesser(asPlaces[0].x, asPlaces[1].x), Lesser(asPlaces[0].y, asPlaces[1].y));
	sHigh.x = Greater(asPlaces[0].x + apsHalves[0]->cColours.GetWidth(), asPlaces[1].x + apsHalves[1]->cColours.GetWidth());
	sHigh.y = Greater(asPlaces[0].y + apsHalves[0]->cColours.GetHeight(), asPlaces[1].y + apsHalves[1]->cColours.GetHeight());
	psPicture->cColours.Kill();
	psPicture->cColours.Init(sHigh.x - psPicture->sCorner.x, sHigh.y - psPicture->sCorner.y);
	iFirst = (sStep.x + sStep.y > 0) ? 1 : 0;
	for (i = 0; i < 2; i++)
	{
		psPicture->cColours.Draw(&apsHalves[i ^ iFirst]->cColours, asPlaces[i ^ iFirst].x - psPicture->sCorner.x, asPlaces[i ^ iFirst].y - psPicture->sCorner.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place in a plain box as big as the vehicle on that pixel's line
// of sight, as what x + y is there in fine cells.  iX and iY are from the
// vehicle's middle on the road.
//
//////////////////////////////////////////////////////////////////////////
bool CVehiclePictures::FindNearest(uint8 uiKind, float fForwardX, float fForwardY, int32 iX, int32 iY, int32* piNear)
{
	const SVehicleKind*	psKind;
	float				fAcross;
	float				fDown;
	float				fX;
	float				fY;
	float				fHigh;
	int32				iNear;

	psKind = &gasVehicleKinds[uiKind];

	//In fine cells: what x - y is there, and what x + y would be on the road.
	fAcross = (float)iX * (float)PATTERN_SIZE / (float)CELL_HALF_WIDTH;
	fDown = (float)iY * (float)PATTERN_SIZE / (float)CELL_HALF_HEIGHT;
	for (iNear = VEHICLE_NEAREST; iNear > -VEHICLE_NEAREST; iNear--)
	{
		fX = ((float)iNear + fAcross) / 2.0f;
		fY = ((float)iNear - fAcross) / 2.0f;
		fHigh = ((float)iNear - fDown) * (float)CELL_HALF_HEIGHT / (float)(PATTERN_SIZE * FINE_HEIGHT);
		if ((fabsf(fX * fForwardX + fY * fForwardY) <= (float)psKind->iLong / 2.0f) && (fabsf(fX * fForwardY - fY * fForwardX) <= (float)psKind->iWide / 2.0f) && (fHigh >= 0.0f) && (fHigh <= (float)psKind->iHigh))
		{
			*piNear = iNear;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How near each pixel is, as if the vehicle were a plain box, or its middle's
// where the picture is a little bigger than the box.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::DrawDepths(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading)
{
	float	fForwardX;
	float	fForwardY;
	int32	iNear;
	int32	x;
	int32	y;

	GetForward(uiHeading, &fForwardX, &fForwardY);
	psPicture->cDepths.Kill();
	psPicture->cDepths.Init(psPicture->cColours.GetWidth(), psPicture->cColours.GetHeight());
	for (y = 0; y < psPicture->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psPicture->cColours.GetWidth(); x++)
		{
			if (psPicture->cColours.Get(x, y) != COLOUR_CLEAR)
			{
				iNear = 0;
				FindNearest(uiKind, fForwardX, fForwardY, psPicture->sCorner.x + x, psPicture->sCorner.y + y, &iNear);
				psPicture->cDepths.Set(x, y, (uint16)(MOVER_DEPTH_MIDDLE + iNear * DEPTH_UNITS));
			}
		}
	}
}

