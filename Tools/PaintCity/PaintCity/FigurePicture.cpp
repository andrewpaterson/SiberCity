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
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "FigurePicture.h"
#include "PythonMath.h"


#define FIGURE_FINER		3
#define FIGURE_NEIGHBOURS	4
#define FIGURE_SHADES		5
#define SHADE_DEEP			.42		//The most light there is beside something nearer, and how much nearer that has to be.
#define SHADE_NEARER		.42
#define SMALL_AND_BRIGHT	1.6


static const float64	gafShades[FIGURE_SHADES] = {.34, .52, .74, .98, 1.22};
static const int32		gaaiNeighbours[FIGURE_NEIGHBOURS][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};		//Left, right, below and above.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::Init(const SFigureView* psView, int32 iFiner)
{
	msView = *psView;
	miFiner = iFiner;
	miWide = psView->iWide * iFiner;
	miHigh = psView->iHigh * iFiner;
	masSamples.Init();
	masSamples.Resize((size)miWide * miHigh);
	mabRows.Init();
	mabRows.Resize(miHigh);
	memset(mabRows.GetData(), 0, miHigh * sizeof(bool));
	maiTouched.Init();
	mabTouched.Init();
	mabTouched.Resize((size)psView->iWide * psView->iHigh);
	memset(mabTouched.GetData(), 0, mabTouched.NumElements() * sizeof(bool));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::Kill(void)
{
	mabTouched.Kill();
	maiTouched.Kill();
	mabRows.Kill();
	masSamples.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::Touch(int32 x, int32 y)
{
	int32	iPlace;

	iPlace = y / miFiner * msView.iWide + x / miFiner;
	if (!*mabTouched.Get(iPlace))
	{
		*mabTouched.Get(iPlace) = true;
		maiTouched.Add(&iPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::GetTouched(CArrayTemplate<int32>* paiDest)
{
	size	ui;

	for (ui = 0; ui < maiTouched.NumElements(); ui++)
	{
		paiDest->Add(maiTouched.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFigureSample* CFigureSamples::StartRow(int32 y)
{
	SFigureSample*	asRow;

	asRow = masSamples.Get((size)y * miWide);
	if (!*mabRows.Get(y))
	{
		memset(asRow, 0, miWide * sizeof(SFigureSample));
		*mabRows.Get(y) = true;
	}
	return asRow;
}


//////////////////////////////////////////////////////////////////////////
//
// By the figure as it stands, if it's laid down.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 StandUp(const SWearer* psWearer, const SFloat64Vec3& v)
{
	return psWearer->bLaid ? Vec(v.z, v.y, -v.x) : v;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsKept(const SGarment* psGarment, const SWearer* psWearer, uint16 uiBone, const SFloat64Vec3& p)
{
	return (psGarment == NULL) || (psGarment->fKeep == NULL) || ((uiBone & WORN_BONE) != 0) || psGarment->fKeep(psWearer, uiBone, StandUp(psWearer, p));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::DrawBall(SBall* psBall, const SGarment* psGarment, const SWearer* psWearer)
{
	SFigureSample*	asRow;
	SFigureSample*	psSample;
	SFloat64Vec3	sSeen;
	SFloat64Vec3	n;
	SFloat64Vec3	p;
	float64			fSide;
	float64			fRadius;
	float64			fReach;
	float64			fNear;
	float64			dx;
	float64			dy;
	float64			dz;
	float64			d;
	int32			xTo;
	int32			yTo;
	int32			x;
	int32			y;

	fSide = msView.bBack ? -1 : 1;
	sSeen = GetOnScreen(TurnRound(Sum(psBall->sAt, msView.sAt), msView.fTurn), msView.bBack);
	sSeen.x = (sSeen.x + msView.xFeet) * miFiner;
	sSeen.y = (sSeen.y + msView.yFeet) * miFiner;
	fRadius = psBall->fRadius * FIGURE_SCALE * miFiner;
	yTo = Lesser(miHigh, (int32)(sSeen.y + fRadius) + 2);
	for (y = Greater(0, (int32)(sSeen.y - fRadius)); y < yTo; y++)
	{
		dy = (y + .5 - sSeen.y) / fRadius;
		if (dy * dy >= 1)
		{
			continue;
		}
		fReach = sqrt(1 - dy * dy) * fRadius;
		asRow = StartRow(y);
		xTo = Lesser(miWide, (int32)(sSeen.x + fReach + .5));
		for (x = Greater(0, (int32)(sSeen.x - fReach + .5)); x < xTo; x++)
		{
			dx = (x + .5 - sSeen.x) / fRadius;
			d = 1 - dx * dx - dy * dy;
			if (d <= 0)
			{
				continue;
			}
			dz = sqrt(d);
			fNear = sSeen.z + dz * psBall->fRadius;
			psSample = &asRow[x];
			if (psSample->bSeen && (fNear <= psSample->fNear))
			{
				continue;
			}
			//Which way it faces, from the screen's right, down and out to the figure's own.
			n = Vec(fSide * (dx * .7071 + dy * .3536 + dz * FIGURE_VIEW.x), fSide * (-dx * .7071 + dy * .3536 + dz * FIGURE_VIEW.y), -dy * .866 + dz * FIGURE_VIEW.z);
			n = TurnRound(n, -msView.fTurn);
			p = Vec(psBall->sAt.x + n.x * psBall->fRadius, psBall->sAt.y + n.y * psBall->fRadius, psBall->sAt.z + n.z * psBall->fRadius);
			if (IsKept(psGarment, psWearer, psBall->uiBone, p))
			{
				if (!psSample->bSeen)
				{
					Touch(x, y);
				}
				psSample->bSeen = true;
				psSample->fNear = fNear;
				psSample->sPoint = {n, p, psBall->fAlong, psBall->uiBone, psBall->uiTag};
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::Mark(const SGarment* psGarment, const SWearer* psWearer)
{
	SFigureSample*	psSample;
	SFigurePoint	sPoint;
	uint8			uiTag;
	size			ui;

	for (ui = 0; ui < masSamples.NumElements(); ui++)
	{
		if (!*mabRows.Get(ui / miWide))
		{
			ui += miWide - 1;
			continue;
		}
		psSample = masSamples.Get(ui);
		if (psSample->bSeen && ((psSample->sPoint.uiBone & WORN_BONE) == 0))
		{
			sPoint = psSample->sPoint;
			sPoint.n = StandUp(psWearer, sPoint.n);
			sPoint.p = StandUp(psWearer, sPoint.p);
			uiTag = psGarment->fMark(psWearer, &sPoint);
			if (uiTag != BT_None)
			{
				psSample->sPoint.uiTag = uiTag;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigureSamples::Draw(CFigure* pcFigure, const SGarment* psGarment, const SWearer* psWearer)
{
	size	ui;

	for (ui = 0; ui < pcFigure->NumBalls(); ui++)
	{
		DrawBall(pcFigure->GetBall(ui), psGarment, psWearer);
	}
	if ((psGarment != NULL) && (psGarment->fMark != NULL))
	{
		Mark(psGarment, psWearer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFigureSample* CFigureSamples::Get(int32 xPixel, int32 yPixel, int32 x, int32 y)
{
	SFigureSample*	psSample;

	if (!*mabRows.Get(yPixel * miFiner + y))
	{
		return NULL;
	}
	psSample = masSamples.Get((size)(yPixel * miFiner + y) * miWide + xPixel * miFiner + x);
	return psSample->bSeen ? psSample : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CFigureSamples::GetBrightness(SFigureSample* psSample)
{
	SFloat64Vec3	n;
	float64			fSide;

	fSide = msView.bBack ? -1 : 1;
	n = TurnRound(psSample->sPoint.n, msView.fTurn);
	return PyGreater(0, fSide * n.x * FIGURE_LIGHT.x + fSide * n.y * FIGURE_LIGHT.y + n.z * FIGURE_LIGHT.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigurePicture::Init(int32 iWide, int32 iHigh)
{
	miWide = iWide;
	miHigh = iHigh;
	masPixels.Init();
	masPixels.Resize((size)iWide * iHigh);
	memset(masPixels.GetData(), 0, masPixels.NumElements() * sizeof(SFigurePixel));
	maiSeen.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigurePicture::Kill(void)
{
	maiSeen.Kill();
	masPixels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFigurePixel* CFigurePicture::Get(int32 x, int32 y)
{
	SFigurePixel*	psPixel;

	if ((x < 0) || (y < 0) || (x >= miWide) || (y >= miHigh))
	{
		return NULL;
	}
	psPixel = masPixels.Get((size)y * miWide + x);
	return psPixel->bSeen ? psPixel : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFigurePixel* CFigurePicture::Add(int32 x, int32 y)
{
	SFigurePixel*	psPixel;
	int32			iPlace;

	iPlace = y * miWide + x;
	psPixel = masPixels.Get(iPlace);
	psPixel->bSeen = true;
	maiSeen.Add(&iPlace);
	return psPixel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFigurePicture::NumSeen(void)
{
	return maiSeen.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFigurePixel* CFigurePicture::GetSeen(size ui, int32* px, int32* py)
{
	int32	iPlace;

	iPlace = *maiSeen.Get(ui);
	*px = iPlace % miWide;
	*py = iPlace / miWide;
	return masPixels.Get(iPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigurePicture::PutOver(CFigurePicture* pcPicture, uint8 uiSlot)
{
	SFigurePixel*	psPixel;
	SFigurePixel*	psOver;
	int32			x;
	int32			y;
	size			ui;

	for (ui = 0; ui < pcPicture->NumSeen(); ui++)
	{
		psOver = pcPicture->GetSeen(ui, &x, &y);
		psPixel = Get(x, y);
		if (psPixel == NULL)
		{
			psPixel = Add(x, y);
		}
		else if (psOver->fNear <= psPixel->fNear)
		{
			continue;
		}
		*psPixel = *psOver;
		psPixel->uiSlot = uiSlot;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigurePicture::Shade(void)
{
	SFigurePixel*	psPixel;
	SFigurePixel*	psNear;
	bool			abEdges[FIGURE_NEIGHBOURS];
	bool			bDeep;
	int32			x;
	int32			y;
	int32			i;
	size			ui;

	for (ui = 0; ui < NumSeen(); ui++)
	{
		psPixel = GetSeen(ui, &x, &y);
		bDeep = false;
		for (i = 0; i < FIGURE_NEIGHBOURS; i++)
		{
			psNear = Get(x + gaaiNeighbours[i][0], y + gaaiNeighbours[i][1]);
			abEdges[i] = psNear == NULL;
			bDeep = bDeep || ((psNear != NULL) && (psNear->fNear > psPixel->fNear + SHADE_NEARER));
		}
		psPixel->fShade = gafShades[Lesser(FIGURE_SHADES - 1, (int32)(psPixel->fBright * 4.9 + .15))];
		if (psPixel->uiTag == BT_Light)
		{
			psPixel->fShade = 1;
		}
		else if (bDeep)
		{
			psPixel->fShade = PyLesser(psPixel->fShade, SHADE_DEEP);
		}
		else if (abEdges[1] || abEdges[2])
		{
			psPixel->fShade *= .62;
		}
		else if (abEdges[0])
		{
			psPixel->fShade *= .78;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of those that there's most of. What's small and bright isn't lost among what it's on.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FindMostTag(const int32* aiCounts, const uint8* auiTags, int32 iTags)
{
	float64	fCount;
	float64	fMost;
	uint8	uiMost;
	uint8	uiTag;
	int32	i;

	fMost = 0;
	uiMost = BT_None;
	for (i = 0; i < iTags; i++)
	{
		uiTag = auiTags[i];
		fCount = aiCounts[uiTag] * (((uiTag == BT_Light) || (uiTag == BT_Metal) || (uiTag == BT_Trim)) ? SMALL_AND_BRIGHT : 1);
		if (fCount > fMost)
		{
			fMost = fCount;
			uiMost = uiTag;
		}
	}
	return uiMost;
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel from the points in it, if most of them are of the figure.
//
//////////////////////////////////////////////////////////////////////////
static void DrawPixel(CFigurePicture* pcDest, CFigureSamples* pcSamples, int32 xPixel, int32 yPixel)
{
	SFigureSample*	psSample;
	SFigureSample*	psMiddle;
	SFigurePixel*	psPixel;
	int32			aiCounts[BT_Max];
	uint8			auiTags[FIGURE_FINER * FIGURE_FINER];
	float64			fBright;
	float64			fNear;
	int32			iTags;
	int32			iSeen;
	int32			x;
	int32			y;

	memset(aiCounts, 0, sizeof(aiCounts));
	psMiddle = NULL;
	fBright = 0;
	fNear = 0;
	iTags = 0;
	iSeen = 0;
	for (y = 0; y < FIGURE_FINER; y++)
	{
		for (x = 0; x < FIGURE_FINER; x++)
		{
			psSample = pcSamples->Get(xPixel, yPixel, x, y);
			if (psSample == NULL)
			{
				continue;
			}
			if ((psMiddle == NULL) || ((x == 1) && (y == 1)))
			{
				psMiddle = psSample;
			}
			if (aiCounts[psSample->sPoint.uiTag] == 0)
			{
				auiTags[iTags] = psSample->sPoint.uiTag;
				iTags++;
			}
			aiCounts[psSample->sPoint.uiTag]++;
			fBright += pcSamples->GetBrightness(psSample);
			fNear += psSample->fNear;
			iSeen++;
		}
	}
	if (iSeen * 2 > FIGURE_FINER * FIGURE_FINER)
	{
		psPixel = pcDest->Add(xPixel, yPixel);
		psPixel->uiTag = FindMostTag(aiCounts, auiTags, iTags);
		psPixel->uiBone = psMiddle->sPoint.uiBone;
		psPixel->fAlong = psMiddle->sPoint.fAlong;
		psPixel->sNormal = psMiddle->sPoint.n;
		psPixel->fBright = fBright / iSeen;
		psPixel->fNear = fNear / iSeen;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawFigure(CFigurePicture* pcDest, CFigure* pcFigure, const SFigureView* psView, const SGarment* psGarment, const SWearer* psWearer)
{
	CFigureSamples	cSamples;
	int32			x;
	int32			y;

	cSamples.Init(psView, FIGURE_FINER);
	cSamples.Draw(pcFigure, psGarment, psWearer);
	pcDest->Init(psView->iWide, psView->iHigh);
	for (y = 0; y < psView->iHigh; y++)
	{
		for (x = 0; x < psView->iWide; x++)
		{
			DrawPixel(pcDest, &cSamples, x, y);
		}
	}
	cSamples.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawGarment(CFigurePicture* pcDest, const SFigureView* psView, const SGarment* psGarment, const SWearer* psWearer)
{
	CFigure	cFigure;

	cFigure.Init();
	psGarment->fMake(&cFigure, psWearer);
	if (psWearer->bLaid)
	{
		cFigure.LayDown();
	}
	DrawFigure(pcDest, &cFigure, psView, psGarment, psWearer);
	cFigure.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetSouthEast(const SFigurePixel* psPixel, int32 y, int32 yFeet)
{
	return GetSouthEastOf(psPixel->fNear, y + .5 - yFeet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetSouthEastOf(float64 fNear, float64 fDown) { return (fNear + .08333 * fDown) / .82073; }

