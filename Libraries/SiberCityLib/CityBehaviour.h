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
#ifndef __CITY_BEHAVIOUR_H__
#define __CITY_BEHAVIOUR_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Chars.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "ProceduralLib/PersonWorld.h"
#include "BusCrews.h"
#include "CityAppointments.h"
#include "CityBelongings.h"
#include "CityBreaking.h"
#include "CityBurglaries.h"
#include "CityBusinesses.h"
#include "CityCars.h"
#include "CityAccidents.h"
#include "CityCarThefts.h"
#include "CityCases.h"
#include "CityChildren.h"
#include "CityCrimes.h"
#include "CityDoors.h"
#include "CityDrives.h"
#include "CityEstate.h"
#include "CityFamilies.h"
#include "CityFeuds.h"
#include "CityFights.h"
#include "CityFoodOrders.h"
#include "SentThings.h"
#include "CityGaits.h"
#include "CityGangs.h"
#include "CityGrief.h"
#include "CityHomes.h"
#include "CityHurt.h"
#include "CityInvites.h"
#include "CityJobs.h"
#include "CityLayers.h"
#include "CityLosing.h"
#include "CityMeals.h"
#include "CityMoney.h"
#include "CityMoods.h"
#include "CityOnlookers.h"
#include "CityOnCall.h"
#include "CityOutdoors.h"
#include "CityPastimes.h"
#include "CityPicnics.h"
#include "CityOwners.h"
#include "CityOwning.h"
#include "CityParts.h"
#include "CityPeopleFormat.h"
#include "CityPrison.h"
#include "CityProtection.h"
#include "CityRegulars.h"
#include "CityRoomAir.h"
#include "CityRounds.h"
#include "CityShops.h"
#include "CityShots.h"
#include "CitySpots.h"
#include "CityTalks.h"
#include "CityTogether.h"
#include "CityTroubles.h"
#include "CityVisitors.h"
#include "CityWaiting.h"
#include "CityWalkers.h"
#include "CityWayTimes.h"
#include "CityWeapons.h"
#include "CityWork.h"
#include "DoorCodes.h"
#include "GivenLifts.h"
#include "CityBins.h"
#include "VendingMachines.h"
#include "CarPools.h"
#include "HomeThings.h"
#include "OutsiderWork.h"
#include "WorkMovements.h"
#include "OwnedVehicles.h"
#include "PeoplePlan.h"
#include "PeopleShown.h"
#include "PersonWear.h"
#include "ReportLink.h"
#include "RoomsNow.h"
#include "StandingPlaces.h"
#include "StationBuskers.h"
#include "StationStaff.h"
#include "WindowClimbs.h"


#define OUTING_MINUTES	120		//They don't set out for fun when they're due somewhere sooner than this.
#define JAM_MINUTES		12		//That a way that was blocked has to have been clear for until they go back that way.
#define TOGETHER_TICKS	8		//Between looks for who could walk together.
#define ONLOOK_TICKS	4		//Between looks at who's arguing or fighting.
#define DOORS_TICKS		4		//Between looks at who's at a door that they can't open.
#define TALK_TICKS		2		//Between looks for who meets somebody they know on their way,
#define TALK_LOOKS		32		//and for who has somebody to talk to where they are.
#define WAY_AS_RECKONED	16		//Of how long a way takes, that it takes what's reckoned.


//What somebody is whatever they do.  None of it changes but their bed and how long their way takes, until somebody else has their number.
struct SPersonRecord
{
	uint32		uiGiven;	//The number that gave them their given name and their look.  A newcomer has one that nobody's had.
	uint32		uiBed;		//The spot they sleep at.
	uint16		uiNamed;	//Whose number gave them their family name.  They keep it wherever they live.
	uint8		uiLonger;	//How long their way to work or to school takes, in WAY_AS_RECKONED-ths of what's reckoned.
	SPersonWear	sWear;

	void	Init(uint32 uiNewGiven, uint16 uiNewNamed, const SPersonWear* psWear);
};

DATA_OF_FIXED_WIDTH(SPersonRecord, 28);


//What somebody's in the middle of with others.
struct SPersonNow
{
	SCityMood		sMood;
	SCityJam		sJam;
	uint16			uiSpare;
	SCompany		sCompany;
	SOnlooker		sOnlooker;
	STalk			sTalk;
	SInvite			sInvite;
	uint16			uiSpareToo;
	SAppointment	sAppointment;

	void	Init(void);
};

DATA_OF_FIXED_WIDTH(SPersonNow, 120);


//What a city's people do beside what any do.
enum ECityTask
{
	CTK_Air = PTA_Own,		//They open a window or switch a fan on, or see to it that it's shut or off again.
};


enum ECityAct
{
	CAC_Air = PAC_Own,		//CCityRoomAir::SeeToAir.
};


//Everyone who lives in a city, and all they do: the last of behaviour's layers (ProceduralLib), whose places are the
//city's lots, rooms and streets, and whose offers are made by what stands in its homes.
//
//Everybody's needs, ties, money and tasks are brought up to date once a minute.  Those who go from one building to
//another walk there (CCityWalkers), and so does anyone who's near what's being watched, indoors too; the rest are
//somewhere else after as long as it would take.
class CCityBehaviour : public CPersonWorld
{
friend class CCityDrives;
friend class CBusCrews;
friend class CCityVisitors;
friend class CStationBuskers;
CONSTRUCTABLE(CCityBehaviour);
DESTRUCTABLE(CCityBehaviour);
protected:
	SCityParts						msParts;
	CArrayTemplate<SPersonNow>		masNow;			//By who they are.
	uint32							muiTicks;
	uint32							muiMinuteAt;	//The tick that this minute began at.
	CArrayTemplate<SPersonRecord>	masRecords;		//By who they are.
	CArrayTemplate<SHomeHolders>	masHolders;		//By dwelling.
	CArrayTemplate<uint16>			mauiArrived;
	Ptr<CBehaviourStepper>			mpStepper;
	bool							mbRunningUp;	//Time's going by before anyone's watching: nobody's walk is worked out.  Never so when it's saved.
	CCityWalkers					mcWalkers;
	CStandingPlaces					mcStanding;
	COutsiderWork					mcOutsiders;
	CCityTroubles					mcTroubles;
	CCityFights						mcFights;		//Those that are watched.
	CPeopleShown					mcShown;
	CHomeThings						mcThings;
	COwnedVehicles					mcVehicles;
	CCityDrives						mcDrives;
	CBusCrews						mcCrews;
	CStationStaff					mcStaff;
	CCityVisitors					mcVisitors;
	CCityRegulars					mcRegulars;
	CStationBuskers					mcBuskers;
	CGivenLifts						mcGivenLifts;
	CDoorCodes						mcCodes;
	CCityOwners						mcOwners;
	CCityMoney						mcMoney;
	CCityLayers						mcLayers;
	CRoomsNow						mcRoomsNow;		//Who's in them, and their blinds.
	CCityRoomAir					mcRoomAir;		//What's open and on in them, how hot it is, and who sees to it.
	CCityFoodOrders					mcFoodOrders;
	CSentThings						mcSent;
	CCityBins						mcBins;
	CVendingMachines				mcMachines;
	CCarPools						mcPools;
	CCityShops						mcShops;
	CCityRounds						mcRounds;
	CCityBusinesses					mcBusinesses;
	CCityWaiting					mcWaiting;
	CCityGaits						mcGaits;
	CCityMoods						mcMoods;
	CCityTalks						mcTalks;
	CCityTogether					mcTogether;
	CCityOnlookers					mcOnlookers;
	CCityInvites					mcInvites;
	CCityAppointments				mcAppointments;
	CCityDoors						mcDoors;
	CCityOwning						mcOwning;
	CCityChildren					mcChildren;
	CCityMeals						mcMeals;
	CCityOnCall						mcOnCall;
	CCityOutdoors					mcOutdoors;
	CCityPastimes					mcPastimes;
	CCityPicnics					mcPicnics;
	CCityCars						mcCars;
	CCityWayTimes					mcWayTimes;
	CCitySpots						mcSpots;
	CBrokenThings					mcBroken;
	CStolenCars						mcStolenCars;
	CCityAccidents					mcAccidents;
	CCityFamilies					mcFamilies;
	CCityProtection					mcProtection;
	CCityShots						mcShots;

public:
	void				Init(const SCityParts* psParts, CPeoplePlan* pcPlan, uint16 uiMinute);
	void				Class(void) override;
	void				Free(void) override;
	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;
	bool				GoOn(const SCityParts* psParts, CFileReader* pcFile);
	bool				WriteNow(CFileWriter* pcFile);
	const SCityParts*	GetParts(void);
	void				Tick(void);
	void				SetShown(SInt32Vec2 sMiddle, int32 iFar);
	void				NextMinute(void) override;
	uint32				GetTicks(void);
	bool				IsRunningUp(void);
	void				SetRunningUp(bool bRunningUp);
	uint32				GetTicksInMinute(void);
	bool				IsMinuteOver(void);			//The next tick is the next minute's first.
	uint32				GetMinuteOfAll(void);

	//Its topics.
	CCityHurt*			GetHurt(void);
	CCityPrison*		GetPrison(void);
	CCityGangs*			GetGangs(void);
	CCityFeuds*			GetFeuds(void);
	CCityGrief*			GetGrief(void);
	CCityLosing*		GetLosing(void);
	CCityWork*			GetWork(void);
	CCityCases*			GetCases(void);
	CCityCrimes*		GetCrimes(void);
	CCityBurglaries*	GetBurglaries(void);
	CCityJobs*			GetJobs(void);
	CCityWeapons*		GetWeapons(void);
	CCityBelongings*	GetBelongings(void);
	CCityEstate*		GetEstate(void);
	CCityWalkers*		GetWalkers(void);
	CStandingPlaces*	GetStanding(void);
	CPeopleShown*		GetPeopleShown(void);
	COutsiderWork*		GetOutsiders(void);
	CCityLayers*		GetLayers(void);
	CCityTroubles*		GetTroubles(void);
	CCityFights*		GetFightsSeen(void);
	CWindowsNow*		GetWindows(void);
	CFansNow*			GetFans(void);
	CRoomAir*			GetAir(void);
	CRoomHeats*			GetHeats(void);
	COwnedVehicles*		GetVehicles(void);
	CCityShots*			GetShots(void);
	CCityShops*			GetShops(void);
	CCityRounds*		GetRounds(void);
	CCityBusinesses*	GetBusinesses(void);
	CCityWaiting*		GetWaiting(void);
	CCityGaits*			GetGaits(void);
	CCityMoods*			GetMoods(void);
	CCityTalks*			GetTalks(void);
	CCityTogether*		GetTogether(void);
	CCityOnlookers*		GetOnlookers(void);
	CCityInvites*		GetInvites(void);
	CCityAppointments*	GetAppointments(void);
	CCityDoors*			GetDoors(void);
	CCityOwning*		GetOwning(void);
	CCityChildren*		GetChildren(void);
	CCityMeals*			GetMeals(void);
	CCityOnCall*		GetOnCall(void);
	CCityOutdoors*		GetOutdoors(void);
	CCityPastimes*		GetPastimes(void);
	CCityPicnics*		GetPicnics(void);
	CCityCars*			GetCars(void);
	CCityWayTimes*		GetWayTimes(void);
	CCitySpots*			GetSpots(void);
	CBrokenThings*		GetBrokenThings(void);
	CRoomsNow*			GetRoomsNow(void);
	CCityRoomAir*		GetRoomAir(void);
	CCityFamilies*		GetFamilies(void);
	CCityFoodOrders*	GetFoodOrders(void);
	CSentThings*		GetSent(void);
	CCityBins*			GetBins(void);
	CVendingMachines*	GetMachines(void);
	CCarPools*			GetPools(void);
	CStolenCars*		GetStolenCars(void);
	CCityAccidents*		GetAccidents(void);
	CGivenLifts*		GetGivenLifts(void);
	CCityProtection*	GetProtection(void);
	CCityDrives*		GetDrives(void);
	CBusCrews*			GetCrews(void);
	CStationStaff*		GetStaff(void);
	CCityVisitors*		GetVisitors(void);
	CCityRegulars*		GetRegulars(void);
	CStationBuskers*	GetBuskers(void);
	CDoorCodes*			GetCodes(void);
	CHomeThings*		GetHomeThings(void);
	CCityOwners*		GetOwners(void);
	CCityMoney*			GetMoney(void);

	//What the people's world asks of the city.
	const STaskKind*	GetTask(uint16 uiTask) override;
	uint8				GetDecider(void) override;
	void				TakeSeenTurn(uint16 uiWho) override;
	uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				IsHome(uint16 uiWho) override;
	bool				IsHoldingOn(uint16 uiWho) override;
	bool				IsNearby(uint16 uiWho, uint16 uiOther) override;
	uint8				GetPlaceSafety(uint16 uiWho) override;
	uint8				GetDaysWell(uint16 uiWho) override;
	void				LookAround(uint16 uiWho, CChooser* pcChooser) override;
	uint16				GetPrice(uint32 uiOffer) override;
	uint8				GetAmount(uint16 uiWho, SOffer* psOffer) override;
	bool				IsServed(uint16 uiWho) override;
	uint32				FindBedToRest(uint16 uiWho) override;
	bool				DressFor(uint16 uiWho, uint8 uiDress) override;
	void				Settle(uint16 uiHousehold) override;
	bool				MayTake(uint16 uiWho, uint32 uiOffer) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	uint32				FindOffer(uint16 uiWho, uint16 uiTask) override;
	uint16				FindCompanion(uint16 uiWho) override;
	bool				CanSeekOut(uint16 uiWho, uint16 uiOther) override;
	void				FindWant(uint16 uiWho, SWant* psWant) override;
	uint16				GetWashPrice(uint16 uiWho) override;
	uint16				FindDetective(SPlace sTo) override;
	bool				MayFight(uint16 uiWho) override;
	bool				MayPair(uint16 uiWho, uint16 uiOther) override;
	bool				IsLetByBed(uint16 uiDwelling) override;
	bool				FindDwellingPlace(uint16 uiDwelling, SPlace* psDest) override;
	void				LearnWays(uint16 uiHousehold) override;
	bool				IsCarToFetch(uint16 uiHousehold) override;
	bool				TakeCarBack(uint16 uiWho) override;
	uint16				FindKeeper(SCrime* psCrime, bool* pbGuard) override;
	uint16				GetRunThere(uint16 uiWho, SPlace sTo) override;
	void				ShutOut(uint16 uiWho, uint16 uiHousehold) override;
	void				Deliver(uint16 uiWho) override;
	void				EatSent(uint16 uiWho) override;
	void				SatAlong(uint16 uiWho) override;
	uint8				GetUrgency(uint16 uiWho, uint8 uiNeed) override;
	bool				Collect(uint16 uiWho) override;
	bool				HasBinNear(uint16 uiWho) override;
	void				Throw(uint16 uiWho) override;
	bool				Load(uint16 uiWho) override;
	void				Unload(uint16 uiWho) override;
	uint8				GetShoppingMost(uint16 uiWho) override;
	bool				IsMore(uint16 uiWho) override;
	bool				TakeFare(uint16 uiWho) override;
	void				PutDownFare(uint16 uiWho) override;
	uint16				GetCarCost(uint16 uiHousehold) override;
	bool				IsCarToSell(uint16 uiHousehold) override;
	bool				IsTimeToBuyCar(uint16 uiHousehold) override;
	bool				SellCar(uint16 uiWho) override;
	bool				BuyCar(uint16 uiWho) override;
	void				MoneyMoved(uint16 uiHousehold, uint16 uiWho, int32 iMoney, EMoneyWith eWith) override;
	void				HomeTraded(uint16 uiDwelling, int32 iMoney) override;
	bool				IsLoanToBeHad(uint16 uiHousehold, int32 iMoney) override;
	SPlace				GetSafePlace(uint16 uiWho) override;
	void				Stopped(uint16 uiWho) override;
	bool				IsPutOff(uint16 uiWho, const SWant* psWant) override;
	void				MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest) override;

	uint16				GetNamed(uint16 uiWho);	//Whose number gave them their family name.
	uint16				GetCrewOf(uint16 uiVehicle, int32 iShift);
	SInt32Vec2			GetWhereabouts(uint16 uiWho);
	SPersonRecord*		GetRecord(uint16 uiWho);
	SPersonRecord*		AddRecord(void);
	SPersonNow*			GetPersonNow(uint16 uiWho);
	SPersonWear*		GetLook(uint16 uiWho);
	uint32				GetBed(uint16 uiWho);
	SHomeHolders*		GetHolders(uint16 uiDwelling);
	void				AddHolders(SHomeHolders* psHolders);
	SInt32Vec2			GetDwellingCell(uint16 uiDwelling);
	uint16				GetLotOfPost(uint16 uiPost);
	uint16				GetLotOfJob(uint16 uiWho);
	const SWorkKind*	GetWorkOf(uint16 uiPost);
	const SWorkKind*	GetWorkAtHand(uint16 uiWho);
	EWorkMovement		GetMovementAtWork(uint16 uiWho);
	uint16				FindWorkshopPlace(uint16 uiWho, uint16 uiVehicle);
	uint16				GetWhoseCar(uint16 uiVehicle);
	uint16				GetFare(uint16 uiWho, bool bTrain);
	SHomeArea*			GetHomeArea(uint16 uiWho);
	uint16				GetTaskOf(uint16 uiWho);
	SInt32Vec3			GetFeet(uint16 uiWho);
	uint16				GetMinutesAt(uint16 uiWho);
	uint16				GetRoomAt(SPlace sPlace);
	SRoomSpot*			GetSpot(uint32 uiSpot);
	uint16				GetTended(uint16 uiWho);
	size				NumOut(void);
	size				NumAtPosts(void);
	size				NumAsleep(void);
	SHomeArea*			GetArea(size uiArea);
	SInt32Vec2			GetAreaCell(uint16 uiArea);
	SInt32Vec2			GetHomeCell(uint16 uiWho);
	SCityLot*			GetLot(size uiLot);
	uint16				GetWorkArea(uint16 uiWho);
	uint16				GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast);
	bool				FindPitch(uint16 uiWho, SPlace* psDest);
	void				FindPhone(uint16 uiWho, SStepAt* psAt);
	bool				IsHeld(uint16 uiBaby);
	bool				IsShutIn(uint16 uiWho);
	bool				IsDetective(SPost* psPost);
	bool				IsVanToSteal(uint16 uiVehicle);
	void				EmptyVan(SStolenCar* psCar);
	bool				SellPainted(SStolenCar* psCar);
	void				BringOrnaments(void);
	bool				CanPayToRide(uint16 uiWho);
	bool				IsInStreet(uint16 uiWho);
	bool				CanSing(uint16 uiWho);
	bool				WouldTakeTo(uint16 uiWho, uint16 uiOther);
	void				RideTogether(uint16 uiWho, uint16 uiOther);
	bool				IsDodger(uint16 uiWho);
	bool				IsHurryingTo(uint16 uiWho);
	bool				IsOnGround(uint16 uiWho);
	bool				IsOnGuard(uint16 uiWho);
	bool				IsWithin(uint16 uiWho, uint16 uiOther, int32 iFar);
	bool				IsWithoutCustomers(uint16 uiWho);
	bool				IsGoing(uint16 uiWho);
	uint16				GetWhoIsAt(uint32 uiSpot);
	bool				IsVisitTask(uint16 uiTask);
	bool				IsWith(uint16 uiWho, uint16 uiOther);
	bool				IsNightMedics(uint16 uiPost);
	bool				IsPrivate(uint16 uiWho);
	bool				IsOutOfReach(uint16 uiWho);
	bool				IsDark(void);
	bool				HasPhone(uint16 uiWho, uint16 uiArea, SStepAt* psAt);
	void				TakeOverStall(uint16 uiWho, uint16 uiArea);
	void				FitNursery(uint16 uiHousehold);
	bool				LikesOwnSex(uint16 uiWho);
	bool				IsDueSoon(uint16 uiWho);
	void				MoveLoan(uint16 uiBank, int32 iMoney);
	void				Follow(uint16 uiWho);
	bool				IsOnBeat(uint16 uiWho);
	bool				IsDueAbout(uint16 uiWho);
	void				StartWalks(void);
	void				MakeStations(void);
	bool				ReadNow(CFileReader* pcFile);
	void				SetRents(void);

protected:
	bool				StartTurn(uint16 uiWho) override;
	void				EndTurn(uint16 uiWho) override;
	void				SettleBefore(uint16 uiWho) override;
	void				FindWants(uint16 uiFrom, uint16 uiEnd) override;
	void				NewTopics(void) override;
	void				PutOff(uint16 uiWho, SWant* psWant) override;

	uint16				GetPaidArea(uint16 uiWho);
	static void			ShareWants(void* pvWants, size uiFrom, size uiEnd);
	void				InitUnsaved(void);
	void				SetParts(const SCityParts* psParts);
	void				CountPassing(void);
	bool				GetHoursAlone(uint16 uiHousehold, STimetableEntry* psDest);
	uint16				FindCot(uint16 uiBaby);
	void				ShareBeds(uint16 uiHousehold);
	bool				HasPartnerHere(uint16 uiWho);
	void				FindStanders(void);
	void				PassStreet(void);
	void				PassHeld(void);
	void				PassFightsSeen(void);
	void				WatchFight(SFight* psFight);
	void				PassRide(uint16 uiWho);
	bool				WouldTalkAboard(uint16 uiWho, uint16 uiOther);
	void				FindBusking(uint16 uiWho, SWant* psWant);
	bool				IsSeenWithout(SRideTaken* psTaken);
	void				RideWithout(SRideTaken* psTaken);
	void				FindVisitorWant(uint16 uiWho, SCityVisitor* psVisitor, SWant* psWant);
	bool				BuyPresent(uint16 uiWho, SCityVisitor* psVisitor);
	void				PayFares(void);
	bool				PayFare(uint16 uiWho, uint16 uiFare);
	void				PickUpWalk(uint16 uiWho);
	void				FindGoing(void);
	uint16				FindOfficerNear(uint16 uiWho);
	uint32				FindCallBox(SInt32Vec2 sFrom);
};


#endif // __CITY_BEHAVIOUR_H__

