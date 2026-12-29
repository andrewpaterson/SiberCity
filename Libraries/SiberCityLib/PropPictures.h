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
#ifndef __PROP_PICTURES_H__
#define __PROP_PICTURES_H__
#include "PictureReader.h"
#include "CityGrid.h"
#include "Guide.h"


#define PROP_SHEET_MOST			256		//No more than PixelLab's, each way.
#define PROP_PICTURE_SIDE		4		//Clear pixels round a prop's guide, for what's painted to be a little bigger than it.
#define PROP_PICTURE_TOP		8
#define PROP_PICTURE_BOTTOM		2
#define PROP_PIECES				5		//The levels that any of a prop can be on, from the one it's put on.


//One prop in one turn.
struct SPropPicture
{
	uint16			uiProp;
	uint8			uiTurn;
	bool			bFinished;	//It's not a guide.
	SInt32Vec2		sCorner;	//Where its upper left is from the north west and lowest corner of the prop, on the screen.
	CColourPicture	cColours;
};


//A prop's picture split by the city's levels, for one that's taller than what's left of its own: what's over it in its game cell
//is drawn after the piece below and before the one that's level with it.
struct SPropSplit
{
	uint16			uiPicture;
	uint8			uiUp;		//How high its lowest fine cell is in the level it's put on.
	CDepthPicture	cPieces;	//Which level each pixel is of, from that one, and one more.  0 where it's clear.
};


//What's painted as one: a prop, or the two of a car.
struct SPropThing
{
	uint16			uiProp;
	uint16			uiBehind;	//The other of two, turned half round, in the next game cell away from the side the first is
								//turned to.  PR_Max if there isn't one.
	const char*		szName;
};


//Where a thing's turns are on its sheet, those that look the same as one before them left out.
struct SPropSheet
{
	SInt32Vec2		sSize;
	int32			iTurns;
	uint8			auiTurns[PATTERN_TURNS];
	SInt32Vec2		asCorners[PATTERN_TURNS];	//Where the first prop's corner is, for each of those.
};


//The pictures of the props, each on nothing: the finished ones if a folder has them, and otherwise guides.
//
//They're painted a thing at a time, all its turns on one sheet with a clear background.  A finished one's file is the
//sheet, in the folder Props, named by the thing and 8 digits of the hash of its fine cells, so if those change it's to be
//painted again.
class CPropPictures
{
protected:
	CPropTable*						mpcProps;
	CArrayTemplate<SPropPicture>	masPictures;
	uint16							maauiPictures[PR_Max][PATTERN_TURNS];	//Which picture each turn has.
	CArrayTemplate<SPropThing>		masThings;
	CArrayTemplate<SPropSplit>		masSplits;		//Those that have been wanted.
	CChars							mszDirectory;
	CChars							mszProblems;

public:
	void				Init(CPropTable* pcProps, const char* szDirectory);
	void				Kill(void);

	size				NumPictures(void) const;
	SPropPicture*		Get(size uiPicture);
	size				Find(uint16 uiProp, uint8 uiTurn);
	void				DrawDepths(CDepthPicture* pcDest, size uiPicture);
	size				FindSplit(size uiPicture, uint8 uiUp);
	size				GetSplitPicture(size uiSplit);
	CDepthPicture*		GetPieces(size uiSplit);
	const char*			GetProblems(void);

	size				NumThings(void) const;
	SPropThing*			GetThing(size uiThing);
	void				GetFileName(CChars* pszDest, const char* szFolder, size uiThing);
	void				PlanSheet(SPropSheet* psDest, size uiThing);
	void				DrawSheet(CColourPicture* pcDest, size uiThing);
	bool				WriteForPainting(CCityGrid* pcGrid, CChars* pszList);

protected:
	void				AddProp(uint16 uiProp);
	void				DrawGuides(void);
	static void			RunGuideJob(void* pvJob);
	void				ColourProp(uint16 uiProp);
	void				AddThing(uint16 uiProp, uint16 uiBehind, const char* szName);
	int32				GetParts(size uiThing, uint8 uiTurn, SPropPicture** apsParts, SInt32Vec2* asPlaces);
	void				LoadPainted(void);
	void				CutFinished(CPictureReader* pcReader, size uiThing);
	void				CutDriven(CPictureReader* pcReader, size uiThing);
	void				DrawPieces(CDepthPicture* pcDest, size uiPicture, int32 iUp);
	void				CutSheet(CColourPicture* pcSheet, SPropSheet* psSheet, size uiThing);
	void				CutOut(CColourPicture* pcSheet, SPropPicture** apsParts, SInt32Vec2* asPlaces, int32 iParts);
};


SInt32Vec2	GetPlaceOn(const SPropPicture* psPicture, SInt32Vec3 sFine);
SInt32Vec3	GetTop(const SPropShape* psShape, uint8 uiTurn);
void		DrawPropGuide(CColourPicture* pcDest, SInt32Vec2* psCorner, const SPropShape* psShape, uint8 uiTurn, CDepthPicture* pcDepths);


#endif // __PROP_PICTURES_H__

