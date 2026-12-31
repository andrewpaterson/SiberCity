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
#include "BaseLib/IntegerHelper.h"
#include "SupportLib/ColourARGB32.h"
#include "FootPaths.h"
#include "Props.h"
#include "TableRows.h"
#include "WorkPictures.h"
#include "CityUnits.h"


#define FINE(F)				((int32)((F) * WALK_UNITS))
#define ROPE_WIDTH			2
#define ROPE_HEIGHT			(CITY_LEVELS_MAX * PATTERN_SIZE * FINE_HEIGHT)
#define ROPE_COLOUR			Set32BitColour((uint32)24, (uint32)30, (uint32)34)
#define ROPE_FOOT			FINE(5)			//The top of the motors that they go through, over the cradle's floor.
#define ROPE_COLUMNS		3				//How far to either side of its own a painted rope may be.
#define FRONT_FROM			FINE(2.4)		//From here to the front of a cradle it's in front of whoever's in it,
#define FRONT_SIDE			FINE(6.9)		//and from here to its end.
#define GLINT_EVERY			9				//Whoever's behind glass has a streak of it over them so many pixels apart.


//How the model of a prop that somebody works at is laid out, as it is with its first turn.
struct SWorkModel
{
	uint8		uiKind;			//EOutsiderWork.
	uint16		uiProp;
	int32		iWide;			//Game cells, a prop each.
	int32		iDeep;
	int32		iX;				//Whoever's there, in WALK_UNITS.
	int32		iY;
	int32		iZ;
	ECitySide	eFacing;
};


//A window of one, on its south or its east side, as PaintCity's CanalModels has it.  A crane's south one was painted as a grille.
struct SCabPane
{
	uint8		uiKind;
	ECitySide	eSide;
	int32		iOut;			//Where that side is,
	int32		iFrom;			//and where on it the window is, in WALK_UNITS.
	int32		iTo;
	int32		iLow;
	int32		iHigh;
};


static const SWorkModel	gasModels[] =
{
	//Kind.		Prop.			Wide.	Deep.	Feet or hips.						Facing.
	{OJ_Cradle,	PR_WallCradle,	1,		1,		FINE(4),	FINE(1.5),	FINE(.4),	CS_North},
	{OJ_Crane,	PR_DockCrane,	3,		2,		FINE(7.6),	FINE(8.6),	FINE(6.6),	CS_East},
	{OJ_Barge,	PR_BargeStern,	2,		2,		FINE(11),	FINE(9),	FINE(4.3),	CS_East},
};
static_assert(NUM_ROWS(gasModels) == OJ_Max, "A model for each kind of work.");


static const SCabPane	gasPanes[] =
{
	//Kind.		Side.		Out.		From.		To.			Low.		High.
	{OJ_Crane,	CS_East,	FINE(10),	FINE(6),	FINE(11),	FINE(9.4),	FINE(12.4)},
	{OJ_Barge,	CS_South,	FINE(12.4),	FINE(6.4),	FINE(14),	FINE(7),	FINE(9.6)},
	{OJ_Barge,	CS_East,	FINE(14),	FINE(3.6),	FINE(12.4),	FINE(7),	FINE(9.6)},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkPictures::Init(CPictureStore* pcStore, CPropTable* pcProps)
{
	uint8	uiKind;
	uint8	uiTurn;
	int32	i;

	mpcProps = pcProps;
	for (uiKind = 0; uiKind < OJ_Max; uiKind++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			for (i = 0; i < JP_Max; i++)
			{
				maaasPictures[uiKind][uiTurn][i].cColours.Init();
				maaasPictures[uiKind][uiTurn][i].cDepths.Init();
				maaasPictures[uiKind][uiTurn][i].sCorner.Init(0, 0);
			}
			if (uiKind == OJ_Cradle)
			{
				MakeCradle(pcStore->GetPropPictures(), uiTurn);
			}
			else
			{
				MakePanes(pcStore->GetPropPictures(), uiKind, uiTurn);
			}
		}
	}
	mcRope.Init(ROPE_WIDTH, ROPE_HEIGHT);
	mcRope.Fill(ROPE_COLOUR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkPictures::Kill(void)
{
	int32	i;

	mcRope.Kill();
	for (i = 0; i < OJ_Max * PATTERN_TURNS * JP_Max; i++)
	{
		maaasPictures[i / (PATTERN_TURNS * JP_Max)][i / JP_Max % PATTERN_TURNS][i % JP_Max].cDepths.Kill();
		maaasPictures[i / (PATTERN_TURNS * JP_Max)][i / JP_Max % PATTERN_TURNS][i % JP_Max].cColours.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SWorkPicture* CWorkPictures::Get(uint8 uiKind, uint8 uiTurn, EWorkPicture ePicture) { return &maaasPictures[uiKind][uiTurn][ePicture]; }
CColourPicture* CWorkPictures::GetRope(void) { return &mcRope; }


//////////////////////////////////////////////////////////////////////////
//
// False for a cab that's turned with all its windows away from whoever looks.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkPictures::IsSeenInto(uint8 uiKind, uint8 uiTurn) { return (uiKind == OJ_Cradle) || (Get(uiKind, uiTurn, JP_Panes)->cColours.GetWidth() > 0); }


//////////////////////////////////////////////////////////////////////////
//
// From the prop's corner as it's turned, of a place on its model.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CWorkPictures::Turn(uint8 uiKind, uint8 uiTurn, SInt32Vec3 sModel)
{
	SInt32Vec3	sTurned;
	SInt32Vec2	sHome;

	switch (uiTurn)
	{
	case 1:
		sTurned.Init(FINE(PATTERN_SIZE) - sModel.y, sModel.x, sModel.z);
		break;
	case 2:
		sTurned.Init(FINE(PATTERN_SIZE) - sModel.x, FINE(PATTERN_SIZE) - sModel.y, sModel.z);
		break;
	case 3:
		sTurned.Init(sModel.y, FINE(PATTERN_SIZE) - sModel.x, sModel.z);
		break;
	default:
		sTurned = sModel;
		break;
	}
	sHome = mpcProps->Get(gasModels[uiKind].uiProp)->asHomes[uiTurn];
	sTurned.x -= sHome.x * WALK_UNITS;
	sTurned.y -= sHome.y * WALK_UNITS;
	return sTurned;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SWorkPlace CWorkPictures::GetPlace(uint8 uiKind, uint8 uiTurn)
{
	SWorkPlace	sPlace;

	sPlace.sFeet = Turn(uiKind, uiTurn, SInt32Vec3(gasModels[uiKind].iX, gasModels[uiKind].iY, gasModels[uiKind].iZ));
	sPlace.uiFacing = (uint8)((gasModels[uiKind].eFacing + uiTurn) % CS_Max);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a cradle's rope comes up out of it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CWorkPictures::GetRopeFoot(uint8 uiTurn, int32 iRope) { return Turn(OJ_Cradle, uiTurn, SInt32Vec3((iRope == 0) ? FINE(.8) : FINE(7.2), FINE(1.8), ROPE_FOOT)); }


//////////////////////////////////////////////////////////////////////////
//
// Where a place that's so far from another is from it on the screen.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetScreenOf(SInt32Vec3 sPlace)
{
	return SInt32Vec2((sPlace.x - sPlace.y) * CELL_HALF_WIDTH / FINE(PATTERN_SIZE), (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / FINE(PATTERN_SIZE) - sPlace.z * FINE_HEIGHT / WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// What a pixel of the whole of it is painted, that's so far from its corner: of whichever of its props is nearest there.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CWorkPictures::GetPainted(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn, SInt32Vec2 sPixel)
{
	const SWorkModel*	psModel;
	SPropPicture*		psPicture;
	SInt32Vec3			sCorner;
	SInt32Vec2			sHome;
	SInt32Vec2			sAt;
	ARGB32				sColour;
	int32				iNearest;
	int32				i;

	psModel = &gasModels[uiKind];
	sColour = COLOUR_CLEAR;
	iNearest = INT32_MIN;
	for (i = 0; i < psModel->iWide * psModel->iDeep; i++)
	{
		//The corner of its game cell, turned, is wherever the first's is and as many cells on.
		sCorner = Turn(uiKind, uiTurn, SInt32Vec3(FINE(i % psModel->iWide * PATTERN_SIZE), FINE(i / psModel->iWide * PATTERN_SIZE), 0));
		sCorner.x -= ((uiTurn == 1) || (uiTurn == 2)) ? FINE(PATTERN_SIZE) : 0;
		sCorner.y -= ((uiTurn == 2) || (uiTurn == 3)) ? FINE(PATTERN_SIZE) : 0;
		sHome = mpcProps->Get((uint16)(psModel->uiProp + i))->asHomes[uiTurn];
		sCorner.x += FINE(sHome.x);
		sCorner.y += FINE(sHome.y);
		psPicture = pcPictures->Get(pcPictures->Find((uint16)(psModel->uiProp + i), uiTurn));
		sAt = GetScreenOf(sCorner);
		sAt.Init(sPixel.x - sAt.x - psPicture->sCorner.x, sPixel.y - sAt.y - psPicture->sCorner.y);
		if ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < psPicture->cColours.GetWidth()) && (sAt.y < psPicture->cColours.GetHeight()) && (psPicture->cColours.Get(sAt.x, sAt.y) != COLOUR_CLEAR) && (sCorner.x + sCorner.y > iNearest))
		{
			iNearest = sCorner.x + sCorner.y;
			sColour = psPicture->cColours.Get(sAt.x, sAt.y);
		}
	}
	return sColour;
}


//////////////////////////////////////////////////////////////////////////
//
// Lit from inside, or dark: not a frame.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGlass(ARGB32 sColour)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;

	iRed = Get8BitRedColour(sColour);
	iGreen = Get8BitGreenColour(sColour);
	iBlue = Get8BitBlueColour(sColour);
	return (sColour != COLOUR_CLEAR) && (((iRed > 130) && (iGreen > 75) && (iRed > iBlue + 40)) || (Greater(iRed, Greater(iGreen, iBlue)) < 72));
}


//////////////////////////////////////////////////////////////////////////
//
// One window, if it's on a side that's seen with that turn.  False if none of it is.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkPictures::AddPane(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn, const SCabPane* psPane, SWorkPicture* psDest, bool bAnyColour)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec2	sAt;
	ECitySide	eSide;
	bool		bAny;
	int32		iAcross;
	int32		iAlong;
	int32		iDepth;
	int32		iUp;
	int32		x;
	int32		y;

	eSide = (ECitySide)((psPane->eSide + uiTurn) % CS_Max);
	if ((eSide != CS_South) && (eSide != CS_East))
	{
		return false;
	}
	sFrom = Turn(uiKind, uiTurn, (psPane->eSide == CS_South) ? SInt32Vec3(psPane->iFrom, psPane->iOut, 0) : SInt32Vec3(psPane->iOut, psPane->iFrom, 0));
	sTo = Turn(uiKind, uiTurn, (psPane->eSide == CS_South) ? SInt32Vec3(psPane->iTo, psPane->iOut, 0) : SInt32Vec3(psPane->iOut, psPane->iTo, 0));
	bAny = false;
	for (y = 0; y < psDest->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psDest->cColours.GetWidth(); x++)
		{
			sAt.Init(psDest->sCorner.x + x, psDest->sCorner.y + y);
			iAcross = sAt.x * FINE(PATTERN_SIZE) / CELL_HALF_WIDTH;		//How much further east than south it is.
			iAlong = (eSide == CS_South) ? iAcross + sFrom.y : sFrom.x - iAcross;
			iDepth = iAlong + ((eSide == CS_South) ? sFrom.y : sFrom.x);
			iUp = (iDepth * CELL_HALF_HEIGHT / FINE(PATTERN_SIZE) - sAt.y) * WALK_UNITS / FINE_HEIGHT;
			if ((iUp < psPane->iLow) || (iUp >= psPane->iHigh) || (iAlong < ((eSide == CS_South) ? Lesser(sFrom.x, sTo.x) : Lesser(sFrom.y, sTo.y))) || (iAlong >= ((eSide == CS_South) ? Greater(sFrom.x, sTo.x) : Greater(sFrom.y, sTo.y))))
			{
				continue;
			}
			if ((bAnyColour || IsGlass(GetPainted(pcPictures, uiKind, uiTurn, sAt))) && ((sAt.x + sAt.y * 2 + GLINT_EVERY * 1000) % (2 * GLINT_EVERY) != 0))
			{
				psDest->cColours.Set(x, y, COLOUR_BLACK);
				psDest->cDepths.Set(x, y, (uint16)(iDepth + MOVER_DEPTH_MIDDLE));
				bAny = true;
			}
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// All the windows of a cab.  Where nothing's painted as glass is, as on a guide, all of each window is one.
//
//////////////////////////////////////////////////////////////////////////
void CWorkPictures::MakePanes(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn)
{
	const SWorkModel*	psModel;
	SWorkPicture*		psPicture;
	int32				iSide;
	bool				bAny;
	size				ui;
	int32				iPass;

	psModel = &gasModels[uiKind];
	psPicture = Get(uiKind, uiTurn, JP_Panes);
	iSide = (psModel->iWide + psModel->iDeep) * CELL_HALF_WIDTH;
	psPicture->sCorner.Init(-iSide, -iSide);
	psPicture->cColours.Init(2 * iSide, 2 * iSide);
	psPicture->cDepths.Init(2 * iSide, 2 * iSide);
	bAny = false;
	for (iPass = 0; (iPass < 2) && !bAny; iPass++)
	{
		for (ui = 0; ui < NUM_ROWS(gasPanes); ui++)
		{
			bAny = ((gasPanes[ui].uiKind == uiKind) && AddPane(pcPictures, uiKind, uiTurn, &gasPanes[ui], psPicture, iPass != 0)) || bAny;
		}
	}
	if (!bAny)
	{
		psPicture->cColours.Kill();
		psPicture->cColours.Init();
		psPicture->cDepths.Kill();
		psPicture->cDepths.Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cradle's own picture in two, without the ropes that are painted on it, as they get longer.
//
//////////////////////////////////////////////////////////////////////////
void CWorkPictures::MakeCradle(CPropPictures* pcPictures, uint8 uiTurn)
{
	SPropPicture*	psPicture;
	SWorkPicture*	psPart;
	CDepthPicture	cDepths;
	SInt32Vec3		sFront;
	SInt32Vec2		asRopes[CRADLE_ROPES];
	size			uiPicture;
	bool			bRope;
	bool			bFront;
	int32			iAcross;
	int32			iDepth;
	int32			x;
	int32			y;
	int32			i;

	uiPicture = pcPictures->Find(PR_WallCradle, uiTurn);
	psPicture = pcPictures->Get(uiPicture);
	cDepths.Init();
	pcPictures->DrawDepths(&cDepths, uiPicture);
	for (i = 0; i < CRADLE_ROPES; i++)
	{
		asRopes[i] = GetScreenOf(GetRopeFoot(uiTurn, i));
	}
	for (i = JP_Back; i <= JP_Front; i++)
	{
		psPart = Get(OJ_Cradle, uiTurn, (EWorkPicture)i);
		psPart->sCorner = psPicture->sCorner;
		psPart->cColours.Init(psPicture->cColours.GetWidth(), psPicture->cColours.GetHeight());
		psPart->cDepths.Init(psPicture->cColours.GetWidth(), psPicture->cColours.GetHeight());
	}
	sFront = Turn(OJ_Cradle, uiTurn, SInt32Vec3((uiTurn == CS_West) ? FINE(PATTERN_SIZE) - FRONT_SIDE : FRONT_SIDE, FRONT_FROM, 0));	//Its nearer end.
	for (y = 0; y < psPicture->cColours.GetHeight(); y++)
	{
		for (x = 0; x < psPicture->cColours.GetWidth(); x++)
		{
			bRope = false;
			for (i = 0; i < CRADLE_ROPES; i++)
			{
				bRope = bRope || ((abs(x + psPicture->sCorner.x - asRopes[i].x) <= ROPE_COLUMNS) && (y + psPicture->sCorner.y < asRopes[i].y - ROPE_COLUMNS));
			}
			if (bRope || (psPicture->cColours.Get(x, y) == COLOUR_CLEAR))
			{
				continue;
			}
			iAcross = (x + psPicture->sCorner.x) * FINE(PATTERN_SIZE) / CELL_HALF_WIDTH;
			iDepth = cDepths.Get(x, y) - 1;
			bFront = ((iDepth - iAcross) / 2 >= sFront.y) || ((iDepth + iAcross) / 2 >= sFront.x);		//Its south or east is.
			psPart = Get(OJ_Cradle, uiTurn, bFront ? JP_Front : JP_Back);
			psPart->cColours.Set(x, y, psPicture->cColours.Get(x, y));
			psPart->cDepths.Set(x, y, (uint16)(iDepth + MOVER_DEPTH_MIDDLE));
		}
	}
	cDepths.Kill();
}

