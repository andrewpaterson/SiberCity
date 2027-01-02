/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/HashOf.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/StringHelper.h"
#include "CityChance.h"
#include "CityNames.h"
#include "TableRows.h"


#define CITY_NAMES_SEED		8191	//So that a city's name isn't picked by the same numbers as its streets.


#define PICK_NAME(RANDOM, TABLE)	PickName(RANDOM, TABLE, NUM_ROWS(TABLE))


typedef void (*CityNamer)(CChars* pszDest, CRandom* pcRandom);


struct SCityNamer
{
	CityNamer	Append;
	int32		iWeight;	//Of 100.
};


//South African cities are mostly named after people: governors, settlers, Voortrekkers and royalty.
static const char* const	gaszEnglish[] =
{
	"Harding", "Albert", "Alfred", "Arthur", "Ashby", "Barclay", "Clifford", "Cradley", "Durnford", "Edmund",
	"Frere", "Gordon", "Granville", "Hartley", "Hobson", "Kimber", "Lansdowne", "Milner", "Napier", "Osborne",
	"Percival", "Prince", "Ralston", "Selborne", "Somerset", "Stanford", "Victor", "Wellesley", "Winton",
};


static const char* const	gaszAfrikaans[] =
{
	"Adriaan", "Cornelis", "Dirk", "Frans", "Gerrit", "Hendrik", "Jakob", "Joubert", "Klaas", "Lourens", "Maritz", "Marten",
	"Pieter", "Retief", "Rusten", "Steyn", "Viljoen", "Willem", "Vrede", "Bloem", "Mooi", "Spring", "Kroon",
};


static const char* const	gaszSurnames[] = { "Viljoen", "Steyn", "Joubert", "Maritz", "Cilliers", "Marais", "Naude", "Retief", "Lourens", "Fourie" };


//Towns in Britain and the Netherlands, and a few more governors.
static const char* const	gaszBorrowed[] =
{
	"Harwick", "Ashbourne", "Carnforth", "Lanark", "Kelso", "Penrith", "Ludlow", "Hexham", "Montrose", "Dunbar",
	"Tiverton", "Bideford", "Whitby", "Ripon", "Selkirk", "Launceston", "Alnwick", "Kendal", "Deventer", "Zwolle",
	"Breda", "Arnhem", "Leiden", "Tilburg", "Zutphen", "Selborne", "Lansdowne", "Milner", "Grenfell", "Chelmsford",
};


//Any of the first with any of the second could be a town.
static const char* const	gaszFirstHalves[] =
{
	"Alder", "Black", "Brad", "Brook", "Cald", "Clay", "Crom", "Dun", "Fair", "Green", "Hart", "Hather", "Kings",
	"Lang", "Mar", "Mill", "Nor", "Pem", "Rad", "Rock", "Stan", "Thorn", "Wake", "Whit", "Win",
};
static const char* const	gaszSecondHalves[] = { "ley", "combe", "well", "bury", "worth", "field" };


//What the land's like, and what's there.
static const char* const	gaszDescribing[] = { "Wit", "Rooi", "Groot", "Klein", "Swart", "Blou", "Diep", "Lang", "Bron", "Hart" };
static const char* const	gaszLandEndings[] = { "spruit", "bank", "poort", "kloof", "rivier", "fontein", "vlei", "kop", "berg", "water", "rus" };
static const char* const	gaszLand[] = { "Diamond", "Copper", "Silver", "Eland", "Kudu", "Aloe", "Protea", "Table", "Lion", "Heron", "Coral" };


//That a company or a government built.
static const char* const	gaszModern[] =
{
	"Carbonburg", "Ferroburg", "Cobaltburg", "Platinaburg", "Vandermerwepark", "Vanderwaltpark", "Vanderlindepark", "Vanrooyenpark",
	"Legion", "Meridian", "Tertia", "Aurelia", "Eendrag", "Nuwehoop",
};


//Zulu and Xhosa, and then Sotho and Tswana.  They're whole words, and not put together from parts, as those wouldn't mean anything.
static const char* const	gaszAfrican[] =
{
	"Ehlathini", "Etsheni", "Enkanyezini", "Esihlabathini", "Ebhubesini", "Engweni", "Esihlahleni",		//At the forest, stone, star, sand, lion, leopard and tree.
	"KwaSipho", "KwaBongani", "KwaLunga", "KwaZodwa", "KwaNomsa", "KwaVusi",							//Somebody's place.
	"Thabeng", "Tshiping", "Letsatsing", "Naleding", "Lefikeng", "Metsing", "Phiring",					//At the mountain, iron, sun, star, rock, water and hyena.
};


//Real places that the rest could make.  No city here has the name of one.
static const char* const	gaszReal[] =
{
	"Pietersburg", "Springfontein", "Bloemfontein", "Kroonstad", "Rustenburg", "Hendriksdal", "Vredefort", "Vrededorp", "Steynsburg",
	"Witbank", "Witrivier", "Grootfontein", "Rooiberg", "Kleinfontein", "Swartberg", "Witfontein", "Swartkop", "Grootvlei", "Witpoort",
	"Hartbank", "Langkloof", "Diepkloof", "Kleinrivier", "Grootrivier", "Witkop", "Witberg", "Langberg", "Swartfontein", "Grootkop", "Bronberg",
	"Langfontein", "Diepfontein", "Rooikop", "Rooifontein", "Rooivlei", "Harrismith",
	"Port Alfred", "Port Edward", "Port Arthur", "Port St Johns", "Cape Town", "Fort Napier", "Somerset East", "Somerset West",
	"Table Bay", "Eland Bay", "Prince Albert", "Prince Alfred", "Lady Grey", "Lady Frere", "Piet Retief",
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static const char* PickName(CRandom* pcRandom, const char* const* paszNames, size uiNames) { return paszNames[pcRandom->Next(0, (int32)uiNames - 1)]; }
static bool IsChance(CRandom* pcRandom, int32 iOf100) { return pcRandom->Next(0, 99) < iOf100; }


//////////////////////////////////////////////////////////////////////////
//
// With an s, unless there's one.
//
//////////////////////////////////////////////////////////////////////////
static void AppendOwner(CChars* pszDest, const char* szOwner)
{
	pszDest->Append(szOwner);
	if (!pszDest->EndsWith('s'))
	{
		pszDest->Append("s");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As Worcester and Kimberley are.  A letter that both halves have where they meet is there once.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPlainTown(CChars* pszDest, CRandom* pcRandom)
{
	const char*	szSecond;

	if (IsChance(pcRandom, 60))
	{
		pszDest->Append(PICK_NAME(pcRandom, gaszBorrowed));
		return;
	}
	pszDest->Append(PICK_NAME(pcRandom, gaszFirstHalves));
	szSecond = PICK_NAME(pcRandom, gaszSecondHalves);
	pszDest->Append(pszDest->EndsWith(szSecond[0]) ? &szSecond[1] : szSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// As Grahamstown is.
//
//////////////////////////////////////////////////////////////////////////
static void AppendEnglishTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszOwned[] = { "town", "town", "burg" };
	static const char* const	aszJoined[] = { "ville", "dale", "ford" };
	CChars						szName;

	szName.Init(PICK_NAME(pcRandom, gaszEnglish));
	if (IsChance(pcRandom, 80) || szName.EndsWith("ford") || szName.EndsWith("ville"))		//There's no Cliffordford.
	{
		AppendOwner(pszDest, szName.Text());
		pszDest->Append(PICK_NAME(pcRandom, aszOwned));
	}
	else
	{
		pszDest->Append(&szName);
		pszDest->Append(PICK_NAME(pcRandom, aszJoined));
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As Johannesburg and Bloemfontein are.  What isn't a person has no s, nor has what's easily said without one.
//
//////////////////////////////////////////////////////////////////////////
static void AppendAfrikaansTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszEndings[] = { "burg", "burg", "burg", "dorp", "dorp", "fontein", "stad" };
	CChars						szName;

	szName.Init(PICK_NAME(pcRandom, gaszAfrikaans));
	if (szName.EndsWith('e') || szName.EndsWith('n') || szName.Equals("Bloem") || szName.Equals("Mooi") || szName.Equals("Spring"))
	{
		pszDest->Append(&szName);
	}
	else
	{
		AppendOwner(pszDest, szName.Text());
	}
	pszDest->Append(PICK_NAME(pcRandom, aszEndings));
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As Witbank and Nelspruit are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendLandTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszEndings[] = { "spruit", "poort", "kloof", "rus", "dorp" };
	const char*					szOwner;
	const char*					szEnding;

	if (IsChance(pcRandom, 50))
	{
		pszDest->Append(PICK_NAME(pcRandom, gaszDescribing));
		pszDest->Append(PICK_NAME(pcRandom, gaszLandEndings));
		return;
	}
	szOwner = PICK_NAME(pcRandom, gaszSurnames);
	szEnding = PICK_NAME(pcRandom, aszEndings);
	if (szEnding[0] == 's')
	{
		pszDest->Append(szOwner);
	}
	else
	{
		AppendOwner(pszDest, szOwner);
	}
	pszDest->Append(szEnding);
}


//////////////////////////////////////////////////////////////////////////
//
// As Mahikeng and KwaDukuza are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendAfricanTown(CChars* pszDest, CRandom* pcRandom)
{
	pszDest->Append(PICK_NAME(pcRandom, gaszAfrican));
}


//////////////////////////////////////////////////////////////////////////
//
// As King William's Town, Prince Albert, Lady Grey and Port St Johns are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendRoyalTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszKings[] = { "Edmund", "Arthur", "Frederick", "Leopold", "Ernest", "Henry" };
	static const char* const	aszQueens[] = { "Adelaide", "Charlotte", "Augusta", "Beatrice", "Louisa", "Helena" };
	static const char* const	aszSaints[] = { "Clair", "Mark", "Anne", "David", "Andrew", "Hilda", "Martin", "Agnes" };
	int32						iChance;

	iChance = pcRandom->Next(0, 99);
	if (iChance < 25)
	{
		pszDest->Append("King ")->Append(PICK_NAME(pcRandom, aszKings))->Append("'s Town");
	}
	else if (iChance < 45)
	{
		pszDest->Append("Queen ")->Append(PICK_NAME(pcRandom, aszQueens));
	}
	else if (iChance < 60)
	{
		pszDest->Append("Prince ")->Append(PICK_NAME(pcRandom, aszKings));
	}
	else if (iChance < 80)
	{
		pszDest->Append("Lady ")->Append(PICK_NAME(pcRandom, gaszEnglish));
	}
	else
	{
		pszDest->Append("Port St ")->Append(PICK_NAME(pcRandom, aszSaints));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As Beaufort West is.
//
//////////////////////////////////////////////////////////////////////////
static void AppendTownAndSide(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszSides[] = { " West", " West", " East", " North" };

	pszDest->Append(PICK_NAME(pcRandom, gaszEnglish));
	pszDest->Append(PICK_NAME(pcRandom, aszSides));
}


//////////////////////////////////////////////////////////////////////////
//
// As Port Elizabeth and Fort Beaufort are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPortTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszBefore[] = { "Port ", "Port ", "Fort " };

	pszDest->Append(PICK_NAME(pcRandom, aszBefore));
	pszDest->Append(PICK_NAME(pcRandom, gaszEnglish));
}


//////////////////////////////////////////////////////////////////////////
//
// As Pietermaritzburg and Harrismith are, which are both of somebody's names in one word.
//
//////////////////////////////////////////////////////////////////////////
static void AppendFusedTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszAfrikaans[] = { "Dirk", "Jakob", "Hendrik", "Willem", "Gerrit", "Marten" };
	static const char* const	aszEnglish[] = { "Harri", "Willi", "Henri" };
	static const char* const	aszEndings[] = { "smith", "stone", "field", "worth" };
	CChars						szSurname;

	if (IsChance(pcRandom, 60))
	{
		pszDest->Append(PICK_NAME(pcRandom, aszAfrikaans));
		szSurname.Init(PICK_NAME(pcRandom, gaszSurnames));
		szSurname.LowerCase();
		pszDest->Append(&szSurname)->Append("burg");
		szSurname.Kill();
	}
	else
	{
		pszDest->Append(PICK_NAME(pcRandom, aszEnglish));
		pszDest->Append(PICK_NAME(pcRandom, aszEndings));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As Louis Trichardt and Graaff-Reinet are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendFullName(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszGiven[] = { "Dirk ", "Gerrit ", "Louis ", "Andries ", "Koos ", "Frans " };
	int32						iFirst;
	int32						iSecond;

	if (IsChance(pcRandom, 50))
	{
		pszDest->Append(PICK_NAME(pcRandom, aszGiven));
		pszDest->Append(PICK_NAME(pcRandom, gaszSurnames));
		return;
	}
	iFirst = pcRandom->Next(0, (int32)NUM_ROWS(gaszSurnames) - 1);
	iSecond = pcRandom->Next(0, (int32)NUM_ROWS(gaszSurnames) - 2);
	iSecond += (iSecond >= iFirst) ? 1 : 0;		//They're never the same.
	pszDest->Append(gaszSurnames[iFirst])->Append("-")->Append(gaszSurnames[iSecond]);
}


//////////////////////////////////////////////////////////////////////////
//
// As Sasolburg and Centurion are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendModernTown(CChars* pszDest, CRandom* pcRandom)
{
	pszDest->Append(PICK_NAME(pcRandom, gaszModern));
}


//////////////////////////////////////////////////////////////////////////
//
// As East London and Richards Bay are.
//
//////////////////////////////////////////////////////////////////////////
static void AppendCoastTown(CChars* pszDest, CRandom* pcRandom)
{
	static const char* const	aszBefore[] = { "Cape ", "East ", "Mount " };
	static const char* const	aszAfter[] = { " Bay", " Bay", " Bay", " Point" };

	if (IsChance(pcRandom, 40))
	{
		pszDest->Append(PICK_NAME(pcRandom, aszBefore));
		pszDest->Append(PICK_NAME(pcRandom, gaszEnglish));
		return;
	}
	pszDest->Append(IsChance(pcRandom, 70) ? PICK_NAME(pcRandom, gaszEnglish) : PICK_NAME(pcRandom, gaszLand));
	pszDest->Append(PICK_NAME(pcRandom, aszAfter));
}


//How often a city's named in each of the ways.
static const SCityNamer		gasNamers[] =
{
	{AppendPlainTown,		18},
	{AppendEnglishTown,		13},
	{AppendAfrikaansTown,	12},
	{AppendLandTown,		12},
	{AppendAfricanTown,		10},
	{AppendRoyalTown,		9},
	{AppendTownAndSide,		7},
	{AppendPortTown,		6},
	{AppendFusedTown,		4},
	{AppendFullName,		4},
	{AppendModernTown,		3},
	{AppendCoastTown,		2},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRealPlace(const char* szName)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gaszReal); ui++)
	{
		if (StringCompare(gaszReal[ui], szName) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for as long as there's the city, as it's from nothing but the city's seed.
//
//////////////////////////////////////////////////////////////////////////
void AppendCityName(CChars* pszDest, uint32 uiSeed)
{
	CRandom		cRandom;
	CChars		szName;
	size		uiNamer;

	cRandom.Init(HashMix32(uiSeed + CITY_NAMES_SEED));
	szName.Init();
	do
	{
		szName.ReInit();
		uiNamer = PickWeighted(&gasNamers[0].iWeight, sizeof(SCityNamer), NUM_ROWS(gasNamers), cRandom.Next(0, 99));
		gasNamers[uiNamer].Append(&szName, &cRandom);
	} while (IsRealPlace(szName.Text()));
	pszDest->Append(&szName);
	szName.Kill();
	cRandom.Kill();
}

