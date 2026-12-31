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
#ifndef __AREA_DRAWER_H__
#define __AREA_DRAWER_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "AreaDepths.h"
#include "BaseLib/ArraySize.h"
#include "AreaGlow.h"
#include "CityThreads.h"
#include "RunPicture.h"


//One picture that an area's drawn from.
struct SAreaItem
{
	CRunPicture*	pcPicture;
	SInt32Vec2		sPlace;		//Its upper left on the area.
	int32			iDepth;		//Of the corner its depths are from.
	size			uiWhole;	//Which of the store's it is, or is a part of: how it changes is that one's.
	size			uiShown;	//Which of what's shown on the area it's of: a prop in pieces is more than one.
};


//What grows on what's shown on an area, and is drawn right after its picture.  Threads draw it, and only read it.
class CAreaGrowing
{
public:
	virtual void	DrawRows(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, size uiGrowing) = 0;	//The picture's place and depth.
};


//How one of the things shown on an area looks now.
struct SAreaLook
{
	size			uiLook;		//Of its picture's.
	CRunPicture*	pcInstead;	//What's drawn in place of its picture, or NULL,
	SInt32Vec2		sInstead;	//where that is from its picture's place,
	int32			iInstead;	//and how much nearer the corner of its depths is.
	bool			bNearer;	//It's only drawn where it isn't behind what's there, as it's more than one game cell's.
	CAreaGrowing*	pcGrowing;	//What grows on it, or NULL,
	size			uiGrowing;	//and which of that's.
};


//What goes about over an area's pictures, and is drawn a band of rows by each thread, behind whatever's nearer than it is.
//The threads only read it.
class CAreaOver
{
public:
	virtual void	DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) = 0;
};


//Draws an area from a list of pictures, the farthest first so that the nearer ones cover them: their colours, how near
//they are and the signs' light on them, and then whatever goes about over them.  All of it's drawn each time, in bands of rows that are shared out among threads.
//The threads only read what's made before they begin: the pictures that are added for the first time are all made together,
//by MakeWanted, before anything's drawn.
class CAreaDrawer
{
protected:
	CPictureStore*					mpcStore;
	CAreaDepths*					mpcDepths;
	CAreaGlow*						mpcGlow;
	CCityThreads*					mpcThreads;		//May be NULL.
	bool							mbBlueFirst;	//The order of the area's colours.
	CArrayTemplatePtr<CRunPicture>	mapcPictures;	//By the store's pictures, NULL until one is first added.
	CArrayTemplatePtr<CRunPicture>	mapcPieces;		//PROP_PIECES for each split of the store's props, the same.
	CArraySize						mauiWanted;		//The store's pictures that have been added and aren't made yet,
	CArraySize						mauiWantedSplits;	//and the splits.
	CArraySize						mauiColours;	//What those are made from: the store's pictures whose colours have to be there first,
	CArraySize						mauiDepths;		//and those whose depths do.
	CArrayTemplate<SAreaItem>		masItems;
	CArrayTemplate<SAreaLook>		masLooks;		//Of everything that's shown.
	uint32*							mpuiColours;	//Of the image that's being drawn on, and
	CAreaOver*						mpcOver;		//what's drawn over it, or NULL.

public:
	void			Init(CPictureStore* pcStore, CAreaDepths* pcDepths, CAreaGlow* pcGlow, CCityThreads* pcThreads, bool bBlueFirst);
	void			Kill(void);

	void			Clear(void);
	void			Add(size uiPicture, size uiWhole, SInt32Vec2 sPlace, int32 iDepth, size uiShown);
	void			AddPiece(size uiPicture, size uiSplit, int32 iPiece, SInt32Vec2 sPlace, int32 iDepth, size uiShown);
	void			MakeWanted(void);
	size			NumItems(void) const;
	bool			IsBlueFirst(void) const;

	void			MakeFrames(CChangingPictures* pcChanging);
	SAreaLook*		GetLook(size uiShown);
	void			GetColours(CColourPicture* pcDest, size uiPicture, size uiLook);

	void			Draw(uint32* puiColours, CAreaOver* pcOver);
	void			DrawBand(int32 iBand);
	void			MakeSource(size uiSource);
	void			MakePicture(size uiWanted);

protected:
	CRunPicture*	WantPicture(size uiPicture);
	CRunPicture*	WantPiece(size uiSplit, int32 iPiece);
	bool			IsFlatProp(size uiPicture);
	void			FindSources(void);
	void			DropEmpty(void);
	void			AddItem(CRunPicture* pcPicture, SInt32Vec2 sPlace, int32 iDepth, size uiWhole, size uiShown);
};


#endif // __AREA_DRAWER_H__
