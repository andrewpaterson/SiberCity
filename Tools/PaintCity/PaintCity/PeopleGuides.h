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
#ifndef __PEOPLE_GUIDES_H__
#define __PEOPLE_GUIDES_H__
#include "PersonGuides.h"


#define PAIR_WIDE		64			//Half of a sheet, from in front and then from behind.
#define MOST_AGAIN	(GUIDE_CELLS - 1)


//Who a guide's wanted of, and if it's of steps that are to be painted again, which of them and the number of their sheet.
struct SGuideWanted
{
	EPaintedPerson	ePerson;
	int32			iSheet;
	int32			aiSteps[MOST_AGAIN];		//From 1.
	int32			iSteps;						//0 for all of them.
};


//Makes what PixelLab's given to paint people over, and keeps the lists of where each pose is on it.  What's been painted already was
//painted over the guide that's there, and is told by it, so they're only made again for somebody new or somebody who's to be painted again.
class CGuideMaker
{
protected:
	typedef bool (CGuideMaker::*GuideFunction)(const SGuideWanted* psWanted);


	struct SGuideKind
	{
		const char*		szName;
		GuideFunction	fMake;
		const char*		szPlaces;		//Or NULL.
		const char*		szFields;
		bool			bSheets;		//Whether a list's lines are replaced a sheet at a time.
	};


	static const SGuideKind	gasKinds[];

	CPaintings				mcPaintings;
	CPlaces					mcPlaces;		//Of what's been made.

public:
	bool		Init(void);							//False if what's painted can't be read, and it says so.
	bool		Make(int iArguments, char** aszArguments);		//The kind, and then who.

protected:
	const SGuideKind*	FindKind(const char* szName) const;			//Says what there are if it's none of them.
	bool		FindWanted(CListOf<SGuideWanted>* pcDest, const SGuideKind* psKind, int iArguments, char** aszArguments) const;
	bool		MakePair(const SGuideWanted* psWanted);				//Standing, from in front and behind.
	bool		MakeHeadedPair(const SGuideWanted* psWanted);		//With somebody else's painted head on.
	bool		PutHeadsOn(const SGuideWanted* psWanted);			//The same, on what came back.
	bool		MakePoses(const SGuideWanted* psWanted);
	bool		MakeArms(const SGuideWanted* psWanted);				//Raised, reaching and pocketed, on painted bodies.
	bool		MakeLying(const SGuideWanted* psWanted);
	bool		MakeTurned(const SGuideWanted* psWanted);			//Sitting, facing the ways between.
	bool		MakeTurnedStanding(const SGuideWanted* psWanted);
	bool		MakeTurnedSteps(const SGuideWanted* psWanted);
	bool		MakeTurnedStarts(const SGuideWanted* psWanted);
	bool		MakeStarts(const SGuideWanted* psWanted);			//The first frame of each walk and run.
	bool		MakeRuns(const SGuideWanted* psWanted);
	bool		MakeWalksBehind(const SGuideWanted* psWanted);
	bool		MakeWalksInFront(const SGuideWanted* psWanted);
	bool		MakeSteps(const SGuideWanted* psWanted, EFigurePose ePose, bool bBack);
	bool		MakeStepSheet(EPaintedPerson ePerson, EFigurePose ePose, bool bBack, int32 iSheet, const int32* aiSteps, int32 iSteps);
	CPixels		GetBorrowedHead(EPaintedPerson ePerson, bool bBack) const;	//The painted head they have, and nothing of what was beside it.
	void		AddCell(SCells* psSheet, int32 iCell, const CPixels& cPixels, const SPaintedPlace& sPlace);
};


bool	SaveCells(const SCells& sSheet, const char* szName);						//Lays them out on a sheet: "guides/worker front 0 x".
bool	SavePage(const CPixels& cPage, int32 iWide, int32 iHigh, const char* szName);	//What's past its edges isn't on it.
bool	MakePeopleGuides(int iArguments, char** aszArguments);						//<kind> [people...]


#endif // __PEOPLE_GUIDES_H__

