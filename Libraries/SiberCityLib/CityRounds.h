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
#ifndef __CITY_ROUNDS_H__
#define __CITY_ROUNDS_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
struct SPost;
struct SStepAt;
struct SWant;


//What people drive for their work, and where to: what's brought to shops and sent for, rubbish, meals by scooter and an officer's beat that's far away.
class CCityRounds
{
protected:
	CCityBehaviour*			mpcPeople;		//Who they are.  It has this.
	CArrayTemplate<uint32>	mauiBrought;	//By area: the minute, of all there have been, that something was last sent there.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.

	void	ForgetBrought(void);
	bool	IsOn(uint16 uiWho);
	void	FindWant(uint16 uiWho, SWant* psWant);
	uint16	GetVehicle(uint16 uiWho);
	bool	IsLoadingAt(uint16 uiWho, SInt32Vec2 sCell);
	bool	IsShortOfThings(uint16 uiArea);
	bool	IsMate(uint16 uiWho);
	bool	IsWithMate(uint16 uiVehicle, uint16 uiWho, uint16 uiOther);
	bool	IsMateComing(uint16 uiVehicle, uint16 uiDriver);
	bool	HasWaitedWith(uint16 uiWho);
	bool	HasLost(uint16 uiWho);
	bool	IsAway(uint16 uiWho);
	bool	IsCourier(uint16 uiWho);
	bool	WillStay(uint16 uiWho, bool bHome, uint16 uiMinutes);
	uint16	FindInArea(uint16 uiWho, uint16 uiArea, uint16 uiMinutes);
	bool	FindStop(uint16 uiWho, SStepAt* psAt);
	void	FindByVehicle(uint16 uiWho, SStepAt* psAt);
	void	FindFarBeat(uint16 uiWho, SStepAt* psAt);

	bool	Load(uint16 uiWho);
	void	Deliver(uint16 uiWho);
	void	Unload(uint16 uiWho);
	bool	IsMore(uint16 uiWho);
	bool	HasMoreFor(uint16 uiWho, uint16 uiVehicle);
	void	TakeFromBack(uint16 uiWho, uint16 uiVehicle);

protected:
	bool	IsForShops(uint16 uiWho);
	bool	IsFetching(uint16 uiWho);
	uint16	GetDriverFor(uint16 uiWho);
	bool	IsLeaving(uint16 uiWho);
	bool	IsBy(uint16 uiWho, uint16 uiVehicle);
	void	FindStopWith(uint16 uiWho, SStepAt* psAt);
	bool	IsStopFor(SPost* psPost, uint16 uiArea);
	uint16	FindStopFor(uint16 uiWho, SPost* psPost);
	size	FindBins(uint16 uiWho);
	bool	IsOutWithOther(uint16 uiWho, uint16 uiVehicle);
	uint16	FindCourierStop(uint16 uiWho);
	int32	GetFarFromPolice(uint16 uiWho, SInt32Vec2 sCell);
	uint16	FindLeftVehicle(uint16 uiPost);
};


#endif // __CITY_ROUNDS_H__

