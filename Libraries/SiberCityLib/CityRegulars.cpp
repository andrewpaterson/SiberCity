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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityRegulars.h"


#define REGULARS_FORGET		4		//Days until two who haven't ridden together have forgotten each other's face.  A weekend's two.
#define REGULARS_SUIT		6		//One pair in so many would take to each other at all.
#define REGULARS_LOOK		5		//Minutes between looks around at who else is there.
#define REGULARS_LIKED		(TIE_LIKED / 2)
#define DOZE_TIRED			50		//CN_Tiredness at which somebody may fall asleep on the way,
#define DOZE_ONE_IN			120		//and does in one minute of so many.
#define DOZE_WAKES			15		//In one of so many they wake by themselves.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRegulars::Init(void)
{
	masPairs.Init();
	muiTidied = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRegulars::Kill(void) { masPairs.Kill(); }
size CCityRegulars::NumPairs(void) const { return masPairs.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRegulars::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(masPairs.Write(pcFile));
	return pcFile->WriteInt16(muiTidied);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRegulars::Read(CFileReader* pcFile)
{
	ReturnOnFalse(masPairs.Read(pcFile));
	return pcFile->ReadInt16(&muiTidied);
}


//////////////////////////////////////////////////////////////////////////
//
// They're on the same bus or train.  True once they've been on enough days to know each other, and then they're not kept here any more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRegulars::Meet(uint16 uiWho, uint16 uiOther, uint16 uiDay)
{
	SRodeTogether	sPair;
	SRodeTogether*	psPair;
	size			ui;

	if (uiDay != muiTidied)
	{
		ForgetOld(uiDay);
	}
	sPair.uiWho = (uint16)Lesser(uiWho, uiOther);
	sPair.uiOther = (uint16)Greater(uiWho, uiOther);
	sPair.uiDay = uiDay;
	sPair.uiDays = 1;
	for (ui = 0; ui < masPairs.NumElements(); ui++)
	{
		psPair = masPairs.Get(ui);
		if ((psPair->uiWho != sPair.uiWho) || (psPair->uiOther != sPair.uiOther))
		{
			continue;
		}
		psPair->uiDays = (uint16)(psPair->uiDays + ((psPair->uiDay != uiDay) ? 1 : 0));
		psPair->uiDay = uiDay;
		if (psPair->uiDays < REGULAR_DAYS)
		{
			return false;
		}
		masPairs.RemoveAt(ui, false);
		return true;
	}
	masPairs.Add(&sPair);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRegulars::ForgetOld(uint16 uiDay)
{
	size	ui;

	muiTidied = uiDay;
	for (ui = masPairs.NumElements(); ui > 0; ui--)
	{
		if ((uint16)(uiDay - masPairs.Get(ui - 1)->uiDay) > REGULARS_FORGET)
		{
			masPairs.RemoveAt(ui - 1, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A minute on a bus or a train.  Whoever's tired may fall asleep, and whoever isn't looks around at who else is there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassRide(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	if (!mcWalkers.IsRiding(uiWho))
	{
		return;
	}
	if (mcWalkers.Get(uiWho)->bDozes)
	{
		if (Random(1, DOZE_WAKES) == 1)
		{
			mcWalkers.Wake(uiWho);
		}
		return;
	}
	if ((GetCreature(uiWho)->auiLevels[CN_Tiredness] < DOZE_TIRED) && (GetCreature(uiWho)->uiAge >= CAG_Teen) && (Random(1, DOZE_ONE_IN) == 1) && mcWalkers.Doze(uiWho))
	{
		return;
	}
	if ((muiMinute + uiWho) % REGULARS_LOOK != 0)
	{
		return;
	}
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiOther = mcWalkers.GetWalking(ui);
		if ((uiOther != uiWho) && IsRidingWith(uiWho, uiOther))
		{
			RideTogether(uiWho, uiOther);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the same bus, or on the same train from the same platform.  Children are too young for it, and whoever's asleep sees nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsRidingWith(uint16 uiWho, uint16 uiOther)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = mcWalkers.Get(uiWho);
	psOther = mcWalkers.Get(uiOther);
	return mcWalkers.IsRiding(uiOther) && (psOther->uiRide == psWalker->uiRide) && !psOther->bDozes && (GetCreature(uiWho)->uiAge >= CAG_Teen) && (GetCreature(uiOther)->uiAge >= CAG_Teen) &&
		(!msParts.pcRoutes->GetRides()->IsTrain(psWalker->GetLeg()->uiLine) || (psOther->GetLeg()->uiCall == psWalker->GetLeg()->uiCall));
}


//////////////////////////////////////////////////////////////////////////
//
// Always the same for the same two, whichever of them it's asked of.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::WouldTakeTo(uint16 uiWho, uint16 uiOther)
{
	return HashMix32(HashMix32(muiSeed * 367 + Lesser(uiWho, uiOther)) + Greater(uiWho, uiOther)) % REGULARS_SUIT == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who know each other have each other's company.  Those who don't will, if they go the same way often enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::RideTogether(uint16 uiWho, uint16 uiOther)
{
	if ((mpTies->Find(uiWho, uiOther) != NULL) && (mpTies->Find(uiOther, uiWho) != NULL))
	{
		if ((mpTies->GetFeeling(uiWho, uiOther) >= 0) && (mpTies->GetFeeling(uiOther, uiWho) >= 0))
		{
			SpendTime(uiWho, uiOther);
		}
		return;
	}
	if (WouldTakeTo(uiWho, uiOther) && HasHome(uiWho) && HasHome(uiOther) && mcRegulars.Meet(uiWho, uiOther, muiDay))
	{
		mpTies->Add(uiWho, uiOther, PTI_Friend, REGULARS_LIKED, PTR_SameWay, muiDay);
		mpTies->Add(uiOther, uiWho, PTI_Friend, REGULARS_LIKED, PTR_SameWay, muiDay);
	}
}

