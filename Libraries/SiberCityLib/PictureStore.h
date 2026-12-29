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
#ifndef __PICTURE_STORE_H__
#define __PICTURE_STORE_H__
#include "Facades.h"
#include "ColourPicture.h"
#include "GroundSlabs.h"
#include "Guide.h"
#include "PictureList.h"
#include "PropPictures.h"
#include "RoomParts.h"


#define SHEET_WIDTH			240		//A tile and all that touches it, and no more than PixelLab's 256 pixels each way.
#define SHEET_HEIGHT		256
#define SHEET_CORNER_X		120		//Where the tile's ground's northern corner is on it.
#define SHEET_CORNER_Y		128


struct SStoredPicture
{
	CColourPicture	cColours;			//As it was painted, or its guide.  A prop's is where the props' pictures are, and not here.
	bool			bFinished;			//It's not a guide.
};


//A picture of the list's as it's shown somewhere: with its ground a slab's, its walls as a building has them, or only some
//of it.
struct SMadePicture
{
	uint32		uiPicture;		//The list's.
	uint32		uiShape;		//One of the same shape and size with none of that but its part: it or another made one.
	uint32		uiWhole;		//The one it's some of, if it's a part.
	uint16		uiSlab;			//CGroundSlabs' part and 1, or 0.
	uint8		uiLook;			//BuildingLooks.h's.
	uint8		uiWindows;		//Which of the ways its lit windows are painted.
	uint8		uiPart;			//ERoomPart, or RP_Max for all of it.
};


//The two sides of a pattern that can be seen, each a row of fine cells for each of its heights.
struct SPatternSides
{
	uint16	auiEast[PATTERN_SIZE * PATTERN_SIZE];
	uint16	auiSouth[PATTERN_SIZE * PATTERN_SIZE];
};


//The pictures of a city: for each in its list the finished one, if a folder has it, and otherwise its guide.  After those
//are the props' (CPropPictures), whether or not the city has any of them.  A guide is drawn when it's first asked for, as few
//are ever seen.
//
//Last are those that are made from the list's when they're first found: ground and roofs with a slab's part on them, walls in
//their building's look with one of a number of windows, and parts of what has rooms in it (RoomParts.h).  A city has many
//thousands and few are ever seen, so there are more pictures as more of the city is, and each is drawn when it's first asked
//for.  Only FindShownCell and FindPart give one of these; FindCell gives the list's.
//
//A finished picture's file is its hash's 16 digits and .png in the folder Finished.  It's either the tile alone, or the
//whole sheet the tile was painted in, which the tile is cut out of by the sheet's mask, any more of it staying as its
//guide has it.  So what's made for painting in Aseprite can be saved there as it is, in all its colours.
class CPictureStore
{
protected:
	CCityGrid*							mpcGrid;
	CPictureList*						mpcList;
	CPropPictures						mcProps;
	CArrayTemplate<SStoredPicture>		masPictures;	//As the list has them, as mcProps has and then as masMade.
	CFacades							mcFacades;		//The guides' painted walls and ground.
	CGroundSlabs						mcSlabs;
	CArrayTemplate<SMadePicture>		masMade;
	CHashMapTemplate<uint64, uint32>	mcMadeIndices;	//By GetMadeKey.
	CArrayTemplate<uint8>				mauiParts;		//Of each of the list's, a bit for each ERoomPart it has.
	CArrayTemplate<uint8>				mauiLitWalls;	//And whether it has a lit window that's seen from outside.
	CArrayTemplate<uint16>				mauiSlabKinds;	//Of each of the list's, the kind of its ground that has slabs, or air.
	CChars								mszDirectory;
	CChars								mszProblems;	//A line for each finished picture that something is wrong with.

public:
	void			Init(CCityGrid* pcGrid, CPictureList* pcList, const char* szDirectory);
	void			Kill(void);

	CColourPicture*	GetColours(size uiPicture);
	size			GetShape(size uiPicture);
	size			GetSource(size uiPicture);
	bool			FindPart(size* puiPicture, ERoomPart ePart);
	SInt32Vec2		GetSize(size uiPicture);
	void			DrawDepths(CDepthPicture* pcDest, size uiPicture);
	void			DrawPattern(CColourPicture* pcDest, CDepthPicture* pcDepths, const SFinePattern* psPattern);
	SCityPicture*	FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	size			GetIndex(SCityPicture* psPicture);
	size			NumPictures(void) const;
	size			GetListed(size uiPicture);
	uint8			GetLook(size uiPicture);
	size			NumPatternPictures(void) const;
	bool			IsProp(size uiPicture);
	SPropPicture*	GetProp(size uiPicture);
	CPropPictures*	GetPropPictures(void);
	bool			IsFinished(size uiPicture);
	bool			IsGround(size uiPicture);
	bool			HasYellowLine(size uiPicture);
	bool			HasSlab(size uiPicture);
	bool			HasLitSlab(size uiPicture);
	bool			IsPart(size uiPicture);
	bool			HasWall(size uiPicture);
	bool			HasFan(size uiPicture);
	void			DrawTurnedFans(CColourPicture* pacDest, size uiPicture);
	EWindowLight	GetWindowLight(size uiPicture);
	void			DrawSwitchedWindow(CColourPicture* pcDest, size uiPicture);
	uint8			GetDoorSides(size uiPicture);
	uint8			GetShutterSides(size uiPicture);
	bool			HasDoubleDoor(size uiPicture, ECitySide eSide);
	void			DrawOpened(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture, ECitySide eSide);
	size			NumFinished(void);
	size			NumToPaint(void);
	const char*		GetProblems(void);

	void			AppendName(CChars* pszDest, size uiPicture);
	bool			SaveFinished(size uiPicture, CColourPicture* pcColours);
	bool			WriteForPainting(size uiMost);
	bool			FindCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace);
	bool			FindShownCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace);
	void			FindProp(int32 x, int32 y, const SCityProp* psProp, size* puiPicture, SInt32Vec2* psPlace);
	void			DrawProps(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	void			DrawCell(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	void			DrawSheet(CColourPicture* pcDest, size uiPicture);
	void			DrawMask(CColourPicture* pcDest, size uiPicture);

protected:
	bool			MakeFolders(void);
	bool			DeletePainting(size uiPicture);
	bool			SavePainting(const char* szFolder, size uiPicture, CColourPicture* pcPicture);
	void			LookAtList(void);
	void			DrawPartPicture(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture);
	bool			LoadFinished(size uiPicture);
	uint16			FindSlabKind(size uiPicture);
	size			FindSlabPart(size uiPicture, int32 x, int32 y, int32 iLevel);
	bool			HasLitWall(size uiPicture);
	size			FindMade(const SMadePicture* psMade);
	uint64			GetMadeKey(const SMadePicture* psMade);
	size			GetFirstMade(void);
	SMadePicture*	GetMade(size uiPicture);
	size			GetMadeLook(SFacadeLook* psDest, size uiPicture);
	void			GetTurned(SFinePattern* psDest, size uiPicture);
	void			GetSides(SPatternSides* psDest, size uiPicture);
	SInt32Vec2		GetPlace(SInt32Vec3 sCell);
	void			DrawGuideOf(CColourPicture* pcDest, size uiPicture, CArrayTemplate<SSeenKind>* pasSeen = NULL, const SFacadeLook* psLook = NULL);
	void			DrawMade(CColourPicture* pcDest, size uiPicture);
	void			FitDepths(CDepthPicture* pcDest, CColourPicture* pcColours);
	const char*		GetDirectory(void);
	void			GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd);
	bool			WriteText(const char* szName, CChars* psz);
};


#endif // __PICTURE_STORE_H__

