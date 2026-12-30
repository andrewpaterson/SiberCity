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

//The ways a vehicle points between the four that people are painted facing: 30 degrees either side of east, and then either side of west, from in front
//and from behind as PERSON_FACES are.  Those either side of south and north are the same in a mirror.
#define TURNED_FACES	4
#define TURNED_NONE		0xff


//A pixel of a painted part.
struct SPaintedPixel
{
	ARGB32	sColour;		//As it was painted, or COLOUR_CLEAR for nothing there.
	uint8	uiTag;			//PT_Skin and PT_Hair have whoever wears it's own colour, PT_Cloth has their top's, and PT_Max has the painted one.
	uint8	uiPercent;		//How bright, of that colour.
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
//
//Whoever's been painted facing the ways between has those on <name> turned.png beside it, laid out in the same way but with TURNED_FACES rows for
//each part.  Under them are two rows of pixels for each of those faces, a pixel for each frame: where the hips are from the feet, and the head
//from the hips (SPaintingJoints), as red, green and blue of 128 more than its iX, iY and iNear.  A frame with no legs isn't painted.
class CPersonPaintings
{
protected:
	CArrayTemplate<SPersonPart>		masParts;
	CArrayTemplate<SPaintedPixel>	masPixels;
	size							mauiFirst[PERSON_PAINTINGS];	//Each one's first part.
	bool							mabRead[PERSON_PAINTINGS];
	CArrayTemplate<SPaintingJoints>	masTurned;							//The joints of those that are painted turned, TURNED_FACES of PAINTING_FRAMES each,
	size							mauiTurned[PERSON_PAINTINGS];		//and where each one's first part is.  Those that aren't have none,
	uint8							mauiTurnedJoints[PERSON_PAINTINGS];	//and PAINTING_NONE here: which of those joints are its own.
	CChars							mszProblems;

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	bool			Find(const SPersonWear* psWear, SPaintedWear* psDest);
	SPersonPart*	Get(uint8 uiPainting, EPaintingPart ePart, uint8 uiFace, uint8 uiFrame);
	void			AddTurned(uint8 uiPainting, CColourPicture* pcSheet);
	bool			IsTurned(const SPaintedWear* psPainted, uint8 uiTurned, uint8 uiLegs, uint8 uiTop, uint8 uiHead);
	bool			HasTurned(uint8 uiPainting, EPaintingPart ePart, uint8 uiTurned, uint8 uiFrame);		//Whether that one part is.  Nothing is facing TURNED_NONE.
	SPersonPart*	GetTurned(uint8 uiPainting, EPaintingPart ePart, uint8 uiTurned, uint8 uiFrame);
	SPaintingJoints*	GetTurnedJoints(uint8 uiPainting, uint8 uiTurned, uint8 uiFrame);
	SPaintedPixel*	GetPixels(SPersonPart* psPart);
	const char*		GetProblems(void);

protected:
	CColourPicture*	GetSheet(CPictureReader* pcReader, uint8 uiPainting);
	void			AddSheet(CColourPicture* pcSheet, int32 iFaces);
	SPersonPart*	GetPart(size uiFirst, EPaintingPart ePart, int32 iFaces, uint8 uiFace, uint8 uiFrame);
	void			AddPart(CColourPicture* pcSheet, const SPaintingCell* psCell, int32 iLeft, int32 iTop);
	uint8			Pick(const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiTop);
};


void			GetPaintingFileName(CChars* pszDest, const char* szDirectory, uint8 uiPainting, bool bTurned = false);
SInt32Vec2		GetPaintingSheetSize(int32 iFaces = PERSON_FACES);
SInt32Vec2		GetTurnedSheetSize(void);
bool			IsPaintedAs(uint8 uiPainting, const SPersonWear* psWear, EPersonSlot eSlot);
SPaintedPixel	GetPaintedPixel(ARGB32 sColour, ARGB32 sHow);


#endif // __PERSON_PAINTINGS_H__
