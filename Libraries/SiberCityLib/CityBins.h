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
#ifndef __CITY_BINS_H__
#define __CITY_BINS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "ProceduralLib/BehaviourPlace.h"


class CFileReader;
class CFileWriter;


#define BIN_SACK		8		//What's in a sack, in pieces of rubbish.
#define BIN_NONE		((size)-1)


class CCityBehaviour;
struct SCityProp;
struct SStepAt;


struct SCityBin
{
	uint32		uiSpot;		//Where whoever's at it stands.
	uint32		uiHolder;	//What's in it, among the city's items: PIT_Rubbish, and PIT_Sack for a sackful.
	SCityProp*	psProp;		//NULL if it can't be told.
	SInt32Vec2	sCell;		//The game cell that that's in.
	uint32		uiAsked;	//The minute, of all there have been, that somebody was last sent to empty it.
	bool		bOutside;
};


//The bins in a city's streets and parks, and those that a building's homes and shops share: how much is in each, which people put there, and
//collectors take away.  One that wants emptying looks it.
class CCityBins
{
protected:
	CCityBehaviour*				mpcPeople;	//It has this.
	CArrayTemplate<SCityBin>	masBins;

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		AddHolders(void);
	bool		FindHolders(void);

	size		NumBins(void);
	SCityBin*	Get(size uiBin);
	int32		CountIn(size uiBin);
	int32		GetRoom(size uiBin);
	int32		GetPercent(size uiBin);
	size		FindAt(SPlace sPlace);
	size		FindNear(uint16 uiWho, bool bSack);
	void		FindBinPlace(uint16 uiWho, SStepAt* psAt);

	void		Throw(uint16 uiWho);
	int32		Empty(uint16 uiWho);
	size		FindToEmpty(uint16 uiWho, int32 iMost);
	size		FindToEmptyBy(SInt32Vec2 sCell, int32 iMost);

protected:
	void		FindBins(void);
	void		FindProp(SCityBin* psBin);
	void		Show(size uiBin);
};


#endif // __CITY_BINS_H__

