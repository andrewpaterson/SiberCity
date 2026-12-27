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
#include "BaseLib/IntegerHelper.h"
#include "SupportLib/ColourARGB32.h"
#include "AreaGlow.h"
#include "ChangingPictures.h"
#include "CityTraffic.h"


#define CHANGING_FRAMES_MOST	20
#define CHANGING_FEWEST			12		//Pixels, for it to be a window or a shop and not a speck.
#define GLOW_LEAST				60		//How far a lit pixel's brightest of red, green and blue is from its least.
#define GLOW_BRIGHT				145		//And how bright that is.
#define TOP_FAN_RADIUS			11.5f	//An air conditioner's, across the screen.


static_assert((FAN_TURNS <= CHANGING_FRAMES_MOST) && (SHOP_FRAMES <= CHANGING_FRAMES_MOST) && (1 + NEON_LETTERS <= CHANGING_FRAMES_MOST) && (1 + SCREEN_FRAMES <= CHANGING_FRAMES_MOST) && (SCREEN_SHOWS + 1 <= CHANGING_FRAMES_MOST) &&
	(1 + TL_Red + 1 <= CHANGING_FRAMES_MOST), "A changing picture's frames are made in an array of CHANGING_FRAMES_MOST.");
static_assert(PROP_LEVELS * LEVEL_HEIGHT + CELL_HALF_HEIGHT * 2 <= UINT8_MAX, "SChangingPixel holds how far down a prop's picture a pixel is in 8 bits.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRed(ARGB32 sColour) { return (int32)(sColour & 0xff); }
static int32 GetGreen(ARGB32 sColour) { return (int32)((sColour >> 8) & 0xff); }
static int32 GetBlue(ARGB32 sColour) { return (int32)((sColour >> 16) & 0xff); }
static int32 GetMost(ARGB32 sColour) { return Greater(GetRed(sColour), Greater(GetGreen(sColour), GetBlue(sColour))); }
static int32 GetLeast(ARGB32 sColour) { return Lesser(GetRed(sColour), Lesser(GetGreen(sColour), GetBlue(sColour))); }
static ARGB32 MakeColour(int32 iRed, int32 iGreen, int32 iBlue) { return Set32BitColour((uint32)iRed, (uint32)iGreen, (uint32)iBlue, (uint32)255); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 DimColour(ARGB32 sColour, int32 iPercent)
{
	return MakeColour(GetRed(sColour) * iPercent / 100, GetGreen(sColour) * iPercent / 100, GetBlue(sColour) * iPercent / 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel is of a lamp or a screen, of any colour.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGlowing(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (GetMost(sColour) >= GLOW_BRIGHT) && (GetMost(sColour) - GetLeast(sColour) >= GLOW_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// The orange of a lit window.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWindowLight(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (GetRed(sColour) >= 120) && (GetRed(sColour) - GetBlue(sColour) >= 65) && (GetRed(sColour) - GetGreen(sColour) >= 25);
}


//////////////////////////////////////////////////////////////////////////
//
// The cyan of a shop's, and of the lamp over a door.
//
//////////////////////////////////////////////////////////////////////////
static bool IsShopLight(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (GetGreen(sColour) >= 110) && (GetGreen(sColour) - GetRed(sColour) >= 35) && (GetBlue(sColour) - GetRed(sColour) >= 25);
}


//////////////////////////////////////////////////////////////////////////
//
// A window's glass with nothing on behind it, a little lighter where its
// light was.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetDarkGlass(ARGB32 sColour)
{
	int32	iBright;

	iBright = (GetRed(sColour) * 3 + GetGreen(sColour) * 6 + GetBlue(sColour)) / 10;
	return MakeColour(9 + iBright * 10 / 255, 18 + iBright * 20 / 255, 25 + iBright * 22 / 255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Init(CPictureStore* pcStore, CPropTable* pcProps)
{
	mpcStore = pcStore;
	mpcProps = pcProps;
	masPictures.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The store has more pictures as more of the city is seen.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Reach(size uiPicture)
{
	SChangingPicture*	psPicture;

	while (masPictures.NumElements() <= uiPicture)
	{
		psPicture = masPictures.Add();
		psPicture->bLookedAt = false;
		psPicture->eChange = PC_None;
		psPicture->iFrames = 0;
		psPicture->iLate = 0;
		psPicture->bDark = false;
		psPicture->asPixels.Init();
		psPicture->asColours.Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->asColours.Kill();
		masPictures.Get(ui)->asPixels.Kill();
	}
	masPictures.Kill();
	mpcProps = NULL;
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if nothing in it changes.
//
//////////////////////////////////////////////////////////////////////////
SChangingPicture* CChangingPictures::Get(size uiPicture)
{
	SChangingPicture*	psPicture;

	Reach(uiPicture);
	psPicture = masPictures.Get(uiPicture);
	if (!psPicture->bLookedAt)
	{
		psPicture->bLookedAt = true;
		if (mpcStore->HasSlab(uiPicture) || mpcStore->IsPart(uiPicture))
		{
			return NULL;	//What changes in a near wall is seen in the picture that it's some of, which is as near.
		}
		if (mpcStore->IsProp(uiPicture))
		{
			LookAtProp(psPicture, mpcStore->GetPropPictures()->Get(uiPicture - mpcStore->NumPatternPictures()));
		}
		else if (!mpcStore->IsGround(uiPicture) || mpcStore->HasWall(uiPicture))
		{
			LookAt(psPicture, uiPicture);	//A road's orange is paint.
		}
	}
	return (psPicture->eChange != PC_None) ? psPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a building.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::LookAt(SChangingPicture* psPicture, size uiPicture)
{
	CColourPicture	acFrames[CHANGING_FRAMES_MOST];
	CColourPicture*	pcColours;
	EWindowLight	eLight;
	ARGB32			sColour;
	bool			bFan;
	int32			iFrames;
	int32			iOrange;
	int32			iCyan;
	int32			i;
	int32			x;
	int32			y;

	pcColours = mpcStore->GetColours(uiPicture);
	iOrange = 0;
	iCyan = 0;
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			iOrange += IsWindowLight(pcColours->Get(x, y)) ? 1 : 0;
			iCyan += IsShopLight(pcColours->Get(x, y)) ? 1 : 0;
		}
	}
	eLight = mpcStore->GetWindowLight(uiPicture);
	if (eLight != WL_None)
	{
		MakeWindow(psPicture, uiPicture, eLight);
		return;
	}
	bFan = mpcStore->HasFan(uiPicture);
	if (!bFan && (iOrange < CHANGING_FEWEST) && (iCyan < CHANGING_FEWEST))
	{
		return;
	}

	psPicture->eChange = bFan ? PC_Fan : ((iOrange >= iCyan) ? PC_Window : PC_Shop);
	iFrames = bFan ? FAN_TURNS : ((psPicture->eChange == PC_Window) ? 2 : 3);
	for (i = 0; i < iFrames; i++)
	{
		if (bFan && (i > 0))
		{
			acFrames[i].Init();
			mpcStore->DrawTurnedFan(&acFrames[i], uiPicture, i);
			continue;
		}
		acFrames[i].Init(pcColours->GetWidth(), pcColours->GetHeight());
		acFrames[i].Draw(pcColours, 0, 0);
		for (y = 0; (i > 0) && (y < pcColours->GetHeight()); y++)
		{
			for (x = 0; x < pcColours->GetWidth(); x++)
			{
				sColour = pcColours->Get(x, y);
				if ((psPicture->eChange == PC_Window) && IsWindowLight(sColour))
				{
					acFrames[i].Set(x, y, GetDarkGlass(sColour));
				}
				else if ((psPicture->eChange == PC_Shop) && IsShopLight(sColour))
				{
					acFrames[i].Set(x, y, DimColour(sColour, (i == 1) ? 82 : 45));
				}
			}
		}
	}
	AddFrames(psPicture, acFrames, iFrames);
	for (i = 0; i < iFrames; i++)
	{
		acFrames[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's painted with a light behind it and without.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeWindow(SChangingPicture* psPicture, size uiPicture, EWindowLight eLight)
{
	CColourPicture	acFrames[SHOP_FRAMES];
	CColourPicture	cSwitched;
	CColourPicture*	pcColours;
	CColourPicture*	pcLit;
	ARGB32			sColour;
	int32			iFrames;
	int32			i;
	int32			x;
	int32			y;

	pcColours = mpcStore->GetColours(uiPicture);
	cSwitched.Init();
	mpcStore->DrawSwitchedWindow(&cSwitched, uiPicture);
	psPicture->eChange = ((eLight == WL_Lit) || (eLight == WL_Dark)) ? PC_Window : PC_Shop;
	psPicture->bDark = (eLight == WL_Dark) || (eLight == WL_ShopDark);
	iFrames = (psPicture->eChange == PC_Window) ? 2 : SHOP_FRAMES;
	pcLit = psPicture->bDark ? &cSwitched : pcColours;
	for (i = 0; i < iFrames; i++)
	{
		acFrames[i].Init(pcColours->GetWidth(), pcColours->GetHeight());
		if (psPicture->eChange == PC_Window)
		{
			acFrames[i].Draw((i == 0) ? pcColours : &cSwitched, 0, 0);
			continue;
		}
		acFrames[i].Draw((i < SHOP_FRAMES - 1) ? pcLit : (psPicture->bDark ? pcColours : &cSwitched), 0, 0);
		for (y = 0; ((i == 1) || (i == 2)) && (y < pcLit->GetHeight()); y++)
		{
			for (x = 0; x < pcLit->GetWidth(); x++)
			{
				sColour = pcLit->Get(x, y);
				if (IsShopLight(sColour))
				{
					acFrames[i].Set(x, y, DimColour(sColour, (i == 1) ? 82 : 45));
				}
			}
		}
	}
	AddFrames(psPicture, acFrames, iFrames);
	for (i = 0; i < iFrames; i++)
	{
		acFrames[i].Kill();
	}
	cSwitched.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::LookAtProp(SChangingPicture* psPicture, SPropPicture* psProp)
{
	CColourPicture	acFrames[CHANGING_FRAMES_MOST];
	int32			i;

	switch (psProp->uiProp)
	{
	case PR_AirConditioner:	psPicture->eChange = PC_Fan;			psPicture->iFrames = FAN_TURNS;				break;
	case PR_PublicTerminal:	psPicture->eChange = PC_Screen;			psPicture->iFrames = 1 + SCREEN_FRAMES;		break;
	case PR_TrafficLight:	psPicture->eChange = PC_TrafficLight;	psPicture->iFrames = 1 + TL_Red + 1;		break;
	case PR_Antenna:		psPicture->eChange = PC_Beacon;			psPicture->iFrames = 2;						break;
	default:
		if (IsBigScreen(psProp->uiProp))
		{
			psPicture->eChange = PC_Show;
			psPicture->iFrames = SCREEN_SHOWS + 1;
			psPicture->iLate = (psProp->uiProp - PR_BigScreen) / 2 * SHOW_TICKS / SCREEN_SHOWS;
		}
		else if (IsNeon(psProp->uiProp))
		{
			psPicture->eChange = PC_Neon;
			psPicture->iFrames = 1 + NEON_LETTERS;
		}
		else
		{
			return;
		}
		break;
	}

	for (i = 0; i < psPicture->iFrames; i++)
	{
		acFrames[i].Init(psProp->cColours.GetWidth(), psProp->cColours.GetHeight());
		acFrames[i].Draw(&psProp->cColours, 0, 0);
	}
	switch (psPicture->eChange)
	{
	case PC_Neon:			MakeNeon(acFrames);				break;
	case PC_Fan:			TurnTopFan(acFrames, psProp);	break;
	case PC_Screen:			MakeScreen(acFrames);			break;
	case PC_Show:			MakeShow(acFrames, psProp);		break;
	case PC_TrafficLight:	MakeTrafficLight(acFrames);		break;
	default:				MakeBeacon(acFrames);			break;
	}
	AddFrames(psPicture, acFrames, psPicture->iFrames);
	for (i = 0; i < psPicture->iFrames; i++)
	{
		acFrames[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels that aren't the same in every frame.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::AddFrames(SChangingPicture* psPicture, CColourPicture* pacFrames, int32 iFrames)
{
	SChangingPixel	sPixel;
	ARGB32			sColour;
	size			ui;
	bool			bChanges;
	int32			i;
	int32			x;
	int32			y;

	psPicture->iFrames = iFrames;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			bChanges = false;
			for (i = 1; (pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (i < iFrames); i++)
			{
				bChanges = bChanges || (pacFrames[i].Get(x, y) != pacFrames[0].Get(x, y));
			}
			if (bChanges)
			{
				sPixel.uiX = (uint8)x;
				sPixel.uiY = (uint8)y;
				psPicture->asPixels.Add(&sPixel);
			}
		}
	}
	for (i = 0; i < iFrames; i++)
	{
		for (ui = 0; ui < psPicture->asPixels.NumElements(); ui++)
		{
			sColour = pacFrames[i].Get(psPicture->asPixels.Get(ui)->uiX, psPicture->asPixels.Get(ui)->uiY);
			psPicture->asColours.Add(&sColour);
		}
	}
	if (psPicture->asPixels.IsEmpty())
	{
		psPicture->eChange = PC_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The second frame is out: its letters are dark, and its board isn't lit
// by them.  Each after it has one more part of its letters on, from the
// left, or from the top of a sign that hangs upright.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeNeon(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	iLetters;	//Brighter than this: the upper third of how bright it gets.
	int32	iLeft;
	int32	iRight;
	int32	iTop;
	int32	iBottom;
	int32	iPart;
	int32	i;
	int32	x;
	int32	y;

	iLetters = 0;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			iLetters = Greater(iLetters, GetMost(pacFrames[0].Get(x, y)));
		}
	}
	iLetters = iLetters * 7 / 10;
	iLeft = pacFrames[0].GetWidth();
	iRight = 0;
	iTop = pacFrames[0].GetHeight();
	iBottom = 0;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			if (GetMost(pacFrames[0].Get(x, y)) > iLetters)
			{
				iLeft = Lesser(iLeft, x);
				iRight = Greater(iRight, x + 1);
				iTop = Lesser(iTop, y);
				iBottom = Greater(iBottom, y + 1);
			}
		}
	}

	for (i = 1; i <= NEON_LETTERS; i++)
	{
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				sColour = pacFrames[0].Get(x, y);
				if (sColour == COLOUR_CLEAR)
				{
					continue;
				}
				if (GetMost(sColour) > iLetters)
				{
					iPart = (iBottom - iTop > iRight - iLeft) ? (y - iTop) * NEON_LETTERS / (iBottom - iTop) : (x - iLeft) * NEON_LETTERS / Greater(iRight - iLeft, 1);
					pacFrames[i].Set(x, y, (iPart < i - 1) ? sColour : DimColour(sColour, 38));
				}
				else if (GetMost(sColour) - GetLeast(sColour) > 25)
				{
					pacFrames[i].Set(x, y, DimColour(sColour, 60 + 10 * (i - 1)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of the lit screen with some of each dark, a row higher in each
// frame.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeScreen(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	iRow;
	int32	i;
	int32	x;
	int32	y;

	for (i = 1; i <= SCREEN_FRAMES; i++)
	{
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				sColour = pacFrames[0].Get(x, y);
				iRow = y + i;
				if (IsGlowing(sColour) && (GetGreen(sColour) > GetRed(sColour) + GLOW_LEAST) && ((iRow & 1) == 0) && ((x + (iRow / 2 % 2) * 4) % 9 < 6))
				{
					pacFrames[i].Set(x, y, DimColour(sColour, 32));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The other pictures of the same half of a screen, and bars of them all but
// dark.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeShow(CColourPicture* pacFrames, SPropPicture* psProp)
{
	CPropPictures*	pcProps;
	SPropPicture*	psOther;
	int32			iShow;
	int32			i;
	int32			x;
	int32			y;

	pcProps = mpcStore->GetPropPictures();
	iShow = psProp->uiProp - PR_BigScreen;
	for (i = 1; i < SCREEN_SHOWS; i++)
	{
		psOther = pcProps->Get(pcProps->Find((uint16)(PR_BigScreen + (iShow + i * 2) % (SCREEN_SHOWS * 2)), psProp->uiTurn));
		for (y = 0; y < pacFrames[i].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[i].GetWidth(); x++)
			{
				if ((pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (psOther->cColours.Get(x, y) != COLOUR_CLEAR))
				{
					pacFrames[i].Set(x, y, psOther->cColours.Get(x, y));
				}
			}
		}
	}
	for (y = 0; y < pacFrames[SCREEN_SHOWS].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[SCREEN_SHOWS].GetWidth(); x++)
		{
			if ((pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (GetMost(pacFrames[0].Get(x, y)) > 95))
			{
				pacFrames[SCREEN_SHOWS].Set(x, y, DimColour(pacFrames[0].Get(x, y), ((y / 5) & 1) ? 30 : 55));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeBeacon(CColourPicture* pacFrames)
{
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[1].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[1].GetWidth(); x++)
		{
			if (IsGlowing(pacFrames[1].Get(x, y)))
			{
				pacFrames[1].Set(x, y, DimColour(pacFrames[1].Get(x, y), 30));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its upper lamp is red's and its lower one green's, and both are amber's.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeTrafficLight(CColourPicture* pacFrames)
{
	ARGB32	sLamp;
	bool	bUpper;
	bool	bOn;
	int32	iFirst;
	int32	iLast;
	int32	i;
	int32	x;
	int32	y;

	iFirst = pacFrames[0].GetHeight();
	iLast = 0;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			if (IsWindowLight(pacFrames[0].Get(x, y)))
			{
				iFirst = Lesser(iFirst, y);
				iLast = y;
			}
		}
	}
	for (i = 0; i <= TL_Red; i++)
	{
		sLamp = (i == TL_Red) ? MakeColour(238, 70, 52) : ((i == TL_Amber) ? MakeColour(247, 178, 74) : MakeColour(104, 236, 172));
		for (y = iFirst; y <= iLast; y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				if (IsWindowLight(pacFrames[0].Get(x, y)))
				{
					bUpper = 2 * y <= iFirst + iLast;
					bOn = (i == TL_Amber) || (bUpper == (i == TL_Red));
					pacFrames[1 + i].Set(x, y, bOn ? sLamp : MakeColour(30, 32, 34));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An air conditioner's fan lies flat in the middle of its top, half as
// deep on the screen as it's wide.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::TurnTopFan(CColourPicture* pacFrames, SPropPicture* psProp)
{
	const SPropShape*	psShape;
	SInt32Vec3			sTop;
	SInt32Vec2			sMiddle;
	ARGB32				sColour;
	float				fCos;
	float				fSin;
	float				fX;
	float				fY;
	int32				i;
	int32				x;
	int32				y;

	psShape = mpcProps->Get(psProp->uiProp);
	sTop.Init(psShape->asSizes[psProp->uiTurn].x / 2, psShape->asSizes[psProp->uiTurn].y / 2, psShape->iHeight);
	sMiddle = GetFineScreenPlace(sTop);
	sMiddle.Init(sMiddle.x - psProp->sCorner.x, sMiddle.y - psProp->sCorner.y);
	for (i = 1; i < FAN_TURNS; i++)
	{
		fCos = cosf((float)i * 6.2831853f / (float)FAN_TURNS);
		fSin = sinf((float)i * 6.2831853f / (float)FAN_TURNS);
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				fX = (float)(x - sMiddle.x) + 0.5f;
				fY = ((float)(y - sMiddle.y) + 0.5f) * 2.0f;
				if (fX * fX + fY * fY < TOP_FAN_RADIUS * TOP_FAN_RADIUS)
				{
					sColour = pacFrames[0].Get(sMiddle.x + (int32)floorf(fX * fCos + fY * fSin), sMiddle.y + (int32)floorf((fY * fCos - fX * fSin) / 2.0f));
					pacFrames[i].Set(x, y, (sColour != COLOUR_CLEAR) ? sColour : pacFrames[0].Get(x, y));
				}
			}
		}
	}
}
