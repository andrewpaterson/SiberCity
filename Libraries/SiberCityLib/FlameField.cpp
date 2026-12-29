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
#include "FlameField.h"


#define FIELD_W			FLAME_FIELD_WIDTH
#define FIELD_H			FLAME_FIELD_HEIGHT
#define FIELD_ACROSS	FLAME_FIELD_ACROSS
#define BURNING_HALF	7.6f		//Cells to each side of the middle.
#define BURNING_UP		1.3f		//How fast it comes out of what burns.
#define HEAT_MOST		1.1f
#define HEAT_UP			0.56f
#define HEAT_LOST		0.050f
#define HEAT_SWELLS		0.075f		//How much more air there is for being hot: it holds the flame open.
#define TURN_KEPT		0.58f		//So few cells smooth away the curls, so some of them is put back.
#define AIR_SLOWED		0.06f
#define GUST_MOST		0.80f
#define GUST_PART		0.40f		//Of the way to another, in a time of 1.
#define BURNING_PART	0.40f
#define EDDY_TIME		2.0f		//Between those that are thrown in,
#define EDDY_MOST		1.5f		//and how fast one turns at the most.
#define FLARE_TIME		7.0f
#define FLARE_MOST		0.75f
#define SPARK_TIME		3.5f
#define PRESSURE_TIMES	8
#define SMOKE_MADE		1150.0f		//In a time of 1, where most of it is.
#define SMOKE_COOL		0.03f		//Heat is smoke's from here,
#define SMOKE_MOST		0.16f		//most of all here,
#define SMOKE_HOT		0.42f		//and not past here.
#define SMOKE_LOST		0.036f		//Of it, in a time of 1.
#define SMOKE_SPREADS	0.14f		//How much of it goes to the cells beside, in a time of 1.
#define SMOKE_LIFTS		0.45f		//How fast it rises through the air.
#define SMOKE_FREE		24.0f		//Cells up, until which the flame shelters it from the wind.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Init(uint32 uiSeed, float32 fStep)
{
	int32	x;

	memset(this, 0, sizeof(CFlameField));
	muiChance = uiSeed * 2654435761u + 1;
	mfStep = fStep;
	for (x = 0; x < FIELD_W; x++)
	{
		mafBurning[x] = 0.8f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFlameField::GetHeat(int32 x, int32 y) { return maafHeat[y][x]; }
float32 CFlameField::GetSmoke(int32 x, int32 y) { return maafSmoke[y][x]; }
SFlameSpark* CFlameField::GetSpark(int32 iSpark) { return &masSparks[iSpark]; }


//////////////////////////////////////////////////////////////////////////
//
// From 0 to 1.
//
//////////////////////////////////////////////////////////////////////////
float32 CFlameField::GetChance(void)
{
	muiChance = muiChance * 1664525 + 1013904223;
	return (float32)((muiChance >> 8) & 0xffff) / 65536.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// What there's one of in so long, and how much of the way something goes in a
// step that goes so much of it in a time of 1.
//
//////////////////////////////////////////////////////////////////////////
bool CFlameField::IsOneIn(float32 fTime) { return GetChance() * fTime < mfStep; }
float32 CFlameField::GetPart(float32 fPart) { return 1.0f - powf(1.0f - fPart, mfStep); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Step(SFloat32Vec2 sWind)
{
	Burn();
	Push();
	Stir();
	Turn();
	Press();
	Smoke(sWind);
	Carry();
	CarrySparks();
}


//////////////////////////////////////////////////////////////////////////
//
// What burns: hotter in the middle, each column in its own time.  Now and
// then something in it catches, or falls in on itself, to one side.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Burn(void)
{
	float32	fPart;
	float32	fAside;
	float32	fMore;
	float32	fHeat;
	float32	fLast;
	float32	fHere;
	int32	x;

	mfGust += ((GetChance() - 0.5f) * 2.0f * GUST_MOST - mfGust) * GetPart(GUST_PART);
	fPart = GetPart(BURNING_PART);
	fAside = 0.0f;
	fMore = 0.0f;
	if (IsOneIn(FLARE_TIME))
	{
		fAside = FIELD_W * 0.5f + (GetChance() - 0.5f) * BURNING_HALF * 1.6f;
		fMore = (GetChance() - 0.4f) * 2.0f * FLARE_MOST;
	}
	for (x = 0; x < FIELD_W; x++)
	{
		fHeat = 1.0f - fabsf((float32)x + 0.5f - fAside) / 4.5f;
		mafBurning[x] += (0.1f + 1.4f * GetChance() - mafBurning[x]) * fPart + ((fHeat > 0.0f) ? fHeat * fMore : 0.0f);
		mafBurning[x] = (mafBurning[x] > 0.05f) ? mafBurning[x] : 0.05f;
	}
	fLast = mafBurning[0];
	for (x = 1; x < FIELD_W - 1; x++)
	{
		fHere = mafBurning[x];
		mafBurning[x] = fHere * 0.5f + (fLast + mafBurning[x + 1]) * 0.25f;		//Not in stripes.
		fLast = fHere;
	}
	for (x = 0; x < FIELD_W; x++)
	{
		fAside = fabsf((float32)x + 0.5f - FIELD_W * 0.5f) / BURNING_HALF;
		maafUp[0][x] = 0.0f;
		if (fAside < 1.0f)
		{
			maafUp[0][x] = BURNING_UP * (1.0f - fAside * fAside) * mafBurning[x];
			fHeat = (1.0f - fAside * fAside * 0.3f) * mafBurning[x];
			fHeat = (fHeat < HEAT_MOST) ? fHeat : HEAT_MOST;
			maafHeat[0][x] = (fHeat > maafHeat[0][x]) ? fHeat : maafHeat[0][x];
			maafHeat[1][x] = (fHeat > maafHeat[1][x]) ? fHeat : maafHeat[1][x];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up by its heat, and aside by what wind there is.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Push(void)
{
	float32	fWind;
	int32	x;
	int32	y;

	for (y = 1; y <= FIELD_H; y++)
	{
		fWind = ((y > 1) && (y < FIELD_H)) ? mfGust * sinf((float32)y * 0.28f + mfGust * 9.0f) * mfStep : 0.0f;
		for (x = 0; x < FIELD_W; x++)
		{
			maafUp[y][x] += HEAT_UP * 0.5f * (maafHeat[y - 1][x] + maafHeat[y][x]) * mfStep;
			maafAside[y][x] += fWind;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then an eddy comes into it: air that turns about a place in the
// flame, fastest a little way out from its middle.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Stir(void)
{
	float32	fX;
	float32	fY;
	float32	fWide;
	float32	fFast;
	float32	fAcross;
	float32	fUp;
	int32	iFar;
	int32	x;
	int32	y;

	if (!IsOneIn(EDDY_TIME))
	{
		return;
	}
	fX = FIELD_W * 0.5f + (GetChance() - 0.5f) * BURNING_HALF * 1.8f;
	fY = 2.0f + GetChance() * 20.0f;
	fWide = 2.0f + GetChance() * 3.0f;
	fFast = (GetChance() - 0.5f) * 2.0f * EDDY_MOST;
	iFar = (int32)(fWide * 2.2f) + 1;
	for (y = ((int32)fY - iFar > 1) ? (int32)fY - iFar : 1; y <= (int32)fY + iFar; y++)
	{
		for (x = (int32)fX - iFar; x <= (int32)fX + iFar; x++)
		{
			fAcross = ((float32)x - fX) / fWide;
			fUp = ((float32)y + 0.5f - fY) / fWide;
			maafAside[y][x] -= fFast * fUp * expf(1.0f - fAcross * fAcross - fUp * fUp);
			fAcross = ((float32)x + 0.5f - fX) / fWide;
			fUp = ((float32)y - fY) / fWide;
			maafUp[y][x] += fFast * fAcross * expf(1.0f - fAcross * fAcross - fUp * fUp);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever turns is pushed on round.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Turn(void)
{
	float32	aafTurn[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	fAcross;
	float32	fUp;
	float32	fMore;
	int32	x;
	int32	y;

	memset(aafTurn, 0, sizeof(aafTurn));
	for (y = 1; y < FIELD_H; y++)
	{
		for (x = 1; x < FIELD_W; x++)
		{
			aafTurn[y][x] = maafUp[y][x] - maafUp[y][x - 1] - maafAside[y][x] + maafAside[y - 1][x];
		}
	}
	for (y = 2; y < FIELD_H - 1; y++)
	{
		for (x = 2; x < FIELD_W - 1; x++)
		{
			fAcross = fabsf(aafTurn[y][x + 1]) - fabsf(aafTurn[y][x - 1]);
			fUp = fabsf(aafTurn[y + 1][x]) - fabsf(aafTurn[y - 1][x]);
			fMore = TURN_KEPT * mfStep * aafTurn[y][x] / (sqrtf(fAcross * fAcross + fUp * fUp) + 0.001f);
			maafAside[y][x] += fUp * fMore;
			maafUp[y][x] -= fAcross * fMore;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As much air comes into each cell as goes out of it, but for what swells.
// The last step's pressure is where it starts from, so a few times over is
// enough.  Every other cell is done at a time, as those between them don't
// change: a whole row is worked out, and only those are kept.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Press(void)
{
	float32	aafLost[FIELD_H][FIELD_ACROSS];
	float32	afRow[FIELD_ACROSS];
	float32*	pfHere;
	float32*	pfUnder;
	float32*	pfOver;
	float32	fPart;
	int32	iTime;
	int32	iOdd;
	int32	x;
	int32	y;

	for (y = 0; y < FIELD_H; y++)
	{
		for (x = 0; x < FIELD_W; x++)
		{
			aafLost[y][x] = maafAside[y][x + 1] - maafAside[y][x] + maafUp[y + 1][x] - maafUp[y][x] - HEAT_SWELLS * maafHeat[y][x];
		}
	}
	for (iTime = 0; iTime < PRESSURE_TIMES * 2; iTime++)
	{
		for (y = 0; y < FIELD_H; y++)
		{
			pfHere = maafPressure[y + 1] + 1;
			pfUnder = maafPressure[y] + 1;		//The border's under the lowest.
			pfOver = maafPressure[y + 2] + 1;
			fPart = (y > 0) ? 0.25f : 1.0f / 3.0f;
			iOdd = (y + iTime) & 1;
			for (x = 0; x < FIELD_W; x++)
			{
				afRow[x] = (pfHere[x - 1] + pfHere[x + 1] + pfOver[x] + pfUnder[x] - aafLost[y][x]) * fPart;
			}
			for (x = 0; x < FIELD_W; x++)
			{
				pfHere[x] = ((x & 1) == iOdd) ? afRow[x] : pfHere[x];
			}
		}
	}
	for (y = 0; y < FIELD_H; y++)
	{
		for (x = 0; x <= FIELD_W; x++)
		{
			maafAside[y][x] -= maafPressure[y + 1][x + 1] - maafPressure[y + 1][x];
		}
		for (x = 0; x < FIELD_W; x++)
		{
			maafUp[y + 1][x] -= maafPressure[y + 2][x + 1] - maafPressure[y + 1][x + 1];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Between the four cells round each of a row of places.
//
//////////////////////////////////////////////////////////////////////////
static void GetBetween(float32* pfDest, const float32* pfCells, const float32* pfX, const float32* pfY, int32 iNum)
{
	float32	fX;
	float32	fY;
	int32	iCell;
	int32	iX;
	int32	iY;
	int32	i;

	for (i = 0; i < iNum; i++)
	{
		fX = (pfX[i] > 0.0f) ? pfX[i] : 0.0f;
		fX = (fX < FIELD_W - 0.01f) ? fX : FIELD_W - 0.01f;
		fY = (pfY[i] > 0.0f) ? pfY[i] : 0.0f;
		fY = (fY < FIELD_H - 0.01f) ? fY : FIELD_H - 0.01f;
		iX = (int32)fX;
		iY = (int32)fY;
		fX -= (float32)iX;
		fY -= (float32)iY;
		iCell = iY * FIELD_ACROSS + iX;
		pfDest[i] = (pfCells[iCell] * (1.0f - fX) + pfCells[iCell + 1] * fX) * (1.0f - fY) + (pfCells[iCell + FIELD_ACROSS] * (1.0f - fX) + pfCells[iCell + FIELD_ACROSS + 1] * fX) * fY;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Smoke comes of what's just cool enough, and is carried by the air, and by
// the wind as well once it's out of the flame.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Smoke(SFloat32Vec2 sWind)
{
	float32	aafSmoke[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	afRow[FIELD_ACROSS];
	float32	afX[FIELD_ACROSS];
	float32	afY[FIELD_ACROSS];
	float32	fFree;
	float32	fHeat;
	float32	fMade;
	float32	fKept;
	float32	fSpread;
	int32	x;
	int32	y;

	memset(aafSmoke, 0, sizeof(aafSmoke));
	fKept = 1.0f - GetPart(SMOKE_LOST);
	fSpread = SMOKE_SPREADS * mfStep;
	for (y = 0; y < FIELD_H; y++)
	{
		fFree = ((float32)y < SMOKE_FREE) ? (float32)y / SMOKE_FREE : 1.0f;
		for (x = 0; x < FIELD_W; x++)
		{
			afX[x] = (float32)x - (0.5f * (maafAside[y][x] + maafAside[y][x + 1]) + sWind.x * fFree) * mfStep;
			afY[x] = (float32)y - (0.5f * (maafUp[y][x] + maafUp[y + 1][x]) + SMOKE_LIFTS + sWind.y * fFree) * mfStep;
		}
		GetBetween(afRow, maafSmoke[0], afX, afY, FIELD_W);
		for (x = 0; x < FIELD_W; x++)
		{
			fHeat = maafHeat[y][x];
			fMade = (fHeat < SMOKE_MOST) ? (fHeat - SMOKE_COOL) / (SMOKE_MOST - SMOKE_COOL) : (SMOKE_HOT - fHeat) / (SMOKE_HOT - SMOKE_MOST);
			aafSmoke[y][x] = (afRow[x] * (1.0f - 2.0f * fSpread) + (((x > 0) ? afRow[x - 1] : 0.0f) + ((x < FIELD_W - 1) ? afRow[x + 1] : 0.0f)) * fSpread) * fKept + ((fMade > 0.0f) ? fMade * SMOKE_MADE * mfStep : 0.0f);
		}
	}
	memcpy(maafSmoke, aafSmoke, sizeof(aafSmoke));
}


//////////////////////////////////////////////////////////////////////////
//
// The air takes its own speed and its heat along with it: what's in a cell
// now is what was where its air came from.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Carry(void)
{
	float32	aafAside[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	aafUp[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	aafHeat[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	afRow[FIELD_ACROSS];
	float32	afX[FIELD_ACROSS];
	float32	afY[FIELD_ACROSS];
	float32	fKept;
	float32	fHeat;
	int32	x;
	int32	y;

	memset(aafAside, 0, sizeof(aafAside));
	memset(aafUp, 0, sizeof(aafUp));
	memset(aafHeat, 0, sizeof(aafHeat));
	fKept = 1.0f - AIR_SLOWED * mfStep;
	for (y = 0; y < FIELD_H; y++)
	{
		for (x = 1; x <= FIELD_W; x++)
		{
			afX[x] = (float32)x - maafAside[y][x] * mfStep;
			afY[x] = (float32)y - 0.25f * (maafUp[y][x] + maafUp[y + 1][x] + maafUp[y][x - 1] + maafUp[y + 1][x - 1]) * mfStep;
		}
		afX[0] = -maafAside[y][0] * mfStep;
		afY[0] = (float32)y;
		GetBetween(afRow, maafAside[0], afX, afY, FIELD_W + 1);
		for (x = 0; x <= FIELD_W; x++)
		{
			aafAside[y][x] = afRow[x] * fKept;
		}
		for (x = 0; x < FIELD_W; x++)
		{
			afX[x] = (float32)x - 0.25f * (maafAside[y][x] + maafAside[y][x + 1] + maafAside[y + 1][x] + maafAside[y + 1][x + 1]) * mfStep;
			afY[x] = (float32)(y + 1) - maafUp[y + 1][x] * mfStep;
		}
		GetBetween(afRow, maafUp[0], afX, afY, FIELD_W);
		for (x = 0; x < FIELD_W; x++)
		{
			aafUp[y + 1][x] = afRow[x] * fKept;
			afX[x] = (float32)x - 0.5f * (maafAside[y][x] + maafAside[y][x + 1]) * mfStep;
			afY[x] = (float32)y - 0.5f * (maafUp[y][x] + maafUp[y + 1][x]) * mfStep;
		}
		GetBetween(afRow, maafHeat[0], afX, afY, FIELD_W);
		for (x = 0; x < FIELD_W; x++)
		{
			fHeat = afRow[x] - HEAT_LOST * mfStep * (1.7f - maafHeat[y][x]);
			aafHeat[y][x] = (fHeat > 0.0f) ? fHeat : 0.0f;
		}
	}
	memcpy(maafAside, aafAside, sizeof(aafAside));
	memcpy(maafUp, aafUp, sizeof(aafUp));
	memcpy(maafHeat, aafHeat, sizeof(aafHeat));
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then one comes off what burns, and goes where the air does.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::CarrySparks(void)
{
	SFlameSpark*	psSpark;
	float32			fAside;
	float32			fUp;
	int32			i;
	bool			bNew;

	bNew = IsOneIn(SPARK_TIME);
	for (i = 0; i < FLAME_SPARKS; i++)
	{
		psSpark = &masSparks[i];
		if (psSpark->fLeft > 0.0f)
		{
			fAside = maafAside[(int32)psSpark->y][(int32)psSpark->x];
			fUp = maafUp[(int32)psSpark->y][(int32)psSpark->x];
			psSpark->x += (fAside * 1.2f + (GetChance() - 0.5f) * 0.9f) * mfStep;
			psSpark->y += (fUp * 0.7f + 0.5f) * mfStep;
			psSpark->fLeft -= mfStep;
			if ((psSpark->x < 0.0f) || (psSpark->x >= FIELD_W) || (psSpark->y < 0.0f) || (psSpark->y >= FIELD_H))
			{
				psSpark->fLeft = 0.0f;
			}
		}
		else if (bNew)
		{
			psSpark->x = FIELD_W * 0.5f + (GetChance() - 0.5f) * BURNING_HALF;
			psSpark->y = 5.0f;
			psSpark->fLeft = 11.0f + GetChance() * 13.0f;
			bNew = false;
		}
	}
}

