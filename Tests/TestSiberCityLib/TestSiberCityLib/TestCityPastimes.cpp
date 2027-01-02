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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityOutdoors.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/OutdoorSpots.h"
#include "SiberCityLib/WorkMovements.h"
#include "SiberCityLib/WorkTables.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/Playthings.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/SwingSeats.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define PASTIMES_PEOPLE		2500
#define PASTIMES_MINUTES	(12 * 60)


//////////////////////////////////////////////////////////////////////////
//
// A chess table has two seats that face each other with the board between them, each got on to from its own side, or none.
//
//////////////////////////////////////////////////////////////////////////
static void TestChessTables(CCityBehaviour* pcPeople)
{
	SRoomSpot*	psSpot;
	SRoomSpot*	psAcross;
	uint32		uiSpot;
	uint16		uiOutdoors;
	int32		iTables;
	int32		iWrong;
	int32		iApart;

	uiOutdoors = pcPeople->GetParts()->pcHomes->GetOutdoors();
	iTables = 0;
	iWrong = 0;
	for (uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess); uiSpot != HOME_SPOTS_NONE; uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess, uiSpot))
	{
		psSpot = pcPeople->GetSpot(uiSpot);
		if (psSpot->uiPlace != 0)
		{
			continue;
		}
		iTables++;
		psAcross = pcPeople->GetSpot(uiSpot + 1);
		iApart = abs(psSpot->sBody.x - psAcross->sBody.x) + abs(psSpot->sBody.y - psAcross->sBody.y);
		iWrong += ((psSpot->uiProp == PR_ChessTable) && (psAcross->uiProp == PR_ChessTable) && (psAcross->uiPlace == 1) && (psAcross->uiTask == PTA_PlayChess)) ? 0 : 1;
		iWrong += (psSpot->uiBodyFacing == GetOppositeSide((ECitySide)psAcross->uiBodyFacing)) ? 0 : 1;
		iWrong += ((iApart >= 5 * WALK_UNITS) && (iApart <= 7 * WALK_UNITS)) ? 0 : 1;
		iWrong += psSpot->sPlace.Is(psAcross->sPlace) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iTables), " chess tables", NULL);
	AssertTrue(iTables > 0);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who sit at one for long have somebody across from them, and come to know each other.
//
//////////////////////////////////////////////////////////////////////////
static void TestChess(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint16					uiWho;
	uint16					uiOther;
	int32					iMinute;
	int32					iPlayed;
	int32					iWaited;
	CArrayTemplate<uint8>	auiSteps;	//Of a game that they were at a minute ago, by person.
	uint8					uiBefore;
	int32					iGames;
	int32					iGivenUp;
	int32					iMixed;
	int32					iStrangers;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	TestChessTables(pcPeople);
	InitFilled(&auiSteps, pcPeople->NumWhos(), (uint8)0);
	iGames = 0;
	iGivenUp = 0;
	iPlayed = 0;
	iWaited = 0;
	iMixed = 0;
	iStrangers = 0;
	iWrong = 0;
	for (iMinute = 0; iMinute < PASTIMES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiBefore = *auiSteps.Get(uiWho);
			*auiSteps.Get(uiWho) = (uint8)((pcPeople->GetTaskOf(uiWho) == PTA_PlayChess) ? pcPeople->GetSteps()->Get(uiWho)->uiStep : 0);
			iGames += ((uiBefore < 3) && (*auiSteps.Get(uiWho) >= 3)) ? 1 : 0;
			iGivenUp += ((uiBefore > 0) && (uiBefore < 3) && (*auiSteps.Get(uiWho) == 0)) ? 1 : 0;
			if (*auiSteps.Get(uiWho) == 0)
			{
				continue;
			}
			if (pcPeople->GetSteps()->Get(uiWho)->uiStep < 3)
			{
				iWaited++;
				continue;
			}
			uiOther = pcPeople->GetPastimes()->GetOpponent(uiWho);
			iWrong += ((uiOther != BEHAVIOUR_NONE) && (pcPeople->GetPastimes()->GetOpponent(uiOther) == uiWho)) ? 0 : 1;
			iPlayed++;
			if ((uiOther != BEHAVIOUR_NONE) && (pcPeople->GetSteps()->Get(uiWho)->uiStep == 6))
			{
				iMixed++;
				iStrangers += (pcPeople->GetTies()->Find(uiWho, uiOther) == NULL) ? 1 : 0;
			}
		}
	}
	auiSteps.Kill();
	gcLogger.Info2(IntToString(iGames), " began a game of chess, and ", IntToString(iGivenUp), " gave up waiting", NULL);
	gcLogger.Info2(IntToString(iPlayed), " minutes played at chess, ", IntToString(iWaited), " waited for somebody, ", IntToString(iStrangers), " of ", IntToString(iMixed), " after they'd met still strangers", NULL);
	AssertTrue(iPlayed > 60);
	AssertTrue(iPlayed * 2 > iWaited);		//It's about 70 games in this town, and 1700 to 2100 minutes.  In one with 8 games it's chance.
	AssertTrue(iWrong * 20 <= iPlayed);		//One goes before the other for a minute.
	AssertTrue(iMixed > 0);
	AssertTrue(iStrangers * 3 < iMixed);		//Some know as many as they can already, and like them more.
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on something in a playground goes round it without a jump, but from where they sit down or get up, stays by it, and is where they were
// after one round.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlayMoments(void)
{
	const uint16	auiProps[] = {PR_Swings, PR_Slide, PR_ScrapClimber, PR_BasketballHoop};
	SPlayMoment		sBefore;
	SPlayMoment		sMoment;
	uint32			uiTick;
	size			ui;
	uint8			uiPlace;
	int32			iJumps;
	int32			iFar;
	int32			iHighest;

	for (ui = 0; ui < sizeof(auiProps) / sizeof(uint16); ui++)
	{
		iJumps = 0;
		iFar = 0;
		iHighest = 0;
		for (uiPlace = 0; uiPlace < PLAYTHING_PLACES; uiPlace++)
		{
			sBefore = GetPlayMoment(auiProps[ui], uiPlace, GetPlayRound(auiProps[ui]) - 1);
			for (uiTick = 0; uiTick < GetPlayRound(auiProps[ui]); uiTick++)
			{
				sMoment = GetPlayMoment(auiProps[ui], uiPlace, uiTick);
				iJumps += ((abs(sMoment.sFrom.x - sBefore.sFrom.x) + abs(sMoment.sFrom.y - sBefore.sFrom.y) > WALK_UNITS * 3 / 2) || (abs(sMoment.sFrom.z - sBefore.sFrom.z) > WALK_UNITS * 5 / 2)) ? 1 : 0;
				iJumps += (abs(sMoment.sBall.x - sBefore.sBall.x) + abs(sMoment.sBall.y - sBefore.sBall.y) + abs(sMoment.sBall.z - sBefore.sBall.z) > WALK_UNITS * 3) ? 1 : 0;
				iFar += (abs(sMoment.sFrom.x) + abs(sMoment.sFrom.y) > PATTERN_SIZE * 5 * WALK_UNITS / 2) ? 1 : 0;
				iHighest = Greater(iHighest, sMoment.sFrom.z);
				sBefore = sMoment;
			}
		}
		AssertInt(0, iJumps);
		AssertInt(0, iFar);
		AssertBool((auiProps[ui] == PR_Slide) || (auiProps[ui] == PR_ScrapClimber), iHighest > 5 * WALK_UNITS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A swing's seat is under whoever's on it all the way there and back, whichever way the swings are turned, and the others hang still.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwingSeats(void)
{
	const SPlaything*	psSwings;
	SPlayMoment			sMoment;
	SSwingSeat			sSeat;
	SInt32Vec3			sHome;
	SInt32Vec3			sBody;
	SInt32Vec3			sPlace;
	SInt32Vec2			sNext;
	uint32				uiTick;
	uint8				uiTurn;
	uint8				uiPlace;
	uint8				ui;
	uint8				uiFacing;
	int32				iOff;
	int32				iOver;
	int32				iMoving;
	int32				iFarthest;
	int32				iNearest;

	psSwings = FindPlaything(PR_Swings);
	iOff = 0;
	iOver = 0;
	iMoving = 0;
	iFarthest = 0;
	iNearest = 0;
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		sHome = GetSwingsHome(SInt32Vec2(5, 7), 3, PR_Swings, uiTurn);
		AssertInt(5 * PATTERN_SIZE, sHome.x);
		AssertInt(7 * PATTERN_SIZE, sHome.y);
		sNext = GetSideStep((ECitySide)((uiTurn + CS_East) & (CS_Max - 1)));
		sPlace = GetSwingsHome(SInt32Vec2(5 + sNext.x, 7 + sNext.y), 3, PR_Swings + 1, uiTurn);
		AssertTrue((sPlace.x == sHome.x) && (sPlace.y == sHome.y) && (sPlace.z == sHome.z));

		for (uiPlace = 0; uiPlace < PLAYTHING_PLACES; uiPlace++)
		{
			AssertInt(1, (IsSeatOnPart(uiPlace, PR_Swings) ? 1 : 0) + (IsSeatOnPart(uiPlace, PR_Swings + 1) ? 1 : 0));
			sBody = GetAtStall(sHome, uiTurn, psSwings->asPlaces[uiPlace].iAlong, psSwings->asPlaces[uiPlace].iOut, psSwings->asPlaces[uiPlace].iHigh);
			uiFacing = (uint8)((uiTurn + psSwings->asPlaces[uiPlace].uiFaces) & (CS_Max - 1));
			for (uiTick = 0; uiTick < GetPlayRound(PR_Swings); uiTick++)
			{
				sMoment = GetPlayMoment(PR_Swings, uiPlace, uiTick);
				sPlace = GetPlayPlace(sBody, uiFacing, sMoment.sFrom);
				sSeat = GetSwingSeat(sHome, uiTurn, uiPlace, &sPlace, 1);
				iOff += (abs(sSeat.sPlace.x - sPlace.x) + abs(sSeat.sPlace.y - sPlace.y) > WALK_UNITS / 8) ? 1 : 0;
				iOver += (sSeat.iDepth >= sPlace.x + sPlace.y) ? 1 : 0;
				iFarthest = Greater(iFarthest, sSeat.iOut);
				iNearest = Lesser(iNearest, sSeat.iOut);
				for (ui = 0; ui < PLAYTHING_PLACES; ui++)
				{
					iMoving += ((ui != uiPlace) && (GetSwingSeat(sHome, uiTurn, ui, &sPlace, 1).iOut != 0)) ? 1 : 0;
				}
			}
			AssertInt(0, GetSwingSeat(sHome, uiTurn, uiPlace, NULL, 0).iOut);
		}
	}
	AssertInt(0, iOff);
	AssertInt(0, iOver);
	AssertInt(0, iMoving);
	AssertInt(SWING_FAR, iFarthest);
	AssertInt(-SWING_FAR, iNearest);
}


//////////////////////////////////////////////////////////////////////////
//
// Each way that they're turned has a seat at each place, whose chains hang from where they always do.
//
//////////////////////////////////////////////////////////////////////////
static void TestSeatPictures(void)
{
	CSwingSeats		cSeats;
	CColourPicture*	pcSeat;
	uint8			uiTurn;
	int32			iOut;
	int32			iTop;
	int32			iStill;
	int32			x;
	int32			y;

	cSeats.Init(NULL);
	AssertTrue(cSeats.Get(0, 0) == NULL);
	cSeats.Kill();

	cSeats.Init(TEST_PICTURES);
	AssertTrue(cSeats.Get(0, 0) != NULL);
	for (uiTurn = 0; (uiTurn < PATTERN_TURNS) && (cSeats.Get(0, 0) != NULL); uiTurn++)
	{
		iStill = -1;
		for (iOut = -SWING_FAR; iOut <= SWING_FAR; iOut++)
		{
			pcSeat = cSeats.Get(uiTurn, iOut);
			iTop = -1;
			for (y = 0; (y < TURNING_BOX) && (iTop < 0); y++)
			{
				for (x = 0; x < TURNING_BOX; x++)
				{
					iTop = (pcSeat->Get(x, y) != COLOUR_CLEAR) ? y : iTop;
				}
			}
			AssertTrue(iTop > 0);
			iStill = (iStill < 0) ? iTop : iStill;
			AssertTrue(abs(iTop - iStill) <= 1);
		}
	}
	cSeats.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each place at something is over it, or before a hoop, and is got on to from somewhere to stand.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlaygrounds(CCityBehaviour* pcPeople)
{
	SRoomSpot*	psSpot;
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	uint32		uiSpot;
	size		uiProps;
	uint16		uiOutdoors;
	uint16		uiPlain;
	int32		iPlaces;
	int32		iOff;
	bool		bOn;

	uiOutdoors = pcPeople->GetParts()->pcHomes->GetOutdoors();
	iPlaces = 0;
	iOff = 0;
	for (uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayOn); uiSpot != HOME_SPOTS_NONE; uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayOn, uiSpot))
	{
		psSpot = pcPeople->GetSpot(uiSpot);
		iPlaces++;
		if (psSpot->uiUse == SU_Stand)
		{
			continue;
		}
		sCell.Init(psSpot->sBody.x / (PATTERN_SIZE * WALK_UNITS), psSpot->sBody.y / (PATTERN_SIZE * WALK_UNITS));
		bOn = false;
		for (uiProps = pcPeople->GetParts()->pcCity->GetGrid()->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
		{
			uiPlain = GetPlainProp(psProp->uiProp);
			bOn = bOn || ((uiPlain >= psSpot->uiProp) && (uiPlain < psSpot->uiProp + 4));
		}
		iOff += bOn ? 0 : 1;
	}
	gcLogger.Info2(IntToString(iPlaces), " places in playgrounds", NULL);
	AssertTrue(iPlaces > 10);
	AssertInt(0, iOff);
}


//////////////////////////////////////////////////////////////////////////
//
// Children go to playgrounds in the day, and teens only to a hoop.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlaying(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint32					uiSpot;
	uint16					uiWho;
	int32					iMinute;
	int32					iPlayed;
	int32					iTeens;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	TestPlaygrounds(pcPeople);
	iPlayed = 0;
	iTeens = 0;
	iWrong = 0;
	for (iMinute = 0; iMinute < PASTIMES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if ((pcPeople->GetTaskOf(uiWho) != PTA_PlayOn) || (pcPeople->GetSteps()->GetStep(uiWho) == NULL) || (pcPeople->GetSteps()->GetStep(uiWho)->uiAct != TA_Do))
			{
				continue;
			}
			uiSpot = pcPeople->GetSpots()->FindOf(uiWho);
			iPlayed++;
			iTeens += (pcPeople->GetCreature(uiWho)->uiAge == CAG_Teen) ? 1 : 0;
			iWrong += ((uiSpot == HOME_SPOTS_NONE) || (FindPlaything(pcPeople->GetSpot(uiSpot)->uiProp) == NULL) || (pcPeople->GetCreature(uiWho)->uiAge > CAG_Teen)) ? 1 : 0;
			iWrong += ((uiSpot != HOME_SPOTS_NONE) && (pcPeople->GetCreature(uiWho)->uiAge == CAG_Teen) && (pcPeople->GetSpot(uiSpot)->uiProp != PR_BasketballHoop)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iPlayed), " minutes played in playgrounds, ", IntToString(iTeens), " of them by teens", NULL);
	AssertTrue(iPlayed > 200);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's home is in the building that a place is in, or on.
//
//////////////////////////////////////////////////////////////////////////
static bool LivesUnder(CCityBehaviour* pcPeople, CCityRooms* pcRooms, uint16 uiWho, SPlace sPlace)
{
	if (pcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return false;
	}
	return pcRooms->GetRoom(pcRooms->GetHome(pcPeople->GetHomeArea(uiWho)->uiHome)->uiFirstRoom)->uiLot == pcRooms->GetLotAt(GetPlaceCell(sPlace).x, GetPlaceCell(sPlace).y);
}


//////////////////////////////////////////////////////////////////////////
//
// Every garden on a roof is on one that a door opens onto, and most can be walked to from the street by the building's own stairs.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoofGardens(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CArrayTemplate<SInt32Vec2>	asRoof;
	CCityGrid*					pcGrid;
	CCityRooms*					pcRooms;
	CCityHomes*					pcHomes;
	SCityProp*					psProp;
	SInt32Vec2					sCell;
	SInt32Vec2					sBeside;
	SRoomCell*					psCell;
	size						uiProps;
	size						ui;
	uint32						uiSpot;
	int32						iGardens;
	int32						iShut;
	int32						iSpots;
	int32						iStorey;
	int32						iSide;
	int32						x;
	int32						y;
	bool						bDoor;

	pcGrid = pcCity->GetGrid();
	pcRooms = pcCity->GetRooms();
	iGardens = 0;
	iShut = 0;
	asRoof.Init();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiProp != PR_RoofGarden)
				{
					continue;
				}
				for (iStorey = 0; pcGrid->GetStoreyLevel(x, y, iStorey + 1) <= psProp->uiLevel; iStorey++)
				{
				}
				asRoof.ReInit();
				sCell.Init(x, y);
				asRoof.Add(&sCell);
				bDoor = false;
				for (ui = 0; (ui < asRoof.NumElements()) && !bDoor; ui++)
				{
					sCell = *asRoof.Get(ui);
					for (iSide = 0; iSide < CS_Max; iSide++)
					{
						sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
						if (!pcGrid->IsInside(sBeside.x, sBeside.y) || (pcRooms->GetLotAt(sBeside.x, sBeside.y) != pcRooms->GetLotAt(x, y)))
						{
							continue;
						}
						psCell = pcRooms->GetCell(sBeside.x, sBeside.y, iStorey);
						bDoor = bDoor || ((psCell != NULL) && ((psCell->uiRoofDoors & (1 << GetOppositeSide((ECitySide)iSide))) != 0));
						if ((pcGrid->GetStoreyLevel(sBeside.x, sBeside.y, iStorey) < pcGrid->GetLevels(sBeside.x, sBeside.y)) && (pcGrid->GetStoreyLevel(sBeside.x, sBeside.y, iStorey + 1) >= pcGrid->GetLevels(sBeside.x, sBeside.y)) &&
							(asRoof.Find(&sBeside) == ARRAY_ELEMENT_NOT_FOUND))
						{
							asRoof.Add(&sBeside);
						}
					}
				}
				iGardens++;
				iShut += bDoor ? 0 : 1;
			}
		}
	}
	asRoof.Kill();

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcHomes = pSimulation->GetHomes();
	iSpots = 0;
	for (uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden, uiSpot))
	{
		iSpots += (GetPlaceStorey(pcHomes->GetSpot(uiSpot)->sPlace) > 0) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iGardens), " gardens on roofs, ", IntToString(iShut), " of them where no door opens; ", IntToString(iSpots), " can be walked to by the stairs", NULL);
	AssertTrue(iGardens > 5);
	AssertInt(0, iShut);
	AssertTrue(iSpots <= iGardens);
	AssertTrue(iSpots * 4 > iGardens * 3);
}


//////////////////////////////////////////////////////////////////////////
//
// People see to what grows near their homes by daylight, bent over it, and park keepers to what's round their posts.  A garden on a roof is seen to
// only by those who live in the building and have it as a hobby, and nobody else is up there.
//
//////////////////////////////////////////////////////////////////////////
static void TestGardening(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SPost*					psPost;
	uint32					uiSpot;
	uint16					uiWho;
	SStepAt					sAt;
	uint16					uiPost;
	uint16					uiTask;
	int32					iMinute;
	int32					iPlants;
	int32					iKeepers;
	int32					iGardened;
	int32					iKept;
	int32					iWrong;
	int32					iFar;
	int32					iUp;
	int32					iStrangers;
	bool					bUp;
	CArrayTemplate<bool>	abLived;	//Under where they were before they set out to garden: somebody can move home on the way up.
	bool					bLives;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	iPlants = 0;
	for (uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindTaskSpot(pcHomes->GetOutdoors(), PTA_Garden, uiSpot))
	{
		iPlants++;
	}
	iKeepers = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psPost = (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? pcPeople->GetWork()->GetOf(uiWho) : NULL;
		if ((psPost != NULL) && (psPost->uiTask == PTA_KeepPark))
		{
			iKeepers++;
			AssertString("a park keeper", pcPeople->GetWorkOf(pcPeople->GetPerson(uiWho)->uiPost)->szName);
		}
	}
	iGardened = 0;
	iKept = 0;
	iWrong = 0;
	iFar = 0;
	iUp = 0;
	iStrangers = 0;
	abLived.Init();
	for (iMinute = 0; iMinute < PASTIMES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiTask = pcPeople->GetTaskOf(uiWho);
			bUp = pcPeople->GetParts()->pcWays->GetDoors()->GetRoofCore(pcPeople->GetPlace(uiWho)) != CITY_NONE;
			bLives = LivesUnder(pcPeople, pcCity->GetRooms(), uiWho, pcPeople->GetPlace(uiWho));
			if (uiWho >= abLived.NumElements())
			{
				abLived.Add(&bLives);
			}
			else if (!bUp && (uiTask != PTA_Garden))
			{
				*abLived.Get(uiWho) = bLives;
			}
			iStrangers += (bUp && ((!bLives && !*abLived.Get(uiWho)) || ((uiTask == PTA_Garden) && !pcPeople->GetPastimes()->Gardens(uiWho)) || (uiTask == PTA_KeepPark))) ? 1 : 0;
			iUp += (bUp && (uiTask == PTA_Garden) && (pcPeople->GetMovementAtWork(uiWho) == WV_Tending)) ? 1 : 0;
			if (((uiTask != PTA_Garden) && (uiTask != PTA_KeepPark)) || (pcPeople->GetMovementAtWork(uiWho) != WV_Tending))
			{
				continue;
			}
			uiSpot = pcPeople->GetSpots()->FindOf(uiWho);
			iGardened += (uiTask == PTA_Garden) ? 1 : 0;
			iKept += (uiTask == PTA_KeepPark) ? 1 : 0;
			iWrong += ((uiSpot == HOME_SPOTS_NONE) || !IsTended(pcPeople->GetSpot(uiSpot)->uiProp)) ? 1 : 0;
			if ((uiTask == PTA_KeepPark) && (iKept == 1))
			{
				uiPost = pcPeople->GetPerson(uiWho)->uiPost;		//Whoever's lost the work in the middle of it goes on near where they are.
				pcPeople->GetPerson(uiWho)->uiPost = BEHAVIOUR_NONE;
				sAt.sPlace = pcPeople->GetPlace(uiWho);
				sAt.uiOffer = ITEM_NONE;
				pcPeople->GetOutdoors()->FindNextPlant(uiWho, &sAt);
				AssertTrue(GetCellsApart(GetPlaceCell(sAt.sPlace), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= KEEPER_ROUND);
				pcPeople->GetPerson(uiWho)->uiPost = uiPost;
			}
			iFar += ((uiTask == PTA_KeepPark) && (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiWho)), GetPlaceCell(pcPeople->GetWork()->GetOf(uiWho)->sPlace)) > KEEPER_ROUND + 1)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iPlants), " plants to see to, ", IntToString(iGardened), " minutes gardened, and ", IntToString(iKept), " by ", IntToString(iKeepers), " park keepers, ", IntToString(iWrong), " of them all with nothing to see to", NULL);
	gcLogger.Info2(IntToString(iUp), " of the minutes gardened were on roofs, and ", IntToString(iStrangers), " were spent up there by anybody who doesn't live there, or doesn't garden and did", NULL);
	AssertTrue(iUp > 100);
	AssertInt(0, iStrangers);
	abLived.Kill();
	AssertTrue(iPlants > 50);
	AssertTrue(iKeepers > 0);
	AssertTrue(iGardened > 100);
	AssertTrue(iKept > iKeepers * 60);
	AssertTrue(iWrong * 20 <= iGardened + iKept);
	AssertInt(0, iFar);
}


//////////////////////////////////////////////////////////////////////////
//
// A person's card says what their hobbies are.
//
//////////////////////////////////////////////////////////////////////////
static void CheckHobbiesOnCards(CCityBehaviour* pcPeople)
{
	CPersonCard	cCard;
	uint16		uiWho;
	int32		iShown;
	int32		i;
	int32		j;

	for (uiWho = 0; uiWho < 40; uiWho++)
	{
		cCard.Init();
		cCard.Make(pcPeople, uiWho);
		for (i = 0; i < PHB_Num; i++)
		{
			iShown = 0;
			for (j = 0; j < cCard.iTraits; j++)
			{
				iShown += (cCard.apszTraits[j] == GetHobbyName((EPersonHobby)i)) ? 1 : 0;
			}
			AssertInt(pcPeople->GetHobbies()->Has(uiWho, (EPersonHobby)i) ? 1 : 0, iShown);
		}
		cCard.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody but a baby has a hobby or two that suit their age, every hobby's somebody's, and whoever has one does more of it than the rest.
//
//////////////////////////////////////////////////////////////////////////
static void TestHobbies(CCity* pcCity)
{
	static const EPersonHobby	aeHobbies[] = {PHB_Reading, PHB_Music, PHB_Arcade};
	static const uint16			auiTasks[] = {PTA_Read, PTA_Music, PTA_PlayMachine};
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CPersonHobbies*				pcHobbies;
	int32						aiHave[PHB_Num];
	int32						aaiMinutes[3][2];		//By those who haven't it as a hobby, and who have.
	int32						iMinute;
	int32						iHas;
	int32						iWrong;
	int32						iTwo;
	uint16						uiWho;
	size						ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcHobbies = pcPeople->GetHobbies();
	memset(aiHave, 0, sizeof(aiHave));
	memset(aaiMinutes, 0, sizeof(aaiMinutes));
	iWrong = 0;
	iTwo = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iHas = 0;
		for (ui = 0; ui < PHB_Num; ui++)
		{
			iHas += pcHobbies->Has(uiWho, (EPersonHobby)ui) ? 1 : 0;
			aiHave[ui] += pcHobbies->Has(uiWho, (EPersonHobby)ui) ? 1 : 0;
		}
		iTwo += (iHas == 2) ? 1 : 0;
		iWrong += (pcPeople->GetCreature(uiWho)->uiAge == CAG_Baby) ? ((iHas == 0) ? 0 : 1) : (((iHas == 1) || (iHas == 2)) ? 0 : 1);
		iWrong += (pcHobbies->Has(uiWho, PHB_Cards) == ((pcPeople->GetPerson(uiWho)->uiHabits & HABIT_GAMBLES) != 0)) ? 0 : 1;
		iWrong += ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Child) && (pcHobbies->Has(uiWho, PHB_Chess) || pcHobbies->Has(uiWho, PHB_Gardening) || pcHobbies->Has(uiWho, PHB_Jogging))) ? 1 : 0;
	}
	CheckHobbiesOnCards(pcPeople);
	AssertInt(0, iWrong);
	AssertTrue((iTwo > pcPeople->NumWhos() / 4) && (iTwo < pcPeople->NumWhos() * 3 / 4));
	for (ui = 0; ui < PHB_Num; ui++)
	{
		gcLogger.Info2(GetHobbyName((EPersonHobby)ui), ": ", IntToString(aiHave[ui]), " of ", IntToString(pcPeople->NumWhos()), NULL);
		AssertTrue(aiHave[ui] > pcPeople->NumWhos() / 40);
	}
	for (iMinute = 0; iMinute < PASTIMES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			for (ui = 0; ui < 3; ui++)
			{
				aaiMinutes[ui][pcHobbies->Has(uiWho, aeHobbies[ui]) ? 1 : 0] += (pcPeople->GetTaskOf(uiWho) == auiTasks[ui]) ? 1 : 0;
			}
		}
	}
	for (ui = 0; ui < 3; ui++)
	{
		gcLogger.Info2(GetHobbyName(aeHobbies[ui]), ": ", IntToString(aaiMinutes[ui][1]), " minutes by those whose hobby it is, and ", IntToString(aaiMinutes[ui][0]), " by the rest", NULL);
		AssertTrue((int64)aaiMinutes[ui][1] * (pcPeople->NumWhos() - aiHave[aeHobbies[ui]]) > (int64)aaiMinutes[ui][0] * aiHave[aeHobbies[ui]] * 3 / 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPastimes(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 15, 160);
	TestChess(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 9, 160);
	TestPlayMoments();
	TestSwingSeats();
	TestSeatPictures();
	TestPlaying(&cCity);
	TestRoofGardens(&cCity);
	TestGardening(&cCity);
	TestHobbies(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

