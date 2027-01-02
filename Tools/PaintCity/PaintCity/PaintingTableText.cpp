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
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "PaintingSheets.h"
#include "PeopleSheets.h"
#include "TextFiles.h"


#define MOST_WORN		16
#define PAINTINGS_BY	"//Written by \"PaintCity people everyone\", as the pictures in Pictures/People/Painted are.  Change them there.\n\n\n"


//Something that's painted in its own way, and is one of the wardrobe's all the same.
struct SWornAs
{
	const char*	szPainted;
	const char*	szStyle;
};


//What a painting can be worn as beside its own: heads, tops and middles.  NULL after the last of each.
struct SAlsoWorn
{
	EPaintedPerson	ePerson;
	const char*		aszHeads[MOST_WORN];
	const char*		aszTops[MOST_WORN];
	const char*		aszMiddles[MOST_WORN];
};


static const SWornAs	gasWornAs[] =
{
	{"lit coat", "coat"}, {"house robe", "robe"}, {"child dress", "dress"}, {"long shorts", "shorts"}, {"tight legs", "tight trousers"}, {"mesh legs", "mesh leggings"}, {"dreads", "long hair"}, {"wrapped towel", "bare"},
};
static const SAlsoWorn	gasAlsoWorn[] =
{
	{PN_Worker,			{"helmet"},							{},									{}},
	{PN_Drifter,		{"short hair"},						{"hooded top"},						{}},
	{PN_Executive,		{"headset", "tied hair"},			{},									{}},
	{PN_Punk,			{},									{"cropped jacket", "hooded top"},	{"skirt"}},
	{PN_Courier,		{},									{},									{"slim trousers"}},
	{PN_Mechanic,		{},									{"vest", "cardigan"},				{}},
	{PN_Runner,			{"goggles", "gas mask", "mohawk"},	{},									{"shorts"}},
	{PN_Grandmother,	{"short hair"},						{},									{}},
	{PN_Student,		{"long hair", "bob", "wrap"},		{},									{"slim trousers"}},
	{PN_Teenager,		{"cap", "beanie"},					{},									{}},
	{PN_Pilot,			{"visor", "headset"},				{"cropped jacket"},					{}},
	{PN_Loader,			{},									{"hooded top"},						{}},
	{PN_Docker,			{"school cap"},						{"work shirt"},						{}},
	{PN_Child,			{"short hair", "long hair", "bob", "tied hair", "shaved", "mohawk", "cap", "hood", "wrap", "visor", "goggles", "headset", "gas mask"}, {"cropped jacket"}, {"slim trousers", "suit trousers", "work trousers"}},
	{PN_Schoolchild,	{"cap"},							{},									{"skirt"}},
	{PN_Homeman,		{},									{},									{"shorts"}},
	{PN_Homechild,		{},									{},									{"slim trousers"}},
	{PN_Gangman,		{},									{},									{"strapped trousers"}},
	{PN_Gangman2,		{},									{},									{"strapped trousers"}},
};
//Those whose head is somebody else's isn't wanted twice, but for what these are worn as.
static const SAlsoWorn	gasOthersHeads[] =
{
	{PN_Guardwoman,		{"visor", "helmet"},		{}, {}},
	{PN_Boilerwoman,	{"lamp helmet", "helmet"},	{}, {}},
};
static const char* const	gaszShod[] = {"heavy boots", "trainers", "shoes", "strapped boots", NULL};
static const char* const	gaszHomeFeet[] = {"sandals", "bare", NULL};
static const char* const	gaszNothing[] = {NULL};
static const char* const	gaszBuilds[FB_Max] = {"PB_Man", "PB_Woman", "PB_Child"};
static const EPaintedPerson	gaeAlone[] = {PN_Guard, PN_Guardwoman, PN_Enforcer};								//Those whose head goes with nothing but their own top.
static const EPaintedPerson	gaeGrey[] = {PN_Grandmother, PN_Oldbobwoman, PN_Oldlongwoman};		//Those whose head goes with nothing but grey hair.
static const EPaintedPerson	gaeMedical[] = {PN_Medicwoman, PN_Medicman, PN_Medicoveralls};		//What's only worn in one cloth.
static const EPaintedPerson	gaePrisoners[] = {PN_Prisonman, PN_Prisonwoman};
static const EPaintedPerson	gaeWarders[] = {PN_Warderman, PN_Warderwoman};
static const EPaintedPerson	gaeStreetMedics[] = {PN_Streetmedicman, PN_Streetmedicwoman};
static const EPaintedPerson	gaeAtHome[] = {PN_Homewoman, PN_Homewoman2, PN_Homeman, PN_Robeman, PN_Robewoman, PN_Homechild, PN_Towelwoman, PN_Towelman, PN_Barewoman, PN_Bareman};	//Worn by whoever has nothing on their feet, or sandals.


static const char	gszPaintingStructs[] =
	"//One of the people painted, and what each of their parts can be worn as, a bit for each style.\nstruct SPersonPainting\n{\n\tconst char*\t\tszName;\n\tuint8\t\t\tuiBuild;\t\t//EPersonBuild.\n"
	"\tbool\t\t\tbAlone;\t\t\t//Whether the head goes with nothing but the same painting's top.\n\tbool\t\t\tbGrey;\t\t\t//Whether the head's only for whoever's hair is grey, who then has no other.\n\tuint8\t\t\tuiCloth;\t\t//The cloth the top and the legs are only worn in, or PERSON_CLOTHS for any.\n"
	"\tuint32\t\t\tuiHeads;\n\tuint32\t\t\tuiTops;\n\tuint32\t\t\tuiMiddles;\t\t//The legs are worn as both a middle\n\tuint32\t\t\tuiLegs;\t\t\t//and what's on the feet.\n\tuint32\t\t\tuiPacks;\n};\n\n\n"
	"//Where the hips are from the feet in a frame, and the head from the hips.  They sway as they were painted to.\nstruct SPaintingJoints\n{\n\tSPersonJoint\tsHips;\n\tSPersonJoint\tsHead;\n};\n\n\n"
	"//How a part's frames are laid out on a sheet.\nstruct SPaintingCell\n{\n\tuint8\t\t\tuiLeft;\t\t\t//How far a picture goes from its joint.\n\tuint8\t\t\tuiUp;\n\tuint8\t\t\tuiWidth;\n\tuint8\t\t\tuiHeight;\n\tuint8\t\t\tuiFrames;\n};\n\n\n";
static const char	gszPaintingExterns[] =
	"extern const SPersonPose\t\tgasPaintingPoses[PO_Max];\t\t//The legs' frames, and the top's.\nextern const SPaintingCell\t\tgasPaintingCells[PP_Max];\n"
	"extern const SPersonPainting\tgasPersonPaintings[PERSON_PAINTINGS];\nextern const SPaintingJoints\tgaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES];\n\n\n#endif // __PAINTING_TABLES_H__\n";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size N>
static bool IsAmong(const EPaintedPerson (&ae)[N], EPaintedPerson ePerson)
{
	for (EPaintedPerson e : ae)
	{
		if (e == ePerson)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they aren't in it.
//
//////////////////////////////////////////////////////////////////////////
template<size N>
static const SAlsoWorn* FindWorn(const SAlsoWorn (&as)[N], EPaintedPerson ePerson)
{
	for (const SAlsoWorn& s : as)
	{
		if (s.ePerson == ePerson)
		{
			return &s;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each style, and for szOwn first if it's not NULL.
//
//////////////////////////////////////////////////////////////////////////
static void AppendBits(CChars* pszText, const char* szPrefix, const char* szOwn, const char* const* aszAlso)
{
	CListOf<const char*>	cStyles;
	CChars					szStyle;
	size					ui;

	if (szOwn != NULL)
	{
		cStyles.Add(szOwn);
	}
	for (; *aszAlso != NULL; aszAlso++)
	{
		cStyles.Add(*aszAlso);
	}
	pszText->Append("\t\t");
	for (ui = 0; ui < cStyles.Num(); ui++)
	{
		for (const SWornAs& s : gasWornAs)
		{
			cStyles[ui] = (strcmp(s.szPainted, cStyles[ui]) == 0) ? s.szStyle : cStyles[ui];
		}
		MakeStyleName(&szStyle, cStyles[ui]);
		pszText->Append((ui == 0) ? "PAINTING_BIT(" : " | PAINTING_BIT(")->Append(szPrefix)->Append("_")->Append(szStyle.Text())->Append(")");
		szStyle.Kill();
	}
	pszText->Append(cStyles.IsEmpty() ? "0,\n" : ",\n");
}


//////////////////////////////////////////////////////////////////////////
//
// The one that a uniform's in, or any.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetOnlyCloth(EPaintedPerson ePerson)
{
	if (IsAmong(gaeMedical, ePerson))
	{
		return "PERSON_CLOTH_MEDICAL";
	}
	if (IsAmong(gaePrisoners, ePerson))
	{
		return "PERSON_CLOTH_PRISONER";
	}
	if (IsAmong(gaeStreetMedics, ePerson))
	{
		return "PERSON_CLOTH_STREET_MEDIC";
	}
	return IsAmong(gaeWarders, ePerson) ? "PERSON_CLOTH_WARDER" : "PERSON_CLOTHS";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendPersonsRow(CChars* pszText, EPaintedPerson ePerson)
{
	const SPaintedPerson*		psPerson;
	const SAlsoWorn*			psAlso;
	const SAlsoWorn*			psHead;
	const char* const*			aszFeet;
	char						szRow[128];
	bool						bArmour;

	psPerson = &gasPaintedPeople[ePerson];
	psAlso = FindWorn(gasAlsoWorn, ePerson);
	psHead = FindWorn(gasOthersHeads, ePerson);
	snprintf(szRow, sizeof(szRow), "\t{\n\t\t\"%s\", %s, %s, %s, %s,\n", psPerson->szName, gaszBuilds[psPerson->eBuild], IsAmong(gaeAlone, ePerson) ? "true" : "false", IsAmong(gaeGrey, ePerson) ? "true" : "false", GetOnlyCloth(ePerson));
	pszText->Append(szRow);
	if (psPerson->eHeadOf == PN_None)
	{
		AppendBits(pszText, "WH", psPerson->szHead, (psAlso != NULL) ? psAlso->aszHeads : gaszNothing);
	}
	else
	{
		AppendBits(pszText, "WH", NULL, (psHead != NULL) ? psHead->aszHeads : gaszNothing);
	}
	if (IsOnlyHead(ePerson))
	{
		pszText->Append("\t\t0,\n\t\t0,\n\t\t0,\n\t\t0,\n\t},\n");
		return;
	}
	AppendBits(pszText, "WT", psPerson->szTop, (psAlso != NULL) ? psAlso->aszTops : gaszNothing);
	AppendBits(pszText, "WM", psPerson->szMiddle, (psAlso != NULL) ? psAlso->aszMiddles : gaszNothing);
	bArmour = strcmp(psPerson->szLegs, "armour") == 0;
	aszFeet = bArmour ? gaszNothing : (IsAmong(gaeAtHome, ePerson) ? gaszHomeFeet : gaszShod);
	AppendBits(pszText, "WL", bArmour ? psPerson->szLegs : NULL, aszFeet);
	AppendBits(pszText, "WP", psPerson->szPack, gaszNothing);
	pszText->Append("\t},\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's but a pack.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPacksRow(CChars* pszText, const SPaintedPack* psPack)
{
	char	szRow[128];

	snprintf(szRow, sizeof(szRow), "\t{\n\t\t\"pack %s\", %s, false, false, PERSON_CLOTHS,\n\t\t0,\n\t\t0,\n\t\t0,\n\t\t0,\n", psPack->szName, gaszBuilds[gasPaintedPeople[psPack->eWearer].eBuild]);
	pszText->Append(szRow);
	AppendBits(pszText, "WP", psPack->szPack, gaszNothing);
	pszText->Append("\t},\n");
}


//////////////////////////////////////////////////////////////////////////
//
// What's painted once has the legs of the walk or the run it's part of.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPaintingPoses(CChars* pszText)
{
	char		szRow[128];
	EFigurePose	eLegs;
	int32		i;
	bool		bLegs;
	bool		bArms;

	pszText->Append("const SPersonPose\tgasPaintingPoses[PO_Max] =\n{\n");
	for (i = 0; i < FP_Max; i++)
	{
		eLegs = GetLegsPose((EFigurePose)i);
		bLegs = (eLegs == FP_Walking) || (eLegs == FP_Running);
		bArms = (i == FP_Walking) || (i == FP_Running);
		snprintf(szRow, sizeof(szRow), "\t{%d, %d, %d, %d},\t//%s\n", (int)FindFrame(eLegs, bLegs), bLegs ? FIGURE_STEPS : 1, (int)FindFrame((EFigurePose)i, bArms), bArms ? FIGURE_STEPS : 1, gasPosePairs[i].szName);
		pszText->Append(szRow);
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendPaintingCells(CChars* pszText)
{
	char	szRow[128];
	int32	i;

	pszText->Append("const SPaintingCell\tgasPaintingCells[PP_Max] =\n{\n");
	for (i = 0; i < CP_Max; i++)
	{
		snprintf(szRow, sizeof(szRow), "\t{%d, %d, %d, %d, %s},\n", (int)gasPartCells[i].iLeft, (int)gasPartCells[i].iUp, (int)gasPartCells[i].iWide, (int)gasPartCells[i].iHigh, (i == CP_Head) ? "PAINTING_HEAD_FRAMES" : "PAINTING_FRAMES");
		pszText->Append(szRow);
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendPaintingJoints(CChars* pszText, const SPaintingSheet* psSheet)
{
	const SGameJoints*	psJoints;
	char				szRow[128];
	int32				iSide;
	int32				i;

	if (psSheet->ePerson == PN_None)
	{
		pszText->Append("\t//Pack ")->Append(psSheet->psPack->szName);
	}
	else
	{
		pszText->Append("\t//")->Append((char)toupper((uint8)gasPaintedPeople[psSheet->ePerson].szName[0]))->Append(&gasPaintedPeople[psSheet->ePerson].szName[1]);
	}
	pszText->Append("\n\t{\n");
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		pszText->Append("\t\t{");
		for (i = 0; i < PERSON_FRAMES; i++)
		{
			psJoints = &psSheet->apsSides[iSide]->as[i].sJoints;
			snprintf(szRow, sizeof(szRow), "%s{{%d, %d, %d}, {%d, %d, %d}}", (i == 0) ? "" : ", ", (int)psJoints->sHips.x, (int)psJoints->sHips.y, (int)psJoints->iHips, (int)psJoints->sHead.x, (int)psJoints->sHead.y, (int)psJoints->iHead);
			pszText->Append(szRow);
		}
		pszText->Append("},\n");
	}
	pszText->Append("\t},\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WritePaintingHeader(int32 iPaintings)
{
	CChars	szText;
	int32	i;
	bool	bResult;

	if (!StartLibraryText(&szText))
	{
		return false;
	}
	szText.Append("#ifndef __PAINTING_TABLES_H__\n#define __PAINTING_TABLES_H__\n#include \"PeopleTables.h\"\n\n\n" PAINTINGS_BY "#define PERSON_PAINTINGS\t\t")->Append(iPaintings);
	szText.Append("\n#define PAINTING_FRAMES\t\t\t")->Append((int32)PERSON_FRAMES)->Append("\n#define PAINTING_HEAD_FRAMES\t")->Append((int32)SHEET_HEAD_FRAMES)->Append("\t\t//Upright, lying, bowed, and hanging with no neck to be seen.\n#define PAINTING_BIT(x)\t\t\t((uint32)1 << (x))\n\n\n");
	szText.Append("//What's cut from a painting of someone.  The legs are what's on them and on the feet, and a dress or a robe is all top.\nenum EPaintingPart\n{\n");
	for (i = 0; i < CP_Max; i++)
	{
		szText.Append("\tPP_")->Append(gasPartCells[i].szName)->Append(",\n");
	}
	szText.Append("\n\tPP_Max,\n};\n\n\n")->Append(gszPaintingStructs)->Append(gszPaintingExterns);
	bResult = WriteChanged(CITY_LIBRARY "PaintingTables.h", &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WritePaintingTables(const CPaintingSheets& cSheets)
{
	CChars	szText;
	bool	bResult;

	if (!WritePaintingHeader((int32)cSheets.Num()) || !StartLibraryText(&szText))
	{
		return false;
	}
	szText.Append("#include \"PaintingTables.h\"\n#include \"PersonWear.h\"\n\n\n" PAINTINGS_BY);
	AppendPaintingPoses(&szText);
	AppendPaintingCells(&szText);
	szText.Append("const SPersonPainting\tgasPersonPaintings[PERSON_PAINTINGS] =\n{\n");
	for (const SPaintingSheet& s : cSheets)
	{
		if (s.ePerson == PN_None)
		{
			AppendPacksRow(&szText, s.psPack);
		}
		else
		{
			AppendPersonsRow(&szText, s.ePerson);
		}
	}
	szText.Append("};\n\n\nconst SPaintingJoints\tgaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES] =\n{\n");
	for (const SPaintingSheet& s : cSheets)
	{
		AppendPaintingJoints(&szText, &s);
	}
	szText.Append("};\n");
	bResult = WriteChanged(CITY_LIBRARY "PaintingTables.cpp", &szText);
	szText.Kill();
	return bResult;
}

