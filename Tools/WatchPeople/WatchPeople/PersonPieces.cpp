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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "PersonPieces.h"


#define STYLES_BEFORE(x)	(PAINTING_BIT(x) - 1)


//What's worn in each type, a bit for each style.
struct SBodyTypeWear
{
	const char*	szName;
	uint32		uiTops;
	uint32		uiMiddles;
	const char*	aszPieces[PP_Max];		//What each piece is called, or NULL if it can't be chosen.
};


//All there are but nothing on.
static const EPersonDress	gaeDresses[] = {PDR_Street, PDR_Work, PDR_Office, PDR_Police, PDR_Medical, PDR_Home, PDR_Wash, PDR_Bed};


static const SBodyTypeWear	gasBodyTypes[BT_Max] =
{
	{
		"Anyone",
		0,
		0,
		{NULL, NULL, NULL, NULL},
	},
	{
		"Two-piece clothes",
		STYLES_BEFORE(WT_TightSuit) | PAINTING_BIT(WT_MeshTop) | PAINTING_BIT(WT_MedicJacket),
		STYLES_BEFORE(WM_Towel),
		{"Legs", "Top", "Pack", "Head"},
	},
	{
		"Matched set",
		PAINTING_BIT(WT_TightSuit) | PAINTING_BIT(WT_GangJacket),
		PAINTING_BIT(WM_TightTrousers) | PAINTING_BIT(WM_StrappedTrousers),
		{NULL, "Set", "Pack", "Head"},
	},
	{
		"One garment",
		PAINTING_BIT(WT_Coat) | PAINTING_BIT(WT_Dress) | PAINTING_BIT(WT_Robe) | PAINTING_BIT(WT_BoilerSuit) | PAINTING_BIT(WT_PrisonOveralls) | PAINTING_BIT(WT_WarderUniform) | PAINTING_BIT(WT_EnforcerArmour),
		PAINTING_BIT(WM_Coat) | PAINTING_BIT(WM_Dress) | PAINTING_BIT(WM_Robe) | PAINTING_BIT(WM_BoilerSuit) | PAINTING_BIT(WM_PrisonOveralls) | PAINTING_BIT(WM_WarderUniform) | PAINTING_BIT(WM_EnforcerArmour),
		{NULL, "Garment", "Pack", "Head"},
	},
	{
		"Towel",
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Towel),
		{NULL, "Towel", NULL, "Head"},
	},
	{
		"Armour",
		PAINTING_BIT(WT_Armour),
		PAINTING_BIT(WM_Armour),
		{NULL, "Armour", "Pack", NULL},
	},
	{
		"Nothing on",
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Bare),
		{NULL, "Body", NULL, "Head"},
	},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPiecesChoice::Init(void)
{
	eType = BT_Any;
	uiBuild = PB_Man;
	memset(auiPieces, PIECE_ANY, sizeof(auiPieces));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetBodyTypeName(EBodyType eType) { return gasBodyTypes[eType].szName; }
const char* GetPieceName(EBodyType eType, EPaintingPart ePart) { return gasBodyTypes[eType].aszPieces[ePart]; }


//////////////////////////////////////////////////////////////////////////
//
// BT_Any for somebody who's none of them.
//
//////////////////////////////////////////////////////////////////////////
EBodyType GetBodyType(const SPersonWear* psWear)
{
	int32	iType;

	for (iType = BT_Any + 1; iType < BT_Max; iType++)
	{
		if (((gasBodyTypes[iType].uiTops & PAINTING_BIT(psWear->auiStyles[PS_Top])) != 0) && ((gasBodyTypes[iType].uiMiddles & PAINTING_BIT(psWear->auiStyles[PS_Middle])) != 0))
		{
			return (EBodyType)iType;
		}
	}
	return BT_Any;
}


//////////////////////////////////////////////////////////////////////////
//
// What a painted person's piece is worn as by those of a type, a bit for each style.  A top that isn't one of two pieces
// goes with its own legs.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetPieceStyles(uint8 uiPainting, EBodyType eType, EPaintingPart ePart)
{
	const SPersonPainting*	psPainting;
	bool					bGoes;

	psPainting = &gasPersonPaintings[uiPainting];
	switch (ePart)
	{
	case PP_Legs:
		return psPainting->uiMiddles & gasBodyTypes[eType].uiMiddles;
	case PP_Top:
		bGoes = (eType == BT_TwoPiece) || ((psPainting->uiMiddles & gasBodyTypes[eType].uiMiddles) != 0);
		return bGoes ? (psPainting->uiTops & gasBodyTypes[eType].uiTops) : 0;
	case PP_Pack:
		return psPainting->uiPacks;
	default:
		return psPainting->bAlone ? 0 : psPainting->uiHeads;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a painted person's piece can be chosen.
//
//////////////////////////////////////////////////////////////////////////
bool IsPieceOf(uint8 uiPainting, EBodyType eType, uint8 uiBuild, EPaintingPart ePart)
{
	return (gasPersonPaintings[uiPainting].uiBuild == uiBuild) && (GetPieceName(eType, ePart) != NULL) && (GetPieceStyles(uiPainting, eType, ePart) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Who was painted with it, and what it's worn as.
//
//////////////////////////////////////////////////////////////////////////
void AppendPiece(CChars* pszDest, uint8 uiPainting, EBodyType eType, EPaintingPart ePart)
{
	static const EPersonSlot	aeSlots[PP_Max] = {PS_Middle, PS_Top, PS_Pack, PS_Head};
	const SPersonSlot*			psSlot;
	uint32						uiStyles;
	int32						iSaid;
	uint8						uiStyle;

	psSlot = &gasPersonSlots[aeSlots[ePart]];
	uiStyles = GetPieceStyles(uiPainting, eType, ePart);
	pszDest->Append(gasPersonPaintings[uiPainting].szName);
	if (((eType == BT_Towel) || (eType == BT_Bare)) && (ePart == PP_Top))
	{
		return;		//It's bare as a top, and there's nothing else to say.
	}
	iSaid = 0;
	for (uiStyle = 0; uiStyle < psSlot->uiStyles; uiStyle++)
	{
		if ((uiStyles & PAINTING_BIT(uiStyle)) != 0)
		{
			if (iSaid == PIECES_MOST_STYLES)
			{
				pszDest->Append("...");
				return;
			}
			pszDest->Append((iSaid == 0) ? ": " : ", ")->Append(psSlot->paszStyles[uiStyle]);
			iSaid++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose piece a name is, PAINTING_NONE for "none" and PIECE_ANY for nobody's.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindPiece(const char* szName)
{
	uint8	ui;

	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (StringCompare(gasPersonPaintings[ui].szName, szName) == 0)
		{
			return ui;
		}
	}
	return (uint8)((StringCompare(szName, "none") == 0) ? PAINTING_NONE : PIECE_ANY);
}


//////////////////////////////////////////////////////////////////////////
//
// Whose pieces someone's put together from.
//
//////////////////////////////////////////////////////////////////////////
void AppendPieces(CChars* pszDest, CPersonPaintings* pcPaintings, const SPersonWear* psWear)
{
	SPaintedWear	sPainted;
	uint8			uiPack;

	if (!pcPaintings->Find(psWear, &sPainted))
	{
		pszDest->Append("Not painted");
		return;
	}
	uiPack = sPainted.auiPaintings[PP_Pack];
	pszDest->Append("Head: ")->Append(gasPersonPaintings[sPainted.auiPaintings[PP_Head]].szName);
	pszDest->Append(", top: ")->Append(gasPersonPaintings[sPainted.auiPaintings[PP_Top]].szName);
	pszDest->Append(", legs: ")->Append(gasPersonPaintings[sPainted.auiPaintings[PP_Legs]].szName);
	pszDest->Append(", pack: ")->Append((uiPack != PAINTING_NONE) ? gasPersonPaintings[uiPack].szName : ((psWear->auiStyles[PS_Pack] == PERSON_NO_PACK) ? "none" : "not painted"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPiece(uint8 uiWanted, uint8 uiPainting)
{
	return (uiWanted == PIECE_ANY) || (uiWanted == uiPainting);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what someone has on comes out as what's chosen, by the city's own way of choosing whose pieces they get.
//
//////////////////////////////////////////////////////////////////////////
bool IsPutTogetherAs(CPersonPaintings* pcPaintings, const SPersonWear* psWear, const SPiecesChoice* psChoice)
{
	SPaintedWear	sPainted;
	int32			iPart;

	if ((psWear->uiBuild != psChoice->uiBuild) || (GetBodyType(psWear) != psChoice->eType) || !pcPaintings->Find(psWear, &sPainted))
	{
		return false;
	}
	for (iPart = 0; iPart < PP_Max; iPart++)
	{
		if ((GetPieceName(psChoice->eType, (EPaintingPart)iPart) != NULL) && !IsPiece(psChoice->auiPieces[iPart], sPainted.auiPaintings[iPart]))
		{
			return false;
		}
	}
	//A pack that nobody's painted with isn't the same as none.
	return (psChoice->auiPieces[PP_Pack] != PAINTING_NONE) || (psWear->auiStyles[PS_Pack] == PERSON_NO_PACK);
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone of the first PIECES_NUMBERS numbers who's put together as what's chosen, once at each age that they are, in the
// first clothes that do it.  Their paces aren't set.
//
//////////////////////////////////////////////////////////////////////////
void FindPeopleOf(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, CArrayTemplate<SStagePerson>* pasDest)
{
	SStagePerson	sPerson;
	SPersonWear		sWear;
	int32			iAge;
	size			ui;

	memset(&sPerson, 0, sizeof(SStagePerson));
	sPerson.bWoman = psChoice->uiBuild == PB_Woman;
	for (sPerson.uiPerson = 0; sPerson.uiPerson < PIECES_NUMBERS; sPerson.uiPerson++)
	{
		for (iAge = AG_Child; iAge < AG_Max; iAge++)
		{
			if (((iAge == AG_Child) != (psChoice->uiBuild == PB_Child)) || ((psChoice->eType == BT_Bare) && (iAge < AG_Grown)))
			{
				continue;
			}
			sPerson.eAge = (EPersonAge)iAge;
			MakePersonWear(&sWear, sPerson.uiPerson, sPerson.eAge, sPerson.bWoman);
			if (psChoice->eType == BT_Bare)
			{
				sPerson.eDress = PDR_Bare;
				DressPerson(&sWear, sPerson.uiPerson, sPerson.eAge, sPerson.eDress);
				if (IsPutTogetherAs(pcPaintings, &sWear, psChoice))
				{
					pasDest->Add(&sPerson);
				}
				continue;
			}
			for (ui = 0; ui < sizeof(gaeDresses) / sizeof(EPersonDress); ui++)
			{
				sPerson.eDress = gaeDresses[ui];
				DressPerson(&sWear, sPerson.uiPerson, sPerson.eAge, sPerson.eDress);
				if (IsPutTogetherAs(pcPaintings, &sWear, psChoice))
				{
					pasDest->Add(&sPerson);
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Any of the first PIECES_NUMBERS numbers, as likely to be a man as a woman or a child, at any age and in any clothes.  Their
// pace isn't set.
//
//////////////////////////////////////////////////////////////////////////
void PickAnyone(CRandom* pcRandom, SStagePerson* psPerson)
{
	int32	iBuild;

	iBuild = pcRandom->Next(0, PB_Max - 1);
	psPerson->uiPerson = (uint32)pcRandom->Next(0, PIECES_NUMBERS - 1);
	psPerson->eAge = (iBuild == PB_Child) ? AG_Child : (EPersonAge)pcRandom->Next(AG_Teen, AG_Max - 1);
	psPerson->bWoman = iBuild == PB_Woman;
	psPerson->eDress = gaeDresses[pcRandom->Next(0, sizeof(gaeDresses) / sizeof(EPersonDress) - 1)];
	psPerson->bGiven = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The cloths that a top's and legs' styles come out as somebody's in.  What isn't two pieces is all one cloth.  False if
// there are none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindBodyCloths(CPersonPaintings* pcPaintings, SPersonWear* psWear, EBodyType eType, uint8 uiTop, uint8 uiLegs)
{
	SPaintedWear	sPainted;
	uint8			uiTopCloth;
	uint8			uiCloth;

	for (uiTopCloth = 0; uiTopCloth < PERSON_CLOTHS; uiTopCloth++)
	{
		for (uiCloth = 0; uiCloth < PERSON_CLOTHS; uiCloth++)
		{
			if ((eType != BT_TwoPiece) && (uiCloth != uiTopCloth))
			{
				continue;
			}
			psWear->auiCloths[PS_Top] = uiTopCloth;
			psWear->auiCloths[PS_Middle] = uiCloth;
			psWear->auiCloths[PS_Legs] = uiCloth;
			pcPaintings->Find(psWear, &sPainted);
			if ((sPainted.auiPaintings[PP_Top] == uiTop) && (sPainted.auiPaintings[PP_Legs] == uiLegs))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts on clothes that come out as somebody's top and somebody's legs.  False if none do.
//
//////////////////////////////////////////////////////////////////////////
static bool WearBody(CPersonPaintings* pcPaintings, SPersonWear* psWear, EBodyType eType, uint8 uiTop, uint8 uiLegs)
{
	uint32	uiTops;
	uint32	uiMiddles;
	uint8	uiFeet;
	uint8	uiStyle;
	uint8	uiMiddle;

	uiTops = GetPieceStyles(uiTop, eType, PP_Top);
	uiMiddles = GetPieceStyles(uiLegs, eType, PP_Legs);
	uiFeet = 0;
	while ((uiFeet < WL_Max - 1) && ((gasPersonPaintings[uiLegs].uiLegs & PAINTING_BIT(uiFeet)) == 0))
	{
		uiFeet++;
	}
	psWear->auiStyles[PS_Legs] = uiFeet;
	for (uiStyle = 0; uiStyle < WT_Max; uiStyle++)
	{
		for (uiMiddle = 0; uiMiddle < WM_Max; uiMiddle++)
		{
			if (((uiTops & PAINTING_BIT(uiStyle)) == 0) || ((uiMiddles & PAINTING_BIT(uiMiddle)) == 0))
			{
				continue;
			}
			psWear->auiStyles[PS_Top] = uiStyle;
			psWear->auiStyles[PS_Middle] = uiMiddle;
			if (IsWearRight(psWear) && FindBodyCloths(pcPaintings, psWear, eType, uiTop, uiLegs))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for a head or a pack.
//
//////////////////////////////////////////////////////////////////////////
static bool WearOver(CPersonPaintings* pcPaintings, SPersonWear* psWear, EPersonSlot eSlot, EPaintingPart ePart, uint8 uiPainting)
{
	SPaintedWear	sPainted;
	uint32			uiStyles;
	uint8			uiStyle;
	uint8			uiCloth;

	uiStyles = GetPieceStyles(uiPainting, BT_TwoPiece, ePart);
	for (uiStyle = 0; uiStyle < gasPersonSlots[eSlot].uiStyles; uiStyle++)
	{
		if ((uiStyles & PAINTING_BIT(uiStyle)) == 0)
		{
			continue;
		}
		for (uiCloth = 0; uiCloth < PERSON_CLOTHS; uiCloth++)
		{
			psWear->auiStyles[eSlot] = uiStyle;
			psWear->auiCloths[eSlot] = uiCloth;
			pcPaintings->Find(psWear, &sPainted);
			if (sPainted.auiPaintings[ePart] == uiPainting)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts on the first top and legs there are that are what's chosen.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
static bool WearChosenBody(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, SPersonWear* psWear)
{
	uint8	uiTop;
	uint8	uiLegs;
	bool	bLegs;

	for (uiTop = 0; uiTop < PERSON_PAINTINGS; uiTop++)
	{
		if (!IsPiece(psChoice->auiPieces[PP_Top], uiTop) || !IsPieceOf(uiTop, psChoice->eType, psChoice->uiBuild, PP_Top))
		{
			continue;
		}
		for (uiLegs = 0; uiLegs < PERSON_PAINTINGS; uiLegs++)
		{
			bLegs = (psChoice->eType == BT_TwoPiece) ? (IsPiece(psChoice->auiPieces[PP_Legs], uiLegs) && IsPieceOf(uiLegs, psChoice->eType, psChoice->uiBuild, PP_Legs)) : (uiLegs == uiTop);
			if (bLegs && WearBody(pcPaintings, psWear, psChoice->eType, uiTop, uiLegs))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for the head.  Armour's is its own, and is a helmet.
//
//////////////////////////////////////////////////////////////////////////
static bool WearChosenHead(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, SPersonWear* psWear)
{
	uint8	ui;

	if (psChoice->eType == BT_Armour)
	{
		psWear->auiStyles[PS_Head] = WH_Helmet;
		return true;
	}
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (IsPiece(psChoice->auiPieces[PP_Head], ui) && IsPieceOf(ui, psChoice->eType, psChoice->uiBuild, PP_Head) && WearOver(pcPaintings, psWear, PS_Head, PP_Head, ui))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes someone who's put together as what's chosen though nobody in the city wears it, with their own number's skin and
// hair.  They're grown unless they're a child, as some of it is only for whoever is.  False if the city couldn't draw it.
//
//////////////////////////////////////////////////////////////////////////
bool MakePersonOf(CPersonPaintings* pcPaintings, const SPiecesChoice* psChoice, SStagePerson* psPerson)
{
	SPersonWear	sWear;
	uint8		uiPack;

	psPerson->eAge = (psChoice->uiBuild == PB_Child) ? AG_Child : AG_Grown;
	psPerson->bWoman = psChoice->uiBuild == PB_Woman;
	psPerson->eDress = (psChoice->eType == BT_Towel) ? PDR_Wash : ((psChoice->eType == BT_Bare) ? PDR_Bare : PDR_Street);
	MakePersonWear(&sWear, psPerson->uiPerson, psPerson->eAge, psPerson->bWoman);
	sWear.auiStyles[PS_Pack] = PERSON_NO_PACK;
	if (!WearChosenBody(pcPaintings, psChoice, &sWear) || !WearChosenHead(pcPaintings, psChoice, &sWear))
	{
		return false;
	}
	uiPack = psChoice->auiPieces[PP_Pack];
	if ((uiPack < PERSON_PAINTINGS) && !WearOver(pcPaintings, &sWear, PS_Pack, PP_Pack, uiPack))
	{
		return false;
	}
	psPerson->bGiven = true;
	psPerson->sGiven = sWear;
	return IsPutTogetherAs(pcPaintings, &sWear, psChoice);
}

