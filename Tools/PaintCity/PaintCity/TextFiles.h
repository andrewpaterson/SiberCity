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
#ifndef __TEXT_FILES_H__
#define __TEXT_FILES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/JSONDocument.h"


#define CITY_LIBRARY	"Libraries/SiberCityLib/"


bool	ReadText(CChars* pszDest, const char* szFileName);			//Initialises it.  False if it can't be read, and it says so.
bool	ReadJSON(CJSONDocument* pcDest, const char* szFileName);		//It's initialised already.  False if it can't be read, and it says so.
bool	StartLibraryText(CChars* pszDest);							//The same, with the licence that begins every file of the library.
bool	WriteChanged(const char* szFileName, CChars* pszText);		//Leaves the file as it was if it's the same, and says which.  False if it can't be written.


#endif // __TEXT_FILES_H__

