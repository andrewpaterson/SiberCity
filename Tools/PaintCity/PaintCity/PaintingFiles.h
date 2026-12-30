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
#ifndef __PAINTING_FILES_H__
#define __PAINTING_FILES_H__
#include "PaintedPeople.h"
#include "PixelWork.h"


#define PEOPLE_PAINTED_FOLDER	"scripts/peoplepainted/"
#define PAINTING_NAME			80
#define MOST_PATH				256

#define PLACES_FILE				"guides/places.txt"
#define ARMS_FILE				"guides/arms.txt"
#define LIES_FILE				"guides/lies.txt"
#define FALLS_FILE				"guides/falls.txt"
#define RUNS_FILE				"guides/runs.txt"
#define WALKS_FRONT_FILE		"guides/walks front.txt"
#define WALKS_BACK_FILE			"guides/walks back.txt"
#define ANIMATIONS_FILE			"walks/places.txt"

//What's in each line of those: a person, a pose, a side, a step, a sheet, a cell, left and up.
#define POSE_FIELDS				"nqshilu"
#define LIE_FIELDS				"nslu"
#define FALL_FIELDS				"nqslu"
#define STEP_FIELDS				"nkhilu"
#define ANIMATION_FIELDS		"nqslu"


struct SPainting
{
	char	szName[PAINTING_NAME];		//The folder it's in and its name, without " x.png": "painted/pair worker".
	CPixels	cPixels;
};


//Where a pose that was painted is among the others on its sheet, and how far it was moved to get there.
struct SPaintedPlace
{
	EPaintedPerson	ePerson;
	EFigurePose		ePose;
	bool			bBack;
	int32			iStep;		//Of a walk or a run, from 1.
	int32			iSheet;
	int32			iCell;
	int32			iLeft;
	int32			iUp;
};


typedef CListOf<SPaintedPlace>	CPlaces;
typedef CListOf<const CPixels*>	CTakes;


//Everything that's been painted of people, and the guides that they were painted over, and where each pose is on them.  Once it's been
//read any number of threads may look at it.
class CPaintings
{
protected:
	CListOf<SPainting>	mcPaintings;		//By name.

public:
	CPlaces		mcPoses;
	CPlaces		mcArms;
	CPlaces		mcLies;
	CPlaces		mcFalls;
	CPlaces		mcRuns;
	CPlaces		macWalks[2];				//From in front, and from behind.
	CPlaces		mcAnimations;

	bool			Init(void);									//False if they can't be read, and it says so.
	const CPixels*	Find(const char* szName) const;				//NULL if there isn't one.
	const CPixels&	Get(const char* szName) const;				//There has to be one.
	const char*		GetName(const CPixels* pcPixels) const;		//Of one of them.
	CTakes			FindTakes(const char* szName, bool bNumbered) const;	//That one and those with a letter after it, and a number after that if bNumbered.

protected:
	bool			ReadFolder(const char* szFolder);
	size			FindFrom(const char* szName) const;			//The first that isn't before it.
};


const char*		GetSideName(bool bBack);					//front or back.
EFigurePose		FindPose(const char* szName);				//FP_Max if there isn't one.
bool			ReadPixels(CPixels* pcDest, const char* szFileName);		//Without what's clear.  False if it can't be read, and it says so.
bool			ReadPlaces(CPlaces* pcDest, const char* szFileName, const char* szFields);		//Without those of anybody who isn't painted.  False if it can't be read, and it says so.
bool			WritePlaces(const char* szFileName, const char* szFields, const CPlaces& cNew, bool bSheets);		//In place of those of the same people that were in it, or of the same people's same sheets.


#endif // __PAINTING_FILES_H__

