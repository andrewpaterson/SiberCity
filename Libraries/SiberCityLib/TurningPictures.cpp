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
#include "BaseLib/FileUtil.h"
#include "Facades.h"
#include "TurningPictures.h"


struct STurningThing
{
	const char*		szName;
	uint16			uiProp;
	int32			iTicks;		//That each way round is shown for.
};


static const STurningThing	gasTurningThings[TT_Max] =
{
	{"mesh dish",	PR_MeshDish,	9},
	{"bar scanner",	PR_BarScanner,	5},
};


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then nothing turns.
//
//////////////////////////////////////////////////////////////////////////
void CTurningPictures::Init(const char* szDirectory)
{
	CFileUtil		cFileUtil;
	CColourPicture	cSheet;
	CChars			szFileName;
	int32			iThing;
	int32			i;

	for (iThing = 0; iThing < TT_Max; iThing++)
	{
		cSheet.Init();
		mabLoaded[iThing] = false;
		if (szDirectory != NULL)
		{
			GetPaintedFileName(&szFileName, szDirectory, "Turning", gasTurningThings[iThing].szName);
			mabLoaded[iThing] = cFileUtil.Exists(szFileName.Text()) && cSheet.Load(szFileName.Text()) && (cSheet.GetWidth() == TURNING_ACROSS * TURNING_BOX) && (cSheet.GetHeight() == TURNING_FRAMES / TURNING_ACROSS * TURNING_BOX);
			szFileName.Kill();
		}
		for (i = 0; i < TURNING_FRAMES; i++)
		{
			maacFrames[iThing][i].Init(TURNING_BOX, TURNING_BOX);
			if (mabLoaded[iThing])
			{
				maacFrames[iThing][i].Draw(&cSheet, -(i % TURNING_ACROSS) * TURNING_BOX, -(i / TURNING_ACROSS) * TURNING_BOX);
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
		for (i = 0; i < TURNING_FRAMES; i++)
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
	int32	i;

	for (i = 0; i < TT_Max; i++)
	{
		if ((gasTurningThings[i].uiProp == uiProp) && mabLoaded[i])
		{
			return &maacFrames[i][(iTick / gasTurningThings[i].iTicks + uiTurn * (TURNING_FRAMES / PATTERN_TURNS)) % TURNING_FRAMES];
		}
	}
	return NULL;
}

