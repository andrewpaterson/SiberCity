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
#include "BoardWeaver.h"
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
	CBoardPicture	acPictures[BD_Max];	//The same in each board's colours.
	bool			abWoven[BD_Max];	//Each of those has been made.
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
//are ever seen, and they're put into a board's colours when they're first asked for in those.
//
//Last are those that are made from the list's when they're first found: ground and roofs with a slab's part on them, walls in
//their building's look with one of a number of windows, and parts of what has rooms in it (RoomParts.h).  A city has many
//thousands and few are ever seen, so there are more pictures as more of the city is, and each is drawn when it's first asked
//for.  Only FindShownCell and FindPart give one of these; FindCell gives the list's.
//
//A finished picture's file is its hash's 16 digits and .png in the folder Finished.  It's either the tile alone, or the
//whole sheet the tile was painted in, which the tile is cut out of by the sheet's mask, any more of it staying as its
//guide has it.  So what's made for painting in Aseprite can be saved there as it is, in all its colours: they're turned
//into each board's here, and may be turned another way with nothing painted again.
class CPictureStore
{
protected:
	CCityGrid*							mpcGrid;
	CPictureList*						mpcList;
	CPropPictures						mcProps;
	CArrayTemplate<SStoredPicture>		masPictures;	//As the list has them, as mcProps has and then as masMade.
	SBoardPalette						msPalette;		//The HCP65's, chosen from the pictures and the people's.
	bool								mbPalette;		//It has been chosen.
	CBoardWeaver						macWeavers[BD_Max];
	bool								mabWeavers[BD_Max];	//Each of those has been started.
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

	CBoardPicture*	Get(size uiPicture, EBoard eBoard = BD_SFT65);
	CBoardPicture*	Get(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	CColourPicture*	GetColours(size uiPicture);
	size			GetShape(size uiPicture);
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
	const SBoardPalette*	GetPalette(EBoard eBoard);
	bool			IsFinished(size uiPicture);
	bool			IsGround(size uiPicture);
	bool			HasYellowLine(size uiPicture);
	bool			HasSlab(size uiPicture);
	bool			IsPart(size uiPicture);
	bool			HasWall(size uiPicture);
	bool			HasFan(size uiPicture);
	void			DrawTurnedFan(CColourPicture* pcDest, size uiPicture, int32 iTurn);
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
	template<class P>
	void			DrawProps(P* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	template<class P>
	void			DrawCell(P* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	void			DrawSheet(CColourPicture* pcDest, size uiPicture);
	void			DrawMask(CColourPicture* pcDest, size uiPicture);

protected:
	bool			MakeFolders(void);
	bool			DeletePainting(size uiPicture);
	bool			SavePainting(const char* szFolder, size uiPicture, CColourPicture* pcPicture);
	void			ChoosePalette(void);
	void			InitStored(SStoredPicture* psStored);
	void			WeavePicture(size uiPicture, EBoard eBoard);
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
	size			StartMade(size uiPicture);
	void			StopMade(void);
	void			GetTurned(SFinePattern* psDest, size uiPicture);
	void			GetSides(SPatternSides* psDest, size uiPicture);
	SInt32Vec2		GetPlace(SInt32Vec3 sCell);
	void			DrawGuideOf(CColourPicture* pcDest, size uiPicture, CArrayTemplate<SSeenKind>* pasSeen = NULL);
	void			DrawMade(CColourPicture* pcDest, size uiPicture);
	void			FitDepths(CDepthPicture* pcDest, CColourPicture* pcColours);
	CBoardPicture*	GetFor(CBoardPicture* pcDest, size uiPicture);
	CColourPicture*	GetFor(CColourPicture* pcDest, size uiPicture);
	const char*		GetDirectory(void);
	void			GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd);
	bool			WriteText(const char* szName, CChars* psz);
};


//////////////////////////////////////////////////////////////////////////
//
// The props that stand on one level of a column, once that level is
// drawn, as DrawCell does it: in a board's colours or in full colour, as
// pcDest is.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
void CPictureStore::DrawProps(P* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (psProp->uiLevel == iLevel)
		{
			FindProp(x, y, psProp, &uiPicture, &sPlace);
			pcDest->Draw(GetFor(pcDest, uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
		}
		psProp++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture onto one whose (iLeft, iTop) is where the city's
// northern corner is.  Cells are drawn from the farthest to the nearest,
// and each column from the ground up.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
void CPictureStore::DrawCell(P* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
	{
		pcDest->Draw(GetFor(pcDest, uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
	}
}


#endif // __PICTURE_STORE_H__

