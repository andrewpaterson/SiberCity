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
#include "WindowGlass.h"


//Where each style's own window was painted.  It isn't quite where its fine cells are.
static const SGlassBox	gasStyleBoxes[BS_Max] =
{
	{0,		36,		35,		54},	//Concrete slab.
	{0,		0,		35,		84},	//Glass tower.
	{8,		33,		32,		60},	//Rusted sheet.
	{10,	36,		30,		54},	//Riveted panels.
	{7,		30,		33,		59},	//Panel block.
	{0,		36,		35,		54},	//Glazed tile.
	{5,		18,		35,		36},	//Sheet steel.
	{6,		18,		35,		42},	//Armoured hall.
	{9,		33,		31,		56},	//Capsule shell.
	{0,		36,		35,		54},	//Ribbed concrete.
	{7,		33,		33,		56},	//Patched sheet.
	{0,		0,		35,		84},	//Works panels.
	{7,		33,		33,		56},	//Container wall.
	{7,		33,		34,		56},	//Welded plate.
	{7,		33,		33,		56},	//Old capsule.
};


//The other windows are painted alike in every style.
static const SGlassBox	gsSmallBox = {15, 30, 25, 42};
static const SGlassBox	gasPairBoxes[GLASS_BOXES] = {{5, 36, 15, 54}, {25, 36, 35, 54}};
static const SGlassBox	gsTallBox = {15, 18, 25, 78};
static const SGlassBox	gsShopBox = {5, 36, 35, 72};


//////////////////////////////////////////////////////////////////////////
//
// Whether only the inside of a wall on a side of a game cell is ever seen.
//
//////////////////////////////////////////////////////////////////////////
bool IsFarSide(ECitySide eSide) { return (eSide == CS_North) || (eSide == CS_West); }


//////////////////////////////////////////////////////////////////////////
//
// None.
//
//////////////////////////////////////////////////////////////////////////
void SGlazing::Init(void)
{
	memset(this, 0, sizeof(SGlazing));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SWallGlass::Init(void)
{
	int32	i;

	for (i = 0; i < CS_Max; i++)
	{
		asGlazing[i].Init();
	}
	asPixels.Init();
}
void SWallGlass::Kill(void) { asPixels.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel of the level is glass.
//
//////////////////////////////////////////////////////////////////////////
bool SGlazing::IsGlass(int32 iAcross, int32 iDown) const
{
	const SGlassBox*	psBox;
	int32				i;

	iDown += uiFirst;
	for (i = 0; i < uiBoxes; i++)
	{
		psBox = &asBoxes[i];
		if ((iAcross >= psBox->uiLeft) && (iAcross < psBox->uiRight) && (iDown >= psBox->uiTop) && (iDown < psBox->uiEnd))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBox(SGlazing* psDest, EGlazing eGlazing, const SGlassBox* psBox)
{
	psDest->eGlazing = eGlazing;
	psDest->asBoxes[psDest->uiBoxes] = *psBox;
	psDest->uiBoxes++;
}


//////////////////////////////////////////////////////////////////////////
//
// A style's own window.
//
//////////////////////////////////////////////////////////////////////////
static void AddStyleBox(SGlazing* psDest, uint8 uiStyle)
{
	EGlazing	eGlazing;

	switch (gasBuildingStyles[uiStyle].eWindow)
	{
	case WS_Ribbon:		eGlazing = GZ_Band;		break;
	case WS_Curtain:	eGlazing = (gasBuildingStyles[uiStyle].uiGlass == FK_WiredGlass) ? GZ_Works : GZ_Office;	break;
	case WS_None:		return;
	default:			eGlazing = GZ_Small;	break;
	}
	AddBox(psDest, eGlazing, &gasStyleBoxes[uiStyle]);
}


//////////////////////////////////////////////////////////////////////////
//
// What a level of a storey has: GZ_None if there's nothing to see through.  A shop's shutter is over its glass, so it has some
// whether it's down or not.  A wall of glass is the same whatever a building's layout has on it, but for a fan's panel.
//
//////////////////////////////////////////////////////////////////////////
void FindGlazing(SGlazing* psDest, uint8 uiStyle, EWallOpening eOpening, EWallFront eFront, bool bUpper)
{
	psDest->Init();
	if ((eOpening != WO_Shop) && (eOpening != WO_Window))
	{
		return;
	}
	if (eOpening == WO_Shop)
	{
		AddBox(psDest, GZ_Shop, &gsShopBox);
	}
	else if ((gasBuildingStyles[uiStyle].eWindow == WS_Curtain) && ((eFront != WF_Fan) || !CanHaveFan(&gasBuildingStyles[uiStyle])))
	{
		AddStyleBox(psDest, uiStyle);
	}
	else
	{
		switch (eFront)
		{
		case WF_Dark:
		case WF_Lit:
		case WF_Blind:
			AddStyleBox(psDest, uiStyle);
			break;
		case WF_Small:
		case WF_SmallLit:
			AddBox(psDest, GZ_Small, &gsSmallBox);
			break;
		case WF_Pair:
		case WF_PairLit:
			AddBox(psDest, GZ_Small, &gasPairBoxes[0]);
			AddBox(psDest, GZ_Small, &gasPairBoxes[1]);
			break;
		case WF_Tall:
		case WF_TallLit:
			AddBox(psDest, GZ_Tall, &gsTallBox);
			break;
		default:
			break;
		}
	}
	psDest->uiStyle = uiStyle;
	psDest->bLit = IsLitFront((uint8)eFront);
	psDest->bBlind = (eFront == WF_Blind) && (eOpening == WO_Window);
	psDest->uiFirst = bUpper ? 0 : GLASS_HEIGHT / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The glass in a saw-toothed roof, from a side's fine cells as GetFacadeKinds has them.  It isn't painted, so it's where its cells are.  False if
// the side isn't one of those.
//
//////////////////////////////////////////////////////////////////////////
bool FindRoofGlazing(SGlazing* psDest, const uint16* puiKinds)
{
	SGlassBox	sBox;
	int32		iLeft;
	int32		iRight;
	int32		i;
	int32		z;

	psDest->Init();
	iLeft = (puiKinds[ROOF_GLASS_Z * PATTERN_SIZE] == FK_WiredGlass) ? 0 : 1;
	iRight = (puiKinds[ROOF_GLASS_Z * PATTERN_SIZE + PATTERN_SIZE - 1] == FK_WiredGlass) ? PATTERN_SIZE : (PATTERN_SIZE - 1);
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (i = iLeft; i < iRight; i++)
		{
			if ((puiKinds[z * PATTERN_SIZE + i] == FK_WiredGlass) != ((z >= ROOF_GLASS_Z) && (z < ROOF_GLASS_END)))
			{
				return false;
			}
		}
	}
	if (puiKinds[(PATTERN_SIZE - 1) * PATTERN_SIZE + iLeft] != FK_Air)
	{
		return false;
	}
	sBox.uiLeft = (uint8)(iLeft * GLASS_WIDTH / PATTERN_SIZE);
	sBox.uiRight = (uint8)(iRight * GLASS_WIDTH / PATTERN_SIZE);
	sBox.uiTop = (uint8)((PATTERN_SIZE - ROOF_GLASS_END) * GLASS_HEIGHT / 2 / PATTERN_SIZE);
	sBox.uiEnd = (uint8)((PATTERN_SIZE - ROOF_GLASS_Z) * GLASS_HEIGHT / 2 / PATTERN_SIZE);
	AddBox(psDest, GZ_Roof, &sBox);
	psDest->uiStyle = BS_WorksPanels;
	return true;
}

