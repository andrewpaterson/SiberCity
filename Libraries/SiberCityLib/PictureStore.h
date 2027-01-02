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
#include "GroundBlades.h"
#include "GroundSlabs.h"
#include "Guide.h"
#include "PictureList.h"
#include "PropBlades.h"
#include "PropPictures.h"
#include "RoomParts.h"
#include "PicturePainting.h"
#include "PictureWalls.h"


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
	uint8		uiPart;			//ERoomPart, or RP_Max for all of it.
};


//The pictures of a city: for each in its list the finished one, if a folder has it, and otherwise its guide.  After those
//are the props' (CPropPictures), whether or not the city has any of them.  A guide is drawn when it's first asked for, as few
//are ever seen.
//
//Last are those that are made from the list's when they're first found: ground and roofs with a slab's part on them, walls in
//their building's look, some with holes for their windows' glass, and parts of what has rooms in it (RoomParts.h).  A city has many
//thousands and few are ever seen, so there are more pictures as more of the city is, and each is drawn when it's first asked
//for.  Only FindShownCell, FindPart and FindDryPart give one of these; FindCell gives the list's.
//
//A finished picture's file is its hash's 16 digits and .png in the folder Finished.  It's either the tile alone, or the
//whole sheet the tile was painted in, which the tile is cut out of by the sheet's mask, any more of it staying as its
//guide has it.  So what's made for painting in Aseprite can be saved there as it is, in all its colours.
//
//What there is to do for whoever paints them is its CPicturePainting, and what's in the walls that they show its CPictureWalls.
class CPictureStore
{
protected:
	CCityGrid*							mpcGrid;
	CPictureList*						mpcList;
	CPropPictures						mcProps;
	CArrayTemplate<SStoredPicture>		masPictures;	//As the list has them, as mcProps has and then as masMade.
	CFacades							mcFacades;		//The guides' painted walls and ground.
	CGroundSlabs						mcSlabs;
	CGroundBlades						mcBlades;
	CPropBlades							mcPropBlades;
	CArrayTemplate<SMadePicture>		masMade;
	CHashMapTemplate<uint64, uint32>	mcMadeIndices;	//By GetMadeKey.
	CArrayTemplate<uint8>				mauiParts;		//Of each of the list's, a bit for each ERoomPart it has.
	CArrayTemplate<uint16>				mauiSlabKinds;	//Of each of the list's, the kind of its ground that has slabs, or air.
	CChars								mszDirectory;
	CChars								mszProblems;	//A line for each finished picture that something is wrong with.
	CPicturePainting					mcPainting;
	CPictureWalls						mcWalls;

public:
	void				Init(CCityGrid* pcGrid, CPictureList* pcList, const char* szDirectory);
	void				Kill(void);

	size				NumPictures(void) const;
	size				NumPatternPictures(void) const;
	CColourPicture*		GetColours(size uiPicture);
	size				GetShape(size uiPicture);
	size				GetSource(size uiPicture);
	SInt32Vec2			GetSize(size uiPicture);
	uint8				GetLook(size uiPicture);
	const char*			GetProblems(void);

	SCityPicture*		FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	size				GetIndex(SCityPicture* psPicture);
	size				GetListed(size uiPicture);
	bool				FindDryPart(size* puiPicture, int32 x, int32 y);	//Water's bed.
	bool				FindPart(size* puiPicture, ERoomPart ePart);
	size				GetFirstMade(void);
	SMadePicture*		GetMade(size uiPicture);
	size				GetMadeLook(SFacadeLook* psDest, size uiPicture);

	bool				IsProp(size uiPicture);
	SPropPicture*		GetProp(size uiPicture);
	CPropPictures*		GetPropPictures(void);

	bool				IsFinished(size uiPicture);
	bool				IsGround(size uiPicture);
	bool				IsPart(size uiPicture);
	bool				HasYellowLine(size uiPicture);
	bool				HasSlab(size uiPicture);
	bool				HasLitSlab(size uiPicture);
	bool				HasBlades(size uiPicture);

	bool				FindCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace);
	bool				FindShownCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace);
	void				FindProp(int32 x, int32 y, const SCityProp* psProp, size* puiPicture, SInt32Vec2* psPlace);
	SInt32Vec2			GetPlace(SInt32Vec3 sCell);

	void				DrawDepths(CDepthPicture* pcDest, size uiPicture);
	void				DrawPattern(CColourPicture* pcDest, CDepthPicture* pcDepths, const SFinePattern* psPattern);
	void				DrawProps(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	void				DrawCell(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel);
	void				DrawGuideOf(CColourPicture* pcDest, size uiPicture, CArrayTemplate<SSeenKind>* pasSeen = NULL, const SFacadeLook* psLook = NULL);
	void				GetTurned(SFinePattern* psDest, size uiPicture);
	bool				FindSeenCell(SSeenCell* psDest, size uiPicture, SInt32Vec2 sPixel);

	CCityGrid*			GetGrid(void);
	CPictureList*		GetList(void);
	CFacades*			GetFacades(void);
	CGroundBlades*		GetBlades(void);
	CPropBlades*		GetPropBlades(void);
	const ARGB32*		GetSlabPart(size uiPart);
	const char*			GetDirectory(void);
	CPicturePainting*	GetPainting(void);
	CPictureWalls*		GetWalls(void);

protected:
	void			LookAtList(void);
	uint16			FindSlabKind(size uiPicture);
	bool			LoadFinished(size uiPicture);

	size			FindSlabPart(size uiPicture, int32 x, int32 y, int32 iLevel);
	size			FindMade(const SMadePicture* psMade);
	uint64			GetMadeKey(const SMadePicture* psMade);

	void			DrawPartPicture(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture);
	void			DrawMade(CColourPicture* pcDest, size uiPicture);
	void			FitDepths(CDepthPicture* pcDest, CColourPicture* pcColours);
};


#endif // __PICTURE_STORE_H__

