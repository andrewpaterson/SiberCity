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
#include <string.h>
#include "HomeTables.h"
#include "PersonCard.h"
#include "PersonDescription.h"
#include "ShopTables.h"
#include "TableRows.h"


#define CARD_RUNS_FROM		3		//Years: a baby can't run.
#define CARD_UNWELL			125		//The health that somebody who's ill has, of NEED_MET,
#define CARD_UNWELL_DAY		15		//less so much for each day that they still will be.


//What whoever's down has of their health, of NEED_MET, by EHurtState.
static const uint8	gauiHurtHealths[HS_Healing + 1] = {12, 25, 38, 60};


//What someone who's at a task is doing, and what they are while they're on their way to it, or NULL where it's no different.  A ~ is
//whoever it has to do with.
struct STaskPhrase
{
	uint16		uiTask;
	const char*	szDoing;
	const char*	szGoing;
};


static const STaskPhrase	gasTaskPhrases[] =
{
	{CTA_Eat,			"Eating",							"On the way to eat"},
	{CTA_Sleep,			"Sleeping",							"On the way to bed"},
	{CTA_Doze,			"Dozing",							NULL},
	{CTA_Relieve,		"Using the toilet",					"On the way to the toilet"},
	{CTA_Wash,			"Washing",							"On the way to wash"},
	{CTA_Play,			"Playing",							"On the way to play"},
	{CTA_SeekOut,		"With ~",							"On the way to see ~"},
	{CTA_Tend,			"Looking after ~",					"On the way to look after ~"},
	{CTA_Leave,			"Getting away from ~",				NULL},
	{CTA_GoHome,		"Going home",						NULL},
	{CTA_StayIn,		"Staying in",						"Going home to stay in"},
	{CTA_Linger,		"Doing nothing",					NULL},
	{PTA_EatAtHome,		"Eating at home",					"Getting something to eat"},
	{PTA_EatOut,		"Eating out",						"On the way to eat out"},
	{PTA_EatFromMachine,	"Eating from a machine",		"On the way to a food machine"},
	{PTA_GoToBed,		"In bed",							"On the way to bed"},
	{PTA_Toilet,		"On the toilet",					"On the way to the toilet"},
	{PTA_Shower,		"In the shower",					"On the way to the shower"},
	{PTA_Bathe,			"In the bath",						"On the way to the bath"},
	{PTA_WashDressed,	"Washing",							"On the way to wash"},
	{PTA_Television,	"Watching television",				"On the way to watch television"},
	{PTA_Read,			"Reading",							"On the way to read something"},
	{PTA_Music,			"Listening to music",				"On the way to listen to music"},
	{PTA_Terminal,		"At the terminal",					"On the way to the terminal"},
	{PTA_PlayOnFloor,	"Playing on the floor",				"On the way to play"},
	{PTA_SitAbout,		"Sitting about",					"On the way to sit down"},
	{PTA_Smoke,			"Having a smoke",					"On the way to have a smoke"},
	{PTA_DressForHome,	"Changing",							"On the way to change"},
	{PTA_DressForStreet,	"Dressing to go out",			"On the way to get dressed"},
	{PTA_DressForPost,	"Getting ready to go",				"On the way to get ready"},
	{PTA_Work,			"At work",							"On the way to work"},
	{PTA_Study,			"At school",						"On the way to school"},
	{PTA_Escort,		"Taking ~ to school",				NULL},
	{PTA_Fetch,			"Fetching ~ from school",			NULL},
	{PTA_Shop,			"Shopping for food",				"On the way to shop for food"},
	{PTA_Rubbish,		"Taking the rubbish out",			NULL},
	{PTA_Laundry,		"Doing the washing",				"On the way to do the washing"},
	{PTA_Tidy,			"Tidying up",						"On the way to tidy up"},
	{PTA_WorkAtDesk,	"At their desk",					"On the way to work"},
	{PTA_Rounds,		"Doing the rounds",					NULL},
	{PTA_NapAtPost,		"Napping at work",					NULL},
	{PTA_FindWork,		"Looking for work",					NULL},
	{PTA_Drink,			"Having a drink",					"On the way to a bar"},
	{PTA_PlayCards,		"Playing cards",					"On the way to play cards"},
	{PTA_PlayPool,		"Playing pool",						"On the way to a game of pool"},
	{PTA_PlayPinball,	"Playing pinball",					"On the way to play pinball"},
	{PTA_PlayRoulette,	"Playing roulette",					"On the way to play roulette"},
	{PTA_SeeAboutLoan,	"Seeing about a loan",				"On the way to see about a loan"},
	{PTA_CarryCash,		"Guarding a bank",					NULL},
	{PTA_PlayBandit,	"Playing a one-armed bandit",		"On the way to play a one-armed bandit"},
	{PTA_PlayMachine,	"Playing a games machine",			"On the way to play a games machine"},
	{PTA_Dance,			"Dancing",							"On the way to dance"},
	{PTA_Sing,			"Singing",							"On the way to sing"},
	{PTA_BatheOut,		"At the bathhouse",					"On the way to the bathhouse"},
	{PTA_ShowerOut,		"Showering at the bathhouse",		"On the way to shower at the bathhouse"},
	{PTA_Haircut,		"Having their hair cut",			"On the way to the barber"},
	{PTA_SeeMedic,		"Seeing a medic",					"On the way to see a medic"},
	{PTA_BuyMedicine,	"Buying medicine",					"On the way to buy medicine"},
	{PTA_Pawn,			"Pawning something",				"On the way to pawn something"},
	{PTA_BorrowMoney,	"Borrowing money",					"On the way to borrow money"},
	{PTA_HangAbout,		"Hanging about",					"On the way to hang about"},
	{PTA_LieInWard,		"In a hospital bed",				"On the way to hospital"},
	{PTA_Pray,			"At prayer",						"On the way to pray"},
	{PTA_TakeBaby,		"Taking ~ to the nursery",			NULL},
	{PTA_FetchBaby,		"Fetching ~ from the nursery",		NULL},
	{PTA_Patrol,		"On patrol",						NULL},
	{PTA_PickPocket,	"Picking the pocket of ~",			"Out to pick the pocket of ~"},
	{PTA_Fight,			"Fighting ~",						"Going for ~"},
	{PTA_FightBack,		"Fighting back against ~",			NULL},
	{PTA_TellPolice,	"Telling the police",				"On the way to tell the police"},
	{PTA_Arrest,		"After ~, who's wanted",			NULL},
	{PTA_BeHeld,		"Held by the police",				"Being taken in by the police"},
	{PTA_ArrestIdly,	"After ~, who's wanted, in no hurry",	NULL},
	{PTA_RestInBed,		"In bed with a book",				"On the way to bed with a book"},
	{PTA_KeepCompany,	"With ~",							"On the way to ~"},
	{PTA_Visit,			"Visiting ~",						"On the way to visit ~"},
	{PTA_JoinMeal,		"Eating at home",					"On the way to eat at home"},
	{PTA_PlayWith,		"Playing with ~",					"On the way to play with ~"},
	{PTA_SeeToBed,		"Putting ~ to bed",					"On the way to put ~ to bed"},
	{PTA_SitOutside,	"Sitting outside",				"On the way to sit outside"},
	{PTA_Stroll,		"Out for a walk",					NULL},
	{PTA_Picnic,		"Having a picnic",					"On the way to a picnic"},
	{PTA_JoinPicnic,	"At a picnic with ~",				"On the way to a picnic with ~"},
	{PTA_PlayChess,		"Playing chess",					"On the way to a game of chess"},
	{PTA_Garden,		"Gardening",						"On the way to do some gardening"},
	{PTA_KeepPark,		"Seeing to the park",				"On the way to the park"},
	{PTA_LiftWeights,	"Lifting weights",					"On the way to lift weights"},
	{PTA_PlayOn,		"Playing in a playground",			"On the way to a playground"},
	{PTA_PlayOutside,	"Playing outside",					"On the way to play outside"},
	{PTA_Part,			"Breaking up ~'s fight",			"On the way to break up ~'s fight"},
	{PTA_EatAtStall,	"Eating at a stall",				"On the way to eat at a stall"},
	{PTA_EatAtPost,		"Eating at work",					"On the way to eat at work"},
	{PTA_MoveHome,		"Moving house",						NULL},
	{PTA_AwaitWork,		"Waiting to start work",			"On the way to work"},
	{PTA_MeetUp,		"Meeting ~",						"On the way to meet ~"},
	{PTA_Redeem,		"Getting back what they pawned",	"On the way to get back what they pawned"},
	{PTA_BuyThing,		"Out buying something",				"On the way to buy something"},
	{PTA_Bank,			"At the bank",						"On the way to the bank"},
	{PTA_Deliver,		"Out delivering",					NULL},
	{PTA_Collect,		"Collecting rubbish",				NULL},
	{PTA_CollectWith,	"Collecting rubbish",				NULL},
	{PTA_PatrolFar,		"Patrolling by car",				NULL},
	{PTA_DriveTaxi,		"Driving a taxi",					NULL},
	{PTA_DriveAmbulance,	"Driving an ambulance",			NULL},
	{PTA_AwaitLift,		"Waiting to be driven",				"Going to be driven"},
	{PTA_AwaitAmbulance,	"Waiting for an ambulance",			"Going to lie down until an ambulance comes"},
	{PTA_BeCarried,		"On a stretcher, on the way to hospital",	NULL},
	{PTA_StandReady,	"Waiting to be called to somebody",	"On the way to where they wait"},
	{PTA_LieHurt,		"Badly hurt",						NULL},
	{PTA_GiveAid,		"Keeping ~ alive",					"Running to help ~"},
	{PTA_BeHealed,		"Healing in a tank",				NULL},
	{PTA_BeDead,		"Dead",								NULL},
	{PTA_StandBy,		"Standing by ~, who has died",		"On the way to ~, who has died"},
	{PTA_LeaveTown,		"Leaving the city",					"On the way to the train, to leave the city"},
	{PTA_SeeOff,		"Seeing ~ off to the train",		"Taking ~ to the train"},
	{PTA_ComeToLive,	"Just come to live here",			"On the way to their new home"},
	{PTA_CallAmbulance,	"Calling an ambulance",				"Running to call an ambulance"},
	{PTA_CallAndAwait,	"Waiting for an ambulance",			"Going to call an ambulance"},
	{PTA_SellCar,		"Selling a car",					"On the way to sell a car"},
	{PTA_BuyCar,		"Buying a car",						"On the way to buy a car"},
	{PTA_TakeFind,		"Taking something that lay there",	"On the way home with something they found"},
	{PTA_HandIn,		"Handing in what they found",		"On the way to hand in what they found"},
	{PTA_FetchLost,		"Getting back what they lost",		"On the way to get back what they lost"},
	{PTA_ThrowOut,		"Throwing something out",			"On the way to throw something out"},
	{PTA_TakeThing,		"Bringing something to ~",			"On the way to bring something to ~"},
	{PTA_BorrowThing,	"Borrowing something from ~",		"On the way to borrow something from ~"},
	{PTA_Mourn,			"With ~, who has died",				"On the way to ~, who has died"},
	{PTA_Hold,			"Holding ~, who's grieving",		"On the way to comfort ~"},
	{PTA_BeComforted,	"Held by ~",						NULL},
	{PTA_Grieve,		"Sitting alone, grieving",			"Going to sit alone, grieving"},
	{PTA_BringMeal,		"Bringing ~ something to eat",		"On the way to ~ with something to eat"},
	{PTA_DressToMourn,	"Dressing for a farewell",			"Going to dress for a farewell"},
	{PTA_Farewell,		"At a farewell",					"On the way to a farewell"},
	{PTA_LayFlowers,	"Laying flowers",					"On the way to lay flowers"},
	{PTA_Remember,		"At the wall of lights, remembering",	"On the way to the wall of lights"},
	{PTA_Mend,			"Mending something",				"On the way to mend something"},
	{PTA_DriveBus,		"Driving a bus",					"On the way to a bus that they're to drive"},
	{PTA_Haul,			"Moving goods",						NULL},
	{PTA_SellTickets,	"Selling tickets for the train",	NULL},
	{PTA_MindPlatform,	"Minding a platform",				NULL},
	{PTA_TakeTrain,		"Waiting for the train home",		"On the way to the train home"},
	{PTA_Busk,			"Singing for coins",				"Going to sing at the station"},
	{PTA_Mug,			"Robbing ~",						"Out to rob ~"},
	{PTA_HandOver,		"Being robbed by ~",				NULL},
	{PTA_ShopTheft,		"Taking something without paying",	"Off to a shop to steal something"},
	{PTA_RunAfter,		"Has hold of ~, a thief",			"Running after ~, a thief"},
	{PTA_Burgle,		"Breaking in somewhere",			"Off to break in somewhere"},
	{PTA_StealCar,		"Stealing a car",					"In a stolen car, or on the way to one"},
	{PTA_FetchCar,		"Fetching their stolen car",		"On the way to fetch their stolen car"},
	{PTA_GetDown,		"Down, while somebody shoots",		NULL},
	{PTA_Aim,			"Facing ~ with a weapon drawn",	NULL},
	{PTA_Stunned,		"Knocked down by a rubber bullet",	NULL},
	{PTA_HoldOut,		"Holding out against the police with a gun",	NULL},
	{PTA_GiveUp,		"Giving up to the police",			NULL},
	{PTA_KeepBack,		"Keeping back from ~, who has a gun, until an enforcer comes",	NULL},
	{PTA_Enforce,		"Face to face with ~, who has a gun",	"Coming for ~, who has a gun"},
	{PTA_KeepStreets,	"About with their gang",			"On the way to their gang"},
	{PTA_Protection,	"Asking for protection money",		"Off to a shop for protection money"},
	{PTA_Avenge,		"Paying ~ back for one of their gang",	"After ~, for one of their gang"},
	{PTA_AskRound,		"Asking round about a killing",		"Off to ask round about a killing"},
	{PTA_Job,			"Robbing somewhere with their gang",	"Off to rob somewhere with their gang"},
	{PTA_JobOutside,	"Looking out for their gang",		"Off to look out for their gang"},
	{PTA_JobDrive,		"Waiting with a car for their gang",	"Off to find a car for their gang"},
	{PTA_HeldUp,		"Held up by ~",						NULL},
	{PTA_JobWatch,		"Watching a bank",					"Off to look at a bank"},
	{CTK_Air,			"Seeing to a window or a fan",		"Off to see to a window or a fan"},
	{PTA_GoAlong,		"Out with ~",						"On the way with ~"},
	{PTA_SitAlong,		"Out with ~",						"On the way with ~"},
	{PTA_EatSent,		"Eating what a courier brought",	"Sitting down to what a courier brought"},
	{PTA_EatLunch,		"Eating the lunch they brought",	NULL},
	{PTA_LookOut,		"On the look-out for ~",			"Off to look out for ~"},
	{PTA_SellStolen,	"Selling something stolen",			"Off to sell something stolen"},
	{PTA_PrisonSleep,	"Asleep in prison",					"In prison, going to bed"},
	{PTA_InPrisonCell,	"In their cell in prison",			"In prison, on the way to their cell"},
	{PTA_PrisonEat,		"Eating in prison",					"In prison, on the way to a meal"},
	{PTA_PrisonYard,	"Out in the prison yard",			"In prison, on the way to the yard"},
	{PTA_PrisonVisited,	"In prison, talking to ~ through the glass",	"In prison, on the way to see ~"},
	{PTA_VisitPrison,	"Visiting ~ in prison",				"On the way to visit ~ in prison"},
};


static const char* const	gaszHomePhrases[] =
{
	"Home", "Squat", "Shack", "Sleeping pod", "Bunk room", "Studio flat", "Hotel room", "Caretaker's flat", "Shared flat", "Home over a shop", "Family flat", "House", "Open-plan home", "Penthouse",
};
static_assert(NUM_ROWS(gaszHomePhrases) == HK_Firm, "A row for each kind of home.");


static const char* const	gaszWorkplaces[] =
{
	"empty lot", "park", "car park", "offices", "data hall", "hotel", "shops", "apartments", "school", "clinic", "police station", "factory", "warehouse", "power station", "yard", "slum", "prison", "canal", "railway arches", "shops under the motorway", "slip road",
};
static_assert(NUM_ROWS(gaszWorkplaces) == LU_Max, "A row for each use.");


//////////////////////////////////////////////////////////////////////////
//
// NULL for a task that has none.
//
//////////////////////////////////////////////////////////////////////////
const char* GetTaskPhrase(uint16 uiTask, bool bGoing)
{
	const STaskPhrase*	psPhrase;
	size				ui;

	for (ui = 0; ui < NUM_ROWS(gasTaskPhrases); ui++)
	{
		psPhrase = &gasTaskPhrases[ui];
		if (psPhrase->uiTask == uiTask)
		{
			return (bGoing && (psPhrase->szGoing != NULL)) ? psPhrase->szGoing : psPhrase->szDoing;
		}
	}
	return NULL;
}


const char* GetHomePhrase(uint8 uiHomeKind) { return gaszHomePhrases[(uiHomeKind < HK_Firm) ? uiHomeKind : (uint8)HK_None]; }


//////////////////////////////////////////////////////////////////////////
//
// What someone is to whoever the tie's of, or "".
//
//////////////////////////////////////////////////////////////////////////
const char* GetTiePhrase(uint8 uiTie)
{
	switch (uiTie)
	{
	case CTI_Family:	return "Family";
	case CTI_Partner:	return "Partner";
	case PTI_Flatmate:	return "Flatmate";
	case PTI_Neighbour:	return "Neighbour";
	case PTI_Friend:	return "Friend";
	case PTI_Workmate:	return "Workmate";
	case PTI_Owes:		return "Friend they owe money to";
	case PTI_IsOwed:	return "Friend who owes them money";
	case PTI_Parted:	return "Former partner";
	case PTI_Died:		return "Partner, who has died";
	default:			return "";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Goes there with Farah Okafor", by those she drives, or "Drives Dina Okafor and Farah Okafor there".  Nothing for most.
//
//////////////////////////////////////////////////////////////////////////
void AddPool(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCarPools*	pcPools;
	uint16		uiWith;
	int32		i;

	pcPools = pcPeople->GetPools();
	if (pcPools->GetDriverOf(uiWho) != BEHAVIOUR_NONE)
	{
		pcDest->Add("\nGoes there with ");
		pcDest->AddName(pcPeople, pcPools->GetDriverOf(uiWho));
		return;
	}
	i = 0;
	for (uiWith = pcPools->GetFirstWith(uiWho); uiWith != BEHAVIOUR_NONE; uiWith = pcPools->GetNextWith(uiWith))
	{
		pcDest->Add((i == 0) ? "\nDrives " : ((i == pcPools->NumWith(uiWho) - 1) ? " and " : ", "));
		pcDest->AddName(pcPeople, uiWith);
		i++;
	}
	pcDest->Add((i > 0) ? " there" : "");
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Shared with Farah Okafor, Dina Okafor and 3 more".  Nothing for someone who lives alone.
//
//////////////////////////////////////////////////////////////////////////
void AddSharedWith(CCardText* pcDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint16		uiOther;
	int32		iOthers;
	int32		iNamed;
	int32		i;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	iOthers = psHousehold->uiPeople - 1;
	iNamed = (iOthers <= CARD_NAMED + 1) ? iOthers : CARD_NAMED;  //One more's no longer than saying that there is one.
	i = 0;
	for (uiOther = psHousehold->uiFirst; (uiOther != BEHAVIOUR_NONE) && (i < iNamed); uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
	{
		if (uiOther != uiWho)
		{
			pcDest->Add((i == 0) ? "Shared with " : (((i == iNamed - 1) && (iNamed == iOthers)) ? " and " : ", "));
			pcDest->AddName(pcPeople, uiOther);
			i++;
		}
	}
	if (iNamed < iOthers)
	{
		pcDest->szText.Append(" and ")->Append(iOthers - iNamed)->Append(" more");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::Init(void)
{
	uiWho = BEHAVIOUR_NONE;
	cDoing.Init();
	cReason.Init();
	cMood.Init();
	eMood = CMD_None;
	memset(auiNeeds, 0, sizeof(auiNeeds));
	memset(auiMeters, 0, sizeof(auiMeters));
	iAge = 0;
	iTraits = 0;
	cJob.Init();
	cPool.Init();
	iFrom = CARD_NO_HOURS;
	iTo = CARD_NO_HOURS;
	iWage = 0;
	bHome = false;
	cHome.Init();
	asMembers.Init();
	cPartner.Init();
	cShared.Init();
	memset(&sMoney, 0, sizeof(sMoney));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::Kill(void)
{
	cShared.Kill();
	cPartner.Kill();
	asMembers.Kill();
	cHome.Kill();
	cPool.Kill();
	cJob.Kill();
	cMood.Kill();
	cReason.Kill();
	cDoing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of them from now on, whomever it was of.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::Make(CCityBehaviour* pcPeople, uint16 uiWhose)
{
	SCreature*	psCreature;

	Kill();
	Init();
	uiWho = uiWhose;
	psCreature = pcPeople->GetCreature(uiWho);
	memcpy(auiNeeds, psCreature->auiLevels, sizeof(auiNeeds));
	iAge = pcPeople->GetYears(uiWho);
	FindDoing(pcPeople);
	FindMood(pcPeople);
	FindMeters(pcPeople);
	FindTraits(psCreature, pcPeople->GetPerson(uiWho));
	FindHobbies(pcPeople);
	FindHurt(pcPeople);
	bHome = pcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE;
	if (!bHome)
	{
		return;
	}
	FindJob(pcPeople);
	FindPaidBy(pcPeople);
	FindHome(pcPeople);
	FindPartner(pcPeople);
	FindMoney(pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
// What they do and whom with, and why under it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindDoing(CCityBehaviour* pcPeople)
{
	SDoing*		psDoing;
	SWant*		psWant;
	const char*	szPhrase;
	size		uiStart;

	if (pcPeople->GetVisitors()->IsOut(uiWho))
	{
		cDoing.Add((pcPeople->GetVisitors()->Find(uiWho)->uiVisit == VS_Coming) ? (pcPeople->GetVisitors()->HasCarHere(uiWho) ? "Coming into the city by car" : "Coming into the city by train") : "Has gone home");
		return;
	}
	if (pcPeople->GetSteps()->IsFree(uiWho))
	{
		cDoing.Add((pcPeople->GetCreature(uiWho)->uiAge != CAG_Baby) ? "Doing nothing" : (pcPeople->IsAsleep(uiWho) ? "Asleep" : "Awake"));
		return;
	}
	psDoing = pcPeople->GetSteps()->Get(uiWho);
	psWant = &psDoing->sWant;
	szPhrase = ((psWant->uiTask == PTA_Stroll) && pcPeople->GetWalkers()->Get(uiWho)->bJogs) ? "Out for a jog" : GetTaskPhrase(psWant->uiTask, pcPeople->IsGoing(uiWho));
	if (IsArrestTask(psWant->uiTask) && (psDoing->uiStep > 0) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
	{
		szPhrase = IsBoundForPrison(pcPeople, psWant->sReason.uiWho) ? "Taking ~ to prison" : "Taking ~ to the cells";
	}
	if ((psWant->uiTask == PTA_TakeTrain) && pcPeople->GetVisitors()->HasCarHere(uiWho))
	{
		szPhrase = "Going home by car";
	}
	if (szPhrase != NULL)
	{
		cDoing.AddPhrase(szPhrase, pcPeople, psWant->sReason.uiWho);
	}
	else
	{
		AppendCapital(&cDoing.szText, pcPeople->GetTask(psWant->uiTask)->szName);
	}
	uiStart = cReason.StartSentence();
	AppendMeanwhile(&cReason.szText, pcPeople, uiWho, &cReason.asLinks);
	cReason.EndSentence(uiStart);
	FindReason(pcPeople, psWant, (szPhrase != NULL) && (strchr(szPhrase, '~') != NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// What brought them down, or that there's nobody there any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindHurt(CCityBehaviour* pcPeople)
{
	SHurt*	psHurt;
	CChars	szBy;

	psHurt = pcPeople->GetHurt()->Find(uiWho);
	if (psHurt == NULL)
	{
		return;
	}
	if (pcPeople->IsGone(uiWho))
	{
		cDoing.Kill();
		cDoing.Init();
		cDoing.Add((psHurt->uiBy == HB_Leaves) ? "Has left the city" : "Has died");
	}
	if (psHurt->uiBy != HB_Leaves)
	{
		szBy.Init("From ");
		szBy.Append(GetHurtBy(psHurt->uiBy));
		cReason.AddSentence(szBy.Text());
		szBy.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// bNamed if what they're doing already says whom it has to do with.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindReason(CCityBehaviour* pcPeople, SWant* psWant, bool bNamed)
{
	static const char*	aszNeeds[CN_Num] = { "Hungry", "Tired", "Needs the toilet", "Wants a wash", "Lonely", "Bored", "Frightened" };
	const char*			szAbout;
	size				uiStart;
	bool				bWith;

	if ((psWant->sReason.uiLevel == BL_Need) && (psWant->sReason.uiWhat < CN_Num))
	{
		cReason.AddSentence(aszNeeds[psWant->sReason.uiWhat]);
	}
	if ((psWant->sReason.uiLevel == BL_Duty) && (psWant->sReason.uiWhat < PDU_Chore + PCH_Num) && (psWant->sReason.uiWhat != PDU_Move))
	{
		cReason.AddSentence(gaszPersonDuties[psWant->sReason.uiWhat]);
	}
	if (!bNamed && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
	{
		szAbout = NULL;
		if (psWant->sReason.uiLevel == BL_Tie)
		{
			bWith = (pcPeople->GetInvites()->Get(uiWho)->uiTask == psWant->uiTask) || (pcPeople->GetAppointments()->Get(uiWho)->uiWith == psWant->sReason.uiWho);
			szAbout = bWith ? "With ~" : "For ~";
		}
		else if (psWant->uiTask == PTA_TellPolice)
		{
			szAbout = "About ~";
		}
		else if (psWant->uiTask == PTA_BeHeld)
		{
			szAbout = "Taken in by ~";
		}
		if (szAbout != NULL)
		{
			cReason.StartSentence();
			cReason.AddPhrase(szAbout, pcPeople, psWant->sReason.uiWho);
		}
	}
	AddSentenceServed(pcPeople);
	if ((psWant->uiTask == PTA_BeHeld) || IsArrestTask(psWant->uiTask))
	{
		uiStart = cReason.StartSentence();
		AppendWhatFor(&cReason.szText, pcPeople, (psWant->uiTask == PTA_BeHeld) ? uiWho : psWant->sReason.uiWho, &cReason.asLinks);
		cReason.EndSentence(uiStart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "There for burglary, and out in 3 days", for whoever's in prison.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::AddSentenceServed(CCityBehaviour* pcPeople)
{
	size	uiStart;

	if (pcPeople->GetPrison()->Find(uiWho) != NULL)
	{
		uiStart = cReason.StartSentence();
		cReason.Add("There ");
		AppendSentence(&cReason.szText, pcPeople, uiWho);
		cReason.EndSentence(uiStart);
	}
}

//////////////////////////////////////////////////////////////////////////
//
// Such as "for burglary, and out in 3 days", of somebody who's in prison.
//
//////////////////////////////////////////////////////////////////////////
void AppendSentence(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	static const char*	aszCrimes[CK_Num] = { "picking pockets", "hitting somebody", "robbery", "shoplifting", "burglary", "car theft", "badly hurting somebody", "a killing", "having a gun out", "shooting a robber", "making a shop pay", "letting a family's people go for money", "robbing somebody at home", "robbing a bank" };
	SPrisoner*			psPrisoner;
	int32				iDays;

	psPrisoner = pcPeople->GetPrison()->Find(uiWho);
	iDays = (int16)(psPrisoner->uiOut - pcPeople->GetDay());
	pszDest->Append("for ")->Append(aszCrimes[psPrisoner->uiKind])->Append(", and out ");
	if (iDays <= 0)
	{
		pszDest->Append("today");
	}
	else if (iDays == 1)
	{
		pszDest->Append("tomorrow");
	}
	else
	{
		pszDest->Append("in ")->Append(iDays)->Append(" days");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The deepest of what they're sad about, such as "Grieving for Mira Okafor".
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindSorrow(CCityBehaviour* pcPeople)
{
	SSorrow*	psSorrow;
	SSorrow*	psDeepest;
	size		ui;

	psDeepest = NULL;
	for (ui = 0; ui < pcPeople->GetGrief()->Num(); ui++)
	{
		psSorrow = pcPeople->GetGrief()->Get(ui);
		if ((psSorrow->uiWho == uiWho) && ((psDeepest == NULL) || (psSorrow->uiDepth > psDeepest->uiDepth)))
		{
			psDeepest = psSorrow;
		}
	}
	if (psDeepest == NULL)
	{
		return;
	}
	eMood = CMD_Bothered;
	if (psDeepest->uiFor == BEHAVIOUR_NONE)
	{
		cMood.Add("Grieving");		//Somebody else has their number by now.
	}
	else if (psDeepest->uiKind == SO_ParentsParted)
	{
		cMood.AddPhrase("Sad that ~ has moved out", pcPeople, psDeepest->uiFor);
	}
	else
	{
		cMood.AddPhrase((psDeepest->uiKind >= SO_Left) ? "Sad about parting from ~" : "Grieving for ~", pcPeople, psDeepest->uiFor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Angry with Mira Okafor, who's in the way".
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindMood(CCityBehaviour* pcPeople)
{
	SCityMood*	psMood;

	psMood = pcPeople->GetMoods()->Get(uiWho);
	if ((psMood->uiMood == CMO_None) || (psMood->uiUntil <= pcPeople->GetTicks()))
	{
		FindSorrow(pcPeople);
		return;
	}
	eMood = (psMood->uiMood == CMO_Angry) ? CMD_Angry : CMD_Bothered;
	switch (psMood->uiMood)
	{
	case CMO_FedUp:
		cMood.Add(pcPeople->GetWaiting()->GetJam(uiWho)->bOnStair ? "Fed up with waiting on the stairs" : "Fed up with waiting behind others");
		cMood.Add(pcPeople->GetWaiting()->GetJam(uiWho)->bAvoided ? "" : ", and going round");
		break;
	case CMO_Pushed:
		cMood.AddPhrase("Annoyed with ~, who pushed past them", pcPeople, psMood->uiAbout);
		break;
	case CMO_Angry:
		cMood.AddPhrase("Angry with ~, who's in the way", pcPeople, psMood->uiAbout);
		break;
	default:
		cMood.AddPhrase("Intimidated by ~, who's in the way", pcPeople, psMood->uiAbout);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::AddTrait(const char* const* paszSides, EScaleSide eSide)
{
	if (eSide != SS_Neither)
	{
		apszTraits[iTraits++] = paszSides[(eSide == SS_First) ? 0 : 1];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they're more than most are, and their habits.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindTraits(SCreature* psCreature, SPerson* psPerson)
{
	static const char* const	aaszCreature[CSC_Num][2] = { {"Sociable", "Solitary"}, {"Bold", "Timid"}, {"Lively", "Quiet"}, {"Calm", "Hot-tempered"} };
	static const char* const	aaszPerson[PSC_Num][2] = { {"Tidy", "Slovenly"}, {"Driven", "Idle"}, {"Thrifty", "Free with money"}, {"Honest", "Crooked"} };
	static const char* const	aszHabits[CARD_HABITS] = { "Smokes", "Drinks", "Gambles", "Prays" };
	int32						i;

	for (i = 0; i < CSC_Num; i++)
	{
		AddTrait(aaszCreature[i], GetScaleSide(psCreature->uiScales, (uint8)i));
	}
	for (i = 0; i < PSC_Num; i++)
	{
		AddTrait(aaszPerson[i], GetScaleSide(psPerson->uiScales, (uint8)i));
	}
	if ((psCreature->iHours >= NIGHT_OWL / 2) || (psCreature->iHours <= -NIGHT_OWL / 2 + 1))
	{
		apszTraits[iTraits++] = (psCreature->iHours > 0) ? "Night owl" : "Up early";
	}
	for (i = 0; i < CARD_HABITS; i++)
	{
		if ((psPerson->uiHabits & (HABIT_SMOKES << i)) != 0)
		{
			apszTraits[iTraits++] = aszHabits[i];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindHobbies(CCityBehaviour* pcPeople)
{
	int32	i;

	for (i = 0; i < PHB_Num; i++)
	{
		if (pcPeople->GetHobbies()->Has(uiWho, (EPersonHobby)i))
		{
			apszTraits[iTraits++] = GetHobbyName((EPersonHobby)i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindMeters(CCityBehaviour* pcPeople)
{
	uint16	uiRested;
	uint16	uiBreath;

	uiRested = pcPeople->GetGaits()->GetBreathRested(uiWho);
	uiBreath = pcPeople->GetWalkers()->GetBreath(uiWho, pcPeople->GetGaits()->GetBreathMost(uiWho));
	auiMeters[CMT_Stamina] = (uint8)((uiRested > 0) ? (int32)uiBreath * NEED_MET / uiRested : ((iAge < CARD_RUNS_FROM) ? NEED_MET : 0));
	auiMeters[CMT_Safety] = pcPeople->GetCreature(uiWho)->auiLevels[CN_Safety];
	auiMeters[CMT_Health] = GetHealth(pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's ill or hurt but up and about has less than half of it, and the less the longer it lasts yet.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCard::GetHealth(CCityBehaviour* pcPeople)
{
	SCreature*	psCreature;
	SHurt*		psHurt;

	psCreature = pcPeople->GetCreature(uiWho);
	psHurt = pcPeople->GetHurt()->Find(uiWho);
	if (pcPeople->IsGone(uiWho) || pcPeople->IsDead(uiWho))
	{
		return 0;
	}
	if ((psHurt != NULL) && (psHurt->uiState <= HS_Healing))
	{
		return gauiHurtHealths[psHurt->uiState];
	}
	return (uint8)((psCreature->uiUnwell == 0) ? NEED_MET : Greater(CARD_UNWELL - (int32)psCreature->uiUnwell * CARD_UNWELL_DAY, CARD_UNWELL / 2));
}


//////////////////////////////////////////////////////////////////////////
//
// A family that pays them besides, for helping its people or for looking away.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindPaidBy(CCityBehaviour* pcPeople)
{
	SFamily*	psFamily;

	psFamily = (pcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) ? pcPeople->GetFamilies()->FindFamilyOf(uiWho) : NULL;
	if (psFamily != NULL)
	{
		cJob.Add(pcPeople->GetFamilies()->IsBoughtOfficer(uiWho) ? "\nPaid to look away by the " : "\nPaid to say nothing of who they mend by the ");
		pcPeople->GetFamilies()->AppendFamilyName(&cJob.szText, psFamily);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they work or go to school, and when.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindJob(CCityBehaviour* pcPeople)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiPost;
	uint16				uiLot;
	bool				bStreet;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) && !pcPeople->HasHome(uiWho))
	{
		cJob.Add("Here for the day");
		return;
	}
	if (pcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE)
	{
		if (pcPeople->GetGangs()->Get(pcPeople->GetGangs()->GetOf(uiWho))->uiKind == GK_Family)
		{
			cJob.Add(pcPeople->GetGangs()->IsLeader(uiWho) ? "Runs the " : ((pcPeople->GetFamilies()->GetBookkeeper(pcPeople->GetFamilies()->FindFamilyOf(uiWho)) == uiWho) ? "Keeps the books of the " : "A lieutenant of the "));
		}
		else
		{
			cJob.Add(pcPeople->GetGangs()->IsLeader(uiWho) ? "Leads the " : "One of the ");
		}
		pcPeople->GetGangs()->AppendName(&cJob.szText, pcPeople->GetGangs()->GetOf(uiWho));
		return;
	}
	if (uiPost == BEHAVIOUR_NONE)
	{
		cJob.Add((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) ? "No work" : ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Old) ? "Doesn't work" : ""));
		return;
	}
	psPost = pcPeople->GetWork()->Get(uiPost);
	psKind = pcPeople->GetWorkOf(uiPost);
	uiLot = pcPeople->GetLotOfPost(uiPost);
	bStreet = (uiLot == CITY_NONE) || ((psKind != NULL) && (psKind->uiOpens == SV_Stall));
	if (psKind != NULL)
	{
		AppendWithoutArticle(&cJob.szText, psKind->szName);
		cJob.Add(bStreet ? " in the " : " at the ");
	}
	else
	{
		cJob.Add((psPost->uiWage == 0) ? "Goes to the " : (bStreet ? "Works in the " : "Works at the "));
	}
	cJob.AddLink((psPost->uiTask == PTA_KeepPark) ? "park" : bStreet ? "street" : gaszWorkplaces[pcPeople->GetParts()->pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse], RL_Post, uiWho);
	iFrom = psPost->sHours.uiFrom;
	iTo = psPost->sHours.uiTo;
	iWage = psPost->uiWage;
	AddPool(&cPool, pcPeople, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::AddPost(CCardText* pcDest)
{
	pcDest->AddText(&cJob);
	if (iFrom != CARD_NO_HOURS)
	{
		pcDest->Add("\n");
		AppendMinuteOfDay(&pcDest->szText, iFrom);
		pcDest->Add(" to ");
		AppendMinuteOfDay(&pcDest->szText, iTo);
	}
	pcDest->AddText(&cPool);
	if (iWage > 0)
	{
		pcDest->Add("\n");
		AppendRands(&pcDest->szText, iWage);
		pcDest->Add(" a day");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindHome(CCityBehaviour* pcPeople)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	SCardMember		sMember;
	uint16			uiOther;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		cHome.Add("Lives outside the city");
		return;
	}
	cHome.AddLink(GetHomePhrase(pcPeople->GetParts()->pcHomes->GetArea(psHousehold->uiDwelling)->uiKind), RL_Home, uiWho);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
	{
		if (uiOther != uiWho)
		{
			psTie = pcPeople->GetTies()->Find(uiWho, uiOther);
			sMember.uiWho = uiOther;
			sMember.szTie = (psTie != NULL) ? GetTiePhrase(psTie->uiKind) : "";
			asMembers.Add(&sMember);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're going out with if they don't live together, and that they're to move.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindPartner(CCityBehaviour* pcPeople)
{
	SCouple*	psCouple;
	SMove*		psMove;
	uint16		uiPartner;

	psMove = pcPeople->GetCouples()->FindMove(uiWho);
	uiPartner = pcPeople->GetCouples()->GetPartner(uiWho);
	if (psMove != NULL)
	{
		cPartner.AddPhrase((psMove->uiWith != BEHAVIOUR_NONE) ? "Moving in with ~" : "Moving out", pcPeople, psMove->uiWith);
	}
	else if ((uiPartner != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiPartner)->uiHousehold != pcPeople->GetPerson(uiWho)->uiHousehold))
	{
		psCouple = pcPeople->GetCouples()->Find(uiWho);
		if (pcPeople->GetCouples()->FindMove(uiPartner) != NULL)
		{
			cPartner.AddPhrase("~ is moving in with them", pcPeople, uiPartner);
		}
		else
		{
			cPartner.AddPhrase(((psCouple != NULL) && pcPeople->GetCouples()->IsLookingForHome(psCouple)) ? "Looking for a place with ~" : "Going out with ~", pcPeople, uiPartner);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCard::FindMoney(CCityBehaviour* pcPeople)
{
	CHouseholds*	pcHouseholds;
	SHousehold*		psHousehold;
	size			ui;

	pcHouseholds = pcPeople->GetHouseholds();
	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	AddSharedWith(&cShared, pcPeople, uiWho);
	sMoney.iTotal = psHousehold->iMoney;
	sMoney.iOnThem = pcHouseholds->GetPocket(uiWho);
	for (ui = 0; ui < asMembers.NumElements(); ui++)
	{
		sMoney.iOnOthers += pcHouseholds->GetPocket(asMembers.Get(ui)->uiWho);
	}
	sMoney.iAtHome = psHousehold->uiAtHome;
	sMoney.iInBank = pcHouseholds->GetInBank(pcPeople->GetPerson(uiWho)->uiHousehold);
	sMoney.iRentOwed = (psHousehold->uiDwelling != BEHAVIOUR_NONE) ? (int32)psHousehold->uiWeeksOwed * pcHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent : 0;
	sMoney.iDebt = psHousehold->uiDebt;
	sMoney.iCareOwed = psHousehold->uiCareOwed;
}
