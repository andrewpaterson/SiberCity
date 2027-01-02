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
#include "CityRooms.h"
#include "FinePattern.h"
#include "LiftPictures.h"
#include "PictureStore.h"
#include "TableRows.h"


#define CAR_WALL		1		//How far in from the edge of its game cell a car's walls are, in fine cells,
#define CAR_WALL_IN		2		//and where they end.
#define CAR_FAR			(PATTERN_SIZE - CAR_WALL)
#define CAR_CEILING		(PATTERN_SIZE - 2)	//In its upper level.
#define CAR_RAIL		(FLOOR_SURFACE_Z + 1)


static const uint16	gauiWalls[] = {FK_InsidePartition, FK_InsidePartition, FK_SteelGirder};
static_assert(NUM_ROWS(gauiWalls) == LL_Max, "Walls for each look of car.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLiftPictures::Init(CPictureStore* pcStore, bool bPainted)
{
	SLiftPicture*	psPicture;
	int32			iLook;
	int32			iSide;
	int32			i;

	for (iLook = 0; iLook < LL_Max; iLook++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			for (i = 0; i < LP_Max; i++)
			{
				psPicture = Get((ELiftLook)iLook, (ECitySide)iSide, (ELiftPicture)i);
				psPicture->cColours.Init();
				psPicture->cDepths.Init();
				if ((iLook != LL_Glass) || !IsSeenSide(iSide))
				{
					Make(pcStore, (ELiftLook)iLook, (ECitySide)iSide, (ELiftPicture)i);
				}
			}
		}
		if (bPainted && (GetLiftSheet((ELiftLook)iLook) != NULL) && (pcStore->GetDirectory() != NULL))
		{
			Paint(pcStore->GetDirectory(), (ELiftLook)iLook);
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
	SLiftPicture*	psPicture;
	int32			iLook;
	int32			iSide;
	int32			i;

	for (iLook = 0; iLook < LL_Max; iLook++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			for (i = 0; i < LP_Max; i++)
			{
				psPicture = Get((ELiftLook)iLook, (ECitySide)iSide, (ELiftPicture)i);
				psPicture->cDepths.Kill();
				psPicture->cColours.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SLiftPicture* CLiftPictures::Get(ELiftLook eLook, ECitySide eDoors, ELiftPicture ePicture) { return &maaasPictures[eLook][eDoors][ePicture]; }
ELiftLook GetLiftLook(SRoomCore* psCore) { return psCore->bGlass ? LL_Glass : (psCore->bGoods ? LL_Goods : LL_Car); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetLiftSheet(ELiftLook eLook)
{
	switch (eLook)
	{
	case LL_Car:	return "lift car";
	case LL_Goods:	return "goods lift";
	default:		return NULL;
	}
}
int32 GetLiftCell(ECitySide eDoors, bool bOpen) { return IsSeenSide(eDoors) ? LIFT_CELLS - 1 : (((eDoors == CS_North) ? 0 : 2) + (bOpen ? 1 : 0)); }


//////////////////////////////////////////////////////////////////////////
//
// The inside of each in the colours that it's been painted in, where there's a sheet of them.  The frame stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CLiftPictures::Paint(const char* szDirectory, ELiftLook eLook)
{
	CColourPicture	cSheet;
	CColourPicture*	pcColours;
	CChars			szFileName;
	ARGB32			sColour;
	int32			iCell;
	int32			iSide;
	int32			i;
	int32			x;
	int32			y;

	cSheet.Init();
	GetPaintedFileName(&szFileName, szDirectory, "Insides", GetLiftSheet(eLook));
	if (cSheet.LoadSized(szFileName.Text(), PICTURE_WIDTH * LIFT_CELLS, LIFT_PICTURE_HEIGHT, NULL))
	{
		for (i = 0; i < CS_Max * LP_Frame; i++)
		{
			iSide = i / LP_Frame;
			pcColours = &Get(eLook, (ECitySide)iSide, (ELiftPicture)(i % LP_Frame))->cColours;
			iCell = GetLiftCell((ECitySide)iSide, i % LP_Frame == LP_Open);
			for (y = 0; y < pcColours->GetHeight(); y++)
			{
				for (x = 0; x < pcColours->GetWidth(); x++)
				{
					sColour = cSheet.Get(iCell * PICTURE_WIDTH + x, y);
					if ((sColour != COLOUR_CLEAR) && (pcColours->Get(x, y) != COLOUR_CLEAR))
					{
						pcColours->Set(x, y, sColour);
					}
				}
			}
		}
	}
	szFileName.Kill();
	cSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's behind whoever's in a car, a level of it.  Doors on a side that's seen would be before them, and are only seen with the shaft's own open, when they are too.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarInside(SFinePattern* psPattern, ELiftLook eLook, ECitySide eDoors, bool bUpper, bool bOpen)
{
	static const ECitySide	aeSides[] = {CS_North, CS_West};
	size					ui;

	ClearPattern(psPattern);
	for (ui = 0; ui < NUM_ROWS(aeSides); ui++)
	{
		FillSide(psPattern, aeSides[ui], CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, 0, bUpper ? CAR_CEILING : PATTERN_SIZE, gauiWalls[eLook]);
		if (bUpper)
		{
			FillSide(psPattern, aeSides[ui], CAR_WALL, CAR_FAR, CAR_WALL, CAR_WALL_IN, CAR_CEILING - 1, CAR_CEILING, FK_LitGlassPane);
		}
	}
	if (!IsSeenSide(eDoors))
	{
		FillSide(psPattern, eDoors, 2, 6, CAR_WALL, CAR_WALL_IN, bUpper ? 0 : CAR_RAIL, bUpper ? 3 : PATTERN_SIZE, bOpen ? FK_Air : FK_LiftDoor);
	}
	if (!bUpper)
	{
		FillPattern(psPattern, CAR_WALL, CAR_WALL, 0, CAR_FAR, CAR_FAR, CAR_RAIL, FK_TreadPlate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And in front of them: the edge of its floor and the rim of its roof, which is glass or isn't shown, and a glass one's post at each side.  Its nearest corner's
// only glass, or it would be in front of whoever stands in the middle.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarFrame(SFinePattern* psPattern, ELiftLook eLook, bool bUpper)
{
	static const ECitySide	aeSides[] = {CS_South, CS_East};
	int32					iTop;
	int32					iSide;
	size					ui;

	ClearPattern(psPattern);
	iTop = bUpper ? CAR_CEILING : PATTERN_SIZE;
	if (eLook == LL_Glass)
	{
		FillPattern(psPattern, CAR_WALL, CAR_FAR - 1, 0, CAR_WALL_IN, CAR_FAR, iTop, FK_SteelGirder);
		FillPattern(psPattern, CAR_FAR - 1, CAR_WALL, 0, CAR_FAR, CAR_WALL_IN, iTop, FK_SteelGirder);
	}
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
void CLiftPictures::Make(CPictureStore* pcStore, ELiftLook eLook, ECitySide eDoors, ELiftPicture ePicture)
{
	SLiftPicture*	psPicture;
	SFinePattern	sPattern;
	CColourPicture	cLevel;
	CDepthPicture	cDepths;
	int32			iLevel;
	int32			iDown;
	int32			x;
	int32			y;

	psPicture = Get(eLook, eDoors, ePicture);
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
			MakeCarFrame(&sPattern, eLook, iLevel != 0);
		}
		else
		{
			MakeCarInside(&sPattern, eLook, eDoors, iLevel != 0, ePicture == LP_Open);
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


