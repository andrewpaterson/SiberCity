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
#include "Facades.h"
#include "TurningPictures.h"


struct STurningThing
{
	const char*		szName;
	uint16			uiProp;
	int32			iTicks;		//That each way round is shown for.
	int32			iFrames;	//Once round.
	int32			iTurns;		//Of the prop, that have frames of their own.  With 1, a turn of the prop is some of the way round.
	int32			iAcross;	//Its sheet.
};


static const STurningThing	gasTurningThings[TT_Max] =
{
	{"mesh dish",	PR_MeshDish,	9,	TURNING_FRAMES,	1,				TURNING_ACROSS},
	{"bar scanner",	PR_BarScanner,	5,	TURNING_FRAMES,	1,				TURNING_ACROSS},
	{"brass rings",	PR_BrassRings,	4,	RING_FRAMES,	PATTERN_TURNS,	RING_ACROSS},
};


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then nothing turns.
//
//////////////////////////////////////////////////////////////////////////
void CTurningPictures::Init(const char* szDirectory)
{
	const STurningThing*	psThing;
	CColourPicture			cSheet;
	CInt32Rect				cBox;
	CChars					szFileName;
	int32					iThing;
	int32					i;

	for (iThing = 0; iThing < TT_Max; iThing++)
	{
		psThing = &gasTurningThings[iThing];
		cSheet.Init();
		mabLoaded[iThing] = false;
		if (szDirectory != NULL)
		{
			GetPaintedFileName(&szFileName, szDirectory, "Turning", psThing->szName);
			mabLoaded[iThing] = cSheet.LoadSized(szFileName.Text(), psThing->iAcross * TURNING_BOX, psThing->iFrames * psThing->iTurns / psThing->iAcross * TURNING_BOX);
			szFileName.Kill();
		}
		for (i = 0; i < TURNING_MOST; i++)
		{
			maacFrames[iThing][i].Init();
			if (mabLoaded[iThing] && (i < psThing->iFrames * psThing->iTurns))
			{
				maacFrames[iThing][i].Kill();
				maacFrames[iThing][i].Init(TURNING_BOX, TURNING_BOX);
				GetSheetBox(&cBox, i, psThing->iAcross, TURNING_BOX, TURNING_BOX);
				maacFrames[iThing][i].Draw(&cSheet, &cBox, 0, 0);
			}
		}
		cSheet.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurningPictures::Kill(void)
{
	int32	iThing;
	int32	i;

	for (iThing = 0; iThing < TT_Max; iThing++)
	{
		for (i = 0; i < TURNING_MOST; i++)
		{
			maacFrames[iThing][i].Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a prop turned that way is at a tick: a quarter turn of it is a
// quarter of the way round.  NULL if none of it turns.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CTurningPictures::Get(uint16 uiProp, uint8 uiTurn, int32 iTick)
{
	const STurningThing*	psThing;
	int32					iWay;
	int32					i;

	for (i = 0; i < TT_Max; i++)
	{
		psThing = &gasTurningThings[i];
		if ((psThing->uiProp == uiProp) && mabLoaded[i])
		{
			iWay = (iTick / psThing->iTicks + uiTurn * (psThing->iFrames / PATTERN_TURNS)) % psThing->iFrames;
			return &maacFrames[i][iWay + ((psThing->iTurns > 1) ? uiTurn * psThing->iFrames : 0)];
		}
	}
	return NULL;
}

