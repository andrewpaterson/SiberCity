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
#include "SupportLib/ImageAccessorCreator.h"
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


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a sign or a tube that's lit in colours.
//
//////////////////////////////////////////////////////////////////////////
bool IsNeon(uint16 uiProp)
{
	return (uiProp >= PR_Sign) || ((uiProp >= PR_BladeSign) && (uiProp < PR_Walkway)) || ((uiProp >= PR_NeonBowlPink) && (uiProp < PR_DeadBowl)) || (GetPlainProp(uiProp) == PR_NeonTotem) || (uiProp == PR_BasementSteps) || (uiProp == PR_SubwayEntrance) ||
		((uiProp >= PR_RoofNeon) && (uiProp < PR_BigBillboard));
}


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
	Clear();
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
void CAreaGlow::Clear(void)
{
	masLights.ReInit();
	memset(mauiLight.GetData(), 0, mauiLight.NumElements());
}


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
		if (mpcStore->IsProp(uiPicture))
		{
			LookAt(psSign, uiPicture);
		}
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
	ARGB32			sColour;
	int32			aiColour[3];
	int32			aiSum[3];
	int32			iMost;
	int32			iLeast;
	int32			iLit;
	int32			iLeft;
	int32			iRight;
	int32			iTop;
	int32			iBottom;
	int32			i;
	int32			x;
	int32			y;
	int64			iDepths;

	psProp = mpcStore->GetPropPictures()->Get(uiPicture - mpcStore->NumPatternPictures());
	if (!IsNeon(psProp->uiProp))
	{
		return;
	}
	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, uiPicture);
	memset(aiSum, 0, sizeof(aiSum));
	iDepths = 0;
	iLit = 0;
	iLeft = psProp->cColours.GetWidth();
	iTop = psProp->cColours.GetHeight();
	iRight = 0;
	iBottom = 0;
	for (y = 0; y < psProp->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psProp->cColours.GetWidth(); x++)
		{
			sColour = psProp->cColours.Get(x, y);
			for (i = 0; i < 3; i++)
			{
				aiColour[i] = (int32)((sColour >> (8 * i)) & 0xff);
			}
			iMost = Greater(aiColour[0], Greater(aiColour[1], aiColour[2]));
			iLeast = Lesser(aiColour[0], Lesser(aiColour[1], aiColour[2]));
			if ((sColour == COLOUR_CLEAR) || (iMost < SIGN_BRIGHT) || (iMost - iLeast < SIGN_COLOURED) || (x >= cDepths.GetWidth()) || (y >= cDepths.GetHeight()) || (cDepths.Get(x, y) == 0))
			{
				continue;
			}
			for (i = 0; i < 3; i++)
			{
				aiSum[i] += aiColour[i] - iLeast * 3 / 4;		//Its light is deeper in colour than the tube itself.
			}
			iDepths += cDepths.Get(x, y) - 1;
			iLit++;
			iLeft = Lesser(iLeft, x);
			iRight = Greater(iRight, x);
			iTop = Lesser(iTop, y);
			iBottom = Greater(iBottom, y);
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
	if (((psProp->uiProp >= PR_NeonTubePink) && (psProp->uiProp < PR_NeonDoorwayPink)) || ((psProp->uiProp >= PR_NeonUprightPink) && (psProp->uiProp < PR_DeadBowl)))
	{
		psSign->iMost = GLOW_MOST_TUBE;
	}
	else if ((psProp->uiProp >= PR_BigScreen) && (psProp->uiProp < PR_Walkway))
	{
		psSign->iMost = GLOW_MOST_SCREEN;
	}
	psSign->sMiddle.Init((iLeft + iRight) / 2, (iTop + iBottom) / 2);
	psSign->sHalf.Init((iRight - iLeft) / 2 + 1, (iBottom - iTop) / 2 + 1);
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
// Once everything on the area is in its depths.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Make(CAreaDepths* pcDepths)
{
	size	ui;

	for (ui = 0; ui < masLights.NumElements(); ui++)
	{
		Shed(masLights.Get(ui), pcDepths);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a pixel shows something is known from where it is and how near it
// is, so how far that is from the sign is too.  It's worked out in eighths
// of a fine cell.  A sign's own picture is where it was put from, its
// bottom's middle being iGround over the ground.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Shed(SAreaLight* psLight, CAreaDepths* pcDepths)
{
	SSignLight*	psSign;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sSize;
	SInt32Vec2	sOwn;			//Of its own picture.
	uint8*		puiLight;
	int32*		piDepths;
	int32		iMiddleDepth;
	int32		iReach;			//In eighths.
	int32		iReachSquare;
	int32		iNearest;		//The most along x + y that anything lit is, on the ground that shines as well.
	int32		iWide;
	int32		iUp;
	int32		iAcross;
	int32		iFrom;
	int32		iTo;
	int32		iMirror;		//How far down the screen from the sign what's seen of it in the ground is.
	int32		iGround;		//The ground from the sign's middle, in eighths: below 0.
	int32		iDepth;
	int32		iNear;			//Along x + y, and
	int32		iAside;			//along x - y, from the sign, and
	int32		iHigh;			//up.
	int32		iFar;
	int32		iLight;
	int32		iFade;
	int32		i;
	int32		x;
	int32		y;

	psSign = GetSign(psLight->uiPicture);
	sMiddle.Init(psLight->sPlace.x + psSign->sMiddle.x, psLight->sPlace.y + psSign->sMiddle.y);
	iMiddleDepth = psLight->iDepth + psSign->iDepth;
	sSize = mpcStore->GetSize(psLight->uiPicture);
	iReach = psSign->iReach * 8;
	iReachSquare = iReach * iReach;
	iWide = psSign->iReach * 7;
	iUp = psSign->iReach * 8;
	iGround = -(psLight->iGround * 8 + psSign->sHalf.y * 8 / FINE_HEIGHT);
	iMirror = -iGround * FINE_HEIGHT * 2 / 8;
	iNearest = Greater(iReach * 3 / 2, (abs(iGround) + 12) * FINE_HEIGHT + (iMirror + psSign->sHalf.y + REFLECTION_MORE) * 8);
	for (y = Greater(0, sMiddle.y - iUp); y < Lesser(miHeight, sMiddle.y + Greater(iUp, iMirror + psSign->sHalf.y + 8)); y++)
	{
		//However near what's there is, it's further off than this lets it be outside a circle on the screen.
		iAcross = iReachSquare - (y - sMiddle.y) * (y - sMiddle.y) * 5 / 4;
		iAcross = (iAcross > 0) ? (int32)sqrtf((float)iAcross * 4 / 5) + 3 : 0;
		iAcross = Lesser(iWide, (abs(y - sMiddle.y - iMirror) < psSign->sHalf.y + REFLECTION_MORE) ? Greater(iAcross, psSign->sHalf.x + 5) : iAcross);
		iFrom = Greater(0, sMiddle.x - iAcross);
		iTo = Lesser(miWidth, sMiddle.x + iAcross);
		puiLight = mauiLight.GetData() + ((size)y * miWidth + iFrom) * 3;
		piDepths = pcDepths->GetRow(y);
		for (x = iFrom; x < iTo; x++, puiLight += 3)
		{
			iDepth = piDepths[x];
			if (iDepth < 0)
			{
				continue;
			}
			iNear = (iDepth - iMiddleDepth) / (DEPTH_UNITS / 8);
			if (abs(iNear) > iNearest)
			{
				continue;
			}
			iAside = (x - sMiddle.x) * 8 / 5;
			iHigh = (iNear * 5 / 2 - (y - sMiddle.y) * 8) / FINE_HEIGHT;
			if (((psSign->uiTurn == CS_North) ? (iNear - iAside) : (iNear + iAside)) / 2 < -SIGN_BEHIND * 8)
			{
				continue;
			}

			//Most of what's on the screen near a sign isn't near it, so that's found out first.
			iLight = 0;
			iFar = (iNear * iNear + iAside * iAside) / 2 + iHigh * iHigh;
			if (iFar < iReachSquare)
			{
				iFade = (iReachSquare - iFar) / ((iReachSquare >> 8) + 1);
				iLight = (iFade * iFade >> 8) * psSign->iMost >> 8;
			}
			if ((psLight->iGround > 0) && (abs(iHigh - iGround) < 12))
			{
				iLight += GetReflection(psSign, abs(x - sMiddle.x), abs(y - sMiddle.y - iMirror), y);
			}
			sOwn.Init(x - psLight->sPlace.x, y - psLight->sPlace.y);
			if ((iLight > 0) && ((sOwn.x < 0) || (sOwn.y < 0) || (sOwn.x >= sSize.x) || (sOwn.y >= sSize.y) || !pcDepths->IsSeen(psLight->uiPicture, psLight->sPlace.x, psLight->sPlace.y, psLight->iDepth, sOwn.x, sOwn.y)))
			{
				//Its own picture is as bright as it's painted.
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
// A colour that's to be drawn there, lit.  What gives off light itself
// stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Light(int32 x, int32 y, uint8* puiColour)
{
	uint8*	puiLight;
	int32	iMost;
	int32	i;

	puiLight = mauiLight.GetData() + ((size)y * miWidth + x) * 3;
	if ((puiLight[0] | puiLight[1] | puiLight[2]) == 0)
	{
		return;
	}
	iMost = Greater(puiColour[0], Greater(puiColour[1], puiColour[2]));
	if (iMost >= SIGN_BRIGHT)
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
		puiColour[i] = (uint8)Lesser(255, puiColour[i] + ((puiLight[i] * (puiColour[i] * GLOW_OWN / 256 + GLOW_OVER * 256 / 256)) >> 8));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the area's own picture, once.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Draw(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	uint8*			puiLight;
	uint8			auiColour[4];
	int32			x;
	int32			y;

	if (masLights.IsEmpty())
	{
		return;
	}
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	auiColour[3] = 0;
	puiLight = mauiLight.GetData();
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++, puiLight += 3)
		{
			if ((puiLight[0] | puiLight[1] | puiLight[2]) != 0)
			{
				pcColour->Get(x, y, auiColour);
				Light(x, y, auiColour);
				pcColour->Set(x, y, auiColour);
			}
		}
	}
	pcColour->Kill();
}

