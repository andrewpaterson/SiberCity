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
#ifndef __WALKER_DRIVING_H__
#define __WALKER_DRIVING_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityWalkers;
struct SCityWalker;
struct SDriveChosen;


//Whoever goes by car or on a scooter: the walk to it, getting in, being driven and getting out again.
class CWalkerDriving
{
protected:
	CCityWalkers*	mpcWalkers;	//Whose it is.  It has this.

public:
	void	Init(CCityWalkers* pcWalkers);

	bool	IsAtVehicle(SCityWalker* psWalker);
	void	DriveInstead(SCityWalker* psWalker);
	void	Start(SCityWalker* psWalker);
	bool	IsAtBack(uint16 uiWho);
	void	Drive(SCityWalker* psWalker);
	int32	Skip(SCityWalker* psWalker, int32 iTicks);
	void	Leave(SCityWalker* psWalker);
	bool	IsGettingIn(uint16 uiWho);
	bool	IsStowed(uint16 uiWho);
	bool	IsInVehicle(uint16 uiWho);
	bool	GetGoal(uint16 uiWho, SInt32Vec2* psDest);
	void	GoElsewhere(uint16 uiWho, uint16 uiPlace);
	void	ComeIn(uint16 uiWho, SDriveChosen* psChosen, SInt32Vec2 sGoal);
	bool	HasGotOut(uint16 uiWho);
	void	LeaveCity(uint16 uiWho, SDriveChosen* psChosen, SInt32Vec2 sFrom);
	bool	HasLeftCity(uint16 uiWho);

protected:
	void	AddDrive(SCityWalker* psWalker, size uiAt, SInt32Vec2 sFrom, SInt32Vec2 sTo, SDriveChosen* psChosen);
	SInt32Vec2	GetFoot(uint16 uiPlace);
	void	TurnTo(SCityWalker* psWalker, uint16 uiPlace);
	void	GoWithoutIt(SCityWalker* psWalker);
	void	GetIn(SCityWalker* psWalker);
	void	GetOut(SCityWalker* psWalker);
	bool	TakeOut(SCityWalker* psWalker);
};


#endif // __WALKER_DRIVING_H__

