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
#ifndef __PAINTED_EVERYONE_H__
#define __PAINTED_EVERYONE_H__
#include "ThreadLib/WorkerThreadJobs.h"
#include "GameParts.h"
#include "PaintedPacks.h"
#include "PaintingSheets.h"
#include "PartMender.h"
#include "PersonCutout.h"
#include "PersonSteps.h"


#define PAINTED_SIDES	2			//From in front, and from behind.


//Someone's pictures from one side, by the frame.
struct SCutFrames
{
	SCutPerson	as[PERSON_FRAMES];
};


bool	PaintEveryone(int iArguments, char** aszArguments);			//Everybody who's painted from what PixelLab painted to the game's own sheets and tables.


//Everyone who's painted, as they come out of each stage on the way from what PixelLab painted to the game's sheets.  Each stage is done
//for everybody, in threads, before the next is begun, as some have others' heads, packs and colours.
class CPaintedEveryone
{
protected:
	typedef void (CPaintedEveryone::*PersonStage)(EPaintedPerson ePerson, int32 iPart);


	struct SPersonTask
	{
		CPaintedEveryone*	pcEveryone;
		PersonStage			fStage;
		EPaintedPerson		ePerson;
		int32				iPart;
	};


	CPaintings			mcPaintings;
	SPersonPoses		maasPoses[PN_Max][PAINTED_SIDES];
	SPersonSteps		maaasSteps[PN_Max][GT_Max][PAINTED_SIDES];
	SCutFrames			maasCut[PN_Max][PAINTED_SIDES];
	SGamePerson			maasGame[PN_Max][PAINTED_SIDES];
	SGamePerson			maasTurned[PN_Max][TURNED_FACES];		//Whatever they've been painted doing in the ways between: their head's as they'd stand.
	SGamePerson			maasPacks[PAINTED_PACKS][PAINTED_SIDES];
	CPointSet			maacNecks[FB_Max][PAINTED_SIDES];		//Where anybody's head of a build comes down over their neck.
	CPointSet			maacHung[FB_Max][PAINTED_SIDES];		//The same with hair as well that goes far down a back.
	CNearMap			maacBacks[PN_Max][PAINTED_SIDES];		//How near each one's back is there.
	CWorkerThreadJobs	mcJobs;

public:
	bool			Init(void);						//False if what's painted can't be read, and it says so.
	void			Kill(void);

	void			MakeCut(void);					//The stages up to when everyone's cut into parts.
	void			Make(bool bMended);				//All of the stages, or all but what mends what the game draws people from.
	bool			Write(void);					//The game's sheets and tables.  False if they can't be written, and it says so.

	void			CutPoses(void);
	void			CleanSteps(void);				//Walks and runs.
	void			MendLegs(void);					//Trousers from behind.
	void			CutParts(void);					//Everyone into head, top, legs and pack, but for those lying.
	void			MakeParts(void);				//What the game draws them from, as it was painted.
	void			MakeUp(void);					//The two ways that everybody's painted, for whoever was painted on their feet from skeletons.
	void			MakeTurned(void);				//Whoever's painted the ways between, as the game draws them.
	void			CutPacks(void);					//What nobody was painted with on, from people as they were painted.
	void			MendParts(void);				//What goes wrong between one step and the next.
	void			MendHeads(void);				//Everybody's face from in front, and hats and collars.
	void			LendHeads(void);				//Those that the gangs' men have from behind.
	void			MendPoses(void);				//What was painted wrong in one pose or a few.
	void			ListOddSteps(void) const;		//Says which are worth a look.

	const CPixels&	GetPose(EPaintedPerson ePerson, EFigurePose ePose, bool bBack) const;
	const CPixels&	GetStep(EPaintedPerson ePerson, EGait eGait, int32 iStep, bool bBack) const;		//From 1.
	const SCutPerson*	GetCut(EPaintedPerson ePerson, int32 iFrame, bool bBack) const;
	SGamePerson*	GetGame(EPaintedPerson ePerson, bool bBack);
	SGamePerson		(*GetGame(void))[PAINTED_SIDES];		//Everybody's.
	const SGamePerson*	GetPack(int32 iPack, bool bBack) const;		//Of gasPaintedPacks.
	const CPaintings*	GetPaintings(void) const;

protected:
	static void		RunTask(void* pvTask);
	void			ForEveryone(PersonStage fStage, int32 iParts, EPaintedPerson eEnd = PN_Max);		//Everybody's of each part, from 0.
	void			CutPersonsPoses(EPaintedPerson ePerson, int32 iSide);
	void			CleanPersonsSteps(EPaintedPerson ePerson, int32 iGaitAndSide);
	void			MendPersonsLegs(EPaintedPerson ePerson, int32 iPart);
	void			CutPersonsParts(EPaintedPerson ePerson, int32 iPart);
	void			MakePersonsParts(EPaintedPerson ePerson, int32 iPart);
	void			MakePersonsTurned(EPaintedPerson ePerson, int32 iFace);
	void			MakeTurnedFrame(SGamePerson* psDest, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, int32 iStep, const CPixels& cPixels);	//From step 1, or 0 for a pose.
	void			MakePersonsUp(EPaintedPerson ePerson, int32 iSide);
	void			MakeTurnedUp(SGamePerson* psDest, EPaintedPerson ePerson, int32 iWay);		//On their feet, if that was painted from skeletons.
	EFigurePose		GetPaintedPose(EPaintedPerson ePerson, EFigurePose ePose) const;	//What pose of the figure they were painted over.
	void			LendPersonsPoses(EPaintedPerson ePerson, int32 iSide);
	void			MendPersonsParts(EPaintedPerson ePerson, int32 iPart);
	void			HangPersonsHair(EPaintedPerson ePerson);
	void			MendPersonsPoses(EPaintedPerson ePerson, int32 iSide);
	bool			SaveSheets(const CPaintingSheets& cSheets) const;
};


#endif // __PAINTED_EVERYONE_H__

