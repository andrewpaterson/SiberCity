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
#include "AreaMarks.h"
#include "CityNumbers.h"
#include "AreaMovers.h"
#include "FineKind.h"
#include "PanePainter.h"
#include "CityUnits.h"


#define MARK_FINE_WIDE	(CELL_HALF_WIDTH / PATTERN_SIZE)	//Pixels that a fine cell of a wall is.
#define SHARD_EDGE		150				//As bright as the edge of a piece of glass is,
#define SHARD_EDGE_ALPHA	225			//and how well it and the rest of the piece are seen.
#define SHARD_ALPHA		105
#define MARK_DEPTH		DEPTH_UNITS		//How far a wall may be from where the shot hit it and still have the hole.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::Init(CCityGrid* pcGrid, const char* szDirectory, CChars* pszProblems)
{
	CChars	szFileName;

	mpcGrid = pcGrid;
	mpcOver = NULL;
	mcSheet.Init();
	mbLoaded = false;
	mbSmashed = false;
	masMarks.Init();
	masCracks.Init();
	if (szDirectory != NULL)
	{
		GetPaintedFileName(&szFileName, szDirectory, "Facades", MARKS_SHEET);
		mbLoaded = mcSheet.LoadSized(szFileName.Text(), MARKS_WIDTH, MARKS_HEIGHT, pszProblems);
		szFileName.Kill();
		MakeSmashed(szDirectory, pszProblems);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's left in a shop's window frame.  There's nothing at all where it's broken out.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::MakeSmashed(const char* szDirectory, CChars* pszProblems)
{
	const SPaneLayout*	psLayout;
	CColourPicture		cPicture;
	CChars				szFileName;
	ARGB32				sColour;
	int32				i;

	cPicture.Init();
	GetPaintedFileName(&szFileName, szDirectory, "Facades", SMASHED_SHEET);
	mbSmashed = cPicture.LoadSized(szFileName.Text(), SMASHED_WIDTH, SMASHED_HEIGHT, pszProblems);
	szFileName.Kill();
	memset(masSmashed, 0, sizeof(masSmashed));
	psLayout = GetPaneLayout(GZ_Shop);
	for (i = 0; mbSmashed && (i < SMASHED_WIDTH * SMASHED_HEIGHT); i++)
	{
		sColour = cPicture.Get(i % SMASHED_WIDTH, i / SMASHED_WIDTH);
		if (sColour != COLOUR_CLEAR)
		{
			masSmashed[(psLayout->aiRows[0] + i / SMASHED_WIDTH) * GLASS_WIDTH + psLayout->aiColumns[0] + i % SMASHED_WIDTH] = SetAlpha(sColour, (GetBrightest(sColour) >= SHARD_EDGE) ? SHARD_EDGE_ALPHA : SHARD_ALPHA);
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there's no picture of it.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CAreaMarks::GetSmashed(void) const { return mbSmashed ? masSmashed : NULL; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::Kill(void)
{
	masCracks.Kill();
	masMarks.Kill();
	mcSheet.Kill();
	mpcOver = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaMarks::NumMarks(void) const { return masMarks.NumElements(); }
SAreaMark* CAreaMarks::GetMark(size uiMark) { return masMarks.Get(uiMark); }
size CAreaMarks::NumCracks(void) const { return masCracks.NumElements(); }
SAreaCrack* CAreaMarks::GetCrack(size uiCrack) { return masCracks.Get(uiCrack); }


//////////////////////////////////////////////////////////////////////////
//
// What a hole in it is like, or MW_None if it's no wall or door.
//
//////////////////////////////////////////////////////////////////////////
EMarkedWall GetMarkedWall(uint16 uiFineKind)
{
	EFineClass	eClass;

	switch (uiFineKind)
	{
	case FK_CorrugatedSteel:
	case FK_RustedCorrugatedSteel:
	case FK_RivetedPlate:
	case FK_SteelGirder:
	case FK_WindowFrame:
	case FK_VentGrille:
	case FK_GuardBooth:
	case FK_Rust:
	case FK_SmogVent:
	case FK_CapsuleShell:
	case FK_PatchedSheet:
	case FK_WorksPanel:
	case FK_InsidePanel:
	case FK_InsideSheet:
	case FK_DoorFrame:
	case FK_InsideNeon:
	case FK_ServiceHatch:
	case FK_ContainerWall:
	case FK_WeldedPlate:
	case FK_OldCapsule:
	case FK_TinRoof:
	case FK_ShackSheet:
	case FK_RustedShackSheet:
	case FK_ShackRoof:
	case FK_ShackRoofAcross:
	case FK_GoodsLiftFrame:
	case FK_SteelStair:
		return MW_Steel;

	case FK_CinderBlock:
	case FK_GlazedTile:
	case FK_InsideTile:
		return MW_Tile;

	default:
		eClass = GetFineKind(uiFineKind)->eClass;
		if ((GetFineKind(uiFineKind)->uiFlags & KIND_SEE_THROUGH) != 0)
		{
			return MW_None;
		}
		return (eClass == FC_Wall) ? MW_Concrete : ((eClass == FC_Door) ? MW_Steel : MW_None);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the side of the fine cell that the shot came from, if we see that side.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::AddMark(Ptr<CCityArea> pArea, const SShotMark* psShot, uint8 uiKind)
{
	SAreaMark	sMark;
	SInt32Vec3	sPlace;
	EMarkedWall	eWall;

	if (!IsSeenSide(psShot->uiSide))
	{
		return;
	}
	eWall = GetMarkedWall(mpcGrid->GetPatternKind(psShot->iFineX, psShot->iFineY, psShot->iFineZ));
	if (eWall == MW_None)
	{
		return;
	}
	sMark.bEast = (psShot->uiSide == CS_East);
	sPlace.Init(psShot->iFineX * WALK_UNITS + (sMark.bEast ? WALK_UNITS : WALK_UNITS / 2), psShot->iFineY * WALK_UNITS + (sMark.bEast ? WALK_UNITS / 2 : WALK_UNITS), psShot->iFineZ * WALK_UNITS + WALK_UNITS / 2);
	sMark.sPlace = GetMoverPlace(pArea, sPlace);
	if ((sMark.sPlace.x < -MARK_SIZE) || (sMark.sPlace.y < -MARK_SIZE) || (sMark.sPlace.x > pArea->GetWidth() + MARK_SIZE) || (sMark.sPlace.y > pArea->GetHeight() + MARK_SIZE))
	{
		return;
	}
	sMark.iDepth = (sPlace.x + sPlace.y) / WALK_UNITS * DEPTH_UNITS + DEPTH_UNITS / 2;
	sMark.uiWall = (uint8)eWall;
	sMark.uiKind = uiKind % MARK_KINDS;
	masMarks.Add(&sMark);
}


//////////////////////////////////////////////////////////////////////////
//
// A window's glass is as far out in its game cell as anything is, and cracks for whoever's on either side of it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::AddCrack(const SShotMark* psShot, uint8 uiKind)
{
	SAreaCrack	sCrack;
	int32		iFineX;
	int32		iFineY;
	int32		iUp;
	int32		iAcross;

	iFineX = psShot->iFineX % PATTERN_SIZE;
	iFineY = psShot->iFineY % PATTERN_SIZE;
	sCrack.uiX = (uint16)(psShot->iFineX / PATTERN_SIZE);
	sCrack.uiY = (uint16)(psShot->iFineY / PATTERN_SIZE);
	iUp = psShot->iFineZ - mpcGrid->GetBase(sCrack.uiX, sCrack.uiY);
	if (iUp < 0)
	{
		return;
	}
	if ((psShot->uiSide == CS_East) || (psShot->uiSide == CS_West))
	{
		sCrack.uiSide = (uint8)((iFineX >= PATTERN_SIZE / 2) ? CS_East : CS_West);
		iAcross = (sCrack.uiSide == CS_East) ? (PATTERN_SIZE - 1 - iFineY) : iFineY;
	}
	else
	{
		sCrack.uiSide = (uint8)((iFineY >= PATTERN_SIZE / 2) ? CS_South : CS_North);
		iAcross = (sCrack.uiSide == CS_South) ? iFineX : (PATTERN_SIZE - 1 - iFineX);
	}
	sCrack.uiStorey = (uint16)(iUp / (PATTERN_SIZE * LEVELS_IN_STOREY));
	sCrack.uiKind = uiKind;
	sCrack.sHit.Init(iAcross * MARK_FINE_WIDE + MARK_FINE_WIDE / 2, GLASS_HEIGHT - iUp % (PATTERN_SIZE * LEVELS_IN_STOREY) * FINE_HEIGHT - FINE_HEIGHT / 2);
	masCracks.Add(&sCrack);
}


//////////////////////////////////////////////////////////////////////////
//
// All that there are now, but for those a long way from the area.  pcOver is what's drawn after them, whoever goes about among that.  It may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaOver* pcOver)
{
	SShotMark*	psShot;
	SInt32Vec2	sMiddle;
	size		ui;
	int32		iFar;
	uint8		uiKind;

	mpcOver = pcOver;
	masMarks.ReInit();
	masCracks.ReInit();
	if (!mbLoaded)
	{
		return;
	}
	sMiddle = pArea->GetMiddle();
	iFar = pArea->GetReach() * PATTERN_SIZE;
	for (ui = 0; ui < pcSimulation->GetBehaviour()->GetShots()->NumMarks(); ui++)
	{
		psShot = pcSimulation->GetBehaviour()->GetShots()->GetMark(ui);
		if ((abs(psShot->iFineX - sMiddle.x * PATTERN_SIZE) > iFar) || (abs(psShot->iFineY - sMiddle.y * PATTERN_SIZE) > iFar))
		{
			continue;
		}
		uiKind = (uint8)(MixNumber((uint32)(psShot->iFineX * 73 + psShot->iFineY * 179 + psShot->iFineZ * 283)) % MARK_KINDS);
		if (psShot->uiGlass != 0)
		{
			AddCrack(psShot, uiKind);
		}
		else
		{
			AddMark(pArea, psShot, uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of a cracked window, so far from where it was hit: COLOUR_CLEAR where it's whole.  There's one painting, which is any of four ways round.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAreaMarks::GetCrackColour(uint8 uiKind, int32 x, int32 y)
{
	x = CRACK_WIDTH / 2 + (((uiKind & 1) != 0) ? -x : x);
	y = CRACK_HEIGHT / 2 + (((uiKind & 2) != 0) ? -y : y);
	if ((x < 0) || (x >= CRACK_WIDTH) || (y < 0) || (y >= CRACK_HEIGHT))
	{
		return COLOUR_CLEAR;
	}
	return mcSheet.Get(x, y + MARK_SIZE * MW_Max);
}


//////////////////////////////////////////////////////////////////////////
//
// Flat on the wall, and only where that's what's seen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::DrawMark(const SAreaRows* psRows, CAreaGlow* pcGlow, const SAreaMark* psMark)
{
	ARGB32	sColour;
	size	uiAt;
	int32	iAlong;
	int32	iDepth;
	int32	i;
	int32	x;
	int32	y;

	for (i = 0; i < MARK_SIZE * MARK_SIZE; i++)
	{
		sColour = mcSheet.Get(psMark->uiKind * MARK_SIZE + i % MARK_SIZE, psMark->uiWall * MARK_SIZE + i / MARK_SIZE);
		iAlong = i % MARK_SIZE - MARK_SIZE / 2;
		x = psMark->sPlace.x + iAlong;
		y = psMark->sPlace.y + i / MARK_SIZE - MARK_SIZE / 2 + ((psMark->bEast ? -iAlong : iAlong) >> 1);
		if ((sColour == COLOUR_CLEAR) || (x < 0) || (x >= psRows->iWidth) || (y < psRows->iTop) || (y >= psRows->iEnd))
		{
			continue;
		}
		uiAt = (size)y * psRows->iWidth + x;
		iDepth = psRows->piDepths[uiAt];
		if (abs(iDepth - psMark->iDepth - (psMark->bEast ? -iAlong : iAlong) * DEPTH_UNITS / MARK_FINE_WIDE) > MARK_DEPTH)
		{
			continue;
		}
		pcGlow->LightPixels(&sColour, &iDepth, x, y, 1);
		psRows->puiColours[uiAt] = GetOrderedColour(sColour, psRows->bBlueFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMarks::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;

	for (ui = 0; ui < masMarks.NumElements(); ui++)
	{
		DrawMark(psRows, pcGlow, masMarks.Get(ui));
	}
	if (mpcOver != NULL)
	{
		mpcOver->DrawRows(psRows, pcGlow);
	}
}

