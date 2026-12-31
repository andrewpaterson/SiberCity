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
#ifndef __PEOPLE_OUTFITS_H__
#define __PEOPLE_OUTFITS_H__
#include "FigurePicture.h"
#include "Sheet.h"


#define PEOPLE_FOLDER		"scripts/peoplemodels/painted/"

#define OUTFIT_SHEETS		2
#define OUTFITS_ON_SHEET	14


//Someone who's painted standing.  A colour of 0, 0, 0 is none: a middle's is its top's, then.
struct SPaintedOutfit
{
	EFigureBuild	eBuild;
	const char*		szHead;
	const char*		szTop;
	const char*		szMiddle;
	const char*		szLegs;
	const char*		szPack;		//Or NULL.
	SPaint			sTop;
	SPaint			sMiddle;
	SPaint			sHead;
	SPaint			sPack;
};


//Between them they wear one of everything there is.
extern const SPaintedOutfit	gaasOutfits[OUTFIT_SHEETS][OUTFITS_ON_SHEET];
extern const int32		gaiOutfits[OUTFIT_SHEETS];


void	DrawOutfit(CFigurePicture* pcDest, const SPaintedOutfit* psOutfit, bool bBack);		//Standing, and shaded.  Initialises it.
SPaint	GetOutfitColour(const SPaintedOutfit* psOutfit, int32 iPerson, uint8 uiSlot, uint8 uiTag);		//What someone's tag is on a part.  iPerson says which skin and hair they have.
void	FindOutfitPlace(int32* px, int32* py, int32 iOutfit, bool bBack);		//Where a sheet has 0, 0 of its picture.
void	MakeSheetName(CChars* pszDest, int32 iSheet, const char* szEnding);	//Initialises it.
bool	MakeOutfitGuides(int iArguments, char** aszArguments);					//To paint, under a strip of the people there were first.


#endif // __PEOPLE_OUTFITS_H__

