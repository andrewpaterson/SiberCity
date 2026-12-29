#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define GANGS_TEST_PEOPLE	2000
#define GANGS_TEST_LEAST	14		//That any has.
#define GANGS_TEST_DAYS		2
#define GANGS_TEST_SQUARES	8		//Of the map, that any has at least.
#define GANGS_TEST_NEAR		4		//Game cells between two who stand together.


//////////////////////////////////////////////////////////////////////////
//
// Everybody in one is grown, without a child at home, and has no other work.  Those of the free one live in the slum, and the others
// don't.  How many are wrong.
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
		uiGang = pcPeople->GetGangOf(uiWho);
		if (uiGang == GANG_NONE)
		{
			continue;
		}
		iWrong += ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)) ? 1 : 0;
		iWrong += ((pcPeople->GetSlumOf(uiWho) != CITY_NONE) != (pcPeople->GetGang(uiGang)->uiKind == GK_Free)) ? 1 : 0;
		for (uiOther = pcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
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
	pcPeople->GetLayers()->FindSquaresOf(pcPeople->GetGang(uiGang)->uiColour, &asSquares);
	gcLogger.Info2("Squares of their streets: ", IntToString((int)asSquares.NumElements()), NULL);
	AssertTrue(asSquares.NumElements() >= GANGS_TEST_SQUARES);
	AssertInt(uiGang, pcPeople->GetGangAt(*asSquares.Get(0)));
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
	int32	iWrong;
	bool	bTogether;

	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetGangOf(uiWho) == GANG_NONE)
		{
			iWrong += ((pcPeople->GetPerson(uiWho)->uiDress == PDR_Gang) || (pcPeople->GetTaskOf(uiWho) == PTA_KeepStreets)) ? 1 : 0;
			continue;
		}
		if ((pcPeople->GetTaskOf(uiWho) != PTA_KeepStreets) || pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		iWrong += (pcPeople->GetGangAt(GetPlaceCell(pcPeople->GetPlace(uiWho))) == pcPeople->GetGangOf(uiWho)) ? 0 : 1;
		bTogether = false;
		for (uiOther = 0; (uiOther < pcPeople->NumWhos()) && !bTogether; uiOther++)
		{
			bTogether = (uiOther != uiWho) && (pcPeople->GetGangOf(uiOther) == pcPeople->GetGangOf(uiWho)) && (pcPeople->GetTaskOf(uiOther) == PTA_KeepStreets) &&
				(GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiOther)), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= GANGS_TEST_NEAR);
		}
		(*piAbout)++;
		*piDressed += (pcPeople->GetPerson(uiWho)->uiDress == PDR_Gang) ? 1 : 0;
		*piTogether += bTogether ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// A small city has one of each kind, and each still has its people and its leader some days later.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmallCity(CCityMaker* pcMaker)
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

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 7 * 60, GANGS_TEST_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	AssertInt(2, (int)pcPeople->NumGangs());
	AssertInt(GK_Owned, pcPeople->GetGang(0)->uiKind);
	AssertInt(GK_Free, pcPeople->GetGang(1)->uiKind);
	AssertInt(0, CountWrong(pcPeople));
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		aiIn[uiGang] = pcPeople->CountGang(uiGang);
		AssertTrue(aiIn[uiGang] >= GANGS_TEST_LEAST);
		AssertTrue(pcPeople->IsGangLeader(pcPeople->GetGang(uiGang)->uiLeader));
		szName.Init();
		pcPeople->AppendGangName(&szName, uiGang);
		gcLogger.Info2("The ", szName.Text(), " have ", IntToString(aiIn[uiGang]), " of ", IntToString(pcPeople->GetGang(uiGang)->uiMost), NULL);
		szName.Kill();
		CheckStreets(pcPeople, uiGang);
	}
	iWrong = 0;
	iAbout = 0;
	iDressed = 0;
	iTogether = 0;
	for (iTick = 0; iTick < GANGS_TEST_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		iWrong += (iTick % (30 * TICKS_IN_MINUTE) == 0) ? CountWrongAbout(pcPeople, &iAbout, &iDressed, &iTogether) : 0;
	}
	gcLogger.Info2("About with their gang, by the half hour: ", IntToString(iAbout), ", in its colours ", IntToString(iDressed), ", with somebody by them ", IntToString(iTogether), ", wrong ", IntToString(iWrong), NULL);
	AssertInt(0, iWrong);
	AssertTrue(iAbout > 100);
	AssertTrue(iDressed * 4 > iAbout * 3);
	AssertTrue(iTogether * 2 > iAbout);
	AssertInt(0, CountWrong(pcPeople));
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		gcLogger.Info2("After some days there are ", IntToString(pcPeople->CountGang(uiGang)), NULL);
		AssertTrue(pcPeople->CountGang(uiGang) >= aiIn[uiGang] - 2);
		AssertTrue(pcPeople->IsGangLeader(pcPeople->GetGang(uiGang)->uiLeader));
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
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(5, 192, 192);
	TestSmallCity(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
