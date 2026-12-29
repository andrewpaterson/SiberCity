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
#include "AreaGlow.h"


#define SIGN_BRIGHT			130		//The most of a lit pixel's red, green and blue is this, and
#define SIGN_COLOURED		50		//as far as this from the least.
#define SIGN_LEAST_LIT		12		//Pixels.
#define SIGN_REACH			13		//In fine cells: 2.9 m, and
#define SIGN_REACH_MOST		24		//5.3 m, for the largest.
#define SIGN_BEHIND			5		//Fine cells back from the middle of a sign: the far side of the wall, that it doesn't light.
#define GLOW_MOST			125		//The most that one sign lights anything, of 255,
#define GLOW_MOST_TUBE		42		//as there are many tubes in a row, and
#define GLOW_MOST_SCREEN	80		//a screen is two.
#define REFLECTION_MOST		150
#define REFLECTION_MORE		10		//Pixels further than what's lit.
#define GLOW_BESIDE			250		//Pixels: a sign further than this from the area doesn't light any of it.
#define GLOW_OWN			420		//How much of its own colour what's lit shows, and
#define GLOW_OVER			44		//how much of the light's, of 256.
#define GLOW_PARTS			8		//What's lit is measured in: so many to a fine cell, which is
#define GLOW_CELL_WIDTH		(CELL_HALF_WIDTH / PATTERN_SIZE)	//as many pixels across as this and half as many down,
#define GLOW_GROUND			12		//and in those parts, how far from the ground the wet of it is still seen.


//////////////////////////////////////////////////////////////////////////
//
// The store outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Init(CPictureStore* pcStore, int32 iWidth, int32 iHeight)
{
	mpcStore = pcStore;
	miWidth = iWidth;
	miHeight = iHeight;
	masSigns.Init();
	masLights.Init();
	mauiLight.Init();
	mauiLight.AddNum((size)iWidth * iHeight * 3);
	mauiLight.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Kill(void)
{
	mauiLight.Kill();
	masLights.Kill();
	masSigns.Kill();
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Clear(void) { masLights.ReInit(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaGlow::NumLights(void) const { return masLights.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSignLight* CAreaGlow::GetSign(size uiPicture)
{
	SSignLight*	psSign;
	size		uiFirst;

	uiFirst = masSigns.NumElements();
	if (uiPicture >= uiFirst)
	{
		masSigns.AddNum(uiPicture + 1 - uiFirst);
		memset(masSigns.Get(uiFirst), 0, (uiPicture + 1 - uiFirst) * sizeof(SSignLight));
	}
	psSign = masSigns.Get(uiPicture);
	if (!psSign->bLooked)
	{
		psSign->bLooked = true;
		LookAt(psSign, uiPicture);
	}
	return psSign;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of its bright pixels, how many there are, and what colour they
// are between them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LookAt(SSignLight* psSign, size uiPicture)
{
	SPropPicture*	psProp;
	CDepthPicture	cDepths;
	CInt32Rect		cBox;		//Of what's lit.
	ARGB32			sColour;
	int32			aiSum[3];
	int32			iMost;
	int32			iGrey;
	int32			iLit;
	int32			i;
	int32			x;
	int32			y;
	int64			iDepths;

	psProp = mpcStore->GetProp(uiPicture);
	if ((psProp == NULL) || !IsNeon(psProp->uiProp))
	{
		return;
	}
	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, uiPicture);
	memset(aiSum, 0, sizeof(aiSum));
	iDepths = 0;
	iLit = 0;
	cBox.Init(psProp->cColours.GetWidth(), psProp->cColours.GetHeight(), 0, 0);
	for (y = 0; y < psProp->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psProp->cColours.GetWidth(); x++)
		{
			sColour = psProp->cColours.Get(x, y);
			if (!IsLitColour(sColour, SIGN_BRIGHT, SIGN_COLOURED) || (cDepths.Get(x, y) == 0))
			{
				continue;
			}
			iGrey = (GetBrightest(sColour) - GetSpread(sColour)) * 3 / 4;		//Its light is deeper in colour than the tube itself.
			aiSum[0] += Get8BitRedColour(sColour) - iGrey;
			aiSum[1] += Get8BitGreenColour(sColour) - iGrey;
			aiSum[2] += Get8BitBlueColour(sColour) - iGrey;
			iDepths += cDepths.Get(x, y) - 1;
			iLit++;
			cBox.GrowToContain(x, y);
		}
	}
	cDepths.Kill();
	if (iLit < SIGN_LEAST_LIT)
	{
		return;
	}
	psSign->bLit = true;
	psSign->uiTurn = psProp->uiTurn;
	psSign->iMost = GLOW_MOST;
	if (IsNeonTube(psProp->uiProp))
	{
		psSign->iMost = GLOW_MOST_TUBE;
	}
	else if (IsBigScreen(psProp->uiProp))
	{
		psSign->iMost = GLOW_MOST_SCREEN;
	}
	psSign->sMiddle.Init((cBox.GetLeft() + cBox.GetRight() - 1) / 2, (cBox.GetTop() + cBox.GetBottom() - 1) / 2);
	psSign->sHalf.Init((cBox.GetWidth() - 1) / 2 + 1, (cBox.GetHeight() - 1) / 2 + 1);
	psSign->iDepth = (int32)(iDepths / iLit);
	psSign->iReach = Lesser(SIGN_REACH + iLit / 60, SIGN_REACH_MOST);
	iMost = Greater(1, Greater(aiSum[0], Greater(aiSum[1], aiSum[2])));
	for (i = 0; i < 3; i++)
	{
		psSign->aiColour[i] = (int32)((int64)aiSum[i] * 255 / iMost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever is on the area or near it, if it's lit.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Add(size uiPicture, SInt32Vec2 sPlace, int32 iDepth, int32 iGround)
{
	SAreaLight	sLight;

	if ((sPlace.x < -GLOW_BESIDE) || (sPlace.y < -GLOW_BESIDE) || (sPlace.x > miWidth + GLOW_BESIDE) || (sPlace.y > miHeight + GLOW_BESIDE))
	{
		return;
	}
	if (GetSign(uiPicture)->bLit)
	{
		sLight.uiPicture = uiPicture;
		sLight.sPlace = sPlace;
		sLight.iDepth = iDepth;
		sLight.iGround = iGround;
		masLights.Add(&sLight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The light on those rows from iTop up to iEnd, once everything on them is in the depths.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::MakeRows(CAreaDepths* pcDepths, int32 iTop, int32 iEnd)
{
	size	ui;

	memset(mauiLight.GetData() + (size)iTop * miWidth * 3, 0, (size)(iEnd - iTop) * miWidth * 3);
	for (ui = 0; ui < masLights.NumElements(); ui++)
	{
		Shed(masLights.Get(ui), pcDepths, iTop, iEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How brightly a sign lights what a pixel shows, that's iNear from it along x + y in GLOW_PARTS, and so whatever's seen of
// the sign in the ground there.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGlow::GetLightAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y)
{
	SSignLight*	psSign;
	int32		iAside;		//Along x - y from the sign, and
	int32		iHigh;		//up.
	int32		iFar;
	int32		iFade;
	int32		iLight;

	psSign = psReach->psSign;
	iAside = (x - psReach->sMiddle.x) * GLOW_PARTS / GLOW_CELL_WIDTH;
	iHigh = (iNear * GLOW_CELL_WIDTH / 2 - (y - psReach->sMiddle.y) * GLOW_PARTS) / FINE_HEIGHT;
	if (((psSign->uiTurn == CS_North) ? (iNear - iAside) : (iNear + iAside)) / 2 < -SIGN_BEHIND * GLOW_PARTS)
	{
		return 0;
	}

	//Most of what's on the screen near a sign isn't near it, so that's found out first.
	iLight = 0;
	iFar = (iNear * iNear + iAside * iAside) / 2 + iHigh * iHigh;
	if (iFar < psReach->iSquare)
	{
		iFade = (psReach->iSquare - iFar) / ((psReach->iSquare >> 8) + 1);
		iLight = (iFade * iFade >> 8) * psSign->iMost >> 8;
	}
	if (psReach->bGround && (abs(iHigh - psReach->iGround) < GLOW_GROUND))
	{
		iLight += GetReflection(psSign, abs(x - psReach->sMiddle.x), abs(y - psReach->sMiddle.y - psReach->iMirror), y);
	}
	return iLight;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a pixel shows something is known from where it is and how near it is, so how far that is from the sign is too.  A
// sign's own picture is where it was put from, its bottom's middle being iGround over the ground, and is as bright as it's
// painted.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Shed(SAreaLight* psLight, CAreaDepths* pcDepths, int32 iTop, int32 iEnd)
{
	SSignLight*	psSign;
	SGlowReach	sReach;
	SInt32Vec2	sSize;
	SInt32Vec2	sOwn;			//Of its own picture.
	uint8*		puiLight;
	int32*		piDepths;
	int32		iReach;
	int32		iNearest;		//The most along x + y that anything lit is, on the ground that shines as well.
	int32		iWide;			//Pixels.
	int32		iUp;
	int32		iAcross;
	int32		iFrom;
	int32		iTo;
	int32		iNear;
	int32		iLight;
	int32		i;
	int32		x;
	int32		y;

	psSign = GetSign(psLight->uiPicture);
	iReach = psSign->iReach * GLOW_PARTS;
	sReach.psSign = psSign;
	sReach.sMiddle.Init(psLight->sPlace.x + psSign->sMiddle.x, psLight->sPlace.y + psSign->sMiddle.y);
	sReach.iSquare = iReach * iReach;
	sReach.bGround = psLight->iGround > 0;
	sReach.iGround = -(psLight->iGround * GLOW_PARTS + psSign->sHalf.y * GLOW_PARTS / FINE_HEIGHT);
	sReach.iMirror = -sReach.iGround * FINE_HEIGHT * 2 / GLOW_PARTS;
	iNearest = Greater(iReach * 3 / 2, (abs(sReach.iGround) + GLOW_GROUND) * FINE_HEIGHT + (sReach.iMirror + psSign->sHalf.y + REFLECTION_MORE) * GLOW_PARTS);
	sSize = mpcStore->GetSize(psLight->uiPicture);
	iWide = psSign->iReach * 7;
	iUp = psSign->iReach * 8;
	for (y = Greater(iTop, sReach.sMiddle.y - iUp); y < Lesser(iEnd, sReach.sMiddle.y + Greater(iUp, sReach.iMirror + psSign->sHalf.y + 8)); y++)
	{
		//However near what's there is, it's further off than this lets it be outside a circle on the screen.
		iAcross = sReach.iSquare - (y - sReach.sMiddle.y) * (y - sReach.sMiddle.y) * 5 / 4;
		iAcross = (iAcross > 0) ? (int32)sqrtf((float)iAcross * 4 / 5) + 3 : 0;
		iAcross = Lesser(iWide, (abs(y - sReach.sMiddle.y - sReach.iMirror) < psSign->sHalf.y + REFLECTION_MORE) ? Greater(iAcross, psSign->sHalf.x + 5) : iAcross);
		iFrom = Greater(0, sReach.sMiddle.x - iAcross);
		iTo = Lesser(miWidth, sReach.sMiddle.x + iAcross);
		puiLight = mauiLight.GetData() + ((size)y * miWidth + iFrom) * 3;
		piDepths = pcDepths->GetRow(y);
		for (x = iFrom; x < iTo; x++, puiLight += 3)
		{
			iNear = (piDepths[x] - psLight->iDepth - psSign->iDepth) / (DEPTH_UNITS / GLOW_PARTS);
			if ((piDepths[x] < 0) || (abs(iNear) > iNearest))
			{
				continue;
			}
			iLight = GetLightAt(&sReach, iNear, x, y);
			sOwn.Init(x - psLight->sPlace.x, y - psLight->sPlace.y);
			if ((iLight > 0) && ((sOwn.x < 0) || (sOwn.y < 0) || (sOwn.x >= sSize.x) || (sOwn.y >= sSize.y) || !pcDepths->IsSeen(psLight->uiPicture, psLight->sPlace.x, psLight->sPlace.y, psLight->iDepth, sOwn.x, sOwn.y)))
			{
				for (i = 0; i < 3; i++)
				{
					puiLight[i] = (uint8)Lesser(255, puiLight[i] + (psSign->aiColour[i] * iLight >> 8));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, that many pixels from the middle of where it's seen.  The
// ground isn't flat, so each row of it is seen as far each way as chance
// has it.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGlow::GetReflection(SSignLight* psSign, int32 iAside, int32 iDown, int32 y)
{
	int32	iWide;
	int32	iHigh;

	iWide = (psSign->sHalf.x + 4) * (int32)(40 + ((uint32)y * 2654435761u >> 26)) / 100;
	iHigh = psSign->sHalf.y + REFLECTION_MORE;
	if ((iAside >= iWide) || (iDown >= iHigh))
	{
		return 0;
	}
	return (REFLECTION_MOST * psSign->iMost / GLOW_MOST) * (iWide - iAside) / iWide * (iHigh - iDown) / iHigh;
}


//////////////////////////////////////////////////////////////////////////
//
// The three bytes of a colour, lit.  What gives off light itself stays as it is.
//
//////////////////////////////////////////////////////////////////////////
static void LightColour(uint8* puiColour, const uint8* puiLight, bool bBlueFirst)
{
	uint8*	puiPart;
	int32	i;

	if (Greater(puiColour[0], Greater(puiColour[1], puiColour[2])) >= SIGN_BRIGHT)
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
		puiPart = &puiColour[bBlueFirst ? 2 - i : i];
		*puiPart = (uint8)Lesser(255, *puiPart + ((puiLight[i] * (*puiPart * GLOW_OWN / 256 + GLOW_OVER)) >> 8));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A colour that's to be drawn there, lit.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Light(int32 x, int32 y, ARGB32* psColour)
{
	uint8*	puiLight;

	puiLight = mauiLight.GetData() + ((size)y * miWidth + x) * 3;
	if ((puiLight[0] | puiLight[1] | puiLight[2]) != 0)
	{
		LightColour((uint8*)psColour, puiLight, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn on those rows of the area, once.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LightRows(const SAreaRows* psRows, bool bBlueFirst)
{
	uint8*	puiLight;
	size	uiEnd;
	size	ui;

	if (masLights.IsEmpty())
	{
		return;
	}
	uiEnd = (size)psRows->iEnd * miWidth;
	for (ui = (size)psRows->iTop * miWidth; ui < uiEnd; ui++)
	{
		puiLight = mauiLight.GetData() + ui * 3;
		if ((puiLight[0] | puiLight[1] | puiLight[2]) != 0)
		{
			LightColour((uint8*)&psRows->puiColours[ui], puiLight, bBlueFirst);
		}
	}
}
