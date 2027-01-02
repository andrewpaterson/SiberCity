/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PEOPLE_NAMES_H__
#define __PEOPLE_NAMES_H__
#include "BaseLib/Chars.h"


#define ENGLISH_HALVES	25


//Where a name's from, whoever has it.  Half of them are South African: all but the world's.
enum ENameOrigin
{
	NO_World,
	NO_African,				//Zulu, Xhosa, Sotho, Tswana and their neighbours'.
	NO_EnglishAndAfrikaans,
	NO_IndianAndMalay,		//And the Cape's.

	NO_Max,
};


extern const char* const	gaszEnglishHalves[ENGLISH_HALVES];	//The first half of a place's name or a family's.


ENameOrigin	GetNameOrigin(uint32 uiNumber);
const char*	GetGivenName(uint32 uiNumber, uint8 uiBuild);	//EPersonBuild.
void		AppendFamilyName(CChars* pszDest, uint32 uiNumber);
void		AppendHalves(CChars* pszDest, const char* szFirst, const char* szSecond);


#endif // __PEOPLE_NAMES_H__

