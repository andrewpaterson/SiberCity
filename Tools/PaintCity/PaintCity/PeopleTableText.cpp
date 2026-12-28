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
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "TextFiles.h"


#define TABLE_FACES		2
#define WRITTEN_BY		"//Written by \"PaintCity people finish\", as the pictures in Pictures/People are.  Change them there.\n\n\n"


//Legs and arms that mean something together.  The arms are a row of gasArmFrames.
struct SPosePair
{
	const char*	szName;
	ELegPose	eLegs;
	const char*	szArms;
};


static const SPosePair	gasPoses[] =
{
	{"Standing", LP_Standing, "Down"},
	{"StandingForward", LP_Standing, "Forward"},
	{"StandingToHead", LP_Standing, "ToHead"},
	{"StandingReaching", LP_Standing, "Reaching"},
	{"StandingInPockets", LP_Standing, "InPockets"},
	{"Leaning", LP_Leaning, "Down"},
	{"LeaningToHead", LP_Leaning, "ToHead"},
	{"LeaningInPockets", LP_Leaning, "InPockets"},
	{"Walking", LP_Walking, "Swinging"},
	{"WalkingForward", LP_Walking, "Forward"},
	{"WalkingToHead", LP_Walking, "ToHead"},
	{"WalkingInPockets", LP_Walking, "InPockets"},
	{"Dawdling", LP_Dawdling, "Down"},
	{"DawdlingToHead", LP_Dawdling, "ToHead"},
	{"DawdlingInPockets", LP_Dawdling, "InPockets"},
	{"Running", LP_Running, "Pumping"},
	{"RunningForward", LP_Running, "RunForward"},
	{"Sitting", LP_Sitting, "Down"},
	{"SittingForward", LP_Sitting, "Forward"},
	{"SittingToHead", LP_Sitting, "ToHead"},
	{"SittingReaching", LP_Sitting, "Reaching"},
	{"CrouchingForward", LP_Crouching, "CrouchForward"},
	{"CrouchingReaching", LP_Crouching, "CrouchReaching"},
	{"Lying", LP_Lying, "Lying"},
};


#define NUM_POSES	((int32)(sizeof(gasPoses) / sizeof(SPosePair)))


//By EBodyTag.
static const char* const	gaszTags[BT_Max] = {"", "Skin", "Hair", "Cloth", "Trim", "Dark", "Metal", "Light", "Shin", "Under"};


static const char	gszNumbers[] =
	"#define PERSON_FACES\t\t\t2\t\t//Seen from the front, and from behind.\n#define PERSON_NEAR_UNITS\t\t8\t\t//Of a fine cell further south and east.\n"
	"#define PERSON_NEAR_MIDDLE\t\t128\n#define PERSON_FULL_COLOUR\t\t190\t\t//A set colour's brightest part, at 100 percent.\n\n\n";
static const char	gszStructs[] =
	"//Which of its slot's frames a pose is, from one and for as many as a walk has.\nstruct SPersonPose\n{\n\tuint8\tuiLegs;\n\tuint8\tuiLegFrames;\n\tuint8\tuiArms;\n\tuint8\tuiArmFrames;\n};\n\n\n"
	"//Where a joint is from another, in pixels, and in PERSON_NEAR_UNITS.\nstruct SPersonJoint\n{\n\tint8\tiX;\n\tint8\tiY;\n\tint8\tiNear;\n};\n\n\n"
	"//How a slot's sheets are laid out: how many frames, and how far a picture goes from its joint.\nstruct SPersonSlot\n{\n\tconst char*\t\t\tszFolder;\n\tconst char* const*\tpaszStyles;\n"
	"\tuint8\t\t\t\tuiStyles;\n\tuint8\t\t\t\tuiFrames;\n\tuint8\t\t\t\tuiLeft;\n\tuint8\t\t\t\tuiUp;\n\tuint8\t\t\t\tuiWidth;\n\tuint8\t\t\t\tuiHeight;\n};\n\n\n";
static const char	gszExterns[] =
	"extern const SPersonPose\tgasPersonPoses[PO_Max];\nextern const SPersonSlot\tgasPersonSlots[PS_Max];\n"
	"extern const SPersonJoint\tgaaasPersonHips[PB_Max][PERSON_FACES][PERSON_LEG_FRAMES];\t\t//From the feet's place.\n"
	"extern const SPersonJoint\tgaaasPersonHeads[PB_Max][PERSON_FACES][PERSON_ARM_FRAMES];\t\t//From the hips.\n"
	"extern const SPersonJoint\tgaasPersonHands[PB_Max][PERSON_FACES];\t\t//What's carried in front, from the hips.\n"
	"extern const uint8\t\t\tgauiPersonHeadFrames[PERSON_ARM_FRAMES];\nextern const uint8\t\t\tgauiPersonPackFrames[PERSON_ARM_FRAMES];\n"
	"extern const uint8\t\t\tgauiPersonShins[WM_Max];\t\t//EPersonTag, that a middle has on the shins under it.\n\n\n#endif // __PEOPLE_TABLES_H__\n";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void StartEnum(CChars* pszText, const char* szName)
{
	pszText->Append("enum ")->Append(szName)->Append("\n{\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendEnumItem(CChars* pszText, const char* szPrefix, const char* szItem)
{
	pszText->Append("\t")->Append(szPrefix)->Append("_")->Append(szItem)->Append(",\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void EndEnum(CChars* pszText, const char* szPrefix)
{
	pszText->Append("\n\t")->Append(szPrefix)->Append("_Max,\n};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
// What a style's called in its slot's enum: "courier's box" is CouriersBox.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStyleName(CChars* pszDest, const char* szName)
{
	bool	bFirst;

	pszDest->Init();
	bFirst = true;
	for (; *szName != 0; szName++)
	{
		if ((*szName == ' ') || (*szName == '-'))
		{
			bFirst = true;
		}
		else if (*szName != '\'')
		{
			pszDest->Append((char)(bFirst ? toupper((uint8)*szName) : tolower((uint8)*szName)));
			bFirst = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendStyles(CChars* pszText, const char* szName, const char* szPrefix, EWardrobeSlot eSlot)
{
	const SWardrobe*	psWardrobe;
	CChars				szStyle;
	int32				i;

	psWardrobe = GetWardrobe(eSlot);
	StartEnum(pszText, szName);
	for (i = 0; i < psWardrobe->iStyles; i++)
	{
		MakeStyleName(&szStyle, psWardrobe->asGarments[i].szName);
		AppendEnumItem(pszText, szPrefix, szStyle.Text());
		szStyle.Kill();
	}
	EndEnum(pszText, szPrefix);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendEnums(CChars* pszText)
{
	int32	i;

	StartEnum(pszText, "EPersonBuild");
	for (i = 0; i < FB_Max; i++)
	{
		AppendEnumItem(pszText, "PB", gasFigureBuilds[i].szName);
	}
	EndEnum(pszText, "PB");
	pszText->Append("//What's put together to make a person.\n");
	StartEnum(pszText, "EPersonSlot");
	for (i = 0; i < WS_Max; i++)
	{
		AppendEnumItem(pszText, "PS", GetWardrobe((EWardrobeSlot)i)->szName);
	}
	EndEnum(pszText, "PS");
	pszText->Append("//What a pixel of one is of.  A shin is whatever the middle over it has there.\n");
	StartEnum(pszText, "EPersonTag");
	for (i = BT_Skin; i < BT_Max; i++)
	{
		AppendEnumItem(pszText, "PT", gaszTags[i]);
	}
	EndEnum(pszText, "PT");
	AppendStyles(pszText, "EPersonHead", "WH", WS_Head);
	AppendStyles(pszText, "EPersonTop", "WT", WS_Top);
	AppendStyles(pszText, "EPersonMiddle", "WM", WS_Middle);
	AppendStyles(pszText, "EPersonLegs", "WL", WS_Legs);
	AppendStyles(pszText, "EPersonPack", "WP", WS_Pack);
	pszText->Append("//Legs and arms, in the pairs that mean something.\n");
	StartEnum(pszText, "EPersonPose");
	for (i = 0; i < NUM_POSES; i++)
	{
		AppendEnumItem(pszText, "PO", gasPoses[i].szName);
	}
	EndEnum(pszText, "PO");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendPoses(CChars* pszText)
{
	char	szRow[128];
	int32	iLegs;
	int32	iArms;
	int32	i;
	int32	j;

	pszText->Append("const SPersonPose\tgasPersonPoses[PO_Max] =\n{\n");
	for (i = 0; i < NUM_POSES; i++)
	{
		iLegs = 0;
		for (j = 0; j < gasPoses[i].eLegs; j++)
		{
			iLegs += gaiLegFrames[j];
		}
		iArms = 0;
		for (j = 0; strcmp(gasArmFrames[j].szName, gasPoses[i].szArms) != 0; j++)
		{
			iArms += gasArmFrames[j].iFrames;
		}
		snprintf(szRow, sizeof(szRow), "\t{%d, %d, %d, %d},\t//%s\n", (int)iLegs, (int)gaiLegFrames[gasPoses[i].eLegs], (int)iArms, (int)gasArmFrames[j].iFrames, gasPoses[i].szName);
		pszText->Append(szRow);
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendSlots(CChars* pszText)
{
	const SWardrobe*	psWardrobe;
	const SSlotReach*	psReach;
	char				szRow[128];
	int32				iSlot;
	int32				i;

	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		psWardrobe = GetWardrobe((EWardrobeSlot)iSlot);
		pszText->Append("static const char* const\tgasz")->Append(psWardrobe->szName)->Append("Styles[] =\n{\n");
		for (i = 0; i < psWardrobe->iStyles; i++)
		{
			pszText->Append("\t\"")->Append(psWardrobe->asGarments[i].szName)->Append("\",\n");
		}
		pszText->Append("};\n\n\n");
	}
	pszText->Append("const SPersonSlot\tgasPersonSlots[PS_Max] =\n{\n");
	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		psWardrobe = GetWardrobe((EWardrobeSlot)iSlot);
		psReach = &gasSlotReaches[iSlot];
		snprintf(szRow, sizeof(szRow), "\t{\"%s\", gasz%sStyles, %d, %d, %d, %d, %d, %d},\n", psWardrobe->szName, psWardrobe->szName, (int)psWardrobe->iStyles, (int)NumSlotFrames((EWardrobeSlot)iSlot),
			(int)psReach->iLeft, (int)psReach->iUp, (int)(psReach->iLeft + psReach->iRight), (int)(psReach->iUp + psReach->iDown));
		pszText->Append(szRow);
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
// A joint's place from another's, on the screen, and how much further south and east.
//
//////////////////////////////////////////////////////////////////////////
static void AppendJoint(CChars* pszText, const SFloat64Vec3& p, bool bBack)
{
	SFloat64Vec3	sSeen;
	char			szJoint[64];

	sSeen = GetOnScreen(p, bBack);
	snprintf(szJoint, sizeof(szJoint), "{%d, %d, %d}", (int)PyRound(sSeen.x), (int)PyRound(sSeen.y), (int)PyRound((bBack ? -1 : 1) * (p.x + p.y) * PERSON_NEAR));
	pszText->Append(szJoint);
}


//////////////////////////////////////////////////////////////////////////
//
// The hips for each frame of the legs, or the head for each frame of the arms.
//
//////////////////////////////////////////////////////////////////////////
static void AppendJointTable(CChars* pszText, const char* szName, const char* szFrames, bool bHeads)
{
	const SArmFrames*	psRow;
	SPersonFrame		sFrame;
	SFigureLegs			sLegs;
	SFigureArms			sArms;
	int32				iBuild;
	int32				iFace;
	int32				i;

	pszText->Append("const SPersonJoint\t")->Append(szName)->Append("[PB_Max][PERSON_FACES][")->Append(szFrames)->Append("] =\n{\n");
	for (iBuild = 0; iBuild < FB_Max; iBuild++)
	{
		pszText->Append("\t{\n");
		for (iFace = 0; iFace < TABLE_FACES; iFace++)
		{
			pszText->Append("\t\t{");
			for (i = 0; i < NumSlotFrames(bHeads ? WS_Top : WS_Legs); i++)
			{
				pszText->Append((i == 0) ? "" : ", ");
				if (bHeads)
				{
					sFrame = GetArmFrame(i);
					psRow = &gasArmFrames[sFrame.iPose];
					PoseArms(&sArms, &gasFigureBuilds[iBuild], psRow->ePose, sFrame.iFrame, psRow->fLean, Vec(0, 0, 0));
				}
				else
				{
					sFrame = GetLegFrame(i);
					PoseLegs(&sLegs, &gasFigureBuilds[iBuild], (ELegPose)sFrame.iPose, sFrame.iFrame);
				}
				AppendJoint(pszText, bHeads ? sArms.sHead : sLegs.sHips, iFace == 1);
			}
			pszText->Append("},\n");
		}
		pszText->Append("\t},\n");
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
// What's carried in front is between them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendHands(CChars* pszText)
{
	SFigureArms		sArms;
	SFloat64Vec3	sHands;
	int32			iBuild;

	pszText->Append("const SPersonJoint\tgaasPersonHands[PB_Max][PERSON_FACES] =\n{\n");
	for (iBuild = 0; iBuild < FB_Max; iBuild++)
	{
		PoseArms(&sArms, &gasFigureBuilds[iBuild], AP_Forward, 0, 0, Vec(0, 0, 0));
		sHands = Sum(sArms.asSides[1].sHand, sArms.asSides[0].sHand);
		sHands = Vec(sHands.x / 2, sHands.y / 2, sHands.z / 2);
		pszText->Append("\t{");
		AppendJoint(pszText, sHands, false);
		pszText->Append(", ");
		AppendJoint(pszText, sHands, true);
		pszText->Append("},\n");
	}
	pszText->Append("};\n\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Which frame of its slot a head or a pack has with each of the arms'.
//
//////////////////////////////////////////////////////////////////////////
static void AppendArmFrames(CChars* pszText, const char* szName, bool bPacks)
{
	const SArmFrames*	psRow;
	int32				i;

	pszText->Append("const uint8\t")->Append(szName)->Append("[PERSON_ARM_FRAMES] = {");
	for (i = 0; i < NumSlotFrames(WS_Top); i++)
	{
		psRow = &gasArmFrames[GetArmFrame(i).iPose];
		pszText->Append((i == 0) ? "" : ", ")->Append(bPacks ? psRow->iPackFrame : psRow->iHeadFrame);
	}
	pszText->Append("};\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendShins(CChars* pszText)
{
	const SWardrobe*	psWardrobe;
	int32				i;

	psWardrobe = GetWardrobe(WS_Middle);
	pszText->Append("\n\nconst uint8\tgauiPersonShins[WM_Max] = {");
	for (i = 0; i < psWardrobe->iStyles; i++)
	{
		pszText->Append((i == 0) ? "PT_" : ", PT_")->Append(gaszTags[psWardrobe->asGarments[i].uiShin]);
	}
	pszText->Append("};\n");
}


//////////////////////////////////////////////////////////////////////////
//
// The library's licence, from another of its files.
//
//////////////////////////////////////////////////////////////////////////
static bool StartText(CChars* pszDest)
{
	size	uiEnd;

	if (!ReadText(pszDest, CITY_LIBRARY "PropBoxes.cpp"))
	{
		return false;
	}
	uiEnd = pszDest->Find("#include");
	pszDest->Remove(uiEnd, pszDest->Length());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteHeader(void)
{
	CChars	szText;
	bool	bResult;

	if (!StartText(&szText))
	{
		return false;
	}
	szText.Append("#ifndef __PEOPLE_TABLES_H__\n#define __PEOPLE_TABLES_H__\n#include \"BaseLib/PrimitiveTypes.h\"\n\n\n" WRITTEN_BY);
	AppendEnums(&szText);
	szText.Append("#define PERSON_LEG_FRAMES\t\t")->Append(NumSlotFrames(WS_Legs))->Append("\n#define PERSON_ARM_FRAMES\t\t")->Append(NumSlotFrames(WS_Top))->Append("\n");
	szText.Append(gszNumbers)->Append(gszStructs)->Append(gszExterns);
	bResult = WriteChanged(CITY_LIBRARY "PeopleTables.h", &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WritePeopleTables(void)
{
	CChars	szText;
	bool	bResult;

	if (!WriteHeader() || !StartText(&szText))
	{
		return false;
	}
	szText.Append("#include \"PeopleTables.h\"\n\n\n" WRITTEN_BY);
	AppendPoses(&szText);
	AppendSlots(&szText);
	AppendJointTable(&szText, "gaaasPersonHips", "PERSON_LEG_FRAMES", false);
	AppendJointTable(&szText, "gaaasPersonHeads", "PERSON_ARM_FRAMES", true);
	AppendHands(&szText);
	AppendArmFrames(&szText, "gauiPersonHeadFrames", false);
	AppendArmFrames(&szText, "gauiPersonPackFrames", true);
	AppendShins(&szText);
	bResult = WriteChanged(CITY_LIBRARY "PeopleTables.cpp", &szText);
	szText.Kill();
	return bResult;
}

