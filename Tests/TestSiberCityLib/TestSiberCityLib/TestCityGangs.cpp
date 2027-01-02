#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define GANGS_TEST_PEOPLE	2000
#define GANGS_TEST_LEAST	14		//That any has.
#define GANGS_TEST_DAYS		2
#define GANGS_TEST_FRONT	8		//Days at most, until any of the family has been at its front.
#define GANGS_TEST_SQUARES	8		//Of the map, that any has at least.
#define GANGS_TEST_NEAR		4		//Game cells between two who stand together.


//////////////////////////////////////////////////////////////////////////
//
// Everybody in one is grown, without a child at home, and has no other work.  Those of the free one live in the slum, and the others
// don't.  Those who run a family may have children.  How many are wrong.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	uint16	uiOther;
	uint8	uiGang;
	int32	iWrong;

	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiGang = pcPeople->GetGangs()->GetOf(uiWho);
		if (uiGang == GANG_NONE)
		{
			continue;
		}
		iWrong += ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)) ? 1 : 0;
		iWrong += ((pcPeople->GetGangs()->GetSlumOf(uiWho) != CITY_NONE) != (pcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Free)) ? 1 : 0;
		for (uiOther = (pcPeople->GetGangs()->Get(uiGang)->uiKind != GK_Family) ? pcPeople->GetHouseholdOf(uiWho)->uiFirst : (uint16)BEHAVIOUR_NONE; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			iWrong += (pcPeople->GetCreature(uiOther)->uiAge < CAG_Grown) ? 1 : 0;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Each has some streets, and those that are beside each other are all of them.
//
//////////////////////////////////////////////////////////////////////////
static void CheckStreets(CCityBehaviour* pcPeople, uint8 uiGang)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	CArrayTemplate<SInt32Vec2>	asReached;
	size						ui;
	size						uiOther;
	int32						iFar;

	asSquares.Init();
	asReached.Init();
	pcPeople->GetLayers()->FindSquaresOf(pcPeople->GetGangs()->Get(uiGang)->uiColour, &asSquares);
	gcLogger.Info2("Squares of their streets: ", IntToString((int)asSquares.NumElements()), NULL);
	AssertTrue(asSquares.NumElements() >= GANGS_TEST_SQUARES);
	AssertInt(uiGang, pcPeople->GetGangs()->GetAt(*asSquares.Get(0)));
	asReached.Add(asSquares.Get(0));
	asSquares.RemoveAt(0);
	for (ui = 0; ui < asReached.NumElements(); ui++)
	{
		for (uiOther = asSquares.NumElements(); uiOther > 0; uiOther--)
		{
			iFar = abs(asSquares.Get(uiOther - 1)->x - asReached.Get(ui)->x) + abs(asSquares.Get(uiOther - 1)->y - asReached.Get(ui)->y);
			if (iFar == LAYER_CELLS)
			{
				asReached.Add(asSquares.Get(uiOther - 1));
				asSquares.RemoveAt(uiOther - 1);
			}
		}
	}
	AssertInt(0, (int)asSquares.NumElements());
	asReached.Kill();
	asSquares.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever stands about with theirs is on its streets, and most are in its colours, unless they came from elsewhere.  Nobody else is ever
// dressed so.  How many are wrong.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongAbout(CCityBehaviour* pcPeople, int32* piAbout, int32* piDressed, int32* piTogether)
{
	uint16	uiWho;
	uint16	uiOther;
	uint8	uiAt;
	int32	iWrong;
	bool	bTogether;

	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetCreature(uiWho)->uiLife >= CLF_Dead)
		{
			continue;		//They're in no gang any more, and lie there in what they had on.
		}
		if (pcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE)
		{
			iWrong += ((pcPeople->GetPerson(uiWho)->uiDress == PDR_Gang) || (pcPeople->GetTaskOf(uiWho) == PTA_KeepStreets)) ? 1 : 0;
			continue;
		}
		if ((pcPeople->GetTaskOf(uiWho) != PTA_KeepStreets) || (pcPeople->GetSteps()->Get(uiWho)->uiStep == 0) || pcPeople->GetWalkers()->IsWalking(uiWho) || (pcPeople->GetGangs()->Get(pcPeople->GetGangs()->GetOf(uiWho))->uiKind == GK_Family))
		{
			continue;		//Whoever's still on the way may stop anywhere for a moment.
		}
		uiAt = pcPeople->GetGangs()->GetAt(GetPlaceCell(pcPeople->GetPlace(uiWho)));
		iWrong += ((uiAt == pcPeople->GetGangs()->GetOf(uiWho)) || pcPeople->GetFeuds()->IsRivals(uiAt, pcPeople->GetGangs()->GetOf(uiWho))) ? 0 : 1;
		bTogether = false;
		for (uiOther = 0; (uiOther < pcPeople->NumWhos()) && !bTogether; uiOther++)
		{
			bTogether = (uiOther != uiWho) && (pcPeople->GetGangs()->GetOf(uiOther) == pcPeople->GetGangs()->GetOf(uiWho)) && (pcPeople->GetTaskOf(uiOther) == PTA_KeepStreets) &&
				(GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiOther)), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= GANGS_TEST_NEAR);
		}
		(*piAbout)++;
		*piDressed += (pcPeople->GetPerson(uiWho)->uiDress == PDR_Gang) ? 1 : 0;
		iWrong += ((pcPeople->GetPerson(uiWho)->uiDress == PDR_Gang) && (pcPeople->GetLook(uiWho)->auiCloths[PS_Top] != PERSON_CLOTH_GANGS + pcPeople->GetGangs()->Get(pcPeople->GetGangs()->GetOf(uiWho))->uiColour)) ? 1 : 0;
		*piTogether += bTogether ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// A family's boss has the corporation that its front's of, and has people, a bookkeeper among them, a doctor and somebody of the police.
//
//////////////////////////////////////////////////////////////////////////
static void CheckFamily(CCityBehaviour* pcPeople, SFamily* psFamily)
{
	CChars	szName;
	SOwner	sOwner;
	uint16	uiBoss;

	uiBoss = pcPeople->GetGangs()->Get(psFamily->uiGang)->uiLeader;
	sOwner = pcPeople->GetOwning()->GetOfArea(psFamily->uiFront);
	AssertTrue(pcPeople->GetGangs()->IsLeader(uiBoss));
	AssertInt(OW_Corporation, sOwner.uiKind);
	AssertInt(uiBoss, pcPeople->GetOwners()->GetCorporation(sOwner.uiWhich)->uiOwner);
	AssertTrue((pcPeople->GetParts()->pcHomes->GetArea(psFamily->uiFront)->uiServices & (((uint32)1 << SV_Club) | ((uint32)1 << SV_Baths))) != 0);
	AssertTrue(pcPeople->GetFamilies()->FindFamilyOf(uiBoss) == psFamily);
	AssertTrue(pcPeople->GetFamilies()->FindFamilyOf(pcPeople->GetGangs()->Get(0)->uiLeader) == psFamily);
	AssertTrue(pcPeople->GetFamilies()->FindFamilyOf(pcPeople->GetGangs()->Get(1)->uiLeader) == NULL);
	AssertTrue(pcPeople->GetGangs()->Count(psFamily->uiGang) >= 3);
	AssertTrue(pcPeople->GetFamilies()->GetBookkeeper(psFamily) != uiBoss);
	AssertTrue(psFamily->uiDoctor != BEHAVIOUR_NONE);
	AssertTrue(psFamily->uiWorkshop != BEHAVIOUR_NONE);
	AssertTrue(pcPeople->GetFamilies()->IsBoughtOfficer(psFamily->auiOfficers[0]));
	AssertFalse(pcPeople->GetFamilies()->IsBoughtOfficer(psFamily->uiDoctor));
	AssertInt(PDR_Police, pcPeople->GetWork()->Get(pcPeople->GetPerson(psFamily->auiOfficers[0])->uiPost)->uiDress);
	szName.Init();
	pcPeople->GetFamilies()->AppendFamilyName(&szName, psFamily);
	gcLogger.Info2("The ", szName.Text(), " has ", IntToString(pcPeople->GetGangs()->Count(psFamily->uiGang)), " people and ", IntToString(pcPeople->GetGangs()->Get(psFamily->uiGang)->iMoney), "; its workshop is ", IntToString(psFamily->uiWorkshop), NULL);
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a family's people are at its front.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountAtFront(CCityBehaviour* pcPeople, SFamily* psFamily)
{
	uint16	uiWho;
	int32	iAt;

	iAt = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iAt += ((pcPeople->GetGangs()->GetOf(uiWho) == psFamily->uiGang) && (pcPeople->GetTaskOf(uiWho) == PTA_KeepStreets) && !pcPeople->GetWalkers()->IsWalking(uiWho) && (pcPeople->GetParts()->pcHomes->GetAreaAt(pcPeople->GetPlace(uiWho)) == psFamily->uiFront)) ? 1 : 0;
	}
	return iAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody of a street gang goes out with one to three others of it, unless it has nobody else for them, and a family's people don't.
//
//////////////////////////////////////////////////////////////////////////
static void CheckCrews(CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint8>	auiIn;
	CCityGangs*				pcGangs;
	SGangCrew*				psCrew;
	uint16					uiWho;
	size					ui;
	int32					aiOf[CREW_MOST + 1];
	int32					i;

	pcGangs = pcPeople->GetGangs();
	InitFilled(&auiIn, pcPeople->NumWhos(), (uint8)0);
	memset(aiOf, 0, sizeof(aiOf));
	for (ui = 0; ui < pcGangs->NumCrews(); ui++)
	{
		psCrew = pcGangs->GetCrew(ui);
		AssertTrue(psCrew->uiNum <= CREW_MOST);
		aiOf[psCrew->uiNum]++;
		for (i = 0; i < psCrew->uiNum; i++)
		{
			AssertInt(psCrew->uiGang, pcGangs->GetOf(psCrew->auiWhos[i]));
			AssertPointer(psCrew, pcGangs->GetCrewOf(psCrew->auiWhos[i]));
			(*auiIn.Get(psCrew->auiWhos[i]))++;
		}
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		AssertInt(((pcGangs->GetOf(uiWho) != GANG_NONE) && (pcGangs->Get(pcGangs->GetOf(uiWho))->uiKind != GK_Family)) ? 1 : 0, *auiIn.Get(uiWho));
	}
	gcLogger.Info2("They go out ", IntToString(aiOf[2]), " times in twos, ", IntToString(aiOf[3]), " in threes and ", IntToString(aiOf[4]), " in fours, and ", IntToString(aiOf[1]), " by themselves", NULL);
	AssertTrue(aiOf[1] <= 2);		//A gang whose crews are all full.
	AssertTrue(aiOf[2] > 0);
	auiIn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many who are about with a street gang walk, and how many of them with others.  Nobody has the same place as another with whoever
// leads them.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWalking(CCityBehaviour* pcPeople, int32* piWalking)
{
	CWalkerCompany*			pcCompany;
	CArrayTemplate<uint8>	auiPlaces;
	SCityWalker*			psWalker;
	uint16					uiWho;
	int32					iTogether;

	iTogether = 0;
	pcCompany = pcPeople->GetWalkers()->GetCompany();
	InitFilled(&auiPlaces, pcPeople->NumWhos(), (uint8)0);
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		psWalker = pcPeople->GetWalkers()->Get(uiWho);
		if (pcCompany->IsBeside(uiWho))
		{
			AssertTrue(psWalker->uiBesideAt < BESIDE_MOST);
			AssertFalse((*auiPlaces.Get(psWalker->uiBeside) & (1 << psWalker->uiBesideAt)) != 0);
			*auiPlaces.Get(psWalker->uiBeside) |= (uint8)(1 << psWalker->uiBesideAt);
		}
		if ((pcPeople->GetTaskOf(uiWho) == PTA_KeepStreets) && (pcPeople->GetGangs()->GetCrewOf(uiWho) != NULL) && ((psWalker->uiLeg == WK_Street) || pcCompany->IsBeside(uiWho)))
		{
			(*piWalking)++;
			iTogether += (pcCompany->IsBeside(uiWho) || (pcCompany->CountBeside(uiWho) > 0)) ? 1 : 0;
		}
	}
	auiPlaces.Kill();
	return iTogether;
}


//////////////////////////////////////////////////////////////////////////
//
// A small city has one of each kind, and each still has its people and its leader some days later.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmallCity(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CChars					szName;
	int32					aiIn[2];
	uint8					uiGang;
	int32					iTick;
	int32					iWrong;
	int32					iAbout;
	int32					iDressed;
	int32					iTogether;
	int32					iAtFront;
	int32					iWalking;
	int32					iInCrews;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, GANGS_TEST_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	AssertInt(3, (int)pcPeople->GetGangs()->Num());
	AssertInt(1, (int)pcPeople->GetFamilies()->NumFamilies());
	if ((pcPeople->GetGangs()->Num() != 3) || (pcPeople->GetFamilies()->NumFamilies() != 1))
	{
		return;
	}
	AssertInt(GK_Family, pcPeople->GetGangs()->Get(2)->uiKind);
	CheckFamily(pcPeople, pcPeople->GetFamilies()->GetFamily(0));
	AssertInt(GK_Owned, pcPeople->GetGangs()->Get(0)->uiKind);
	AssertInt(GK_Free, pcPeople->GetGangs()->Get(1)->uiKind);
	AssertInt(0, CountWrong(pcPeople));
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		aiIn[uiGang] = pcPeople->GetGangs()->Count(uiGang);
		AssertTrue(aiIn[uiGang] >= GANGS_TEST_LEAST);
		AssertTrue(pcPeople->GetGangs()->IsLeader(pcPeople->GetGangs()->Get(uiGang)->uiLeader));
		szName.Init();
		pcPeople->GetGangs()->AppendName(&szName, uiGang);
		gcLogger.Info2("The ", szName.Text(), " have ", IntToString(aiIn[uiGang]), " of ", IntToString(pcPeople->GetGangs()->Get(uiGang)->uiMost), NULL);
		szName.Kill();
		CheckStreets(pcPeople, uiGang);
	}
	TickMinutes(&pSimulation, 1);
	CheckCrews(pcPeople);
	iWalking = 0;
	iInCrews = 0;
	iWrong = 0;
	iAbout = 0;
	iDressed = 0;
	iTogether = 0;
	iAtFront = 0;
	for (iTick = 0; iTick < GANGS_TEST_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		iWrong += (iTick % (30 * TICKS_IN_MINUTE) == 0) ? CountWrongAbout(pcPeople, &iAbout, &iDressed, &iTogether) : 0;
		iAtFront += (iTick % (5 * TICKS_IN_MINUTE) == 0) ? CountAtFront(pcPeople, pcPeople->GetFamilies()->GetFamily(0)) : 0;
		iInCrews += (iTick % (5 * TICKS_IN_MINUTE) == 0) ? CountWalking(pcPeople, &iWalking) : 0;
	}
	gcLogger.Info2("Of ", IntToString(iWalking), " who walked about with their gang, by each five minutes, ", IntToString(iInCrews), " were with others", NULL);
	AssertTrue(iWalking > 100);
	AssertTrue(iInCrews * 5 > iWalking);
	gcLogger.Info2("About with their gang, by the half hour: ", IntToString(iAbout), ", in its colours ", IntToString(iDressed), ", with somebody by them ", IntToString(iTogether), ", wrong ", IntToString(iWrong), NULL);
	for (; (iTick < GANGS_TEST_FRONT * MINUTES_IN_DAY * TICKS_IN_MINUTE) && (iAtFront == 0); iTick++)
	{
		pSimulation->Tick();
		iAtFront += (iTick % (5 * TICKS_IN_MINUTE) == 0) ? CountAtFront(pcPeople, pcPeople->GetFamilies()->GetFamily(0)) : 0;
	}
	gcLogger.Info2("The family's people were at their front ", IntToString(iAtFront), " times, by each five minutes", NULL);
	AssertTrue(iAtFront > 0);		//From none to 289 in two days of eight towns.
	CheckFamily(pcPeople, pcPeople->GetFamilies()->GetFamily(0));
	AssertTrue(iWrong * 20 <= iAbout);		//A few stand just off their streets in some towns.
	AssertTrue(iAbout > 100);
	AssertTrue(iDressed * 4 > iAbout * 3);
	AssertTrue(iTogether * 2 > iAbout);
	AssertInt(0, CountWrong(pcPeople));
	CheckCrews(pcPeople);
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		gcLogger.Info2("After some days there are ", IntToString(pcPeople->GetGangs()->Count(uiGang)), NULL);
		AssertTrue(pcPeople->GetGangs()->Count(uiGang) >= aiIn[uiGang] - 2);
		AssertTrue(pcPeople->GetGangs()->IsLeader(pcPeople->GetGangs()->Get(uiGang)->uiLeader));
	}
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGangs(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 192, 192);
	TestSmallCity(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
