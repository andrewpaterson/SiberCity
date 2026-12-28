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
#ifndef __PERSON_FACE_H__
#define __PERSON_FACE_H__
#include "PaintedPeople.h"
#include "PixelWork.h"


#define MOST_FACE_MENDS	12


//A pixel of a face that's put right, and in which shade of its skin: l is its light, m and b are darker, and e's an eye.
struct SFaceMend
{
	int32	x;
	int32	y;
	char	cShade;		//0 after the last.
};


//Where somebody's eyes are, from the head's joint.
struct SFaceEyes
{
	EPaintedPerson	ePerson;
	int32			xNear;
	int32			xFar;
	int32			y;
	bool			bBrow;
	SFaceMend		asMends[MOST_FACE_MENDS];
};


const SFaceEyes*	FindEyes(EPaintedPerson ePerson);								//Theirs, or those of whoever's head they have, or NULL.
SPaint				GetFaceLight(EPaintedPerson ePerson, const CPixels& cHead);		//The commonest bright skin of a face.
SPaint				ShadeFace(const SPaint& sLight, char cShade);
CPixels				MakeNewFace(EPaintedPerson ePerson, const CPixels& cHead);		//With everybody's eyes by one rule: a soft dark pixel each, under a brow.


#endif // __PERSON_FACE_H__

