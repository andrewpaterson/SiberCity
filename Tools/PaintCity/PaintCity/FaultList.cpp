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
#include <math.h>
#include "FaultFinder.h"
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "TextFiles.h"
#include "SiberCityLib/CityNumbers.h"


#define FAULT_ACROSS	11			//Pictures in a row.
#define WORST_SHOWN		12
#define WORST_SIXTH		.84
#define PIECE_KINDS		18			//Of each person: heads, tops and legs, from both sides, walking, running and in the other poses; and a head more.


//Bodies, skirts, limbs, hands and heads are each beside their own sort.
enum EFaultSort
{
	FS_Head,
	FS_Skirt,
	FS_Big,
	FS_Hand,
	FS_Limb,

	FS_Max,
};


//How bad a piece of somebody is by one check.
struct SPieceSize
{
	int32	iPiece;
	float64	fSize;
};


//Something that's been found by eye, in the pictures as they were before anybody was mended.
struct SKnownFault
{
	const char*		szWhat;
	EPaintedPerson	eWho;
	ECutPart		ePart;
	bool			bBack;
	uint32			uiChecks;		//Which would say so.
};


//Pictures of somebody that are suspected together: from one side, doing one thing, in their own things or on or under another's.
struct SFaultView
{
	bool			bBack;
	EFaultAct		eAct;
	EPaintedPerson	eOn;
	ECutPart		ePart;			//Only if it's on somebody.
};


#define CHECK_BIT(e)	(1u << (e))


static const char* const	gaszPartNames[CP_Max] = {"legs", "top", "pack", "head"};
static const char* const	gaszActs[FA_Max] = {"Walking", "Running", "Poses"};


static const SKnownFault	gasKnownFaults[] =
{
	{"long hair flickers on the back", PN_Gangwoman, CP_Head, true, CHECK_BIT(FC_Order)},
	{"eyes under goggles", PN_Pilot, CP_Head, false, CHECK_BIT(FC_Eyes)},
	{"eyes under goggles", PN_Medicoveralls, CP_Head, false, CHECK_BIT(FC_Eyes)},
	{"odd eyes", PN_Drifter, CP_Head, false, CHECK_BIT(FC_Eyes)},
	{"eyes take the hair's dye", PN_Executive, CP_Head, false, CHECK_BIT(FC_Eyes)},
	{"strides jump", PN_Meshwoman2, CP_Legs, true, CHECK_BIT(FC_Stride)},
	{"black boot, and mesh that comes and goes", PN_Meshwoman2, CP_Legs, true, CHECK_BIT(FC_Changes) | CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Light)},
	{"the vest's V neck comes and goes", PN_Meshwoman, CP_Top, true, CHECK_BIT(FC_Changes) | CHECK_BIT(FC_Moves)},
	{"rust taken as skin", PN_Workwoman, CP_Top, true, CHECK_BIT(FC_Marked) | CHECK_BIT(FC_Skin)},
	{"scraps of trousers", PN_Workwoman, CP_Top, false, CHECK_BIT(FC_Scraps) | CHECK_BIT(FC_Marked)},
	{"hands change size", PN_Teenager, CP_Top, false, CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Marked) | CHECK_BIT(FC_Changes)},
	{"gloved behind and bare in front", PN_Teenager, CP_Top, false, CHECK_BIT(FC_Views)},
	{"brown patches in the skirt", PN_Grandmother, CP_Legs, false, CHECK_BIT(FC_Changes) | CHECK_BIT(FC_Marked) | CHECK_BIT(FC_Moves)},
	{"boots in front and bare behind", PN_Grandmother, CP_Legs, false, CHECK_BIT(FC_Views)},
	{"bare arms change shape", PN_Homeman, CP_Top, true, CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Missing) | CHECK_BIT(FC_Changes)},
	{"the shoulder pops", PN_Meshman, CP_Top, true, CHECK_BIT(FC_Changes) | CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Marked) | CHECK_BIT(FC_Missing)},
	{"the stripe jumps", PN_Suitman, CP_Legs, true, CHECK_BIT(FC_Changes)},
	{"a collar for skin", PN_Gangman2, CP_Head, false, CHECK_BIT(FC_Marked)},
	{"the bare hand's a block and then a mitt", PN_Mechanic, CP_Top, false, CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Marked)},
	{"the hand turns white", PN_Scavenger, CP_Top, false, CHECK_BIT(FC_Glints)},
	{"grey patch on the hip", PN_Teenager, CP_Legs, false, CHECK_BIT(FC_Filled) | CHECK_BIT(FC_Changes)},
	{"the skirt splits", PN_Teenager, CP_Legs, false, CHECK_BIT(FC_Splits)},
	{"the dress splits", PN_Singer, CP_Legs, false, CHECK_BIT(FC_Splits)},
	{"one pale knee and one brown", PN_Operator, CP_Legs, false, CHECK_BIT(FC_Changes) | CHECK_BIT(FC_Skin) | CHECK_BIT(FC_Views)},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetSort(const SFault* psFault)
{
	EFaultSort	eSort;

	eSort = FS_Limb;
	if (psFault->ePart == CP_Head)
	{
		eSort = FS_Head;
	}
	else if (strcmp(psFault->szLimb, GetLimbName(LB_Skirt)) == 0)
	{
		eSort = FS_Skirt;
	}
	else if ((strcmp(psFault->szLimb, GetLimbName(LB_Body)) == 0) || (strcmp(psFault->szLimb, GetLimbName(LB_Seat)) == 0))
	{
		eSort = FS_Big;
	}
	else if (strstr(psFault->szLimb, "hand") != NULL)
	{
		eSort = FS_Hand;
	}
	return (psFault->eCheck * 2 + (psFault->eAct == FA_Poses)) * FS_Max + eSort;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPiece(const SFault* psFault)
{
	return ((psFault->eWho * CP_Max + psFault->ePart) * FIGURE_SIDES + psFault->bBack) * FA_Max + psFault->eAct;
}


//////////////////////////////////////////////////////////////////////////
//
// How big the worst sixth of everybody's are. Those that nothing was found of are 0.
//
//////////////////////////////////////////////////////////////////////////
static float64 FindBad(const CListOf<SPieceSize>& cSizes, int32 iSort)
{
	CListOf<float64>	cSorted;
	EFaultCheck			eCheck;
	int32				iPieces;
	int32				iAt;

	eCheck = (EFaultCheck)(iSort / FS_Max / 2);
	if (eCheck == FC_Eyes)
	{
		return 6;
	}
	for (const SPieceSize& s : cSizes)
	{
		cSorted.Add(s.fSize);
	}
	cSorted.Sort([](float64 a, float64 b) { return a < b; });
	iPieces = Greater((PN_Whole - 1) * ((iSort / FS_Max % 2 != 0) ? 2 : 4), (int32)cSorted.Num());
	iAt = (int32)(iPieces * WORST_SIXTH) - (iPieces - (int32)cSorted.Num());
	return PyGreater((iAt < 0) ? 0 : cSorted[iAt], gasFaultChecks[eCheck].fLeast * 1.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SetBad(CFaults* pcFaults)
{
	CListOf<SPieceSize>	acSizes[FC_Max * 2 * FS_Max];
	SPieceSize*			psSize;
	float64				afBad[FC_Max * 2 * FS_Max];
	int32				i;

	for (const SFault& s : *pcFaults)
	{
		psSize = NULL;
		for (SPieceSize& sSize : acSizes[GetSort(&s)])
		{
			psSize = (sSize.iPiece == GetPiece(&s)) ? &sSize : psSize;
		}
		if (psSize == NULL)
		{
			acSizes[GetSort(&s)].Add({GetPiece(&s), s.fSize});
		}
		else
		{
			psSize->fSize = PyGreater(psSize->fSize, s.fSize);
		}
	}
	for (i = 0; i < FC_Max * 2 * FS_Max; i++)
	{
		afBad[i] = acSizes[i].IsEmpty() ? 1 : FindBad(acSizes[i], i);
	}
	for (SFault& s : *pcFaults)
	{
		s.fBad = RoundTo(s.fSize / afBad[GetSort(&s)], 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As bad as the worst that's said of it, and .3 of the worst that each of the other checks says. Its faults are the worst
// first.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetPieceBad(const CFaults& cFaults)
{
	float64	fRest;
	uint32	uiSaid;
	size	ui;

	uiSaid = CHECK_BIT(cFaults[0].eCheck);
	fRest = 0;
	for (ui = 1; ui < cFaults.Num(); ui++)
	{
		if ((uiSaid & CHECK_BIT(cFaults[ui].eCheck)) == 0)
		{
			uiSaid |= CHECK_BIT(cFaults[ui].eCheck);
			fRest += cFaults[ui].fBad;
		}
	}
	return RoundTo(cFaults[0].fBad + .3 * fRest, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFaultyPieces GatherPieces(const CFaults& cFaults)
{
	CFaultyPieces	cPieces;
	CListOf<int32>	ciPieces;
	CFaults			cSized;
	size			ui;

	cSized = cFaults;
	for (ui = 0; ui < cSized.Num(); ui++)
	{
		cSized[ui].uiFound = ui;
	}
	SetBad(&cSized);
	for (const SFault& s : cSized)
	{
		for (ui = 0; (ui < ciPieces.Num()) && (ciPieces[ui] != GetPiece(&s)); ui++)
		{
		}
		if (ui == ciPieces.Num())
		{
			ciPieces.Add(GetPiece(&s));
			cPieces.Add({0, s.eWho, s.ePart, s.bBack, s.eAct, CFaults()});
		}
		cPieces[ui].cFaults.Add(s);
	}
	for (SFaultyPiece& sPiece : cPieces)
	{
		sPiece.cFaults.Sort([](const SFault& a, const SFault& b) { return a.fBad > b.fBad; });
		sPiece.fBad = GetPieceBad(sPiece.cFaults);
	}
	cPieces.Sort([](const SFaultyPiece& a, const SFaultyPiece& b) { return a.fBad > b.fBad; });
	return cPieces;
}


//////////////////////////////////////////////////////////////////////////
//
// The worst, and the rest that are worth saying.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPiece(CChars* pszDest, const SFaultyPiece* psPiece)
{
	char	szLine[FAULT_NOTE * 2];
	char	szSteps[FAULT_NOTE];
	int32	iLength;
	int32	i;
	size	ui;

	snprintf(szLine, sizeof(szLine), "%5.2f  %-14s %-5s %-9s %s\n", psPiece->fBad, gasPaintedPeople[psPiece->eWho].szName, gaszPartNames[psPiece->ePart], psPiece->bBack ? "behind" : "in front", gaszActs[psPiece->eAct]);
	pszDest->Append(szLine);
	for (ui = 0; ui < psPiece->cFaults.Num(); ui++)
	{
		const SFault*	psFault = &psPiece->cFaults[ui];

		if ((ui != 0) && (psFault->fBad < SEEN_FAULT))
		{
			continue;
		}
		szSteps[0] = 0;
		iLength = (psFault->uiSteps == 0) ? 0 : snprintf(szSteps, FAULT_NOTE, "steps");
		for (i = 0; i < 32; i++)
		{
			if ((psFault->uiSteps & (1u << i)) != 0)
			{
				iLength += snprintf(&szSteps[iLength], FAULT_NOTE - iLength, " %d", (int)i);
			}
		}
		snprintf(szLine, sizeof(szLine), "         %5.2f %-8s %-8s %-17s %s\n", psFault->fBad, gasFaultChecks[psFault->eCheck].szName, psFault->szLimb, szSteps, psFault->szNote);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that are worth a look.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFaults(const CFaultyPieces& cPieces)
{
	CChars		szText;
	bool		bResult;

	szText.Init();
	for (const SFaultCheck& s : gasFaultChecks)
	{
		if (s.szWhy != NULL)
		{
			szText.Append(s.szName)->Append(": ")->Append(s.szWhy)->Append("\n");
		}
	}
	for (const SFaultyPiece& s : cPieces)
	{
		szText.Append("\n");
		AppendPiece(&szText, &s);
	}
	szText.Append("\n");
	bResult = MakeFolder(LOOK_FOLDER "faults") && WriteChanged(LOOK_FOLDER FAULT_FOLDER "list.txt", &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The first three things that say so, or false if nothing does.
//
//////////////////////////////////////////////////////////////////////////
static bool ListKnown(const SKnownFault* psKnown, const CFaultyPieces& cPieces)
{
	int32	iSaid;
	size	ui;

	printf("%-44s %-14s ", psKnown->szWhat, gasPaintedPeople[psKnown->eWho].szName);
	iSaid = 0;
	for (ui = 0; ui < cPieces.Num(); ui++)
	{
		if ((cPieces[ui].eWho != psKnown->eWho) || (cPieces[ui].ePart != psKnown->ePart) || (cPieces[ui].bBack != psKnown->bBack) || (cPieces[ui].eAct != FA_Walking))
		{
			continue;
		}
		for (const SFault& s : cPieces[ui].cFaults)
		{
			if (((psKnown->uiChecks & CHECK_BIT(s.eCheck)) != 0) && (s.fBad >= SEEN_FAULT))
			{
				if (iSaid == 0)
				{
					printf("%4d  ", (int)ui + 1);
				}
				if (iSaid < 3)
				{
					printf("%s%s %s %.1f", (iSaid == 0) ? "" : "; ", gasFaultChecks[s.eCheck].szName, s.szLimb, s.fBad);
				}
				iSaid++;
			}
		}
	}
	printf((iSaid == 0) ? "NOT FOUND\n" : "\n");
	return iSaid != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it finds everything that's been found by eye, which it has to before the rest of its list is believed.
//
//////////////////////////////////////////////////////////////////////////
static bool CheckKnown(const CFaultyPieces& cPieces)
{
	int32	iFound;
	int32	iKnown;

	iFound = 0;
	iKnown = sizeof(gasKnownFaults) / sizeof(SKnownFault);
	printf("%-44s %-14s where on the list of %d, and what said so\n", "found by eye", "whose", (int)cPieces.Num());
	for (const SKnownFault& s : gasKnownFaults)
	{
		iFound += ListKnown(&s, cPieces);
	}
	printf("%d of %d\n", (int)iFound, (int)iKnown);
	return iFound == iKnown;
}


//////////////////////////////////////////////////////////////////////////
//
// As Python has them in order: from in front first, and the rest by name.
//
//////////////////////////////////////////////////////////////////////////
static bool IsViewBefore(const SFaultView& a, const SFaultView& b)
{
	int32	iOrder;

	if (a.bBack != b.bBack)
	{
		return b.bBack;
	}
	iOrder = strcmp(gaszActs[a.eAct], gaszActs[b.eAct]);
	if ((iOrder == 0) && (a.eOn != b.eOn))
	{
		iOrder = (a.eOn == PN_None) ? -1 : (b.eOn == PN_None) ? 1 : strcmp(gasPaintedPeople[a.eOn].szName, gasPaintedPeople[b.eOn].szName);
	}
	return (iOrder != 0) ? (iOrder < 0) : ((a.ePart == CP_Head) && (b.ePart == CP_Legs));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInView(const SFault* psFault, const SFaultView* psView)
{
	return (psFault->bBack == psView->bBack) && (psFault->eAct == psView->eAct) && (psFault->eOn == psView->eOn) && ((psView->eOn == PN_None) || (psFault->ePart == psView->ePart));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CListOf<SFaultView> FindViews(const CFaults& cFaults)
{
	CListOf<SFaultView>	cViews;
	bool				bNew;

	for (const SFault& s : cFaults)
	{
		bNew = true;
		for (const SFaultView& sView : cViews)
		{
			bNew = bNew && !IsInView(&s, &sView);
		}
		if (bNew)
		{
			cViews.Add({s.bBack, s.eAct, s.eOn, (s.eOn == PN_None) ? CP_None : s.ePart});
		}
	}
	cViews.Sort(IsViewBefore);
	return cViews;
}


//////////////////////////////////////////////////////////////////////////
//
// Draws somebody as they are, and faded with what's suspected in its check's colour.
//
//////////////////////////////////////////////////////////////////////////
class CFaultPictures
{
protected:
	CPaintedEveryone*	mpcEveryone;
	CPeopleViewer		mcViewer;

public:
	void	Init(CPaintedEveryone* pcEveryone);
	bool	Save(EPaintedPerson ePerson, CFaults cFaults) const;		//Each way that they're suspected.

protected:
	void	AddView(CViewRows* pcRows, EPaintedPerson ePerson, const CFaults& cFaults, const SFaultView* psView) const;
	bool	Mark(CViewRow* pcFaded, const SFault* psFault, const SFaultView* psView, EPaintedPerson eTop) const;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultPictures::Init(CPaintedEveryone* pcEveryone)
{
	mpcEveryone = pcEveryone;
	mcViewer.Init(pcEveryone->GetPaintings(), pcEveryone->GetGame());
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's nothing of it to mark. A head's is on every one.
//
//////////////////////////////////////////////////////////////////////////
bool CFaultPictures::Mark(CViewRow* pcFaded, const SFault* psFault, const SFaultView* psView, EPaintedPerson eTop) const
{
	const SGameJoints*	psJoints;
	SPoint				sAt;
	int32				iPicture;
	bool				bMarked;

	bMarked = false;
	for (const SFaultMark& s : psFault->cMarks)
	{
		for (iPicture = 0; iPicture < (int32)pcFaded->Num(); iPicture++)
		{
			sAt = s.sAt;
			if (s.ePart == CP_Head)
			{
				psJoints = &mpcEveryone->GetGame(eTop, psView->bBack)->Get((psView->eAct == FA_Poses) ? GetFaultPose(iPicture) : (psView->eAct == FA_Walking) ? FP_Walking : FP_Running, (psView->eAct == FA_Poses) ? 0 : iPicture + 1)->sJoints;
				sAt = sAt + psJoints->sHips + psJoints->sHead + SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
			}
			else if ((s.iStep != iPicture + 1) || ((psFault->uiSteps & (1u << s.iStep)) == 0))
			{
				continue;
			}
			(*pcFaded)[iPicture].Set(sAt, gasFaultChecks[psFault->eCheck].sMark);
			bMarked = true;
		}
	}
	return bMarked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultPictures::AddView(CViewRows* pcRows, EPaintedPerson ePerson, const CFaults& cFaults, const SFaultView* psView) const
{
	SMixedPerson	sPerson;
	CViewRow		cAsIs;
	CViewRow		cFaded;
	EFigurePose		ePose;
	int32			iPictures;
	int32			i;
	bool			bMarked;

	sPerson = Alone(ePerson);
	if (psView->eOn != PN_None)
	{
		sPerson.eTop = psView->eOn;
		sPerson.eLegs = (psView->ePart == CP_Head) ? psView->eOn : ePerson;
	}
	iPictures = (psView->eAct == FA_Poses) ? NumFaultPoses() : FIGURE_STEPS;
	for (i = 0; i < iPictures; i++)
	{
		ePose = (psView->eAct == FA_Poses) ? GetFaultPose(i) : (psView->eAct == FA_Walking) ? FP_Walking : FP_Running;
		cAsIs.Add(mcViewer.Draw(sPerson, ePose, (psView->eAct == FA_Poses) ? GetShownStep(ePose) : i + 1, psView->bBack));
	}
	cFaded = cAsIs;
	for (CPixels& cPixels : cFaded)
	{
		for (SPixelOf<SPaint>& s : cPixels)
		{
			s.t = Darken(s.t, .4);
		}
	}
	bMarked = false;
	for (const SFault& s : cFaults)
	{
		if (IsInView(&s, psView) && (s.eCheck != FC_Light))
		{
			bMarked = Mark(&cFaded, &s, psView, sPerson.eTop) || bMarked;
		}
	}
	for (i = 0; bMarked && (i < iPictures); i += FAULT_ACROSS)
	{
		pcRows->Add(cAsIs.Slice(i, i + FAULT_ACROSS));
		pcRows->Add(cFaded.Slice(i, i + FAULT_ACROSS));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The worst is marked last, over the rest, and of those as bad as each other the last to be found.
//
//////////////////////////////////////////////////////////////////////////
bool CFaultPictures::Save(EPaintedPerson ePerson, CFaults cFaults) const
{
	CViewRows	cRows;
	char		szName[MOST_PATH];

	cFaults.Sort([](const SFault& a, const SFault& b) { return (a.fBad != b.fBad) ? (a.fBad < b.fBad) : (a.uiFound < b.uiFound); });
	for (const SFaultView& s : FindViews(cFaults))
	{
		AddView(&cRows, ePerson, cFaults, &s);
	}
	snprintf(szName, sizeof(szName), FAULT_FOLDER "%s.png", gasPaintedPeople[ePerson].szName);
	return cRows.IsEmpty() || SaveView(cRows, szName, {3, 48, 62, 2, 2});
}


//////////////////////////////////////////////////////////////////////////
//
// All that's been found of each of them that's worth saying, whether or not its piece is on the list.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveFaultPictures(CPaintedEveryone* pcEveryone, const CListOf<EPaintedPerson>& cWho, const CFaultyPieces& cPieces)
{
	CFaultPictures	cPictures;
	CFaults			cFaults;
	bool			bResult;

	cPictures.Init(pcEveryone);
	bResult = true;
	for (EPaintedPerson ePerson : cWho)
	{
		cFaults.Empty();
		for (const SFaultyPiece& sPiece : cPieces)
		{
			for (const SFault& s : sPiece.cFaults)
			{
				if ((sPiece.eWho == ePerson) && (s.fBad >= SEEN_FAULT))
				{
					cFaults.Add(s);
				}
			}
		}
		bResult = cPictures.Save(ePerson, cFaults) && bResult;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's asked for, or the worst of everybody's.
//
//////////////////////////////////////////////////////////////////////////
static void SayFaults(const CFaultyPieces& cPieces, const CListOf<EPaintedPerson>& cWho)
{
	CChars	szText;
	uint64	uiPeople;
	int32	iPieces;
	int32	i;

	szText.Init();
	uiPeople = 0;
	iPieces = 0;
	for (const SFaultyPiece& s : cPieces)
	{
		if (cWho.Has(s.eWho))
		{
			if ((cWho.Num() != PN_Whole - 1) || (iPieces < WORST_SHOWN))
			{
				AppendPiece(&szText, &s);
				szText.Append("\n");
			}
			uiPeople |= 1ull << s.eWho;
			iPieces++;
		}
	}
	printf("%s", szText.Text());
	szText.Kill();
	for (i = 0; uiPeople != 0; uiPeople &= uiPeople - 1)
	{
		i++;
	}
	printf("%d pieces of %d people suspected\n", (int)iPieces, (int)i);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ListFaults(int iArguments, char** aszArguments)
{
	CPaintedEveryone*		pcEveryone;
	CFaultFinder*			pcFinder;
	CFaultyPieces			cPieces;
	CFaultyPieces			cWorst;
	CListOf<EPaintedPerson>	cWho;
	bool					bKnown;
	bool					bResult;

	bKnown = (iArguments == 1) && (strcmp(aszArguments[0], "known") == 0);
	if (!bKnown && !FindPeople(&cWho, iArguments, aszArguments))
	{
		return false;
	}
	pcEveryone = MakeEveryone(!bKnown);
	if (pcEveryone == NULL)
	{
		return false;
	}
	pcFinder = new CFaultFinder;
	pcFinder->Init(pcEveryone, !bKnown);
	cPieces = pcFinder->Find();
	pcFinder->Kill();
	delete pcFinder;
	for (const SFaultyPiece& s : cPieces)
	{
		if (s.fBad >= 1)
		{
			cWorst.Add(s);
		}
	}
	bResult = WriteFaults(cWorst);
	if (bKnown)
	{
		printf("%d of %d pieces suspected\n", (int)cWorst.Num(), (PN_Whole - 1) * (PIECE_KINDS + 1));
		bResult = CheckKnown(cWorst) && bResult;
	}
	else
	{
		bResult = SaveFaultPictures(pcEveryone, cWho, cPieces) && bResult;
		SayFaults(cWorst, cWho);
	}
	ForgetEveryone(pcEveryone);
	return bResult;
}

