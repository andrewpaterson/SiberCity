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
#ifndef __CITY_FILE_WRITER_H__
#define __CITY_FILE_WRITER_H__
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "PictureStore.h"


//A city's file (CityFormat.h), that CCityFile reads.
bool	WriteCity(CCityMaker* pcMaker, CPictureStore* pcStore, CCityBehaviour* pcPeople, const char* szFileName);


#endif // __CITY_FILE_WRITER_H__

