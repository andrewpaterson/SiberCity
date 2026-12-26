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
#include "BaseLib/FileUtil.h"
#include "BaseLib/IntegerHelper.h"
#include "CityLayout.h"
#include "Facades.h"
#include "VehiclePictures.h"


#define VEHICLE_NEAREST		(3 * PATTERN_SIZE)	//Fine cells, more than any part of a vehicle is from its middle.


//The sheets' names, by EVehicleKind.
static const char*	gaszVehicleKinds[VK_Max] = {"car", "wedge saloon", "van", "truck", "police car", "bus", "ambulance", "rubbish truck", "train front", "train middle", "train end", "train start", "train back"};


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::Init(CPropTable* pcProps, CPropPictures* pcPictures, const char* szDirectory)
{
	SVehiclePicture*	psPicture;
	int32				iKind;
	int32				iColour;
	int32				i;

	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			for (i = 0; i < VEHICLE_HEADINGS; i++)
			{
				psPicture = &maaasPictures[iKind][iColour][i];
				psPicture->cColours.Init();
				psPicture->cDepths.Init();
				psPicture->sCorner.Init(0, 0);
			}
			for (i = 0; (i < CS_Max) && (iKind < VEHICLE_KINDS); i++)
			{
				JoinHalves(pcProps, pcPictures, (uint8)iKind, (uint8)iColour, (ECitySide)i);
			}
		}
		if (iKind >= VEHICLE_KINDS)
		{
			LoadWhole(szDirectory, (uint8)iKind);
		}
		else if (szDirectory != NULL)
		{
			LoadTurns(szDirectory, (uint8)iKind);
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
					CopyDepths((uint8)iKind, (uint8)iColour, (uint8)i);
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
	int32	iKind;
	int32	iColour;
	int32	i;

	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			for (i = 0; i < VEHICLE_HEADINGS; i++)
			{
				maaasPictures[iKind][iColour][i].cDepths.Kill();
				maaasPictures[iKind][iColour][i].cColours.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A heading there's no picture of is shown as the nearest there is.
//
//////////////////////////////////////////////////////////////////////////
SVehiclePicture* CVehiclePictures::Get(uint8 uiKind, uint8 uiColour, uint8 uiHeading)
{
	if (maaasPictures[uiKind][uiColour][uiHeading].cColours.GetWidth() == 0)
	{
		uiHeading = (uint8)((uiHeading + 1) / 3 * 3 % VEHICLE_HEADINGS);
	}
	return &maaasPictures[uiKind][uiColour][uiHeading];
}


//////////////////////////////////////////////////////////////////////////
//
// None is if the sheet isn't there or isn't the right size.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadTurns(const char* szDirectory, uint8 uiKind)
{
	static const uint8	auiHeadings[VEHICLE_SHEET_ACROSS * VEHICLE_SHEET_DOWN] = {1, 2, 4, 5, 7, 8, 10, 11};
	CFileUtil			cFileUtil;
	CColourPicture		cSheet;
	CChars				szFileName;
	SVehiclePicture*	psPicture;
	CInt32Rect			cBox;
	SInt32Vec2			sMiddle;
	uint8				uiColour;
	int32				i;

	GetPaintedFileName(&szFileName, szDirectory, "Vehicles", gaszVehicleKinds[uiKind]);
	cSheet.Init();
	if (cFileUtil.Exists(szFileName.Text()) && cSheet.Load(szFileName.Text()) && (cSheet.GetWidth() == VEHICLE_SHEET_ACROSS * VEHICLE_BOX_WIDTH) && (cSheet.GetHeight() == VEHICLE_SHEET_DOWN * VEHICLE_BOX_HEIGHT))
	{
		sMiddle.Init(VEHICLE_BOX_X, VEHICLE_BOX_Y);
		for (i = 0; i < VEHICLE_SHEET_ACROSS * VEHICLE_SHEET_DOWN; i++)
		{
			cBox.Init(i % VEHICLE_SHEET_ACROSS * VEHICLE_BOX_WIDTH, i / VEHICLE_SHEET_ACROSS * VEHICLE_BOX_HEIGHT, (i % VEHICLE_SHEET_ACROSS + 1) * VEHICLE_BOX_WIDTH, (i / VEHICLE_SHEET_ACROSS + 1) * VEHICLE_BOX_HEIGHT);
			for (uiColour = 0; uiColour < VEHICLE_COLOURS; uiColour++)
			{
				psPicture = &maaasPictures[uiKind][uiColour][auiHeadings[i]];
				CutTurn(&cSheet, psPicture, &cBox, sMiddle);
				ColourVehicle(&psPicture->cColours, uiKind, uiColour);
				if ((uiKind == VK_Car) && (uiColour == TAXI_COLOUR))
				{
					AddTaxiSign(psPicture, auiHeadings[i]);
				}
			}
		}
	}
	cSheet.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The ways that aren't on a sheet are boxes.  szDirectory may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::LoadWhole(const char* szDirectory, uint8 uiKind)
{
	CFileUtil			cFileUtil;
	CColourPicture		cSheet;
	CChars				szFileName;
	SVehiclePicture*	psPicture;
	CInt32Rect			cBox;
	SInt32Vec2			sMiddle;
	uint8				uiColour;
	bool				bSheet;
	int32				i;

	cSheet.Init();
	bSheet = false;
	if (szDirectory != NULL)
	{
		GetPaintedFileName(&szFileName, szDirectory, "Vehicles", gaszVehicleKinds[uiKind]);
		bSheet = cFileUtil.Exists(szFileName.Text()) && cSheet.Load(szFileName.Text()) && (cSheet.GetWidth() == VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX) && (cSheet.GetHeight() == VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
		szFileName.Kill();
	}

	sMiddle.Init(VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
	for (i = 0; i < VEHICLE_HEADINGS; i++)
	{
		cBox.Init(i % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, i / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, (i % VEHICLE_SHEET_ACROSS + 1) * VEHICLE_WHOLE_BOX, (i / VEHICLE_SHEET_ACROSS + 1) * VEHICLE_WHOLE_BOX);
		for (uiColour = 0; uiColour < VEHICLE_COLOURS; uiColour++)
		{
			psPicture = &maaasPictures[uiKind][uiColour][i];
			if (bSheet)
			{
				CutTurn(&cSheet, psPicture, &cBox, sMiddle);
				ColourVehicle(&psPicture->cColours, uiKind, uiColour);
			}
			if (psPicture->cColours.GetWidth() != 0)
			{
				continue;
			}
			if (uiColour == 0)
			{
				DrawBox(psPicture, uiKind, (uint8)i);
			}
			else
			{
				CopyColours(uiKind, uiColour, (uint8)i);
			}
		}
	}
	cSheet.Kill();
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
	SInt32Vec2		sMiddle;
	int32			iNear;
	int32			x;
	int32			y;

	cPicture.Init(VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	cPicture.Fill(COLOUR_CLEAR);
	sMiddle.Init(VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			if (FindNearest(uiKind, uiHeading, x - sMiddle.x, y - sMiddle.y, &iNear))
			{
				cPicture.Set(x, y, ShadeColour(0x5c6f74, 200 - y, 160));
			}
		}
	}
	cBox.Init(0, 0, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	CutTurn(&cPicture, psPicture, &cBox, sMiddle);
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

	fForwardX = sinf((float)uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS);
	fForwardY = -cosf((float)uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS);
	fBack = (float)(PATTERN_SIZE / 2 - TAXI_SIGN_PLACE);
	sFoot.x = (int32)floorf((fForwardY - fForwardX) * fBack * (float)CELL_HALF_WIDTH / (float)PATTERN_SIZE + 0.5f) - psPicture->sCorner.x;
	sFoot.y = (int32)floorf((-fForwardX - fForwardY) * fBack * (float)CELL_HALF_HEIGHT / (float)PATTERN_SIZE + 0.5f) - TAXI_ROOF - psPicture->sCorner.y;
	DrawTaxiSign(&psPicture->cColours, sFoot, fForwardX, fForwardY);
}


//////////////////////////////////////////////////////////////////////////
//
// A box is the same in all of a kind's colours.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CopyColours(uint8 uiKind, uint8 uiColour, uint8 uiHeading)
{
	SVehiclePicture*	psFrom;
	SVehiclePicture*	psTo;

	psFrom = &maaasPictures[uiKind][0][uiHeading];
	psTo = &maaasPictures[uiKind][uiColour][uiHeading];
	psTo->sCorner = psFrom->sCorner;
	psTo->cColours.Kill();
	psTo->cColours.Init(psFrom->cColours.GetWidth(), psFrom->cColours.GetHeight());
	memcpy(psTo->cColours.GetRow(0), psFrom->cColours.GetRow(0), (size)psFrom->cColours.GetWidth() * psFrom->cColours.GetHeight() * sizeof(ARGB32));
}


//////////////////////////////////////////////////////////////////////////
//
// All the colours of a kind are as near as the painted one.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CopyDepths(uint8 uiKind, uint8 uiColour, uint8 uiHeading)
{
	CDepthPicture*	pcFrom;
	CDepthPicture*	pcTo;
	int32			x;
	int32			y;

	pcFrom = &maaasPictures[uiKind][0][uiHeading].cDepths;
	pcTo = &maaasPictures[uiKind][uiColour][uiHeading].cDepths;
	pcTo->Init(pcFrom->GetWidth(), pcFrom->GetHeight());
	for (y = 0; y < pcFrom->GetHeight(); y++)
	{
		for (x = 0; x < pcFrom->GetWidth(); x++)
		{
			pcTo->Set(x, y, pcFrom->Get(x, y));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box of the sheet without the clear edges round what's in it.  An empty
// one stays no picture.
//
//////////////////////////////////////////////////////////////////////////
void CVehiclePictures::CutTurn(CColourPicture* pcSheet, SVehiclePicture* psPicture, CInt32Rect* pcBox, SInt32Vec2 sMiddle)
{
	SInt32Vec2	sLow;
	SInt32Vec2	sHigh;
	int32		x;
	int32		y;

	sLow.Init(pcBox->GetWidth(), pcBox->GetHeight());
	sHigh.Init(0, 0);
	for (y = 0; y < pcBox->GetHeight(); y++)
	{
		for (x = 0; x < pcBox->GetWidth(); x++)
		{
			if (pcSheet->Get(pcBox->GetLeft() + x, pcBox->GetTop() + y) != COLOUR_CLEAR)
			{
				sLow.Init(Lesser(sLow.x, x), Lesser(sLow.y, y));
				sHigh.Init(Greater(sHigh.x, x + 1), Greater(sHigh.y, y + 1));
			}
		}
	}
	if (sHigh.x == 0)
	{
		return;
	}

	psPicture->sCorner.Init(sLow.x - sMiddle.x, sLow.y - sMiddle.y);
	psPicture->cColours.Kill();
	psPicture->cColours.Init(sHigh.x - sLow.x, sHigh.y - sLow.y);
	for (y = sLow.y; y < sHigh.y; y++)
	{
		for (x = sLow.x; x < sHigh.x; x++)
		{
			psPicture->cColours.Set(x - sLow.x, y - sLow.y, pcSheet->Get(pcBox->GetLeft() + x, pcBox->GetTop() + y));
		}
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

	psPicture = &maaasPictures[uiKind][uiColour][eSide * 3];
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
bool CVehiclePictures::FindNearest(uint8 uiKind, uint8 uiHeading, int32 iX, int32 iY, int32* piNear)
{
	const SVehicleKind*	psKind;
	float				fForwardX;
	float				fForwardY;
	float				fAcross;
	float				fDown;
	float				fX;
	float				fY;
	float				fHigh;
	int32				iNear;

	psKind = &gasVehicleKinds[uiKind];
	fForwardX = sinf((float)uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS);
	fForwardY = -cosf((float)uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS);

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
	int32	iNear;
	int32	x;
	int32	y;

	psPicture->cDepths.Kill();
	psPicture->cDepths.Init(psPicture->cColours.GetWidth(), psPicture->cColours.GetHeight());
	for (y = 0; y < psPicture->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psPicture->cColours.GetWidth(); x++)
		{
			if (psPicture->cColours.Get(x, y) != COLOUR_CLEAR)
			{
				iNear = 0;
				FindNearest(uiKind, uiHeading, psPicture->sCorner.x + x, psPicture->sCorner.y + y, &iNear);
				psPicture->cDepths.Set(x, y, (uint16)(VEHICLE_DEPTH_MIDDLE + iNear * DEPTH_UNITS));
			}
		}
	}
}

