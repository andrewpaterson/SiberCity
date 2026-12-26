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
#ifndef __PERSON_PAINTINGS_H__
#define __PERSON_PAINTINGS_H__
#include "PaintingTables.h"
#include "PersonParts.h"
#include "PersonWear.h"


#define PAINTING_NONE	0xff


//A pixel of a painted part.
struct SPaintedPixel
{
	ARGB32	sColour;		//As it was painted, or COLOUR_CLEAR for nothing there.
	uint8	uiTag;			//PT_Skin and PT_Hair have whoever wears it's own colour, and PT_Max has the painted one.
	uint8	uiPercent;		//How bright, of their own colour.
	uint8	uiNear;			//As SPartPixel's.
};


//Whose painted parts someone is put together from, each one of gasPersonPaintings.
struct SPaintedWear
{
	uint8	auiPaintings[PP_Max];	//The pack may be PAINTING_NONE.
};


//People as they were painted, cut into parts that go together with one another's: a head, a top with its arms, legs with
//what's on the feet, and a pack.  Each has a frame for each pose, from in front and behind, and is hung from the same
//joints as the parts that are modelled (CPersonParts).  A sheet is <name>.png in Painted in the folder People.
//PaintingTables.h says what's on one, and scripts/peoplepainted makes both.
class CPersonPaintings
{
protected:
	CArrayTemplate<SPersonPart>		masParts;
	CArrayTemplate<SPaintedPixel>	masPixels;
	size							mauiFirst[PERSON_PAINTINGS];	//Each one's first part.
	bool							mabRead[PERSON_PAINTINGS];
	CChars							mszProblems;

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	bool			Find(const SPersonWear* psWear, SPaintedWear* psDest);
	SPersonPart*	Get(uint8 uiPainting, EPaintingPart ePart, uint8 uiFace, uint8 uiFrame);
	SPaintedPixel*	GetPixels(SPersonPart* psPart);
	const char*		GetProblems(void);

protected:
	bool			LoadSheet(CColourPicture* pcSheet, const char* szDirectory, uint8 uiPainting);
	void			AddSheet(CColourPicture* pcSheet);
	void			AddPart(CColourPicture* pcSheet, const SPaintingCell* psCell, int32 iLeft, int32 iTop);
	uint8			Pick(const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiTop);
};


void			GetPaintingFileName(CChars* pszDest, const char* szDirectory, uint8 uiPainting);
SInt32Vec2		GetPaintingSheetSize(void);
bool			IsPaintedAs(uint8 uiPainting, const SPersonWear* psWear, EPersonSlot eSlot);
SPaintedPixel	GetPaintedPixel(ARGB32 sColour, ARGB32 sHow);


#endif // __PERSON_PAINTINGS_H__
