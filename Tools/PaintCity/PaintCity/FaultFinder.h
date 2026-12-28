/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FAULT_FINDER_H__
#define __FAULT_FINDER_H__
#include "ThreadLib/WorkerThreadJobs.h"
#include "FaultFigure.h"
#include "PersonView.h"


#define FAULT_NOTE		240
#define MOST_LOOKS		FP_Max			//More than there are steps, or poses that are looked at.
#define FAULT_FOLDER	"faults/"		//In LOOK_FOLDER.
#define SEEN_FAULT		.6				//A check that's this bad's worth saying.


//What's looked for.
enum EFaultCheck
{
	FC_Changes,
	FC_Skin,
	FC_Missing,
	FC_Strays,
	FC_Filled,
	FC_Scraps,
	FC_Marked,
	FC_Eyes,
	FC_Order,
	FC_Views,
	FC_Gaits,
	FC_Stride,
	FC_Moves,
	FC_Light,
	FC_Splits,
	FC_Glints,

	FC_Max,
};


struct SFaultCheck
{
	const char*	szName;
	const char*	szWhy;			//Or NULL.
	float64		fLeast;			//Fewer pixels than these aren't worth a look.
	SPaint		sMark;			//What it's marked with in the pictures.
};


enum EFaultAct
{
	FA_Walking,
	FA_Running,
	FA_Poses,			//Each of the rest but lying, as a step.

	FA_Max,
	FA_Gaits = FA_Poses,
};


struct SFaultMark
{
	int32		iStep;			//From 1.
	ECutPart	ePart;			//A head's are from its joint, and the others' as the figure's drawn.
	SPoint		sAt;
};


typedef CListOf<SFaultMark>	CFaultMarks;


//Something that's suspected.
struct SFault
{
	EFaultCheck		eCheck;
	float64			fSize;
	float64			fBad;				//1 is as bad as the worst sixth of everybody's.
	EPaintedPerson	eWho;
	bool			bBack;
	ECutPart		ePart;
	const char*		szLimb;				//Or "".
	EFaultAct		eAct;
	uint32			uiSteps;			//A bit for each, from 1.
	EPaintedPerson	eOn;				//Whose things it shows on, or PN_None for their own.
	size			uiFound;			//How many were found before it.
	char			szNote[FAULT_NOTE];
	CFaultMarks		cMarks;
};


typedef CListOf<SFault>	CFaults;


//One piece of somebody, and all that's suspected of it, the worst first.
struct SFaultyPiece
{
	float64			fBad;
	EPaintedPerson	eWho;
	ECutPart		ePart;
	bool			bBack;
	EFaultAct		eAct;
	CFaults			cFaults;
};


typedef CListOf<SFaultyPiece>	CFaultyPieces;


//How much of a limb is of each kind in each step of a walk or a run, of theirs and of the figure's.
struct SLimbKinds
{
	bool		bThere;
	SKindSizes	asGame[FIGURE_STEPS];
	SKindSizes	asFigure[FIGURE_STEPS];
};


//What's found of someone from one side, and what others are looked at beside.
struct SPersonFaults
{
	CFaults		cAlone;
	CFaults		cOnOthers;
	CFaults		cPoses;
	SLimbKinds	aasLimbs[FA_Gaits][LB_Max];
	CPointSet	acHiddenLegs[FIGURE_STEPS];		//What their own top's in front of, walking.
};


//A limb of someone's in every step or pose that's looked at.
struct SLimbLooks
{
	ECutPart	ePart;
	ELimb		eLimb;
	bool		bWhole;						//Trousers and skirts are judged whole, as anybody's jacket may be over them.
	int32		iLooks;
	CPoints		acGame[MOST_LOOKS];			//What there is of it.
	CPoints		acFigure[MOST_LOOKS];
	SKindSizes	asGame[MOST_LOOKS];
	SKindSizes	asFigure[MOST_LOOKS];
};


//What's looked at to find someone's faults from one side.
class CPersonLooker
{
protected:
	SPersonFaults*			mpsDest;
	CFaults*				mpcFaults;
	const SGamePerson*		mpsGame;
	const SPaintedPerson*	mpsPerson;
	EPaintedPerson			mePerson;
	bool					mbBack;
	bool					mbNet;
	EFaultAct				meAct;
	CPaints					mcBare;
	CListOf<SBesideFigure>	mcLooks;

public:
	void		Init(SPersonFaults* psDest, const SGamePerson* psGame, EPaintedPerson ePerson, bool bBack);

protected:
	void		Add(EFaultCheck eCheck, float64 fSize, ECutPart ePart, const char* szLimb, uint32 uiSteps, const char* szNote, const CFaultMarks& cMarks);		//If it's enough to be worth a look.
	bool		IsSkin(const SFigurePaint& s) const;
	CListOf<ELimb>	FindLimbs(ECutPart ePart, uint32 uiSkipped) const;		//In every look but those that have a bit.  In the order of their names.
	void		LookAt(SLimbLooks* psDest, ECutPart ePart, ELimb eLimb) const;		//In every one there is.
	CPoints		FindMissing(const SLimbLooks* psLimb, int32 iLook) const;		//What the figure has and they've nothing of, an edge's width in.
	CPoints		FindMarked(ECutPart ePart, int32 iLook) const;					//Skin where the figure has none, and little bits of it by themselves.
};


//How someone walks and runs, and their head.
class CStepFaults : public CPersonLooker
{
public:
	void		Find(bool bFarFist);

protected:
	void		FindInGait(EFaultAct eAct, bool bFarFist);
	void		CheckColours(const SLimbLooks* psLimb);
	void		CheckSkin(const SLimbLooks* psLimb);
	void		CheckMissing(const SLimbLooks* psLimb);
	void		CheckGlints(const SLimbLooks* psLimb);
	void		CheckLight(const SLimbLooks* psLimb);
	void		CheckMoves(const SLimbLooks* psLimb);
	void		CheckSplits(const SLimbLooks* psLimb);
	void		CheckBits(ECutPart ePart);
	void		AddBits(EFaultCheck eCheck, ECutPart ePart, const CPoints* acBits);
	CPoints		FindScraps(int32 iLook) const;
	CPoints		FindStrays(int32 iLook) const;
	void		CheckHead(void);
	void		CheckEyes(void);
};


//Their other poses, where each limb's judged beside what it is in the rest of them.
class CPoseFaults : public CPersonLooker
{
public:
	void		Find(bool bFarFist);

protected:
	void		AddPose(EFaultCheck eCheck, float64 fSize, ECutPart ePart, const char* szLimb, int32 iPose, const char* szNote, const CPoints& cPoints);
	void		FindInPart(ECutPart ePart, uint32 uiSkipped);
	void		CheckLimb(const SLimbLooks* psLimb, uint32 uiSkipped);
	void		CheckColours(const SLimbLooks* psLimb, int32 iPose, const SKindSizes& sOff, const SKindSizes& sFigureOff, float64 fSize);		//fSize is how many pixels it usually has.
	void		CheckSkin(const SLimbLooks* psLimb, int32 iPose, float64 fUsual, float64 fSize);
	void		CheckBits(ECutPart ePart, int32 iPose);
};


//How bad something of somebody's is on somebody else.
struct SOnOther
{
	EPaintedPerson	eOn;
	CFaultMarks		cMarks;
	int32			iSize;			//Pixels of the worst step.
};


//Looks for what's wrong with how people walk and run, and with their other poses.  It changes no pictures, and can't tell whether anybody
//looks good: what it lists has to be looked at.
class CFaultFinder
{
protected:
	typedef void (CFaultFinder::*PersonStage)(EPaintedPerson ePerson, bool bBack);


	struct SFaultTask
	{
		CFaultFinder*	pcFinder;
		PersonStage		fStage;
		EPaintedPerson	ePerson;
		bool			bBack;
	};


	CPaintedEveryone*	mpcEveryone;
	bool				mbMended;
	SPersonFaults		maasPeople[PN_Max][FIGURE_SIDES];
	CWorkerThreadJobs	mcJobs;

public:
	void			Init(CPaintedEveryone* pcEveryone, bool bMended);
	void			Kill(void);

	CFaultyPieces	Find(void);		//Always everybody, as each is judged beside the rest.  The worst is first.

protected:
	static void		RunTask(void* pvTask);
	void			ForEveryone(PersonStage fStage);
	void			FindAlone(EPaintedPerson ePerson, bool bBack);
	void			FindOnOthers(EPaintedPerson ePerson, bool bBack);		//What only shows on somebody else: a head on every top, and every top over a pair of legs.
	void			FindInPoses(EPaintedPerson ePerson, bool bBack);
	void			CheckOrder(EPaintedPerson ePerson, bool bBack, EFaultAct eAct);
	void			CheckHidden(EPaintedPerson ePerson, bool bBack);
	CFaultMarks		FindOdd(EPaintedPerson ePerson, bool bBack, int32 iStep) const;
	SOnOther		FindShown(EPaintedPerson ePerson, bool bBack, EPaintedPerson eOn, const CFaultMarks* acOdd) const;
	void			CompareSides(CFaults* pcDest) const;		//In front and behind, and walking and running.
	void			CompareStrides(CFaults* pcDest) const;		//Beside what's usual for their build.
	void			CompareBuild(CFaults* pcDest, EFigureBuild eBuild, EFaultAct eAct, bool bBack) const;
};


extern const SFaultCheck	gasFaultChecks[FC_Max];


CFaultyPieces	GatherPieces(const CFaults& cFaults);
float64			RoundTo(float64 f, int32 iPlaces);			//As Python does.
EFigurePose		GetFaultPose(int32 iPose);					//The poses that are looked at, from 0.
int32			NumFaultPoses(void);
void			FindShares(SKindSizes* asDest, const SKindSizes* asKinds, int32 iLooks);	//How each kind's share of a limb strays from what's usual for it, in pixels.
float64			GetUsualSize(const SKindSizes* asKinds, int32 iLooks);						//How many pixels a limb usually has, or 1 for none.
float64			GetUsualSkin(const SLimbLooks* psLimb, uint32 uiSkipped);					//How much of the figure's skin's usually seen on them, or 0 if there's too little to go by.
void			ListNumbers(char* szDest, size uiRoom, const float64* af, int32 iNum);		//"[1, 2, 3]", without what's after the point.
uint32			FindWorst(const float64* af, int32 iNum, float64 fShare);					//A bit for each that's as much as that share of the most.
int32			FindMost(const float64* af, int32 iNum);									//The first of them.
bool			ListFaults(int iArguments, char** aszArguments);							//[known | names]


#endif // __FAULT_FINDER_H__

