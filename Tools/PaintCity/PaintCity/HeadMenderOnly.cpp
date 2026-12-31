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
#include <stdlib.h>
#include <string.h>
#include "HeadMender.h"
#include "PersonFace.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define DARK_HAIR		60			//The sum of what's less than this is a painted line, and not a shade of the hair.
#define SHINE			300			//A grey that's neither an eye nor a line.
#define GREYEST			20
#define BRIGHTEST_LIPS	200			//An orange scarf's brighter.
#define CHIN_END		-6
#define NECK_TOP		3			//Rows and columns from the head's joint.
#define NECK_LEFT		-2
#define NECK_RIGHT		1
#define EYE_NEAR		0
#define EYE_FAR			3
#define FAR_TOP			-2
#define FAR_BOTTOM		2


//////////////////////////////////////////////////////////////////////////
//
// In a skin's hue: redder than fair hair is, and not nearly as red as red hair.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSkinHue(const SPaint& s)
{
	return (s.r > 150) && (s.r > s.g * 1.25) && (s.r < s.g * 1.6) && (s.r < s.b * 2.1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's where a mouth is and as red as one that's painted.
//
//////////////////////////////////////////////////////////////////////////
bool IsLips(const SPixelOf<SGamePaint>& s)
{
	return (abs(s.x) < 5) && (s.y >= 1) && (s.t.sPaint.r > 100) && (s.t.sPaint.r < BRIGHTEST_LIPS) && (s.t.sPaint.r > s.t.sPaint.g * 2.5);
}


//////////////////////////////////////////////////////////////////////////
//
// An ear or a cheek that's seen from behind was taken for hair.
//
//////////////////////////////////////////////////////////////////////////
static void KeepEars(CGamePixels* pcHead)
{
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.t.uiWhose == PW_Hair) && IsSkinHue(s.t.sPaint))
		{
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was painted black in the hair is a dark shade of it, whatever hair they have.
//
//////////////////////////////////////////////////////////////////////////
static void KeepHair(CGamePixels* pcHead, const SPaint& sHair)
{
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.t.uiWhose == PW_Hair) && (SumOf(s.t.sPaint) < DARK_HAIR))
		{
			s.t.sPaint = Rgb(sHair.r / 2, sHair.g / 2, sHair.b / 2);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line round the collar that they were painted in went across their neck, and stuck out on both sides of it.
//
//////////////////////////////////////////////////////////////////////////
static void MendNeck(CGamePixels* pcHead, const SPaint& sLight)
{
	pcHead->RemoveIf([](const SPixelOf<SGamePaint>& s)
	{
		return (s.y >= NECK_TOP) && ((s.x < NECK_LEFT) || (s.x > NECK_RIGHT)) && (s.t.uiWhose != PW_Skin) && ((s.y > NECK_TOP) || (SumOf(s.t.sPaint) < DARK_HAIR));
	});
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.t.uiWhose != PW_Skin) && ((s.y > NECK_TOP) || ((s.y == NECK_TOP) && (SumOf(s.t.sPaint) < DARK_HAIR))))
		{
			s.t.sPaint = ShadeFace(sLight, 'b');
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their eyes are dark whatever hair they have.  They were all painted over the same figure, and have them in the same places.  The line
// down the front of a face stuck out beside it.
//
//////////////////////////////////////////////////////////////////////////
static void KeepEyes(CGamePixels* pcHead)
{
	pcHead->RemoveIf([](const SPixelOf<SGamePaint>& s)
	{
		return (s.x > EYE_FAR) && (s.y >= -2) && ((s.y > -2) || (s.x > EYE_FAR + 1) || (s.t.uiWhose == PW_Skin) || (SumOf(s.t.sPaint) < DARK_HAIR));
	});
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.y == 0) && ((s.x == EYE_NEAR) || (s.x == EYE_FAR)))
		{
			s.t.sPaint = GetEyePaint();
			s.t.uiWhose = PW_Own;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bob or long hair is seen beside their far cheek too, in the shade that it has beside the near one.
//
//////////////////////////////////////////////////////////////////////////
static void HangFarHair(CGamePixels* pcHead)
{
	const SGamePaint*	psNear;
	int32				y;

	for (y = FAR_TOP; y <= FAR_BOTTOM; y++)
	{
		psNear = pcHead->Get(NECK_LEFT, y);
		if ((psNear != NULL) && (psNear->uiWhose == PW_Hair))
		{
			pcHead->Set(EYE_FAR + 1, y, *psNear);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The red or the amber of what somebody lying had on when they were painted.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOldCollar(const SPaint& s)
{
	return ((s.r > 70) && (s.r > s.g * 2.2)) || ((s.r > 200) && (s.g > s.b * 3));
}


//////////////////////////////////////////////////////////////////////////
//
// Bits of their old collar round the chin of somebody lying are their neck, or their hair on that side of them.  All of it's under
// their lips, or past their chin.
//
//////////////////////////////////////////////////////////////////////////
static void MendLying(CGamePixels* pcHead, bool bBack, const SPaint& sHair, const SPaint& sLight)
{
	bool	bOwn;
	bool	bChin;

	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		bOwn = s.t.uiWhose == PW_Own;
		bChin = (s.y >= 0) || (bBack && ((s.y == -1) || (s.x <= CHIN_END)));
		if (bOwn && (SumOf(s.t.sPaint) > SHINE) && (Spread(s.t.sPaint) < GREYEST))
		{
			s.t = {sHair, PW_Hair, s.t.iNear};
		}
		else if ((bOwn && (s.y >= 0)) || (bChin && (s.t.uiWhose == PW_Skin) && IsOldCollar(s.t.sPaint)))
		{
			if (bOwn && (bBack ? (s.x > 0) : (s.x <= 0)))
			{
				s.t = {Rgb(sHair.r / 2, sHair.g / 2, sHair.b / 2), PW_Hair, s.t.iNear};
			}
			else
			{
				s.t = {ShadeFace(sLight, 'b'), PW_Skin, s.t.iNear};
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who're only a head, which has to look right in any hair and any skin and on anybody.
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::MendOnlyHeads(void)
{
	CGamePixels*	pcHead;
	SPaint			sHair;
	SPaint			sLight;
	EPaintedPerson	ePerson;
	int32			i;
	bool			bBack;

	KeepEars(GetHead(PN_Streetmedicwoman, true));
	for (i = PN_Whole * FIGURE_SIDES; i < PN_Max * FIGURE_SIDES; i++)
	{
		ePerson = (EPaintedPerson)(i / FIGURE_SIDES);
		bBack = i % FIGURE_SIDES != 0;
		sHair = gasHair[gasPaintedPeople[ePerson].eHair];
		sLight = GetFaceLight(ePerson, ::GetHead(mpcPaintings, ePerson, false));
		pcHead = GetHead(ePerson, bBack);
		for (SPixelOf<SGamePaint>& s : *pcHead)
		{
			s.t.uiWhose = ((s.t.uiWhose == PW_Own) && !IsLips(s)) ? PW_Hair : s.t.uiWhose;
		}
		bBack ? KeepEars(pcHead) : KeepEyes(pcHead);
		if (!bBack || !gasPaintedPeople[ePerson].Is(PG_LongHair))
		{
			MendNeck(pcHead, sLight);
		}
		if (!bBack && (gasPaintedPeople[ePerson].Is(PG_LongHair) || (strcmp(gasPaintedPeople[ePerson].szHead, "bob") == 0)))
		{
			HangFarHair(pcHead);
		}
		KeepHair(pcHead, sHair);
		pcHead = &maasGame[ePerson][bBack ? 1 : 0].Get(FP_Lying)->ac[CP_Head];
		MendLying(pcHead, bBack, sHair, sLight);
		KeepHair(pcHead, sHair);
	}
}
