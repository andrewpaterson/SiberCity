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
#include "CityChance.h"
#include "CityTraffic.h"
#include "FineKind.h"
#include "PropBoxes.h"
#include "TableRows.h"
#include "RoomFurnisher.h"
#include "RoomSpots.h"
#include "VehicleColours.h"


#define LOBBY_LARGE		30		//Game cells of one that has passages off it.
#define OPEN_ROUND		5		//Game cells each way that are looked at round a place in one,
#define WORTH_OF_OPEN	12		//and how much better each that's in it makes the place.
#define FURNISH_TRIES		40		//Of the best places for a thing.
#define FURNISH_EACH		16		//Homes or rooms that one thread furnishes at a time.
#define TALL_THING			6		//Fine cells: as high as hides what's behind it.
#define BEHIND_COUNTER		3		//Fine cells between one and the wall, for whoever's at it.
#define SEAT_DRAWN_BACK		2		//The same, from a big table.
#define ROW_AISLE			5		//Every one of so many game cells of a row is left to walk through.
#define KNEE_ROOM			1		//The same, between a booth's bench and its table.
#define UNDER_STAIR_CHANCE	65		//In a hundred.
#define WORTH_OF_LINE		300		//Going on with a line, before how far along it is: more than any other wall can be.
#define LINE_GAP_CHANCE		10		//Of 100, that one's left out of a line.
#define ROW_GAP_CHANCE		6		//The same, of a row.
#define PODS_AISLE			2		//Game cells between two rows of pods that face each other.
#define PODS_LOCKERS		16		//Lockers have a place in a room of this many game cells or more, and where a pod won't go in a smaller one.
#define ROW_STRETCH			(ROW_AISLE - 1)	//Game cells of a row between one way through it and the next.
#define PLINTH_CELLS		34		//A showroom has a car on a plinth for every so many game cells,
#define PLINTHS_MOST		2
#define PLINTH_TRIES		60		//Of the places nearest the middle of it.
#define PLINTH_LONG			4		//Game cells, along the car that's on it,
#define PLINTH_WIDE			3		//and across.
#define SHOWN_COLOURS		72		//Of 100: those of PickVehicleColour that aren't a taxi's.
#define SLUM_WATER			45		//Of 100 homes there.


//The beds there are and how many each is for.
struct SBedKind
{
	uint16	uiProp;
	int32	iPlaces;
};


static const SBedKind		gasBeds[] =
{
	{PR_Mattress,		1},
	{PR_SingleBed,		1},
	{PR_DoubleBed,		2},
	{PR_BigBed,			2},
	{PR_BunkBed,		2},
	{PR_SleepingPods,	2},
};


//////////////////////////////////////////////////////////////////////////
//
// How many can sleep in it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetBedPlaces(uint16 uiProp)
{
	size	ui;

	uiProp = GetPlainProp(uiProp);
	for (ui = 0; ui < NUM_ROWS(gasBeds); ui++)
	{
		if (gasBeds[ui].uiProp == uiProp)
		{
			return gasBeds[ui].iPlaces;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nobody goes up to.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGoneUpTo(uint16 uiProp)
{
	if (IsWorkedAt(uiProp))
	{
		return true;
	}
	if ((uiProp >= PR_RugStripes) && (uiProp <= PR_CellLampGreen))
	{
		return false;	//What fills rooms out.  Nothing's done with any of it.
	}
	switch (uiProp)
	{
	case PR_FloorLamp:
	case PR_BareBulb:
	case PR_StandingFan:
	case PR_PotPlant:
	case PR_BigPlant:
	case PR_MovingBoxes:
	case PR_Bottles:
	case PR_GasBottle:
	case PR_LowTable:
	case PR_KitchenTable:
	case PR_DiningTable:
	case PR_LongTable:
	case PR_LongTable + 1:
	case PR_CanteenTable:
	case PR_CanteenTable + 1:
	case PR_CrateTable:
	case PR_StudyDesk:			//Its chair is.
	case PR_HomeTerminal:
	case PR_CaretakerMonitors:
	case PR_WaterHeater:
	case PR_BagPile:
	case PR_OfficeDesk:
	case PR_TypingDesk:
	case PR_ScreenedDesk:
	case PR_PoolTerminal:
	case PR_SupervisorConsole:
	case PR_ManagerDesk:
	case PR_SecretaryDesk:
	case PR_LeftDesk:
	case PR_BoardTable:
	case PR_BoardTable + 1:
	case PR_MeetingTable:
	case PR_OperatorsConsole:
	case PR_Switchboard:
	case PR_CoatStand:
	case PR_WallClock:
	case PR_OverheadProjector:
	case PR_BoothTable:
	case PR_SongTable:
	case PR_CardTable:
	case PR_NeonSuits:
	case PR_DartBoard:
	case PR_RacePicture:
	case PR_RateBoard:
	case PR_LoanDesk:		//Its chairs are.
	case PR_RepairBench:
	case PR_BarberMirror:
	case PR_StackedSets:
	case PR_StockCrates:
	case PR_SpeakerStack:
	case PR_LightTower:
	case PR_ArmLamp:
	case PR_ProjectionScreen:
	case PR_PaperBoxes:
	case PR_FireGas:
	case PR_LiftedFloor:
	case PR_QueueRail:
	case PR_TappedCables:
	case PR_SteelDrums:
	case PR_WardScreen:
	case PR_InterviewTable:
	case PR_SchoolDesk:
	case PR_TyreStack:
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Used from its front only.  Anything else can be got to from its sides as
// well.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUsedInFront(uint16 uiProp)
{
	if (GetBedPlaces(uiProp) > 0)
	{
		return uiProp == PR_SleepingPods;
	}
	return IsBoxed(uiProp) && (uiProp != PR_KitchenStool) && (uiProp != PR_KitchenChair) && (uiProp != PR_SteelChair) && (uiProp != PR_HighBackedChair) && (uiProp != PR_BarStool) && (uiProp != PR_BarberChair) &&
		(uiProp != PR_BoothBench);
}


//////////////////////////////////////////////////////////////////////////
//
// What there may be several of along the walls of a room but not side by side.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSpreadOut(uint16 uiProp)
{
	return (uiProp == PR_FireHose) || (uiProp == PR_WallClock) || (uiProp == PR_WallTelephone) || (uiProp == PR_WaterCooler) || (uiProp == PR_MovingBoxes) || (uiProp == PR_StackedSets) ||
		(uiProp == PR_WeldingScreen) || (uiProp == PR_HotPlate) || (uiProp == PR_AirCompressor);
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart things are in a line of them.  A place is in one game cell, so there are two in each if they're narrow.
// A bed has room beside it, and what's in more game cells than one goes on from the end of the last.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLineStep(uint16 uiProp, int32 iWidth)
{
	int32	iCells;

	iCells = GetThingSize(uiProp, CS_North).x;
	if (iCells > 1)
	{
		return iCells * PATTERN_SIZE;
	}
	return ((iWidth > PATTERN_SIZE / 2) || (GetBedPlaces(uiProp) > 0) || (uiProp == PR_HospitalBed) || (uiProp == PR_TreatmentCouch)) ? PATTERN_SIZE : PATTERN_SIZE / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// What stands out in a room and has a chair to its front.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDesk(uint16 uiProp)
{
	return (uiProp == PR_OfficeDesk) || (uiProp == PR_TypingDesk) || (uiProp == PR_ManagerDesk) || (uiProp == PR_SecretaryDesk);
}


//////////////////////////////////////////////////////////////////////////
//
// What there's a chair behind, for whoever's at it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSatBehind(uint16 uiProp) { return (uiProp == PR_GuardDesk) || (uiProp == PR_EmploymentCounter) || (uiProp == PR_SalesDesk); }


//////////////////////////////////////////////////////////////////////////
//
// Sat at from every side, where a desk is only from its front.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTable(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_KitchenTable:
	case PR_DiningTable:
	case PR_LongTable:
	case PR_LongTable + 1:
	case PR_CrateTable:
	case PR_BoardTable:
	case PR_BoardTable + 1:
	case PR_MeetingTable:
	case PR_CardTable:
	case PR_RouletteTable:
	case PR_TableGame:
	case PR_InterviewTable:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Init(CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mcFloor.Init(pcGrid, pcRooms);
	mcRandom.Init(1);
	masThings.Init();
	masPlaces.Init();
	masProps.Init();
	macClear.Init();
	muiCounter = PR_Max;
	muiRoomProp = 0;
	miAt = 0;
	miLine = -1;
	miLast = -1;
	miLineStep = PATTERN_SIZE;
	muiThings = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Kill(void)
{
	macClear.Kill();
	masProps.Kill();
	masPlaces.Kill();
	masThings.Kill();
	mcRandom.Kill();
	mcFloor.Kill();
	mpcRooms = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRoomFurnisher::NumThings(void) const { return muiThings; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSleptIn(uint8 uiKind, uint8 uiHomeKind)
{
	if ((uiKind == RK_OpenPlan) && (uiHomeKind == HK_Studio))
	{
		return false;	//It has a bedroom.
	}
	return (uiKind == RK_Bedroom) || (uiKind == RK_Studio) || (uiKind == RK_OpenPlan) || (uiKind == RK_Shack) || (uiKind == RK_Pods) || (uiKind == RK_Bunks) || (uiKind == RK_Squat);
}


//Where what's to be put in the city for a part of the work is.
struct SFurnishedPart
{
	int32	iThread;	//Whose furnisher has it,
	size	uiFrom;		//and which of its masProps it is.
	size	uiEnd;
};


struct SFurnishShare
{
	CRoomFurnisher					acFurnishers[CITY_THREADS_MOST];	//By GetCityThread.
	CArrayTemplate<SFurnishedPart>	asParts;
};


//////////////////////////////////////////////////////////////////////////
//
// The homes are the first of the parts, and the rooms are the rest.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FurnishAll(CCityThreads* pcThreads)
{
	SFurnishShare	sShare;
	SFurnishedPart*	psPart;
	size			ui;
	int32			i;

	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acFurnishers[i].Init(mpcGrid, mpcRooms);
	}
	sShare.asParts.Init();
	sShare.asParts.AddNum(mpcRooms->NumHomes() + mpcRooms->NumRooms());
	ShareAmong(pcThreads, ShareRooms, &sShare, sShare.asParts.NumElements(), FURNISH_EACH);
	for (ui = 0; ui < sShare.asParts.NumElements(); ui++)
	{
		psPart = sShare.asParts.Get(ui);
		sShare.acFurnishers[psPart->iThread].PutInCity(psPart->uiFrom, psPart->uiEnd);
		muiThings += psPart->uiEnd - psPart->uiFrom;
	}
	sShare.asParts.Kill();
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acFurnishers[i].Kill();
	}
	PutUnderStairs();
}


//////////////////////////////////////////////////////////////////////////
//
// What's kept under the upper half of a flight on the ground, where there's
// room for it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutUnderStairs(void)
{
	static const uint16	auiThings[] = {PR_MovingBoxes, PR_PaperBoxes, PR_BagPile, PR_Bin2, PR_MovingBoxes, PR_Pram, PR_RubbishBin};
	SRoomCore*			psCore;
	SInt32Vec2			sHead;
	ECitySide			eUp;
	size				ui;
	int32				iThing;
	int32				i;

	for (ui = 0; ui < mpcRooms->NumCores(); ui++)
	{
		psCore = mpcRooms->GetCore(ui);
		eUp = GetOppositeSide(psCore->eStairSide);
		sHead.Init(psCore->sStair.x + GetSideStep(eUp).x, psCore->sStair.y + GetSideStep(eUp).y);
		if (psCore->bShared || (psCore->iStoreys < 2) || (GetChance(sHead.x, sHead.y, CH_UnderStair) % 100 >= UNDER_STAIR_CHANCE))
		{
			continue;
		}
		iThing = GetChance(sHead.x, sHead.y, CH_UnderStairThing);
		for (i = 0; i < (int32)(sizeof(auiThings) / sizeof(uint16)); i++)
		{
			if (PutUnderStair(sHead, eUp, auiThings[(iThing + i) % (sizeof(auiThings) / sizeof(uint16))]))
			{
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A fine cell in from the end that's highest, where there may be a wall.
// False if it would be in one, or in the flight.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutUnderStair(SInt32Vec2 sCell, ECitySide eBack, uint16 uiProp)
{
	const SPropShape*	psShape;
	SInt32Vec3			sFine;
	int32				iLevel;
	int32				x;
	int32				y;
	int32				z;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	iLevel = mpcGrid->GetStoreyLevel(sCell.x, sCell.y, 0);
	sFine.Init(psShape->asHomes[eBack].x - GetSideStep(eBack).x, psShape->asHomes[eBack].y - GetSideStep(eBack).y, psShape->iHomeHeight);
	for (z = 0; z < psShape->iHeight; z++)
	{
		for (y = 0; y < psShape->asSizes[eBack].y; y++)
		{
			for (x = 0; x < psShape->asSizes[eBack].x; x++)
			{
				if ((mpcGrid->GetPropTable()->GetKind(uiProp, eBack, x, y, z) != FK_Air) &&
					((sFine.x + x < 0) || (sFine.y + y < 0) || (sFine.x + x >= PATTERN_SIZE) || (sFine.y + y >= PATTERN_SIZE) ||
					(mpcGrid->GetPatternKind(sCell.x * PATTERN_SIZE + sFine.x + x, sCell.y * PATTERN_SIZE + sFine.y + y, mpcGrid->GetStoreyHeight(sCell.x, sCell.y, 0) + sFine.z + z) != FK_Air)))
				{
					return false;
				}
			}
		}
	}
	mpcGrid->AddProp(sCell.x, sCell.y, iLevel, sFine, uiProp, (uint8)eBack);
	muiThings++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::ShareRooms(void* pvShare, size uiFrom, size uiEnd)
{
	SFurnishShare*	psShare;
	SFurnishedPart*	psPart;
	CRoomFurnisher*	pcFurnisher;
	size			ui;

	psShare = (SFurnishShare*)pvShare;
	pcFurnisher = &psShare->acFurnishers[GetCityThread()];
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psPart = psShare->asParts.Get(ui);
		psPart->iThread = GetCityThread();
		psPart->uiFrom = pcFurnisher->masProps.NumElements();
		pcFurnisher->FurnishPart(ui);
		psPart->uiEnd = pcFurnisher->masProps.NumElements();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A home, or a room that's in none.  The rooms that are in one are done with it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FurnishPart(size uiPart)
{
	size	uiRoom;
	int32	iPut;

	if (uiPart < mpcRooms->NumHomes())
	{
		FurnishHome(uiPart);
		return;
	}
	uiRoom = uiPart - mpcRooms->NumHomes();
	if (mpcRooms->GetRoom(uiRoom)->uiHome == CITY_NONE)
	{
		Furnish(uiRoom, 0, &iPut);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutInCity(size uiFrom, size uiEnd)
{
	SRoomProp*	psProp;
	size		ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psProp = masProps.Get(ui);
		mpcGrid->AddProp(psProp->sCell.x, psProp->sCell.y, psProp->sCell.z, psProp->sFine, psProp->uiProp, psProp->uiTurn);
		if (IsVehicle(psProp->uiProp))
		{
			mpcGrid->LinkProp(psProp->sCell.x, psProp->sCell.y, GetOppositeSide((ECitySide)psProp->uiTurn));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A home's beds are shared out among the rooms of it that are slept in.
//
// Among its rooms there may be some that are everybody's, or another's.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FurnishHome(size uiHome)
{
	SCityHome*	psHome;
	size		uiRoom;
	size		uiEnd;
	int32		iRooms;		//That are slept in and still have no beds.
	int32		iBeds;
	int32		iPut;
	int32		iAll;

	psHome = mpcRooms->GetHome(uiHome);
	uiEnd = (size)psHome->uiFirstRoom + psHome->uiRooms;
	iRooms = 0;
	for (uiRoom = psHome->uiFirstRoom; uiRoom < uiEnd; uiRoom++)
	{
		iRooms += ((mpcRooms->GetRoom(uiRoom)->uiHome == uiHome) && IsSleptIn(mpcRooms->GetRoom(uiRoom)->uiKind, psHome->uiKind)) ? 1 : 0;
	}
	iAll = 0;
	for (uiRoom = psHome->uiFirstRoom; uiRoom < uiEnd; uiRoom++)
	{
		if (mpcRooms->GetRoom(uiRoom)->uiHome != uiHome)
		{
			continue;
		}
		iBeds = 0;
		if (IsSleptIn(mpcRooms->GetRoom(uiRoom)->uiKind, psHome->uiKind))
		{
			iBeds = Greater((psHome->uiBeds - iAll + iRooms - 1) / iRooms, 1);
			iRooms--;
		}
		Furnish(uiRoom, iBeds, &iPut);
		iAll += iPut;
	}
	psHome->uiBeds = (uint8)iAll;
}


//////////////////////////////////////////////////////////////////////////
//
// iBeds is how many are to sleep there, and piPut how many can.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Furnish(size uiRoom, int32 iBeds, int32* piPut)
{
	const SFurnishing*	psKind;
	SCityRoom*			psRoom;
	SInt32Vec2			sFrom;
	uint8				uiHome;
	bool				bLast;		//What the next goes with was put.
	size				ui;
	size				uiBefore;

	psRoom = mpcRooms->GetRoom(uiRoom);
	*piPut = 0;
	if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
	{
		return;
	}
	mcRandom.Kill();
	mcRandom.Init(psRoom->uiX * 7919 + psRoom->uiY * 104729 + psRoom->uiStorey * 31 + 5);
	mcFloor.Load(uiRoom);
	if (mcFloor.FindStart(&sFrom, false))
	{
		mcFloor.Reach(sFrom);
	}
	masThings.ReInit();
	macClear.ReInit();
	muiCounter = PR_Max;
	muiRoomProp = masProps.NumElements();
	miAt = 0;

	if (iBeds > 0)
	{
		*piPut = (psRoom->uiKind == RK_Pods) ? PutPods() : PutBeds(iBeds);
	}
	if (psRoom->uiKind == RK_Showroom)
	{
		PutPlinths();
	}
	if (psRoom->uiKind == RK_Bank)
	{
		KeepVaultClear();
	}
	uiHome = GetHomeKind(psRoom);
	bLast = !masThings.IsEmpty();
	for (ui = 0; ui < NumFurnishings(); ui++)
	{
		psKind = GetFurnishing(ui);
		if (!IsFurnishingOf(psKind, psRoom->uiKind, uiHome) || (((psKind->eHow == FU_Seat) || (psKind->eHow == FU_Across) || (psKind->eHow == FU_Before)) && !bLast))
		{
			continue;
		}
		uiBefore = masThings.NumElements();
		PutKind(psKind);
		bLast = masThings.NumElements() > uiBefore;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose it is.  Everybody's is as the homes beside it on its storey are.
//
//////////////////////////////////////////////////////////////////////////
uint8 CRoomFurnisher::GetHomeKind(SCityRoom* psRoom)
{
	SLotRooms*	psLot;
	SCityHome*	psHome;
	size		ui;

	if (psRoom->uiHome != CITY_NONE)
	{
		return mpcRooms->GetHome(psRoom->uiHome)->uiKind;
	}
	psLot = mpcRooms->GetLot(psRoom->uiLot);
	for (ui = 0; ui < psLot->uiHomes; ui++)
	{
		psHome = mpcRooms->GetHome((size)psLot->uiFirstHome + ui);
		if (psHome->uiStorey == psRoom->uiStorey)
		{
			return psHome->uiKind;
		}
	}
	return HK_None;
}


//////////////////////////////////////////////////////////////////////////
//
// As many of it as the room is to have and has room for.  Fewer have water of their own in the slum: the rest wash at its taps.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutKind(const SFurnishing* psKind)
{
	EFurnishing		eHow;
	int32			iCells;
	int32			iChance;
	int32			iMost;
	int32			i;

	iCells = mcFloor.GetRoom()->uiCells;
	iChance = ((psKind->uiProp == PR_WaterDrum) && (mpcRooms->GetUse(mcFloor.GetRoom()) == LU_Stack)) ? SLUM_WATER : psKind->uiChance;
	if ((iCells < psKind->uiLeast) || (mcRandom.Next(0, 99) >= iChance))
	{
		return;
	}
	iMost = (psKind->uiEach != 0) ? Lesser(Greater(iCells / psKind->uiEach, 1), psKind->uiMost) : psKind->uiMost;
	if ((psKind->eHow == FU_Seat) || (psKind->eHow == FU_Across))
	{
		PutSeats(psKind->uiProp, iMost, psKind->eHow == FU_Across);
		return;
	}
	if ((psKind->eHow == FU_Rows) || (psKind->eHow == FU_DeskRows))
	{
		PutRows(psKind->uiProp, psKind->uiMost, psKind->eHow == FU_DeskRows);
		return;
	}
	if (psKind->eHow == FU_Bays)
	{
		PutBays(psKind->uiProp, iMost);
		return;
	}
	if (psKind->uiProp == PR_LoanDesk)
	{
		PutLoanDesk();
		return;
	}
	muiCounter = (psKind->eHow == FU_Manned) ? psKind->uiProp : muiCounter;
	eHow = ((iMost > 1) && (((psKind->eHow == FU_Wall) && !IsSpreadOut(psKind->uiProp)) || (psKind->uiProp == PR_Shower))) ? FU_Line : psKind->eHow;
	miLine = -1;
	for (i = 0; (i < iMost) && PutOne(psKind->uiProp, eHow, IsGoneUpTo(psKind->uiProp) && (eHow != FU_AtConveyor)); i++)
	{
		miLine = miLast;
		if (IsSatBehind(psKind->uiProp))
		{
			PutSeats(PR_SwivelChair, 1, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Returns how many can sleep in them.  Where one won't go a smaller one is
// tried, and there's a mattress on the floor if nothing else.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutBeds(int32 iBeds)
{
	SCityRoom*	psRoom;
	uint16		uiProp;
	uint8		uiHome;
	int32		iPut;
	bool		bMore;

	psRoom = mcFloor.GetRoom();
	uiHome = mpcRooms->GetHome(psRoom->uiHome)->uiKind;
	iPut = 0;
	miLine = -1;
	bMore = true;
	while (bMore && (iPut < iBeds))
	{
		uiProp = PR_SingleBed;
		if (psRoom->uiKind == RK_Bunks)
		{
			uiProp = PR_BunkBed;
		}
		else if ((psRoom->uiKind == RK_Shack) || (psRoom->uiKind == RK_Squat))
		{
			uiProp = PR_Mattress;
		}
		else if (uiHome == HK_Penthouse)
		{
			uiProp = PR_BigBed;
		}
		else if (iBeds - iPut >= 2)
		{
			uiProp = (iPut == 0) ? PR_DoubleBed : PR_BunkBed;
		}
		else if ((uiHome == HK_HotelRoom) || ((uiHome == HK_Studio) && IsLikely(&mcRandom, 25)))
		{
			uiProp = PR_DoubleBed;
		}
		bMore = PutBed(uiProp) || ((iBeds - iPut >= 2) && PutBed(PR_BunkBed)) || PutBed(PR_SingleBed) || PutBed(PR_Mattress);
		if (bMore)
		{
			miLine = miLast;

			//A bed that one has to themselves is only for one.
			iPut += Lesser(GetBedPlaces(masThings.Get(miLast)->uiProp), iBeds - iPut);
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of pods that face each other, or stand back to back, whichever way across the room there are the most of them.
// Nobody sleeps there on anything else.  Returns how many can sleep in them.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutPods(void)
{
	static const SInt32Vec2	asAcross[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	int32					iMost;
	int32					iBest;
	int32					iPods;
	int32					i;
	bool					bLockers;

	bLockers = (mcFloor.GetRoom()->uiCells >= PODS_LOCKERS) && PutOne(PR_Lockers, FU_ByDoor, true);
	iMost = 0;
	iBest = 0;
	for (i = 0; i < CS_Max; i++)
	{
		iPods = PutPodRows(asAcross[i], false);
		if (iPods > iMost)
		{
			iMost = iPods;
			iBest = i;
		}
	}
	iPods = (iMost == 0) ? 0 : PutPodRows(asAcross[iBest], true);
	if (!bLockers)
	{
		PutOne(PR_Lockers, FU_ByDoor, true);
	}
	return iPods * GetBedPlaces(PR_SleepingPods);
}


//////////////////////////////////////////////////////////////////////////
//
// From one side of the room to the other: a row, an aisle, and a row that faces the first.  Where there's more room there's
// one behind that with its own aisle, and so on.  Returns how many there are, or how many there might be if they aren't put.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutPodRows(SInt32Vec2 sAcross, bool bPut)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sFirst;
	SInt32Vec2	sCell;
	uint8		uiAhead;	//The side that a pod's back is to if it faces across, and
	uint8		uiBack;		//if it faces back.
	int32		iAcross;
	int32		iAlong;
	int32		iAisle;
	int32		iRow;
	int32		iPods;
	int32		i;
	bool		bBack;

	psRoom = mcFloor.GetRoom();
	iAcross = (sAcross.x != 0) ? psRoom->uiWidth : psRoom->uiDepth;
	iAlong = (sAcross.x != 0) ? psRoom->uiDepth : psRoom->uiWidth;
	sFirst.Init(psRoom->uiX + ((sAcross.x < 0) ? iAcross - 1 : 0), psRoom->uiY + ((sAcross.y < 0) ? iAcross - 1 : 0));
	uiAhead = (uint8)((sAcross.x != 0) ? ((sAcross.x > 0) ? CS_West : CS_East) : ((sAcross.y > 0) ? CS_North : CS_South));
	uiBack = (uint8)((uiAhead + 2) & 3);
	iAisle = Lesser(PODS_AISLE, iAcross - 2);
	iPods = 0;
	bBack = false;
	for (iRow = 0; (iRow < iAcross) && (iAisle > 0); )
	{
		for (i = 0; i < iAlong; i++)
		{
			sCell.Init(sFirst.x + sAcross.x * iRow + abs(sAcross.y) * i, sFirst.y + sAcross.y * iRow + abs(sAcross.x) * i);
			if (IsPodPlace(sCell.x, sCell.y, bBack ? uiBack : uiAhead, iAisle))
			{
				iPods += PutPod(sCell.x, sCell.y, bBack ? uiBack : uiAhead, bPut) ? 1 : 0;
			}
		}
		if (bBack)
		{
			iRow++;		//The next is back to back with it.
		}
		else if (iAcross - iRow >= 2 * (iAisle + 1) + 1)
		{
			iRow += iAisle + 1;
		}
		else
		{
			//The last that faces back is by the other wall, however wide that leaves the aisle.
			iRow = (iRow + iAisle < iAcross - 1) ? iAcross - 1 : iAcross;
		}
		bBack = !bBack;
	}
	return iPods;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pod might be in a game cell: it's in the room with an aisle before it, and there's room for one beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsPodPlace(int32 x, int32 y, uint8 uiTurn, int32 iAisle)
{
	SInt32Vec2	sBack;
	SInt32Vec2	sBeside;
	int32		iSide;
	int32		i;
	bool		bBeside;

	sBack = GetSideStep((ECitySide)uiTurn);
	sBeside = GetSideStep((ECitySide)((uiTurn + 1) & 3));
	bBeside = false;
	for (iSide = -1; iSide <= 1; iSide++)
	{
		for (i = -iAisle; (i <= 0) && mcFloor.IsInRoom(x + sBeside.x * iSide + sBack.x * i, y + sBeside.y * iSide + sBack.y * i); i++)
		{
		}
		if ((iSide == 0) && (i <= 0))
		{
			return false;
		}
		bBeside = bBeside || ((iSide != 0) && (i > 0));
	}
	return bBeside;
}


//////////////////////////////////////////////////////////////////////////
//
// Its back is as near the wall as it goes.  If it isn't put, this is whether there's room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutPod(int32 x, int32 y, uint8 uiTurn, bool bPut)
{
	SFurnishPlace	sPlace;
	SInt32Vec2		sSize;
	int32			iX;
	int32			iY;

	sSize = mpcGrid->GetPropTable()->Get(PR_SleepingPods)->asSizes[uiTurn];
	iX = IsStripFilled(x, y, CS_West) ? 1 : 0;
	iY = IsStripFilled(x, y, CS_North) ? 1 : 0;
	if (uiTurn == CS_East)
	{
		iX = PATTERN_SIZE - sSize.x - (IsStripFilled(x, y, CS_East) ? 1 : 0);
	}
	else if (uiTurn == CS_South)
	{
		iY = PATTERN_SIZE - sSize.y - (IsStripFilled(x, y, CS_South) ? 1 : 0);
	}
	sPlace.sCorner.Init(x * PATTERN_SIZE + iX, y * PATTERN_SIZE + iY);
	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = 0;
	sPlace.sShift.Init(0, 0);
	return bPut ? TryPlace(PR_SleepingPods, true, &sPlace) : CanPut(PR_SleepingPods, uiTurn, sPlace.sCorner);
}



//////////////////////////////////////////////////////////////////////////
//
// One for every so many game cells of a showroom, as near its middle as there's room, and each with a car on it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutPlinths(void)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sBest;
	bool		bAlongX;
	int32		iPlinths;
	int32		iTried;
	int32		iWorth;
	int32		iBest;
	int32		iLast;
	int32		x;
	int32		y;

	psRoom = mcFloor.GetRoom();
	bAlongX = psRoom->uiWidth >= psRoom->uiDepth;
	iPlinths = Lesser(psRoom->uiCells / PLINTH_CELLS, PLINTHS_MOST);
	iLast = INT32_MAX;
	for (iTried = 0; (iTried < PLINTH_TRIES) && (iPlinths > 0); iTried++)
	{
		//The best place that hasn't been tried.
		iBest = INT32_MIN;
		sBest.Init(0, 0);
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				iWorth = GetPlinthWorth(x, y, bAlongX);
				if ((iWorth > iBest) && (iWorth < iLast))
				{
					iBest = iWorth;
					sBest.Init(x, y);
				}
			}
		}
		if (iBest == INT32_MIN)
		{
			return;
		}
		iLast = iBest;
		iPlinths -= PutPlinth(sBest.x, sBest.y, bAlongX) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How near the middle of the room one would be, from its north west game cell.  No two are the same.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetPlinthWorth(int32 x, int32 y, bool bAlongX)
{
	SCityRoom*	psRoom;
	int32		iFar;

	psRoom = mcFloor.GetRoom();
	iFar = abs(x * 2 + (bAlongX ? PLINTH_LONG : PLINTH_WIDE) - psRoom->uiX * 2 - psRoom->uiWidth) + abs(y * 2 + (bAlongX ? PLINTH_WIDE : PLINTH_LONG) - psRoom->uiY * 2 - psRoom->uiDepth);
	return -(iFar * psRoom->uiWidth * psRoom->uiDepth + (y - psRoom->uiY) * psRoom->uiWidth + x - psRoom->uiX);
}


//////////////////////////////////////////////////////////////////////////
//
// Both its halves, the second turned round, from its north west game cell.  False if there isn't room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutPlinth(int32 x, int32 y, bool bAlongX)
{
	SFurnished			asParts[PLINTH_LONG * PLINTH_WIDE];
	const SPropShape*	psShape;
	SFurnished*			psPart;
	SInt32Vec2			sSize;
	SInt32Vec2			sFrom;
	uint8				uiTurn;
	int32				iHalf;
	int32				iParts;
	int32				i;

	iParts = 0;
	for (iHalf = 0; iHalf < 2; iHalf++)
	{
		uiTurn = (uint8)((bAlongX ? CS_North : CS_East) + iHalf * 2);
		sSize = GetThingSize(PR_CarPlinth, uiTurn);
		sFrom.Init(x + (bAlongX ? iHalf * sSize.x : 0), y + (bAlongX ? 0 : iHalf * sSize.y));
		for (i = 0; i < sSize.x * sSize.y; i++)
		{
			psPart = &asParts[iParts];
			psPart->uiProp = GetThingPart(PR_CarPlinth, uiTurn, i % sSize.x, i / sSize.x);
			psPart->uiThing = PR_CarPlinth;
			psShape = mpcGrid->GetPropTable()->Get(psPart->uiProp);
			psPart->uiTurn = uiTurn;
			psPart->bUsed = false;
			psPart->sSize = psShape->asSizes[uiTurn];
			psPart->sCorner.Init((sFrom.x + i % sSize.x) * PATTERN_SIZE + psShape->asHomes[uiTurn].x, (sFrom.y + i / sSize.x) * PATTERN_SIZE + psShape->asHomes[uiTurn].y);
			if (!CanFit(psPart))
			{
				return false;
			}
			iParts++;
		}
	}
	if (!PutParts(asParts, iParts))
	{
		return false;
	}
	AddParts(asParts, iParts, PR_CarPlinth);
	AddShownCar(x, y, bAlongX);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On the middle of a plinth, from whose north west game cell it is.  Its nose is to the east or the south, where it's seen from.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::AddShownCar(int32 x, int32 y, bool bAlongX)
{
	const SPropShape*	psShape;
	SRoomProp			sProp;
	uint16				uiNose;
	uint8				uiKind;
	int32				i;

	uiKind = IsLikely(&mcRandom, 50) ? (uint8)VK_Saloon : (uint8)VK_Car;
	uiNose = GetVehicleProp(uiKind, PickVehicleColour(uiKind, mcRandom.Next(0, SHOWN_COLOURS - 1)));
	for (i = 1; i <= 2; i++)
	{
		sProp.uiProp = (i == 1) ? GetOtherHalf(uiNose) : uiNose;
		sProp.uiTurn = (uint8)(bAlongX ? ((i == 1) ? CS_West : CS_East) : ((i == 1) ? CS_North : CS_South));
		psShape = mpcGrid->GetPropTable()->Get(sProp.uiProp);
		sProp.sCell.Init(x + (bAlongX ? i : 1), y + (bAlongX ? 1 : i), 0);
		sProp.sCell.z = mpcGrid->GetStoreyLevel(sProp.sCell.x, sProp.sCell.y, mcFloor.GetRoom()->uiStorey);
		sProp.sFine.Init(psShape->asHomes[sProp.uiTurn].x, psShape->asHomes[sProp.uiTurn].y, psShape->iHomeHeight + 1);
		masProps.Add(&sProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're in lines where a room's for nothing but sleeping many.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutBed(uint16 uiProp) { return PutOne(uiProp, (mcFloor.GetRoom()->uiKind == RK_Bunks) ? FU_Line : FU_Corner, true); }


//////////////////////////////////////////////////////////////////////////
//
// A bank's, in the best place with room for the chairs of both who sit at it, or nowhere.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutLoanDesk(void)
{
	SInt32Vec2	sFrom;
	size		uiThings;
	size		uiProps;
	size		ui;

	uiThings = masThings.NumElements();
	uiProps = masProps.NumElements();
	FindPlaces(PR_LoanDesk, FU_Manned);
	for (ui = 0; (ui < masPlaces.NumElements()) && (ui < FURNISH_TRIES); ui++)
	{
		if (!TryPlace(PR_LoanDesk, false, masPlaces.Get(ui)))
		{
			continue;
		}
		KeepLast(PR_LoanDesk);
		if (PutSeat(PR_SwivelChair, &masAt[0], 2) && PutSeat(PR_Armchair, &masAt[0], 0) && IsSideReached(masThings.Tail(), 0))
		{
			return;
		}
		for (; masThings.NumElements() > uiThings; masThings.RemoveTail())
		{
			Mark(masThings.Tail(), false);
		}
		while (masProps.NumElements() > uiProps)
		{
			masProps.RemoveTail();
		}
		if (mcFloor.FindStart(&sFrom, false))
		{
			mcFloor.Reach(sFrom);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the best place for it that there's room.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutOne(uint16 uiProp, EFurnishing eHow, bool bUsed)
{
	size	ui;

	FindPlaces(uiProp, eHow);
	for (ui = 0; (ui < masPlaces.NumElements()) && (ui < FURNISH_TRIES); ui++)
	{
		if (TryPlace(uiProp, bUsed, masPlaces.Get(ui)))
		{
			KeepLast(uiProp);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Up against each side of the last thing that isn't a seat in turn, or only
// the front of one that isn't a table, or its back if bAcross.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutSeats(uint16 uiProp, int32 iMost, bool bAcross)
{
	static const uint8	auiTable[] = {0, 2, 1, 3, 0, 2, 1, 3};	//Its front, its back and its ends, twice round.
	static const uint8	auiDesk[] = {0};
	static const uint8	auiAcross[] = {2, 2};
	const uint8*		puiSides;
	size				uiSides;
	size				uiSide;
	int32				iPut;
	int32				i;

	if (miAt == 0)
	{
		return;			//There's nothing for them to go with.
	}
	iPut = 0;
	puiSides = auiTable;
	uiSides = NUM_ROWS(auiTable);
	if (!IsTable(masAt[0].uiProp))
	{
		if ((uiProp == PR_BarStool) || (masAt[0].uiProp == PR_KitchenIsland))
		{
			//Side by side along a counter's front, or a kitchen island's: the side that's away from the cooker.
			while ((iPut < iMost) && PutSeat(uiProp, &masAt[0], 0, 1))
			{
				iPut++;
			}
			return;
		}
		puiSides = auiDesk;
		uiSides = NUM_ROWS(auiDesk);
	}
	if (bAcross)
	{
		puiSides = auiAcross;
		uiSides = NUM_ROWS(auiAcross);
	}
	for (uiSide = 0; uiSide < uiSides; uiSide++)
	{
		for (i = 0; (i < miAt) && (iPut < iMost); i++)
		{
			iPut += PutSeat(uiProp, &masAt[i], puiSides[uiSide]) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the side that's so many quarter turns from a thing's front.  At a table that's in more game cells than one it may
// be drawn back a little, as nothing's across the edge of one.  It's in the middle of the side if there's room, or off it
// if iAlong is 1.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutSeat(uint16 uiProp, SFurnished* psAt, int32 iSide, int32 iAlong)
{
	static const int32	aiAlong[] = {0, -2, 2, -1, 1};
	SFurnished			sAt;
	SFurnishPlace		sPlace;
	SInt32Vec2			sSize;
	int32				iGap;
	int32				i;
	int32				iFar;		//There may be a gap: a desk isn't at the edge of its game cell, and a chair has to be all in the next.

	sAt = *psAt;
	sAt.uiTurn = (uint8)((sAt.uiTurn + iSide) & 3);
	sPlace.uiTurn = (uint8)GetOppositeSide(sAt.uiTurn);
	sPlace.iWorth = 0;
	sPlace.sShift.Init(0, 0);
	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[sPlace.uiTurn];
	iFar = ((miAt > 1) || (((iSide == 2) || (psAt->uiProp == PR_LoanDesk)) && !IsTable(psAt->uiProp))) ? SEAT_DRAWN_BACK : 0;
	iFar = (uiProp == PR_Armchair) ? WALK_BY + 1 : iFar;		//Whoever's in it has their legs out.
	for (iGap = (uiProp == PR_Armchair) ? WALK_BY : 0; iGap <= iFar; iGap++)
	{
		for (i = iAlong; i < (int32)NUM_ROWS(aiAlong); i++)
		{
			sPlace.sCorner = GetInFront(&sAt, sSize, iGap, aiAlong[i]);
			if (TryPlace(uiProp, true, &sPlace))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What seats after it are drawn up to: all of the last thing.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::KeepLast(uint16 uiProp)
{
	SInt32Vec2	sSize;
	int32		i;

	sSize = GetThingSize(uiProp, masThings.Tail()->uiTurn);
	miAt = Lesser(sSize.x * sSize.y, THING_CELLS);
	miLast = (int32)masThings.NumElements() - miAt;
	for (i = 0; i < miAt; i++)
	{
		masAt[i] = *masThings.Get(masThings.NumElements() - miAt + i);
		miLast = (masAt[i].uiProp == uiProp) ? (int32)masThings.NumElements() - miAt + i : miLast;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The side that the backs of what's in rows are to: those sat at it look to
// that.
//
//////////////////////////////////////////////////////////////////////////
uint8 CRoomFurnisher::GetRowTurn(SCityRoom* psRoom) { return (uint8)((psRoom->uiWidth >= psRoom->uiDepth) ? CS_North : CS_West); }


//////////////////////////////////////////////////////////////////////////
//
// In every other row of the room, all facing the same way, with gaps to walk through.  iShare of 100 of the stretches
// between the gaps that are left are filled with it, but for one now and then, and there's a chair to each if they're desks.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutRows(uint16 uiProp, int32 iShare, bool bDesks)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sCell;
	uint8		uiTurn;
	bool		bAcross;	//The rows go east and west.
	int32		iRow;
	int32		iRows;
	int32		iAlong;
	int32		iLength;
	int32		iFill;
	int32		iOwed;		//Of 100 of a stretch.

	psRoom = mcFloor.GetRoom();
	uiTurn = GetRowTurn(psRoom);
	bAcross = uiTurn == CS_North;
	iRows = bAcross ? psRoom->uiDepth : psRoom->uiWidth;
	iLength = bAcross ? psRoom->uiWidth : psRoom->uiDepth;
	iFill = (iShare == 100) ? 100 : (iShare * 100 / (100 - ROW_GAP_CHANCE));	//As many as if none were left out.
	iOwed = mcRandom.Next(0, 99);
	for (iRow = 1; iRow < iRows; iRow += 2)
	{
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			sCell.Init(psRoom->uiX + (bAcross ? iAlong : iRow), psRoom->uiY + (bAcross ? iRow : iAlong));
			if ((iAlong % ROW_AISLE) == 0)
			{
				iOwed -= (iOwed >= 100) ? 100 : 0;
				iOwed += IsStretchFree(uiProp, sCell, uiTurn, bDesks) ? iFill : 0;
			}
			if ((iOwed >= 100) && (iAlong % ROW_AISLE < ROW_STRETCH) && mcFloor.IsInRoom(sCell.x, sCell.y) && ((iShare == 100) || (mcRandom.Next(0, 99) >= ROW_GAP_CHANCE)))
			{
				PutRowCell(uiProp, sCell.x, sCell.y, uiTurn, bDesks);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along a row it is from one to the next, and where the one that's iAlong a game cell of it goes: a desk is one fine
// cell from the edge behind it, and anything else is in the middle.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRowStep(uint16 uiProp) { return ((uiProp == PR_GameCabinet) || (uiProp == PR_SchoolDesk)) ? PATTERN_SIZE / 2 : PATTERN_SIZE; }


SInt32Vec2 CRoomFurnisher::GetRowCorner(uint16 uiProp, SInt32Vec2 sCell, uint8 uiTurn, bool bDesks, int32 iAlong)
{
	SInt32Vec2	sSize;
	int32		iStep;

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	iStep = GetRowStep(uiProp);
	if (!IsAlongX(uiTurn))
	{
		return SInt32Vec2(sCell.x * PATTERN_SIZE + iAlong + (iStep - sSize.x) / 2, sCell.y * PATTERN_SIZE + (bDesks ? 1 : (PATTERN_SIZE - sSize.y) / 2));
	}
	return SInt32Vec2(sCell.x * PATTERN_SIZE + (bDesks ? 1 : (PATTERN_SIZE - sSize.x) / 2), sCell.y * PATTERN_SIZE + iAlong + (iStep - sSize.y) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for one anywhere in a stretch of a row from sFrom.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsStretchFree(uint16 uiProp, SInt32Vec2 sFrom, uint8 uiTurn, bool bDesks)
{
	SInt32Vec2	sAlong;
	SInt32Vec2	sCell;
	int32		i;

	sAlong = GetSideAlong(uiTurn);
	for (i = 0; i < ROW_STRETCH; i++)
	{
		sCell.Init(sFrom.x + sAlong.x * i, sFrom.y + sAlong.y * i);
		if (mcFloor.IsInRoom(sCell.x, sCell.y) && CanPut(uiProp, uiTurn, GetRowCorner(uiProp, sCell, uiTurn, bDesks, 0)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// In a game cell of a row: one, or two side by side of what an arcade or a classroom's packed with.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutRowCell(uint16 uiProp, int32 x, int32 y, uint8 uiTurn, bool bDesks)
{
	SFurnishPlace	sPlace;
	int32			i;

	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = 0;
	sPlace.sShift.Init(0, 0);
	for (i = 0; i < PATTERN_SIZE; i += GetRowStep(uiProp))
	{
		sPlace.sCorner = GetRowCorner(uiProp, SInt32Vec2(x, y), uiTurn, bDesks, i);
		if (TryPlace(uiProp, IsGoneUpTo(uiProp), &sPlace))
		{
			KeepLast(uiProp);
			if (bDesks)
			{
				PutSeats((uiProp == PR_SchoolDesk) ? PR_SteelChair : PR_SwivelChair, 1, false);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where something would be that's in front of a thing, in the middle of its
// front or iAlong from that, with a gap between.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomFurnisher::GetInFront(SFurnished* psThing, SInt32Vec2 sSize, int32 iGap, int32 iAlong)
{
	SInt32Vec2	sDest;
	SInt32Vec2	sAlong;

	sDest.Init(psThing->sCorner.x + (psThing->sSize.x - sSize.x) / 2, psThing->sCorner.y + (psThing->sSize.y - sSize.y) / 2);
	switch (psThing->uiTurn)
	{
	case CS_North:	sDest.y = psThing->sCorner.y + psThing->sSize.y + iGap;		break;
	case CS_East:	sDest.x = psThing->sCorner.x - iGap - sSize.x;				break;
	case CS_South:	sDest.y = psThing->sCorner.y - iGap - sSize.y;				break;
	default:		sDest.x = psThing->sCorner.x + psThing->sSize.x + iGap;		break;
	}
	sAlong = GetSideAlong(psThing->uiTurn);
	return SInt32Vec2(sDest.x + sAlong.x * iAlong, sDest.y + sAlong.y * iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// Everywhere in the room that it would be as it should, the best first.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindPlaces(uint16 uiProp, EFurnishing eHow)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sCorner;
	int32		iTurn;
	int32		x;
	int32		y;

	masPlaces.ReInit();
	miLineStep = GetLineStep(uiProp, mpcGrid->GetPropTable()->Get(uiProp)->asSizes[CS_North].x) * (IsLikely(&mcRandom, LINE_GAP_CHANCE) ? 2 : 1);
	if (eHow == FU_Before)
	{
		for (iTurn = 0; iTurn < CS_Max; iTurn++)
		{
			sCorner = GetInFront(masThings.Tail(), mpcGrid->GetPropTable()->Get(uiProp)->asSizes[iTurn], (masThings.Tail()->uiProp == PR_BoothBench) ? KNEE_ROOM : WALK_BY);
			AddPlace(sCorner, (uint8)iTurn, (iTurn == masThings.Tail()->uiTurn) ? 2 : ((((iTurn ^ masThings.Tail()->uiTurn) & 1) == 0) ? 1 : 0));
		}
		return;
	}
	switch (eHow)
	{
	case FU_Queue:		FindQueuePlaces(uiProp);	return;
	case FU_Screen:		FindScreenPlaces(uiProp);	return;
	case FU_AtConveyor:	FindArmPlaces(uiProp);		return;
	case FU_AtKitchen:	FindKitchenPlaces(uiProp);	return;
	default:			break;
	}
	psRoom = mcFloor.GetRoom();
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			if (!mcFloor.IsInRoom(x, y))
			{
				continue;
			}
			if ((eHow == FU_Middle) || (eHow == FU_Spread) || (eHow == FU_AtBay))
			{
				FindMiddlePlaces(uiProp, eHow, x, y);
				continue;
			}
			for (iTurn = 0; iTurn < CS_Max; iTurn++)
			{
				if ((eHow != FU_Ahead) || (iTurn == GetRowTurn(psRoom)))
				{
					FindWallPlaces(uiProp, eHow, x, y, (ECitySide)iTurn);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along a game cell's wall something is, for i of 0 to 2: at each end of what's free of it and in the middle, or in a line
// where it's evenly spaced.  -1 if that's no other place than those before it.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetAlongWall(EFurnishing eHow, int32 iWidth, int32 iFrom, int32 iTo, int32 i)
{
	int32	iStep;
	int32	iAlong;

	iStep = (iWidth > PATTERN_SIZE / 2) ? PATTERN_SIZE : PATTERN_SIZE / 2;
	iAlong = (i == 0) ? iFrom : ((i == 1) ? iTo : (iFrom + iTo) / 2);
	if (eHow == FU_Line)
	{
		iAlong = Lesser(Greater(i * iStep + (iStep - iWidth) / 2, iFrom), iTo);
	}
	return ((i > 0) && ((iAlong == iFrom) || ((eHow == FU_Line) && (i * iStep >= PATTERN_SIZE)))) ? -1 : iAlong;
}


//////////////////////////////////////////////////////////////////////////
//
// Along a wall of a game cell.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide)
{
	const SPropShape*	psShape;
	SInt32Vec2			sCorner;
	SInt32Vec2			sSize;
	bool				bUpright;	//The wall goes north and south.
	int32				iIn;
	int32				iFrom;
	int32				iTo;
	int32				i;
	int32				iAlong;
	int32				iWidth;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	if (!IsWallAt(x, y, eSide) || (IsHungUp(uiProp) && IsBarsAt(x, y, eSide)))
	{
		return;
	}
	if (GetThingSize(uiProp, (uint8)eSide).x * GetThingSize(uiProp, (uint8)eSide).y > 1)
	{
		FindLongWallPlaces(uiProp, eHow, x, y, eSide);
		return;
	}
	sSize = psShape->asSizes[eSide];
	bUpright = IsAlongX(eSide);
	iIn = (IsStripFilled(x, y, eSide) ? 1 : 0) + ((eHow == FU_Manned) ? BEHIND_COUNTER : 0);
	iFrom = IsStripFilled(x, y, bUpright ? CS_North : CS_West) ? 1 : 0;
	iWidth = bUpright ? sSize.y : sSize.x;
	iTo = PATTERN_SIZE - (IsStripFilled(x, y, bUpright ? CS_South : CS_East) ? 1 : 0) - iWidth;
	for (i = 0; (i < 3) && (iTo >= iFrom); i++)
	{
		iAlong = GetAlongWall(eHow, iWidth, iFrom, iTo, i);
		if (iAlong < 0)
		{
			continue;
		}
		switch (eSide)
		{
		case CS_North:	sCorner.Init(iAlong, iIn);								break;
		case CS_East:	sCorner.Init(PATTERN_SIZE - iIn - sSize.x, iAlong);		break;
		case CS_South:	sCorner.Init(iAlong, PATTERN_SIZE - iIn - sSize.y);		break;
		default:		sCorner.Init(iIn, iAlong);								break;
		}
		sCorner.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y);
		AddPlace(sCorner, (uint8)eSide, GetWorth(uiProp, eHow, sCorner, (uint8)eSide));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same for what's in more game cells than one, as beds are: its back's to the wall of this one and those after it along the wall.  Its
// parts can't be moved across the edge between two of its game cells, so it's only moved the way that it's one game cell wide.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindLongWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide)
{
	const SPropShape*	psShape;
	SFurnishPlace		sPlace;
	SInt32Vec2			sSize;		//Game cells.
	SInt32Vec2			sFirst;		//Its north west one.
	SInt32Vec2			sHead;		//Where its first prop would be.
	SInt32Vec2			sHome;
	bool				bUpright;	//The wall goes north and south.
	int32				iLong;		//Game cells along the wall,
	int32				iDeep;		//and out from it.
	int32				iIn;
	int32				iFrom;
	int32				iTo;
	int32				iWidth;
	int32				iAlong;
	int32				i;

	sSize = GetThingSize(uiProp, (uint8)eSide);
	bUpright = IsAlongX(eSide);
	iLong = bUpright ? sSize.y : sSize.x;
	iDeep = bUpright ? sSize.x : sSize.y;
	iIn = 0;
	for (i = 0; i < iLong; i++)
	{
		if (!mcFloor.IsInRoom(x + (bUpright ? 0 : i), y + (bUpright ? i : 0)) || !IsWallAt(x + (bUpright ? 0 : i), y + (bUpright ? i : 0), eSide))
		{
			return;
		}
		iIn = (IsStripFilled(x + (bUpright ? 0 : i), y + (bUpright ? i : 0), eSide) && (iDeep == 1)) ? 1 : iIn;
	}
	sFirst.Init(x - ((eSide == CS_East) ? iDeep - 1 : 0), y - ((eSide == CS_South) ? iDeep - 1 : 0));
	sHead.Init(0, 0);
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		if (GetThingPart(uiProp, (uint8)eSide, i % sSize.x, i / sSize.x) == uiProp)
		{
			sHead.Init((sFirst.x + i % sSize.x) * PATTERN_SIZE, (sFirst.y + i / sSize.x) * PATTERN_SIZE);
		}
	}

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	iWidth = bUpright ? psShape->asSizes[eSide].y : psShape->asSizes[eSide].x;
	iFrom = IsStripFilled(x, y, bUpright ? CS_North : CS_West) ? 1 : 0;
	iTo = PATTERN_SIZE - (IsStripFilled(x, y, bUpright ? CS_South : CS_East) ? 1 : 0) - iWidth;
	sHome = mpcGrid->GetPropTable()->Get(GetThingPart(uiProp, (uint8)eSide, 0, 0))->asHomes[eSide];
	sPlace.uiTurn = (uint8)eSide;
	for (i = 0; (i < ((iLong == 1) ? 3 : 1)) && ((iLong > 1) || (iTo >= iFrom)); i++)
	{
		sPlace.sShift.Init(-GetSideStep(eSide).x * iIn, -GetSideStep(eSide).y * iIn);
		if (iLong == 1)
		{
			iAlong = GetAlongWall(eHow, iWidth, iFrom, iTo, i);
			if (iAlong < 0)
			{
				continue;
			}
			sPlace.sShift.Init(bUpright ? 0 : iAlong - psShape->asHomes[eSide].x, bUpright ? iAlong - psShape->asHomes[eSide].y : 0);
		}
		sPlace.sCorner.Init(sFirst.x * PATTERN_SIZE + sHome.x + sPlace.sShift.x, sFirst.y * PATTERN_SIZE + sHome.y + sPlace.sShift.y);
		sPlace.iWorth = GetWorth(uiProp, eHow, SInt32Vec2(sHead.x + psShape->asHomes[eSide].x + sPlace.sShift.x, sHead.y + psShape->asHomes[eSide].y + sPlace.sShift.y), (uint8)eSide);
		AddPlace(&sPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearer the middle of the room the better.  Those after the first of them are turned as it is and in line with it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindMiddlePlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y)
{
	const SPropShape*	psShape;
	SCityRoom*			psRoom;
	SInt32Vec2			sCorner;
	SFurnished*			psLast;
	int32				iTurn;
	int32				iFar;
	int32				iWorth;
	int32				iX;
	int32				iY;
	bool				bOne;

	if ((eHow != FU_Middle) && (IsKeptClear(x, y) || !mcFloor.IsFree(SInt32Vec2(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2))))
	{
		return;		//Only so many places are tried, and the best would all be where a lift is.
	}
	if (IsTooNearTable(uiProp, x, y))
	{
		return;
	}
	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	psRoom = mcFloor.GetRoom();
	bOne = GetThingSize(uiProp, 0).x * GetThingSize(uiProp, 0).y == 1;
	iFar = abs((x * 2 + 1) - (psRoom->uiX * 2 + psRoom->uiWidth)) + abs((y * 2 + 1) - (psRoom->uiY * 2 + psRoom->uiDepth));
	psLast = FindLast(uiProp);
	for (iTurn = 0; iTurn < CS_Max; iTurn++)
	{
		//More than one game cell of it is where it's made to be.
		sCorner = bOne ? SInt32Vec2((PATTERN_SIZE - psShape->asSizes[iTurn].x) / 2, (PATTERN_SIZE - psShape->asSizes[iTurn].y) / 2) : mpcGrid->GetPropTable()->Get(GetThingPart(uiProp, (uint8)iTurn, 0, 0))->asHomes[iTurn];
		if (IsDesk(uiProp))
		{
			//Its back is near the game cell's edge, so that there's room in it for a chair.
			switch (iTurn)
			{
			case CS_North:	sCorner.y = 1;												break;
			case CS_East:	sCorner.x = PATTERN_SIZE - 1 - psShape->asSizes[iTurn].x;	break;
			case CS_South:	sCorner.y = PATTERN_SIZE - 1 - psShape->asSizes[iTurn].y;	break;
			default:		sCorner.x = 1;												break;
			}
		}
		if (IsFlat(uiProp))
		{
			//Clear of the walls that are in the game cell itself.
			sCorner.x += ((sCorner.x == 0) && IsStripFilled(x, y, CS_West)) ? 1 : 0;
			sCorner.y += ((sCorner.y == 0) && IsStripFilled(x, y, CS_North)) ? 1 : 0;
		}
		sCorner.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y);
		iWorth = mcRandom.Next(0, WORTH_BY_CHANCE - 1) - iFar * 20 + GetOpenWorth(x, y) * 4;
		if (psLast != NULL)
		{
			iX = abs(x - (psLast->sCorner.x >> PATTERN_SHIFT));
			iY = abs(y - (psLast->sCorner.y >> PATTERN_SHIFT));
			iWorth = mcRandom.Next(0, WORTH_BY_CHANCE / 4) - iFar * 5 - (iX + iY) * 10 + ((iTurn == psLast->uiTurn) ? 120 : 0) + (((iX == 0) || (iY == 0)) ? 80 : 0);
		}
		iWorth = (eHow == FU_Spread) ? GetSpreadWorth(uiProp, x, y) : ((eHow == FU_AtBay) ? GetBayWorth(uiProp, sCorner) : iWorth);
		AddPlace(sCorner, (uint8)iTurn, iWorth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many ends of something along a wall have something right up against them, as
// both have in a gap that it just fits and one has in a corner.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::CountEnds(SInt32Vec2 sCorner, SInt32Vec2 sSize, uint8 uiTurn)
{
	SInt32Vec2	sAlong;

	sAlong = GetSideAlong(uiTurn);
	return (!mcFloor.IsFree(SInt32Vec2(sCorner.x - sAlong.x, sCorner.y - sAlong.y)) ? 1 : 0) + (!mcFloor.IsFree(SInt32Vec2(sCorner.x + sAlong.x * sSize.x, sCorner.y + sAlong.y * sSize.y)) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What's tall is best on the sides away from whoever's looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetWorth(uint16 uiProp, EFurnishing eHow, SInt32Vec2 sCorner, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SFurnished*			psLast;
	SInt32Vec2			sSize;
	bool				bNear;
	bool				bTall;
	int32				iWorth;
	int32				iGap;
	int32				iAt;
	int32				iLastAt;
	int32				iLong;
	int32				iLastLong;
	bool				bAlongX;	//The wall goes east and west.

	if (((eHow == FU_Line) || (uiProp == PR_BankCounter)) && (miLine >= 0))		//A bank's are side by side.
	{
		return GetLineWorth(uiProp, sCorner, uiTurn);
	}
	if (eHow == FU_AtBed)
	{
		return GetBedsideWorth(uiProp, sCorner, uiTurn);
	}
	if (eHow == FU_ByBay)
	{
		return GetBayWorth(uiProp, sCorner);
	}
	if (eHow == FU_ByDoor)
	{
		return (mcFloor.NumDoors() > 0) ? -abs(sCorner.x - mcFloor.GetDoor(0).x) - abs(sCorner.y - mcFloor.GetDoor(0).y) : 0;
	}
	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	sSize = psShape->asSizes[uiTurn];
	bNear = IsSeenSide(uiTurn);
	bTall = psShape->iHeight + psShape->iHomeHeight - PROP_FOOT > TALL_THING;
	iWorth = mcRandom.Next(0, WORTH_BY_CHANCE - 1) - (bNear ? (IsHungUp(uiProp) ? 140 : (bTall ? 70 : 25)) : 0);	//What hangs on a near wall is seen from behind, with no wall there when it's cut away.

	iWorth += GetOpenWorth(sCorner.x >> PATTERN_SHIFT, sCorner.y >> PATTERN_SHIFT);
	iWorth += (CountEnds(sCorner, sSize, uiTurn) > 0) ? (((eHow == FU_Corner) || (eHow == FU_Line)) ? 80 : 20) : 0;
	if (masThings.IsEmpty() || ((eHow != FU_Beside) && (eHow != FU_Opposite)))
	{
		return iWorth;
	}
	psLast = masThings.Tail();
	bAlongX = !IsAlongX(uiTurn);
	iAt = GetAlongOf(sCorner, bAlongX);
	iLong = GetAlongOf(sSize, bAlongX);
	iLastAt = GetAlongOf(psLast->sCorner, bAlongX);
	iLastLong = GetAlongOf(psLast->sSize, bAlongX);
	if ((eHow == FU_Beside) && (psLast->uiTurn == uiTurn))
	{
		iGap = Greater(iAt - iLastAt - iLastLong, iLastAt - iAt - iLong);
		iWorth += (iGap < PATTERN_SIZE) ? 120 - iGap * 10 : 0;
	}
	else if ((eHow == FU_Opposite) && (GetOppositeSide(psLast->uiTurn) == uiTurn))
	{
		iGap = abs(iAt * 2 + iLong - iLastAt * 2 - iLastLong);
		iWorth += 140 - iGap * 4;
	}
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// How much better a place is for being in the open part of a large lobby, and not along a passage that leads off it, by how much of the room
// there is round it.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetOpenWorth(int32 x, int32 y)
{
	SCityRoom*	psRoom;
	int32		iOpen;
	int32		i;

	psRoom = mcFloor.GetRoom();
	if (((psRoom->uiKind != RK_Lobby) && (psRoom->uiKind != RK_Reception)) || (psRoom->uiCells < LOBBY_LARGE))
	{
		return 0;
	}
	iOpen = 0;
	for (i = 0; i < OPEN_ROUND * OPEN_ROUND; i++)
	{
		iOpen += mcFloor.IsInRoom(x + i % OPEN_ROUND - OPEN_ROUND / 2, y + i / OPEN_ROUND - OPEN_ROUND / 2) ? 1 : 0;
	}
	return iOpen * WORTH_OF_OPEN;
}


//////////////////////////////////////////////////////////////////////////
//
// Next to the last of the line, as far along as they're spaced, then as near that as there is on the same wall.  After that
// it's along another wall, from a corner if it can be.  What needs room beside it is only next to one if there's nowhere else.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetLineWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn)
{
	SFurnished*		psThing;
	SInt32Vec2		sSize;
	size			ui;
	int32			iAlong;
	int32			iBack;
	int32			iWorth;
	bool			bUpright;	//The wall goes north and south.

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	bUpright = IsAlongX(uiTurn);
	iWorth = mcRandom.Next(0, WORTH_BY_CHANCE / 4) + CountEnds(sCorner, sSize, uiTurn) * 40;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		//Those on the same wall have their backs to it, wherever it is in their game cells.
		psThing = masThings.Get(ui);
		if (psThing->uiTurn != uiTurn)
		{
			continue;
		}
		iBack = bUpright ? (sCorner.x - psThing->sCorner.x) : (sCorner.y - psThing->sCorner.y);
		iBack += ((uiTurn == CS_East) ? sSize.x - psThing->sSize.x : 0) + ((uiTurn == CS_South) ? sSize.y - psThing->sSize.y : 0);
		iAlong = bUpright ? abs(sCorner.y - psThing->sCorner.y) : abs(sCorner.x - psThing->sCorner.x);
		if (abs(iBack) > 1)
		{
			continue;
		}
		if ((ui == (size)miLine) && (psThing->uiProp == uiProp))
		{
			iWorth = mcRandom.Next(0, 1) + WORTH_OF_LINE - abs(iAlong - miLineStep) * 4;
		}
		if ((psThing->uiProp == uiProp) && (iAlong < GetLineStep(uiProp, bUpright ? sSize.y : sSize.x) - 1))
		{
			return iWorth - 2 * WORTH_OF_LINE;
		}
	}
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside a bed that hasn't one yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetBedsideWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn)
{
	SFurnished*		psThing;
	SFurnished*		psBed;
	SInt32Vec2		sSize;
	size			ui;
	int32			iBed;
	int32			iBest;
	int32			iGap;
	int32			iOther;		//From the bed to the nearest of what this is.

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	iBest = 0;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psBed = masThings.Get(ui);
		iGap = Greater(Greater(sCorner.x - psBed->sCorner.x - psBed->sSize.x, psBed->sCorner.x - sCorner.x - sSize.x), Greater(sCorner.y - psBed->sCorner.y - psBed->sSize.y, psBed->sCorner.y - sCorner.y - sSize.y));
		if ((psBed->uiProp != PR_HospitalBed) || (psBed->uiTurn != uiTurn) || (iGap > PATTERN_SIZE / 2))
		{
			continue;
		}
		iOther = PATTERN_SIZE;
		for (iBed = 0; iBed < (int32)masThings.NumElements(); iBed++)
		{
			psThing = masThings.Get(iBed);
			if (psThing->uiProp == uiProp)
			{
				iOther = Lesser(iOther, Greater(abs(psThing->sCorner.x - psBed->sCorner.x), abs(psThing->sCorner.y - psBed->sCorner.y)));
			}
		}
		iBest = Greater(iBest, 100 + iOther * 10 - iGap * 10);
	}
	return iBest + mcRandom.Next(0, 9);
}


//////////////////////////////////////////////////////////////////////////
//
// The last of a prop that was put in the room, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFurnished* CRoomFurnisher::FindLast(uint16 uiProp)
{
	size	ui;

	for (ui = masThings.NumElements(); ui > 0; ui--)
	{
		if (masThings.Get(ui - 1)->uiProp == uiProp)
		{
			return masThings.Get(ui - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::AddPlace(SInt32Vec2 sCorner, uint8 uiTurn, int32 iWorth)
{
	SFurnishPlace	sPlace;

	sPlace.sCorner = sCorner;
	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = iWorth;
	sPlace.sShift.Init(0, 0);
	AddPlace(&sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// After those that are as good.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::AddPlace(SFurnishPlace* psPlace)
{
	size	ui;

	for (ui = 0; (ui < masPlaces.NumElements()) && (masPlaces.Get(ui)->iWorth >= psPlace->iWorth); ui++)
	{
	}
	if (ui == masPlaces.NumElements())
	{
		masPlaces.Add(psPlace);
	}
	else if (ui < FURNISH_TRIES)
	{
		masPlaces.InsertAt(psPlace, ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts it there if there's room and everything can still be got to.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::TryPlace(uint16 uiProp, bool bUsed, SFurnishPlace* psPlace)
{
	SFurnished	asParts[THING_CELLS];
	int32		iParts;

	iParts = MakeParts(asParts, uiProp, bUsed, psPlace);
	if ((iParts == 0) || !PutParts(asParts, iParts))
	{
		return false;
	}
	AddParts(asParts, iParts, uiProp);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What there'd be of it in each game cell, and how many of those there are: none if it doesn't fit.  It's the foot of a bed that has to
// be got to, from its end or its sides.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::MakeParts(SFurnished* pasDest, uint16 uiProp, bool bUsed, const SFurnishPlace* psPlace)
{
	SFurnished*	psPart;
	SInt32Vec2	sSize;
	SInt32Vec2	sHome;
	int32		iParts;
	int32		i;

	sSize = GetThingSize(uiProp, psPlace->uiTurn);
	iParts = Lesser(sSize.x * sSize.y, THING_CELLS);
	for (i = 0; i < iParts; i++)
	{
		psPart = &pasDest[i];
		psPart->uiProp = (iParts > 1) ? GetThingPart(uiProp, psPlace->uiTurn, i % sSize.x, i / sSize.x) : uiProp;
		psPart->uiThing = uiProp;
		psPart->uiTurn = psPlace->uiTurn;
		psPart->bUsed = bUsed && ((iParts == 1) || !IsLainOn(uiProp) || (psPart->uiProp != uiProp));
		psPart->sSize = mpcGrid->GetPropTable()->Get(psPart->uiProp)->asSizes[psPlace->uiTurn];
		psPart->sCorner = psPlace->sCorner;
		if (iParts > 1)
		{
			sHome = mpcGrid->GetPropTable()->Get(psPart->uiProp)->asHomes[psPlace->uiTurn];
			psPart->sCorner.Init(((psPlace->sCorner.x >> PATTERN_SHIFT) + i % sSize.x) * PATTERN_SIZE + sHome.x + psPlace->sShift.x, ((psPlace->sCorner.y >> PATTERN_SHIFT) + i / sSize.x) * PATTERN_SIZE + sHome.y + psPlace->sShift.y);
		}
		if (!CanFit(psPart))
		{
			return 0;
		}
	}
	return iParts;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts them on the room's floor, unless something couldn't be got to any more.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutParts(SFurnished* pasParts, int32 iParts)
{
	SFurnished*	psPart;
	SInt32Vec2	sFirst;		//The north west of all its parts, and
	SInt32Vec2	sEnd;		//past their south east.
	int32		i;

	mcFloor.KeepReached();
	sFirst = pasParts[0].sCorner;
	sEnd = sFirst;
	for (i = 0; i < iParts; i++)
	{
		psPart = &pasParts[i];
		sFirst.Init(Lesser(sFirst.x, psPart->sCorner.x), Lesser(sFirst.y, psPart->sCorner.y));
		sEnd.Init(Greater(sEnd.x, psPart->sCorner.x + psPart->sSize.x), Greater(sEnd.y, psPart->sCorner.y + psPart->sSize.y));
		Mark(psPart, true);
		masThings.Add(psPart);
	}
	if (IsAllReached(sFirst, SInt32Vec2(sEnd.x - sFirst.x, sEnd.y - sFirst.y)))
	{
		return true;
	}
	mcFloor.PutBackReached();
	for (i = iParts - 1; i >= 0; i--)
	{
		Mark(&pasParts[i], false);
		masThings.RemoveTail();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// To what the city's to have.  All of a room's of a kind are alike.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::AddParts(const SFurnished* pasParts, int32 iParts, uint16 uiProp)
{
	const SFurnished*	psPart;
	SCityRoom*			psRoom;
	SRoomProp			sProp;
	SInt32Vec2			sCell;
	int32				iDesign;
	int32				i;

	psRoom = mcFloor.GetRoom();
	iDesign = psRoom->uiX * 31 + psRoom->uiY * 17 + psRoom->uiStorey * 7 + uiProp;
	for (i = 0; i < iParts; i++)
	{
		psPart = &pasParts[i];
		sCell.Init(psPart->sCorner.x >> PATTERN_SHIFT, psPart->sCorner.y >> PATTERN_SHIFT);
		sProp.sCell.Init(sCell.x, sCell.y, mpcGrid->GetStoreyLevel(sCell.x, sCell.y, psRoom->uiStorey));
		sProp.sFine.Init(psPart->sCorner.x & (PATTERN_SIZE - 1), psPart->sCorner.y & (PATTERN_SIZE - 1), mpcGrid->GetPropTable()->Get(psPart->uiProp)->iHomeHeight);
		sProp.uiProp = (uint16)(GetPropDesign(psPart->uiThing, iDesign) + psPart->uiProp - psPart->uiThing);
		sProp.uiTurn = psPart->uiTurn;
		masProps.Add(&sProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Mark(SFurnished* psThing, bool bThere) { mcFloor.Put(psThing->uiProp, psThing->uiTurn, psThing->sCorner, bThere); }


//////////////////////////////////////////////////////////////////////////
//
// All in one game cell of the room and with nothing in the way.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::CanFit(SFurnished* psThing)
{
	int32	x;
	int32	y;

	x = psThing->sCorner.x >> PATTERN_SHIFT;
	y = psThing->sCorner.y >> PATTERN_SHIFT;
	return ((psThing->sCorner.x + psThing->sSize.x - 1) >> PATTERN_SHIFT == x) && ((psThing->sCorner.y + psThing->sSize.y - 1) >> PATTERN_SHIFT == y) && mcFloor.IsInRoom(x, y) && (IsFlat(psThing->uiProp) || !IsKeptClear(x, y)) &&
		CanPut(psThing->uiProp, psThing->uiTurn, psThing->sCorner);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for it in a game cell of the room.  What's flat isn't put on anything else that is, which the city doesn't
// have yet if it's the room's.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::CanPut(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner)
{
	SRoomProp*	psProp;
	size		ui;

	for (ui = muiRoomProp; IsFlat(uiProp) && (ui < masProps.NumElements()); ui++)
	{
		psProp = masProps.Get(ui);
		if (IsFlat(psProp->uiProp) && (psProp->sCell.x == (sCorner.x >> PATTERN_SHIFT)) && (psProp->sCell.y == (sCorner.y >> PATTERN_SHIFT)))
		{
			return false;
		}
	}
	return mcFloor.CanPut(uiProp, uiTurn, sCorner);
}


//////////////////////////////////////////////////////////////////////////
//
// Every door from the first of them, and every thing that's used, now that
// something's been put within a rectangle.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsAllReached(SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	SInt32Vec2	sFrom;
	size		ui;

	if (!mcFloor.FindStart(&sFrom, false))
	{
		return false;
	}
	mcFloor.ReachPast(sFrom, sCorner, sSize);
	for (ui = 0; ui < mcFloor.NumDoors(); ui++)
	{
		if (!mcFloor.IsReached(mcFloor.GetDoor(ui)))
		{
			return false;
		}
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		if (masThings.Get(ui)->bUsed && !IsThingReached(masThings.Get(ui)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can stand right up against it, on a side it's used from.  A counter that's served from has to be got
// behind as well, and a pod's front is clear from one end to the other.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsThingReached(SFurnished* psThing)
{
	int32	iSide;

	if (IsWorkedFromBehind(psThing->uiProp) && (psThing->uiProp != PR_BarberChair) && (psThing->uiProp != PR_SurgicalChair))	//Whoever's in a chair can be seen to from its side.
	{
		return IsSideReached(psThing, 0) && IsSideReached(psThing, 2);
	}
	if (psThing->uiProp == PR_SleepingPods)
	{
		return IsSideReached(psThing, 0, true);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((iSide == 2) || ((iSide != 0) && IsUsedInFront(psThing->uiThing) && ((mcFloor.GetRoom()->uiKind != RK_Bank) || (psThing->uiThing != PR_SwivelChair))))		//It's up against a desk there.
		{
			continue;	//Its back.
		}
		if (IsSideReached(psThing, iSide))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's so many quarter turns from its front: somewhere along it, or everywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsSideReached(SFurnished* psThing, int32 iSide, bool bAllAlong)
{
	SFurnished	sThing;
	int32		iAlong;
	int32		iHalf;

	sThing = *psThing;
	sThing.uiTurn = (uint8)((psThing->uiTurn + iSide) & 3);
	iHalf = GetAlongOf(sThing.sSize, !IsAlongX(sThing.uiTurn)) / 2 - (bAllAlong ? 1 : 0);	//Whoever stands there takes up a fine cell on each side.
	for (iAlong = -iHalf; iAlong <= iHalf; iAlong++)
	{
		if (mcFloor.IsReached(GetInFront(&sThing, SInt32Vec2(1, 1), 1, iAlong)) != bAllAlong)
		{
			return !bAllAlong;
		}
	}
	return bAllAlong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a whole wall is on a side of a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsWallAt(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eSide);
	return IsStripFilled(x, y, eSide) || (!mcFloor.IsInRoom(x + sStep.x, y + sStep.y) && (mpcRooms->GetWall(x, y, mcFloor.GetRoom()->uiStorey, eSide) == ROOM_WALL_WHOLE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the wall there is a cell's bars, on whichever side of it they are: nothing can hang on them.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsBarsAt(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eSide);
	return (mcFloor.GetSideKind(x, y, eSide) == FK_CellBars) || (mcFloor.GetSideKind(x + sStep.x, y + sStep.y, GetOppositeSide(eSide)) == FK_CellBars);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the floor, so that only the wall holds it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsHungUp(uint16 uiProp) { return mpcGrid->GetPropTable()->Get(uiProp)->iHomeHeight > PROP_FOOT; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a wall without a door is in the game cell itself, along a side.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsStripFilled(int32 x, int32 y, ECitySide eSide)
{
	uint16	uiKind;

	uiKind = mcFloor.GetSideKind(x, y, eSide);
	return (uiKind != FK_Air) && !IsDoorKind(uiKind);
}

