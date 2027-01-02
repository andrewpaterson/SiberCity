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
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/BuildingNames.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/DeathsCard.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/PersonReport.h"
#include "SiberCityLib/SubjectCard.h"
#include "SiberCityLib/WorkCard.h"
#include "TestCityHelpers.h"


#define CARDS_PEOPLE	1200
#define CARDS_FROM		(7 * 60)
#define CARDS_TIMES		4
#define CARDS_MINUTES	100		//Between each of those.
#define CARDS_LOGGED	150		//One in so many people.
#define CARDS_ROOMS		7		//One in so many rooms.
#define CARDS_DYING		4		//How many die for the card of them,
#define CARDS_DYING_NEXT	53	//and how far apart their numbers are.
#define CARDS_IN_VEHICLE	2	//Game cells from the nose of one to its middle, at most.


//////////////////////////////////////////////////////////////////////////
//
// Whatever's appended as a sentence has a capital and no comma before it, and its links go with it.  One that nothing's
// appended for isn't there.
//
//////////////////////////////////////////////////////////////////////////
static void TestCardText(void)
{
	CCardText	cText;
	CChars		szText;
	size		uiStart;

	cText.Init();
	AssertTrue(cText.Empty());
	uiStart = cText.StartSentence();
	cText.EndSentence(uiStart);
	AssertString("", cText.szText.Text());
	uiStart = cText.StartSentence();
	cText.Add(", talking to ");
	cText.AddLink("Mira", RL_Person, 7);
	cText.EndSentence(uiStart);
	AssertString("Talking to Mira", cText.szText.Text());
	AssertInt(11, cText.asLinks.Get(0)->uiStart);
	AssertInt(4, cText.asLinks.Get(0)->uiLength);
	uiStart = cText.StartSentence();
	cText.EndSentence(uiStart);
	AssertString("Talking to Mira", cText.szText.Text());
	cText.AddSentence("it's a working day");
	AssertString("Talking to Mira. It's a working day", cText.szText.Text());
	uiStart = cText.StartSentence();
	cText.Add(", by ");
	cText.AddLink("Dina", RL_Home, 9);
	cText.EndSentence(uiStart);
	AssertString("Talking to Mira. It's a working day. By Dina", cText.szText.Text());
	AssertInt(11, cText.asLinks.Get(0)->uiStart);
	AssertString("Dina", cText.szText.Text() + cText.asLinks.Get(1)->uiStart);
	cText.Set("");
	cText.AddPhrase("With ~, at last", NULL, BEHAVIOUR_NONE);
	AssertString("With someone, at last", cText.szText.Text());
	AssertSize(0, cText.asLinks.NumElements());
	cText.Kill();

	szText.Init();
	AppendWithoutArticle(&szText, "a detective");
	AppendWithoutArticle(&szText, "an archivist");
	AppendWithoutArticle(&szText, "jewellery");
	AppendCapital(&szText, "");
	AssertString("DetectiveArchivistJewellery", szText.Text());
	szText.Set("");
	AppendLevelsShown(&szText, 15);
	AppendLevelsShown(&szText, 1);
	AppendLevelsShown(&szText, -1);
	AppendLevelsShown(&szText, -15);
	AssertString("15 levels1 levelstorey -1storey -8", szText.Text());
	szText.Set("");
	AppendRands(&szText, 132);
	AppendRands(&szText, 0);
	AppendRands(&szText, -5);
	AssertString("R132R0-R5", szText.Text());
	szText.Set("");
	AppendCode(&szText, 417);
	AppendCode(&szText, 9999);
	AppendCode(&szText, 1);
	AssertString("041799990001", szText.Text());
	szText.Set("");
	AppendDaysAgo(&szText, 0);
	AppendDaysAgo(&szText, 1);
	AppendDaysAgo(&szText, 2);
	AssertString("todayyesterday2 days ago", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever anybody does has words of its own, with a capital, both for doing it and for being on the way to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestTaskPhrases(void)
{
	const char*	szPhrase;
	uint16		uiTask;
	uint8		ui;
	int32		iWrong;

	iWrong = 0;
	for (uiTask = 0; uiTask < PTA_End; uiTask++)
	{
		if ((uiTask >= CTA_Num) && (uiTask < CTA_Own))
		{
			AssertTrue(GetTaskPhrase(uiTask, false) == NULL);
			continue;
		}
		for (ui = 0; ui < 2; ui++)
		{
			szPhrase = GetTaskPhrase(uiTask, ui != 0);
			iWrong += ((szPhrase == NULL) || (szPhrase[0] < 'A') || (szPhrase[0] > 'Z')) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertString("At work", GetTaskPhrase(PTA_Work, false));
	AssertString("On the way to work", GetTaskPhrase(PTA_Work, true));
	AssertString("Going home", GetTaskPhrase(CTA_GoHome, true));
	AssertString("Penthouse", GetHomePhrase(HK_Penthouse));
	AssertString("Home", GetHomePhrase(HK_Police));
}


//////////////////////////////////////////////////////////////////////////
//
// How much of it is wrong: a capital first, no phrase's mark or full stop left at its end, and every link's text is what it links to.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckText(CCityBehaviour* pcPeople, CCardText* pcText)
{
	SReportLink*	psLink;
	CChars			szName;
	size			ui;
	int32			iWrong;

	if (pcText->Empty())
	{
		return (pcText->asLinks.NumElements() == 0) ? 0 : 1;
	}
	iWrong = ((pcText->szText.Text()[0] >= 'a') && (pcText->szText.Text()[0] <= 'z')) ? 1 : 0;
	iWrong += pcText->szText.Contains("~") ? 1 : 0;
	iWrong += pcText->szText.Contains(". .") ? 1 : 0;
	iWrong += pcText->szText.EndsWith(". ") ? 1 : 0;
	for (ui = 0; ui < pcText->asLinks.NumElements(); ui++)
	{
		psLink = pcText->asLinks.Get(ui);
		iWrong += ((size)psLink->uiStart + psLink->uiLength > pcText->szText.Length()) ? 1 : 0;
		if (psLink->uiLink == RL_Person)
		{
			szName.Init();
			AppendPersonName(&szName, pcPeople, psLink->uiWho);
			iWrong += (strncmp(szName.Text(), pcText->szText.Text() + psLink->uiStart, psLink->uiLength) != 0) ? 1 : 0;
			szName.Kill();
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What a card has is what the city has: its needs, those they live with, and money whose parts make up all of it.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckPersonCard(CCityBehaviour* pcPeople, CPersonCard* pcCard)
{
	SHousehold*	psHousehold;
	SPerson*	psPerson;
	uint8		uiNeed;
	size		ui;
	int32		iWrong;

	psHousehold = pcPeople->GetHouseholdOf(pcCard->uiWho);
	psPerson = pcPeople->GetPerson(pcCard->uiWho);
	iWrong = CheckText(pcPeople, &pcCard->cDoing) + CheckText(pcPeople, &pcCard->cReason) + CheckText(pcPeople, &pcCard->cMood) + CheckText(pcPeople, &pcCard->cJob);
	iWrong += CheckText(pcPeople, &pcCard->cHome) + CheckText(pcPeople, &pcCard->cPartner) + CheckText(pcPeople, &pcCard->cShared);
	iWrong += pcCard->cDoing.Empty() ? 1 : 0;
	iWrong += pcCard->cMood.Empty() != (pcCard->eMood == CMD_None) ? 1 : 0;
	for (uiNeed = 0; uiNeed < CARD_NEEDS; uiNeed++)
	{
		iWrong += (pcCard->auiNeeds[uiNeed] != pcPeople->GetCreature(pcCard->uiWho)->auiLevels[uiNeed]) ? 1 : 0;
	}
	iWrong += ((pcCard->iTraits < 0) || (pcCard->iTraits > CARD_TRAITS)) ? 1 : 0;
	iWrong += (pcCard->asMembers.NumElements() != (size)(psHousehold->uiPeople - 1)) ? 1 : 0;
	for (ui = 0; ui < pcCard->asMembers.NumElements(); ui++)
	{
		iWrong += (pcPeople->GetPerson(pcCard->asMembers.Get(ui)->uiWho)->uiHousehold != psPerson->uiHousehold) ? 1 : 0;
	}
	iWrong += (pcCard->cShared.Empty() != (psHousehold->uiPeople == 1)) ? 1 : 0;
	iWrong += ((psPerson->uiPost != BEHAVIOUR_NONE) != (pcCard->cJob.asLinks.NumElements() == 1)) ? 1 : 0;
	iWrong += ((psPerson->uiPost != BEHAVIOUR_NONE) != (pcCard->iFrom != CARD_NO_HOURS)) ? 1 : 0;
	iWrong += (pcCard->sMoney.iTotal != pcCard->sMoney.iOnThem + pcCard->sMoney.iOnOthers + pcCard->sMoney.iAtHome + pcCard->sMoney.iInBank) ? 1 : 0;
	iWrong += ((pcCard->sMoney.iRentOwed > 0) != (psHousehold->uiWeeksOwed > 0)) ? 1 : 0;
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// The doors on the card are all of those that they know by themselves, and each once.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckDoors(CCityBehaviour* pcPeople, CBelongingsCard* pcCard)
{
	CDoorCodes*	pcCodes;
	EKnownDoor	eKnown;
	uint16		uiUnit;
	size		ui;
	int32		iWrong;
	int32		iTimes;
	bool		bListed;

	iWrong = 0;
	pcCodes = pcPeople->GetCodes();
	for (uiUnit = 0; uiUnit < pcCodes->NumUnits(); uiUnit++)
	{
		iTimes = 0;
		for (ui = 0; ui < pcCard->asDoors.NumElements(); ui++)
		{
			iTimes += (pcCard->asDoors.Get(ui)->uiUnit == uiUnit) ? 1 : 0;
		}
		eKnown = pcPeople->GetDoors()->GetKnownDoor(pcCard->uiWho, uiUnit);
		iWrong += (pcPeople->GetDoors()->KnowsCode(pcCard->uiWho, uiUnit) != (eKnown != KD_Not)) ? 1 : 0;
		bListed = (eKnown == KD_Lives) || (eKnown == KD_Works) || (eKnown == KD_GoesThrough) || (eKnown == KD_Told) || (eKnown == KD_Partner) || (eKnown == KD_MovesIn);
		iWrong += (bListed && (iTimes != 1)) ? 1 : 0;
		iWrong += ((iTimes > 1) || ((iTimes == 1) && ((eKnown == KD_Not) || (eKnown == KD_NoLock)))) ? 1 : 0;
		iWrong += (((eKnown == KD_LetIn) || (eKnown == KD_Caretaker)) && (pcCard->szEveryDoor == NULL)) ? 1 : 0;
	}
	for (ui = 0; ui < pcCard->asDoors.NumElements(); ui++)
	{
		iWrong += (pcCard->asDoors.Get(ui)->uiCode != pcCodes->GetCode(pcCard->asDoors.Get(ui)->uiUnit)) ? 1 : 0;
		iWrong += (pcCard->asDoors.Get(ui)->szHow[0] == 0) ? 1 : 0;
		iWrong += ((pcCard->asDoors.Get(ui)->eKnown == KD_Partner) && (pcCard->asDoors.Get(ui)->uiWhose == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone they've a tie to is there, the most liked first, and all that their household has, dearest first.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckBelongingsCard(CCityBehaviour* pcPeople, CBelongingsCard* pcCard)
{
	SKnownPerson*	psKnown;
	uint64			uiThings;
	size			uiTies;
	size			ui;
	uint8			uiTie;
	int32			iWrong;

	iWrong = CheckText(pcPeople, &pcCard->cTold) + CheckText(pcPeople, &pcCard->cShared) + CheckText(pcPeople, &pcCard->cLost);
	uiTies = 0;
	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		uiTies += (pcPeople->GetTies()->Get(pcCard->uiWho, uiTie)->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
	}
	iWrong += (pcCard->asPeople.NumElements() != uiTies) ? 1 : 0;
	for (ui = 0; ui < pcCard->asPeople.NumElements(); ui++)
	{
		psKnown = pcCard->asPeople.Get(ui);
		iWrong += (pcPeople->GetTies()->GetFeeling(pcCard->uiWho, psKnown->uiWho) != psKnown->iFeeling) ? 1 : 0;
		iWrong += ((ui > 0) && (pcCard->asPeople.Get(ui - 1)->iFeeling < psKnown->iFeeling)) ? 1 : 0;
		iWrong += ((psKnown->szTie[0] == 0) || (psKnown->szFeeling[0] == 0) || (psKnown->iDays < CARD_AT_HOME) || (psKnown->iDays > 255)) ? 1 : 0;
		iWrong += ((psKnown->iDays == CARD_AT_HOME) != (pcPeople->GetPerson(psKnown->uiWho)->uiHousehold == pcPeople->GetPerson(pcCard->uiWho)->uiHousehold)) ? 1 : 0;
	}
	uiThings = 0;
	for (ui = 0; ui < pcCard->auiThings.NumElements(); ui++)
	{
		uiThings |= (uint64)1 << *pcCard->auiThings.Get(ui);
		iWrong += ((ui > 0) && (GetValuable(*pcCard->auiThings.Get(ui - 1))->uiWorth < GetValuable(*pcCard->auiThings.Get(ui))->uiWorth)) ? 1 : 0;
	}
	iWrong += (uiThings != pcPeople->GetBelongings()->GetOf(pcPeople->GetPerson(pcCard->uiWho)->uiHousehold, ITEM_NO_OWNER)) ? 1 : 0;
	for (ui = 0; ui < pcCard->auiOwn.NumElements(); ui++)
	{
		iWrong += GetValuable(*pcCard->auiOwn.Get(ui))->bOwn ? 0 : 1;
	}
	iWrong += ((int32)pcCard->auiVehicles.NumElements() != pcPeople->GetVehicles()->NumOf(pcPeople->GetPerson(pcCard->uiWho)->uiHousehold)) ? 1 : 0;
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What it all reads as.
//
//////////////////////////////////////////////////////////////////////////
static void LogCards(CCityBehaviour* pcPeople, CPersonCard* pcCard, CBelongingsCard* pcBelongings)
{
	CChars	szText;
	size	ui;

	szText.Init();
	AppendPersonName(&szText, pcPeople, pcCard->uiWho);
	szText.Append(", ")->Append(pcCard->iAge)->Append(": ")->Append(&pcCard->cDoing.szText)->Append(" [")->Append(&pcCard->cReason.szText)->Append("] ")->Append(&pcCard->cMood.szText)->Append(" / ");
	for (ui = 0; ui < (size)pcCard->iTraits; ui++)
	{
		szText.Append(pcCard->apszTraits[ui])->Append(", ");
	}
	szText.Append(" / ")->Append(&pcCard->cJob.szText)->Append(" / ")->Append(&pcCard->cHome.szText)->Append(" / ")->Append(&pcCard->cPartner.szText)->Append(" / ")->Append(&pcCard->cShared.szText);
	gcLogger.Info2(szText.Text(), NULL);
	szText.Set("  Knows ");
	for (ui = 0; ui < pcBelongings->asPeople.NumElements(); ui++)
	{
		AppendPersonName(&szText, pcPeople, pcBelongings->asPeople.Get(ui)->uiWho);
		szText.Append(" (")->Append(pcBelongings->asPeople.Get(ui)->szTie)->Append(", ")->Append(pcBelongings->asPeople.Get(ui)->szFeeling)->Append(", ")->Append(pcBelongings->asPeople.Get(ui)->szWhy)->Append(", ");
		AppendDaysAgo(&szText, pcBelongings->asPeople.Get(ui)->iDays);
		szText.Append(") ");
	}
	szText.Append(" / ");
	for (ui = 0; ui < pcBelongings->asDoors.NumElements(); ui++)
	{
		szText.Append(pcBelongings->asDoors.Get(ui)->szPlace)->Append(" (")->Append(pcBelongings->asDoors.Get(ui)->szHow)->Append(") ");
	}
	szText.Append(" / ")->Append(&pcBelongings->cTold.szText)->Append(" / ")->Append((pcBelongings->szEveryDoor != NULL) ? pcBelongings->szEveryDoor : "");
	gcLogger.Info2(szText.Text(), NULL);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At several times of a morning, of everybody.  Making a card changes nobody.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeoplesCards(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CPersonCard				cCard;
	CBelongingsCard			cBelongings;
	SDoing					sDoing;
	uint16					uiWho;
	int32					i;
	int32					iWrong;
	int32					iGoing;
	int32					iEvery;
	int32					iTold;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CARDS_FROM, CARDS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	cCard.Init();
	cBelongings.Init();
	iWrong = 0;
	iGoing = 0;
	iEvery = 0;
	iTold = 0;
	for (i = 0; i < CARDS_TIMES; i++)
	{
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (pcPeople->IsDead(uiWho))
			{
				continue;		//They've no household to check it against.  Theirs is on the card of deaths.
			}
			sDoing = *pcPeople->GetSteps()->Get(uiWho);
			cCard.Make(pcPeople, uiWho);
			cBelongings.Make(pcPeople, uiWho);
			iWrong += CheckPersonCard(pcPeople, &cCard) + CheckBelongingsCard(pcPeople, &cBelongings);
			iWrong += (memcmp(&sDoing, pcPeople->GetSteps()->Get(uiWho), sizeof(SDoing)) != 0) ? 1 : 0;
			if ((uiWho + i) % 10 == 0)
			{
				iWrong += CheckDoors(pcPeople, &cBelongings);
			}
			iGoing += cCard.cDoing.szText.StartsWith("On the way") ? 1 : 0;
			iEvery += (cBelongings.szEveryDoor != NULL) ? 1 : 0;
			iTold += cBelongings.cTold.szText.StartsWith("Their own code's") ? 1 : 0;
			if (uiWho % CARDS_LOGGED == (uint16)i)
			{
				LogCards(pcPeople, &cCard, &cBelongings);
			}
		}
		TickMinutes(&pSimulation, CARDS_MINUTES);
	}
	gcLogger.Info2(IntToString(iGoing), " cards were of somebody on the way to something, ", IntToString(iEvery), " of somebody who can open every door and ", IntToString(iTold), " of somebody who's told their code", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iGoing > 0);
	AssertTrue(iEvery > 0);
	AssertTrue(iTold > 0);
	cBelongings.Kill();
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A household's money and what it owes, and what's at a pawn shop.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyAndVehicles(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CPersonCard				cCard;
	CBelongingsCard			cBelongings;
	CSubjectCard			cVehicle;
	SHousehold*				psHousehold;
	SParkingPlace*			psPlace;
	SReportLink				sLink;
	uint16					uiWho;
	uint16					uiVehicle;
	int32					iRent;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CARDS_FROM, CARDS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	cCard.Init();
	cBelongings.Init();
	cVehicle.Init();
	for (uiWho = 0; pcPeople->GetHouseholdOf(uiWho)->uiPeople < 3; uiWho++);
	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	psHousehold->uiWeeksOwed = 2;
	psHousehold->uiDebt = 240;
	iRent = pcPeople->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent;
	cCard.Make(pcPeople, uiWho);
	AssertTrue(iRent > 0);
	AssertInt(iRent * 2, cCard.sMoney.iRentOwed);
	AssertInt(240, cCard.sMoney.iDebt);
	AssertInt(psHousehold->iMoney, cCard.sMoney.iTotal);

	iWrong = 0;
	for (uiVehicle = 0; uiVehicle < pcPeople->GetVehicles()->NumVehicles(); uiVehicle++)
	{
		cVehicle.MakeVehicle(pcPeople, uiVehicle);
		iWrong += CheckText(pcPeople, &cVehicle.cDoing) + CheckText(pcPeople, &cVehicle.cOwner);
		iWrong += ((cVehicle.szName.Length() < 3) || !cVehicle.cOwner.szText.StartsWith("Belongs to ")) ? 1 : 0;
		if (pcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Household)
		{
			uiWho = pcPeople->GetHouseholds()->Get(pcPeople->GetVehicles()->Get(uiVehicle)->uiOwner)->uiFirst;
			iWrong += (cVehicle.cOwner.asLinks.Get(0)->uiWho != uiWho) ? 1 : 0;
			cBelongings.Make(pcPeople, uiWho);
			iWrong += cBelongings.auiVehicles.Contains(&uiVehicle) ? 0 : 1;
		}
		//Its link's to where it can be found.
		sLink.uiWho = uiVehicle;
		sLink.uiLink = RL_Vehicle;
		psPlace = pcPeople->GetVehicles()->GetPlace(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
		iWrong += (GetCellsApart(GetPlaceCell(GetReportLinkPlace(pcPeople, &sLink)), SInt32Vec2(psPlace->uiX, psPlace->uiY)) > CARDS_IN_VEHICLE) ? 1 : 0;
	}
	AssertTrue(uiVehicle > 10);
	AssertInt(0, iWrong);
	cVehicle.Kill();
	cBelongings.Kill();
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What everybody does: each has work, school, a gang, a pension or nothing, with colleagues of the same place, and whoever goes to prison is said
// to be there.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkCards(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CPersonCard				cCard;
	CWorkCard				cWork;
	SPost*					psPost;
	uint16					uiWho;
	size					ui;
	int32					iWrong;
	int32					iRetired;
	int32					iPosts;
	int32					iUnder;
	int32					iGangs;
	int32					iNone;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CARDS_FROM, CARDS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	cCard.Init();
	cWork.Init();
	iWrong = 0;
	iRetired = 0;
	iPosts = 0;
	iUnder = 0;
	iGangs = 0;
	iNone = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		cCard.Make(pcPeople, uiWho);
		cWork.Make(pcPeople, &cCard);
		iWrong += cWork.cWork.Empty() ? 1 : 0;
		iWrong += CheckText(pcPeople, &cWork.cWork) + CheckText(pcPeople, &cWork.cWhere) + CheckText(pcPeople, &cWork.cMore);
		iRetired += cWork.cWork.szText.Equals("Retired") ? 1 : 0;
		iNone += cWork.cWork.szText.Equals("No work") ? 1 : 0;
		iGangs += (pcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE) ? 1 : 0;
		iWrong += (cWork.asColleagues.NumElements() != (size)Lesser(cWork.iColleagues, CARD_COLLEAGUES)) ? 1 : 0;
		if (pcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE)
		{
			iWrong += (cWork.iColleagues != pcPeople->GetGangs()->Count(pcPeople->GetGangs()->GetOf(uiWho)) - 1) ? 1 : 0;
			continue;
		}
		if (pcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
		{
			iWrong += (cWork.iColleagues != 0) ? 1 : 0;
			continue;
		}
		iPosts++;
		iUnder += cWork.cMore.szText.Contains("Under ") ? 1 : 0;
		psPost = pcPeople->GetWork()->GetOf(uiWho);
		iWrong += (cWork.asFacts.NumElements() != (size)(2 + ((psPost->uiWage > 0) ? 1 : 0) + ((psPost->uiMarks != POST_MARKS_NEW) ? 1 : 0))) ? 1 : 0;
		for (ui = 0; ui < cWork.asColleagues.NumElements(); ui++)
		{
			iWrong += ((cWork.asColleagues.Get(ui)->uiWho == uiWho) || (pcPeople->GetWork()->GetOf(cWork.asColleagues.Get(ui)->uiWho)->uiWorkplace != psPost->uiWorkplace)) ? 1 : 0;
		}
		if (uiWho % CARDS_LOGGED == 0)
		{
			gcLogger.Info2(cWork.cWork.szText.Text(), " / ", cWork.cWhere.szText.Text(), " / ", cWork.cMore.szText.Text(), " / ", cWork.asFacts.Get(0)->szValue.Text(), " / ", cWork.asFacts.Tail()->szValue.Text(), NULL);
		}
	}
	gcLogger.Info2(IntToString(iPosts), " have a post, ", IntToString(iUnder), " of them under somebody, ", IntToString(iGangs), " are in gangs, ", IntToString(iRetired), " are retired and ", IntToString(iNone), " have no work", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iPosts > 100);
	AssertTrue(iUnder > 0);
	AssertTrue(iRetired > 0);
	cWork.Kill();
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A building's told of by what it is, by its name if it's one of the big ones, and by how high up in it a room is.  A name's the same each time, and
// not that of the buildings next to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildingsTold(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CSubjectCard			cCard;
	SChosenThing			sChosen;
	SCityLot*				psLot;
	SCityRoom*				psRoom;
	CChars					szName;
	CChars					szNext;
	CChars					szStorey;
	size					ui;
	int32					iNamed;
	int32					iPlain;
	int32					iTop;
	bool					bNamed;
	int32					iWrong;

	szStorey.Init();
	AppendStorey(&szStorey, 0, 1);
	szStorey.Append(", ");
	AppendStorey(&szStorey, 2, 20);
	szStorey.Append(", ");
	AppendStorey(&szStorey, 11, 20);
	szStorey.Append(", ");
	AppendStorey(&szStorey, 13, 20);
	szStorey.Append(", ");
	AppendStorey(&szStorey, 19, 20);
	AssertString("the ground floor, the 2nd floor, the 11th floor, the 13th floor, the top floor", szStorey.Text());
	szStorey.Kill();
	AssertTrue(HasBuildingName(LU_Hotel, NAMED_STOREYS));
	AssertFalse(HasBuildingName(LU_Hotel, NAMED_STOREYS - 1));
	AssertFalse(HasBuildingName(LU_Warehouse, 20));

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CARDS_FROM, CARDS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	cCard.Init();
	iNamed = 0;
	iPlain = 0;
	iWrong = 0;
	iTop = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumRooms(); ui += CARDS_ROOMS)
	{
		psRoom = pcCity->GetRooms()->GetRoom(ui);
		if (psRoom->uiLot == CITY_NONE)
		{
			continue;
		}
		psLot = pcCity->GetRecords()->GetLot(psRoom->uiLot);
		szName.Init();
		szNext.Init();
		AppendBuildingName(&szName, pcCity->GetSeed(), psRoom->uiLot, psLot->uiUse, psLot->uiStoreys);
		AppendBuildingName(&szNext, pcCity->GetSeed(), (uint16)(psRoom->uiLot + 1), psLot->uiUse, psLot->uiStoreys);
		iWrong += szName.Equals(szNext) ? 1 : 0;
		sChosen.Init();
		sChosen.bAny = true;
		sChosen.bRoom = true;
		sChosen.sPlace = MakeCityPlace(SInt32Vec2(psRoom->uiX * PATTERN_SIZE + PATTERN_SIZE / 2, psRoom->uiY * PATTERN_SIZE + PATTERN_SIZE / 2), psRoom->uiStorey);
		if (pcPeople->GetRoomAt(sChosen.sPlace) != CITY_NONE)
		{
			cCard.MakeThing(pcPeople, &sChosen);
			bNamed = cCard.cOwner.szText.Contains(szName.Text());
			iNamed += bNamed ? 1 : 0;
			iPlain += bNamed ? 0 : 1;
			iTop += cCard.cOwner.szText.StartsWith("On the top floor of ") ? 1 : 0;
			iWrong += (bNamed == HasBuildingName(psLot->uiUse, psLot->uiStoreys)) ? 0 : 1;
			iWrong += (cCard.cOwner.szText.StartsWith("On the ground floor of ") == ((psRoom->uiStorey == 0) && (psLot->uiStoreys > 1))) ? 0 : 1;
			iWrong += (cCard.cOwner.szText.StartsWith("In a ") == (psLot->uiStoreys <= 1)) ? 0 : 1;
			if (ui / CARDS_ROOMS % CARDS_LOGGED == 0)
			{
				gcLogger.Info2(cCard.szName.Text(), ": ", cCard.cOwner.szText.Text(), NULL);
			}
		}
		szNext.Kill();
		szName.Kill();
	}
	AssertInt(0, iWrong);
	AssertTrue(iNamed > 0);
	AssertTrue(iPlain > 0);
	AssertTrue(iTop > 0);
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who die one after the other are on it, the last first, with the names and places that they had.
//
//////////////////////////////////////////////////////////////////////////
static void TestDeathsCard(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CDeathsCard				cCard;
	SDeathOnCard*			psDeath;
	SReportLink				sLink;
	CChars					aszNames[CARDS_DYING];
	SPlace					asPlaces[CARDS_DYING];
	CChars					szText;
	uint16					uiWho;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CARDS_FROM, CARDS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	cCard.Init();
	cCard.Make(pcPeople);
	AssertInt(0, cCard.iDied);
	AssertSize(0, cCard.asDeaths.NumElements());

	uiWho = 0;
	for (i = 0; i < CARDS_DYING; i++)
	{
		uiWho += CARDS_DYING_NEXT;
		while ((uiWho < pcPeople->NumWhos()) && !pcPeople->GetHurt()->GoDown(uiWho, (uint8)((i == 0) ? HB_Illness : HB_Shot)))
		{
			uiWho++;
		}
		AssertTrue(uiWho < pcPeople->NumWhos());
		if (uiWho >= pcPeople->NumWhos())
		{
			while (i > 0)
			{
				i--;
				aszNames[i].Kill();
			}
			cCard.Kill();
			return;
		}
		aszNames[i].Init();
		AppendPersonName(&aszNames[i], pcPeople, uiWho);
		pcPeople->GetHurt()->Find(uiWho)->uiUntil = pcPeople->GetNow();
		TickMinutes(&pSimulation, 2);
		AssertTrue(pcPeople->IsDead(uiWho));
		asPlaces[i] = pcPeople->GetPlace(uiWho);
	}
	cCard.Make(pcPeople);
	AssertInt(CARDS_DYING, cCard.iDied);
	AssertSize(CARDS_DYING, cCard.asDeaths.NumElements());
	AssertInt(1, cCard.aiBy[HB_Illness]);
	AssertInt(CARDS_DYING - 1, cCard.aiBy[HB_Shot]);
	szText.Init();
	cCard.AppendCauses(&szText);
	AssertString("4 so far: 1 from an illness, 3 from being shot", szText.Text());
	for (i = 0; i < CARDS_DYING; i++)
	{
		psDeath = cCard.asDeaths.Get(CARDS_DYING - 1 - i);
		szText.Set("");
		AppendDeadName(&szText, pcPeople, pcPeople->GetEstate()->GetDead(psDeath->uiDead));
		AssertString(aszNames[i].Text(), szText.Text());
		AssertString((i == 0) ? "an illness" : "being shot", psDeath->szBy);
		AssertInt(0, psDeath->iDays);
		AssertTrue(psDeath->szPlace[0] != 0);
		sLink.uiWho = psDeath->uiDead;
		sLink.uiLink = RL_Dead;
		AssertTrue(asPlaces[i].Is(GetReportLinkPlace(pcPeople, &sLink)));
		gcLogger.Info2(szText.Text(), ", ", IntToString((int32)psDeath->uiYears), ", from ", psDeath->szBy, ": ", psDeath->szPlace, NULL);
		aszNames[i].Kill();
	}
	szText.Kill();
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCards(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	TestCardText();
	TestTaskPhrases();
	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	TestPeoplesCards(&cCity);
	TestMoneyAndVehicles(&cCity);
	TestWorkCards(&cCity);
	TestBuildingsTold(&cCity);
	TestDeathsCard(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
