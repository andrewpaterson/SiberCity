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
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CityFounding.h"
#include "CityBehaviour.h"
#include "HomeTables.h"
#include "PersonClothes.h"
#include "ServiceHours.h"
#include "ShopTables.h"
#include "CityUnits.h"


#define STANDERS_TICKS			8		//Between looks for those who stand about.
#define QUEUE_APART				2		//Fine cells between one in a queue and the next.
#define PEOPLE_CARRY			3
#define PLACE_LISTS				4096	//That what's left lying is shared out among.
#define WAY_ROUND(FAR)			((FAR) * 5 / 4)	//Straight there, and the ways round and waiting to cross.
#define WAY_ROUND_INDOORS(FAR)	((FAR) * 5 / 4)	//The ways round there, and the others who are about.
#define FAR_MOST				60000
#define WAY_WAITING(FAR)		((FAR) * 9 / 8)	//The way itself, and waiting to cross.
#define WAY_LONGEST				64
#define WAY_LEARNT_FROM			20		//Minutes.  Nothing's learnt from less of a walk.
#define ROUND_NEAR				40		//Fine cells from their desk that those who work at one go to see to something.
#define BEAT_FAR				28		//Game cells from their station, each way, that constables go.
#define BEAT_TRIES				24
#define IN_BED_STEP				3		//Of PTA_LieInWard.
#define AT_WORK_FAR				20		//Minutes from their post that someone's still at work.
#define AID_FAR					2		//Fine cells from somebody who lies there that whoever sees to them is,
#define STAND_BY_FAR				4		//and whoever only stands by them.
#define WANTS_EACH				16		//Of those who take a turn, how many a thread sees to at a time.
#define ORNAMENTS_AT		(4 * 60)	//When a family's people bring their boss what they've stolen.
#define NOT_AT_IT		2		//Steps before someone's at what they came for.
#define WAITING_TICKS			20		//Between looks at who's behind others: a second.
#define SOUGHT_SPARE		45		//Minutes until they're due somewhere, or nobody goes to be with them.
#define ALONE_YOUNGER		9						//Years: a child who's younger keeps off by themselves.


//////////////////////////////////////////////////////////////////////////
//
// The people that pcPlan has, on a Monday at uiMinute, each where they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Init(const SCityParts* psParts, CPeoplePlan* pcPlan, uint16 uiMinute)
{
	Ptr<CItemStore>			pItems;
	Ptr<COfferTable>		pOffers;
	Ptr<CBehaviourStepper>	pStepper;
	CCityFounding			cFounding;
	uint16					uiPeople;

	uiPeople = (uint16)pcPlan->NumPeople();
	pItems = OPMalloc<CItemStore>(uiPeople, PEOPLE_CARRY, PLACE_LISTS);
	pOffers = OPMalloc<COfferTable>(uiPeople, (uint16)psParts->pcHomes->NumAreas());
	pStepper = OPMalloc<CBehaviourStepper>();

	PreInit();
	CPersonWorld::Init(uiPeople, psParts->pcCity->GetSeed(), (uint16)psParts->pcHomes->NumDwellings(), pItems, pOffers);
	mpStepper = pStepper;
	InitUnsaved();
	masRecords.Init();
	masHolders.Init();
	mbFromHome = false;
	miRideMost = -1;
	mbRunningUp = false;
	SetParts(psParts);
	msParts.pcHomes->AddOffers(&mpOffers);
	cFounding.Make(this, pcPlan, uiMinute);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SPersonRecord::Init(uint32 uiNewGiven, uint16 uiNewNamed, const SPersonWear* psWear)
{
	memset(this, 0, sizeof(SPersonRecord));		//What's between them is saved too.
	uiGiven = uiNewGiven;
	uiBed = HOME_SPOTS_NONE;
	uiNamed = uiNewNamed;
	uiLonger = WAY_AS_RECKONED;
	sWear = *psWear;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SPersonNow::Init(void)
{
	sMood.Init();
	sJam.Init();
	sCompany.Init();
	sOnlooker.Init();
	sTalk.Init();
	sInvite.Init();
	sAppointment.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::NewTopics(void)
{
	NewTopic<CCityHurt>(PTO_Hurt);
	NewTopic<CCityPrison>(PTO_Prison);
	NewTopic<CCityGangs>(PTO_Gangs);
	NewTopic<CCityFeuds>(PTO_Feuds);
	NewTopic<CCityGrief>(PTO_Grief);
	NewTopic<CCityLosing>(PTO_Losing);
	NewTopic<CCityWork>(PTO_Work);
	NewTopic<CCityCases>(PTO_Cases);
	NewTopic<CCityCrimes>(PTO_Crimes);
	NewTopic<CCityBurglaries>(PTO_Burglaries);
	NewTopic<CCityJobs>(PTO_Jobs);
	NewTopic<CCityWeapons>(PTO_Weapons);
	NewTopic<CCityBelongings>(PTO_Belongings);
	NewTopic<CCityEstate>(PTO_Estate);
	CPersonWorld::NewTopics();
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't saved, but for mcLayers, that saves itself.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::InitUnsaved(void)
{
	mcWalkers.Init();
	mcStanding.Init();
	mcOutsiders.Init();
	mcTroubles.Init();
	mcFights.Init();
	mcShown.Init();
	masNow.Init();
	muiTicks = 0;
	muiMinuteAt = 0;
	mcLayers.Init();
	mcRoomsNow.Init(this);
	mcRoomAir.Init(this);
	mauiArrived.Init();
	mcFoodOrders.Init(this);
	mcShops.Init(this);
	mcRounds.Init(this);
	mcBusinesses.Init(this);
	mcWaiting.Init(this);
	mcGaits.Init(this);
	mcMoods.Init(this);
	mcTalks.Init(this);
	mcTogether.Init(this);
	mcOnlookers.Init(this);
	mcInvites.Init(this);
	mcAppointments.Init(this);
	mcBroken.Init(this);
	mcStolenCars.Init(this);
	mcFamilies.Init(this);
	mcProtection.Init(this);
	mcShots.Init(this);
	mcThings.Init();
	mcVehicles.Init();
	mcDrives.Init();
	mcCrews.Init();
	mcStaff.Init();
	mcVisitors.Init();
	mcRegulars.Init();
	mcBuskers.Init();
	mcGivenLifts.Init(this);
	mcCodes.Init();
	mcOwners.Init();
	mcMoney.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Class(void)
{
	CPersonWorld::Class();

	U_Unknown(SCityParts, msParts);
	U_Unknown(CCityWalkers, mcWalkers);
	U_Unknown(CStandingPlaces, mcStanding);
	U_Unknown(COutsiderWork, mcOutsiders);
	U_Unknown(CCityTroubles, mcTroubles);
	U_Unknown(CCityFights, mcFights);
	U_Unknown(CPeopleShown, mcShown);
	U_Unknown(CArrayTemplate<SPersonNow>, masNow);
	U_UInt32(muiTicks);
	U_UInt32(muiMinuteAt);
	U_Unknown(CCityLayers, mcLayers);
	U_Unknown(CRoomsNow, mcRoomsNow);
	U_Unknown(CCityRoomAir, mcRoomAir);
	U_Unknown(CArrayTemplate<SPersonRecord>, masRecords);
	U_Unknown(CArrayTemplate<SHomeHolders>, masHolders);
	U_Bool(mbFromHome);
	U_Int32(miRideMost);
	U_Unknown(CArrayTemplate<uint16>, mauiArrived);
	U_Unknown(CCityFoodOrders, mcFoodOrders);
	U_Unknown(CCityShops, mcShops);
	U_Unknown(CCityRounds, mcRounds);
	U_Unknown(CCityBusinesses, mcBusinesses);
	U_Unknown(CCityWaiting, mcWaiting);
	U_Unknown(CCityGaits, mcGaits);
	U_Unknown(CCityMoods, mcMoods);
	U_Unknown(CCityTalks, mcTalks);
	U_Unknown(CCityTogether, mcTogether);
	U_Unknown(CCityOnlookers, mcOnlookers);
	U_Unknown(CCityInvites, mcInvites);
	U_Unknown(CCityAppointments, mcAppointments);
	U_Unknown(CBrokenThings, mcBroken);
	U_Unknown(CStolenCars, mcStolenCars);
	U_Unknown(CCityFamilies, mcFamilies);
	U_Unknown(CCityProtection, mcProtection);
	U_Unknown(CCityShots, mcShots);
	U_Unknown(CHomeThings, mcThings);
	U_Unknown(COwnedVehicles, mcVehicles);
	U_Unknown(CGivenLifts, mcGivenLifts);
	U_Unknown(CDoorCodes, mcCodes);
	U_Unknown(CCityOwners, mcOwners);
	U_Unknown(CCityMoney, mcMoney);
	M_Pointer(mpStepper);
	U_Bool(mbRunningUp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Free(void)
{
	mcMoney.Kill();
	mcOwners.Kill();
	mcCodes.Kill();
	mcGivenLifts.Kill();
	mcBuskers.Kill();
	mcRegulars.Kill();
	mcVisitors.Kill();
	mcStaff.Kill();
	mcCrews.Kill();
	mcDrives.Kill();
	mcVehicles.Kill();
	mcThings.Kill();
	mcBroken.Kill();
	mcTogether.Kill();
	mcTalks.Kill();
	mcMoods.Kill();
	mcBusinesses.Kill();
	mcRounds.Kill();
	mcShops.Kill();
	mcStolenCars.Kill();
	mcProtection.Kill();
	mcFamilies.Kill();
	mcShots.Kill();
	mcFoodOrders.Kill();
	mauiArrived.Kill();
	masHolders.Kill();
	masRecords.Kill();
	mcRoomAir.Kill();
	mcRoomsNow.Kill();
	mcLayers.Kill();
	masNow.Kill();
	mcShown.Kill();
	mcFights.Kill();
	mcTroubles.Kill();
	mcOutsiders.Kill();
	mcStanding.Kill();
	mcWalkers.Kill();
	CPersonWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Not whoever's on their way: they set off again from where they were a moment before.  What they were driving is parked where it was going.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CPersonWorld::Save(pcFile));
	ReturnOnFalse(masRecords.Write(pcFile));
	ReturnOnFalse(masHolders.Write(pcFile));
	ReturnOnFalse(mcVehicles.Write(pcFile));
	ReturnOnFalse(mcCodes.Write(pcFile));
	ReturnOnFalse(mcOwners.Write(pcFile));
	ReturnOnFalse(mcMoney.Write(pcFile));
	ReturnOnFalse(mcBroken.Write(pcFile));
	ReturnOnFalse(mcStolenCars.Write(pcFile));
	ReturnOnFalse(mcFamilies.Write(pcFile));
	ReturnOnFalse(mcProtection.Write(pcFile));
	ReturnOnFalse(mcShots.Write(pcFile));
	ReturnOnFalse(mcRoomAir.Write(pcFile));
	ReturnOnFalse(mcCrews.Write(pcFile));
	ReturnOnFalse(mcVisitors.Write(pcFile));
	ReturnOnFalse(mcRegulars.Write(pcFile));
	ReturnOnFalse(mcFoodOrders.Write(pcFile));
	return mcLayers.Save(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// It wants its city before anything else (GoOn).
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Load(CObjectReader* pcFile)
{
	InitUnsaved();
	ReturnOnFalse(CPersonWorld::Load(pcFile));
	ReturnOnFalse(masRecords.Read(pcFile));
	ReturnOnFalse(masHolders.Read(pcFile));
	ReturnOnFalse(mcVehicles.Read(pcFile));
	ReturnOnFalse(mcCodes.Read(pcFile));
	ReturnOnFalse(mcOwners.Read(pcFile));
	ReturnOnFalse(mcMoney.Read(pcFile));
	ReturnOnFalse(mcBroken.Read(pcFile));
	ReturnOnFalse(mcStolenCars.Read(pcFile));
	ReturnOnFalse(mcFamilies.Read(pcFile));
	ReturnOnFalse(mcProtection.Read(pcFile));
	ReturnOnFalse(mcShots.Read(pcFile));
	ReturnOnFalse(mcRoomAir.Read(pcFile));
	ReturnOnFalse(mcCrews.Read(pcFile));
	ReturnOnFalse(mcVisitors.Read(pcFile));
	ReturnOnFalse(mcRegulars.Read(pcFile));
	ReturnOnFalse(mcFoodOrders.Read(pcFile));
	return mcLayers.Load(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// From where it was when it was saved, in the same city.  Those who were on their way start again from where they'd got to.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::GoOn(const SCityParts* psParts)
{
	Ptr<COfferTable>	pOffers;

	//The homes may have been made anew, and don't know the offers' numbers until they've added them.
	pOffers = OPMalloc<COfferTable>(NumWhos(), (uint16)psParts->pcHomes->NumAreas());
	psParts->pcHomes->AddOffers(&pOffers);
	SetParts(psParts);
	GetBelongings()->FindShelves();
	mcBusinesses.FindBoards();
	mcRounds.ForgetBrought();
	GetBelongings()->Show();
	mcShops.FindOpen();
	mcVisitors.GoOn();
	StartWalks();
	mcRoomsNow.Count(muiTicks - BLINDS_DOWN);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetParts(const SCityParts* psParts)
{
	uint16	uiWho;

	msParts = *psParts;
	mcLayers.Make(msParts.pcCity);
	mcRoomsNow.Make(msParts.pcCity->GetRooms()->NumRooms());
	mcRoomAir.Make();
	mcShops.Make();
	mcWalkers.Make(msParts.pcPaths, msParts.pcWays, msParts.pcRoutes, msParts.pcTraffic, NumWhos(), muiSeed, msParts.pcThreads);
	mcOutsiders.Make(msParts.pcCity->GetGrid());
	mcStanding.Make(msParts.pcHomes, msParts.pcWays, msParts.pcPaths, msParts.pcTraffic, NumWhos());
	mcTroubles.Make(msParts.pcWays, msParts.pcPaths);
	mcFights.Make(msParts.pcWays, msParts.pcPaths, msParts.pcTraffic, &mcStanding, muiSeed);
	mcShown.Make(this);
	mcThings.Make(msParts.pcCity, msParts.pcHomes);
	mcCodes.FindOuter(msParts.pcCity->GetRooms(), msParts.pcWays);
	mcOwners.SetCity(msParts.pcCity, msParts.pcHomes);
	mcVehicles.SetGrid(msParts.pcCity->GetGrid(), ((msParts.pcTraffic != NULL) && (msParts.pcTraffic->NumTrips() > 0)) ? msParts.pcTraffic->GetDriveWays() : NULL);
	mcVehicles.FindDealers(msParts.pcHomes);
	mcDrives.Make(this, &mcVehicles, msParts.pcTraffic);
	mcCrews.Make(this, &msParts);
	mcVisitors.Make(this, (msParts.pcRoutes != NULL) ? msParts.pcRoutes->GetRides() : NULL);
	mcGivenLifts.Make();
	mcWalkers.SetDrives(&mcDrives);
	masNow.ReInit();
	masNow.AddNum(NumWhos());
	mcTogether.Make();
	mcOnlookers.TellPaths();
	mcMoods.Make();
	mcTalks.Make();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		GetPersonNow(uiWho)->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's work it is to drive it in one of its VEHICLE_SHIFTS, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetCrewOf(uint16 uiVehicle, int32 iShift)
{
	uint16	uiPost;

	uiPost = mcVehicles.Get(uiVehicle)->auiPosts[iShift];
	return (uiPost != BEHAVIOUR_NONE) ? GetWork()->Get(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SCityParts* CCityBehaviour::GetParts(void) { return &msParts; }
uint16 CCityBehaviour::GetNamed(uint16 uiWho) { return masRecords.Get(uiWho)->uiNamed; }
CCityHurt* CCityBehaviour::GetHurt(void) { return (CCityHurt*)mapcTopics[PTO_Hurt]; }
CCityPrison* CCityBehaviour::GetPrison(void) { return (CCityPrison*)mapcTopics[PTO_Prison]; }
CCityGangs* CCityBehaviour::GetGangs(void) { return (CCityGangs*)mapcTopics[PTO_Gangs]; }
CCityFeuds* CCityBehaviour::GetFeuds(void) { return (CCityFeuds*)mapcTopics[PTO_Feuds]; }
CCityGrief* CCityBehaviour::GetGrief(void) { return (CCityGrief*)mapcTopics[PTO_Grief]; }
CCityLosing* CCityBehaviour::GetLosing(void) { return (CCityLosing*)mapcTopics[PTO_Losing]; }
CCityWork* CCityBehaviour::GetWork(void) { return (CCityWork*)mapcTopics[PTO_Work]; }
CCityCases* CCityBehaviour::GetCases(void) { return (CCityCases*)mapcTopics[PTO_Cases]; }
CCityCrimes* CCityBehaviour::GetCrimes(void) { return (CCityCrimes*)mapcTopics[PTO_Crimes]; }
CCityBurglaries* CCityBehaviour::GetBurglaries(void) { return (CCityBurglaries*)mapcTopics[PTO_Burglaries]; }
CCityJobs* CCityBehaviour::GetJobs(void) { return (CCityJobs*)mapcTopics[PTO_Jobs]; }
CCityWeapons* CCityBehaviour::GetWeapons(void) { return (CCityWeapons*)mapcTopics[PTO_Weapons]; }
CCityBelongings* CCityBehaviour::GetBelongings(void) { return (CCityBelongings*)mapcTopics[PTO_Belongings]; }
CHomeThings* CCityBehaviour::GetHomeThings(void) { return &mcThings; }
COwnedVehicles* CCityBehaviour::GetVehicles(void) { return &mcVehicles; }
CCityDrives* CCityBehaviour::GetDrives(void) { return &mcDrives; }
CBusCrews* CCityBehaviour::GetCrews(void) { return &mcCrews; }
CStationStaff* CCityBehaviour::GetStaff(void) { return &mcStaff; }
CCityVisitors* CCityBehaviour::GetVisitors(void) { return &mcVisitors; }
CCityRegulars* CCityBehaviour::GetRegulars(void) { return &mcRegulars; }
CStationBuskers* CCityBehaviour::GetBuskers(void) { return &mcBuskers; }
SPersonRecord* CCityBehaviour::GetRecord(uint16 uiWho) { return masRecords.Get(uiWho); }
SPersonNow* CCityBehaviour::GetPersonNow(uint16 uiWho) { return masNow.Get(uiWho); }
CCityEstate* CCityBehaviour::GetEstate(void) { return (CCityEstate*)mapcTopics[PTO_Estate]; }
CCityWalkers* CCityBehaviour::GetWalkers(void) { return &mcWalkers; }
CWindowsNow* CCityBehaviour::GetWindows(void) { return mcRoomAir.GetWindows(); }
CFansNow* CCityBehaviour::GetFans(void) { return mcRoomAir.GetFans(); }
CRoomAir* CCityBehaviour::GetAir(void) { return mcRoomAir.GetAir(); }
CRoomHeats* CCityBehaviour::GetHeats(void) { return mcRoomAir.GetHeats(); }
CStandingPlaces* CCityBehaviour::GetStanding(void) { return &mcStanding; }
CPeopleShown* CCityBehaviour::GetPeopleShown(void) { return &mcShown; }
COutsiderWork* CCityBehaviour::GetOutsiders(void) { return &mcOutsiders; }
CCityLayers* CCityBehaviour::GetLayers(void) { return &mcLayers; }
CCityShots* CCityBehaviour::GetShots(void) { return &mcShots; }
CCityShops* CCityBehaviour::GetShops(void) { return &mcShops; }
CCityRounds* CCityBehaviour::GetRounds(void) { return &mcRounds; }
CCityBusinesses* CCityBehaviour::GetBusinesses(void) { return &mcBusinesses; }
CCityWaiting* CCityBehaviour::GetWaiting(void) { return &mcWaiting; }
CCityGaits* CCityBehaviour::GetGaits(void) { return &mcGaits; }
CCityMoods* CCityBehaviour::GetMoods(void) { return &mcMoods; }
CCityTalks* CCityBehaviour::GetTalks(void) { return &mcTalks; }
CCityTogether* CCityBehaviour::GetTogether(void) { return &mcTogether; }
CCityOnlookers* CCityBehaviour::GetOnlookers(void) { return &mcOnlookers; }
CCityInvites* CCityBehaviour::GetInvites(void) { return &mcInvites; }
CCityAppointments* CCityBehaviour::GetAppointments(void) { return &mcAppointments; }
CBrokenThings* CCityBehaviour::GetBrokenThings(void) { return &mcBroken; }
CRoomsNow* CCityBehaviour::GetRoomsNow(void) { return &mcRoomsNow; }
CCityRoomAir* CCityBehaviour::GetRoomAir(void) { return &mcRoomAir; }
CCityFamilies* CCityBehaviour::GetFamilies(void) { return &mcFamilies; }
CCityFoodOrders* CCityBehaviour::GetFoodOrders(void) { return &mcFoodOrders; }
CStolenCars* CCityBehaviour::GetStolenCars(void) { return &mcStolenCars; }
CGivenLifts* CCityBehaviour::GetGivenLifts(void) { return &mcGivenLifts; }
CCityProtection* CCityBehaviour::GetProtection(void) { return &mcProtection; }
SPersonWear* CCityBehaviour::GetLook(uint16 uiWho) { return &masRecords.Get(uiWho)->sWear; }
uint32 CCityBehaviour::GetBed(uint16 uiWho) { return masRecords.Get(uiWho)->uiBed; }
uint32 CCityBehaviour::GetTicks(void) { return muiTicks; }
bool CCityBehaviour::IsRunningUp(void) { return mbRunningUp; }
uint32 CCityBehaviour::GetTicksInMinute(void) { return muiTicks - muiMinuteAt; }
SHomeHolders* CCityBehaviour::GetHolders(uint16 uiDwelling) { return masHolders.Get(uiDwelling); }
//////////////////////////////////////////////////////////////////////////
//
// What's asked of the city's parts, and of what people are at, from everywhere here.  The task of somebody who's free is BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
SRoomSpot* CCityBehaviour::GetSpot(uint32 uiSpot) { return msParts.pcHomes->GetSpot(uiSpot); }
SHomeArea* CCityBehaviour::GetArea(size uiArea) { return msParts.pcHomes->GetArea(uiArea); }
SCityLot* CCityBehaviour::GetLot(size uiLot) { return msParts.pcCity->GetRecords()->GetLot(uiLot); }
uint16 CCityBehaviour::GetRoomAt(SPlace sPlace) { return msParts.pcWays->GetRoomAt(sPlace); }
uint16 CCityBehaviour::GetTaskOf(uint16 uiWho) { return mcSteps.Get(uiWho)->sWant.uiTask; }


//////////////////////////////////////////////////////////////////////////
//
// The area of somebody's home: everybody has a household, and that has one.  Whoever's only visiting has one that's nowhere.
//
//////////////////////////////////////////////////////////////////////////
SHomeArea* CCityBehaviour::GetHomeArea(uint16 uiWho)
{
	static SHomeArea	sNowhere = { HOME_SPOTS_NONE, 0, CITY_NONE, CITY_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE, 0, HA_Dwelling, HK_None, 0, 0, false };

	return (GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) ? GetArea(GetCreature(uiWho)->uiHome) : &sNowhere;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose each bed is.  Two who are together have one that's for two, if there is one.  A baby has a cot, or a bed that's left over if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShareBeds(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	uint32		ui;
	uint32		uiSpare;
	uint16		uiWho;
	uint8		uiMember;
	uint8		uiAge;
	uint8		uiPass;
	bool		bBig;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psArea = GetArea(psHousehold->uiDwelling);
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		masRecords.Get(uiWho)->uiBed = HOME_SPOTS_NONE;
	}
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		psSpot = GetSpot(ui);
		if ((psSpot->uiTask == PTA_GoToBed) || (psSpot->uiTask == PTA_PlayOnFloor))
		{
			mpOffers->Get(psSpot->uiOffer)->uiRole = HOME_NOBODYS;
		}
	}
	for (uiPass = 0; uiPass < 3; uiPass++)
	{
		//Those two, then each in a bed of their own, and then whoever's left where there's a place.
		uiMember = 0;
		uiWho = psHousehold->uiFirst;
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = GetSpot(ui);
			bBig = (psSpot->uiProp == PR_DoubleBed) || (psSpot->uiProp == PR_BigBed);
			if ((psSpot->uiTask != PTA_GoToBed) || (mpOffers->Get(psSpot->uiOffer)->uiRole != HOME_NOBODYS) || ((uiPass == 0) && !bBig) || ((uiPass == 1) && bBig && (psSpot->uiPlace > 0)))
			{
				continue;
			}
			while ((uiWho != BEHAVIOUR_NONE) && ((GetBed(uiWho) != HOME_SPOTS_NONE) || (GetCreature(uiWho)->uiAge == CAG_Baby) || ((uiPass == 0) && !HasPartnerHere(uiWho))))
			{
				uiWho = mpHouseholds->GetNext(uiWho);
				uiMember++;
			}
			if (uiWho == BEHAVIOUR_NONE)
			{
				break;
			}
			masRecords.Get(uiWho)->uiBed = ui;
			mpOffers->Get(psSpot->uiOffer)->uiRole = (uint8)(uiMember + 1);
		}
	}
	uiMember = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		uiMember++;
		uiSpare = HOME_SPOTS_NONE;
		uiAge = GetCreature(uiWho)->uiAge;
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = GetSpot(ui);
			if ((uiAge == CAG_Baby) && (psSpot->uiProp == PR_Cot))
			{
				masRecords.Get(uiWho)->uiBed = ui;
			}
			else if ((uiAge == CAG_Child) && (psSpot->uiTask == PTA_PlayOnFloor))
			{
				mpOffers->Get(psSpot->uiOffer)->uiRole = 0;		//Any child of theirs.
			}
			else if ((uiSpare == HOME_SPOTS_NONE) && (psSpot->uiTask == PTA_GoToBed) && (mpOffers->Get(psSpot->uiOffer)->uiRole == HOME_NOBODYS))
			{
				uiSpare = ui;
			}
		}
		if ((uiAge == CAG_Baby) && (GetBed(uiWho) == HOME_SPOTS_NONE) && (uiSpare != HOME_SPOTS_NONE))
		{
			masRecords.Get(uiWho)->uiBed = uiSpare;
			mpOffers->Get(GetSpot(uiSpare)->uiOffer)->uiRole = uiMember;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A household has come to live in a home, or is made there: its beds are shared out, and what's theirs is kept there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Settle(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SCreature*	psCreature;
	SPlace		sPlace;
	uint32		uiBed;
	uint32		uiSpot;
	uint32		uiWardrobe;
	uint32		uiAny;
	uint16		uiWho;
	uint8		uiMember;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psHousehold->uiLarder = masHolders.Get(psHousehold->uiDwelling)->uiLarder;
	psHousehold->uiBin = masHolders.Get(psHousehold->uiDwelling)->uiBin;
	ShareBeds(uiHousehold);
	GetBelongings()->Changed(uiHousehold);
	if (!IsSleepersKind(GetArea(psHousehold->uiDwelling)->uiKind))
	{
		mcCodes.Change(GetArea(psHousehold->uiDwelling)->uiHome);		//Whoever lived there or was told it before doesn't know it any more.
	}
	uiMember = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		psCreature = GetCreature(uiWho);
		uiBed = GetBed(uiWho);
		uiSpot = msParts.pcHomes->FindFloorSpot(psHousehold->uiDwelling, uiMember);
		uiMember++;
		uiSpot = ((uiSpot == HOME_SPOTS_NONE) || (psCreature->uiAge == CAG_Baby)) ? uiBed : uiSpot;
		uiSpot = (uiSpot == HOME_SPOTS_NONE) ? GetArea(psHousehold->uiDwelling)->uiFirstSpot : uiSpot;
		psCreature->sHome = GetSpot(uiSpot)->sPlace;
		if (GetPerson(uiWho)->uiWardrobe != ITEM_NONE)
		{
			//In the room they sleep in, if there's a wardrobe there.
			sPlace = GetSpot((uiBed != HOME_SPOTS_NONE) ? uiBed : uiSpot)->sPlace;
			uiAny = msParts.pcHomes->FindSpot(psHousehold->uiDwelling, PAT_Wardrobe);
			uiWardrobe = uiAny;
			while ((uiWardrobe != HOME_SPOTS_NONE) && (uiBed != HOME_SPOTS_NONE) && (GetSpot(uiWardrobe)->uiRoom != GetSpot(uiBed)->uiRoom))
			{
				uiWardrobe = msParts.pcHomes->FindSpot(psHousehold->uiDwelling, PAT_Wardrobe, uiWardrobe);
			}
			uiWardrobe = (uiWardrobe == HOME_SPOTS_NONE) ? uiAny : uiWardrobe;
			mpItems->GetHolder(GetPerson(uiWho)->uiWardrobe)->sPlace = (uiWardrobe != HOME_SPOTS_NONE) ? GetSpot(uiWardrobe)->sPlace : sPlace;
		}
	}
	mpItems->GetHolder(psHousehold->uiThings)->sPlace = GetCreature(psHousehold->uiFirst)->sHome;
}


//////////////////////////////////////////////////////////////////////////
//
// The street by the door of someone's home, or by where they are if they've none here.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetHomeCell(uint16 uiWho)
{
	SCityHome*	psHome;
	uint16		uiDoor;

	if (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return msParts.pcWays->GetStreetCell(GetPlace(uiWho));
	}
	psHome = msParts.pcCity->GetRooms()->GetHome(GetHomeArea(uiWho)->uiHome);
	uiDoor = msParts.pcWays->GetRoomWay(psHome->uiFirstRoom)->uiDoor;
	return (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : GetDwellingCell(GetCreature(uiWho)->uiHome);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLotOfPost(uint16 uiPost)
{
	uint32	uiSpot;

	uiSpot = GetWork()->GetSpotOf(uiPost);
	if ((uiSpot != HOME_SPOTS_NONE) && (GetSpot(uiSpot)->uiRoom == CITY_NONE) && (GetWork()->Get(uiPost)->uiWorkplace != POST_NO_WORKPLACE))
	{
		return GetArea(GetWork()->Get(uiPost)->uiWorkplace)->uiLot;
	}
	if ((uiSpot != HOME_SPOTS_NONE) && (GetSpot(uiSpot)->uiRoom != CITY_NONE))
	{
		return msParts.pcCity->GetRooms()->GetRoom(GetSpot(uiSpot)->uiRoom)->uiLot;
	}
	return FindLotInside(msParts.pcCity->GetRecords()->GetLots(), GetWork()->Get(uiPost)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE for whoever has none, and for a school.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLotOfJob(uint16 uiWho) { return GetWork()->IsJob(uiWho) ? GetLotOfPost(GetPerson(uiWho)->uiPost) : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// What whoever has a post does there, NULL if it's somewhere that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* CCityBehaviour::GetWorkOf(uint16 uiPost)
{
	uint32	uiSpot;
	uint8	uiKind;

	if (GetWork()->Get(uiPost)->uiTask == PTA_DriveBus)
	{
		return GetWorkKind(FindDriverKind(HK_Depot, VK_Bus));
	}
	if (IsStationTask(GetWork()->Get(uiPost)->uiTask))
	{
		return GetWorkKind(FindWorkKindOf(GetWork()->Get(uiPost)->uiTask));
	}
	if (IsDriverTask(GetWork()->Get(uiPost)->uiTask))
	{
		uiKind = (GetWork()->Get(uiPost)->uiWorkplace != BEHAVIOUR_NONE) ? GetArea(GetWork()->Get(uiPost)->uiWorkplace)->uiKind : (uint8)HK_None;
		return GetWorkKind(FindDriverKind(uiKind, mcVehicles.Get(mcVehicles.GetOfPost(uiPost))->uiKind));
	}
	if (GetWork()->Get(uiPost)->uiTask == PTA_StandReady)
	{
		return GetWorkKind((GetWork()->Get(uiPost)->uiDress == PDR_Enforcer) ? FindWorkKindIn(PDR_Enforcer) : FindWorkKind(RK_None, HK_None, PR_MedicBag));
	}
	uiSpot = GetWork()->GetSpotOf(uiPost);
	uiKind = (uiSpot != HOME_SPOTS_NONE) ? msParts.pcHomes->GetWorkKindOf(uiSpot) : (uint8)WORK_KIND_NONE;
	return (uiKind != WORK_KIND_NONE) ? GetWorkKind(uiKind) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever stays where they are has that place first, or somebody who was there before the city was saved might be put somewhere
// else.  Whoever's going from one building to another is found somewhere on the way, once there are buses for them to be in.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::StartWalks(void)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!IsGoing(uiWho))
		{
			mcStanding.Take(uiWho, GetPlace(uiWho));
			mcStanding.Settle(uiWho, STAND_APART);
		}
	}
	mcCrews.Start();
	mcStaff.Make(this, (msParts.pcRoutes != NULL) ? msParts.pcRoutes->GetRides() : NULL);
	mcBuskers.Make(this, (msParts.pcRoutes != NULL) ? msParts.pcRoutes->GetRides() : NULL);
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (IsGoing(uiWho))
		{
			PickUpWalk(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Has them walk where they're going, from as far on as they'd be by now.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PickUpWalk(uint16 uiWho)
{
	Follow(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		mcWalkers.Advance(uiWho, GetMinutesAt(uiWho) * TICKS_IN_MINUTE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's getting about in a building that has come to be watched, and was only taking the time it would, is seen to
// walk the rest of the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindGoing(void)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!mcWalkers.IsWalking(uiWho) && IsGoing(uiWho) && (mcWalkers.IsShown(GetPlace(uiWho)) || mcWalkers.IsShown(mcSteps.Get(uiWho)->sPlace)))
		{
			PickUpWalk(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's being watched: every game cell that's no further than iFar from sMiddle, each way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetShown(SInt32Vec2 sMiddle, int32 iFar)
{
	if (mcWalkers.SetShown(sMiddle, iFar))
	{
		mcShown.FindLying();
		FindGoing();
	}
}


//////////////////////////////////////////////////////////////////////////
// The city goes on with its people, but for what's only counted while they're run up to when it begins.
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::NextMinute(void)
{
	if ((muiDay % DAYS_IN_WEEK == DAYS_IN_WEEK - 1) && (muiMinute == MINUTES_IN_DAY - 1))
	{
		SetRents();		//They're paid the day after.
	}
	CPersonWorld::NextMinute();
	LendCars();
	StockShops();
	if (muiMinute == ORNAMENTS_AT)
	{
		BringOrnaments();
	}
	if (muiMinute % 60 == 0)
	{
		ClearRoads();
	}
	mcStolenCars.NextMinute();
	mcShots.NextMinute();
	mcProtection.NextMinute();
	GetFeuds()->PassFates();
	GetWork()->PassEmpty();
	if ((muiDay % DAYS_IN_WEEK == 0) && (muiMinute == 0))
	{
		mcBusinesses.PassAdvertising();
		mcMoney.PassWeek(this);
		mcBusinesses.Pass();
		GetWork()->PassHiring();
	}
	if (!mbRunningUp)
	{
		CountPassing();
		mcRoomsNow.Count(muiTicks);
		mcRoomAir.NextMinute();
		mcGaits.PassHaste();
		if (muiMinute % 60 == 0)
		{
			mcLayers.PassHour();
			mcOnlookers.TellPaths();
		}
	}
	GetBelongings()->Pass();
	mcBroken.NextMinute();
	mcShops.FindOpen();
	mcFoodOrders.NextMinute();
	mcAppointments.Pass();
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Tick(void)
{
	SPlace	sAt;
	uint16	uiMinute;
	uint16	uiWho;
	size	ui;

	uiMinute = muiMinute;
	mpStepper->Tick(this);
	if (uiMinute != muiMinute)
	{
		muiMinuteAt = muiTicks;
		mcShown.FindLying();
		GetHurt()->PassFalls();
	}
	if (muiTicks % STANDERS_TICKS == 0)
	{
		FindStanders();
	}
	muiTicks++;
	mcStanding.SetTick(muiTicks);
	mcShots.Tick();
	PassFightsSeen();
	mcGivenLifts.NextMinute();
	PassChildren();
	mcDrives.Tick();
	mcCrews.Tick();
	mcStaff.Tick();
	mcVisitors.Tick();
	mcBuskers.Tick();
	mcWalkers.Tick(&mauiArrived);
	mcStolenCars.Tick();
	mcRoomAir.Tick();
	PayFares();
	for (ui = 0; ui < mauiArrived.NumElements(); ui++)
	{
		uiWho = *mauiArrived.Get(ui);
		sAt = mcWalkers.Get(uiWho)->sGoal;
		if (!IsGoing(uiWho))
		{
			SetPlace(uiWho, sAt);			//Only to where they stand while they're at it.
			continue;
		}
		LearnWay(uiWho);
		mcSteps.Get(uiWho)->sPlace = sAt;
		mcSteps.Arrive(uiWho);
		TakeSeenTurn(uiWho);
	}
	PassStreet();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who walk go round whoever stands where people walk.  Somebody on a chair or in a bed isn't in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindStanders(void)
{
	SPersonShown	sShown;
	uint16			uiWho;

	mcWalkers.ClearStanders();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (mcWalkers.IsShown(GetPlace(uiWho)) && GetHurt()->IsCovered(uiWho) && (mcGivenLifts.GetCarrierOf(uiWho) == BEHAVIOUR_NONE))
		{
			mcWalkers.AddStander(uiWho, GetFeet(uiWho));
		}
		else if (!mcWalkers.IsSeen(uiWho) && mcWalkers.IsShown(GetPlace(uiWho)) && mcShown.FindShown(uiWho, &sShown) &&
			((sShown.ePose < PO_Sitting) || (sShown.ePose > PO_SittingReaching)) && ((sShown.ePose != PO_Lying) || !sShown.bOn) && !sShown.bInside && !sShown.bBaby)
		{
			mcWalkers.AddStander(uiWho, sShown.sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long the way to their post is, against what would be reckoned.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MeasureWay(uint16 uiWho)
{
	SPlace	sHome;
	SPlace	sPost;
	int32	iReckoned;
	int32	iMeasured;

	sHome = GetCreature(uiWho)->sHome;
	sPost = GetWork()->GetOf(uiWho)->sPlace;
	masRecords.Get(uiWho)->uiLonger = WAY_AS_RECKONED;
	SetRideMost(&GetWork()->GetOf(uiWho)->sHours);
	iReckoned = GetDistance(uiWho, sHome, sPost);
	SetFromHome(uiWho);
	SetRideMost(&GetWork()->GetOf(uiWho)->sHours);
	iMeasured = GetDistance(uiWho, sHome, sPost);
	EndFromHome();
	masRecords.Get(uiWho)->uiLonger = (uint8)Lesser(Greater(iMeasured * WAY_AS_RECKONED / Greater(iReckoned, 1), WAY_AS_RECKONED / 2), WAY_LONGEST);
}


//////////////////////////////////////////////////////////////////////////
//
// One who's walked to work or to school knows better how long it takes.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LearnWay(uint16 uiWho)
{
	SDoing*	psDoing;
	uint8*	puiLonger;
	uint16	uiPost;
	int32	iReckoned;
	int32	iTook;
	int32	iLonger;

	psDoing = mcSteps.Get(uiWho);
	uiPost = GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || !psDoing->sPlace.Is(GetWork()->Get(uiPost)->sPlace))
	{
		return;
	}
	puiLonger = &masRecords.Get(uiWho)->uiLonger;
	iReckoned = (int32)(uint16)(psDoing->uiEnds - psDoing->uiBegan);
	iTook = (int32)(uint16)(muiNow - psDoing->uiBegan);
	if (iReckoned < WAY_LEARNT_FROM)
	{
		return;
	}
	iLonger = Lesser(Greater(iTook * *puiLonger / iReckoned, WAY_AS_RECKONED / 2), WAY_LONGEST);
	*puiLonger = (uint8)((*puiLonger * 3 + iLonger + 2) / 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's walking is wherever they've got to.  In the middle of a road or on a stair they think of nothing but getting over
// it, and there's no getting off a bus between stops, nor out of a lift.  Whoever leaves the city chooses nothing more, but still has to be walked there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::StartTurn(uint16 uiWho)
{
	if (!IsWell(uiWho))
	{
		if (mcWalkers.IsWalking(uiWho))
		{
			if (mcWalkers.IsBetween(uiWho))
			{
				PassMinute(uiWho);
				return false;
			}
			SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
		}
		CPersonWorld::StartTurn(uiWho);
		Follow(uiWho);
		return false;
	}
	if (mcVisitors.IsOut(uiWho))
	{
		return false;
	}
	mcWaiting.PassJam(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		if (mcWalkers.IsBetween(uiWho))
		{
			PassRide(uiWho);
			PassMinute(uiWho);
			Claim(uiWho);	//Or somebody they live with sets out for the same thing.
			return false;
		}
		SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
	}
	else if (IsShutIn(uiWho))
	{
		PassMinute(uiWho);
		Claim(uiWho);
		return false;
	}
	return CPersonWorld::StartTurn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EndTurn(uint16 uiWho)
{
	CPersonWorld::EndTurn(uiWho);
	Follow(uiWho);
	TellCode(uiWho);
	mcInvites.AskAlong(uiWho);
	mcAppointments.PassOf(uiWho);
}


//Whose wants are being shared out.
struct SShareWants
{
	CCityBehaviour*	pcPeople;
	uint16			uiFrom;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShareWants(void* pvWants, size uiFrom, size uiEnd)
{
	SShareWants*	psWants;

	psWants = (SShareWants*)pvWants;
	psWants->pcPeople->FindWantsOf((uint16)(psWants->uiFrom + uiFrom), (uint16)(psWants->uiFrom + uiEnd));
}


//////////////////////////////////////////////////////////////////////////
//
// Shared out among the city's threads.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindWants(uint16 uiFrom, uint16 uiEnd)
{
	SShareWants	sWants;

	sWants.pcPeople = this;
	sWants.uiFrom = uiFrom;
	ShareAmong(msParts.pcThreads, ShareWants, &sWants, (size)(uiEnd - uiFrom), WANTS_EACH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetDecider(void) { return (uint8)GetCityThread(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeSeenTurn(uint16 uiWho)
{
	CPersonWorld::TakeSeenTurn(uiWho);
	Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they're at now is getting somewhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsGoing(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mcSteps.GetStep(uiWho);
	return (psStep != NULL) && (psStep->uiAct == TA_Go) && ((mcSteps.Get(uiWho)->uiFlags & DOING_ARRIVED) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Has them walk where their step takes them, or to where they stand while they're at it.  They stop if they've thought better of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Follow(uint16 uiWho)
{
	const STaskStep*	psStep;
	SInt32Vec3			sFeet;
	SPlace				sFrom;
	SPlace				sVia;
	SPlace				sTo;
	SWindowClimb		sClimb;
	bool				bGoing;
	bool				bQueuing;
	bool				bKeptOff;

	if (!IsWell(uiWho) && (GetCreature(uiWho)->uiLife != CLF_Leaving))
	{
		mcSteps.SetSeen(uiWho, false);		//They stay where they fell, or are brought: they walk nowhere.
		if (IsOnGround(uiWho))
		{
			mcStanding.Take(uiWho, GetPlace(uiWho));
		}
		else
		{
			mcStanding.Leave(uiWho);
		}
		return;
	}
	sFrom = GetPlace(uiWho);
	bGoing = IsGoing(uiWho);
	if (!bGoing && GetFights()->IsFighting(uiWho))
	{
		WatchFight(GetFights()->FindOf(uiWho));
		if (mcFights.FindOf(uiWho) != NULL)
		{
			return;
		}
	}
	bQueuing = bGoing && IsQueuing(uiWho);
	if (bGoing && !bQueuing)
	{
		mcStanding.Take(uiWho, mcSteps.Get(uiWho)->sPlace);		//So that others who've a choice go elsewhere.
	}
	sTo = bGoing ? (bQueuing ? FindInQueue(uiWho) : mcSteps.Get(uiWho)->sPlace) : FindStanding(uiWho);
	if (mbRunningUp)
	{
		if (!bGoing)
		{
			SetPlace(uiWho, sTo);
		}
		return;
	}
	if (!bGoing && (sFrom.Is(sTo) || !mcWalkers.IsShown(sFrom)))
	{
		mcWalkers.Stop(uiWho);
		SetPlace(uiWho, sTo);
		mcSteps.SetSeen(uiWho, mcWalkers.IsShown(sFrom));
		return;
	}
	if (bGoing && sFrom.Is(sTo))
	{
		mcSteps.Get(uiWho)->sPlace = sTo;		//They're in the queue already.
	}
	psStep = mcSteps.GetStep(uiWho);
	mcWalkers.SetRunning(uiWho, (psStep != NULL) && (((psStep->uiPose & CREATURE_LEGS) == CPO_Running) || GetStealing()->IsRunAfter(uiWho)));
	if (mcWalkers.IsWalking(uiWho))
	{
		if (mcWalkers.Get(uiWho)->sGoal.Is(sTo))
		{
			return;
		}
		mcWalkers.Stop(uiWho);
	}
	if (sFrom.Is(sTo) || (msParts.pcWays->IsSameLot(sFrom, sTo) && !mcWalkers.IsShown(sFrom) && !mcWalkers.IsShown(sTo)))
	{
		mcSteps.SetSeen(uiWho, false);		//The time it would take is all there is to it.
		return;
	}
	mcSteps.SetSeen(uiWho, true);
	if ((GetPlaceStorey(sFrom) == 0) && (msParts.pcWays->GetRoomAt(sFrom) == CITY_NONE))
	{
		sFeet = GetFeet(uiWho);
		sFeet.z = msParts.pcWays->GetFloorHeight(GetPlaceFine(sFrom), 0);
		mcWalkers.StandAt(uiWho, sFeet, 0);		//Not from the middle of the game cell.
	}
	mcWalkers.SetKeep(uiWho, mcGaits.FindKeep(uiWho));
	mcWalkers.SetShuns(uiWho, mcOnlookers.FindShuns(uiWho));
	mcWalkers.SetGoods(uiWho, GetItems()->GetFirstCarried(uiWho) != ITEM_NONE);
	mcWalkers.SetNoRides(uiWho, !CanPayToRide(uiWho));
	bKeptOff = mcGaits.IsKeptOffRoad(uiWho);
	mcWalkers.SetRoadFrom(uiWho, bKeptOff ? (uint8)0 : mcGaits.FindRoadFrom(uiWho));
	mcWalkers.SetCutsFrom(uiWho, bKeptOff ? (uint8)0 : mcGaits.FindCutsFrom(uiWho));
	mcWalkers.SetBreath(uiWho, mcGaits.GetBreathMost(uiWho));
	mcWalkers.Start(uiWho, sFrom, sTo);
	mcWalkers.SetHaste(uiWho, mcGaits.FindHaste(uiWho));
	if (bGoing && (GetTaskOf(uiWho) == PTA_Stroll) && mcWalkers.Get(uiWho)->bJogs && (psStep != NULL) && (psStep->uiAt == CAT_Home) && mcGaits.FindJogHome(uiWho, &sVia))
	{
		mcWalkers.SetVia(uiWho, sVia);
	}
	sClimb.Init();
	if (bGoing && GetBurglaries()->FindClimbOf(uiWho, sFrom, sTo, &sClimb))
	{
		mcWalkers.SetClimb(uiWho, &sClimb);
	}
	sClimb.Kill();
	ComeToDoors(uiWho, sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else has what they've come for, and they're behind them in the queue for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsQueuing(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint32				uiOffer;

	psStep = mcSteps.GetStep(uiWho);
	uiOffer = mcSteps.Get(uiWho)->sWant.uiOffer;
	return (psStep != NULL) && (psStep->uiAt == AT_Offer) && ((psStep->uiAct == TA_Go) || (psStep->uiAct == TA_Wait)) && (uiOffer != ITEM_NONE) && (mpOffers->GetPlaceInQueue(uiOffer, uiWho) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Their place in the line behind whoever's there: straight back from it, or near by where there's no room for a line.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindInQueue(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sFine;
	SInt32Vec2	sBack;
	SPlace		sOffer;
	SPlace		sLine;
	SPlace		sMine;
	uint32		uiOffer;
	uint32		uiSpot;
	int32		iBack;

	uiOffer = mcSteps.Get(uiWho)->sWant.uiOffer;
	sOffer = mpOffers->Get(uiOffer)->sPlace;
	uiSpot = msParts.pcHomes->GetSpotOfOffer(uiOffer);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psSpot = GetSpot(uiSpot);
		iBack = mpOffers->GetPlaceInQueue(uiOffer, uiWho) * QUEUE_APART;
		sBack = GetSideStep(GetOppositeSide((ECitySide)psSpot->uiFacing));
		sFine = GetPlaceFine(sOffer);
		sFine.Init(sFine.x + sBack.x * iBack, sFine.y + sBack.y * iBack);
		if ((sFine.x >= 0) && (sFine.y >= 0))
		{
			sLine = MakeCityPlace(sFine, GetPlaceStorey(sOffer));
			if ((GetRoomAt(sLine) == GetRoomAt(sOffer)) && mcStanding.CanStand(sLine) && mcStanding.IsFreeOfOthers(uiWho, sLine) && mcStanding.Take(uiWho, sLine))
			{
				return sLine;
			}
		}
	}
	if (mcStanding.GetMine(uiWho, &sMine) && (GetRoomAt(sMine) == GetRoomAt(sOffer)) && !sMine.Is(sOffer))
	{
		return sMine;			//Whoever was before them hasn't moved up yet, or there's no line.
	}
	return (mcStanding.FindFree(uiWho, sOffer, &sMine) && mcStanding.Take(uiWho, sMine)) ? sMine : sOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they stand while they're at what they do.  Mostly that's where it's done.  Somebody who only stands about or is with
// another has a place of their own, not where another is and not in front of what others use, and some of them go over to a wall that's near.
// Where more come to one thing than there's room for at it, as at the cooker of a bunkhouse or where taxis wait, the rest are round about it.
// Nobody stays on a crossing.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindStanding(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	SInt32Vec2			sFine;
	SInt32Vec2			sStep;
	SPlace				sPlace;
	SPlace				sMine;
	int32				iFar;
	int32				iApart;
	uint8				uiSide;
	bool				bIdle;
	bool				bCompany;
	bool				bAnywhere;	//What they do needn't be done just there.
	bool				bRoom;
	bool				bMine;

	sPlace = GetPlace(uiWho);
	psStep = mcSteps.GetStep(uiWho);
	psDoing = mcSteps.Get(uiWho);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || (GetCreature(uiWho)->uiAge == CAG_Baby))
	{
		mcStanding.Leave(uiWho);
		return sPlace;
	}
	if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psDoing->sWant.uiOffer != ITEM_NONE))
	{
		sPlace = IsQueuing(uiWho) ? FindInQueue(uiWho) : mpOffers->Get(psDoing->sWant.uiOffer)->sPlace;
		if ((psStep->uiAct == TA_Take) && IsAnothers(uiWho, sPlace))
		{
			//They reach past whoever was there first.
			if (mcStanding.IsSettled(uiWho, STAND_PACKED) && mcStanding.GetMine(uiWho, &sMine))
			{
				return sMine;
			}
			if (mcStanding.FindFree(uiWho, sPlace, &sMine, 1) && mcStanding.Take(uiWho, sMine))
			{
				mcStanding.Settle(uiWho, STAND_PACKED);
				return sMine;
			}
		}
		mcStanding.Take(uiWho, sPlace);
		return sPlace;
	}
	bIdle = (psStep != NULL) && (IsTaskIdle(psDoing->sWant.uiTask) || (psDoing->sWant.uiTask == PTA_Smoke));
	bIdle = bIdle && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE)) && !GetWork()->IsAtPost(uiWho);
	bMine = mcStanding.GetMine(uiWho, &sMine);
	if ((psStep != NULL) && ((psDoing->sWant.uiTask == PTA_GiveAid) || (psDoing->sWant.uiTask == PTA_StandBy)))
	{
		return FindBeside(uiWho, GetPlace(GetThem(uiWho)), ((psDoing->sWant.uiTask == PTA_StandBy) && (psStep->uiAct == TA_Do)) ? STAND_BY_FAR : AID_FAR);
	}
	if ((psStep != NULL) && (psStep->uiAct != TA_Go) && GetGrief()->FindGrievingPlace(uiWho, &sPlace))
	{
		return sPlace;
	}
	if (bMine && bIdle && mcShown.IsLeaner(uiWho) && mcStanding.FindWall(uiWho, sMine, &uiSide, &iFar) && (iFar != 0))
	{
		sStep = GetSideStep((ECitySide)uiSide);
		sFine = GetPlaceFine(sMine);
		sFine.Init(sFine.x + sStep.x * iFar, sFine.y + sStep.y * iFar);
		sMine = MakeCityPlace(sFine, GetPlaceStorey(sMine));
		bMine = mcStanding.Take(uiWho, sMine);
	}
	bCompany = (psStep != NULL) && (IsVisitTask(psDoing->sWant.uiTask) || (psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE));
	bAnywhere = (psStep != NULL) && ((psStep->uiAt == AT_Found) || (psStep->uiAt == AT_Here)) && (!GetWork()->IsAtPost(uiWho) || (psDoing->sWant.uiTask == PTA_DriveTaxi) || (psDoing->sWant.uiTask == PTA_Rounds)) && !GetCases()->IsLockedUp(uiWho);
	iApart = 1;
	if (bIdle || bCompany || (bAnywhere && (psStep->uiAt == AT_Found) && (psDoing->uiFound == ITEM_NONE)))
	{
		iApart = STAND_APART;
	}
	else if (bAnywhere && (psStep->uiAt == AT_Here))
	{
		iApart = STAND_PACKED;
	}
	sPlace = bMine ? sMine : sPlace;
	bRoom = bMine && mcStanding.IsSettled(uiWho, iApart);
	bRoom = !mcStanding.IsOnCrossing(sPlace) && (bRoom || (mcStanding.IsFreeOfOthers(uiWho, sPlace, iApart) && mcStanding.Take(uiWho, sPlace)));
	if ((!bRoom || (bIdle && mcStanding.IsFront(sPlace))) && (bIdle || bCompany || bAnywhere || mcStanding.IsOnCrossing(sPlace)) && mcStanding.FindFree(uiWho, sPlace, &sMine) && mcStanding.Take(uiWho, sMine))
	{
		sPlace = sMine;
	}
	if (bRoom || mcStanding.Take(uiWho, sPlace))
	{
		mcStanding.Settle(uiWho, iApart);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets as fine cells of walking, that it's iWalk of on foot: less if there's a bus that's sooner, for whoever sets out now.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk) { return GetFarOrRide(uiWho, iWalk, GetServiceTicks(GetRideTicks(sFrom, sTo), muiMinute)); }


//////////////////////////////////////////////////////////////////////////
//
// How long it takes by bus or train while they run, or INT32_MAX if it can't be gone by any or is too near for it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetRideTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	if ((msParts.pcRoutes == NULL) || (msParts.pcRoutes->GetRides() == NULL) || (GetCellsApart(sFrom, sTo) < ROUTE_RIDE_FAR))
	{
		return INT32_MAX;
	}
	return msParts.pcRoutes->GetRides()->GetTicks(sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// What such a ride takes them on their way to somewhere, or INT32_MAX if none runs then.  They set out for work from home so as to be there when it begins, if it
// hasn't yet, and not now.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetRideFor(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, int32 iRide)
{
	SPost*	psPost;
	int32	iUntil;

	if ((iRide == INT32_MAX) || (miRideMost >= 0))
	{
		return ((iRide != INT32_MAX) && (iRide <= miRideMost * TICKS_IN_MINUTE)) ? iRide : INT32_MAX;
	}
	if ((GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (GetCellsApart(sFrom, GetHomeCell(uiWho)) == 0))
	{
		psPost = GetWork()->GetOf(uiWho);
		iUntil = (psPost->sHours.uiFrom - muiMinute + MINUTES_IN_DAY) % MINUTES_IN_DAY;
		if (psPost->sPlace.Is(sGoal) && (iUntil * TICKS_IN_MINUTE >= iRide) && (iUntil <= MINUTES_IN_DAY - (psPost->sHours.uiTo - psPost->sHours.uiFrom + MINUTES_IN_DAY) % MINUTES_IN_DAY))
		{
			return ((psPost->sHours.uiFrom - SERVICE_FROM) * TICKS_IN_MINUTE >= iRide) ? iRide : INT32_MAX;
		}
	}
	return GetServiceTicks(iRide, muiMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot, or as good as if the ride is sooner for them and they can pay for it.  Whoever looks for work will have the money once
// they've been paid.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarOrRide(uint16 uiWho, int32 iWalk, int32 iRide)
{
	return ((iRide != INT32_MAX) && (mbFromHome || CanPayToRide(uiWho))) ? Lesser(iWalk, iRide * mcWalkers.Get(uiWho)->uiPace / WALK_UNITS) : iWalk;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, or by their own car if they can have that and would sooner.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarForThem(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk) { return GetFarByCar(uiWho, sFrom, sTo, GetFarOrRide(uiWho, iWalk, GetRideFor(uiWho, sGoal, sFrom, GetRideTicks(sFrom, sTo)))); }
int32 CCityBehaviour::GetFarByCar(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iFar)
{
	int32	iTicks;
	int32	iByCar;

	iTicks = iFar * WALK_UNITS / mcWalkers.Get(uiWho)->uiPace;
	iByCar = mcDrives.Reckon(uiWho, sFrom, sTo, iTicks);
	return (iByCar != iTicks) ? iByCar * mcWalkers.Get(uiWho)->uiPace / WALK_UNITS : iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Until EndFromHome every way that's asked for is taken to begin there, by day unless SetRideMost says that they've less time for a ride.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetFromHome(uint16 uiWho)
{
	msParts.pcPaths->Measure(GetHomeCell(uiWho));
	miRideMost = MINUTES_IN_DAY;
	mbFromHome = true;
}
void CCityBehaviour::EndFromHome(void)
{
	mbFromHome = false;
	miRideMost = -1;
}
void CCityBehaviour::SetRideMost(const STimetableEntry* psHours) { miRideMost = GetRideMost(psHours); }
void CCityBehaviour::EndRideMost(void) { miRideMost = mbFromHome ? miRideMost : -1; }


//////////////////////////////////////////////////////////////////////////
//
// The same in game cells, from their home, which the paths have been measured from already.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo)
{
	SInt32Vec2	sHome;

	sHome = GetHomeCell(uiWho);
	return GetFarFromHome(uiWho, sHome, sTo, GetRideTicks(sHome, sTo));
}
int32 CCityBehaviour::GetFarFromHome(uint16 uiWho, SInt32Vec2 sHome, SInt32Vec2 sTo, int32 iRide)
{
	iRide = (iRide <= miRideMost * TICKS_IN_MINUTE) ? iRide : INT32_MAX;
	return GetFarByCar(uiWho, sHome, sTo, GetFarOrRide(uiWho, (int32)msParts.pcPaths->GetMeasured(sTo) * PATTERN_SIZE, iRide)) / PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes at the pace they walk at, reckoned and not looked for.  How long it is to where they work they know by now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	CIndoorWays*	pcWays;
	SInt32Vec2		sOne;
	SInt32Vec2		sOther;
	uint16			uiPost;
	int32			iFar;		//In fine cells.

	if (sFrom.Is(sTo))
	{
		return 0;
	}
	pcWays = msParts.pcWays;
	if (pcWays->IsSameLot(sFrom, sTo))
	{
		iFar = WAY_ROUND_INDOORS(pcWays->GetFar(sFrom, sTo));
	}
	else
	{
		sOne = pcWays->GetStreetCell(sFrom);
		sOther = pcWays->GetStreetCell(sTo);
		iFar = WAY_ROUND_INDOORS(GetFarToDoor(sFrom) + GetFarToDoor(sTo));
		if (mbFromHome)
		{
			iFar += GetFarForThem(uiWho, sTo, sOne, sOther, WAY_WAITING(msParts.pcPaths->GetMeasured(sOther) * PATTERN_SIZE));
		}
		else
		{
			uiPost = GetPerson(uiWho)->uiPost;
			iFar += GetFarForThem(uiWho, sTo, sOne, sOther, WAY_ROUND(GetCellsApart(sOne, sOther) * PATTERN_SIZE));
			if ((uiPost != BEHAVIOUR_NONE) && GetWork()->Get(uiPost)->sPlace.Is(sTo))
			{
				iFar = iFar * masRecords.Get(uiWho)->uiLonger / WAY_AS_RECKONED;
			}
		}
	}
	iFar = iFar * WALK_UNITS / (mcWalkers.Get(uiWho)->uiPace * TICKS_IN_MINUTE);
	return (uint16)Greater(Lesser(iFar, FAR_MOST), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Between somewhere indoors and the door to the street there, in fine cells.  0 outside.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarToDoor(SPlace sPlace)
{
	uint16	uiDoor;

	uiDoor = msParts.pcWays->GetDoorOf(sPlace);
	return (uiDoor != CITY_NONE) ? msParts.pcWays->GetFar(sPlace, MakeCityPlace(msParts.pcWays->GetDoor(uiDoor)->sInside, 0)) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes on foot along the streets to sPlace, from where the paths were last measured from (CFootPaths::Measure): somewhere at iFarThere fine
// cells from its door.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetMeasuredWay(uint16 uiWho, SPlace sPlace, int32 iFarThere)
{
	int32	iFar;

	iFar = WAY_ROUND_INDOORS(GetFarToDoor(sPlace) + iFarThere) + WAY_WAITING(msParts.pcPaths->GetMeasured(msParts.pcWays->GetStreetCell(sPlace)) * PATTERN_SIZE);
	iFar = iFar * WALK_UNITS / (mcWalkers.Get(uiWho)->uiPace * TICKS_IN_MINUTE);
	return (uint16)Greater(Lesser(iFar, FAR_MOST), 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest)
{
	SPlace	sPlace;
	SPlace	sPost;
	uint16	uiFar;
	uint16	ui;
	int32	iFarThere;

	sPost = GetWork()->GetOf(uiWho)->sPlace;
	iFarThere = GetFarToDoor(sPost);
	msParts.pcPaths->Measure(msParts.pcWays->GetStreetCell(sPost));
	for (ui = 0; ui < pauiLongest->NumElements(); ui++)
	{
		if ((*pauiLongest->Get(ui) != BEHAVIOUR_NONE) && FindDwellingPlace(ui, &sPlace))
		{
			uiFar = GetMeasuredWay(uiWho, sPlace, iFarThere);
			*pauiLongest->Get(ui) = (uiFar > *pauiLongest->Get(ui)) ? uiFar : *pauiLongest->Get(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they've really got to if they're walking, and one end or the other if not.  Nowhere's kept for them where they were going any more, or
// they'd be put down there if they only stop.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	SPlace	sPlace;

	if (mcWalkers.IsWalking(uiWho))
	{
		sPlace = mcWalkers.GetPlace(uiWho);
		mcWalkers.Stop(uiWho);
		mcStanding.Leave(uiWho);
		return sPlace;
	}
	return (uiMinutes * 2 < uiAll) ? sFrom : sTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has no home here gets away to a station.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetSafePlace(uint16 uiWho)
{
	SPlace	sPlace;

	return ((GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE) && GetEstate()->FindStation(uiWho, &sPlace)) ? sPlace : CPersonWorld::GetSafePlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Out in the street by their own door, or by that of where they work if they're there.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetOutside(uint16 uiWho)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiWork;

	sCell = GetHomeCell(uiWho);
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psLot = GetLot(GetArea(uiWork)->uiLot);
		sCell.Init(psLot->uiDoorX, psLot->uiDoorY);
	}
	return MakeCellPlace(sCell);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else is there, or is on their way to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAnothers(uint16 uiWho, SPlace sPlace)
{
	uint16	uiOther;

	uiOther = mcStanding.GetWho(sPlace);
	return (uiOther != STANDING_NOBODY) && (uiOther != uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Another of an area's spots that are for the same if somebody has that one.  The same one if they're all taken: then they wait
// for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindFreeSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot)
{
	uint32	uiOther;

	if ((uiSpot == HOME_SPOTS_NONE) || !IsAnothers(uiWho, GetSpot(uiSpot)->sPlace))
	{
		return uiSpot;
	}
	for (uiOther = msParts.pcHomes->FindSpot(uiArea, uiAt); uiOther != HOME_SPOTS_NONE; uiOther = msParts.pcHomes->FindSpot(uiArea, uiAt, uiOther))
	{
		if (!IsAnothers(uiWho, GetSpot(uiOther)->sPlace))
		{
			return uiOther;
		}
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// At the first of an area's spots that are for it and that's free, if it has one: otherwise what's there is left.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? FindFreeSpot(uiWho, uiArea, uiAt, msParts.pcHomes->FindSpot(uiArea, uiAt)) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = GetSpot(uiSpot)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An area's nearest that's free, if it's nearer than *puiNearest.  None that's past a way that they gave up on.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSeatIn(uint16 uiWho, uint16 uiArea, uint16* puiNearest, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiFar;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? msParts.pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE;
	for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		psSpot = GetSpot(uiSpot);
		uiFar = (uint16)(msParts.pcWays->GetFar(mcInvites.GetSeatSide(uiWho), psSpot->sPlace) + ((HashMix32(uiWho * 7 + uiSpot + muiNow / 90) & 7) * 3));
		if ((uiFar < *puiNearest) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow) && !mcWaiting.IsPastJam(uiWho, psSpot->sPlace))
		{
			*puiNearest = uiFar;
			psAt->sPlace = psSpot->sPlace;
			psAt->uiOffer = psSpot->uiOffer;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're due at work or at school now or are early for it, and whether they are at some time that an outing would run on into.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDueAbout(uint16 uiWho) { return GetWork()->IsDue(uiWho, 0) || GetWork()->IsDue(uiWho, EARLY_MOST); }
bool CCityBehaviour::IsDueSoon(uint16 uiWho) { return GetWork()->IsDue(uiWho, OUTING_MINUTES) || GetWork()->IsDue(uiWho, OUTING_MINUTES / 2); }


//////////////////////////////////////////////////////////////////////////
//
// Where they work or go to school, if it's in rooms that are gone into and they're there or about in its hours: BEHAVIOUR_NONE if not.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWorkArea(uint16 uiWho)
{
	SPost*	psPost;

	if ((GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || !IsDueAbout(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	psPost = GetWork()->GetOf(uiWho);
	if ((psPost->uiWorkplace == POST_NO_WORKPLACE) || (GetDistance(uiWho, GetPlace(uiWho), psPost->sPlace) > AT_WORK_FAR))
	{
		return BEHAVIOUR_NONE;
	}
	return psPost->uiWorkplace;
}


//////////////////////////////////////////////////////////////////////////
//
// Something to see to where they work, near them unless they're on their rounds, or where they are if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindRound(uint16 uiWho, SStepAt* psAt)
{
	uint32	uiSpot;
	uint32	uiFound;
	uint32	uiChance;
	uint16	uiArea;
	uint16	uiSeen;
	bool	bRounds;

	uiArea = GetWorkArea(uiWho);
	if (uiArea == BEHAVIOUR_NONE)
	{
		return;
	}
	if ((GetTaskOf(uiWho) == PTA_Haul) && (GetItems()->FindCarried(uiWho, PIT_Crate) != ITEM_NONE) && FindStorage(uiWho, uiArea, psAt))
	{
		return;
	}
	bRounds = (GetTaskOf(uiWho) == PTA_Rounds) || (GetTaskOf(uiWho) == PTA_Haul);
	uiFound = HOME_SPOTS_NONE;
	uiSeen = 0;
	uiChance = HashMix32(muiSeed + uiWho * 157u + ((uint32)muiNow << 16));
	for (uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round, uiSpot))
	{
		if ((bRounds || (msParts.pcWays->GetFar(GetPlace(uiWho), GetSpot(uiSpot)->sPlace) <= ROUND_NEAR)) && !IsAnothers(uiWho, GetSpot(uiSpot)->sPlace))
		{
			uiSeen++;
			uiFound = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? uiSpot : uiFound;
		}
	}
	if (uiFound != HOME_SPOTS_NONE)
	{
		psAt->sPlace = GetSpot(uiFound)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a crate's taken: to what holds goods on another storey of the building that they work in.  False if there's none, or if there's
// no goods lift to it, as nobody carries one up a stair.  All of a lot's areas of work are together.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStorage(uint16 uiWho, uint16 uiArea, SStepAt* psAt)
{
	CCityHomes*	pcHomes;
	SPlace		sPlace;
	uint32		uiSpot;
	uint32		uiChance;
	uint16		uiCore;
	uint16		uiSeen;
	size		uiFirst;
	size		ui;

	pcHomes = msParts.pcHomes;
	uiChance = HashMix32(muiSeed + uiWho * 163u + ((uint32)muiNow << 16));
	uiSeen = 0;
	for (uiFirst = uiArea; (uiFirst > pcHomes->NumDwellings()) && (pcHomes->GetArea(uiFirst - 1)->uiLot == pcHomes->GetArea(uiArea)->uiLot); uiFirst--)
	{
	}
	for (ui = uiFirst; (ui < pcHomes->NumAreas()) && (pcHomes->GetArea(ui)->uiLot == pcHomes->GetArea(uiArea)->uiLot); ui++)
	{
		for (uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Round, uiSpot))
		{
			sPlace = GetSpot(uiSpot)->sPlace;
			if ((GetPlaceStorey(sPlace) == GetPlaceStorey(GetPlace(uiWho))) || !HoldsGoods(GetSpot(uiSpot)->uiProp) || IsAnothers(uiWho, sPlace))
			{
				continue;
			}
			uiCore = msParts.pcWays->GetCoreOf((GetPlaceStorey(sPlace) > 0) ? sPlace : GetPlace(uiWho));
			if ((uiCore != CITY_NONE) && msParts.pcWays->GetCore(uiCore)->bGoods)
			{
				uiSeen++;
				psAt->sPlace = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? sPlace : psAt->sPlace;
			}
		}
	}
	return uiSeen != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in the streets near where they work, that takes them down another each time.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindBeat(uint16 uiWho, SStepAt* psAt)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiPost;
	int32		i;

	uiPost = GetPerson(uiWho)->uiPost;
	psLot = ((uiPost != BEHAVIOUR_NONE) && (GetLotOfPost(uiPost) != CITY_NONE)) ? GetLot(GetLotOfPost(uiPost)) : NULL;
	for (i = 0; (psLot != NULL) && (i < BEAT_TRIES); i++)
	{
		sCell.x = psLot->uiDoorX + Random(-BEAT_FAR, BEAT_FAR);
		sCell.y = psLot->uiDoorY + Random(-BEAT_FAR, BEAT_FAR);
		if (mcStanding.CanStand(MakeCellPlace(sCell)))		//Not on a crossing.
		{
			psAt->sPlace = MakeCellPlace(sCell);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that nobody has, and nobody will before they've done with it: where they eat or drink out or wait for their washing,
// or at work, or at home.  Someone who finds none stands.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSeat(uint16 uiWho, SStepAt* psAt)
{
	SWant*	psWant;
	uint16	uiNearest;
	uint16	uiShop;
	uint16	uiWork;

	uiNearest = BEHAVIOUR_NONE;
	psWant = &mcSteps.Get(uiWho)->sWant;
	if (((psWant->uiTask == PTA_EatOut) || (psWant->uiTask == PTA_Drink)) && (psWant->uiOffer != ITEM_NONE))
	{
		FindSeatIn(uiWho, mpOffers->Get(psWant->uiOffer)->uiArea, &uiNearest, psAt);
		return;
	}
	if (psWant->uiTask == PTA_Laundry)
	{
		uiShop = mcShops.GetAt(GetPlace(uiWho));
		if (uiShop != BEHAVIOUR_NONE)
		{
			FindSeatIn(uiWho, uiShop, &uiNearest, psAt);
			return;
		}
	}
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		FindSeatIn(uiWho, uiWork, &uiNearest, psAt);
		FindSeatIn(uiWho, GetArea(uiWork)->uiStaff, &uiNearest, psAt);
		return;
	}
	if (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return;
	}
	FindSeatIn(uiWho, GetCreature(uiWho)->uiHome, &uiNearest, psAt);
	if (uiNearest == BEHAVIOUR_NONE)
	{
		FindSeatIn(uiWho, GetHomeArea(uiWho)->uiShared, &uiNearest, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SHomeArea*	psArea;
	SPlace		sPlace;
	uint16		uiHome;

	if (mcRounds.HasLost(uiWho))
	{
		return false;
	}
	uiHome = GetCreature(uiWho)->uiHome;
	psArea = GetHomeArea(uiWho);
	switch (uiAt)
	{
	case PAT_Wardrobe:
		if ((GetPerson(uiWho)->uiWardrobe != ITEM_NONE) && (mcVisitors.Find(uiWho) == NULL))		//Visitors have a bag with them.
		{
			psAt->sPlace = mpItems->GetHolder(GetPerson(uiWho)->uiWardrobe)->sPlace;
		}
		return true;
	case PAT_Cooker:
		UseSpot(uiWho, psArea->uiShared, PAT_Cooker, psAt);
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		return true;
	case PAT_Larder:
	case PAT_Bin:
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		if ((uiHome != BEHAVIOUR_NONE) && (masHolders.Get(uiHome)->uiLarder != ITEM_NONE))		//Visitors have none.
		{
			psAt->sPlace = mpItems->GetHolder(masHolders.Get(uiHome)->uiLarder)->sPlace;
		}
		return true;
	case CAT_Them:
		return FindBesideThem(uiWho, psAt);
	case PAT_Seat:
		FindSeat(uiWho, psAt);
		return true;
	case PAT_SeatByThem:
		mcTalks.FindSeatByThem(uiWho, psAt);
		return true;
	case PAT_Round:
		FindRound(uiWho, psAt);
		return true;
	case PAT_Beat:
		FindBeat(uiWho, psAt);
		return true;
	case PAT_FarBeat:
		mcRounds.FindFarBeat(uiWho, psAt);
		return true;
	case PAT_Stop:
		return mcRounds.FindStop(uiWho, psAt);
	case PAT_Vehicle:
		mcRounds.FindByVehicle(uiWho, psAt);
		return true;
	case PAT_Lift:
		return mcGivenLifts.FindLiftPlace(uiWho, psAt);
	case PAT_Station:
		return GetEstate()->FindStation(uiWho, &psAt->sPlace);
	case PAT_Spot:
	case PAT_Rest:
		return GetGrief()->FindGrieving(uiWho, uiAt, psStep, psAt);
	case PAT_Fare:
		return mcGivenLifts.FindFare(uiWho, psAt);
	case PAT_FareTo:
		return mcGivenLifts.FindFareTo(uiWho, psAt);
	case PAT_Stroll:
		return FindStroll(uiWho, psAt);
	case PAT_Yard:
		return FindYard(uiWho, psAt);
	case PAT_Meeting:
		return mcAppointments.FindMeeting(uiWho, psAt);
	case PAT_Police:
		return GetLosing()->FindAtPolice(uiWho, psAt);
	case PAT_PrisonSeat:
	case PAT_PrisonYard:
	case PAT_Booth:
	case PAT_BoothInside:
		return GetPrison()->FindPlace(uiWho, uiAt, psAt);
	case PAT_ByJob:
	case PAT_InJob:
	case PAT_JobCar:
		return GetJobs()->FindForJob(uiWho, uiAt, psAt);
	case PAT_GetAway:
		return GetJobs()->FindForGetaway(uiWho, uiAt, psAt);
	case PAT_Back:
	case PAT_Crime:
	case PAT_ByDoor:
		ReturnOnFalse(CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt));
		psAt->sPlace = (uiAt == PAT_ByDoor) ? GetBurglaries()->GetOutsideFor(GetCrimes()->FindBy(uiWho)) : ((uiAt == PAT_Back) ? GetWeapons()->GetBackFrom(uiWho, GetThem(uiWho)) : psAt->sPlace);
		if (!mcStanding.Take(uiWho, psAt->sPlace) && mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
		return true;
	case PAT_Broken:
		return mcBroken.FindByBroken(uiWho, psAt);
	case CPA_Airing:
		return mcRoomAir.FindByAir(uiWho, psAt);
	case PAT_JoyRide:
	case PAT_OwnCar:
		return mcStolenCars.FindStolenAt(uiWho, uiAt, psAt);
	case PAT_Phone:
		FindPhone(uiWho, psAt);
		return true;
	case PAT_BusStop:
		return mcCrews.FindStop(uiWho, &psAt->sPlace);
	case PAT_Pitch:
		return FindPitch(uiWho, &psAt->sPlace);
	case PAT_Corner:
		return GetGangs()->FindCorner(uiWho, &psAt->sPlace);
	case CAT_Home:
		if (uiHome == BEHAVIOUR_NONE)
		{
			psAt->sPlace = GetPlace(uiWho);		//They've nowhere to go back to, and go on from there.
			return true;
		}
		return CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	case PAT_Bins:
		psAt->sPlace = GetOutside(uiWho);
		UseSpot(uiWho, psArea->uiShared, PAT_Bins, psAt);
		return true;
	case PAT_Washer:
		if ((msParts.pcHomes->FindSpot(uiHome, PAT_Washer) == HOME_SPOTS_NONE) && ((psArea->uiShared == BEHAVIOUR_NONE) || (msParts.pcHomes->FindSpot(psArea->uiShared, PAT_Washer) == HOME_SPOTS_NONE)))
		{
			return mcShops.FindIn(uiWho, uiAt, psAt);
		}
		UseSpot(uiWho, psArea->uiShared, PAT_Washer, psAt);
		UseSpot(uiWho, uiHome, PAT_Washer, psAt);
		return true;
	case PAT_Goods:
	case PAT_Shop:
	case PAT_Till:
	case PAT_Locker:
		return mcShops.FindIn(uiWho, uiAt, psAt);
	case PAT_Outside:
		psAt->sPlace = GetOutside(uiWho);
		if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
		return true;
	default:
		return CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a room of their own, or in one of their building's that's everybody's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHome(uint16 uiWho)
{
	SHomeArea*	psArea;
	SCityRoom*	psRoom;
	uint16		uiRoom;

	if ((GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE) || (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiRoom = GetRoomAt(GetPlace(uiWho));
	if (uiRoom == CITY_NONE)
	{
		return false;
	}
	psArea = GetHomeArea(uiWho);
	psRoom = msParts.pcCity->GetRooms()->GetRoom(uiRoom);
	return (psRoom->uiHome == psArea->uiHome) || ((psRoom->uiLot == psArea->uiLot) && ((psRoom->uiHome == CITY_NONE) || IsSleepersKind(msParts.pcCity->GetRooms()->GetHome(psRoom->uiHome)->uiKind)));
}


//////////////////////////////////////////////////////////////////////////
//
// Their own home, their building, and the nearest shops.  At work it's only what's there, and somewhere to eat if there's
// nowhere there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAround(uint16 uiWho, CChooser* pcChooser)
{
	SHomeArea*	psArea;
	uint16		uiWork;
	bool		bFed;

	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psArea = GetArea(uiWork);
		if (psArea->uiArea == HA_Shop)
		{
			mcShops.LookAtTask(pcChooser, uiWork, PTA_Toilet);
			mcShops.LookAtShared(uiWho, pcChooser);
			mcShops.LookAtTask(pcChooser, uiWork, PTA_EatOut);
			if (msParts.pcHomes->IsStall(uiWork))
			{
				LookByStall(uiWho, uiWork, pcChooser);
			}
		}
		else
		{
			pcChooser->LookIn(uiWork);
		}
		bFed = (psArea->uiArea == HA_Shop) && (mcShops.IsOpen(uiWork, SV_Eating) || mcShops.IsOpen(uiWork, SV_Stall));
		if ((psArea->uiStaff != BEHAVIOUR_NONE) && (psArea->uiStaff != uiWork))
		{
			pcChooser->LookIn(psArea->uiStaff);
			bFed = bFed || (msParts.pcHomes->FindTaskSpot(psArea->uiStaff, PTA_EatOut) != HOME_SPOTS_NONE);
		}
		if (psArea->uiShared != BEHAVIOUR_NONE)
		{
			pcChooser->LookIn(psArea->uiShared);
		}
		if (!bFed)
		{
			LookForMeal(uiWho, pcChooser);
		}
		return;
	}
	if ((mcSteps.Get(uiWho)->sWant.sReason.uiLevel == BL_Duty) && !msParts.pcWays->IsSameLot(GetPlace(uiWho), GetCreature(uiWho)->sHome))
	{
		return;	//On their way they wait until they're there, and don't go back for it.
	}
	CPersonWorld::LookAround(uiWho, pcChooser);
	psArea = GetHomeArea(uiWho);
	if (psArea->uiShared != BEHAVIOUR_NONE)
	{
		pcChooser->LookIn(psArea->uiShared);
	}
	mcShops.LookAroundTown(uiWho, pcChooser);
}


//////////////////////////////////////////////////////////////////////////
//
// What it is at one shop is always the same.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetPrice(uint32 uiOffer)
{
	SOffer*	psOffer;

	psOffer = mpOffers->Get(uiOffer);
	if (psOffer->uiTask == PTA_EatFromMachine)
	{
		return PRICE_OF_MACHINE;
	}
	if (GetArea(psOffer->uiArea)->uiArea == HA_Staff)
	{
		return PRICE_OF_CANTEEN;
	}
	return GetServicePrice(psOffer->uiTask, psOffer->uiArea);
}


//////////////////////////////////////////////////////////////////////////
//
// Their own pod, if they sleep in one: nobody else sees into it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindBedToRest(uint16 uiWho)
{
	SRoomSpot*	psBed;

	if (!IsHome(uiWho) || (GetBed(uiWho) == HOME_SPOTS_NONE) || (GetTended(uiWho) != BEHAVIOUR_NONE))
	{
		return ITEM_NONE;
	}
	psBed = GetSpot(GetBed(uiWho));
	return ((psBed->uiProp == PR_SleepingPods) && mpOffers->CanTake(psBed->uiOffer, uiWho, muiNow) && !mcWaiting.IsPastJam(uiWho, psBed->sPlace)) ? psBed->uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody at their things, or about to get in above or below, has the floor before the pod that they're in.  Whoever
// only stands about doesn't keep them there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShutIn(uint16 uiWho)
{
	SPersonShown	sShown;
	SPlace			sPlace;
	SInt32Vec2		sFine;
	uint16			uiOther;

	sPlace = GetPlace(uiWho);
	if (!mcWalkers.IsShown(sPlace) || !mcShown.FindShown(uiWho, &sShown) || !sShown.bInside)
	{
		return false;
	}
	sFine = GetPlaceFine(sPlace);
	uiOther = mcWalkers.GetPassing()->FindStander(GetFineMiddle(sFine, msParts.pcWays->GetFloorHeight(sFine, GetPlaceStorey(sPlace))));
	if (uiOther == PASS_NONE)
	{
		return false;
	}
	return !IsTaskIdle(GetTaskOf(uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Work and school have a canteen and all else where they aren't gone into, and so has whoever lies in a hospital or a
// nursery, or is in a cell.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsServed(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mcSteps.Get(uiWho);
	if (((psDoing->sWant.uiTask == PTA_LieInWard) && (psDoing->uiStep >= IN_BED_STEP)) || GetCases()->IsLockedUp(uiWho))
	{
		return true;
	}
	return GetWork()->IsAtPost(uiWho) && ((GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE) || (GetCreature(uiWho)->uiAge == CAG_Baby));
}


//////////////////////////////////////////////////////////////////////////
//
// In something of their own that's for it, or in their gang's jacket, which is of its colour.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::DressFor(uint16 uiWho, uint8 uiDress)
{
	SPerson*		psPerson;
	SPersonWear*	psWear;

	psPerson = GetPerson(uiWho);
	if (psPerson->uiWardrobe != ITEM_NONE)
	{
		DressFromWardrobe(&mpItems, psPerson->uiWardrobe, psPerson->uiWorn, GetLook(uiWho), uiWho, GetAgeOfWear(GetCreature(uiWho)->uiAge), uiDress, HashMix32(muiSeed + uiWho * 31 + muiNow));
	}
	if ((uiDress == PDR_Gang) && (GetGangs()->GetOf(uiWho) != GANG_NONE))
	{
		psWear = GetLook(uiWho);
		psWear->auiCloths[PS_Top] = (uint8)(PERSON_CLOTH_GANGS + GetGangs()->Get(GetGangs()->GetOf(uiWho))->uiColour);
		MatchCloths(psWear);
	}
	return CPersonWorld::DressFor(uiWho, uiDress);
}


//////////////////////////////////////////////////////////////////////////
//
// The spot someone's at, HOME_SPOTS_NONE for none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindSpotOf(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint32				uiSpot;
	uint16				uiWork;
	uint16				uiShop;
	SPlace				sPlace;

	sPlace = GetPlace(uiWho);
	psDoing = mcSteps.Get(uiWho);
	psStep = mcSteps.GetStep(uiWho);
	if (psStep != NULL)
	{
		uiSpot = msParts.pcHomes->GetSpotOfOffer((psStep->uiAt == AT_Offer) ? psDoing->sWant.uiOffer : psDoing->uiFound);
		if ((uiSpot != HOME_SPOTS_NONE) && GetSpot(uiSpot)->sPlace.Is(sPlace))
		{
			return uiSpot;
		}
	}
	uiSpot = GetWork()->IsAtPost(uiWho) ? GetWork()->GetSpotOf(GetPerson(uiWho)->uiPost) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	uiSpot = GetPrison()->FindSpotAt(uiWho, sPlace);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		return msParts.pcHomes->FindSpotAt(uiWork, sPlace);
	}
	uiShop = mcShops.GetAt(sPlace);
	if (uiShop != BEHAVIOUR_NONE)
	{
		return msParts.pcHomes->FindSpotAt(uiShop, sPlace);
	}
	if (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return HOME_SPOTS_NONE;
	}
	uiSpot = msParts.pcHomes->FindSpotAt(GetCreature(uiWho)->uiHome, sPlace);
	if ((uiSpot == HOME_SPOTS_NONE) && (GetHomeArea(uiWho)->uiShared != BEHAVIOUR_NONE))
	{
		uiSpot = msParts.pcHomes->FindSpotAt(GetHomeArea(uiWho)->uiShared, sPlace);
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// The baby that someone's seeing to or carrying at this moment, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetTended(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;

	if (GetHeld(uiWho) != BEHAVIOUR_NONE)
	{
		return GetHeld(uiWho);
	}
	psDoing = mcSteps.Get(uiWho);
	if (mcSteps.IsFree(uiWho) || (psDoing->sWant.uiTask != CTA_Tend) || (psDoing->sWant.sReason.uiWho == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	psStep = mcSteps.GetStep(uiWho);
	return ((psStep != NULL) && (psStep->uiAct == TA_Do) && (GetCreature(psDoing->sWant.sReason.uiWho)->uiAge == CAG_Baby)) ? psDoing->sWant.sReason.uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those it lives with has a baby in their arms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHeld(uint16 uiBaby)
{
	SHousehold*	psHousehold;
	uint16		uiWho;

	if (!HasHome(uiBaby))
	{
		return false;
	}
	psHousehold = GetHouseholdOf(uiBaby);
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (GetTended(uiWho) == uiBaby)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// On their way along a street or through a building.
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumOut(void)
{
	return mcWalkers.NumWalking();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumAtPosts(void)
{
	size	uiNum;
	uint16	uiWho;

	uiNum = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiNum += GetWork()->IsAtPost(uiWho) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumAsleep(void)
{
	size	uiNum;
	uint16	uiWho;

	uiNum = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiNum += IsAsleep(uiWho) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're in the middle of something that they can't be stopped at there and then: over a road, in a vehicle, on a platform or a
// stair, by a lift, or in a pod that they can't get out of.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOutOfReach(uint16 uiWho)
{
	if (mcWalkers.IsWalking(uiWho))
	{
		return mcWalkers.IsCrossing(uiWho) || mcWalkers.IsAboard(uiWho) || mcWalkers.IsInVehicle(uiWho) || mcWalkers.IsOnStair(uiWho) || mcWalkers.IsByLift(uiWho) || mcDrives.IsAtWheel(uiWho);
	}
	return (GetPlaceStorey(GetPlace(uiWho)) != CITY_PLACE_INSIDE) && IsShutIn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// They're where they'd got to on their way, and nobody drives them or talks to them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Stopped(uint16 uiWho)
{
	SLift*	psLift;

	GetHurt()->AddFall(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		if (!mcWalkers.IsAboard(uiWho) && !mcWalkers.IsInVehicle(uiWho))
		{
			SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
		}
		mcWalkers.Stop(uiWho);
	}
	mcStanding.Leave(uiWho);
	if (mcTalks.IsTalking(uiWho))
	{
		mcTalks.End(uiWho);
	}
	psLift = mcGivenLifts.FindLiftOf(uiWho);
	if (psLift != NULL)
	{
		mcGivenLifts.Remove(psLift);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever has it is in a clinic near the slums at night.  They go out to those who are badly hurt too, as a medic in the streets does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNightMedics(uint16 uiPost)
{
	const SWorkKind*	psKind;

	if ((GetWork()->Get(uiPost)->sHours.uiFrom != NIGHT_FROM) || (GetWork()->Get(uiPost)->uiTask != PTA_Work))
	{
		return false;
	}
	psKind = GetWorkOf(uiPost);
	return (psKind != NULL) && (psKind->uiOpens == SV_Clinic);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they lie where they fell, so that nobody else stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnGround(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = GetTaskOf(uiWho);
	return (uiTask == PTA_LieHurt) || (uiTask == PTA_BeDead);
}


//////////////////////////////////////////////////////////////////////////
//
// A place of their own as near to whoever they see to as they can have, or that one's.  They keep the one they've got if it's far enough away.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindBeside(uint16 uiWho, SPlace sThem, int32 iBeside)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SPlace		sMine;

	sFrom = GetPlaceFine(sThem);
	if (mcStanding.GetMine(uiWho, &sMine))
	{
		sTo = GetPlaceFine(sMine);
		if (Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) >= iBeside)
		{
			return sMine;
		}
	}
	return (mcStanding.FindFree(uiWho, sThem, &sMine, iBeside) && mcStanding.Take(uiWho, sMine)) ? sMine : GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetWhereabouts(uint16 uiWho) { return mcWalkers.IsWalking(uiWho) ? GetWalkCell(mcWalkers.Get(uiWho)->sPlace) : GetPlaceCell(GetPlace(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing at a shop that's shut, and whoever works there does nothing at it but eat.  Whoever has sent for something waits in for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayTake(uint16 uiWho, uint32 uiOffer)
{
	SOffer*	psOffer;
	uint8	uiService;

	if (!CPersonWorld::MayTake(uiWho, uiOffer))
	{
		return false;
	}
	psOffer = mpOffers->Get(uiOffer);
	if (mcFoodOrders.IsWaitingIn(uiWho) && (GetArea(psOffer->uiArea)->uiLot != GetHomeArea(uiWho)->uiLot))
	{
		return false;
	}
	if (mcWaiting.IsPastJam(uiWho, psOffer->sPlace) || mcAppointments.IsKeptFromMeeting(uiWho, uiOffer) || !GetBelongings()->HasForFun(psOffer, uiOffer))
	{
		return false;
	}
	uiService = GetServiceOf(psOffer->uiTask);
	if ((uiService == SV_None) || (GetArea(psOffer->uiArea)->uiArea != HA_Shop))
	{
		return true;
	}
	if (((uiService == SV_Bank) || (uiService == SV_Cars)) && (mcSteps.Get(uiWho)->sWant.uiOffer != uiOffer) && !mcShops.IsOpenStill(psOffer->uiArea, uiService))
	{
		return false;		//It'd be shut by the time that they were there.
	}
	return mcShops.IsOpen(psOffer->uiArea, uiService) && ((uiService == SV_Eating) || (uiService == SV_Stall) || (GetWorkArea(uiWho) == BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody takes money where there's nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SOffer*	psOffer;

	if (mcRounds.HasLost(uiWho))
	{
		return false;
	}
	if (((psStep->uiAct == PAC_Pay) || (psStep->uiAct == PAC_Bank) || (psStep->uiAct == PAC_SellCar) || (psStep->uiAct == PAC_BuyCar)) && (uiOffer != ITEM_NONE))
	{
		psOffer = mpOffers->Get(uiOffer);
		if ((GetArea(psOffer->uiArea)->uiArea == HA_Shop) && (GetServiceOf(psOffer->uiTask) != SV_None) && !mcShops.IsOpen(psOffer->uiArea, GetServiceOf(psOffer->uiTask)))
		{
			return false;
		}
	}
	if ((psStep->uiAct == PAC_BuyThing) && (mcVisitors.Find(uiWho) != NULL))
	{
		return BuyPresent(uiWho, mcVisitors.Find(uiWho));
	}
	return (psStep->uiAct == CAC_Air) ? mcRoomAir.SeeToAir(uiWho) : CPersonWorld::DoAct(uiWho, psStep, uiOffer);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's at the same in the same shop, by chance.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCompanion(uint16 uiWho)
{
	SDoing*	psDoing;
	SDoing*	psOther;
	uint16	uiShop;
	uint16	uiOther;
	uint16	uiFound;
	int16	iSeen;

	psDoing = mcSteps.Get(uiWho);
	if (psDoing->sWant.uiOffer == ITEM_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	uiOther = mcAppointments.Get(uiWho)->uiWith;
	if ((uiOther != BEHAVIOUR_NONE) && mcAppointments.HasMet(uiWho, uiOther) && mcAppointments.HasMet(uiOther, uiWho))
	{
		return uiOther;
	}
	uiShop = mpOffers->Get(psDoing->sWant.uiOffer)->uiArea;
	uiFound = BEHAVIOUR_NONE;
	iSeen = 0;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		psOther = mcSteps.Get(uiOther);
		if ((uiOther == uiWho) || (psOther->sWant.uiTask != psDoing->sWant.uiTask) || (psOther->sWant.uiOffer == ITEM_NONE) || (psOther->uiStep < NOT_AT_IT) || (mpOffers->Get(psOther->sWant.uiOffer)->uiArea != uiShop))
		{
			continue;
		}
		iSeen++;
		uiFound = (Random(1, iSeen) == 1) ? uiOther : uiFound;
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// What the people's world asks of the city, that one of its topics has the answer to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWashPrice(uint16 uiWho) { return mcShops.GetWashPrice(uiWho); }
uint32 CCityBehaviour::FindOffer(uint16 uiWho, uint16 uiTask) { return mcShops.FindOffer(uiWho, uiTask); }
bool CCityBehaviour::IsPutOff(uint16 uiWho, const SWant* psWant) { return mcWaiting.IsPutOff(uiWho, psWant); }
void CCityBehaviour::PutOff(uint16 uiWho, SWant* psWant) { mcWaiting.PutOff(uiWho, psWant); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetMinuteOfAll(void) { return (uint32)muiDay * MINUTES_IN_DAY + muiMinute; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetAreaCell(uint16 uiArea) { return GetPlaceCell(GetSpot(GetArea(uiArea)->uiFirstSpot)->sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever sent for something has it, and a shop's shelves are full again.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Deliver(uint16 uiWho)
{
	uint32	uiShelf;
	uint16	uiShop;

	CPersonWorld::Deliver(uiWho);
	mcFoodOrders.BringFood(uiWho);
	uiShop = mcShops.GetAt(GetPlace(uiWho));
	uiShelf = (uiShop != BEHAVIOUR_NONE) ? GetBelongings()->FindShelfOf(uiShop) : ITEM_NONE;
	if (uiShelf != ITEM_NONE)
	{
		GetBelongings()->FillShelf(uiShelf, GetBelongings()->GetSoldAt(uiShop));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's nothing to fetch where they work, if they came back there and not to one more stop.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Collect(uint16 uiWho)
{
	if (msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) == GetWork()->GetOf(uiWho)->uiWorkplace)
	{
		GetPerson(uiWho)->uiAtPost = muiNow;
		return true;
	}
	return CPersonWorld::Collect(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What they work as while they're at it, NULL if they aren't or it's somewhere that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* CCityBehaviour::GetWorkAtHand(uint16 uiWho) { return GetWork()->IsAtPost(uiWho) ? GetWorkOf(GetPerson(uiWho)->uiPost) : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're behind a counter with nobody there to serve, or by a machine that's broken.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithoutCustomers(uint16 uiWho)
{
	const SWorkKind*	psKind;
	uint16				uiRoom;

	psKind = GetWorkAtHand(uiWho);
	if ((psKind != NULL) && mcBroken.IsWorkBroken(uiWho))
	{
		return true;
	}
	if ((psKind == NULL) || (psKind->uiOpens == SV_None) || (GetTaskOf(uiWho) != PTA_Work))
	{
		return false;
	}
	uiRoom = GetRoomAt(GetPlace(uiWho));
	return (uiRoom != CITY_NONE) && !mcRoomsNow.HasCustomers(uiRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who guard something or are out on the beat.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnGuard(uint16 uiWho)
{
	const SWorkKind*	psKind;

	psKind = GetWorkAtHand(uiWho);
	return (psKind != NULL) && ((psKind->uiDress == PDR_Police) || (psKind->uiRoom == RK_Reception));
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've been at the step that they're at.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetMinutesAt(uint16 uiWho)
{
	return (uint16)(muiNow - mcSteps.Get(uiWho)->uiBegan);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of what goes on between those who are about: who walks with whom, looks on, talks, is at a door, argues and waits.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassStreet(void)
{
	SBlocked	sBlocked;
	size		ui;

	PassHeld();
	if (muiTicks % TOGETHER_TICKS == 0)
	{
		mcTogether.Pass();
	}
	if (muiTicks % ONLOOK_TICKS == 0)
	{
		mcOnlookers.Pass();
	}
	if (muiTicks % TALK_TICKS == 0)
	{
		mcTalks.Pass();
	}
	if (muiTicks % DOORS_TICKS == 0)
	{
		PassDoors();
	}
	mcMoods.PassQuarrels();
	mcMoods.PassPushes();
	for (ui = 0; ui < mcWalkers.NumBlocked(); ui++)
	{
		sBlocked = *mcWalkers.GetBlocked(ui);
		mcMoods.Meet(sBlocked.uiWho, sBlocked.uiOther);
	}
	if (muiTicks % WAITING_TICKS == 0)
	{
		mcWaiting.Pass();
		mcRoomsNow.PassCustomers();
		mcWaiting.PassSmokes();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An officer walks right beside whoever they're taking in, and not whom they've locked up before.  Those who go by car each get in.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassHeld(void)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < GetCases()->Num(); ui++)
	{
		psCase = GetCases()->Get(ui);
		if ((psCase->uiState == CS_Caught) && (psCase->uiOfficer != BEHAVIOUR_NONE) && IsArrestTask(GetTaskOf(psCase->uiOfficer)) && (mcSteps.Get(psCase->uiOfficer)->sWant.sReason.uiWho == psCase->uiWho) &&
			(GetTaskOf(psCase->uiWho) == PTA_BeHeld) && !GetCases()->SeatHeld(psCase) && mcWalkers.IsWalking(psCase->uiOfficer) && !mcWalkers.IsBeside(psCase->uiOfficer) &&
			!mcWalkers.WalkBeside(psCase->uiOfficer, psCase->uiWho))
		{
			mcWalkers.WaitForOther(psCase->uiOfficer, psCase->uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've come to be with that one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWith(uint16 uiWho, uint16 uiOther)
{
	return (IsVisitTask(GetTaskOf(uiWho)) && (GetThem(uiWho) == uiOther)) || mcAppointments.HasMet(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsVisitTask(uint16 uiTask) { return (uiTask == CTA_SeekOut) || (uiTask == PTA_KeepCompany) || (uiTask == PTA_Visit) || (uiTask == PTA_BringMeal); }


//////////////////////////////////////////////////////////////////////////
//
// Not somebody who's at work, on their way, in the bathroom or in bed: they wait until there's somebody with time for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanSeekOut(uint16 uiWho, uint16 uiOther)
{
	bool	bStays;

	if (mcVisitors.IsOut(uiOther) || !CPersonWorld::CanSeekOut(uiWho, uiOther) || mcWaiting.IsPastJam(uiWho, GetPlace(uiOther)) || mcWalkers.IsWalking(uiOther) || GetWork()->IsDue(uiOther, 0) || GetWork()->IsDue(uiOther, SOUGHT_SPARE))
	{
		return false;
	}
	bStays = IsHome(uiOther) || (!mcSteps.IsFree(uiOther) && IsTaskSocial(GetTaskOf(uiOther)));
	return bStays && (mcTalks.IsAtEase(uiOther) || (!mcWalkers.IsShown(GetPlace(uiOther)) && (mcSteps.IsFree(uiOther) || (mcSteps.Get(uiOther)->sWant.sReason.uiLevel == BL_Task))));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityTroubles* CCityBehaviour::GetTroubles(void) { return &mcTroubles; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityFights* CCityBehaviour::GetFightsSeen(void) { return &mcFights; }


//////////////////////////////////////////////////////////////////////////
//
// Where they are in WALK_UNITS, on the way or not.  How high up that is isn't known for whoever's not on their way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityBehaviour::GetFeet(uint16 uiWho)
{
	SCityFighter*	psFighter;
	SInt32Vec2		sFine;

	psFighter = mcFights.FindFighter(uiWho);
	if (psFighter != NULL)
	{
		sFine.Init(psFighter->sFeet.x / WALK_UNITS, psFighter->sFeet.y / WALK_UNITS);
		return SInt32Vec3(psFighter->sFeet.x, psFighter->sFeet.y, msParts.pcWays->GetFloorHeight(sFine, mcFights.FindOf(uiWho)->iStorey));
	}
	if (mcWalkers.IsSeen(uiWho))
	{
		return mcWalkers.Get(uiWho)->sPlace;
	}
	sFine = GetPlaceFine(GetPlace(uiWho));
	return GetFineMiddle(sFine, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're a young child, carry a baby or have a child beside them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasChildAlong(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	if ((GetTended(uiWho) != BEHAVIOUR_NONE) || (GetYears(uiWho) < ALONE_YOUNGER))
	{
		return true;
	}
	for (ui = 0; ui < mcWalkers.NumAtSides(); ui++)
	{
		uiOther = mcWalkers.GetAtSide(ui);
		if (mcWalkers.IsBeside(uiOther) && (mcWalkers.Get(uiOther)->uiBeside == uiWho) && (GetCreature(uiOther)->uiAge == CAG_Child))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whom one of somebody's ties is to, if they like them and are liked back at least so much.  BEHAVIOUR_NONE if not.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast)
{
	SCreatureTie*	psTie;

	psTie = mpTies->Get(uiWho, uiTie);
	return ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TIE_LIKED) && IsWell(psTie->uiWho) && (mpTies->GetFeeling(psTie->uiWho, uiWho) >= iBackLeast)) ? psTie->uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What they've been asked along for comes among what they'd do, until they've done it or whoever asked isn't at it any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindWant(uint16 uiWho, SWant* psWant)
{
	SInvite*	psInvite;
	SWant		sWant;

	if (mcVisitors.Find(uiWho) != NULL)
	{
		FindVisitorWant(uiWho, mcVisitors.Find(uiWho), psWant);
		return;
	}
	CPersonWorld::FindWant(uiWho, psWant);
	psInvite = mcInvites.Get(uiWho);
	if ((psInvite->uiTask != BEHAVIOUR_NONE) && (psWant->sReason.uiLevel != BL_Reaction) && mcInvites.FindWant(uiWho, &sWant))
	{
		KeepStronger(psWant, &sWant);
		DressFirst(uiWho, psWant);
	}
	mcAppointments.FindWant(uiWho, psWant);
	FindSupper(uiWho, psWant);
	FindBreakfast(uiWho, psWant);
	FindToiletFirst(uiWho, psWant);
	FindOutdoors(uiWho, psWant);
	FindBusking(uiWho, psWant);
	GetGangs()->FindWant(uiWho, psWant);
	FindSnack(uiWho, psWant);
	mcFoodOrders.FindSentMeal(uiWho, psWant);
	FindFamily(uiWho, psWant);
	mcInvites.FindVisit(uiWho, psWant);
	FindOuting(uiWho, psWant);
	mcBroken.FindMending(uiWho, psWant);
	mcRoomAir.FindWant(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SettleBefore(uint16 uiWho)
{
	if ((mcInvites.Get(uiWho)->uiTask != BEHAVIOUR_NONE) && mcInvites.IsOver(uiWho))
	{
		mcInvites.Get(uiWho)->Init();
	}
	mcAppointments.Settle(uiWho);
	mcFoodOrders.SendForFood(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody waits any longer once they've met, unless they're to talk there, or once it's come to nothing.  They get up in time for it.
// Whoever drives people waits for them, and a courier only until somebody has sent for something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SAppointment*	psAppointment;

	if ((GetTaskOf(uiWho) == PTA_GoToBed) && mcAppointments.IsTimeToGetUp(uiWho))
	{
		return true;
	}
	if (IsAwaitingAmbulanceTask(GetTaskOf(uiWho)) || (GetTaskOf(uiWho) == PTA_BeCarried))
	{
		return mcGivenLifts.FindLiftOf(uiWho) == NULL;
	}
	if (IsFareTask(GetTaskOf(uiWho)) && (mcGivenLifts.IsCalledFor(uiWho) || (psStep->uiState == 1)))
	{
		return (psStep->uiState == 0) || mcGivenLifts.IsFareHere(uiWho);
	}
	if (IsAlongTask(GetTaskOf(uiWho)))
	{
		return IsDoneOut(GetThem(uiWho));
	}
	if ((GetTaskOf(uiWho) == PTA_Deliver) && mcRounds.IsCourier(uiWho) && (mcFoodOrders.CountWaitingFor(GetWork()->GetOf(uiWho)->uiWorkplace) > 0))
	{
		return true;
	}
	if (GetTaskOf(uiWho) != PTA_MeetUp)
	{
		return CPersonWorld::IsEnough(uiWho, psStep, uiOffer);
	}
	psAppointment = mcAppointments.Get(uiWho);
	return (psAppointment->uiWith == BEHAVIOUR_NONE) || (psAppointment->bMet && (psAppointment->uiTask != BEHAVIOUR_NONE));
}
