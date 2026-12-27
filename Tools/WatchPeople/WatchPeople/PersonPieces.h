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
#ifndef __PERSON_PIECES_H__
#define __PERSON_PIECES_H__
#include "BaseLib/StdRandom.h"
#include "SiberCityLib/PersonPaintings.h"
#include "PersonStage.h"


#define PIECE_ANY			0xfe	//Whatever they have, in an SPiecesChoice.  PAINTING_NONE is for no pack.
#define PIECES_NUMBERS		4000	//How many numbers are looked through for who wears something.
#define PIECES_MOST_STYLES	4		//How many of what a piece can be worn as are said.


//How somebody's put together: which of their pieces are cut apart and can be somebody else's.
enum EBodyType
{
	BT_Any,				//Not chosen.
	BT_TwoPiece,		//A head, a top and legs.
	BT_Matched,			//A head, and a top and legs that are only worn together.
	BT_OneGarment,		//A head, and something in one from the neck down.
	BT_Towel,			//The same, with nothing else on.
	BT_Armour,			//All one person's.
	BT_Bare,			//A head, and a body with nothing on.  Only whoever's grown.

	BT_Max,
};


//Which pieces someone's to be put together from, each one of gasPersonPaintings.
struct SPiecesChoice
{
	EBodyType	eType;
	uint8		uiBuild;				//EPersonBuild.
	uint8		auiPieces[PP_Max];		//Or PIECE_ANY.  One that the type doesn't have apart isn't looked at.

	void		Init(void);
};


const char*	GetBodyTypeName(EBodyType eType);
EBodyType	GetBodyType(const SPersonWear* psWear);
const char*	GetPieceName(EBodyType eType, EPaintingPart ePart);
bool		IsPieceOf(uint8 uiPainting, EBodyType eType, uint8 uiBuild, EPaintingPart ePart);
void		AppendPiece(CChars* pszDest, uint8 uiPainting, EBodyType eType, EPaintingPart ePart);
uint8		FindPiece(const char* szName);
void		AppendPieces(CChars* pszDest, CPersonPaintings* pcPaintings, const SPersonWear* psWear);

bool		IsPutTogetherAs(CPersonPaintings* pcPaintings, const SPersonWear* psWear, const SPiecesChoice* psChoice);
void		FindPeopleOf(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, CArrayTemplate<SStagePerson>* pasDest);
void		PickAnyone(CRandom* pcRandom, SStagePerson* psPerson);
bool		MakePersonOf(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, SStagePerson* psPerson);


#endif // __PERSON_PIECES_H__

