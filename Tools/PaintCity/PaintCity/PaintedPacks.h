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
#ifndef __PAINTED_PACKS_H__
#define __PAINTED_PACKS_H__
#include "GameParts.h"
#include "PersonGuides.h"


#define PAINTED_PACKS	9
#define PACK_VIEWS		6			//On a sheet: three poses, from in front and from behind.
#define LAID_VIEWS		2			//Or lying, for a blanket.


//A pack that nobody painted has on: whose build it's for, which is theirs who has it on in the guide, and its colours.
struct SPaintedPack
{
	const char*		szName;
	const char*		szPack;
	EPaintedPerson	eWearer;
	SPaint			sCloth;
	EAccentColour	eAccent;
	uint32			uiGood;			//A bit for each view that came back seen as it was drawn.  The others are the standing one's, row by row.

	bool	Is(const char* szGarment) const;
};


struct SPackView
{
	EFigurePose	ePose;
	int32		iStep;
	bool		bBack;
};


//One's painted with it on, and which of the model's pixels each of its own is.
struct SPackGuide
{
	CPixels				cPixels;
	CPixelMap<SPoint>	cPack;
};


//They're stiff, so three poses from in front and from behind are all of one.  They're painted on somebody who's been painted, and cut out
//by the model's pack.  People are as they were painted and not as they're mended: what's behind a pack is filled in from them.
class CPackPainter
{
protected:
	const CPaintings*		mpcPaintings;
	const SPaintedPack*		mpsPack;
	SPaintedPerson			msWearer;
	const SGamePerson*		mapsWearer[FIGURE_SIDES];
	const SGamePerson*		mapsRoller[FIGURE_SIDES];		//Who has a tool roll on that was painted with them.

public:
	void		Init(const CPaintings* pcPaintings, const SPaintedPack* psPack, SGamePerson (*aasGame)[FIGURE_SIDES]);

	SPackGuide	DrawOn(const SPackView* psView) const;
	bool		SaveGuide(void) const;								//What it's painted over.
	void		Cut(SGamePerson* psDest, bool bBack) const;			//Every joint of it's at 0: only the pack's wanted.

protected:
	CGamePixels	MakeModel(const SPackView* psView) const;			//From the hips, with 0 as near as they are.
	SPoint		GetHips(const SPackView* psView) const;
	CPixels		TakeView(int32 iView, CPointSet* pcSeen) const;		//A painted one, from where the hips are, and which of the model's pack is seen in it.
	CGamePixels	CutView(int32 iView) const;
	CGamePixels	CutBlanket(int32 iView) const;
};


extern const SPaintedPack	gasPaintedPacks[PAINTED_PACKS];


int32				NumPackViews(const SPaintedPack* psPack);
const SPackView*	GetPackView(const SPaintedPack* psPack, int32 iView);
EFigurePose			GetLegsPose(EFigurePose ePose);					//Whose legs a pose that's only painted once has: the walk's or the run's that it's part of, or its own.


#endif // __PAINTED_PACKS_H__

