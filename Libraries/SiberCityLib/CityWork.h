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
#ifndef __CITY_WORK_H__
#define __CITY_WORK_H__
#include "ProceduralLib/PersonWork.h"


//Somewhere that a firm or a shop could take somebody on, by its owner's money and by what there is to work at there.
struct SOpening
{
	uint16		uiArea;
	uint8		uiKind;		//Of work.
	uint8		uiShift;
	uint32		uiSpot;
	SInt32Vec2	sDoor;		//Its lot's, in game cells.
};


//A post that nobody has, or a desk or a machine that nobody has worked at, for whoever would move home for it.
struct SPlaceToWork
{
	SOpening	sOpening;
	uint16		uiPost;		//BEHAVIOUR_NONE for an opening.
};


class CCityBehaviour;


//The same in a city, where firms and shops take people on as they can pay them, and people move to be near their work.
class CCityWork : public CPersonWork
{
protected:
	CCityBehaviour*			mpcPeople;		//The same as mpcWorld.
	CArrayTemplate<uint32>	mauiPostSpots;	//By post, HOME_SPOTS_NONE for one that's somewhere not gone into.

public:
	void		Init(CPersonWorld* pcWorld) override;
	void		Kill(void) override;
	bool		Write(CFileWriter* pcFile) override;
	bool		Read(CFileReader* pcFile) override;

	SPost*		GetOf(uint16 uiWho);
	uint32		GetSpotOf(uint16 uiPost);
	uint16		GetWayToWork(uint16 uiWho, uint16 uiPost) override;
	uint16		GetLunchPrice(uint16 uiWho) override;
	uint32		FindOffice(uint16 uiWho) override;
	bool		MayTake(uint16 uiWho, uint16 uiPost) override;
	bool		Keeps(uint16 uiWho) override;
	uint16		PassHiring(void);
	bool		FillFromAfar(uint16 uiPost);
	int32		GetToHireWith(uint16 uiArea, int32 iWages, CArrayTemplate<int32>* paiCorporations);
	void		PassEmpty(void);
	void		Give(uint16 uiWho, uint16 uiPost) override;
	uint16		Find(uint16 uiWho) override;
	uint16		GetToBeReady(uint16 uiWho) override;
	uint16		AddAt(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank, uint32 uiSpot);

protected:
	uint16		GetWayToPost(uint16 uiWho) override;
	uint16		GetSpare(uint16 uiWho) override;
	bool		IsOfficeNear(uint16 uiWho) override;
	static bool	IsUnarmed(uint8 uiDress);
	int32		GetCorporationsSpare(uint16 uiCorporation);
	size		FindJobless(CArrayTemplate<uint16>* pauiDest);
	void		FindOpenings(CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest);
	void		FindOpeningsIn(uint16 uiArea, int32 iWages, CArrayTemplate<uint8>* pauiPosts, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest);
	uint16		GetWayToOpening(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	void		MakeOpeningHours(STimetableEntry* psDest, SOpening* psOpening);
	bool		IsOpeningFor(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	bool		TakeOnNear(uint16 uiWho, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings);
	void		TakeOnAt(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations);
	uint16		PassMovingToWork(CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings, int32 iMost);
	bool		MayMoveForWork(uint16 uiWho, bool* pbAll);
	bool		IsBusyAtHome(uint16 uiWho);
	void		FindHomesToLet(CArrayTemplate<uint16>* pauiDest);
	bool		MoveToWork(SPlaceToWork* psWork, CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<uint16>* pauiHomes, CArrayTemplate<int32>* paiCorporations);
	size		FindHomeBy(uint16 uiWho, bool bAll, SPlace sWork, int32 iWages, CArrayTemplate<uint16>* pauiHomes);
};


#endif // __CITY_WORK_H__

