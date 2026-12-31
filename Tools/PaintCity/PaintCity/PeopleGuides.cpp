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
#include "PeopleGuides.h"
#include "PaintedEveryone.h"
#include "PeopleSheets.h"
#include "TurnedCutout.h"
#include "PersonCutout.h"
#include "PersonView.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "SiberCityLib/CityNumbers.h"


#define PAGE_SIZE		128
#define FOOT_ROW		61			//The lowest there's to be anything in.
#define POSE_SHEETS		2
#define SHEET_POSES		5
#define ARM_SHEET		2
#define STEPS_ON_SHEET	4


static const EFigurePose	gaaeSheets[POSE_SHEETS][SHEET_POSES] =
{
	{FP_StandingForward, FP_Leaning, FP_Walking, FP_WalkingForward, FP_Dawdling},
	{FP_Running, FP_RunningForward, FP_Sitting, FP_SittingForward, FP_CrouchingForward},
};
static const EFigurePose	gaeArmPoses[SHEET_POSES] = {FP_StandingToHead, FP_StandingReaching, FP_StandingInPockets, FP_WalkingToHead, FP_SittingToHead};


const CGuideMaker::SGuideKind	CGuideMaker::gasKinds[] =
{
	{"pairs", &CGuideMaker::MakePair},
	{"heads", &CGuideMaker::MakeHeadedPair},
	{"paste", &CGuideMaker::PutHeadsOn},
	{"poses", &CGuideMaker::MakePoses, PLACES_FILE, POSE_FIELDS, false},
	{"arms", &CGuideMaker::MakeArms, ARMS_FILE, POSE_FIELDS, false},
	{"lying", &CGuideMaker::MakeLying, LIES_FILE, LIE_FIELDS, false},
	{"falls", &CGuideMaker::MakeFalls, FALLS_FILE, FALL_FIELDS, false},
	{"starts", &CGuideMaker::MakeStarts, ANIMATIONS_FILE, ANIMATION_FIELDS, false},
	{"turned", &CGuideMaker::MakeTurned},
	{"runs", &CGuideMaker::MakeRuns, RUNS_FILE, STEP_FIELDS, true},
	{"walks-behind", &CGuideMaker::MakeWalksBehind, WALKS_BACK_FILE, STEP_FIELDS, true},
	{"walks-in-front", &CGuideMaker::MakeWalksInFront, WALKS_FRONT_FILE, STEP_FIELDS, true},
	{NULL},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SavePage(const CPixels& cPage, int32 iWide, int32 iHigh, const char* szName)
{
	CSheet	cSheet;
	char	szFile[MOST_PATH];
	bool	bResult;

	cSheet.Init(iWide, iHigh);
	cSheet.Fill(COLOUR_CLEAR);
	for (const SPixelOf<SPaint>& s : cPage)
	{
		if ((s.x >= 0) && (s.y >= 0) && (s.x < iWide) && (s.y < iHigh))
		{
			cSheet.SetPaint(s.x, s.y, s.t);
		}
	}
	snprintf(szFile, sizeof(szFile), PEOPLE_PAINTED_FOLDER "%s.png", szName);
	bResult = cSheet.SaveChanged(szFile);
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's past a cell's edges isn't in it.
//
//////////////////////////////////////////////////////////////////////////
static void PutInCell(CPixels* pcPage, const CPixels& cPixels, const SPoint& sCell, int32 iWide, int32 iHigh)
{
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((s.x >= 0) && (s.y >= 0) && (s.x < iWide) && (s.y < iHigh))
		{
			pcPage->Set(s.At() + sCell, s.t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveCells(const SCells& sSheet, const char* szName)
{
	CPixels	cPage;
	int32	iColumn;
	int32	i;

	for (i = 0; i < GUIDE_CELLS; i++)
	{
		iColumn = i % CELLS_ACROSS;
		PutInCell(&cPage, sSheet.ac[i], {iColumn * CELL_WIDE, i / CELLS_ACROSS * CELL_HIGH}, CELL_WIDE + ((iColumn == CELLS_ACROSS - 1) ? 2 : 0), CELL_HIGH);
	}
	return SavePage(cPage, PAGE_SIZE, PAGE_SIZE, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SavePair(const CPixels* acSides, EPaintedPerson ePerson, const char* szFolder)
{
	CPixels	cPage;
	char	szName[PAINTING_NAME];

	PutInCell(&cPage, acSides[0], {0, 0}, PAIR_WIDE, PAIR_WIDE);
	PutInCell(&cPage, acSides[1], {PAIR_WIDE, 0}, PAIR_WIDE, PAIR_WIDE);
	snprintf(szName, PAINTING_NAME, "%s/pair %s x", szFolder, gasPaintedPeople[ePerson].szName);
	return SavePage(cPage, PAIR_WIDE * 2, PAIR_WIDE, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::Init(void)
{
	return mcPaintings.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CGuideMaker::SGuideKind* CGuideMaker::FindKind(const char* szName) const
{
	const SGuideKind*	psKind;

	for (psKind = gasKinds; psKind->szName != NULL; psKind++)
	{
		if (strcmp(psKind->szName, szName) == 0)
		{
			return psKind;
		}
	}
	printf("There's no guide called %s.  There are packs, things", szName);
	for (psKind = gasKinds; psKind->szName != NULL; psKind++)
	{
		printf(", %s", psKind->szName);
	}
	printf("\n");
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// "2,1,3,5,7" is the second sheet, with four of the steps on it.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadAgain(SGuideWanted* psWanted, const char* szAgain)
{
	char*	szEnd;
	int32	iNumber;

	psWanted->iSheet = strtol(szAgain, &szEnd, 10);
	psWanted->iSteps = 0;
	while ((*szEnd == ',') && (psWanted->iSteps < MOST_AGAIN))
	{
		iNumber = strtol(szEnd + 1, &szEnd, 10);
		if ((iNumber < 1) || (iNumber > FIGURE_STEPS))
		{
			break;
		}
		psWanted->aiSteps[psWanted->iSteps] = iNumber;
		psWanted->iSteps++;
	}
	if ((*szEnd != 0) || (psWanted->iSteps == 0))
	{
		printf("%s: it's a sheet's number and then up to %d steps from 1 to %d, with commas between them\n", szAgain, MOST_AGAIN, FIGURE_STEPS);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody, if nobody's named: for heads, everybody who has another's.
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::FindWanted(CListOf<SGuideWanted>* pcDest, const SGuideKind* psKind, int iArguments, char** aszArguments) const
{
	SGuideWanted	sWanted;
	bool			bHeads;
	int				i;

	bHeads = (psKind->fMake == &CGuideMaker::MakeHeadedPair) || (psKind->fMake == &CGuideMaker::PutHeadsOn);
	memset(&sWanted, 0, sizeof(sWanted));
	for (i = 0; i < iArguments; i++)
	{
		if (psKind->bSheets && (i != 0) && (aszArguments[i][0] >= '0') && (aszArguments[i][0] <= '9'))
		{
			if (!ReadAgain(&pcDest->Tail(), aszArguments[i]))
			{
				return false;
			}
			continue;
		}
		sWanted.ePerson = FindPerson(aszArguments[i]);
		if ((sWanted.ePerson == PN_None) || (bHeads && (gasPaintedPeople[sWanted.ePerson].eHeadOf == PN_None)))
		{
			printf((sWanted.ePerson == PN_None) ? "There's nobody called %s\n" : "%s's head is their own\n", aszArguments[i]);
			return false;
		}
		pcDest->Add(sWanted);
	}
	for (i = PN_None + 1; (iArguments == 0) && (i < PN_Whole); i++)
	{
		sWanted.ePerson = (EPaintedPerson)i;
		if (!bHeads || (gasPaintedPeople[i].Is(PG_Matched) && (gasPaintedPeople[i].eHeadOf != PN_None)))
		{
			pcDest->Add(sWanted);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::Make(int iArguments, char** aszArguments)
{
	const SGuideKind*		psKind;
	CListOf<SGuideWanted>	cWanted;

	psKind = FindKind(aszArguments[0]);
	if ((psKind == NULL) || !FindWanted(&cWanted, psKind, iArguments - 1, &aszArguments[1]))
	{
		return false;
	}
	for (const SGuideWanted& s : cWanted)
	{
		if (!(this->*psKind->fMake)(&s))
		{
			return false;
		}
	}
	return (psKind->szPlaces == NULL) || WritePlaces(psKind->szPlaces, psKind->szFields, mcPlaces, psKind->bSheets);
}


//////////////////////////////////////////////////////////////////////////
//
// Up from the bottom of the sheet and in from its sides, if they go past them.
//
//////////////////////////////////////////////////////////////////////////
static CPixels MoveOntoPage(const CPixels& cPixels)
{
	int32	iUp;
	int32	iLeft;

	iUp = Greater(0, cPixels.GetLow() - FOOT_ROW);
	iLeft = Greater(0, cPixels.GetRight() - (PAIR_WIDE - 2));
	if (cPixels.GetLeft() - iLeft < 1)
	{
		iLeft = cPixels.GetLeft() - 1;
	}
	return cPixels.Move(-iLeft, -iUp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakePair(const SGuideWanted* psWanted)
{
	CPixels	acSides[FIGURE_SIDES];
	int32	i;

	for (i = 0; i < FIGURE_SIDES; i++)
	{
		acSides[i] = MoveOntoPage(DrawPerson(psWanted->ePerson, FP_Standing, 0, i != 0).cPixels);
	}
	return SavePair(acSides, psWanted->ePerson, "guides");
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a robe has none of the grey collar that was painted with it.
//
//////////////////////////////////////////////////////////////////////////
CPixels CGuideMaker::GetBorrowedHead(EPaintedPerson ePerson, bool bBack) const
{
	EPaintedPerson	eOwner;
	SDrawnPerson	sDrawn;
	CPixels			cHead;
	SPoint			sJoint;
	bool			bRobe;
	bool			bOn;
	int32			x;
	int32			y;

	eOwner = gasPaintedPeople[ePerson].eHeadOf;
	sDrawn = DrawPerson(eOwner, FP_Standing, 0, bBack);
	sJoint = GetHeadJoint(eOwner, FP_Standing, 0, bBack);
	bRobe = (ePerson == PN_Homeman) || (ePerson == PN_Robeman) || (ePerson == PN_Robewoman);
	for (const SPixelOf<SPaint>& s : GetHead(&mcPaintings, eOwner, bBack))
	{
		bOn = false;
		for (x = -1; x <= 1; x++)
		{
			for (y = -1; y <= 1; y++)
			{
				const uint8*	puiSlot = sDrawn.cSlots.Get(s.At() + sJoint + SPoint{x, y});

				bOn = bOn || ((puiSlot != NULL) && (*puiSlot == WS_Head));
			}
		}
		if (bOn && !(bRobe && (s.y > 3) && (Spread(s.t) < 40) && (MostOf(s.t) > 60)))
		{
			cHead.Set(s.At(), s.t);
		}
	}
	return cHead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeHeadedPair(const SGuideWanted* psWanted)
{
	CPixels	acSides[FIGURE_SIDES];
	int32	i;

	for (i = 0; i < FIGURE_SIDES; i++)
	{
		acSides[i] = DrawHeaded(psWanted->ePerson, FP_Standing, 0, i != 0, GetBorrowedHead(psWanted->ePerson, i != 0)).cPixels;
	}
	return SavePair(acSides, psWanted->ePerson, "guides");
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever head was painted goes, and the finished one's put there.
//
//////////////////////////////////////////////////////////////////////////
static CPixels PutHeadOnPainted(const CPixels& cPainted, const CPixels& cHead, const SPoint& sJoint)
{
	CPixels	cBare;
	CPixels	cDone;
	SPoint	sAt;

	for (const SPixelOf<SPaint>& s : cPainted)
	{
		if ((s.y >= sJoint.y + 2) || (s.x < sJoint.x + cHead.GetLeft() - 2) || (s.x > sJoint.x + cHead.GetRight() + 2))
		{
			cBare.Set(s.At(), s.t);
		}
	}
	cDone = cBare;
	for (const SPixelOf<SPaint>& s : cHead)
	{
		sAt = s.At() + sJoint;
		if ((s.y < 3) || !cBare.Has(sAt) || (MostOf(s.t) > 60))
		{
			cDone.Set(sAt, s.t);
		}
	}
	return cDone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::PutHeadsOn(const SGuideWanted* psWanted)
{
	const CPixels*	pcRaw;
	CPixels			acSides[FIGURE_SIDES];
	char			szName[PAINTING_NAME];
	int32			i;

	snprintf(szName, PAINTING_NAME, "painted/raw %s", gasPaintedPeople[psWanted->ePerson].szName);
	pcRaw = mcPaintings.Find(szName);
	if (pcRaw == NULL)
	{
		printf("%s x.png: there isn't one\n", szName);
		return false;
	}
	for (i = 0; i < FIGURE_SIDES; i++)
	{
		acSides[i] = PutHeadOnPainted(Crop(*pcRaw, i * PAIR_WIDE, 0, PAIR_WIDE, PAGE_SIZE), GetBorrowedHead(psWanted->ePerson, i != 0), GetHeadJoint(psWanted->ePerson, FP_Standing, 0, i != 0));
	}
	return SavePair(acSides, psWanted->ePerson, "painted");
}


//////////////////////////////////////////////////////////////////////////
//
// And its place on the list.
//
//////////////////////////////////////////////////////////////////////////
void CGuideMaker::AddCell(SCells* psSheet, int32 iCell, const CPixels& cPixels, const SPaintedPlace& sPlace)
{
	SFitted			sFitted;
	SPaintedPlace	sFound;

	sFitted = FitCell(cPixels);
	psSheet->ac[iCell] = sFitted.cPixels;
	sFound = sPlace;
	sFound.iCell = iCell;
	sFound.iLeft = sFitted.iLeft;
	sFound.iUp = sFitted.iUp;
	mcPlaces.Add(sFound);
}


//////////////////////////////////////////////////////////////////////////
//
// Five to a sheet, with how they were painted standing first for the rest to match.
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakePoses(const SGuideWanted* psWanted)
{
	SCells	sSheet;
	CPixels	cHead;
	char	szName[PAINTING_NAME];
	int32	iSheet;
	int32	i;
	int32	j;

	for (i = 0; i < FIGURE_SIDES * POSE_SHEETS; i++)
	{
		iSheet = i % POSE_SHEETS;
		cHead = GetHead(&mcPaintings, psWanted->ePerson, i >= POSE_SHEETS);
		sSheet.ac[0] = FitCell(GetStanding(&mcPaintings, psWanted->ePerson, i >= POSE_SHEETS)).cPixels;
		for (j = 0; j < SHEET_POSES; j++)
		{
			AddCell(&sSheet, j + 1, DrawHeaded(psWanted->ePerson, gaaeSheets[iSheet][j], 0, i >= POSE_SHEETS, cHead).cPixels, {psWanted->ePerson, gaaeSheets[iSheet][j], i >= POSE_SHEETS, 0, iSheet});
		}
		snprintf(szName, PAINTING_NAME, "guides/%s %s %d x", gasPaintedPeople[psWanted->ePerson].szName, GetSideName(i >= POSE_SHEETS), (int)iSheet);
		if (!SaveCells(sSheet, szName))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeArms(const SGuideWanted* psWanted)
{
	CPersonCutout	cCutout;
	SPersonPoses	sPoses;
	SCells			sSheet;
	char			szName[PAINTING_NAME];
	int32			i;

	cCutout.Init(&mcPaintings, psWanted->ePerson, false, &sPoses);
	cCutout.Cut(false);
	sSheet.ac[0] = FitCell(GetStanding(&mcPaintings, psWanted->ePerson, false)).cPixels;
	for (i = 0; i < SHEET_POSES; i++)
	{
		AddCell(&sSheet, i + 1, sPoses.ac[gaeArmPoses[i]], {psWanted->ePerson, gaeArmPoses[i], false, 0, ARM_SHEET});
	}
	snprintf(szName, PAINTING_NAME, "guides/%s front %d x", gasPaintedPeople[psWanted->ePerson].szName, ARM_SHEET);
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of a quarter of a sheet, and how far it was moved to be there.
//
//////////////////////////////////////////////////////////////////////////
static SFitted FitQuarter(const CPixels& cPixels)
{
	SFitted	sFitted;

	sFitted.iLeft = PyFloor(cPixels.GetLeft() + cPixels.GetRight() + 1, 2) - PAIR_WIDE / 2;
	sFitted.iUp = PyFloor(cPixels.GetTop() + cPixels.GetLow() + 1, 2) - PAIR_WIDE / 2;
	sFitted.cPixels = cPixels.Move(-sFitted.iLeft, -sFitted.iUp);
	return sFitted;
}


//////////////////////////////////////////////////////////////////////////
//
// How they were painted standing, and them lying on their back below that, without what's on it.
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeLying(const SGuideWanted* psWanted)
{
	SPaintedPerson	sBare;
	SFitted			sLying;
	CPixels			cPage;
	char			szName[PAINTING_NAME];
	int32			i;

	sBare = gasPaintedPeople[psWanted->ePerson];
	sBare.szPack = NULL;
	sBare.uiWorn &= ~(WN_Bag | WN_BackBox);
	for (i = 0; i < FIGURE_SIDES; i++)
	{
		PutInCell(&cPage, FitQuarter(GetStanding(&mcPaintings, psWanted->ePerson, i != 0)).cPixels, {i * PAIR_WIDE, 0}, PAIR_WIDE, PAIR_WIDE);
		sLying = FitQuarter(DrawPerson(&sBare, FP_Lying, 0, i != 0).cPixels);
		PutInCell(&cPage, sLying.cPixels, {i * PAIR_WIDE, PAIR_WIDE}, PAIR_WIDE, PAIR_WIDE);
		mcPlaces.Add({psWanted->ePerson, FP_Lying, i != 0, 0, 0, 0, sLying.iLeft, sLying.iUp});
	}
	snprintf(szName, PAINTING_NAME, "guides/lie %s x", gasPaintedPeople[psWanted->ePerson].szName);
	return SavePage(cPage, PAGE_SIZE, PAGE_SIZE, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet for each side: how they were painted standing, and the four poses of going down.
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeFalls(const SGuideWanted* psWanted)
{
	SFallCell	sCell;
	CPixels		cPage;
	CPixels		cHead;
	CPixels		cPose;
	char		szName[PAINTING_NAME];
	int32		iLeft;
	int32		iUp;
	int32		iPose;
	int32		i;

	for (i = 0; i < FIGURE_SIDES; i++)
	{
		cPage = CPixels();
		cHead = GetHead(&mcPaintings, psWanted->ePerson, i != 0);
		PutInCell(&cPage, FitCell(GetStanding(&mcPaintings, psWanted->ePerson, i != 0)).cPixels, {0, 0}, CELL_WIDE, CELL_HIGH);
		for (iPose = FP_FallingHit; iPose <= FP_Fallen; iPose++)
		{
			sCell = GetFallCell((EFigurePose)iPose);
			cPose = DrawHeaded(psWanted->ePerson, (EFigurePose)iPose, 0, i != 0, cHead).cPixels;
			iLeft = PyFloor(cPose.GetLeft() + cPose.GetRight() + 1, 2) - sCell.iWide / 2;
			iUp = PyFloor(cPose.GetTop() + cPose.GetLow() + 1, 2) - CELL_HIGH / 2;
			PutInCell(&cPage, cPose.Move(-iLeft, -iUp), {sCell.x, sCell.y}, sCell.iWide, CELL_HIGH);
			mcPlaces.Add({psWanted->ePerson, (EFigurePose)iPose, i != 0, 0, 0, 0, iLeft, iUp});
		}
		snprintf(szName, PAINTING_NAME, "guides/fall %s %s x", gasPaintedPeople[psWanted->ePerson].szName, GetSideName(i != 0));
		if (!SavePage(cPage, PAGE_SIZE, PAGE_SIZE, szName))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeTurned(const SGuideWanted* psWanted)
{
	return MakeTurnedGuide(&mcPaintings, psWanted->ePerson);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeStarts(const SGuideWanted* psWanted)
{
	CPersonCutout	cCutout;
	SPersonPoses	asPoses[FIGURE_SIDES];
	const CPixels*	pcPose;
	EFigurePose		ePose;
	char			szName[PAINTING_NAME];
	int32			iLeft;
	int32			iUp;
	int32			i;

	for (i = 0; i < FIGURE_SIDES; i++)
	{
		cCutout.Init(&mcPaintings, psWanted->ePerson, i != 0, &asPoses[i]);
		cCutout.Cut(true);
	}
	for (i = 0; i < 2 * FIGURE_SIDES; i++)
	{
		ePose = (i < FIGURE_SIDES) ? FP_Walking : FP_Running;
		pcPose = &asPoses[i % FIGURE_SIDES].ac[ePose];
		iLeft = PyFloor(pcPose->GetLeft() + pcPose->GetRight() + 1, 2) - PAIR_WIDE / 2;
		iUp = pcPose->GetLow() - FOOT_ROW;
		snprintf(szName, PAINTING_NAME, "walks/%s %s %s x", gasPaintedPeople[psWanted->ePerson].szName, gasPosePairs[ePose].szName, GetSideName(i % FIGURE_SIDES != 0));
		if (!SavePage(pcPose->Move(-iLeft, -iUp), PAIR_WIDE, PAIR_WIDE, szName))
		{
			return false;
		}
		mcPlaces.Add({psWanted->ePerson, ePose, i % FIGURE_SIDES != 0, 0, 0, 0, iLeft, iUp});
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeStepSheet(EPaintedPerson ePerson, EFigurePose ePose, bool bBack, int32 iSheet, const int32* aiSteps, int32 iSteps)
{
	SCells	sSheet;
	CPixels	cHead;
	char	szName[PAINTING_NAME];
	int32	i;

	cHead = GetHead(&mcPaintings, ePerson, bBack);
	sSheet.ac[0] = FitCell(GetStanding(&mcPaintings, ePerson, bBack)).cPixels;
	for (i = 0; i < iSteps; i++)
	{
		AddCell(&sSheet, i + 1, DrawHeaded(ePerson, ePose, aiSteps[i] - 1, bBack, cHead).cPixels, {ePerson, ePose, bBack, aiSteps[i], iSheet});
	}
	snprintf(szName, PAINTING_NAME, "guides/%s %s %s %d x", gasPaintedPeople[ePerson].szName, (ePose == FP_Walking) ? "walk" : "run", GetSideName(bBack), (int)iSheet);
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Four of the eight on each of two sheets, or those that are to be painted again on another.
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeSteps(const SGuideWanted* psWanted, EFigurePose ePose, bool bBack)
{
	static const int32	aaiSteps[FIGURE_STEPS / STEPS_ON_SHEET][STEPS_ON_SHEET] = {{1, 2, 3, 4}, {5, 6, 7, 8}};

	if (psWanted->iSteps != 0)
	{
		return MakeStepSheet(psWanted->ePerson, ePose, bBack, psWanted->iSheet, psWanted->aiSteps, psWanted->iSteps);
	}
	return MakeStepSheet(psWanted->ePerson, ePose, bBack, 0, aaiSteps[0], STEPS_ON_SHEET) && MakeStepSheet(psWanted->ePerson, ePose, bBack, 1, aaiSteps[1], STEPS_ON_SHEET);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeRuns(const SGuideWanted* psWanted)
{
	return MakeSteps(psWanted, FP_Running, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeWalksBehind(const SGuideWanted* psWanted)
{
	return MakeSteps(psWanted, FP_Walking, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuideMaker::MakeWalksInFront(const SGuideWanted* psWanted)
{
	return MakeSteps(psWanted, FP_Walking, false);
}


//////////////////////////////////////////////////////////////////////////
//
// On people as they were painted, and not as they're mended.
//
//////////////////////////////////////////////////////////////////////////
static bool MakePackGuides(int iNames, char** aszNames)
{
	CPaintedEveryone*	pcEveryone;
	CPackPainter		cPainter;
	bool				bWanted;
	bool				bResult;
	int					i;

	pcEveryone = MakeEveryone(false);
	bResult = pcEveryone != NULL;
	for (const SPaintedPack& sPack : gasPaintedPacks)
	{
		bWanted = iNames == 0;
		for (i = 0; i < iNames; i++)
		{
			bWanted = bWanted || (strcmp(aszNames[i], sPack.szName) == 0);
		}
		if (bResult && bWanted)
		{
			cPainter.Init(pcEveryone->GetPaintings(), &sPack, pcEveryone->GetGame());
			bResult = cPainter.SaveGuide();
		}
	}
	if (pcEveryone != NULL)
	{
		ForgetEveryone(pcEveryone);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePeopleGuides(int iArguments, char** aszArguments)
{
	CGuideMaker	cMaker;

	if (strcmp(aszArguments[0], "packs") == 0)
	{
		return MakePackGuides(iArguments - 1, &aszArguments[1]);
	}
	if (strcmp(aszArguments[0], "things") == 0)
	{
		return MakeThingGuides();
	}
	return cMaker.Init() && cMaker.Make(iArguments, aszArguments);
}

