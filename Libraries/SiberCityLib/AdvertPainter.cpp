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
#include "BaseLib/IntegerHelper.h"
#include "AreaChanges.h"
#include "AdvertPainter.h"


#define ADVERT_FILM_ALPHA	90			//Of 255.
#define ADVERT_INK_ALPHA	225
#define ADVERT_FADED_ALPHA	185
#define ADVERT_FILM_BRIGHT	45			//Of 100 of its ink.
#define ADVERT_UNLIT		38			//Of 100 of how bright it is with a light behind it.
#define ADVERT_FADE_COLOUR	0xb4b0a0
#define ADVERT_CURL_COLOUR	0xc8ccc8
#define ADVERT_CURL_ALPHA	190
#define ADVERT_LINE			0.62		//How many pixels from the middle of a line its ink goes, and
#define ADVERT_WORKS_LINE	0.95		//among the many bars of a works.
#define ADVERT_MARGIN		0.4			//Round a design, in its own cells.


static const int32			gaiDesigns[] = {NE_Words, NE_MoreWords, NE_Banner, NE_Bowl, NE_Eye, NE_Dice, NE_Glass, NE_Arrow, NE_Bolt, NE_Cross, NE_BladeWords, NE_BladeBowl, NE_BladeArrow, NE_BladeEye};

#define ADVERT_WORDS		0, 3
#define ADVERT_PICTURES		3, 7
#define ADVERT_BLADES		10, 4

static const SAdvertPlace	gasShopAdverts[] =
{
	{{5, 52, 34, 70}, ADVERT_WORDS},		//Across both panes,
	{{5, 45, 34, 72}, ADVERT_PICTURES},		//all of both,
	{{6, 46, 19, 72}, ADVERT_PICTURES},		//and one.
	{{20, 46, 33, 72}, ADVERT_PICTURES},
};

static const SAdvertPlace	gasWorksAdverts[] =
{
	{{0, 36, 35, 59}, ADVERT_WORDS},		//Two panes high and all of them across,
	{{0, 24, 35, 59}, ADVERT_PICTURES},		//three high,
	{{9, 12, 26, 71}, ADVERT_BLADES},		//two across,
	{{0, 36, 17, 59}, ADVERT_PICTURES},		//and two by two.
	{{18, 24, 35, 47}, ADVERT_PICTURES},
};

static const SAdvertPlace	gasOfficeAdverts[] =
{
	{{0, 40, 35, 60}, ADVERT_WORDS},
	{{1, 27, 16, 83}, ADVERT_BLADES},
	{{0, 30, 35, 62}, ADVERT_PICTURES},
};


struct SAdvertPlaces
{
	const SAdvertPlace*	pasPlaces;
	int32				iPlaces;
	int32				iEvery;		//Of so many of the kinds of window, an even number, two next to each other have one.
};

static const SAdvertPlaces	gsShopPlaces = {gasShopAdverts, sizeof(gasShopAdverts) / sizeof(SAdvertPlace), 8};
static const SAdvertPlaces	gsWorksPlaces = {gasWorksAdverts, sizeof(gasWorksAdverts) / sizeof(SAdvertPlace), 8};
static const SAdvertPlaces	gsOfficePlaces = {gasOfficeAdverts, sizeof(gasOfficeAdverts) / sizeof(SAdvertPlace), 32};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static const SAdvertPlaces* GetPlaces(EGlazing eGlazing)
{
	switch (eGlazing)
	{
	case GZ_Office:	return &gsOfficePlaces;
	case GZ_Works:	return &gsWorksPlaces;
	case GZ_Shop:	return &gsShopPlaces;
	default:		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which advert a window of a kind has, or NO_ADVERT.  No two kinds have the same one, and as many odd kinds as even ones have one.
//
//////////////////////////////////////////////////////////////////////////
int32 GetAdvert(EGlazing eGlazing, uint32 uiKind)
{
	const SAdvertPlaces*	psPlaces;

	psPlaces = GetPlaces(eGlazing);
	if ((psPlaces == NULL) || ((int32)uiKind % psPlaces->iEvery >= 2))
	{
		return NO_ADVERT;
	}
	return (int32)uiKind / psPlaces->iEvery * 2 + (int32)uiKind % psPlaces->iEvery;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetNumAdverts(EGlazing eGlazing)
{
	const SAdvertPlaces*	psPlaces;

	psPlaces = GetPlaces(eGlazing);
	return (psPlaces != NULL) ? PANE_KINDS / psPlaces->iEvery * 2 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// iLight is of 100.  What's printed is only seen well with a light behind it.
//
//////////////////////////////////////////////////////////////////////////
void CAdvertPainter::SetInks(const SNeonColour* psColour, bool bFaded, int32 iLight)
{
	ARGB32	sFirst;
	ARGB32	sSecond;
	int32	iAlpha;

	sFirst = GetColour(psColour->uiColour);
	sSecond = GetColour(psColour->uiOther);
	if (bFaded)
	{
		sFirst = MixColour(SetAlpha(GetColour(ADVERT_FADE_COLOUR), 140), sFirst);
		sSecond = MixColour(SetAlpha(GetColour(ADVERT_FADE_COLOUR), 140), sSecond);
	}
	iLight = Greater(iLight, ADVERT_UNLIT);
	iAlpha = bFaded ? ADVERT_FADED_ALPHA : ADVERT_INK_ALPHA;
	msFirstInk = SetAlpha(ScaleColour(sFirst, iLight, 100), iAlpha);
	msSecondInk = SetAlpha(ScaleColour(sSecond, iLight, 100), iAlpha);
	msFilm = SetAlpha(ScaleColour(sFirst, iLight * ADVERT_FILM_BRIGHT, 100 * 100), ADVERT_FILM_ALPHA);
}


//////////////////////////////////////////////////////////////////////////
//
// What's on the film at a place on the design, whose lines are fLine to each side.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAdvertPainter::GetPrinted(float64 u, float64 v, float64 fLine)
{
	float64	fFirst;
	float64	fSecond;

	fFirst = msFirst.GetDistance(u, v);
	fSecond = msSecond.GetDistance(u, v);
	if ((fFirst < fSecond ? fFirst : fSecond) >= fLine)
	{
		return msFilm;
	}
	return (fFirst <= fSecond) ? msFirstInk : msSecondInk;
}


//////////////////////////////////////////////////////////////////////////
//
// Less than 0 where a corner of the film's come away, and 0 along the edge of what's left.
//
//////////////////////////////////////////////////////////////////////////
int32 CAdvertPainter::GetFromTear(int32 x, int32 y)
{
	return (miTorn == 0) ? 1 : ((mbTornLeft ? (x - mpsBox->iLeft) : (mpsBox->iRight - 1 - x)) + y - mpsBox->iTop - miTorn);
}


//////////////////////////////////////////////////////////////////////////
//
// What two that something's seen through are together, one over the other.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 LayOver(ARGB32 sOver, ARGB32 sUnder)
{
	int32	iOver;
	int32	iBoth;

	iOver = Get8BitAlphaColour(sOver);
	iBoth = iOver + Get8BitAlphaColour(sUnder) * (255 - iOver) / 255;
	return (iBoth == 0) ? sUnder : SetAlpha(MixColour(SetAlpha(sOver, iOver * 255 / iBoth), sUnder), iBoth);
}


//////////////////////////////////////////////////////////////////////////
//
// Over the glass's tint, before its bars.  It's where it is, and the same one, whatever the light.
//
//////////////////////////////////////////////////////////////////////////
void CAdvertPainter::Paint(ARGB32* pasDest, EGlazing eGlazing, int32 iAdvert, int32 iLight)
{
	const SAdvertPlaces*	psPlaces;
	const SAdvertPlace*		psPlace;
	const SNeonDesign*		psDesign;
	ARGB32*					psPixel;
	ARGB32					sPrinted;
	float64					fPixel;
	float64					fDown;
	int32					iWide;
	int32					iHigh;
	int32					iTear;
	int32					x;
	int32					y;

	psPlaces = GetPlaces(eGlazing);
	if ((psPlaces == NULL) || (iAdvert < 0))
	{
		return;
	}
	mpasDest = pasDest;
	muiChance = MixNumber((uint32)(iAdvert * GZ_Max + eGlazing));
	psPlace = &psPlaces->pasPlaces[iAdvert % psPlaces->iPlaces];
	mpsBox = &psPlace->sBox;
	psDesign = &gasNeonDesigns[gaiDesigns[psPlace->iDesign + (iAdvert / psPlaces->iPlaces + eGlazing) % psPlace->iDesigns]];
	msFirst.Init();
	msSecond.Init();
	psDesign->Make(&msFirst, &msSecond);
	SetInks(&gasNeonColours[(iAdvert * 5 + iAdvert / NEON_COLOURS + eGlazing) % NEON_COLOURS], (muiChance & 3) == 0, iLight);
	iWide = mpsBox->iRight - mpsBox->iLeft;
	iHigh = mpsBox->iEnd - mpsBox->iTop;
	miTorn = (((muiChance >> 2) & 3) == 0) ? (Lesser(iWide, iHigh) / 3 + (int32)((muiChance >> 4) % (uint32)(Lesser(iWide, iHigh) / 4))) : 0;
	mbTornLeft = ((muiChance >> 8) & 1) == 0;

	fPixel = (psDesign->iWide + 2 * ADVERT_MARGIN) / iWide;
	fDown = (psDesign->iHigh + 2 * ADVERT_MARGIN) / iHigh;
	fPixel = (fDown > fPixel) ? fDown : fPixel;
	for (y = mpsBox->iTop; y < mpsBox->iEnd; y++)
	{
		for (x = mpsBox->iLeft; x < mpsBox->iRight; x++)
		{
			iTear = GetFromTear(x, y);
			if (iTear < 0)
			{
				continue;
			}
			sPrinted = ((miTorn != 0) && (iTear <= 1)) ? SetAlpha(ScaleColour(GetColour(ADVERT_CURL_COLOUR), Greater(iLight, ADVERT_UNLIT), 100), ADVERT_CURL_ALPHA) :
				GetPrinted(psDesign->iWide / 2.0 + (x + 0.5 - mpsBox->iLeft - iWide / 2.0) * fPixel, psDesign->iHigh / 2.0 - (y + 0.5 - mpsBox->iTop - iHigh / 2.0) * fPixel, fPixel * ((eGlazing == GZ_Works) ? ADVERT_WORKS_LINE : ADVERT_LINE));
			psPixel = &mpasDest[y * GLASS_WIDTH + x];
			*psPixel = LayOver(sPrinted, *psPixel);
		}
	}
}

