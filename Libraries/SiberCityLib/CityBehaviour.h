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
#include "ProceduralLib/BehaviourStepper.h"
#include "ProceduralLib/PersonWorld.h"
#include "BaseLib/Chars.h"
#include "CityFights.h"
#include "CityHomes.h"
#include "CityGangs.h"
#include "CityLayers.h"
#include "CityPeopleFormat.h"
#include "CityTroubles.h"
#include "CityVisitors.h"
#include "CityRegulars.h"
#include "StationBuskers.h"
#include "CityWalkers.h"
#include "BusCrews.h"
#include "CityMoney.h"
#include "CityOwners.h"
#include "CityParts.h"
#include "DoorCodes.h"
#include "HomeThings.h"
#include "CityDrives.h"
#include "OutsiderWork.h"
#include "OwnedVehicles.h"
#include "StandingPlaces.h"
#include "StationStaff.h"
#include "PeoplePlan.h"
#include "PeopleShown.h"
#include "PersonWear.h"
#include "ReportLink.h"
#include "RoomAir.h"
#include "RoomHeats.h"
#include "WindowsNow.h"
#include "WindowClimbs.h"


#define OUTING_MINUTES	120		//They don't set out for fun when they're due somewhere sooner than this.
#define JAM_MINUTES		12		//That a way that was blocked has to have been clear for until they go back that way.
#define TOGETHER_TICKS	8		//Between looks for who could walk together.
#define ONLOOK_TICKS	4		//Between looks at who's arguing or fighting.
#define COURIER_COMES	150		//Minutes until a courier has brought what somebody sent for, or about,
#define COURIER_MINUTES	160		//and how long before they stop work they still set out.
#define COURIER_RIDE	90		//Minutes from where the scooter stands to the door, on a clear road, at most.
#define COURIER_WALK	40		//Game cells from where they park to the door, at most.
#define BLINDS_DOWN		16		//How far down a blind goes, and the ticks that it takes.
#define DOORS_TICKS		4		//Between looks at who's at a door that they can't open.
#define TALK_TICKS		2		//Between looks for who meets somebody they know on their way,
#define TALK_LOOKS		32		//and for who has somebody to talk to where they are.
#define WAY_AS_RECKONED	16		//Of how long a way takes, that it takes what's reckoned.


//Who walks with whom.
struct SCompany
{
	SPlace	sGoal;		//Of the trip that uiWaited is of.
	uint32	uiLed;		//The tick that somebody was last found to be at their side, or they at somebody's,
	uint32	uiWaits;	//and that they last waited, or were waited for.  0 if they don't.
	uint16	uiWaited;	//Ticks.

	void	Init(void);
};


//What somebody in their way has made of someone.
enum ECityMood
{
	CMO_None,
	CMO_Angry,
	CMO_Cowed,
	CMO_FedUp,		//With waiting behind others.
	CMO_Pushed,		//By somebody who got up out of the road.
};


//How someone takes those in their way, for as long as they're seen.  It isn't saved.
struct SCityMood
{
	uint8	uiMood;			//ECityMood,
	uint8	uiAnger;		//of 100, for an argument,
	uint16	uiAbout;		//whom with, or BEHAVIOUR_NONE,
	uint32	uiUntil;		//and the tick that it's over.
	uint32	uiFearUntil;	//The tick that they feel as safe again as they did.
	uint16	uiWaited;		//Seconds that they've been behind others, more or less.

	void	Init(void);
};


//Where somebody gave up waiting behind others.
struct SCityJam
{
	SPlace	sTurned;		//Where they were themselves,
	SPlace	sBlocked;		//who was in the way,
	SPlace	sGoal;			//and where they were going.
	bool	bOnStair;		//One of the two was on a stair.
	uint16	uiUntil;		//They don't go back that way before this minute,
	bool	bAvoided;		//if this is so.
	bool	bDoor;			//Nobody let them in: only what's inside is put off.

	void	Init(void);
};


//What somebody on their way does about trouble that they've seen.
enum EOnlook
{
	OL_Nothing,
	OL_Watches,		//From a few steps off, once they're there.
	OL_KeepsOff,
	OL_GoesRound,	//They've turned off already.
};


//The last trouble that somebody saw.  It isn't saved.
struct SOnlooker
{
	SPlace	sGoal;		//Where they were going then.
	uint32	uiFrom;		//The tick,
	uint32	uiUntil;	//and the one that they go on at, or 0 while it's not over.
	uint16	uiNumber;	//The trouble's, or TROUBLE_NONE.
	uint8	uiKind;		//ECityTrouble.
	uint8	uiDoes;		//EOnlook.

	void	Init(void);
};


//Whom somebody's talking to.  It isn't saved.
struct STalk
{
	uint16	uiWith;		//Or BEHAVIOUR_NONE.
	uint32	uiFrom;		//The tick that they began,
	uint32	uiUntil;	//the one that they've said it all by,
	uint32	uiNext;		//and the first that they'd talk to somebody again.
	bool	bStreet;	//They stopped on their way for it.

	void	Init(void);
};


//What somebody has sent for to eat, or what a courier takes to them without being asked.
struct SFoodOrder
{
	uint32	uiSince;	//The minute of all that they sent for it, or that it came.
	uint16	uiWho;
	uint16	uiShop;		//The area that it's from.
	uint16	uiCourier;	//Who has it with them, or BEHAVIOUR_NONE while it waits to be taken.
	bool	bHome;		//Rather than at work.
	bool	bBrought;	//It's there, and paid for.
};


//What somebody's been asked along for.  It isn't saved: whoever's at it already goes on with it.
struct SInvite
{
	uint16	uiBy;
	uint16	uiTask;		//BEHAVIOUR_NONE if they haven't.
	uint16	uiShop;		//The area, or BEHAVIOUR_NONE at home.
	uint16	uiUntil;	//The minute that they don't mean to any more,
	bool	bBegun;		//unless they've begun.

	void	Init(void);
};


//A friend that somebody's to meet later in the day, and each of the two has the other's.  It isn't saved.
struct SAppointment
{
	uint16		uiWith;		//BEHAVIOUR_NONE if there's none.
	uint16		uiTask;		//What they go in for, or BEHAVIOUR_NONE if they only talk where they meet.
	uint16		uiShop;		//Where, or BEHAVIOUR_NONE.
	SInt32Vec2	sCell;		//The game cell that they meet in, out of doors.
	uint16		uiAt;		//The minute that they said,
	uint16		uiMet;		//and the one that they met in.
	bool		bMet;
	bool		bIn;		//They've begun what they met for.
	bool		bCounted;	//It's done them good.

	void	Init(void);
};


//Minutes to where somebody could meet a friend.
struct SMeetWays
{
	uint16	uiFromHome;
	uint16	uiFromPost;
	uint16	uiToPost;	//From home.
};


//Why somebody can open a door, whichever's the first that's so.
enum EKnownDoor
{
	KD_Not,
	KD_NoLock,		//As anybody can.
	KD_Lives,
	KD_Works,		//Or goes to school there.
	KD_GoesThrough,	//To get to where they live or work.
	KD_Told,
	KD_Toilet,		//They serve at a stall, and use the one there.
	KD_Sleeps,		//In another room of a building of pods or bunks, which has the one code.
	KD_Caretaker,
	KD_LetIn,		//The police and medics are, by caretakers.
	KD_Partner,		//Who lives there.
	KD_MovesIn,		//They're about to.
	KD_BrokeIn,		//They've got it open without.
};


//A room's windows'.
struct SRoomBlinds
{
	bool	bDown;		//They are, or on their way.
	uint32	uiMoved;	//The tick that they began to at.
};


//What's known of somebody only for as long as the city's open: none of it is saved.
struct SPersonNow
{
	SCityMood		sMood;
	SCityJam		sJam;
	SCompany		sCompany;
	SOnlooker		sOnlooker;
	STalk			sTalk;
	SInvite			sInvite;
	SAppointment	sAppointment;

	void	Init(void);
};


//Two who stand before each other, and who'll give way.
struct SCityQuarrel
{
	uint16	uiWho;			//Gives way.
	uint16	uiOther;
	uint16	uiTicks;		//Until they do.
	bool	bFight;			//They don't: the other goes for them.
};


//Somebody who's to be driven by whoever does that for their work, until they've set off.
struct SLift
{
	SWant		sWant;		//What they're going for.
	uint32		uiSince;	//Minutes of the city.
	uint16		uiWho;
	uint16		uiDriver;
	uint16		uiVehicle;
	uint16		uiCaller;	//Who's on their way to a telephone for them, or BEHAVIOUR_NONE once whoever drives knows.
	SInt32Vec2	sMeet;		//Where in the streets they meet.
	bool		bFetched;	//It comes to near where they are.
	bool		bWard;		//Whoever drives an ambulance brings them to a bed on a stretcher.
	bool		bDriven;	//It has been on its way to them.
	bool		bMet;		//They're with whoever drives,
	bool		bGoing;		//and on their way to get in.
};


//Somewhere that corporations pay to be shown.
struct SBoard
{
	SInt32Vec2	sCell;
	uint16		uiLot;		//Of the building it's on, or CITY_NONE for the city's own.
	uint16		uiPrice;	//A week.
};


//What a city's people do beside what any do.
enum ECityTask
{
	CTK_Air = PTA_Own,		//They open a window or switch a fan on, or see to it that it's shut or off again.
};


enum ECityAct
{
	CAC_Air = PAC_Own,		//CCityBehaviour::SeeToAir.
};


//How the air in a room is to whoever's there.
enum EAirNeed
{
	AN_None,
	AN_Hot,
	AN_Smoky,
	AN_Good,		//Nothing that's open or on is needed any more.
};


//Somebody who's on their way to a window or a fan.
struct SAirErrand
{
	uint16	uiWho;
	uint16	uiRoom;
	uint32	uiWhich;		//Of the city's fans, or of its windows.
	uint32	uiSince;		//The minute that they were sent, or that they couldn't get to it.
	bool	bFan;
	bool	bOn;			//Or open.
	bool	bFailed;		//They couldn't.
	uint8	uiPad;
};


//A home's television or a machine in a works that has to be mended.
struct SBrokenThing
{
	uint32	uiItem;			//ITEM_NONE for a machine,
	uint32	uiMachine;		//which of CHomeThings's it is.
	uint16	uiHousehold;	//That has it.  BEHAVIOUR_NONE for a machine.
	uint16	uiSince;		//The day it broke,
	uint16	uiAsk;			//and that whoever pays for it sends for somebody.
	uint16	uiMender;		//On their way to it or at it, or BEHAVIOUR_NONE.
};


//Why something's still broken.
enum EBrokenWait
{
	BW_Mender,		//Somebody's seeing to it.
	BW_Landlord,	//Who's been asked, and takes their time.
	BW_Money,		//There isn't enough.
	BW_Nobody,		//There's nobody free to do it yet.
};


//Somewhere that a firm or a shop could take somebody on, by its owner's money and by what there is to work at there.
struct SOpening
{
	uint16		uiArea;
	uint8		uiKind;		//Of work.
	uint8		uiShift;
	uint32		uiSpot;
	SInt32Vec2	sDoor;		//Its lot's, in game cells.
};


//A post that nobody has, or a desk or a machine that nobody has worked at, for whoever would move home for it.
struct SPlaceToWork
{
	SOpening	sOpening;
	uint16		uiPost;		//BEHAVIOUR_NONE for an opening.
};


//Everyone who lives in a city, and all they do: the last of behaviour's layers (ProceduralLib), whose places are the
//city's lots, rooms and streets, and whose offers are made by what stands in its homes.
//
//Everybody's needs, ties, money and tasks are brought up to date once a minute.  Those who go from one building to
//another walk there (CCityWalkers), and so does anyone who's near what's being watched, indoors too; the rest are
//somewhere else after as long as it would take.
class CCityBehaviour : public CPersonWorld
{
friend class CCityFounding;
friend class CCityDrives;
friend class CBusCrews;
friend class CCityVisitors;
friend class CStationBuskers;
CONSTRUCTABLE(CCityBehaviour);
DESTRUCTABLE(CCityBehaviour);
protected:
	SCityParts						msParts;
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
	CArrayTemplate<SLift>	masLifts;		//Those who are waiting for one, or on their way to where they get in.
	CDoorCodes						mcCodes;
	CCityOwners						mcOwners;
	CCityMoney						mcMoney;
	CArrayTemplate<SPersonNow>		masNow;			//By who they are.
	uint32						muiTicks;
	uint32						muiMinuteAt;	//The tick that this minute began at.
	CArrayTemplate<SCityQuarrel>	masQuarrels;
	CArrayTemplate<SCityQuarrel>	masPushed;		//Those who'll have it out with whoever pushed them, if they get to in time.
	CCityLayers						mcLayers;
	CArrayTemplate<uint8>			mauiUp;			//How many are awake in each room, as it was at the minute, and
	CArrayTemplate<uint8>			mauiPrivate;	//how many wouldn't be seen in it,
	CArrayTemplate<uint8>			mauiWorking;	//and how many are at work.
	CArrayTemplate<SRoomBlinds>		masBlinds;		//Each room's windows'.
	CWindowsNow						mcWindows;		//Which of those are open.
	CFansNow						mcFans;
	CRoomAir						mcAir;			//How hot and smoky each room is,
	CRoomHeats						mcHeats;		//and by what.
	CArrayTemplate<uint32>			mauiCustomers;	//By room, the tick that somebody was last at a counter in it.
	CArrayTemplate<SPersonWear>		masLooks;		//By who they are.
	CArrayTemplate<uint16>			mauiNamed;		//Whose number gave them their family name, the same.  They keep it wherever they live.
	CArrayTemplate<uint32>			mauiGiven;		//The number that gave them their given name and their look, the same.  A newcomer has one that nobody's had.
	CArrayTemplate<uint32>			mauiBeds;		//The spot each sleeps at, the same.
	CArrayTemplate<SHomeHolders>	masHolders;		//By dwelling.
	CArrayTemplate<uint32>			mauiPostSpots;	//By post, HOME_SPOTS_NONE for one that's somewhere not gone into.
	CArrayTemplate<uint8>			mauiLonger;		//How long each's way to work or to school takes, in WAY_AS_RECKONED-ths of what's reckoned.
	CArrayTemplate<uint16>			mauiArrived;
	CArrayTemplate<uint8>			mauiMay;		//By who they are: whether there may be something for them, which several threads look for at a time.
	bool							mbFromHome;		//Ways are from someone's home, and measured and not reckoned: only between SetFromHome and when that's
													//looked for, and so never when it's saved.
	int32							miRideMost;		//The minutes that a ride can take for the hours of somebody's work, or -1 if ways are for whoever sets out now.
	CArrayTemplate<uint32>			mauiOpen;		//By area: what a shop's open for, a bit for each EShopService.
	CArrayTemplate<uint32>			mauiOpenStill;	//The same, of what it'll still be open for once somebody has walked there.
	CArrayTemplate<SFoodOrder>		masFoodOrders;	//Those who've waited the longest first.
	CArrayTemplate<uint32>			mauiShelves;	//The same, the holder of what it sells that people keep, or ITEM_NONE.
	CArrayTemplate<uint32>			mauiLostProperty;	//The holder of what's been handed in at each police station.
	CArrayTemplate<SBoard>			masBoards;
	CArrayTemplate<SBrokenThing>	masBroken;
	CArrayTemplate<SAirErrand>		masAirErrands;
	CArrayTemplate<uint16>			mauiRoomOf;		//By person, the room that they were up in at the last minute, or CITY_NONE.
	CArrayTemplate<SStolenCar>		masStolenCars;
	CArrayTemplate<SFamily>			masFamilies;
	CArrayTemplate<SProtected>		masProtected;	//Every shop that a gang's been to.
	CArrayTemplate<SShotMark>		masShotMarks;		//The oldest first.
	CArrayTemplate<SShotFired>		masShotsFired;		//The same, of the last minute.  They aren't saved.
	CArrayTemplate<SFall>			masFalls;			//The same, of whoever's down.
	CArrayTemplate<uint32>			mauiBrought;	//The same: the minute, of all there have been, that something was last sent there.  It isn't saved.
	CArrayTemplate<uint32>			mauiEmptied;	//The same, that somebody was last sent for the rubbish.
	Ptr<CBehaviourStepper>			mpStepper;
	bool							mbRunningUp;	//Time's going by before anyone's watching: nobody's walk is worked out.  Never so when it's saved.

public:
	void				Init(const SCityParts* psParts, CPeoplePlan* pcPlan, uint16 uiMinute);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;
	void				GoOn(const SCityParts* psParts);
	const SCityParts*	GetParts(void);
	uint32				GetSeed(void) const;	//The people's own, which is made from the city's.
	uint16				GetNamed(uint16 uiWho);	//Whose number gave them their family name.

	void				Tick(void);
	void				SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool				IsHeld(uint16 uiBaby);
	SCityMood*			GetMood(uint16 uiWho);
	SCityJam*			GetJam(uint16 uiWho);
	SCompany*			GetCompany(uint16 uiWho);
	CCityWalkers*		GetWalkers(void);
	CStandingPlaces*	GetStanding(void);
	CPeopleShown*		GetPeopleShown(void);
	COutsiderWork*		GetOutsiders(void);
	CCityLayers*		GetLayers(void);
	CCityTroubles*		GetTroubles(void);
	CCityFights*		GetFightsSeen(void);
	SOnlooker*			GetOnlooker(uint16 uiWho);
	STalk*				GetTalk(uint16 uiWho);
	bool				IsTalking(uint16 uiWho);
	SInvite*			GetInvite(uint16 uiWho);
	SAppointment*		GetAppointment(uint16 uiWho);
	bool				HasMet(uint16 uiWho, uint16 uiOther);
	bool				IsRoomLit(uint16 uiRoom);
	int32				GetBlinds(uint16 uiRoom);
	CWindowsNow*		GetWindows(void);
	CFansNow*			GetFans(void);
	CRoomAir*			GetAir(void);
	CRoomHeats*			GetHeats(void);
	void				OpenWindow(uint32 uiWindow, bool bOpen);
	void				SwitchFan(uint32 uiFan, bool bOn);
	bool				IsHeatOn(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel);
	bool				IsHeatNear(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel);
	uint32				FindWindowInto(uint16 uiUnit, SWindowClimb* psDest);
	SPersonWear*		GetLook(uint16 uiWho);
	uint32				GetBed(uint16 uiWho);
	SHomeHolders*		GetHolders(uint16 uiDwelling);
	SInt32Vec2			GetDwellingCell(uint16 uiDwelling);
	uint16				GetLotOfPost(uint16 uiPost);
	uint16				GetLotOfJob(uint16 uiWho);
	uint32				GetPostSpot(uint16 uiPost);
	const SWorkKind*	GetWorkOf(uint16 uiPost);
	const SWorkKind*	GetWorkAtHand(uint16 uiWho);

	void				NextMinute(void) override;
	const STaskKind*	GetTask(uint16 uiTask) override;
	uint8				GetDecider(void) override;
	void				TakeSeenTurn(uint16 uiWho) override;
	uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	uint16				GetWayToPost(uint16 uiWho) override;
	uint16				GetWayToWork(uint16 uiWho, uint16 uiPost) override;
	SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				IsHome(uint16 uiWho) override;
	uint8				GetPlaceSafety(uint16 uiWho) override;
	uint8				GetDaysWell(uint16 uiWho) override;
	void				TroubleAt(SPlace sPlace, uint8 uiKind) override;
	void				LookAround(uint16 uiWho, CChooser* pcChooser) override;
	uint16				GetPrice(uint32 uiOffer) override;
	uint16				GetLunchPrice(uint16 uiWho) override;
	bool				IsServed(uint16 uiWho) override;
	uint32				FindBedToRest(uint16 uiWho) override;
	bool				IsShutIn(uint16 uiWho);
	bool				DressFor(uint16 uiWho, uint8 uiDress) override;
	void				Settle(uint16 uiHousehold) override;
	uint32				FindWorkOffice(uint16 uiWho) override;
	bool				IsWorkOfficeNear(uint16 uiWho) override;
	bool				MayTake(uint16 uiWho, uint32 uiOffer) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	uint32				FindOffer(uint16 uiWho, uint16 uiTask) override;
	uint16				FindCompanion(uint16 uiWho) override;
	bool				CanSeekOut(uint16 uiWho, uint16 uiOther) override;
	void				FindWant(uint16 uiWho, SWant* psWant) override;
	uint16				GetWashPrice(uint16 uiWho) override;
	bool				IsOpen(uint16 uiShop, uint8 uiService);
	uint16				FindVictim(uint16 uiWho) override;
	uint16				FindWitness(uint16 uiWho, uint16 uiAgainst) override;
	bool				FindJob(SJob* psDest) override;
	uint8				OpenForJob(SJob* psJob) override;
	bool				FindHomeRobbery(SJob* psDest);
	bool				FindBankJob(SJob* psDest);
	SPlace				FindInVault(uint16 uiBank);
	uint16				FindJobCar(uint16 uiDriver, SPlace sBy);
	bool				FindJobCrew(SJob* psJob) override;
	bool				IsCarForJob(SJob* psJob) override;
	bool				IsJobOn(SJob* psJob) override;
	void				JobGoesIn(SJob* psJob) override;
	void				FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest) override;
	void				TakeForJob(SJob* psJob) override;
	bool				StartJobCar(uint16 uiWho) override;
	uint16				GetJobCarOf(uint16 uiWho, bool bDrives);
	bool				IsCrewComing(uint16 uiDriver);
	bool				IsChildComing(uint16 uiVehicle, uint16 uiDriver);
	bool				HasChildToBring(uint16 uiWho);
	bool				IsTakingOut(uint16 uiWho);
	static bool			IsTaskWithChild(uint16 uiTask);
	static bool			IsAlongTask(uint16 uiTask);
	bool				IsWithChild(uint16 uiVehicle, uint16 uiDriver);
	int32				GetWorthRobbing(uint16 uiDwelling, uint8 uiGang, uint8* puiWhy);
	void				FindCrew(uint8 uiGang, SPlace sBy, int32 iMost, int32 iComes, int32 iWalks, CArrayTemplate<uint16>* pauiDest);
	bool				FindForJob(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	bool				FindForGetaway(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	uint16				FindDetective(SPlace sTo) override;
	bool				IsLawKept(SPlace sPlace, uint8 uiKind) override;
	bool				LooksAway(uint16 uiOfficer, uint16 uiWho) override;
	bool				IsDetective(SPost* psPost);
	bool				MayFight(uint16 uiWho) override;
	bool				MayPair(uint16 uiWho, uint16 uiOther) override;
	bool				IsLetByBed(uint16 uiDwelling) override;
	bool				FindDwellingPlace(uint16 uiDwelling, SPlace* psDest) override;
	void				LearnWays(uint16 uiHousehold) override;
	bool				FindCell(uint16 uiWho, SPlace* psDest, bool bPrison) override;
	uint8				NumBooths(void) override;
	bool				FindCrime(SCrime* psDest) override;
	uint8				StartCar(SCrime* psCrime) override;
	uint8				StartCarTo(SCrime* psCrime, uint16 uiTo);
	uint16				FindWorkshopPlace(uint16 uiWho, uint16 uiVehicle);
	uint16				GetWhoseCar(uint16 uiVehicle);
	bool				IsCarToSteal(uint16 uiVehicle);
	bool				IsVanToSteal(uint16 uiVehicle);
	void				EmptyVan(SStolenCar* psCar);
	bool				SellPainted(SStolenCar* psCar);
	void				BringOrnaments(void);
	void				Tow(uint16 uiVehicle, uint16 uiTo);
	void				JobIsAway(SJob* psJob) override;
	bool				AskProtection(SCrime* psCrime) override;
	bool				IsFaceToFace(uint16 uiWho, uint16 uiOther) override;
	void				Glare(uint16 uiWho, uint16 uiAt) override;
	void				GangWon(uint8 uiWon, uint8 uiLost) override;
	bool				FindRevenge(SOwed* psOwed, SCrime* psDest) override;
	bool				IsCarToFetch(uint16 uiHousehold) override;
	bool				TakeCarBack(uint16 uiWho) override;
	bool				MayBeCaught(uint16 uiWho) override;
	bool				CanBringThere(uint16 uiOfficer, SPlace sTo) override;
	bool				IsFence(uint16 uiShop);
	uint8				GetWeaponKept(uint16 uiWho);
	uint8				GetWeaponWanted(uint16 uiWho);
	bool				IsWeaponFor(uint16 uiWho, uint8 uiThing);
	void				AddWeapons(void);
	SInt32Vec3			GetChest(uint16 uiWho);
	bool				FollowShot(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iFirst, int32 iMost, SInt32Vec3* psHit);
	void				PassShotMarks(void);
	void				PassShotsFired(void);
	void				AddFall(uint16 uiWho);
	void				PassFalls(void);
	void				AddWeaponsTo(uint16 uiShop);
	uint16				FindFetcher(SPlace sPlace) override;
	bool				MayBeRobbed(uint16 uiWho) override;
	bool				MayJoinGang(uint16 uiWho, uint8 uiGang) override;
	uint16				GetSlumOf(uint16 uiWho);
	bool				OwnsPlace(uint16 uiWho);
	size				NumFamilies(void) const;
	SFamily*			GetFamily(size uiFamily);
	SFamily*			FindFamilyOf(uint16 uiWho);
	bool				IsBoughtOfficer(uint16 uiWho);
	uint16				GetBookkeeper(SFamily* psFamily);
	void				AppendFamilyName(CChars* pszDest, SFamily* psFamily);
	int32				GetGangCost(uint8 uiGang);
	bool				IsGangLeft(uint8 uiGang);
	int32				CountGangsOf(uint8 uiKind, uint16 uiFrom);
	SFamily*			FindFamilyOfGang(uint8 uiGang);
	int32				GetStreetsApart(uint8 uiGang, uint8 uiOther, SInt32Vec2* psNearest);
	void				DriveOut(uint8 uiGang, uint8 uiBy);
	void				RaiseGang(uint16 uiSlum);
	uint16				FindSlumForGang(void);
	SProtected*			FindProtected(uint16 uiShop);
	bool				WontPayGang(uint16 uiShop);
	bool				IsSmashedLately(SProtected* psShop);
	bool				IsShopSmashed(uint16 uiShop);
	bool				IsRoomSmashed(uint16 uiRoom);
	void				ShowSmashed(void);
	void				FundGang(uint8 uiGang);
	int32				GetFarFromGang(uint16 uiWho, uint8 uiGang);
	uint8				GetBeatenOf(void) override;
	int32				GetShotFar(uint16 uiWho, uint16 uiAt) override;
	bool				IsShotClear(uint16 uiWho, uint16 uiAt) override;
	void				LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots) override;
	void				Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon) override;
	int32				GetHeardFar(uint16 uiWho, uint16 uiOther) override;
	bool				MayTakeFright(uint16 uiWho) override;
	bool				IsRegistered(uint32 uiItem) override;
	SPlace				GetBackFrom(uint16 uiWho, uint16 uiFrom);
	bool				IsWithChild(uint16 uiWho) override;
	uint16				FindKeeper(SCrime* psCrime, bool* pbGuard) override;
	uint32				FindShelfOf(uint16 uiShop) override;
	uint8				FindWayIn(SCrime* psCrime) override;
	uint16				FindWhoHears(SCrime* psCrime) override;
	void				MakeSafe(uint16 uiWhat, uint16 uiHow) override;
	uint16				GetComing(uint16 uiOfficer, SPlace sTo) override;
	uint16				GetRunThere(uint16 uiWho, SPlace sTo) override;
	bool				FindWhereLost(uint16 uiWho, SPlace* psDest) override;
	uint16				FindPasser(uint32 uiItem) override;
	uint32				FindLostProperty(uint16 uiWho) override;
	void				ShutOut(uint16 uiWho, uint16 uiHousehold) override;
	bool				GetThingTerms(uint8 uiThing, SThingTerms* psDest) override;
	bool				IsThingFor(uint16 uiWho, uint8 uiThing) override;
	uint32				FindShelf(SPlace sPlace) override;
	void				Deliver(uint16 uiWho) override;
	void				EatSent(uint16 uiWho) override;
	void				SatAlong(uint16 uiWho) override;
	uint8				GetUrgency(uint16 uiWho, uint8 uiNeed) override;
	bool				Collect(uint16 uiWho) override;
	bool				TakeFare(uint16 uiWho) override;
	void				PutDownFare(uint16 uiWho) override;
	uint16				GetFare(uint16 uiWho, bool bTrain);
	bool				CanPayToRide(uint16 uiWho);
	uint16				GetCarCost(uint16 uiHousehold) override;
	bool				IsCarToSell(uint16 uiHousehold) override;
	bool				IsTimeToBuyCar(uint16 uiHousehold) override;
	bool				SellCar(uint16 uiWho) override;
	bool				BuyCar(uint16 uiWho) override;
	uint16				GetDealerFor(uint16 uiWho);
	int32				GetCarBudget(uint16 uiHousehold);
	bool				IsFarToWork(uint16 uiHousehold);
	int32				NumFarToGo(uint16 uiHousehold, uint8 uiYoungest);
	uint16				GetCarToSell(uint16 uiHousehold);
	bool				IsToDealer(uint16 uiWho, SInt32Vec2 sTo);
	uint16				FindCarAt(uint16 uiDealer, uint16 uiHousehold, int32 iMost);
	bool				IsCarDealtWith(uint16 uiWho, uint16 uiTask, uint16 uiDealer);
	void				ThingsChanged(uint16 uiHousehold) override;
	bool				IsBroken(uint32 uiItem) override;
	bool				Mend(uint16 uiWho) override;
	void				HouseholdEmptied(uint16 uiHousehold, uint16 uiInto) override;
	void				MoneyMoved(uint16 uiHousehold, uint16 uiWho, int32 iMoney, EMoneyWith eWith) override;
	void				HomeTraded(uint16 uiDwelling, int32 iMoney) override;
	bool				IsLoanToBeHad(uint16 uiHousehold, int32 iMoney) override;
	bool				MayTakePost(uint16 uiWho, uint16 uiPost) override;
	static bool			IsPostUnarmed(uint8 uiDress);
	bool				KeepsPost(uint16 uiWho) override;
	COwnedVehicles*		GetVehicles(void);
	size				NumStolenCars(void) const;
	SStolenCar*			GetStolenCar(size ui);
	bool				IsInStreet(uint16 uiWho);
	void				AddShotMark(SShotMark* psMark);
	size				NumShotMarks(void) const;
	SShotMark*			GetShotMark(size ui);
	size				NumShotsFired(void) const;
	SShotFired*			GetShotFired(size ui);
	SShotFired*			FindShotBy(uint16 uiWho);
	SFall*				FindFall(uint16 uiWho);
	uint8				GetInHand(uint16 uiWho) override;
	SStolenCar*			FindStolenCar(uint16 uiVehicle);
	uint16				GetCarTakenBy(uint16 uiWho);
	bool				IsDrivingAway(uint16 uiWho);
	CCityDrives*		GetDrives(void);
	CBusCrews*			GetCrews(void);
	CStationStaff*		GetStaff(void);
	CCityVisitors*		GetVisitors(void);
	CCityRegulars*		GetRegulars(void);
	CStationBuskers*	GetBuskers(void);
	bool				CanSing(uint16 uiWho);
	bool				WouldTakeTo(uint16 uiWho, uint16 uiOther);
	void				RideTogether(uint16 uiWho, uint16 uiOther);
	bool				IsDodger(uint16 uiWho);
	SHomeArea*			GetHomeArea(uint16 uiWho);
	SPlace				GetSafePlace(uint16 uiWho) override;
	bool				IsOnRound(uint16 uiWho);
	uint16				GetWorkVehicle(uint16 uiWho);
	bool				IsOutWithOther(uint16 uiWho, uint16 uiVehicle);
	bool				HasLostRound(uint16 uiWho);
	bool				IsAwayFromPost(uint16 uiWho);
	bool				IsCourier(uint16 uiWho);
	bool				WillStay(uint16 uiWho, bool bHome, uint16 uiMinutes);
	uint16				FindInArea(uint16 uiWho, uint16 uiArea, uint16 uiMinutes);
	uint16				FindCourierStop(uint16 uiWho);
	bool				IsWaitingIn(uint16 uiWho);
	size				NumFoodOrders(void) const;
	SFoodOrder*			GetFoodOrder(size ui);
	SFoodOrder*			FindFoodOrder(uint16 uiWho);
	SFoodOrder*			FindFoodWith(uint16 uiCourier);
	SFoodOrder*			FindFoodHere(uint16 uiCourier);
	bool				IsInSameArea(uint16 uiWho, uint16 uiOther);
	uint16				GetFoodPrice(uint16 uiShop);
	SPlace				GetFoodPlace(uint16 uiWho);
	bool				MayOrder(uint16 uiWho, uint16 uiShop);
	void				SendForFood(uint16 uiWho);
	uint16				FindFoodShop(uint16 uiWho);
	bool				IsCourierIn(uint16 uiVehicle);
	int32				CountWaitingFor(uint16 uiShop);
	void				AddFoodOrder(uint16 uiWho, uint16 uiShop, uint16 uiCourier, bool bHome);
	uint16				TakeFoodOrder(uint16 uiCourier);
	void				BringFood(uint16 uiCourier);
	void				FindSentMeal(uint16 uiWho, SWant* psWant);
	void				PassFoodOrders(void);
	bool				IsLoadingAt(uint16 uiWho, SInt32Vec2 sCell);
	bool				IsCalledOut(uint16 uiVehicle, uint16 uiDriver);
	bool				IsChasing(uint16 uiWho);
	bool				IsSent(uint16 uiWho);
	bool				IsHurryingTo(uint16 uiWho);
	bool				IsForHurt(uint16 uiVehicle);
	bool				HasStretcher(uint16 uiWho);
	bool				IsCalledFor(uint16 uiDriver);
	void				CallHelp(uint16 uiWho) override;
	uint32				GetHurtOneIn(uint16 uiWho) override;
	uint32				GetOldAgeOneIn(uint16 uiWho) override;
	uint8				GetHurtCause(uint16 uiWho) override;
	bool				CanGoDown(uint16 uiWho) override;
	bool				MayHelp(uint16 uiWho) override;
	void				Stopped(uint16 uiWho) override;
	uint16				FindOneNear(uint16 uiWho) override;
	void				FetchHurt(SHurt* psHurt) override;
	bool				IsCovered(uint16 uiWho);
	bool				IsOnGround(uint16 uiWho);
	SPlace				FindBeside(uint16 uiWho, SPlace sThem, int32 iBeside);
	void				HasLeft(uint16 uiWho, uint16 uiHeir) override;
	void				HasGone(uint16 uiWho) override;
	void				NameDead(uint16 uiWho, SDead* psDead) override;
	uint32				GetGiven(uint16 uiWho);
	void				HasCome(uint16 uiWho, uint16 uiFirst) override;
	bool				FindOutside(uint16 uiDwelling, SPlace* psDest) override;
	bool				FindStation(uint16 uiWho, SPlace* psDest) override;
	bool				FindSpot(uint16 uiWho, const SDead* psDead, SPlace* psDest) override;
	bool				FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest) override;
	bool				MayComeTo(uint16 uiWho, uint16 uiThem) override;
	SPlace				GetSpotOf(const SDead* psDead);
	bool				HasFlowers(const SDead* psDead);
	uint16				FindCaller(uint16 uiWho);
	uint16				GetCarrierOf(uint16 uiWho);
	uint16				GetLiftVehicle(uint16 uiWho);
	bool				IsTaxiInUse(uint16 uiVehicle, uint16 uiWho);
	size				NumLifts(void);
	SLift*				GetLift(size ui);
	CDoorCodes*			GetCodes(void);
	uint16				GetUnitAt(SPlace sPlace);
	bool				KnowsCode(uint16 uiWho, uint16 uiUnit);
	EKnownDoor			GetKnownDoor(uint16 uiWho, uint16 uiUnit);
	bool				IsLetInAnywhere(uint16 uiWho);
	void				FindKnownDoors(uint16 uiWho, CArrayTemplate<uint16>* pauiDest);
	bool				IsAnyoneUp(uint16 uiUnit);
	bool				IsLeftOpen(uint16 uiUnit);
	bool				IsLocked(uint16 uiUnit);
	CHomeThings*		GetHomeThings(void);
	uint32				GetShelf(uint16 uiShop);
	uint8				GetSoldAt(uint16 uiShop);
	CCityOwners*		GetOwners(void);
	void				AppendGangName(CChars* pszDest, uint8 uiGang);
	uint8				GetGangAt(SInt32Vec2 sCell);
	bool				IsOutWithGang(uint16 uiWho);
	CCityMoney*			GetMoney(void);
	SOwner				GetOwnerOfArea(uint16 uiArea);
	SOwner				GetOwnerOfLot(uint16 uiLot);
	SOwner				GetOwnerOfRoom(uint16 uiRoom);
	SOwner				GetOwnerAt(SPlace sPlace);
	SOwner				GetOwnerOfVehicle(uint16 uiVehicle);
	SOwner				GetOwnerOfProp(SInt32Vec2 sCell, const SCityProp* psProp);
	SPlace				GetPlaceOfProp(SInt32Vec2 sCell, const SCityProp* psProp);
	EWhoMayUse			GetWhoMayUse(uint16 uiArea, bool bWork);

	uint32				GetTicks(void);
	uint32				GetTicksInMinute(void);
	uint16				GetTaskOf(uint16 uiWho);
	uint32				FindSpotOf(uint16 uiWho);
	bool				IsPrisonArea(uint16 uiArea);
	uint32				FindStreetMachine(uint16 uiWho);
	SInt32Vec3			GetFeet(uint16 uiWho);
	uint16				GetMinutesAt(uint16 uiWho);
	uint16				GetRoomAt(SPlace sPlace);
	SRoomSpot*			GetSpot(uint32 uiSpot);
	uint16				GetTended(uint16 uiWho);
	bool				IsOnGuard(uint16 uiWho);
	bool				IsWithin(uint16 uiWho, uint16 uiOther, int32 iFar);
	bool				IsWithoutCustomers(uint16 uiWho);
	bool				IsGoing(uint16 uiWho);
	bool				IsHurried(uint16 uiWho);
	bool				IsNearlyFedUp(uint16 uiWho);
	bool				IsQueuing(uint16 uiWho);
	bool				IsVisitTask(uint16 uiTask);
	bool				IsWith(uint16 uiWho, uint16 uiOther);

	void				FindBoards(void);
	size				NumBoards(void) const;
	uint16				GetBoardPrice(uint16 uiProp);
	uint16				GetAdvertiser(SInt32Vec2 sCell);
	void				PassAdvertising(void);
	void				PassBusinesses(void);
	uint16				PassHiring(void);
	bool				FillFromAfar(uint16 uiPost);
	int32				GetCorporationsSpare(uint16 uiCorporation);
	int32				GetToHireWith(uint16 uiArea, int32 iWages, CArrayTemplate<int32>* paiCorporations);
	bool				IsShutDown(uint16 uiArea);
	bool				IsNightMedics(uint16 uiPost);
	int32				GetPlacePrice(uint16 uiArea);
	bool				FindTaker(uint16 uiArea);

	size				NumBroken(void) const;
	SBrokenThing*		GetBroken(size uiBroken);
	SBrokenThing*		FindBrokenItem(uint32 uiItem);
	SBrokenThing*		FindBrokenAt(SInt32Vec2 sCell, const SCityProp* psProp);
	SBrokenThing*		FindToMend(uint16 uiWho);
	size				NumAirErrands(void) const;
	SAirErrand*			GetAirErrand(size uiErrand);
	SAirErrand*			FindAirErrand(uint16 uiWho);
	SInt32Vec2			GetAirCell(SAirErrand* psErrand);
	int32				GetAirSide(SAirErrand* psErrand);
	SHomeThing*			FindBrokenThing(SBrokenThing* psBroken);
	bool				BreakItem(uint16 uiHousehold, uint32 uiItem);
	void				BreakMachine(size uiMachine);
	uint16				GetMendingPrice(SBrokenThing* psBroken);
	SOwner				GetPayerOfMending(SBrokenThing* psBroken);
	EBrokenWait			GetBrokenWait(SBrokenThing* psBroken);
	bool				IsWorkBroken(uint16 uiWho);

	size				NumOut(void);
	size				NumAtPosts(void);
	size				NumAsleep(void);

protected:
	bool				StartTurn(uint16 uiWho) override;
	int32				CountAbout(uint16 uiWho, int32 iFar);
	bool				FindMugging(SCrime* psDest);
	void				FindProne(CArrayTemplate<uint16>* pauiDest);
	bool				IsShopToSteal(uint16 uiShop, SPlace* psDest);
	bool				FindShopTheft(SCrime* psDest);
	uint16				FindShopThief(SPlace sShop, CArrayTemplate<uint16>* pauiProne);
	bool				FindBurglary(SCrime* psDest);
	bool				FindCarTheft(SCrime* psDest);
	uint16				FindJoyRide(uint16 uiVehicle);
	void				PassStolenCars(void);
	void				TowHome(uint16 uiVehicle, uint16 uiWho);
	void				ClearRoads(void);
	bool				IsCrewOut(uint16 uiVehicle);
	SStolenCar*			FindFoundCar(uint16 uiHousehold);
	bool				FindStolenAt(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	void				PassGetaways(void);
	int32				GetWorthBurgling(uint16 uiArea);
	bool				HasOwnDoor(uint16 uiUnit);
	bool				IsHomeToBurgle(uint16 uiDwelling);
	bool				IsShopToBurgle(uint16 uiShop);
	SPlace				GetOutsideOf(uint16 uiArea);
	bool				FindClimbOf(uint16 uiWho, SPlace sFrom, SPlace sTo, SWindowClimb* psDest);
	SPlace				GetOutsideFor(SCrime* psCrime);
	void				MakeWindowsSafe(uint16 uiWhat);
	void				BarWindows(uint16 uiUnit);
	SPlace				FindWhereKept(uint16 uiArea);
	uint16				FindPartner(SCrime* psCrime, CArrayTemplate<uint16>* pauiProne);
	bool				HasBrokenIn(uint16 uiWho, uint16 uiUnit);
	void				FindPrisonSpots(uint8 uiAt, CArrayTemplate<uint32>* pauiDest);
	bool				IsBunkTaken(SPlace sPlace);
	bool				FindBunk(uint16 uiWho, SPlace* psDest);
	size				FindNearestSpot(CArrayTemplate<uint32>* pauiSpots, SPlace sPlace);
	bool				FindInPrison(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	uint32				FindPrisonSpotAt(uint16 uiWho, SPlace sPlace);
	uint16				FindMugger(uint16 uiWho, CArrayTemplate<uint16>* pauiProne);
	SOwner				FindResident(SOwner sOwner, uint16 uiHome);
	uint16				FindLotOfProp(SInt32Vec2 sCell, uint16 uiProp);
	SOwner				FindOwnerOfSign(SInt32Vec2 sCell, uint16 uiLot);
	SOwner				FindOwnerOfStall(SInt32Vec2 sCell);
	uint16				GetPaidArea(uint16 uiWho);
	uint16				FindShopNear(uint16 uiHousehold, uint8 uiService);
	SOwner				GetSellerOfHome(uint16 uiHome);
	void				MoveLoan(uint16 uiBank, int32 iMoney);
	uint16				FindCarToBorrow(uint16 uiHousehold);
	uint16				FindCarless(uint16 uiHousehold);
	void				SellCarLeft(uint16 uiVehicle, uint16 uiHousehold);
	void				ForgetPlans(uint16 uiWho);
	void				LeavePlace(uint16 uiArea, uint16 uiHeir);
	bool				LeaveCorporation(uint16 uiCorporation, uint16 uiWho, uint16 uiHeir);
	void				EmptyHolder(uint32 uiHolder);
	bool				IsOutOfReach(uint16 uiWho);
	uint32				FindHealing(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom);
	bool				IsMedicsPost(uint16 uiPost) override;
	bool				IsAnyHurtWaiting(void);
	bool				IsToBeFetched(SHurt* psHurt);
	bool				PickUpHurt(uint16 uiWho, uint16 uiDriver);
	void				PutDownHurt(uint16 uiWho, const SWant* psWant);
	bool				IsCarToSpare(uint16 uiVehicle);
	uint16				GetCostOf(uint16 uiVehicle);
	void				LendCars(void);
	void				StockShops(void);
	void				PassLentCar(uint16 uiVehicle);
	void				PayShopLoan(uint16 uiArea);
	size				FindJobless(CArrayTemplate<uint16>* pauiDest);
	void				FindOpenings(CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest);
	void				FindOpeningsIn(uint16 uiArea, int32 iWages, CArrayTemplate<uint8>* pauiPosts, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest);
	uint16				GetWayToOpening(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	void				MakeOpeningHours(STimetableEntry* psDest, SOpening* psOpening);
	bool				IsOpeningFor(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	bool				TakeOnNear(uint16 uiWho, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings);
	void				TakeOnAt(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	uint16				PassMovingToWork(CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings, int32 iMost);
	bool				MayMoveForWork(uint16 uiWho, bool* pbAll);
	bool				IsBusyAtHome(uint16 uiWho);
	void				PassEmptyPosts(void);
	void				FindHomesToLet(CArrayTemplate<uint16>* pauiDest);
	bool				MoveToWork(SPlaceToWork* psWork, CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<uint16>* pauiHomes, CArrayTemplate<int32>* paiCorporations);
	size				FindHomeBy(uint16 uiWho, bool bAll, SPlace sWork, int32 iWages, CArrayTemplate<uint16>* pauiHomes);
	int32				GetFarToDoor(SPlace sPlace);
	uint16				GetMeasuredWay(uint16 uiWho, SPlace sPlace, int32 iFarThere);
	void				MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest) override;
	void				ShutPlace(uint16 uiArea);
	uint16				FindPostOfOwner(uint16 uiArea);
	void				TakeOver(uint16 uiWho, uint16 uiArea);
	void				SellCorporation(uint16 uiCorporation);
	void				TakeOverStall(uint16 uiWho, uint16 uiArea);
	void				EndTurn(uint16 uiWho) override;
	void				SettleBefore(uint16 uiWho) override;
	void				FindWants(uint16 uiFrom, uint16 uiEnd) override;
	static void			ShareWants(void* pvWants, size uiFrom, size uiEnd);
	void				SettleAppointment(uint16 uiWho);
	uint32				FindAppointmentOffer(uint16 uiWho);
	void				InitUnsaved(void);
	void				SetParts(const SCityParts* psParts);
	SHomeArea*			GetArea(size uiArea);
	SCityLot*			GetLot(size uiLot);
	void				SetRents(void);
	void				ShowThings(void);
	void				FindShelves(void);
	void				AddShelves(void);
	void				FillShelves(bool bShortOnly = false);
	void				FillShelf(uint32 uiShelf, uint8 uiSold);
	void				PassThings(void);
	bool				HasForFun(SOffer* psOffer, uint32 uiOffer);
	uint64				GetBrokenIn(uint16 uiHousehold);
	SHomeThing*			FindThingOf(uint16 uiHousehold, uint8 uiThing);
	uint16				GetWorkOfMachine(size uiMachine);
	void				AddBroken(uint32 uiItem, uint32 uiMachine, uint16 uiHousehold, uint16 uiAsk);
	bool				IsStillBroken(SBrokenThing* psBroken);
	bool				CanPayMending(SBrokenThing* psBroken);
	bool				PayMending(SBrokenThing* psBroken, uint16 uiWho);
	void				FollowBroken(SBrokenThing* psBroken);
	void				EndBroken(size uiBroken);
	bool				MayBeSentToMend(uint16 uiWho);
	uint16				FindCaretaker(uint16 uiDwelling);
	uint16				FindRepairer(SInt32Vec2 sCell);
	uint16				FindMender(SBrokenThing* psBroken);
	SInt32Vec2			GetBrokenCell(SBrokenThing* psBroken);
	bool				FindByBroken(uint16 uiWho, SStepAt* psAt);
	void				FindMending(uint16 uiWho, SWant* psWant);
	SAirErrand*			FindAirErrandIn(uint16 uiRoom);
	EAirNeed			GetAirNeed(uint16 uiRoom);
	bool				FindToAir(uint16 uiRoom, bool bOn, bool bSmoky, uint32 uiLeast, SAirErrand* psErrand);
	bool				MaySeeToAir(uint16 uiWho);
	void				SendToAir(void);
	void				PassAirErrands(void);
	bool				FindLeftOn(uint16 uiWho, SAirErrand* psErrand);
	void				FindAiring(uint16 uiWho, SWant* psWant);
	bool				FindByAir(uint16 uiWho, SStepAt* psAt);
	bool				SeeToAir(uint16 uiWho);
	void				BreakSome(void);
	void				PassBroken(size uiBroken);
	void				PassBreaking(void);
	bool				IsOnBeat(uint16 uiWho);
	void				CountPassing(void);
	bool				IsPrivate(uint16 uiWho);
	void				CountInRooms(uint32 uiMoved);
	void				MakeAir(void);
	void				SettleAir(void);
	void				PassAir(void);
	void				HeatRooms(int32 iPart);
	void				AddWindowAir(uint32 uiWindow, bool bOpen);
	void				AddFanAir(uint32 uiFan, bool bOn);
	void				SwitchFans(int32 iPart);
	bool				WouldRun(uint32 uiFan);
	bool				IsCoolerWanted(SCityFan* psFan, bool bOn);
	void				MoveBlinds(uint32 uiMoved);
	bool				GetHoursAlone(uint16 uiHousehold, STimetableEntry* psDest);
	uint16				FindCot(uint16 uiBaby);
	void				FitNursery(uint16 uiHousehold);
	SInt32Vec2			GetHomeCell(uint16 uiWho);
	void				ShareBeds(uint16 uiHousehold);
	void				StartWalks(void);

	void				Follow(uint16 uiWho);
	SPlace				FindStanding(uint16 uiWho);
	SPlace				FindInQueue(uint16 uiWho);
	void				LearnWay(uint16 uiWho);
	void				MeasureWay(uint16 uiWho);
	bool				LikesOwnSex(uint16 uiWho);
	bool				HasPartnerHere(uint16 uiWho);
	void				GivePost(uint16 uiWho, uint16 uiPost) override;
	uint16				FindPost(uint16 uiWho) override;
	void				FindSeat(uint16 uiWho, SStepAt* psAt);
	void				FindSeatIn(uint16 uiWho, uint16 uiArea, uint16* puiNearest, SStepAt* psAt);
	void				SetFromHome(uint16 uiWho);
	void				EndFromHome(void);
	int32				GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo);
	int32				GetFarFromHome(uint16 uiWho, SInt32Vec2 sHome, SInt32Vec2 sTo, int32 iRide);
	int32				GetRideTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32				GetRideFor(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, int32 iRide);
	int32				GetFarOrRide(uint16 uiWho, int32 iWalk, int32 iRide);
	int32				GetFarByCar(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iFar);
	int32				GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk);
	int32				GetFarForThem(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk);
	bool				IsDueAbout(uint16 uiWho);
	bool				IsDueSoon(uint16 uiWho);
	uint16				GetWorkArea(uint16 uiWho);
	void				FindRound(uint16 uiWho, SStepAt* psAt);
	bool				FindStorage(uint16 uiWho, uint16 uiArea, SStepAt* psAt);
	void				FindBeat(uint16 uiWho, SStepAt* psAt);
	void				ForgetBrought(void);
	uint32				GetMinuteOfAll(void);
	SInt32Vec2			GetAreaCell(uint16 uiArea);
	bool				IsStopFor(SPost* psPost, uint16 uiArea);
	bool				IsShortOfThings(uint16 uiArea);
	uint16				FindStopFor(uint16 uiWho, SPost* psPost);
	uint16				FindBinsNear(uint16 uiWho, SPost* psPost);
	int32				GetFarFromPolice(uint16 uiWho, SInt32Vec2 sCell);
	uint16				FindLeftVehicle(uint16 uiPost);
	void				FindFarBeat(uint16 uiWho, SStepAt* psAt);
	void				FindByVehicle(uint16 uiWho, SStepAt* psAt);
	bool				FindStop(uint16 uiWho, SStepAt* psAt);
	void				UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt);
	uint32				FindFreeSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot);
	bool				IsAnothers(uint16 uiWho, SPlace sPlace);
	void				FindStanders(void);

	int32				FindKeep(uint16 uiWho);
	uint8				FindRoadFrom(uint16 uiWho);
	uint8				FindCutsFrom(uint16 uiWho);
	bool				IsKeptOffRoad(uint16 uiWho);
	void				PassMoods(void);
	void				MeetBlocked(uint16 uiWho, uint16 uiOther);
	uint8				FindAnger(uint16 uiWho, uint16 uiOther);
	void				SetMood(uint16 uiWho, uint8 uiMood, uint16 uiAbout, uint32 uiTicks);
	void				PassQuarrels(void);
	void				PassPushes(void);
	void				PassWaiting(void);
	uint16				GetPatience(uint16 uiWho);
	bool				IsLastInLine(uint16 uiWho);
	bool				IsInTheWay(uint16 uiWho);
	void				GiveUpWaiting(uint16 uiWho);
	void				PassJam(uint16 uiWho);
	bool				IsPastJam(uint16 uiWho, SPlace sPlace);
	bool				IsPutOff(uint16 uiWho, const SWant* psWant) override;
	SPlace				GetTaskPlace(uint16 uiWho, uint16 uiTask);
	void				PutOff(uint16 uiWho, SWant* psWant) override;
	uint16				GetUnitOfWork(uint16 uiWho);
	uint16				GetToiletAtWork(uint16 uiWho);
	uint16				GetUnitOfToilet(uint16 uiWho);
	uint16				GetOtherOfCouple(uint16 uiWho);
	EKnownDoor			GetOwnDoor(uint16 uiWho, uint16 uiUnit);
	void				AddKnownDoor(uint16 uiUnit, CArrayTemplate<uint16>* pauiDest);
	bool				IsArranged(uint16 uiWho, uint16 uiUnit);
	bool				MustKnock(uint16 uiUnit);
	void				ComeToDoors(uint16 uiWho, SPlace sFrom, SPlace sTo);
	uint16				FindKnock(uint16 uiWho, SPlace sFrom, SPlace sTo);
	void				PassDoors(void);
	bool				IsAnswered(uint16 uiWho, uint16 uiUnit);
	void				GiveUpDoor(uint16 uiWho);
	bool				TurnHome(uint16 uiWho);
	void				TellCode(uint16 uiWho);
	void				TellFriends(void);
	void				PassHeld(void);
	uint16				GetHeldIn(uint16 uiWho);
	bool				SeatHeld(SCase* psCase);
	void				PassTogether(void);
	bool				MayJoin(uint16 uiWho);
	static void			ShareMayJoin(void* pvWalking, size uiFrom, size uiEnd);
	void				PassOnlookers(void);
	void				PassFightsSeen(void);
	void				WatchFight(SFight* psFight);
	void				FindTroubles(void);
	void				TellTrouble(uint16 uiWho, uint16 uiOther, uint8 uiKind);
	void				NoticeTrouble(uint16 uiWho);
	uint8				ChooseOnlook(uint16 uiWho, SCityTrouble* psTrouble);
	bool				HasChildAlong(uint16 uiWho);
	bool				HasTimeToStand(uint16 uiWho);
	void				PassOnlooker(uint16 uiWho);
	void				WatchTrouble(uint16 uiWho, SCityTrouble* psTrouble);
	void				KeepOffTrouble(uint16 uiWho, SCityTrouble* psTrouble);
	bool				IsClearToStand(uint16 uiWho);
	bool				StandStill(uint16 uiWho, SInt32Vec3 sLookAt);
	void				EndOnlook(uint16 uiWho);
	uint8				FindShuns(uint16 uiWho);
	void				TellPaths(void);
	bool				IsDark(void);
	void				PassTalks(void);
	bool				MayTalk(uint16 uiWho);
	static void			ShareMayTalk(void* pvPeople, size uiFrom, size uiEnd);
	uint16				GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast);
	void				AskAlong(uint16 uiWho);
	bool				Ask(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop);
	bool				Invite(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop);
	bool				IsFreeToAsk(uint16 uiWho);
	void				PassChildren(void);
	bool				IsChildrensDriver(uint16 uiVehicle, uint16 uiDriver);
	bool				MayBring(uint16 uiVehicle, uint16 uiChild);
	static bool			IsTaskOut(uint16 uiTask);
	static bool			IsMealOut(uint16 uiTask);
	bool				IsSettingOut(uint16 uiWho);
	bool				IsDoneOut(uint16 uiWho);
	bool				IsChildSettingOut(uint16 uiDriver, uint16 uiChild);
	bool				IsBroughtBy(uint16 uiWho, uint16 uiChild);
	bool				IsAnyBroughtBy(uint16 uiWho);
	void				PassChildOf(uint16 uiVehicle, uint16 uiDriver, uint16 uiChild);
	bool				MayComeAlong(uint16 uiChild);
	bool				BringChild(uint16 uiWho, uint16 uiChild);
	uint16				FindOutingVehicle(uint16 uiWho);
	static bool			IsPastime(uint16 uiTask);
	void				FindOuting(uint16 uiWho, SWant* psWant);
	bool				IsOutingTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo);
	bool				FindFarMeal(uint16 uiWho, uint16 uiVehicle, SWant* psWant);
	bool				FindFarFriend(uint16 uiWho, uint16 uiVehicle, SWant* psWant);
	bool				FindFarPark(uint16 uiWho, SStepAt* psAt);
	bool				IsFetched(uint16 uiWho, uint16 uiChild);
	bool				TurnTo(uint16 uiVehicle, uint16 uiWho);
	bool				IsInviteOver(uint16 uiWho);
	SPlace				GetSeatSide(uint16 uiWho);
	bool				FindInvited(uint16 uiWho, SWant* psWant);
	void				FindVisit(uint16 uiWho, SWant* psWant);
	void				MakeAppointments(void);
	void				MakeAppointment(uint16 uiWho);
	uint16				FindNearestToPair(uint16 uiWho);
	bool				SettleToMeet(uint16 uiWho, uint16 uiOther);
	bool				MayMeet(uint16 uiWho);
	bool				FindMeetingPlace(uint16 uiWho, uint16 uiOther, SAppointment* psDest);
	bool				IsNearToMeet(uint16 uiWho, SInt32Vec2 sCell);
	uint16				FindShopBetween(uint16 uiWho, uint16 uiOther, uint8 uiService);
	uint16				FindNextShopBetween(SInt32Vec2 sOne, SInt32Vec2 sOther, uint8 uiService, int32* piLast);
	bool				FindMeetingTime(uint16 uiWho, uint16 uiOther, SAppointment* psDest);
	void				FindMeetWays(uint16 uiWho, SPlace sPlace, SMeetWays* psDest);
	bool				IsFreeToMeet(uint16 uiWho, const SMeetWays* psWays, uint16 uiMinute);
	bool				IsToBeOpen(uint16 uiShop, uint8 uiService, uint16 uiMinute);
	bool				IsWaitingToMeet(uint16 uiWho);
	int32				GetMinutesToSetOut(uint16 uiWho);
	bool				IsKeptFromMeeting(uint16 uiWho, uint32 uiOffer);
	void				FindAppointment(uint16 uiWho, SWant* psWant);
	bool				FindMeeting(uint16 uiWho, SStepAt* psAt);
	void				PassAppointment(uint16 uiWho);
	void				FindFamily(uint16 uiWho, SWant* psWant);
	void				FindPlay(uint16 uiWho, SWant* psWant);
	bool				IsSeenTo(uint16 uiWho, uint16 uiChild);
	void				FindOutdoors(uint16 uiWho, SWant* psWant);
	bool				FindBench(uint16 uiWho, SWant* psWant);
	void				PassRide(uint16 uiWho);
	bool				IsRidingWith(uint16 uiWho, uint16 uiOther);
	void				FindBusking(uint16 uiWho, SWant* psWant);
	bool				FindPitch(uint16 uiWho, SPlace* psDest);
	void				FindGangWant(uint16 uiWho, SWant* psWant);
	bool				FindCorner(uint16 uiWho, SPlace* psDest);
	bool				FindAtFront(uint16 uiWho, SPlace* psDest);
	bool				IsFrontTime(uint16 uiWho);
	void				HealGang(uint8 uiGang);
	void				PayHelpers(SFamily* psFamily);
	void				PayHelper(SFamily* psFamily, uint16 uiWho);
	bool				IsHelperFor(uint16 uiWho, bool bOfficer);
	uint16				FindHelper(bool bOfficer);
	uint16				FindNextBoss(uint16 uiWho);
	void				BringArms(uint8 uiGang);
	int32				GetProtectionDue(uint16 uiShop);
	uint16				FindFromGang(uint8 uiGang, SPlace sTo, uint16 uiNot);
	bool				FindProtection(uint8 uiGang, SCrime* psDest);
	void				PassProtection(void);
	SInt32Vec2			GetWhereabouts(uint16 uiWho);
	bool				FindProwl(uint8 uiGang, uint32 uiChance, SInt32Vec2* psDest);
	uint16				FindAvenger(uint8 uiGang, uint16 uiOn, uint16 uiNot);
	void				PassFate(uint8 uiGang);
	void				PoachFor(uint8 uiGang);
	bool				IsColourUsed(uint8 uiColour);
	void				PassFates(void);
	void				PunishShop(SCrime* psCrime, SProtected* psShop, uint16 uiKeeper);
	bool				IsSeenWithout(SRideTaken* psTaken);
	void				RideWithout(SRideTaken* psTaken);
	void				FindVisitorWant(uint16 uiWho, SCityVisitor* psVisitor, SWant* psWant);
	bool				BuyPresent(uint16 uiWho, SCityVisitor* psVisitor);
	uint32				FindOutdoorSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost);
	SInt32Vec2			GetAnyNear(SInt32Vec2 sCell, int32 iFar);
	bool				IsMindedToGoOut(uint16 uiWho, uint32 uiOneIn);
	bool				FindStroll(uint16 uiWho, SStepAt* psAt);
	uint16				GetBreathMost(uint16 uiWho);
	bool				IsJogger(uint16 uiWho);
	bool				IsMindedToJog(uint16 uiWho);
	bool				FindJogHome(uint16 uiWho, SPlace* psVia);
	bool				IsLateForPost(uint16 uiWho, uint16 uiLeft);
	uint8				FindHaste(uint16 uiWho);
	void				PassHaste(void);
	bool				FindYard(uint16 uiWho, SStepAt* psAt);
	uint16				FindPlayingOut(uint16 uiWho);
	bool				FindOutdoorPlace(uint16 uiWho, SInt32Vec2 sCell, SStepAt* psAt);
	void				LookForMeal(uint16 uiWho, CChooser* pcChooser);
	void				LookAtMeal(uint16 uiWho, CChooser* pcChooser, uint32 uiOffer, uint32* puiNearest, uint16* puiLeast);
	uint32				FindStall(uint16 uiWho, int32 iFarMost);
	void				FindSnack(uint16 uiWho, SWant* psWant);
	void				LookByStall(uint16 uiWho, uint16 uiStall, CChooser* pcChooser);
	bool				HasFoodAtHome(uint16 uiWho);
	void				FindSupper(uint16 uiWho, SWant* psWant);
	void				FindBreakfast(uint16 uiWho, SWant* psWant);
	void				EatFirst(uint16 uiWho, SWant* psWant);
	uint16				GetToBeReady(uint16 uiWho) override;
	bool				GoesFirst(uint16 uiWho);
	void				FindToiletFirst(uint16 uiWho, SWant* psWant);
	bool				IsAtStall(uint16 uiWho);
	bool				IsHoldingOn(uint16 uiWho) override;
	bool				FindWantedCell(uint16 uiWho, const SWant* psWant, SInt32Vec2* psDest);
	bool				IsForTaxi(uint16 uiWho, const SWant* psWant, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	uint16				FindLiftBy(SInt32Vec2 sFrom, uint16 uiTask, int32 iFar);
	bool				IsFreeForFare(uint16 uiDriver, uint16 uiVehicle, uint16 uiTask);
	void				CallLift(uint16 uiWho, SWant* psWant);
	bool				IsFareHere(uint16 uiDriver);
	void				PayFares(void);
	bool				PayFare(uint16 uiWho, uint16 uiFare);
	bool				FindLiftStop(uint16 uiVehicle, SInt32Vec2 sNear, SInt32Vec2* psDest, bool bFetched = false);
	SLift*				FindLiftOf(uint16 uiWho);
	bool				IsAwaitingLift(uint16 uiWho);
	bool				LiftUp(SLift* psLift);
	void				LayDown(SLift* psLift, SPlace sPlace);
	bool				PassStretcher(SLift* psLift);
	SLift*				FindLiftFor(uint16 uiDriver);
	SLift*				FindLiftIn(uint16 uiVehicle);
	bool				FindLiftPlace(uint16 uiWho, SStepAt* psAt);
	bool				FindFare(uint16 uiWho, SStepAt* psAt);
	bool				FindFareTo(uint16 uiWho, SStepAt* psAt);
	bool				GoWithoutLift(SLift* psLift);
	bool				PassLift(SLift* psLift);
	void				PassLifts(void);
	int32				GetTalkative(uint16 uiWho);
	bool				CanStopToTalk(uint16 uiWho);
	uint32				GetPairHash(uint16 uiWho, uint16 uiOther, uint32 uiSalt);
	void				MeetInStreet(uint16 uiWho);
	bool				MayMeet(uint16 uiWho, uint16 uiOther);
	bool				IsAtEase(uint16 uiWho);
	bool				IsBesideToTalk(uint16 uiWho, uint16 uiOther);
	void				TalkBeside(uint16 uiWho);
	bool				IsWithThem(uint16 uiWho);
	uint16				FindBeside(uint16 uiWho);
	void				BeginTalk(uint16 uiWho, uint16 uiOther, uint32 uiTicks, bool bStreet);
	void				PassTalk(uint16 uiWho);
	void				StayFor(uint16 uiWho, uint16 uiGuest);
	void				FindSeatByThem(uint16 uiWho, SStepAt* psAt);
	void				EndTalk(uint16 uiWho);
	bool				IsEitherWith(uint16 uiWho, uint16 uiOther);
	uint16				FindCompany(uint16 uiWho);
	void				PassCustomers(void);
	void				PassSmokes(void);
	void				ConsiderCompany(uint16 uiWho, uint16 uiOther, uint16* puiNearest, int32* piNearest);
	bool				IsFreeToJoin(uint16 uiWho);
	bool				IsSameWay(uint16 uiWho, uint16 uiOther);
	bool				IsLeader(uint16 uiWho, uint16 uiOther);
	void				WaitForCompany(uint16 uiWho, uint16 uiOther);
	void				PickUpWalk(uint16 uiWho);
	void				FindGoing(void);
	void				FindOpen(void);
	uint16				GetKnownLot(uint16 uiWho);
	uint16				FindLotNear(SInt32Vec2 sCell);
	uint32				FindOfferIn(uint16 uiWho, uint16 uiShop, uint8 uiService, uint16 uiTask);
	void				LookInShops(uint16 uiWho, CChooser* pcChooser, uint8 uiService);
	void				LookAtTask(CChooser* pcChooser, uint16 uiArea, uint16 uiTask);
	void				LookAtShared(uint16 uiWho, CChooser* pcChooser);
	void				LookAroundTown(uint16 uiWho, CChooser* pcChooser);
	uint16				GetOpenShop(uint16 uiLot, uint8 uiService, int32 iWhich);
	uint16				GetShopAt(SPlace sPlace);
	uint16				FindShopFor(uint16 uiWho, uint8 uiService);
	bool				FindInShop(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	bool				IsAtShop(uint16 uiWho, uint16 uiShop);
	SPlace				GetOutside(uint16 uiWho);
	bool				FindBesideThem(uint16 uiWho, SStepAt* psAt);
	bool				FindNextTo(uint16 uiWho, SPlace sThem, int32 iBeside, SPlace* psDest);
	bool				FindGrieving(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt);
	bool				FindGrievingPlace(uint16 uiWho, SPlace* psDest);
	int32				GetBesideFar(uint16 uiWho, int32 iBeside);
	bool				FindWhereAbout(uint16 uiWho, SPlace* psDest);
	bool				FindAtPolice(uint16 uiWho, SStepAt* psAt);
	bool				HasPhone(uint16 uiWho, uint16 uiArea, SStepAt* psAt);
	uint16				FindOfficerNear(uint16 uiWho);
	uint32				FindCallBox(SInt32Vec2 sFrom);
	void				FindPhone(uint16 uiWho, SStepAt* psAt);
	void				AddLostProperty(void);
};


#endif // __CITY_BEHAVIOUR_H__

