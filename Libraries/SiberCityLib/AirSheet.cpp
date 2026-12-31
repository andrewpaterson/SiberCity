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
#include <string.h>
#include "AirSheet.h"
#include "CityNumbers.h"


#define AIR_HURRY	1.6f	//How far past what each round finds the pressure's taken: it settles in far fewer.
#define AIR_NARROW	2.0f	//How much what's narrow slows what goes through it, a second.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void InitSides(CArrayTemplate<float32>* pafSides, size uiSides)
{
	pafSides->Init();
	pafSides->Resize(uiSides);
	memset(pafSides->GetData(), 0, uiSides * sizeof(float32));
}


//////////////////////////////////////////////////////////////////////////
//
// All of it's open, and still.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Init(int32 iWidth, int32 iDepth, const SAirKind* psKind)
{
	size	uiSides;
	int32	x;
	int32	y;

	msKind = *psKind;
	miWidth = iWidth;
	miDepth = iDepth;
	uiSides = NumSides();
	InitSides(&mafX, uiSides);
	InitSides(&mafY, uiSides);
	InitSides(&mafAroundX, uiSides);
	InitSides(&mafAroundY, uiSides);
	InitSides(&mafOpenX, uiSides);
	InitSides(&mafOpenY, uiSides);
	InitSides(&mafNextX, uiSides);
	InitSides(&mafNextY, uiSides);
	InitSides(&mafPressure, uiSides);
	InitSides(&mafShare, uiSides);
	for (y = 0; y <= iDepth; y++)
	{
		for (x = 0; x <= iWidth; x++)
		{
			SetOpenX(x, y, (y < iDepth) ? 1.0f : 0.0f);
			SetOpenY(x, y, (x < iWidth) ? 1.0f : 0.0f);
		}
	}
	FindShares();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Kill(void)
{
	mafShare.Kill();
	mafPressure.Kill();
	mafNextY.Kill();
	mafNextX.Kill();
	mafOpenY.Kill();
	mafOpenX.Kill();
	mafAroundY.Kill();
	mafAroundX.Kill();
	mafY.Kill();
	mafX.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAirSheet::GetSide(int32 x, int32 y) const { return (size)y * (miWidth + 1) + x; }
size CAirSheet::NumSides(void) const { return (size)(miWidth + 1) * (miDepth + 1); }
int32 CAirSheet::GetWidth(void) const { return miWidth; }
int32 CAirSheet::GetDepth(void) const { return miDepth; }
float32 CAirSheet::GetOpenX(int32 x, int32 y) const { return mafOpenX.GetData()[GetSide(x, y)]; }
float32 CAirSheet::GetOpenY(int32 x, int32 y) const { return mafOpenY.GetData()[GetSide(x, y)]; }
const float32* CAirSheet::GetSidesX(void) const { return mafX.GetData(); }
const float32* CAirSheet::GetSidesY(void) const { return mafY.GetData(); }
void CAirSheet::SetAroundX(int32 x, int32 y, float32 fSpeed) { mafAroundX.GetData()[GetSide(x, y)] = fSpeed; }
void CAirSheet::SetAroundY(int32 x, int32 y, float32 fSpeed) { mafAroundY.GetData()[GetSide(x, y)] = fSpeed; }


//////////////////////////////////////////////////////////////////////////
//
// Nothing goes through what's shut, from now on.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::SetOpenX(int32 x, int32 y, float32 fOpen)
{
	size	uiSide;

	uiSide = GetSide(x, y);
	mafOpenX.GetData()[uiSide] = fOpen;
	if (fOpen == 0.0f)
	{
		mafX.GetData()[uiSide] = 0.0f;
		mafNextX.GetData()[uiSide] = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::SetOpenY(int32 x, int32 y, float32 fOpen)
{
	size	uiSide;

	uiSide = GetSide(x, y);
	mafOpenY.GetData()[uiSide] = fOpen;
	if (fOpen == 0.0f)
	{
		mafY.GetData()[uiSide] = 0.0f;
		mafNextY.GetData()[uiSide] = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ways out of each square are its four sides, as far as they're open, and up.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::FindShares(void)
{
	float32	fSides;
	float32	fUp;
	int32	x;
	int32	y;

	fUp = (msKind.fSquare * msKind.fSquare) / (msKind.fOver * msKind.fOver);
	for (y = 0; y < miDepth; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			fSides = GetOpenX(x, y) + GetOpenX(x + 1, y) + GetOpenY(x, y) + GetOpenY(x, y + 1);
			mafShare.GetData()[GetSide(x, y)] = (fSides > 0.0f) ? 1.0f / (fSides + fUp) : 0.0f;
			if (fSides <= 0.0f)
			{
				mafPressure.GetData()[GetSide(x, y)] = 0.0f;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Begin(void)
{
	size	ui;

	for (ui = 0; ui < NumSides(); ui++)
	{
		mafX.GetData()[ui] = (mafOpenX.GetData()[ui] > 0.0f) ? mafAroundX.GetData()[ui] : 0.0f;
		mafY.GetData()[ui] = (mafOpenY.GetData()[ui] > 0.0f) ? mafAroundY.GetData()[ui] : 0.0f;
		mafPressure.GetData()[ui] = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What comes in goes as what's around it does, and so must have been set for where the sheet is now.  What's open is set again
// after this.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Shift(int32 x, int32 y)
{
	int32	i;

	ShiftSides(&mafX, mafAroundX.GetData(), x, y);
	ShiftSides(&mafY, mafAroundY.GetData(), x, y);
	ShiftSides(&mafPressure, NULL, x, y);
	for (i = 0; i <= miDepth; i++)
	{
		mafPressure.GetData()[GetSide(miWidth, i)] = 0.0f;		//These are past the edges.
	}
	memset(&mafPressure.GetData()[GetSide(0, miDepth)], 0, (size)(miWidth + 1) * sizeof(float32));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::ShiftSides(CArrayTemplate<float32>* pafSides, const float32* pfAround, int32 x, int32 y)
{
	float32*	pfNext;
	size		uiSide;
	int32		iX;
	int32		iY;

	pfNext = mafNextX.GetData();
	for (iY = 0; iY <= miDepth; iY++)
	{
		for (iX = 0; iX <= miWidth; iX++)
		{
			uiSide = GetSide(iX, iY);
			if ((iX + x >= 0) && (iX + x <= miWidth) && (iY + y >= 0) && (iY + y <= miDepth))
			{
				pfNext[uiSide] = pafSides->GetData()[GetSide(iX + x, iY + y)];
			}
			else
			{
				pfNext[uiSide] = (pfAround != NULL) ? pfAround[uiSide] : 0.0f;
			}
		}
	}
	memcpy(pafSides->GetData(), pfNext, NumSides() * sizeof(float32));
	memset(pfNext, 0, NumSides() * sizeof(float32));
}


//////////////////////////////////////////////////////////////////////////
//
// How fast it goes at a place among sides, from the four nearest: there are iAcross in a row, of iRow that are kept, and iDown rows.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetBetween(const float32* pfSides, int32 iRow, int32 iAcross, int32 iDown, float32 x, float32 y)
{
	const float32*	pfSide;
	int32			iX;
	int32			iY;

	x = fminf(fmaxf(x, 0.0f), (float32)(iAcross - 1));
	y = fminf(fmaxf(y, 0.0f), (float32)(iDown - 1));
	iX = Lesser((int32)x, iAcross - 2);
	iY = Lesser((int32)y, iDown - 2);
	x -= (float32)iX;
	y -= (float32)iY;
	pfSide = &pfSides[(size)iY * iRow + iX];
	return (pfSide[0] * (1.0f - x) + pfSide[1] * x) * (1.0f - y) + (pfSide[iRow] * (1.0f - x) + pfSide[iRow + 1] * x) * y;
}


//////////////////////////////////////////////////////////////////////////
//
// Of any sides that are kept as a sheet's are.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 GetAirBetween(const float32* pfSidesX, const float32* pfSidesY, int32 iWidth, int32 iDepth, float32 x, float32 y)
{
	return SFloat32Vec2(GetBetween(pfSidesX, iWidth + 1, iWidth + 1, iDepth, x, y - 0.5f), GetBetween(pfSidesY, iWidth + 1, iWidth, iDepth + 1, x - 0.5f, y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CAirSheet::GetAir(float32 x, float32 y) const { return GetAirBetween(mafX.GetData(), mafY.GetData(), miWidth, miDepth, x, y); }


//////////////////////////////////////////////////////////////////////////
//
// The air moves on by itself: what goes through a side now is what was as far upwind of it as it has come since.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Carry(float32 fSeconds)
{
	CarrySides(mafNextX.GetData(), mafOpenX.GetData(), mafAroundX.GetData(), true, fSeconds);
	CarrySides(mafNextY.GetData(), mafOpenY.GetData(), mafAroundY.GetData(), false, fSeconds);
	memcpy(mafX.GetData(), mafNextX.GetData(), NumSides() * sizeof(float32));
	memcpy(mafY.GetData(), mafNextY.GetData(), NumSides() * sizeof(float32));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::CarrySides(float32* pfNext, const float32* pfOpen, const float32* pfAround, bool bAlongX, float32 fSeconds)
{
	SFloat32Vec2	sAir;
	float32			fSquares;	//As many as air at a metre a second goes.
	float32			fBack;
	float32			fCarried;
	size			uiSide;
	int32			iWidth;
	int32			iDepth;
	int32			x;
	int32			y;

	fSquares = fSeconds / msKind.fSquare;
	fBack = 1.0f - expf(-fSeconds / msKind.fBack);
	iWidth = miWidth + (bAlongX ? 1 : 0);
	iDepth = miDepth + (bAlongX ? 0 : 1);
	for (y = 0; y < iDepth; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			uiSide = GetSide(x, y);
			if (pfOpen[uiSide] == 0.0f)
			{
				continue;
			}
			if (bAlongX ? ((x == 0) || (x == miWidth)) : ((y == 0) || (y == miDepth)))
			{
				pfNext[uiSide] = pfAround[uiSide];
				continue;
			}
			if (bAlongX)
			{
				sAir.Init(mafX.GetData()[uiSide], GetBetween(mafY.GetData(), miWidth + 1, miWidth, miDepth + 1, (float32)x - 0.5f, (float32)y + 0.5f));
				fCarried = GetBetween(mafX.GetData(), miWidth + 1, iWidth, iDepth, (float32)x - sAir.x * fSquares, (float32)y - sAir.y * fSquares);
			}
			else
			{
				sAir.Init(GetBetween(mafX.GetData(), miWidth + 1, miWidth + 1, miDepth, (float32)x + 0.5f, (float32)y - 0.5f), mafY.GetData()[uiSide]);
				fCarried = GetBetween(mafY.GetData(), miWidth + 1, iWidth, iDepth, (float32)x - sAir.x * fSquares, (float32)y - sAir.y * fSquares);
			}
			fCarried += (pfAround[uiSide] - fCarried) * fBack;
			pfNext[uiSide] = (pfOpen[uiSide] == 1.0f) ? fCarried : fCarried / (1.0f + fSeconds * AIR_NARROW * (1.0f / pfOpen[uiSide] - 1.0f));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something goes through the air and takes along what's where it is: a box round sMiddle, half as long and as wide as sHalf in
// squares, whose front is towards sAhead.  Between Carry and Balance.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Push(SFloat32Vec2 sMiddle, SFloat32Vec2 sAhead, SFloat32Vec2 sHalf, SFloat32Vec2 sSpeed)
{
	float32	fReach;
	float32	fX;
	float32	fY;
	size	uiSide;
	int32	x;
	int32	y;

	fReach = sHalf.x + sHalf.y + 1.0f;
	for (y = Greater(0, (int32)(sMiddle.y - fReach)); y <= Lesser(miDepth, (int32)(sMiddle.y + fReach)); y++)
	{
		for (x = Greater(0, (int32)(sMiddle.x - fReach)); x <= Lesser(miWidth, (int32)(sMiddle.x + fReach)); x++)
		{
			uiSide = GetSide(x, y);
			fX = (float32)x - sMiddle.x;
			fY = (float32)y + 0.5f - sMiddle.y;
			if ((mafOpenX.GetData()[uiSide] > 0.0f) && (fabsf(fX * sAhead.x + fY * sAhead.y) <= sHalf.x) && (fabsf(fY * sAhead.x - fX * sAhead.y) <= sHalf.y))
			{
				mafX.GetData()[uiSide] = sSpeed.x;
			}
			fX += 0.5f;
			fY -= 0.5f;
			if ((mafOpenY.GetData()[uiSide] > 0.0f) && (fabsf(fX * sAhead.x + fY * sAhead.y) <= sHalf.x) && (fabsf(fY * sAhead.x - fX * sAhead.y) <= sHalf.y))
			{
				mafY.GetData()[uiSide] = sSpeed.y;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As much air goes out of each square as comes into it, but for what goes up and what a gust brings down: the pressure that sees to
// that is found, and pushes.
// Past the edges there's none, so that air leaves as it likes.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::Balance(void)
{
	float32*	pfOut;
	float32*	pfPressure;
	size		uiSide;
	size		uiRow;
	int32		x;
	int32		y;
	int32		i;

	pfOut = mafNextX.GetData();
	pfPressure = mafPressure.GetData();
	uiRow = (size)miWidth + 1;
	for (y = 0; y < miDepth; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			uiSide = GetSide(x, y);
			pfOut[uiSide] = mafOpenX.GetData()[uiSide + 1] * mafX.GetData()[uiSide + 1] - mafOpenX.GetData()[uiSide] * mafX.GetData()[uiSide] +
				mafOpenY.GetData()[uiSide + uiRow] * mafY.GetData()[uiSide + uiRow] - mafOpenY.GetData()[uiSide] * mafY.GetData()[uiSide];
			if (msKind.bGusts && (GetOpenX(x, y) * GetOpenX(x + 1, y) * GetOpenY(x, y) * GetOpenY(x, y + 1) == 1.0f))
			{
				pfOut[uiSide] -= mafAroundX.GetData()[uiSide + 1] - mafAroundX.GetData()[uiSide] + mafAroundY.GetData()[uiSide + uiRow] - mafAroundY.GetData()[uiSide];
			}
		}
	}
	for (i = 0; i < msKind.iRounds * 2; i++)
	{
		RoundPressure(pfOut, i & 1);
	}
	for (y = 0; y <= miDepth; y++)
	{
		for (x = 0; x <= miWidth; x++)
		{
			uiSide = GetSide(x, y);
			if (mafOpenX.GetData()[uiSide] > 0.0f)
			{
				mafX.GetData()[uiSide] += ((x > 0) ? pfPressure[uiSide - 1] : 0.0f) - ((x < miWidth) ? pfPressure[uiSide] : 0.0f);
			}
			if (mafOpenY.GetData()[uiSide] > 0.0f)
			{
				mafY.GetData()[uiSide] += ((y > 0) ? pfPressure[uiSide - uiRow] : 0.0f) - ((y < miDepth) ? pfPressure[uiSide] : 0.0f);
			}
		}
	}
	memset(pfOut, 0, NumSides() * sizeof(float32));		//What's shut has none in the next step.
}


//////////////////////////////////////////////////////////////////////////
//
// Every other square, as on a chess board: each only goes by those of the other colour.  What's kept past the last square of a row,
// and past the last row, is always 0.
//
//////////////////////////////////////////////////////////////////////////
void CAirSheet::RoundPressure(const float32* pfOut, int32 iColour)
{
	const float32*	pfOpenX;
	const float32*	pfOpenY;
	const float32*	pfShare;
	float32*		pfPressure;
	float32			fIn;
	size			uiRow;
	int32			x;
	int32			y;

	uiRow = (size)miWidth + 1;
	for (y = 0; y < miDepth; y++)
	{
		pfOpenX = mafOpenX.GetData() + y * uiRow;
		pfOpenY = mafOpenY.GetData() + y * uiRow;
		pfShare = mafShare.GetData() + y * uiRow;
		pfPressure = mafPressure.GetData() + y * uiRow;
		for (x = (y + iColour) & 1; x < miWidth; x += 2)
		{
			fIn = pfOpenX[x + 1] * pfPressure[x + 1] + pfOpenY[x + uiRow] * pfPressure[x + uiRow] - pfOut[y * uiRow + x];
			fIn += (x > 0) ? pfOpenX[x] * pfPressure[x - 1] : 0.0f;
			fIn += (y > 0) ? pfOpenY[x] * pfPressure[x - (ptrdiff_t)uiRow] : 0.0f;
			pfPressure[x] += (pfShare[x] > 0.0f) ? AIR_HURRY * (fIn * pfShare[x] - pfPressure[x]) : 0.0f;
		}
	}
}

