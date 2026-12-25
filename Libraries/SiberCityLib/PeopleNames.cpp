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
#include "PeopleNames.h"


//From everywhere, as the city's people are.
static const char* const	gaszGivenNames[] =
{
	"Mira", "Tomas", "Ayo", "Jun", "Ines", "Dov", "Priya", "Kaz", "Lena", "Omar",
	"Sun", "Petra", "Idris", "Noor", "Hugo", "Yuki", "Zola", "Marek", "Farah", "Elio",
	"Anya", "Bao", "Celia", "Dmitri", "Esra", "Femi", "Gita", "Hana", "Ivo", "Jamila",
	"Kofi", "Lucia", "Malik", "Nadia", "Otto", "Paz", "Quinn", "Rosa", "Sami", "Tala",
	"Uma", "Viktor", "Wen", "Ximena", "Yusuf", "Zofia", "Arjun", "Bea", "Cato", "Dina",
	"Emil", "Freya", "Goran", "Halima", "Igor", "Jia", "Keiko", "Lars", "Mei", "Nils",
	"Oksana", "Pablo", "Rania", "Stefan", "Tariq", "Ulla", "Vera", "Wanda", "Yara", "Zane",
	"Aiko", "Bruno", "Chidi", "Dalia", "Ezra", "Fumi", "Greta", "Hassan", "Imani", "Joon",
	"Kira", "Leon", "Marta", "Niko", "Olga", "Paolo", "Rin", "Soren", "Tess", "Vikram",
	"Ada", "Ben", "Cleo", "Dariusz", "Eun", "Fatima", "Gus", "Hiro", "Ilse", "Jonas",
};


static const char* const	gaszFamilyNames[] =
{
	"Okafor", "Lindqvist", "Tanaka", "Moreau", "Haddad", "Petrov", "Nguyen", "Castellan", "Osei", "Varga",
	"Kimura", "Rahman", "Dvorak", "Silva", "Mbeki", "Larsen", "Chen", "Ferrante", "Yilmaz", "Novak",
	"Adeyemi", "Bauer", "Cruz", "Demir", "Eriksen", "Farouk", "Gallo", "Hoang", "Ibarra", "Jensen",
	"Kowalski", "Lim", "Mendes", "Nakano", "Olsen", "Pavlov", "Quispe", "Reyes", "Sato", "Toure",
	"Ueda", "Vega", "Walsh", "Xu", "Yamada", "Zhou", "Achebe", "Bergman", "Costa", "Diallo",
	"Ekholm", "Fischer", "Grigore", "Hassani", "Iyer", "Jovanovic", "Khan", "Lopes", "Morita", "Nair",
	"Orlov", "Park", "Rossi", "Santos", "Takeda", "Ulrich", "Voss", "Wojcik", "Yoon", "Zeman",
	"Abara", "Brandt", "Cho", "Duarte", "Endo", "Fontaine", "Gupta", "Horvat", "Ito", "Janssen",
	"Kaya", "Lund", "Marin", "Nwosu", "Ozturk", "Pham", "Ribeiro", "Saito", "Tran", "Urban",
	"Vasquez", "Weiss", "Yang", "Zielinski", "Amari", "Bose", "Cardoso", "Desai", "Eze", "Fujita",
};


//////////////////////////////////////////////////////////////////////////
//
// Any number has one, and a number's is always the same.
//
//////////////////////////////////////////////////////////////////////////
const char* GetGivenName(uint32 uiNumber)
{
	return gaszGivenNames[uiNumber % (sizeof(gaszGivenNames) / sizeof(char*))];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetFamilyName(uint32 uiNumber)
{
	return gaszFamilyNames[uiNumber % (sizeof(gaszFamilyNames) / sizeof(char*))];
}
