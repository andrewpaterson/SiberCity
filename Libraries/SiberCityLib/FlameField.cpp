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
#include "CityNumbers.h"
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
#define WIND_MOST		1.7f		//However strong it is, a flame feels less than this: any more makes a rag of it.
#define WIND_PART		0.30f		//Of the way to what it is now, in a time of 1.
#define WIND_LOW		1.0f		//Cells up, until which there's none,
#define WIND_FREE		14.0f		//and from which there's all of it.
#define WIND_UP			0.4f		//How much of what would take it up or down the screen it feels, or wind towards the camera would press it flat.
#define WIND_EDGE		5			//Columns that it comes in by.
#define FOOT_MOST		16.0f		//How far what burns is moved, in cells,
#define FOOT_WIND		9.0f		//and for a wind of 1.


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
	miFoot = FIELD_W / 2;
	for (x = 0; x < FLAME_BURNING; x++)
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
int32 CFlameField::GetFoot(void) { return miFoot; }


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
void CFlameField::Step(SFloat32Vec2 sWind, float32 fStrength)
{
	mfStrength = fStrength;
	Blow(sWind);
	Burn();
	Push();
	Stir();
	Turn();
	Press();
	Smoke();
	Carry();
	CarrySparks();
}


//////////////////////////////////////////////////////////////////////////
//
// The wind changes to what it is now, and comes in at its side.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Blow(SFloat32Vec2 sWind)
{
	float32	fStrong;
	float32	fFelt;
	float32	fPart;
	float32	fFoot;
	int32	iFrom;
	int32	x;
	int32	y;

	fStrong = sqrtf(sWind.x * sWind.x + sWind.y * sWind.y);
	fFelt = (fStrong > 0.001f) ? WIND_MOST * tanhf(fStrong / WIND_MOST) / fStrong : 1.0f;
	fPart = mbBegun ? GetPart(WIND_PART) : 1.0f;
	mfWind += (sWind.x * fFelt - mfWind) * fPart;
	mfWindUp += (sWind.y * fFelt * WIND_UP - mfWindUp) * fPart;

	fFoot = mfWind * FOOT_WIND;
	fFoot = FIELD_W * 0.5f - ((fFoot > FOOT_MOST) ? FOOT_MOST : ((fFoot < -FOOT_MOST) ? -FOOT_MOST : fFoot));
	if (!mbBegun)
	{
		miFoot = (int32)(fFoot + 0.5f);
	}
	else if (fabsf(fFoot - (float32)miFoot) > 1.0f)
	{
		MoveFoot((fFoot > (float32)miFoot) ? 1 : -1);
	}

	fPart = 0.5f * fminf(1.0f, fabsf(mfWind));		//In still air one side is as the other.
	iFrom = (mfWind >= 0.0f) ? 0 : FIELD_W + 1 - WIND_EDGE;
	for (y = 0; y < FIELD_H; y++)
	{
		for (x = iFrom; x < iFrom + WIND_EDGE; x++)
		{
			maafAside[y][x] += (mfWind * GetFree(y) - maafAside[y][x]) * fPart;
		}
		for (x = 0; !mbBegun && (x <= FIELD_W); x++)
		{
			maafAside[y][x] = mfWind * GetFree(y);
		}
	}
	mbBegun = true;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the wind there is that high.  What it burns in shelters the lowest rows, so it stays lit and where it is.
//
//////////////////////////////////////////////////////////////////////////
float32 CFlameField::GetFree(int32 y)
{
	float32	fPart;

	fPart = ((float32)y + 0.5f - WIND_LOW) / (WIND_FREE - WIND_LOW);
	fPart = (fPart > 0.0f) ? ((fPart < 1.0f) ? fPart : 1.0f) : 0.0f;
	return fPart * fPart * (3.0f - 2.0f * fPart);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything in the field goes by a cell to that side, so that it's where it was on the screen when the field goes to the other.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::MoveFoot(int32 iBy)
{
	float32		(*apafFields[4])[FIELD_ACROSS] = {maafUp, maafHeat, maafSmoke, maafPressure};
	float32*	pfRow;
	int32		i;
	int32		y;

	miFoot += iBy;
	for (y = 0; y < FLAME_FIELD_ROWS; y++)
	{
		pfRow = maafAside[y];
		memmove(pfRow + Greater(iBy, 0), pfRow - Lesser(iBy, 0), FIELD_W * sizeof(float32));		//The new one goes as fast as the one beside it.
		for (i = 0; i < 4; i++)
		{
			pfRow = apafFields[i][y] + ((apafFields[i] == maafPressure) ? 1 : 0);
			memmove(pfRow + Greater(iBy, 0), pfRow - Lesser(iBy, 0), (FIELD_W - 1) * sizeof(float32));
			pfRow[(iBy > 0) ? 0 : FIELD_W - 1] = 0.0f;
		}
	}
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
	int32	iColumn;
	int32	x;

	mfGust += ((GetChance() - 0.5f) * 2.0f * GUST_MOST / (1.0f + fabsf(mfWind)) - mfGust) * GetPart(GUST_PART);		//The wind has gusts of its own.
	fPart = GetPart(BURNING_PART);
	fAside = 0.0f;
	fMore = 0.0f;
	if (IsOneIn(FLARE_TIME))
	{
		fAside = FLAME_BURNING * 0.5f + (GetChance() - 0.5f) * BURNING_HALF * 1.6f;
		fMore = (GetChance() - 0.4f) * 2.0f * FLARE_MOST;
	}
	for (x = 0; x < FLAME_BURNING; x++)
	{
		fHeat = 1.0f - fabsf((float32)x + 0.5f - fAside) / 4.5f;
		mafBurning[x] += ((0.1f + 1.4f * GetChance()) * mfStrength - mafBurning[x]) * fPart + ((fHeat > 0.0f) ? fHeat * fMore : 0.0f);
		mafBurning[x] = (mafBurning[x] > 0.05f) ? mafBurning[x] : 0.05f;
	}
	fLast = mafBurning[0];
	for (x = 1; x < FLAME_BURNING - 1; x++)
	{
		fHere = mafBurning[x];
		mafBurning[x] = fHere * 0.5f + (fLast + mafBurning[x + 1]) * 0.25f;		//Not in stripes.
		fLast = fHere;
	}
	for (x = 0; x < FIELD_W; x++)
	{
		fAside = fabsf((float32)x + 0.5f - (float32)miFoot) / BURNING_HALF;
		maafUp[0][x] = 0.0f;
		if (fAside < 1.0f)
		{
			iColumn = x - miFoot + FLAME_BURNING / 2;
			maafUp[0][x] = BURNING_UP * (1.0f - fAside * fAside) * mafBurning[iColumn];
			fHeat = (1.0f - fAside * fAside * 0.3f) * mafBurning[iColumn];
			fHeat = (fHeat < HEAT_MOST) ? fHeat : HEAT_MOST;
			maafHeat[0][x] = (fHeat > maafHeat[0][x]) ? fHeat : maafHeat[0][x];
			maafHeat[1][x] = (fHeat > maafHeat[1][x]) ? fHeat : maafHeat[1][x];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up by its heat, and aside by small gusts of its own.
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
	fX = (float32)miFoot + (GetChance() - 0.5f) * BURNING_HALF * 1.8f;
	fY = 2.0f + GetChance() * 20.0f;
	fWide = 2.0f + GetChance() * 3.0f;
	fFast = (GetChance() - 0.5f) * 2.0f * EDDY_MOST;
	iFar = (int32)(fWide * 2.2f) + 1;
	for (y = ((int32)fY - iFar > 1) ? (int32)fY - iFar : 1; y <= (int32)fY + iFar; y++)
	{
		for (x = Greater(0, (int32)fX - iFar); x <= Lesser((int32)fX + iFar, FIELD_W - 1); x++)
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
// Smoke comes of what's just cool enough, and is carried by the air.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::Smoke(void)
{
	float32	aafSmoke[FLAME_FIELD_ROWS][FIELD_ACROSS];
	float32	afRow[FIELD_ACROSS];
	float32	afX[FIELD_ACROSS];
	float32	afY[FIELD_ACROSS];
	float32	fUp;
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
		fUp = SMOKE_LIFTS + mfWindUp * GetFree(y);
		for (x = 0; x < FIELD_W; x++)
		{
			afX[x] = (float32)x - 0.5f * (maafAside[y][x] + maafAside[y][x + 1]) * mfStep;
			afY[x] = (float32)y - (0.5f * (maafUp[y][x] + maafUp[y + 1][x]) + fUp) * mfStep;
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
// now is what was where its air came from.  Wind away from the camera takes
// it up the screen, and wind towards it down.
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
	float32	fUp;
	float32	fWind;
	int32	x;
	int32	y;

	memset(aafAside, 0, sizeof(aafAside));
	memset(aafUp, 0, sizeof(aafUp));
	memset(aafHeat, 0, sizeof(aafHeat));
	fKept = 1.0f - AIR_SLOWED * mfStep;
	for (y = 0; y < FIELD_H; y++)
	{
		fUp = mfWindUp * GetFree(y);
		fWind = mfWind * GetFree(y) * (1.0f - fKept);
		for (x = 1; x <= FIELD_W; x++)
		{
			afX[x] = (float32)x - maafAside[y][x] * mfStep;
			afY[x] = (float32)y - (0.25f * (maafUp[y][x] + maafUp[y + 1][x] + maafUp[y][x - 1] + maafUp[y + 1][x - 1]) + fUp) * mfStep;
		}
		afX[0] = -maafAside[y][0] * mfStep;
		afY[0] = (float32)y;
		GetBetween(afRow, maafAside[0], afX, afY, FIELD_W + 1);
		for (x = 0; x <= FIELD_W; x++)
		{
			aafAside[y][x] = afRow[x] * fKept + fWind;
		}
		for (x = 0; x < FIELD_W; x++)
		{
			afX[x] = (float32)x - 0.25f * (maafAside[y][x] + maafAside[y][x + 1] + maafAside[y + 1][x] + maafAside[y + 1][x + 1]) * mfStep;
			afY[x] = (float32)(y + 1) - (maafUp[y + 1][x] + fUp) * mfStep;
		}
		GetBetween(afRow, maafUp[0], afX, afY, FIELD_W);
		for (x = 0; x < FIELD_W; x++)
		{
			aafUp[y + 1][x] = afRow[x] * fKept;
			afX[x] = (float32)x - 0.5f * (maafAside[y][x] + maafAside[y][x + 1]) * mfStep;
			afY[x] = (float32)y - (0.5f * (maafUp[y][x] + maafUp[y + 1][x]) + fUp) * mfStep;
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
// Now and then one comes off what burns, and goes where the air does, and downwind once it's out of the field.
//
//////////////////////////////////////////////////////////////////////////
void CFlameField::CarrySparks(void)
{
	SFlameSpark*	psSpark;
	float32			fAside;
	float32			fUp;
	int32			i;
	int32			x;
	int32			y;
	bool			bNew;

	bNew = IsOneIn(SPARK_TIME);
	for (i = 0; i < FLAME_SPARKS; i++)
	{
		psSpark = &masSparks[i];
		if (psSpark->fLeft > 0.0f)
		{
			x = (int32)floorf(psSpark->x) + miFoot;
			y = (int32)psSpark->y;
			fAside = mfWind;
			fUp = mfWindUp;
			if ((x >= 0) && (x < FIELD_W) && (y < FIELD_H))
			{
				fAside = maafAside[y][x];
				fUp = maafUp[y][x] + mfWindUp * GetFree(y);
			}
			psSpark->x += (fAside * 1.2f + (GetChance() - 0.5f) * 0.9f) * mfStep;
			psSpark->y += (fUp * 0.7f + 0.5f) * mfStep;
			psSpark->fLeft -= mfStep;
			if ((fabsf(psSpark->x) >= FLAME_SPARK_ASIDE) || (psSpark->y < 0.0f) || (psSpark->y >= FLAME_SPARK_UP))
			{
				psSpark->fLeft = 0.0f;
			}
		}
		else if (bNew)
		{
			psSpark->x = (GetChance() - 0.5f) * BURNING_HALF;
			psSpark->y = 5.0f;
			psSpark->fLeft = 11.0f + GetChance() * 13.0f;
			bNew = false;
		}
	}
}

