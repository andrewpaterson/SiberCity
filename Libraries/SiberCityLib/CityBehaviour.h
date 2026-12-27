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
#include "CityHomes.h"
#include "CityLayers.h"
#include "CityPeopleFormat.h"
#include "CityTroubles.h"
#include "CityWalkers.h"
#include "SeatSteps.h"
#include "StandingPlaces.h"
#include "PeoplePlan.h"
#include "PersonThings.h"
#include "PersonWear.h"
#include "ReportLink.h"


#define OUTING_MINUTES	120		//They don't set out for fun when they're due somewhere sooner than this.
#define TOGETHER_TICKS	8		//Between looks for who could walk together.
#define ONLOOK_TICKS	4		//Between looks at who's arguing or fighting.
#define TALK_TICKS		2		//Between looks for who meets somebody they know on their way,
#define TALK_LOOKS		32		//and for who has somebody to talk to where they are.


//What the people of a city live among.  All of it outlives them.
struct SCityParts
{
	CCityMaker*		pcCity;
	CFootPaths*		pcPaths;
	CIndoorWays*	pcWays;
	CCityRoutes*	pcRoutes;
	CCityHomes*		pcHomes;
	CCityTraffic*	pcTraffic;		//May be NULL.
};


//Someone as they're to be drawn.
struct SPersonShown
{
	SPersonWear*	psWear;
	SInt32Vec3		sPlace;		//In WALK_UNITS: their feet, or what's under their hips if they sit, or their middle if they lie.
	EPersonPose		ePose;
	uint32			uiWalked;	//For the frames of a walk.
	int32			iStorey;
	bool			bRaised;	//On the way to or from a train: whether they're seen goes by how high they are, not by a storey.
	uint8			uiFacing;	//ECitySide.
	EPersonThing	eCarried;	//What they've in their hands.  A baby is one of these itself (TH_BabyLying), and nothing else of it counts.
	bool			bBaby;
	bool			bInside;	//In a sleeping pod, where nobody outside it sees them.
	bool			bOn;		//On a seat or a bed, or in what they use, and not on the floor.
	uint8			uiSmoke;	//EPersonSmoke.
	bool			bHeld;		//A young child whose hand is held,
	SInt32Vec3		sHeldFrom;	//and where whoever holds it is from them.
};


//Who walks with whom.
struct SCompany
{
	SPlace	sGoal;		//Of the trip that uiWaited is of.
	uint32	uiLed;		//The tick that somebody was last found to be at their side, or they at somebody's,
	uint32	uiWaits;	//and that they last waited, or were waited for.  0 if they don't.
	uint16	uiWaited;	//Ticks.

	void	Init(void);
};


//Something that lies about.
struct SItemShown
{
	SInt32Vec3		sPlace;		//In WALK_UNITS.
	EPersonThing	eThing;
	int32			iStorey;
};


//Somewhere that still wants people: a lot that isn't gone into, or places of one kind in one firm.
struct SCityWork
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint8	uiKind;		//Of work, or WORK_KIND_NONE.
	uint32	uiSpot;		//The last of its spots that's taken, or HOME_SPOTS_NONE.
	uint8	uiShift;	//How many shifts of that one are, 0 for all of them.
	uint16	uiPlaces;	//That are left,
	uint16	uiFilled;	//and that aren't.
	uint16	uiLast;		//The last who got one there, or BEHAVIOUR_NONE.
};


//Somebody who could work and has nowhere to.
struct SJobless
{
	uint16		uiWho;
	SInt32Vec2	sHome;	//The street by their door.
};


//Where children go: the rooms of one storey of a school, or a whole one that isn't gone into.
struct SCitySchool
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint32	uiDesk;		//The spot of the next that nobody has, HOME_SPOTS_NONE when there are no more.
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


//What's known of somebody only for as long as the city's open: none of it is saved.
struct SPersonNow
{
	SCityMood	sMood;
	SCityJam	sJam;
	SCompany	sCompany;
	SOnlooker	sOnlooker;
	STalk		sTalk;
	SInvite		sInvite;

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


//Everyone who lives in a city, and all they do: the last of behaviour's layers (ProceduralLib), whose places are the
//city's lots, rooms and streets, and whose offers are made by what stands in its homes.
//
//Everybody's needs, ties, money and tasks are brought up to date once a minute.  Those who go from one building to
//another walk there (CCityWalkers), and so does anyone who's near what's being watched, indoors too; the rest are
//somewhere else after as long as it would take.
class CCityBehaviour : public CPersonWorld
{
CONSTRUCTABLE(CCityBehaviour);
DESTRUCTABLE(CCityBehaviour);
protected:
	SCityParts						msParts;
	CCityWalkers					mcWalkers;
	CStandingPlaces					mcStanding;
	CSeatSteps						mcSeatSteps;
	CCityTroubles					mcTroubles;
	CArrayTemplate<SPersonNow>		masNow;			//By who they are.
	uint32						muiTicks;
	uint32						muiMinuteAt;	//The tick that this minute began at.
	CArrayTemplate<SCityQuarrel>	masQuarrels;
	CArrayTemplate<SCityQuarrel>	masPushed;		//Those who'll have it out with whoever pushed them, if they get to in time.
	CCityLayers						mcLayers;
	CArrayTemplate<uint8>			mauiUp;			//How many are awake in each room, as it was at the minute.
	CArrayTemplate<uint32>			mauiCustomers;	//By room, the tick that somebody was last at a counter in it.
	CArrayTemplate<SPersonWear>		masLooks;		//By who they are.
	CArrayTemplate<uint32>			mauiBeds;		//The spot each sleeps at, the same.
	CArrayTemplate<SHomeHolders>	masHolders;		//By dwelling.
	CArrayTemplate<uint32>			mauiPostSpots;	//By post, HOME_SPOTS_NONE for one that's somewhere not gone into.
	CArrayTemplate<uint8>			mauiLonger;		//How long each's way to work or to school takes, in WAY_AS_RECKONED-ths of what's reckoned.
	CArrayTemplate<uint16>			mauiArrived;
	bool							mbFromHome;		//Ways are from someone's home, and measured and not reckoned: only between SetFromHome and when that's
													//looked for, and so never when it's saved.
	CArrayTemplate<SItemShown>		masLying;		//Where it's watched.
	CArrayTemplate<uint16>			mauiOpen;		//By area: what a shop's open for, a bit for each EShopService.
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

	void				Tick(void);
	void				SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool				GetShown(uint16 uiWho, SPersonShown* psDest);
	bool				FindShown(uint16 uiWho, SPersonShown* psDest);
	bool				IsHeld(uint16 uiBaby);
	SCityMood*			GetMood(uint16 uiWho);
	SCityJam*			GetJam(uint16 uiWho);
	SCompany*			GetCompany(uint16 uiWho);
	size				NumLyingShown(void);
	SItemShown*			GetLyingShown(size ui);
	CCityWalkers*		GetWalkers(void);
	CCityLayers*		GetLayers(void);
	CCityTroubles*		GetTroubles(void);
	SOnlooker*			GetOnlooker(uint16 uiWho);
	STalk*				GetTalk(uint16 uiWho);
	bool				IsTalking(uint16 uiWho);
	SInvite*			GetInvite(uint16 uiWho);
	bool				IsRoomLit(uint16 uiRoom);
	void				PutInRecords(void);
	SPersonWear*		GetLook(uint16 uiWho);
	uint32				GetBed(uint16 uiWho);
	SHomeHolders*		GetHolders(uint16 uiDwelling);
	uint16				GetLotOfPost(uint16 uiPost);
	uint32				GetPostSpot(uint16 uiPost);
	const SWorkKind*	GetWorkOf(uint16 uiPost);

	void				NextMinute(void) override;
	void				TakeTurn(uint16 uiWho) override;
	void				TakeSeenTurn(uint16 uiWho) override;
	uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				IsHome(uint16 uiWho) override;
	uint8				GetPlaceSafety(uint16 uiWho) override;
	uint8				GetDaysWell(uint16 uiWho) override;
	void				TroubleAt(SPlace sPlace, uint8 uiKind) override;
	void				LookAround(uint16 uiWho, CChooser* pcChooser) override;
	uint16				GetPrice(uint32 uiOffer) override;
	bool				IsServed(uint16 uiWho) override;
	uint32				FindBedToRest(uint16 uiWho) override;
	bool				IsShutIn(uint16 uiWho);
	bool				DressFor(uint16 uiWho, uint8 uiDress) override;
	void				Settle(uint16 uiHousehold) override;
	uint32				FindWorkOffice(uint16 uiWho) override;
	bool				MayTake(uint16 uiWho, uint32 uiOffer) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	uint32				FindOffer(uint16 uiWho, uint16 uiTask) override;
	uint16				FindCompanion(uint16 uiWho) override;
	bool				CanSeekOut(uint16 uiWho, uint16 uiOther) override;
	void				FindWant(uint16 uiWho, SWant* psWant) override;
	uint16				GetWashPrice(uint16 uiWho) override;
	bool				IsOpen(uint16 uiShop, uint8 uiService);
	uint16				FindVictim(uint16 uiWho) override;
	uint16				FindWitness(uint16 uiWho, uint16 uiAgainst) override;
	bool				FindCell(uint16 uiWho, SPlace* psDest) override;

	size				NumOut(void);
	size				NumAtPosts(void);
	size				NumAsleep(void);
	void				AppendName(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);
	void				Describe(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);
	void				AppendWhatFor(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);

protected:
	void				InitUnsaved(void);
	void				SetParts(const SCityParts* psParts);
	SRoomSpot*			GetSpot(uint32 uiSpot);
	SHomeArea*			GetArea(size uiArea);
	SCityLot*			GetLot(size uiLot);
	uint16				GetRoomAt(SPlace sPlace);
	uint16				GetTaskOf(uint16 uiWho);
	void				AddDwellings(void);
	SInt32Vec2			GetDwellingCell(uint16 uiDwelling);
	void				SetRents(void);
	bool				IsInStreet(uint16 uiWho);
	bool				IsOnBeat(uint16 uiWho);
	void				CountPassing(void);
	void				CountInRooms(void);
	void				PutPeopleInRecords(void);
	void				PutTrafficInRecords(void);
	void				CountOnLine(uint8 uiKind, uint8 uiSide);
	void				PutWaitingInRecords(void);
	void				AddPeople(CPeoplePlan* pcPlan);
	uint16				GetNearInNumber(uint16 uiWho, int16 iFar);
	void				AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho);
	void				AddTies(CPeoplePlan* pcPlan);
	void				AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason);
	void				AddPosts(CPeoplePlan* pcPlan);
	void				FindWorkplaces(CArrayTemplate<SCityWork>* pasWork);
	void				AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, uint8 uiHomeKind);
	uint16				AddPostIn(SCityWork* psWork, uint16 uiWage);
	uint16				AddPostAt(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank, uint32 uiSpot);
	void				AddVacancies(CArrayTemplate<SCityWork>* pasWork);
	void				FindSchools(CArrayTemplate<SCitySchool>* pasSchools);
	void				AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools);
	void				AddCots(void);
	bool				GetHoursAlone(uint16 uiHousehold, STimetableEntry* psDest);
	uint16				FindCot(uint16 uiBaby);
	void				FitNursery(uint16 uiHousehold);
	bool				IsGoneInto(size uiLot);
	SInt32Vec2			GetHomeCell(uint16 uiWho);
	void				AddBelongings(void);
	void				ShareBeds(uint16 uiHousehold);
	void				Begin(uint16 uiMinute);
	void				PutWhereTheyAre(uint16 uiWho);
	void				PassTime(uint16 uiMinutes);
	void				StartWalks(void);

	void				Follow(uint16 uiWho);
	SPlace				FindStanding(uint16 uiWho);
	bool				IsQueuing(uint16 uiWho);
	SPlace				FindInQueue(uint16 uiWho);
	bool				IsGoing(uint16 uiWho);
	void				LearnWay(uint16 uiWho);
	void				GivePost(uint16 uiWho, uint16 uiPost) override;
	uint16				FindPost(uint16 uiWho) override;
	void				FindSeat(uint16 uiWho, SStepAt* psAt);
	void				FindSeatIn(uint16 uiWho, uint16 uiArea, uint16* puiNearest, SStepAt* psAt);
	void				SetFromHome(uint16 uiWho);
	int32				GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo);
	int32				GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk);
	bool				IsDueAbout(uint16 uiWho);
	bool				IsDueSoon(uint16 uiWho);
	uint16				GetWorkArea(uint16 uiWho);
	void				FindRound(uint16 uiWho, SStepAt* psAt);
	void				FindBeat(uint16 uiWho, SStepAt* psAt);
	void				UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt);
	uint32				FindFreeSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot);
	bool				IsAnothers(uint16 uiWho, SPlace sPlace);
	uint32				FindSpotOf(uint16 uiWho);
	SHomeArea*			GetHomeArea(uint16 uiWho);
	uint16				GetTended(uint16 uiWho);
	void				FindLying(void);
	void				FindStanders(void);

	int32				FindKeep(uint16 uiWho);
	uint8				FindRoadFrom(uint16 uiWho);
	uint8				FindCutsFrom(uint16 uiWho);
	bool				IsKeptOffRoad(uint16 uiWho);
	bool				IsHurried(uint16 uiWho);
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
	bool				AppendMood(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks);
	uint8				GetArguingPose(uint16 uiWho);
	void				PassHeld(void);
	void				PassTogether(void);
	void				PassOnlookers(void);
	void				FindTroubles(void);
	void				TellTrouble(uint16 uiWho, uint16 uiOther, uint8 uiKind);
	SInt32Vec3			GetFeet(uint16 uiWho);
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
	void				FindTroubleSide(uint16 uiWho, uint8* puiFacing);
	uint8				FindShuns(uint16 uiWho);
	void				TellPaths(void);
	bool				IsDark(void);
	void				AppendOnlook(CChars* pszDest, uint16 uiWho);
	void				AppendRoadside(CChars* pszDest, uint16 uiWho);
	void				PassTalks(void);
	uint16				GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast);
	void				AskAlong(uint16 uiWho);
	bool				Ask(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop);
	bool				IsFreeToAsk(uint16 uiWho);
	bool				IsInviteOver(uint16 uiWho);
	SPlace				GetSeatSide(uint16 uiWho);
	bool				FindInvited(uint16 uiWho, SWant* psWant);
	void				FindVisit(uint16 uiWho, SWant* psWant);
	void				FindFamily(uint16 uiWho, SWant* psWant);
	void				FindPlay(uint16 uiWho, SWant* psWant);
	bool				IsSeenTo(uint16 uiWho, uint16 uiChild);
	void				FindOutdoors(uint16 uiWho, SWant* psWant);
	bool				FindBench(uint16 uiWho, SWant* psWant);
	uint32				FindOutdoorSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost);
	SInt32Vec2			GetAnyNear(SInt32Vec2 sCell, int32 iFar);
	bool				FindStroll(uint16 uiWho, SStepAt* psAt);
	bool				FindYard(uint16 uiWho, SStepAt* psAt);
	uint16				FindPlayingOut(uint16 uiWho);
	bool				FindOutdoorPlace(uint16 uiWho, SInt32Vec2 sCell, SStepAt* psAt);
	void				LookForMeal(uint16 uiWho, CChooser* pcChooser);
	void				LookAtMeal(uint16 uiWho, CChooser* pcChooser, uint32 uiOffer, uint32* puiNearest, uint16* puiLeast);
	uint32				FindStreetMachine(uint16 uiWho);
	bool				HasFoodAtHome(uint16 uiWho);
	void				FindSupper(uint16 uiWho, SWant* psWant);
	bool				IsVisitTask(uint16 uiTask);
	int32				GetTalkative(uint16 uiWho);
	bool				CanStopToTalk(uint16 uiWho);
	uint32				GetPairHash(uint16 uiWho, uint16 uiOther, uint32 uiSalt);
	void				MeetInStreet(uint16 uiWho);
	bool				IsAtEase(uint16 uiWho);
	bool				IsBesideToTalk(uint16 uiWho, uint16 uiOther);
	void				TalkBeside(uint16 uiWho);
	void				BeginTalk(uint16 uiWho, uint16 uiOther, uint32 uiTicks, bool bStreet);
	void				PassTalk(uint16 uiWho);
	void				StayFor(uint16 uiWho, uint16 uiGuest);
	void				FindSeatByThem(uint16 uiWho, SStepAt* psAt);
	void				EndTalk(uint16 uiWho);
	bool				IsWith(uint16 uiWho, uint16 uiOther);
	bool				IsEitherWith(uint16 uiWho, uint16 uiOther);
	bool				ShowTalk(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void				FaceSide(SInt32Vec3 sFrom, SInt32Vec3 sTo, uint8* puiFacing);
	uint16				FindCompany(uint16 uiWho);
	void				PassCustomers(void);
	void				PassSmokes(void);
	const SWorkKind*	GetWorkAtHand(uint16 uiWho);
	bool				IsWithoutCustomers(uint16 uiWho);
	bool				IsOnGuard(uint16 uiWho);
	bool				IsIdle(uint16 uiWho, const STaskStep* psStep, uint8 uiPose);
	bool				IsNearlyFedUp(uint16 uiWho);
	uint16				GetMinutesAt(uint16 uiWho);
	bool				IsLeaner(uint16 uiWho);
	bool				IsSmokingNow(uint16 uiWho, uint32 uiStood);
	void				ShowSmoke(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void				ShowHabit(uint16 uiWho, uint32 uiStood, uint8 uiLook, uint8* puiPose, SPersonShown* psDest);
	void				ShowWalking(uint16 uiWho, uint8 uiPose, SPersonShown* psDest);
	void				ShowOnSpot(uint16 uiWho, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest);
	void				ShowOnFloor(uint16 uiWho, const STaskStep* psStep, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest);
	void				ShowStopped(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void				ShowStanding(uint16 uiWho, const STaskStep* psStep, bool bAtSpot, uint8* puiPose, SPersonShown* psDest);
	void				AppendWaiting(CChars* pszDest, uint16 uiWho);
	bool				IsHandHeld(uint16 uiWho, SInt32Vec3* psFrom);
	void				ConsiderCompany(uint16 uiWho, uint16 uiOther, uint16* puiNearest, int32* piNearest);
	bool				IsFreeToJoin(uint16 uiWho);
	bool				IsSameWay(uint16 uiWho, uint16 uiOther);
	bool				IsLeader(uint16 uiWho, uint16 uiOther);
	void				WaitForCompany(uint16 uiWho, uint16 uiOther);
	void				PickUpWalk(uint16 uiWho);
	void				FindGoing(void);
	void				FindOpen(void);
	uint16				GetKnownLot(uint16 uiWho);
	uint32				FindOfferIn(uint16 uiWho, uint16 uiShop, uint8 uiService, uint16 uiTask);
	void				LookInShops(uint16 uiWho, CChooser* pcChooser, uint8 uiService);
	void				LookAtTask(CChooser* pcChooser, uint16 uiArea, uint16 uiTask);
	void				LookAroundTown(uint16 uiWho, CChooser* pcChooser);
	uint16				GetOpenShop(uint16 uiLot, uint8 uiService, int32 iWhich);
	uint16				GetShopAt(SPlace sPlace);
	uint16				FindShopFor(uint16 uiWho, uint8 uiService);
	bool				FindInShop(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	void				FillShops(CArrayTemplate<SCityWork>* pasWork);
	void				FillShop(SCityWork* psWork, CArrayTemplate<SJobless>* pasFree);
	bool				IsPoliceWork(SCityWork* psWork);
	bool				IsShortOfStaff(SCityWork* psWork);
	SPlace				GetOutside(uint16 uiWho);
	bool				IsWithin(uint16 uiWho, uint16 uiOther, int32 iFar);
	bool				FindBesideThem(uint16 uiWho, SStepAt* psAt);
	void				FaceThem(uint16 uiWho, uint8* puiFacing);
};


EPersonPose		GetPoseOf(uint8 uiPose);
EPersonThing	GetThingOf(uint8 uiKind, uint8 uiState);


#endif // __CITY_BEHAVIOUR_H__

