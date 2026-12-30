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
#ifndef __PAINTING_SHEETS_H__
#define __PAINTING_SHEETS_H__
#include "GameParts.h"
#include "PaintedPacks.h"
#include "Sheet.h"
#include "SiberCityLib/PersonPaintings.h"


#define PERSON_SHEETS_FOLDER	PICTURES_FOLDER "People/Painted/"
#define SHEET_HEAD_FRAMES		4			//Standing, lying, bowed, and hanging, which has no neck to be seen.


//How a part's pictures lie on a sheet: how far they go left and up of its joint, and how big they are.
struct SPartCell
{
	const char*	szName;
	int32		iLeft;
	int32		iUp;
	int32		iWide;
	int32		iHigh;
};


//What's been painted of a person or a pack, as one of the game's own files is of it.
struct SPaintingSheet
{
	EPaintedPerson		ePerson;		//PN_None if it's only a pack.
	const SPaintedPack*	psPack;
	int32				iFaces;			//FIGURE_SIDES, or TURNED_FACES of somebody turned (CPersonPaintings).
	const SGamePerson*	apsSides[TURNED_FACES];		//The second half of them are from behind.
};


typedef CListOf<SPaintingSheet>	CPaintingSheets;


extern const SPartCell	gasPartCells[CP_Max];


bool	IsGangMark(const SPaint& sPaint);
int32	GetFaceBright(const CPaintings* pcPaintings, EPaintedPerson ePerson);				//What a face's skin's percentages are of, or 0 if it's what their skin's are.
int32	GetPercent(EPaintedPerson ePerson, ECutPart ePart, const SGamePaint& sPaint, int32 iFace);		//How bright a pixel of skin or hair is, of what's usual for it: on a head, the face's own brightest usual colour.
void	DrawPaintingSheet(CSheet* pcSheet, const SPaintingSheet* psPainting, int32 iFace);	//Initialises it.  The colours are in its left half, and in its right half how near each pixel is, whose it is and its percentage.
bool	SavePaintingSheet(CSheet* pcSheet, const SPaintingSheet* psPainting);
bool	LoadPaintingSheet(SGamePerson* asSides, const char* szFileName);					//One that was saved, without its joints.  False if it can't be read, and it says so.
bool	WritePaintingTables(const CPaintingSheets& cSheets);								//PaintingTables.h and .cpp.


#endif // __PAINTING_SHEETS_H__

