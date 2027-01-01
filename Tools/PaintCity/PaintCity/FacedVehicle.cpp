/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehiclePictures.h"
#include "PythonMath.h"
#include "FacedVehicle.h"


#define FACED_GUIDE_BOX		128			//Of each road way on the guide, two in a row,
#define FACED_GUIDE_X		64			//and where the vehicle's middle on the road is in it.
#define FACED_GUIDE_Y		94
#define FACED_GUIDE_ACROSS	2
#define FACED_ROUND			20			//Corners of a wheel.
#define FACED_CREASE		.6			//How light an edge between two of its plates is in the guide.


static const SPaint	gsVehicleEdge = {8, 8, 12, false};
static const SPaint	gsVehicleLine = {15, 16, 20, false};		//Between two plates, from a way that isn't painted: a line that's laid on from another is broken.


//////////////////////////////////////////////////////////////////////////
//
// Where something is from a vehicle's middle on the road, in pixels, and how near it is.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 ProjectOnRoad(const SFloat64Vec3& sPlace, uint8 uiHeading)
{
	SFloat64Vec3	sSeen;
	float64			fForwardX;
	float64			fForwardY;
	float64			fEast;
	float64			fSouth;

	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fEast = sPlace.x * fForwardX - sPlace.y * fForwardY;
	fSouth = sPlace.x * fForwardY + sPlace.y * fForwardX;
	sSeen.Init((fEast - fSouth) * 5, (fEast + fSouth) * 2.5 - sPlace.z * FINE_HEIGHT, (fEast + fSouth) * 1.2 + sPlace.z);
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::Init(int32 iLastPlate, int32 iAsModelled)
{
	masFaces.Init();
	mcPainted.Init();
	miLastPlate = iLastPlate;
	miAsModelled = iAsModelled;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::Kill(void)
{
	mcPainted.Kill();
	masFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFacedVehicle::Load(const char* szPainted) { return mcPainted.LoadWhole(szPainted); }
void CFacedVehicle::DrawOver(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading) { }
SPaint CFacedVehicle::Finish(const SPaint& sPaint, int32 iSurface) { return sPaint; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SVehicleFace* CFacedVehicle::Add(const SPaint& sPaint, int32 iSurface, float64 fNearer)
{
	SVehicleFace*	psFace;

	psFace = masFaces.Add();
	psFace->sPaint = sPaint;
	psFace->iSurface = iSurface;
	psFace->fNearer = fNearer;
	psFace->bSeam = false;
	psFace->iPoints = 0;
	return psFace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::AddFace(const SPaint& sPaint, int32 iSurface, float64 fNearer, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4)
{
	SVehicleFace*	psFace;

	psFace = Add(sPaint, iSurface, fNearer);
	psFace->asPoints[0] = s1;
	psFace->asPoints[1] = s2;
	psFace->asPoints[2] = s3;
	psFace->asPoints[3] = s4;
	psFace->iPoints = 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::AddSeam(const SPaint& sPaint, int32 iSurface, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4)
{
	AddFace(sPaint, iSurface, .1, s1, s2, s3, s4);
	masFaces.Get(masFaces.NumElements() - 1)->bSeam = true;
}


//////////////////////////////////////////////////////////////////////////
//
// On one of its sides.
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::AddRound(const SPaint& sPaint, int32 iSurface, float64 fNearer, float64 fAlong, float64 fAcross, float64 fHigh, float64 fRadius)
{
	SVehicleFace*	psFace;
	int32		i;

	psFace = Add(sPaint, iSurface, fNearer);
	for (i = 0; i < FACED_ROUND; i++)
	{
		psFace->asPoints[i].Init(fAlong + fRadius * sin(PyRadians(i * 360.0 / FACED_ROUND)), fAcross, fHigh + fRadius * cos(PyRadians(i * 360.0 / FACED_ROUND)));
	}
	psFace->iPoints = FACED_ROUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::Look(CArrayTemplate<SVehicleSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading)
{
	size	ui;

	pasSeen->Init();
	pasSeen->Resize(iBox * iBox);
	for (ui = 0; ui < pasSeen->NumElements(); ui++)
	{
		pasSeen->Get(ui)->psFace = NULL;
	}
	for (ui = 0; ui < masFaces.NumElements(); ui++)
	{
		LookAtFace(pasSeen, iBox, iMiddleX, iMiddleY, uiHeading, masFaces.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel whose middle's in it, if nothing nearer is.  Where that is on it goes by three of its corners, the widest apart.
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::LookAtFace(CArrayTemplate<SVehicleSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, const SVehicleFace* psFace)
{
	SFloat64Vec3	asSeen[FACED_POINTS];
	SVehicleSeen*		psSeen;
	float64			fArea;
	float64			fWidest;
	float64			f1;
	float64			f2;
	float64			fNear;
	int32			iSecond;
	int32			iThird;
	int32			i;
	int32			j;
	int32			x;
	int32			y;

	for (i = 0; i < psFace->iPoints; i++)
	{
		asSeen[i] = ProjectOnRoad(psFace->asPoints[i], uiHeading);
		asSeen[i].x += iMiddleX;
		asSeen[i].y += iMiddleY;
	}
	fWidest = 0;
	iSecond = 1;
	iThird = 2;
	for (i = 1; i < psFace->iPoints - 1; i++)
	{
		for (j = i + 1; j < psFace->iPoints; j++)
		{
			fArea = (asSeen[i].x - asSeen[0].x) * (asSeen[j].y - asSeen[0].y) - (asSeen[j].x - asSeen[0].x) * (asSeen[i].y - asSeen[0].y);
			if (fabs(fArea) > fabs(fWidest))
			{
				fWidest = fArea;
				iSecond = i;
				iThird = j;
			}
		}
	}
	if (fabs(fWidest) < 1)
	{
		return;
	}
	for (y = 0; y < iBox; y++)
	{
		for (x = 0; x < iBox; x++)
		{
			if (!IsInOutline(asSeen, psFace->iPoints, x + .5, y + .5))
			{
				continue;
			}
			f1 = ((x + .5 - asSeen[0].x) * (asSeen[iThird].y - asSeen[0].y) - (asSeen[iThird].x - asSeen[0].x) * (y + .5 - asSeen[0].y)) / fWidest;
			f2 = ((asSeen[iSecond].x - asSeen[0].x) * (y + .5 - asSeen[0].y) - (x + .5 - asSeen[0].x) * (asSeen[iSecond].y - asSeen[0].y)) / fWidest;
			fNear = asSeen[0].z + f1 * (asSeen[iSecond].z - asSeen[0].z) + f2 * (asSeen[iThird].z - asSeen[0].z) + psFace->fNearer * .3;
			psSeen = pasSeen->Get(y * iBox + x);
			if ((psSeen->psFace == NULL) || (fNear > psSeen->fNear))
			{
				psSeen->psFace = psFace;
				psSeen->fNear = fNear;
				psSeen->sPlace.Init(psFace->asPoints[0].x + f1 * (psFace->asPoints[iSecond].x - psFace->asPoints[0].x) + f2 * (psFace->asPoints[iThird].x - psFace->asPoints[0].x),
									psFace->asPoints[0].y + f1 * (psFace->asPoints[iSecond].y - psFace->asPoints[0].y) + f2 * (psFace->asPoints[iThird].y - psFace->asPoints[0].y),
									psFace->asPoints[0].z + f1 * (psFace->asPoints[iSecond].z - psFace->asPoints[0].z) + f2 * (psFace->asPoints[iThird].z - psFace->asPoints[0].z));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Black, for something that's seen beside nothing.
//
//////////////////////////////////////////////////////////////////////////
static void DrawEdge(CSheet* pcSheet, CArrayTemplate<SVehicleSeen>* pasSeen, int32 iLeft, int32 iTop, int32 iBox)
{
	int32	x;
	int32	y;

	for (y = 1; y < iBox - 1; y++)
	{
		for (x = 1; x < iBox - 1; x++)
		{
			if ((pasSeen->Get(y * iBox + x)->psFace == NULL) && ((pasSeen->Get(y * iBox + x - 1)->psFace != NULL) || (pasSeen->Get(y * iBox + x + 1)->psFace != NULL) || (pasSeen->Get((y - 1) * iBox + x)->psFace != NULL) || (pasSeen->Get((y + 1) * iBox + x)->psFace != NULL)))
			{
				pcSheet->SetPaint(iLeft + x, iTop + y, gsVehicleEdge);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on two of its plates, which there's an edge between.
//
//////////////////////////////////////////////////////////////////////////
bool CFacedVehicle::IsCrease(const SVehicleFace* psFace, const SVehicleFace* psBeside)
{
	return (psFace != NULL) && (psBeside != NULL) && (psFace->iSurface <= miLastPlate) && (psBeside->iSurface <= miLastPlate) && (psFace->iSurface != psBeside->iSurface);
}


//////////////////////////////////////////////////////////////////////////
//
// Along every edge between two plates, and every seam.
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::DrawLines(CSheet* pcSheet, CArrayTemplate<SVehicleSeen>* pasSeen, int32 iLeft, int32 iTop, int32 iBox)
{
	const SVehicleFace*	psFace;
	int32			x;
	int32			y;

	for (y = 0; y < iBox - 1; y++)
	{
		for (x = 0; x < iBox - 1; x++)
		{
			psFace = pasSeen->Get(y * iBox + x)->psFace;
			if (IsCrease(psFace, pasSeen->Get(y * iBox + x + 1)->psFace) || IsCrease(psFace, pasSeen->Get((y + 1) * iBox + x)->psFace) || ((psFace != NULL) && psFace->bSeam))
			{
				pcSheet->SetPaint(iLeft + x, iTop + y, gsVehicleLine);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its four ways along the roads for PixelLab to paint over, FACED_GUIDE_ACROSS in a row.
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::DrawGuide(CSheet* pcSheet)
{
	CArrayTemplate<SVehicleSeen>	asSeen;
	const SVehicleFace*				psFace;
	SPaint						sPaint;
	int32						iRoad;
	int32						iLeft;
	int32						iTop;
	int32						x;
	int32						y;

	for (iRoad = 0; iRoad < FACED_ROADS; iRoad++)
	{
		iLeft = iRoad % FACED_GUIDE_ACROSS * FACED_GUIDE_BOX;
		iTop = iRoad / FACED_GUIDE_ACROSS * FACED_GUIDE_BOX;
		Look(&asSeen, FACED_GUIDE_BOX, FACED_GUIDE_X, FACED_GUIDE_Y, (uint8)(iRoad * FACED_WAYS_A_ROAD));
		for (y = 0; y < FACED_GUIDE_BOX - 1; y++)
		{
			for (x = 0; x < FACED_GUIDE_BOX - 1; x++)
			{
				psFace = asSeen.Get(y * FACED_GUIDE_BOX + x)->psFace;
				if (psFace == NULL)
				{
					continue;
				}
				sPaint = psFace->sPaint;
				if (IsCrease(psFace, asSeen.Get(y * FACED_GUIDE_BOX + x + 1)->psFace) || IsCrease(psFace, asSeen.Get((y + 1) * FACED_GUIDE_BOX + x)->psFace))
				{
					sPaint = Times(sPaint, FACED_CREASE);
				}
				pcSheet->SetPaint(iLeft + x, iTop + y, sPaint);
			}
		}
		DrawEdge(pcSheet, &asSeen, iLeft, iTop, FACED_GUIDE_BOX);
		asSeen.Kill();
		DrawOver(pcSheet, iLeft + FACED_GUIDE_X, iTop + FACED_GUIDE_Y, (uint8)(iRoad * FACED_WAYS_A_ROAD));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it's painted there, or beside there if the same surface is, as an edge isn't quite where it is from another way.
//
//////////////////////////////////////////////////////////////////////////
bool CFacedVehicle::FindPainted(CArrayTemplate<SVehicleSeen>* pasRoad, const SVehicleSeen* psSeen, uint8 uiRoad, SPaint* psPaint)
{
	static const int32	aaiBeside[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}, {2, 0}, {-2, 0}, {0, 2}, {0, -2}};
	const SVehicleSeen*		psRoad;
	SFloat64Vec3		sSeen;
	int32				x;
	int32				y;
	size				ui;

	sSeen = ProjectOnRoad(psSeen->sPlace, (uint8)(uiRoad * FACED_WAYS_A_ROAD));
	for (ui = 0; ui < NUM_ROWS(aaiBeside); ui++)
	{
		x = (int32)floor(sSeen.x + FACED_GUIDE_X) + aaiBeside[ui][0];
		y = (int32)floor(sSeen.y + FACED_GUIDE_Y) + aaiBeside[ui][1];
		if ((x < 0) || (y < 0) || (x >= FACED_GUIDE_BOX) || (y >= FACED_GUIDE_BOX))
		{
			continue;
		}
		psRoad = pasRoad->Get(y * FACED_GUIDE_BOX + x);
		x += uiRoad % FACED_GUIDE_ACROSS * FACED_GUIDE_BOX;
		y += uiRoad / FACED_GUIDE_ACROSS * FACED_GUIDE_BOX;
		if ((psRoad->psFace != NULL) && (psRoad->psFace->iSurface == psSeen->psFace->iSurface) && !mcPainted.IsClear(x, y))
		{
			*psPaint = mcPainted.GetPaint(x, y);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// From the way along a road that's nearest to this one, of those that it's seen from.  As it's modelled, if it hasn't been painted.
//
//////////////////////////////////////////////////////////////////////////
SPaint CFacedVehicle::GetPainted(CArrayTemplate<SVehicleSeen>* apasRoads, const SVehicleSeen* psSeen, uint8 uiHeading)
{
	SPaint	sPaint;
	int32	iAway;
	int32	iTurn;
	int32	iRoad;

	if (mcPainted.GetWidth() == 0)
	{
		return psSeen->psFace->sPaint;
	}
	for (iAway = 0; iAway <= VEHICLE_HEADINGS / 2; iAway++)
	{
		for (iTurn = -iAway; iTurn <= iAway; iTurn += Greater(2 * iAway, 1))
		{
			iRoad = (uiHeading + iTurn + VEHICLE_HEADINGS) % VEHICLE_HEADINGS;
			if ((iRoad % FACED_WAYS_A_ROAD == 0) && FindPainted(&apasRoads[iRoad / FACED_WAYS_A_ROAD], psSeen, (uint8)(iRoad / FACED_WAYS_A_ROAD), &sPaint))
			{
				return sPaint;
			}
		}
	}
	return psSeen->psFace->sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacedVehicle::Draw(CSheet* pcSheet, uint8 uiHeading)
{
	CArrayTemplate<SVehicleSeen>	aasRoads[FACED_ROADS];
	CArrayTemplate<SVehicleSeen>	asSeen;
	const SVehicleSeen*				psSeen;
	SPaint						sPaint;
	int32						iLeft;
	int32						iTop;
	int32						i;
	int32						x;
	int32						y;

	iLeft = uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	iTop = uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	for (i = 0; i < FACED_ROADS; i++)
	{
		Look(&aasRoads[i], FACED_GUIDE_BOX, FACED_GUIDE_X, FACED_GUIDE_Y, (uint8)(i * FACED_WAYS_A_ROAD));
	}
	Look(&asSeen, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y, uiHeading);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			psSeen = asSeen.Get(y * VEHICLE_WHOLE_BOX + x);
			if (psSeen->psFace == NULL)
			{
				continue;
			}
			sPaint = psSeen->psFace->sPaint;
			if (psSeen->psFace->iSurface < miAsModelled)
			{
				sPaint = Finish(GetPainted(aasRoads, psSeen, uiHeading), psSeen->psFace->iSurface);
			}
			pcSheet->SetPaint(iLeft + x, iTop + y, sPaint);
		}
	}
	if ((uiHeading % FACED_WAYS_A_ROAD != 0) || (mcPainted.GetWidth() == 0))
	{
		DrawLines(pcSheet, &asSeen, iLeft, iTop, VEHICLE_WHOLE_BOX);
	}
	DrawEdge(pcSheet, &asSeen, iLeft, iTop, VEHICLE_WHOLE_BOX);
	DrawOver(pcSheet, iLeft + VEHICLE_WHOLE_BOX_X, iTop + VEHICLE_WHOLE_BOX_Y, uiHeading);
	asSeen.Kill();
	for (i = 0; i < FACED_ROADS; i++)
	{
		aasRoads[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All twelve ways, into the kind's own picture, or only the guide into a file that's named.
//
//////////////////////////////////////////////////////////////////////////
bool CFacedVehicle::Save(uint8 uiKind, const char* szGuide)
{
	CSheet	cSheet;
	CChars	szFileName;
	uint8	uiHeading;
	bool	bResult;

	if (szGuide != NULL)
	{
		cSheet.Init(FACED_GUIDE_ACROSS * FACED_GUIDE_BOX, FACED_ROADS / FACED_GUIDE_ACROSS * FACED_GUIDE_BOX);
		DrawGuide(&cSheet);
		bResult = cSheet.SaveChanged(szGuide);
		cSheet.Kill();
		return bResult;
	}
	cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		Draw(&cSheet, uiHeading);
	}
	szFileName.Init(PICTURES_FOLDER "Vehicles/");
	szFileName.Append(gasVehicleKinds[uiKind].szName);
	szFileName.Append(".png");
	bResult = cSheet.SaveChanged(szFileName.Text());
	szFileName.Kill();
	cSheet.Kill();
	return bResult;
}

