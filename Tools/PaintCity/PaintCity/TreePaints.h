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
#ifndef __TREE_PAINTS_H__
#define __TREE_PAINTS_H__
#include "Paint.h"


#define TREE_TONES		4		//Of leaves, flowers and bark: the darkest first.
#define TREE_HEALTHS	4		//Those with leaves.
#define TREE_DRAWN		7		//The most colours of wood, or of flowers, that there are in TreeBuilder's drawing.


//Colours are 0xrrggbb.
struct STreeLeaves
{
	uint32	auiTones[TREE_TONES];
	uint32	uiTip;					//The few that catch the light.
};


struct STreeFlowers
{
	uint32		auiDrawn[TREE_DRAWN];	//As GrownPlants.cpp has them.
	STreeLeaves	sPaint;
};


enum ETreeBark
{
	TB_Plain,
	TB_Bars,		//Dark lines across it.
	TB_Furrows,		//Up it.
	TB_Patches,		//Flakes, lighter or darker than what's round them.
};


struct STreeWood
{
	uint32		auiDrawn[TREE_DRAWN];
	uint32		auiBark[TREE_TONES];
	uint32		uiBar;
	float64		afLights[TREE_TONES - 1];	//The lightest of the drawing's, for each tone but the last.
	ETreeBark	eBark;
	int32		iTwig;						//Which tone of it the twigs among the leaves are.
};


enum ETreeLeaf
{
	TL_Pointed,
	TL_Needle,		//A pixel wide.
	TL_Hanging,		//The same, and straight down.
};


//What a tree's painted with.
struct STreePaint
{
	const char*			szTree;						//Its name without its health.
	const STreeWood*	psWood;
	ETreeLeaf			eLeaf;
	int32				iShortest;					//Leaves, in pixels.  The lightest ones are one less.
	int32				iLongest;
	float64				fClump;						//How far across a clump of its leaves is, in pixels.
	bool				bEveryLine;					//Whether there's a line under every clump, and not only where a dark one's over a light one.
	float64				fDrawnLeaves;				//How much of the drawing's own leaves shows inside a clump, from 0.
	const STreeLeaves*	apsLeaves[TREE_HEALTHS];	//Lush, well, thin and dying.
	const STreeFlowers*	apsFlowers[TREE_HEALTHS];	//NULL without any.
};


const STreePaint*	GetTreePaint(const char* szTree);		//NULL if it's to stay as it's drawn.
int32				GetTreeHealth(const char* szProp);		//Which of a paint's leaves it has.  -1 if it's dead.
const char*			GetTreeHealthName(int32 iHealth);		//As it is in a prop's name, with the space before it.
const STreeLeaves*	GetTreeLeaves(const STreePaint* psPaint, int32 iHealth, bool bFlower);
SPaint				GetTreeColour(uint32 uiColour);


#endif // __TREE_PAINTS_H__

