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
#include <stdio.h>
#include <stdlib.h>
#include "Grounds.h"
#include "PythonMath.h"
#include "Sheet.h"


#define NOISE_PLACES		34		//The most along a field either way.
#define FLOWERS_OF_EACH		16


static const SPaint	gsEarth = {52, 48, 42, false};
static const SPaint	gsDeep = {11, 21, 28, false};
static const SPaint	gsDark = {8, 15, 21, false};
static const SPaint	gsRipple = {18, 35, 42, false};
static const SPaint	gsCrest = {32, 56, 62, false};
static const SPaint	gasOrange[] = {{58, 42, 32, false}, {122, 82, 48, false}, {196, 132, 72, false}};
static const SPaint	gasCyan[] = {{20, 52, 58, false}, {38, 92, 98, false}, {86, 164, 166, false}};
static const SPaint	gasFlowers[] = {{150, 150, 120, false}, {170, 130, 70, false}};
static const SPaint	gasOil[] = {{30, 34, 50, false}, {44, 38, 56, false}, {28, 54, 56, false}};


struct SGrassSlab
{
	const char*	szName;
	uint32		uiSeed;
	SPaint		sColour;
	float64		fBare;		//How much of it is earth.
	int32		iTufts;
	int32		iFlowers;	//Kinds of them.
};


static const SGrassSlab	gasGrass[] =
{
	{"grass",				1,	{36, 66, 50, false},	0,		620,	0},
	{"flowered grass",		2,	{37, 68, 50, false},	0,		620,	2},
	{"patchy grass",		3,	{46, 64, 46, false},	.42,	520,	0},
	{"worn patchy grass",	4,	{48, 62, 45, false},	.52,	460,	0},
	{"dry grass",			5,	{68, 66, 44, false},	.36,	520,	0},
	{"worn dry grass",		6,	{66, 62, 44, false},	.5,		420,	0},
};


struct SWaterSlab
{
	const char*		szName;
	uint32			uiSeed;
	int32			iRipples;
	const SPaint*	asLight;	//What's reflected in it, or NULL, and where its middle is.
	int32			iLightX;
	int32			iLightY;
	bool			bOil;
};


static const SWaterSlab	gasWater[] =
{
	{"water",			4,	170,	NULL,		0,		0,	false},
	{"lit water",		9,	150,	gasOrange,	84,		52,	false},
	{"lamplit water",	15,	160,	gasOrange,	146,	72,	false},
	{"neon water",		23,	150,	gasCyan,	118,	62,	false},
	{"oily water",		31,	120,	NULL,		0,		0,	true},
};


//Smooth noise over a slab, 0 to 1, from places so many game cells apart.
class CNoiseField
{
protected:
	float64	mafPlaces[NOISE_PLACES][NOISE_PLACES];
	float64	mfApart;

public:
	void	Init(uint32 uiSeed, float64 fApart);

	float64	Get(float64 x, float64 y) const;
};


//Whether what's at a pixel of a slab is grass, and how near its edge that is: 0 to 1.
struct SGrassPlace
{
	float64	fIn;
	bool	bGreen;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNoiseField::Init(uint32 uiSeed, float64 fApart)
{
	CPythonRandom	cRandom;
	int32			iPlaces;
	int32			x;
	int32			y;

	mfApart = fApart;
	cRandom.Init(uiSeed);
	iPlaces = (int32)(3 / fApart) + 3;
	for (y = 0; y < iPlaces; y++)
	{
		for (x = 0; x < iPlaces; x++)
		{
			mafPlaces[y][x] = cRandom.Random();
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CNoiseField::Get(float64 x, float64 y) const
{
	float64	u;
	float64	v;
	int32	iX;
	int32	iY;

	u = x / mfApart;
	v = y / mfApart;
	iX = (int32)u;
	iY = (int32)v;
	u -= iX;
	v -= iY;
	u = u * u * (3 - 2 * u);
	v = v * v * (3 - 2 * v);
	return (mafPlaces[iY][iX] * (1 - u) + mafPlaces[iY][iX + 1] * u) * (1 - v) + (mafPlaces[iY + 1][iX] * (1 - u) + mafPlaces[iY + 1][iX + 1] * u) * v;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint Lit(const SPaint& sPaint, float64 f)
{
	return Rgb(ClampByte((int32)(sPaint.r * f)), ClampByte((int32)(sPaint.g * f)), ClampByte((int32)(sPaint.b * f)));
}


//////////////////////////////////////////////////////////////////////////
//
// What's different from place to place fades out towards the slab's edges, and no tuft crosses one, so any can be laid beside
// any other, mirrored or not. Its corners have what's laid next to it: the same as its own nearest.
//
//////////////////////////////////////////////////////////////////////////
static void DrawTurf(CSheet* pcSheet, SGrassPlace* asPlaces, const SGrassSlab* psSlab, CPythonRandom* pcRandom)
{
	CNoiseField*	acFields;		//Big, small and fine.
	SGrassPlace*	psPlace;
	SPaint			sPaint;
	float64			fAcross;
	float64			fDown;
	float64			fLight;
	float64			fEarth;
	float64			u;
	float64			v;
	int32			x;
	int32			y;

	acFields = (CNoiseField*)malloc(3 * sizeof(CNoiseField));
	acFields[0].Init(psSlab->uiSeed, .9);
	acFields[1].Init(psSlab->uiSeed + 1, .3);
	acFields[2].Init(psSlab->uiSeed + 2, .1);
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			fAcross = (x + .5 - SLAB_WIDE / 2) / 40;
			fDown = (y + .5) / 20;
			u = PyLesser(2.999, PyGreater(0, (fAcross + fDown) / 2));
			v = PyLesser(2.999, PyGreater(0, (fDown - fAcross) / 2));
			psPlace = &asPlaces[y * SLAB_WIDE + x];
			psPlace->fIn = PyLesser(1, PyLesser(PyLesser(u, v), PyLesser(3 - u, 3 - v)) / .45);
			fLight = .9 + (.24 * (acFields[1].Get(u, v) - .5) + .3 * (acFields[0].Get(u, v) - .5)) * psPlace->fIn + .16 * (pcRandom->Random() - .5);
			fEarth = acFields[0].Get(v, u) * .7 + acFields[1].Get(v, u) * .3 + .12 * (acFields[2].Get(u, v) - .5);
			psPlace->bGreen = !((psPlace->fIn > .25) && (fEarth < psSlab->fBare * psPlace->fIn));
			sPaint = psSlab->sColour;
			if (!psPlace->bGreen)
			{
				sPaint = (fEarth < psSlab->fBare * psPlace->fIn - .05) ? gsEarth : Rgb((sPaint.r + gsEarth.r) / 2, (sPaint.g + gsEarth.g) / 2, (sPaint.b + gsEarth.b) / 2);
			}
			pcSheet->SetPaint(x, y, Lit(sPaint, fLight));
		}
	}
	free(acFields);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawTufts(CSheet* pcSheet, SGrassPlace* asPlaces, const SGrassSlab* psSlab, CPythonRandom* pcRandom)
{
	const float64	afLights[] = {1.25, 1.4, 1.6, .62, .7};
	const int32		aiHeights[] = {2, 3, 3, 4};
	SPaint			sPaint;
	int32			iHeight;
	int32			i;
	int32			j;
	int32			x;
	int32			y;

	for (i = 0; i < psSlab->iTufts; i++)
	{
		x = pcRandom->Range(4, SLAB_WIDE - 4);
		y = pcRandom->Range(6, SLAB_HIGH - 3);
		if ((fabs(x + .5 - SLAB_WIDE / 2) / 40 + abs(y - SLAB_HIGH / 2) / 20.0 > 2.8) || (!asPlaces[y * SLAB_WIDE + x].bGreen && (pcRandom->Random() < .7)))
		{
			continue;
		}
		sPaint = Lit(psSlab->sColour, afLights[pcRandom->Below(5)]);
		iHeight = aiHeights[pcRandom->Below(4)];
		for (j = 0; j < iHeight; j++)
		{
			pcSheet->SetPaint(x + ((j > 2) ? 1 : 0), y - j, sPaint);
		}
		if (pcRandom->Random() < .5)
		{
			pcSheet->SetPaint(x + 1, y, sPaint);
			pcSheet->SetPaint(x + 1, y - 1, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawFlowers(CSheet* pcSheet, const SPaint& sPaint, CPythonRandom* pcRandom)
{
	int32	i;
	int32	x;
	int32	y;

	for (i = 0; i < FLOWERS_OF_EACH; i++)
	{
		x = pcRandom->Range(20, SLAB_WIDE - 20);
		y = pcRandom->Range(12, SLAB_HIGH - 12);
		if (abs(x - SLAB_WIDE / 2) / 40.0 + abs(y - SLAB_HIGH / 2) / 20.0 < 2.6)
		{
			pcSheet->SetPaint(x, y, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveSlab(CSheet* pcSheet, const char* szName)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(PICTURES_FOLDER "Grounds/");
	szFile.Append(szName)->Append(" slab.png");
	bResult = pcSheet->SaveChanged(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawGrass(int iArguments, char** aszArguments)
{
	CPythonRandom	cRandom;
	SGrassPlace*	asPlaces;
	CSheet			cSheet;
	bool			bResult;
	size			ui;
	int32			i;

	asPlaces = (SGrassPlace*)malloc(SLAB_WIDE * SLAB_HIGH * sizeof(SGrassPlace));
	bResult = true;
	for (ui = 0; ui < sizeof(gasGrass) / sizeof(SGrassSlab); ui++)
	{
		cRandom.Init(gasGrass[ui].uiSeed);
		cSheet.Init(SLAB_WIDE, SLAB_HIGH);
		DrawTurf(&cSheet, asPlaces, &gasGrass[ui], &cRandom);
		DrawTufts(&cSheet, asPlaces, &gasGrass[ui], &cRandom);
		for (i = 0; i < gasGrass[ui].iFlowers; i++)
		{
			DrawFlowers(&cSheet, gasFlowers[i], &cRandom);
		}
		bResult = SaveSlab(&cSheet, gasGrass[ui].szName) && bResult;
		cSheet.Kill();
		cRandom.Kill();
	}
	free(asPlaces);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInSlab(int32 x, int32 y) { return fabs(x + .5 - SLAB_WIDE / 2) / 2 + fabs(y + .5 - SLAB_HIGH / 2) < SLAB_HIGH / 2 - 1; }


//////////////////////////////////////////////////////////////////////////
//
// A short level one that never crosses a slab's edge, so any slab can be laid beside any other, mirrored or not.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStroke(CSheet* pcSheet, int32 x, int32 y, int32 iLength, const SPaint& sPaint)
{
	int32	i;

	if (IsInSlab(x, y) && IsInSlab(x + iLength - 1, y))
	{
		for (i = 0; i < iLength; i++)
		{
			pcSheet->SetPaint(x + i, y, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Broad darker swells first, then the ripples on them.
//
//////////////////////////////////////////////////////////////////////////
static void DrawRipples(CSheet* pcSheet, int32 iRipples, CPythonRandom* pcRandom)
{
	const int32	aiSwellIn[] = {2, 0, 3};
	const int32	aiSwellShorter[] = {5, 0, 7};
	int32		iLength;
	int32		x;
	int32		y;
	int32		i;
	int32		j;

	for (i = 0; i < 26; i++)
	{
		x = pcRandom->Below(SLAB_WIDE);
		y = pcRandom->Below(SLAB_HIGH);
		iLength = pcRandom->Range(14, 34);
		for (j = 0; j < 3; j++)
		{
			DrawStroke(pcSheet, x + aiSwellIn[j], y + j, iLength - aiSwellShorter[j], gsDark);
		}
	}
	for (i = 0; i < iRipples; i++)
	{
		x = pcRandom->Below(SLAB_WIDE);
		y = pcRandom->Below(SLAB_HIGH);
		iLength = pcRandom->Range(3, 13);
		DrawStroke(pcSheet, x, y, iLength, gsRipple);
		if (pcRandom->Random() < .3)
		{
			DrawStroke(pcSheet, x + iLength / 3, y - 1, (iLength / 3 > 2) ? iLength / 3 : 2, gsCrest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Broken up, and longest down the picture.
//
//////////////////////////////////////////////////////////////////////////
static void DrawReflection(CSheet* pcSheet, const SWaterSlab* psSlab, CPythonRandom* pcRandom)
{
	float64	fFar;
	int32	iLength;
	int32	x;
	int32	y;

	for (y = psSlab->iLightY - 24; y < psSlab->iLightY + 24; y++)
	{
		if (pcRandom->Random() < .55)
		{
			fFar = abs(y - psSlab->iLightY) / 24.0;
			iLength = (int32)((1 - fFar * .7) * pcRandom->Range(4, 13));
			x = psSlab->iLightX - iLength / 2 + pcRandom->Range(-3, 4);
			DrawStroke(pcSheet, x, y, iLength, psSlab->asLight[0]);
			if (fFar < .75)
			{
				DrawStroke(pcSheet, x + iLength / 4, y, (iLength / 2 > 1) ? iLength / 2 : 1, psSlab->asLight[1]);
			}
			if ((fFar < .4) && (pcRandom->Random() < .5))
			{
				DrawStroke(pcSheet, x + iLength / 3, y, (iLength / 4 > 1) ? iLength / 4 : 1, psSlab->asLight[2]);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rings of three colours, one in another.
//
//////////////////////////////////////////////////////////////////////////
static void DrawOil(CSheet* pcSheet)
{
	CPythonRandom	cRandom;
	int32			iHalf;
	int32			iRing;
	int32			x;
	int32			y;

	cRandom.Init(7);
	for (iRing = 0; iRing < 3; iRing++)
	{
		for (y = 38 + iRing * 5; y < 84 - iRing * 5; y++)
		{
			iHalf = 0;
			if (abs(y - 61) < 24 - iRing * 5)
			{
				iHalf = (int32)(pow(1 - PySquare((y - 61) / (float64)(24 - iRing * 5)), .5) * (52 - iRing * 14));
			}
			for (x = 120 - iHalf; x < 120 + iHalf; x++)
			{
				if ((x / 5 + y * 3 + cRandom.Below(2)) % 4 < 2)
				{
					pcSheet->SetPaint(x, y, gasOil[iRing]);
				}
			}
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawWater(int iArguments, char** aszArguments)
{
	const SWaterSlab*	psSlab;
	CPythonRandom		cRandom;
	CSheet				cSheet;
	bool				bResult;
	size				ui;

	bResult = true;
	for (ui = 0; ui < sizeof(gasWater) / sizeof(SWaterSlab); ui++)
	{
		psSlab = &gasWater[ui];
		cRandom.Init(psSlab->uiSeed);
		cSheet.Init(SLAB_WIDE, SLAB_HIGH);
		cSheet.Fill(Set32BitColour((uint8)gsDeep.r, (uint8)gsDeep.g, (uint8)gsDeep.b));
		DrawRipples(&cSheet, psSlab->iRipples, &cRandom);
		if (psSlab->asLight != NULL)
		{
			DrawReflection(&cSheet, psSlab, &cRandom);
		}
		if (psSlab->bOil)
		{
			DrawOil(&cSheet);
		}
		bResult = SaveSlab(&cSheet, psSlab->szName) && bResult;
		cSheet.Kill();
		cRandom.Kill();
	}
	return bResult;
}

