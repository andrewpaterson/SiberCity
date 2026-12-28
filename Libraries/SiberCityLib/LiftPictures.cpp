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
#include "BuildingPatterns.h"
#include "FinePattern.h"
#include "LiftPictures.h"
#include "PictureStore.h"
#include "TableRows.h"


#define CAR_WALL		1		//How far in from the edge of its game cell a car's walls are, in fine cells,
#define CAR_WALL_IN		2		//and where they end.
#define CAR_FAR			(PATTERN_SIZE - CAR_WALL)
#define CAR_CEILING		(PATTERN_SIZE - 2)	//In its upper level.
#define CAR_RAIL		(FLOOR_SURFACE_Z + 1)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLiftPictures::Init(CPictureStore* pcStore)
{
	int32	iSide;
	int32	i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		for (i = 0; i < LP_Max; i++)
		{
			maasPictures[iSide][i].cColours.Init();
			maasPictures[iSide][i].cDepths.Init();
			if ((iSide == CS_North) || (iSide == CS_West))
			{
				Make(pcStore, (ECitySide)iSide, (ELiftPicture)i);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLiftPictures::Kill(void)
{
	int32	iSide;
	int32	i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		for (i = 0; i < LP_Max; i++)
		{
			maasPictures[iSide][i].cDepths.Kill();
			maasPictures[iSide][i].cColours.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SLiftPicture* CLiftPictures::Get(ECitySide eDoors, ELiftPicture ePicture) { return &maasPictures[eDoors][ePicture]; }


//////////////////////////////////////////////////////////////////////////
//
// What's behind whoever's in a car, a level of it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarInside(SFinePattern* psPattern, ECitySide eDoors, bool bUpper, bool bOpen)
{
	static const ECitySide	aeSides[] = {CS_North, CS_West};
	size					ui;

	ClearPattern(psPattern);
	for (ui = 0; ui < NUM_ROWS(aeSides); ui++)
	{
		FillSide(psPattern, aeSides[ui], CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, 0, bUpper ? CAR_CEILING : PATTERN_SIZE, FK_InsidePartition);
		if (bUpper)
		{
			FillSide(psPattern, aeSides[ui], CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, CAR_CEILING - 1, CAR_CEILING, FK_LitGlassPane);
		}
	}
	FillSide(psPattern, eDoors, 2, 6, CAR_WALL, CAR_WALL_IN, bUpper ? 0 : CAR_RAIL, bUpper ? 3 : PATTERN_SIZE, bOpen ? FK_Air : FK_LiftDoor);
	if (!bUpper)
	{
		FillPattern(psPattern, CAR_WALL, CAR_WALL, 0, CAR_FAR, CAR_FAR, CAR_RAIL, FK_TreadPlate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And in front of them: the edge of its floor, a post at each side and the rim of its glass roof.  Its nearest corner's only glass, or it would be in
// front of whoever stands in the middle.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarFrame(SFinePattern* psPattern, bool bUpper)
{
	static const ECitySide	aeSides[] = {CS_South, CS_East};
	int32					iTop;
	int32					iSide;
	size					ui;

	ClearPattern(psPattern);
	iTop = bUpper ? CAR_CEILING : PATTERN_SIZE;
	FillPattern(psPattern, CAR_WALL, CAR_FAR - 1, 0, CAR_WALL_IN, CAR_FAR, iTop, FK_SteelGirder);
	FillPattern(psPattern, CAR_FAR - 1, CAR_WALL, 0, CAR_FAR, CAR_WALL_IN, iTop, FK_SteelGirder);
	for (ui = 0; !bUpper && (ui < NUM_ROWS(aeSides)); ui++)
	{
		FillSide(psPattern, aeSides[ui], CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, 0, CAR_RAIL, FK_SteelGirder);
	}
	for (iSide = 0; bUpper && (iSide < CS_Max); iSide++)
	{
		FillSide(psPattern, (ECitySide)iSide, CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, CAR_CEILING, CAR_CEILING + 1, FK_SteelGirder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both of its levels, the upper over the lower.
//
//////////////////////////////////////////////////////////////////////////
void CLiftPictures::Make(CPictureStore* pcStore, ECitySide eDoors, ELiftPicture ePicture)
{
	SLiftPicture*	psPicture;
	SFinePattern	sPattern;
	CColourPicture	cLevel;
	CDepthPicture	cDepths;
	int32			iLevel;
	int32			iDown;
	int32			x;
	int32			y;

	psPicture = &maasPictures[eDoors][ePicture];
	psPicture->cColours.Kill();
	psPicture->cColours.Init(PICTURE_WIDTH, LIFT_PICTURE_HEIGHT);
	psPicture->cDepths.Kill();
	psPicture->cDepths.Init(PICTURE_WIDTH, LIFT_PICTURE_HEIGHT);
	cLevel.Init();
	cDepths.Init();
	for (iLevel = 0; iLevel < LEVELS_IN_STOREY; iLevel++)
	{
		if (ePicture == LP_Frame)
		{
			MakeCarFrame(&sPattern, iLevel != 0);
		}
		else
		{
			MakeCarInside(&sPattern, eDoors, iLevel != 0, ePicture == LP_Open);
		}
		pcStore->DrawPattern(&cLevel, &cDepths, &sPattern);
		iDown = (LEVELS_IN_STOREY - 1 - iLevel) * PATTERN_SIZE * FINE_HEIGHT;
		for (y = 0; y < cLevel.GetHeight(); y++)
		{
			for (x = 0; x < cLevel.GetWidth(); x++)
			{
				if (cLevel.Get(x, y) != COLOUR_CLEAR)
				{
					psPicture->cColours.Set(x, y + iDown, cLevel.Get(x, y));
					psPicture->cDepths.Set(x, y + iDown, (uint16)(cDepths.Get(x, y) + MOVER_DEPTH_MIDDLE));
				}
			}
		}
	}
	cDepths.Kill();
	cLevel.Kill();
}


