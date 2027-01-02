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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityHomes.h"
#include "City.h"
#include "CityOwners.h"
#include "PersonDescription.h"
#include "TableRows.h"


#define PEOPLE_TO_ONE		330		//A city has one corporation to so many people,
#define CORPORATIONS_LEAST	4		//but at least this many,
#define CORPORATIONS_MOST	30		//and at most.
#define BIG_SHOP_POSTS		5		//A shop with so many who work in it is a corporation's.
#define SMALL_STOREYS		3		//A building up to this high may be its shopkeeper's.
#define EMPTY_LAND_CITYS	35		//Of 100 empty lots.
#define NAMED_AFTER_OWNER	30		//Of 100 corporations.
#define RENT_AS_MONEY		4		//How many weeks' rent somebody's reckoned to have beside what they have, as a good home says more of them.
#define PRICE_AS_MONEY		12		//One part in so many of what their own home's worth, for the same.


static const char* const	gaszFirstWords[] =
{
	"Halcyon", "Vantar", "Kestrel", "Ninefold", "Redwater", "Corvane", "Ashgrove", "Solvane", "Tessaly", "Blackfen",
	"Ironmoth", "Palisade", "Quillon", "Ferrovane", "Hollowbrook", "Silvergate", "Umbral", "Ostrava", "Marrow Street", "Lantern",
	"Greywing", "Perigee", "Coldharbour", "Amaranth", "Third River", "Oxbow", "Saltmarsh", "Thornfield", "Evenstar", "Low Harbour",
};


static const char* const	gaszSecondWords[] =
{
	"Biologics", "Heavy Works", "Foundry", "Instruments", "Combine", "Holdings", "Chemical", "Freight", "Textiles", "Polymers",
	"Trust", "Dynamics", "Machine Company", "Provisions", "Estates", "Tissue Works", "Relay", "Ceramics", "Serum Company", "Consolidated",
	"Conduit", "Metals",
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::Init(void)
{
	mpcCity = NULL;
	mpcHomes = NULL;
	masHomes.Init();
	masLots.Init();
	masStalls.Init();
	masCorporations.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::Kill(void)
{
	masCorporations.Kill();
	masStalls.Kill();
	masLots.Kill();
	masHomes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityOwners::Write(CFileWriter* pcFile) { return masHomes.Write(pcFile) && masLots.Write(pcFile) && masStalls.Write(pcFile) && masCorporations.Write(pcFile); }
bool CCityOwners::Read(CFileReader* pcFile) { return masHomes.Read(pcFile) && masLots.Read(pcFile) && masStalls.Read(pcFile) && masCorporations.Read(pcFile); }
size CCityOwners::NumCorporations(void) const { return masCorporations.NumElements(); }
SCorporation* CCityOwners::GetCorporation(size uiCorporation) { return masCorporations.Get(uiCorporation); }
size CCityOwners::NumLots(void) const { return masLots.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SOwner MakeOwner(EOwner eOwner, uint16 uiWhich)
{
	SOwner	sOwner;

	sOwner.uiKind = (uint8)eOwner;
	sOwner.uiPad = 0;
	sOwner.uiWhich = uiWhich;
	return sOwner;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSameOwner(SOwner sOne, SOwner sOther) { return (sOne.uiKind == sOther.uiKind) && (sOne.uiWhich == sOther.uiWhich); }


//////////////////////////////////////////////////////////////////////////
//
// Which city it is that they're of, before anything's asked of them.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::SetCity(CCity* pcCity, CCityHomes* pcHomes)
{
	mpcCity = pcCity;
	mpcHomes = pcHomes;
}


//////////////////////////////////////////////////////////////////////////
//
// What the city itself keeps.
//
//////////////////////////////////////////////////////////////////////////
bool IsCitysUse(uint8 uiUse)
{
	switch (uiUse)
	{
	case LU_Park:
	case LU_School:
	case LU_Clinic:
	case LU_Police:
	case LU_PowerStation:
	case LU_Prison:
	case LU_Canal:
	case LU_Arch:
	case LU_Undercroft:
	case LU_Slip:
		return true;

	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsCitysWork(uint8 uiHomeKind) { return (uiHomeKind == HK_Police) || (uiHomeKind == HK_Hospital) || (uiHomeKind == HK_School) || (uiHomeKind == HK_Station) || (uiHomeKind == HK_Shrine) || (uiHomeKind == HK_Prison); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives there has it, with all that's in it.  The rest are let furnished, but for shacks and squats, which are nobody's to let.
//
//////////////////////////////////////////////////////////////////////////
bool IsOwnedHome(uint8 uiHomeKind)
{
	return (uiHomeKind == HK_House) || (uiHomeKind == HK_OpenPlan) || (uiHomeKind == HK_Penthouse) || (uiHomeKind == HK_Shack) || (uiHomeKind == HK_Squat);
}


//////////////////////////////////////////////////////////////////////////
//
// A new city's.  None of it is by the people's own chances, so whatever they do is what it would have been.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::Make(CCityBehaviour* pcPeople, uint32 uiSeed)
{
	CArrayTemplate<SBigPlace>	asBig;
	size						uiNum;

	masHomes.ReInit();
	masHomes.AddNum(mpcCity->GetRooms()->NumHomes());
	masHomes.Zero();
	masLots.ReInit();
	masLots.AddNum(mpcCity->GetRecords()->NumLots());
	masLots.Zero();
	masStalls.ReInit();
	masStalls.AddNum((size)(mpcHomes->GetOutdoors() - mpcHomes->GetFirstStall()));
	masStalls.Zero();
	masCorporations.ReInit();

	asBig.Init();
	AddPlaces(pcPeople, &asBig);
	uiNum = pcPeople->NumWhos() / PEOPLE_TO_ONE;
	uiNum = (uiNum < CORPORATIONS_LEAST) ? CORPORATIONS_LEAST : ((uiNum > CORPORATIONS_MOST) ? CORPORATIONS_MOST : uiNum);
	AddCorporations(pcPeople, (uiNum > asBig.NumElements()) ? asBig.NumElements() : uiNum, uiSeed);
	ShareOut(&asBig, uiSeed);
	AddLots(uiSeed);
	asBig.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By area: how many work there, and the post that earns the most of those that somebody has, BEHAVIOUR_NONE if nobody has any.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::CountPosts(CCityBehaviour* pcPeople, CArrayTemplate<uint16>* pauiPosts, CArrayTemplate<uint16>* pauiBest)
{
	SPost*	psPost;
	uint16*	puiBest;
	uint16	uiPost;

	pauiPosts->AddNum(mpcHomes->NumAreas());
	pauiPosts->Zero();
	pauiBest->AddNum(mpcHomes->NumAreas());
	memset(pauiBest->GetData(), 0xff, pauiBest->NumElements() * sizeof(uint16));
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		psPost = pcPeople->GetWork()->Get(uiPost);
		if ((psPost->uiWorkplace == BEHAVIOUR_NONE) || (psPost->uiWage == 0) || pcPeople->IsNightMedics(uiPost))
		{
			continue;
		}
		(*pauiPosts->Get(psPost->uiWorkplace))++;
		puiBest = pauiBest->Get(psPost->uiWorkplace);
		if ((psPost->uiWho != BEHAVIOUR_NONE) && ((*puiBest == BEHAVIOUR_NONE) || (psPost->uiWage > pcPeople->GetWork()->Get(*puiBest)->uiWage)))
		{
			*puiBest = uiPost;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every home, and each place of work that isn't a corporation's: the city's own, and small ones, which are whoever's who earns the
// most there.  The rest are put in pasBig.  Where nobody has work there's nobody to have it, and it goes with its building.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::AddPlaces(CCityBehaviour* pcPeople, CArrayTemplate<SBigPlace>* pasBig)
{
	CArrayTemplate<uint16>	auiPosts;
	CArrayTemplate<uint16>	auiBest;
	SHomeArea*				psArea;
	SBigPlace				sBig;
	SOwner*					psOwner;
	uint16					ui;

	auiPosts.Init();
	auiBest.Init();
	CountPosts(pcPeople, &auiPosts, &auiBest);
	for (ui = 0; ui < mpcHomes->NumAreas(); ui++)
	{
		psArea = mpcHomes->GetArea(ui);
		psOwner = GetEntry(ui);
		if (psOwner == NULL)
		{
			continue;
		}
		if (psArea->uiArea == HA_Dwelling)
		{
			*psOwner = MakeOwner(IsOwnedHome(psArea->uiKind) ? OW_Resident : OW_Lot);
		}
		else if (IsCitysWork(psArea->uiKind))
		{
			*psOwner = MakeOwner(OW_City);
		}
		else if (*auiBest.Get(ui) == BEHAVIOUR_NONE)
		{
			*psOwner = MakeOwner(mpcHomes->IsStall(ui) ? OW_City : OW_Lot);
		}
		else if (IsBig(ui, *auiPosts.Get(ui)))
		{
			sBig.uiArea = ui;
			sBig.uiPosts = *auiPosts.Get(ui);
			pasBig->Add(&sBig);
		}
		else
		{
			*psOwner = MakeOwner(OW_Person, pcPeople->GetWork()->Get(*auiBest.Get(ui))->uiWho);
		}
	}
	auiBest.Kill();
	auiPosts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Works and offices are, and shops that aren't small.  A bank, a market hall or a car dealer's is however few it has.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOwners::IsBig(uint16 uiArea, int32 iPosts)
{
	SHomeArea*	psArea;
	uint8		uiRoom;

	psArea = mpcHomes->GetArea(uiArea);
	if ((psArea->uiHome == CITY_NONE) || (psArea->uiKind == HK_Agency))
	{
		return false;
	}
	if (psArea->uiKind != HK_Shop)
	{
		return true;
	}
	uiRoom = mpcCity->GetRooms()->GetRoom(mpcCity->GetRooms()->GetHome(psArea->uiHome)->uiFirstRoom)->uiKind;
	return (iPosts >= BIG_SHOP_POSTS) || (uiRoom == RK_Bank) || (uiRoom == RK_Market) || (uiRoom == RK_Supermarket) || (uiRoom == RK_Showroom);
}


//////////////////////////////////////////////////////////////////////////
//
// Each is one of the richest's, no two of whom live together, and no two have the same first word.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::AddCorporations(CCityBehaviour* pcPeople, size uiNum, uint32 uiSeed)
{
	CArrayTemplate<uint8>	auiHas;		//By household: whether one of them has one.
	SCorporation			sCorporation;
	uint32					uiChance;
	uint16					uiOwner;
	size					ui;

	auiHas.Init();
	auiHas.AddNum(pcPeople->GetHouseholds()->NumHouseholds());
	auiHas.Zero();
	for (ui = 0; ui < uiNum; ui++)
	{
		uiOwner = FindRichest(pcPeople, &auiHas);
		if (uiOwner == BEHAVIOUR_NONE)
		{
			break;
		}
		*auiHas.Get(pcPeople->GetPerson(uiOwner)->uiHousehold) = 1;
		uiChance = HashMix32(uiSeed * 173 + (uint32)ui);
		memset(&sCorporation, 0, sizeof(SCorporation));
		sCorporation.uiOwner = uiOwner;
		sCorporation.uiFirstWord = (uint8)((uiSeed + ui) % NUM_ROWS(gaszFirstWords));
		sCorporation.uiSecondWord = (uint8)((uiChance >> 8) % NUM_ROWS(gaszSecondWords));
		sCorporation.uiNamedAfter = (uint16)((uiChance % 100 < NAMED_AFTER_OWNER) ? pcPeople->GetNamed(uiOwner) : BEHAVIOUR_NONE);
		masCorporations.Add(&sCorporation);
	}
	auiHas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Who has a corporation once uiWho's gone, with nobody to leave it to.  BEHAVIOUR_NONE if nobody else in the city could.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwners::FindNextOwner(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CArrayTemplate<uint8>	auiHas;
	uint16					uiHousehold;
	uint16					uiFound;
	size					ui;

	auiHas.Init();
	auiHas.AddNum(pcPeople->GetHouseholds()->NumHouseholds());
	auiHas.Zero();
	uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
	if (uiHousehold != BEHAVIOUR_NONE)
	{
		*auiHas.Get(uiHousehold) = 1;
	}
	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		uiHousehold = ((masCorporations.Get(ui)->uiFailed == 0) && (masCorporations.Get(ui)->uiOwner != BEHAVIOUR_NONE)) ? pcPeople->GetPerson(masCorporations.Get(ui)->uiOwner)->uiHousehold : (uint16)BEHAVIOUR_NONE;
		if (uiHousehold != BEHAVIOUR_NONE)
		{
			*auiHas.Get(uiHousehold) = 1;
		}
	}
	uiFound = FindRichest(pcPeople, &auiHas);
	auiHas.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The first who's grown of the household that has the most for each of them, of those that aren't in pauiHas.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwners::FindRichest(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiHas)
{
	CHouseholds*	pcHouseholds;
	SHousehold*		psHousehold;
	uint16			uiRichest;
	uint16			uiWho;
	uint16			ui;
	int32			iMost;
	int32			iHas;

	pcHouseholds = pcPeople->GetHouseholds();
	uiRichest = BEHAVIOUR_NONE;
	iMost = -1;
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = pcHouseholds->Get(ui);
		if ((psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE) || (*pauiHas->Get(ui) != 0))
		{
			continue;
		}
		iHas = psHousehold->iMoney / psHousehold->uiPeople + RENT_AS_MONEY * pcHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent + (pcHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan) / PRICE_AS_MONEY;
		for (uiWho = psHousehold->uiFirst; (iHas > iMost) && (uiWho != BEHAVIOUR_NONE); uiWho = pcHouseholds->GetNext(uiWho))
		{
			if (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown)
			{
				uiRichest = uiWho;
				iMost = iHas;
			}
		}
	}
	return uiRichest;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with the most people first, one to each corporation, and then more to those that come first than to the last.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::ShareOut(CArrayTemplate<SBigPlace>* pasBig, uint32 uiSeed)
{
	SBigPlace	sBig;
	size		uiMost;
	size		ui;
	size		uiAt;

	if (masCorporations.NumElements() == 0)
	{
		return;
	}
	for (ui = 0; ui < pasBig->NumElements(); ui++)
	{
		uiMost = ui;
		for (uiAt = ui + 1; (ui < masCorporations.NumElements()) && (uiAt < pasBig->NumElements()); uiAt++)
		{
			uiMost = (pasBig->Get(uiAt)->uiPosts > pasBig->Get(uiMost)->uiPosts) ? uiAt : uiMost;
		}
		sBig = *pasBig->Get(uiMost);
		*pasBig->Get(uiMost) = *pasBig->Get(ui);
		*pasBig->Get(ui) = sBig;
		SetOfArea(sBig.uiArea, MakeOwner(OW_Corporation, (ui < masCorporations.NumElements()) ? (uint16)ui : PickCorporation(HashMix32(uiSeed * 179 + sBig.uiArea))));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwners::PickCorporation(uint32 uiChance)
{
	uint32	uiOne;
	uint32	uiOther;
	size	ui;

	uiOne = (uiChance & 0xffff) % (uint32)masCorporations.NumElements();
	uiOther = (uiChance >> 16) % (uint32)masCorporations.NumElements();
	uiOne = (uiOne < uiOther) ? uiOne : uiOther;
	for (ui = 0; (ui < masCorporations.NumElements()) && (masCorporations.Get(uiOne)->uiFailed != 0); ui++)
	{
		uiOne = (uiOne + 1) % (uint32)masCorporations.NumElements();
	}
	return (uint16)uiOne;
}


//////////////////////////////////////////////////////////////////////////
//
// A building that's all one home is whoever's lives there, a works is its corporation's, and a small one with a shop in it is its
// shopkeeper's.  The rest are corporations', but for what's the city's and some of the land with nothing on it.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::AddLots(uint32 uiSeed)
{
	SCityLot*	psLot;
	SOwner*		psOwner;
	uint32		uiChance;
	uint16		uiKeeper;
	uint16		ui;

	for (ui = 0; ui < masLots.NumElements(); ui++)
	{
		psLot = mpcCity->GetRecords()->GetLot(ui);
		psOwner = masLots.Get(ui);
		uiChance = HashMix32(uiSeed * 181 + ui);
		if (IsCitysUse(psLot->uiUse) || (masCorporations.NumElements() == 0) || ((psLot->uiUse == LU_Vacant) && (uiChance % 100 < EMPTY_LAND_CITYS)))
		{
			*psOwner = MakeOwner(OW_City);
			continue;
		}
		if (FindMostOfLot(ui, psOwner))
		{
			continue;
		}
		uiKeeper = ((psLot->uiStoreys > 0) && (psLot->uiStoreys <= SMALL_STOREYS)) ? FindOnlyShopkeeper(ui) : (uint16)BEHAVIOUR_NONE;
		*psOwner = (uiKeeper != BEHAVIOUR_NONE) ? MakeOwner(OW_Person, uiKeeper) : MakeOwner(OW_Corporation, PickCorporation(HashMix32(uiChance)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the only shop there that's a person's, if nothing in it is a corporation's.  BEHAVIOUR_NONE for nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwners::FindOnlyShopkeeper(uint16 uiLot)
{
	SLotRooms*	psRooms;
	SOwner*		psOwner;
	uint16		uiKeeper;
	uint16		ui;

	psRooms = mpcCity->GetRooms()->GetLot(uiLot);
	uiKeeper = BEHAVIOUR_NONE;
	for (ui = psRooms->uiFirstHome; ui < psRooms->uiFirstHome + psRooms->uiHomes; ui++)
	{
		psOwner = masHomes.Get(ui);
		if ((psOwner->uiKind == OW_Corporation) || ((psOwner->uiKind == OW_Person) && (uiKeeper != BEHAVIOUR_NONE)))
		{
			return BEHAVIOUR_NONE;
		}
		uiKeeper = (psOwner->uiKind == OW_Person) ? psOwner->uiWhich : uiKeeper;
	}
	return uiKeeper;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has all of it where it's a house, and the first firm in it where it's a works or a warehouse.  False if that isn't what it is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOwners::FindMostOfLot(uint16 uiLot, SOwner* psDest)
{
	SLotRooms*	psRooms;
	SCityLot*	psLot;
	uint16		ui;

	psRooms = mpcCity->GetRooms()->GetLot(uiLot);
	psLot = mpcCity->GetRecords()->GetLot(uiLot);
	if ((psRooms->uiHomes == 1) && (masHomes.Get(psRooms->uiFirstHome)->uiKind == OW_Resident) && (psLot->uiUse != LU_Vacant))
	{
		*psDest = MakeOwner(OW_Home, psRooms->uiFirstHome);
		return true;
	}
	if ((psLot->uiUse != LU_Factory) && (psLot->uiUse != LU_Warehouse) && (psRooms->uiHomes != 1))
	{
		return false;
	}
	for (ui = psRooms->uiFirstHome; ui < psRooms->uiFirstHome + psRooms->uiHomes; ui++)
	{
		if (masHomes.Get(ui)->uiKind == OW_Corporation)
		{
			*psDest = *masHomes.Get(ui);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Its own in the arrays, or NULL for what goes with its building or is the streets'.
//
//////////////////////////////////////////////////////////////////////////
SOwner* CCityOwners::GetEntry(uint16 uiArea)
{
	SHomeArea*	psArea;

	psArea = mpcHomes->GetArea(uiArea);
	if (psArea->uiHome != CITY_NONE)
	{
		return masHomes.Get(psArea->uiHome);
	}
	return mpcHomes->IsStall(uiArea) ? masStalls.Get((size)(uiArea - mpcHomes->GetFirstStall())) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Never OW_Lot.  An OW_Resident or an OW_Home is whoever lives there, whom only the behaviour knows.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwners::GetOfArea(uint16 uiArea)
{
	SOwner*	psOwner;
	uint16	uiLot;

	psOwner = GetEntry(uiArea);
	if ((psOwner != NULL) && (psOwner->uiKind != OW_Lot))
	{
		return *psOwner;
	}
	uiLot = mpcHomes->GetArea(uiArea)->uiLot;
	return (uiLot != CITY_NONE) ? GetOfLot(uiLot) : MakeOwner(OW_City);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwners::GetOfLot(uint16 uiLot) { return *masLots.Get(uiLot); }


//////////////////////////////////////////////////////////////////////////
//
// The same as GetOfArea, for one that may not be walked to, and so has no area.
//
//////////////////////////////////////////////////////////////////////////
SOwner CCityOwners::GetOfHome(uint16 uiHome)
{
	return (masHomes.Get(uiHome)->uiKind != OW_Lot) ? *masHomes.Get(uiHome) : GetOfLot(mpcCity->GetRooms()->GetHome(uiHome)->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::SetOfArea(uint16 uiArea, SOwner sOwner)
{
	SOwner*	psOwner;

	psOwner = GetEntry(uiArea);
	if (psOwner != NULL)
	{
		*psOwner = sOwner;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::SetOfLot(uint16 uiLot, SOwner sOwner) { *masLots.Get(uiLot) = sOwner; }


//////////////////////////////////////////////////////////////////////////
//
// All that one has is another's from now on.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::HandOver(uint16 uiCorporation, uint16 uiBuyer)
{
	CArrayTemplate<SOwner>*	apasAll[] = {&masHomes, &masLots, &masStalls};
	size					uiList;
	size					ui;

	for (uiList = 0; uiList < NUM_ROWS(apasAll); uiList++)
	{
		for (ui = 0; ui < apasAll[uiList]->NumElements(); ui++)
		{
			if (IsSameOwner(*apasAll[uiList]->Get(ui), MakeOwner(OW_Corporation, uiCorporation)))
			{
				*apasAll[uiList]->Get(ui) = MakeOwner(OW_Corporation, uiBuyer);
			}
		}
	}
	masCorporations.Get(uiCorporation)->uiFailed = 1;
}


//////////////////////////////////////////////////////////////////////////
//
// CORPORATION_NONE if they've none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityOwners::FindCorporationOf(uint16 uiWho)
{
	uint16	ui;

	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		if ((masCorporations.Get(ui)->uiOwner == uiWho) && (masCorporations.Get(ui)->uiFailed == 0))
		{
			return ui;
		}
	}
	return CORPORATION_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of the homes, then the lots' and the stalls', as a city's file has them.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::AddAll(CArrayTemplate<SOwner>* pasDest)
{
	size	ui;

	for (ui = 0; ui < masHomes.NumElements(); ui++)
	{
		pasDest->Add(masHomes.Get(ui));
	}
	for (ui = 0; ui < masLots.NumElements(); ui++)
	{
		pasDest->Add(masLots.Get(ui));
	}
	for (ui = 0; ui < masStalls.NumElements(); ui++)
	{
		pasDest->Add(masStalls.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Halcyon Biologics", or "Okafor Foundry" after whoever began it, whoever has it now.
//
//////////////////////////////////////////////////////////////////////////
void CCityOwners::AppendName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiCorporation)
{
	SCorporation*	psCorporation;

	psCorporation = masCorporations.Get(uiCorporation);
	if (psCorporation->uiNamedAfter != BEHAVIOUR_NONE)
	{
		AppendPersonFamily(pszDest, pcPeople, psCorporation->uiNamedAfter);
	}
	else
	{
		pszDest->Append(gaszFirstWords[psCorporation->uiFirstWord]);
	}
	pszDest->Append(" ")->Append(gaszSecondWords[psCorporation->uiSecondWord]);
}
