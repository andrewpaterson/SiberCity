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
#ifndef __PERSON_PARTS_H__
#define __PERSON_PARTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "ColourPicture.h"
#include "PictureReader.h"
#include "PeopleTables.h"


//A pixel of a part.  What it's of has whoever wears it's own colour.
struct SPartPixel
{
	uint8	uiTag;			//EPersonTag, or PT_Max for nothing there.
	uint8	uiPercent;		//How bright, of that colour.
	uint8	uiNear;			//PERSON_NEAR_MIDDLE, and how much further south and east than its joint.
};


//A part in one of its frames, without what's empty round it.
struct SPersonPart
{
	size	uiFirst;		//Of the pixels.
	uint8	uiWidth;
	uint8	uiHeight;
	int8	iLeft;			//From its joint.
	int8	iTop;
};


//Every part people are put together from, in every frame of every pose: heads, tops, middles, lower legs and packs, for
//each build and from in front and behind.  A style's sheet is <style>.png in the folder People and its slot's in that.
//PeopleTables.h says what's on one, and scripts/peoplemodels makes both.
//
//A part whose sheet can't be read is a plain block of about its size.
class CPersonParts
{
protected:
	CArrayTemplate<SPersonPart>		masParts;
	CArrayTemplate<SPartPixel>		masPixels;
	size							mauiFirst[PS_Max];		//Each slot's first part.
	CChars							mszProblems;

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	SPersonPart*	Get(EPersonSlot eSlot, uint8 uiStyle, uint8 uiBuild, uint8 uiFace, uint8 uiFrame);
	SPartPixel*		GetPixels(SPersonPart* psPart);
	size			NumParts(void) const;
	const char*		GetProblems(void);

protected:
	CColourPicture*	GetSheet(CPictureReader* pcReader, size uiSheet, const SPersonSlot* psSlot);
	void			AddPart(CColourPicture* pcSheet, EPersonSlot eSlot, int32 iRow, int32 iFrame);
	void			AddPlainPart(EPersonSlot eSlot);
};


void		GetPartFileName(CChars* pszDest, const char* szDirectory, EPersonSlot eSlot, uint8 uiStyle);
SPartPixel	GetPartPixel(ARGB32 sColour, ARGB32 sNear);
void		StartPersonPart(SPersonPart* psDest, CInt32Rect* pcDrawn, CColourPicture* pcSheet, CInt32Rect* pcCell, int32 iJointX, int32 iJointY, size uiFirst);


#endif // __PERSON_PARTS_H__
