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
#include "BaseLib/Numbers.h"
#include "CityBehaviour.h"
#include "CityHomes.h"
#include "CityMoney.h"


#define WEEKS_FIRST			4		//Of what it pays out, that a new business has.
#define WEEKS_KEPT			3		//It keeps so many,
#define PROFIT_PART			2		//and one part in so many of what's over that is its owner's each week.
#define CITY_WEEKS_FIRST	6		//Of what it pays out, that a new city has.
#define WEEKS_POOR			3		//The city puts the tax up when it has less than it pays out in so many,
#define WEEKS_RICH			10		//and down when it has more than in so many.
#define TAX_FIRST			20		//Of 100.
#define TAX_LEAST			8
#define TAX_MOST			25
#define TAX_STEP			3		//In a week, at most.

//Parts of 100 of what they take, or of the rent, or of what the city does.
#define SHOPS_STOCK			15		//What shops buy to sell, from works and warehouses,
#define SHOPS_IMPORTS		8		//and from outside the city,
#define SHOPS_OFFICES		3		//and what they pay offices for: their books, being advertised, their computing.
#define RENTS_REPAIRS		25		//What a landlord pays to keep buildings up,
#define RENTS_OFFICES		20
#define CITYS_REPAIRS		12
#define CITYS_OFFICES		8
#define TRAIN_SHIFTS		2			//Drivers that each train has in a day.
#define TRAIN_WAGE			120
#define WORKS_OFFICES		10		//Of what a works pays its people.

#define SALES_LEAST			100		//What a works or an office is paid for in a week, against what it needs: at worst,
#define SALES_MOST			124		//and at best.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::Init(void)
{
	masPlaces.Init();
	masCorporations.Init();
	memset(&msCity, 0, sizeof(SCityPurse));
	muiFirst = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::Kill(void)
{
	masCorporations.Kill();
	masPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityMoney::Write(CFileWriter* pcFile)
{
	return masPlaces.Write(pcFile) && masCorporations.Write(pcFile) && pcFile->WriteData(&msCity, sizeof(SCityPurse)) && pcFile->WriteData(&muiFirst, sizeof(uint16));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityMoney::Read(CFileReader* pcFile)
{
	return masPlaces.Read(pcFile) && masCorporations.Read(pcFile) && pcFile->ReadData(&msCity, sizeof(SCityPurse)) && pcFile->ReadData(&muiFirst, sizeof(uint16));
}


SPlaceBook* CCityMoney::GetPlace(uint16 uiArea) { return ((uiArea >= muiFirst) && ((size)(uiArea - muiFirst) < masPlaces.NumElements())) ? masPlaces.Get((size)(uiArea - muiFirst)) : NULL; }
SCorporationBook* CCityMoney::GetCorporation(uint16 uiCorporation) { return masCorporations.Get(uiCorporation); }
SCityPurse* CCityMoney::GetCity(void) { return &msCity; }
size CCityMoney::NumPlaces(void) const { return masPlaces.NumElements(); }
size CCityMoney::NumCorporations(void) const { return masCorporations.NumElements(); }
bool CCityMoney::HasWeekPassed(void) const { return msCity.iLastCosts > 0; }		//Before that there's no telling how anybody's doing.


//////////////////////////////////////////////////////////////////////////
//
// A new city's: each has enough to begin with to pay everyone for some weeks.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::Make(CCityBehaviour* pcPeople)
{
	SPost*		psPost;
	SOwner		sOwner;
	uint16		ui;
	int32		iWages;

	muiFirst = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings();
	masPlaces.ReInit();
	masPlaces.AddNum(pcPeople->GetParts()->pcHomes->NumAreas() - muiFirst);
	masPlaces.Zero();
	masCorporations.ReInit();
	masCorporations.AddNum(pcPeople->GetOwners()->NumCorporations());
	masCorporations.Zero();
	memset(&msCity, 0, sizeof(SCityPurse));
	msCity.uiTax = TAX_FIRST;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if ((psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWorkplace == BEHAVIOUR_NONE) || (GetPlace(psPost->uiWorkplace) == NULL))
		{
			continue;
		}
		iWages = (int32)psPost->uiWage * WORK_DAYS;
		sOwner = pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace);
		if (sOwner.uiKind == OW_City)
		{
			msCity.iMoney += iWages * CITY_WEEKS_FIRST;
		}
		else if (sOwner.uiKind == OW_Corporation)
		{
			GetCorporation(sOwner.uiWhich)->iMoney += iWages * WEEKS_FIRST;
		}
		else
		{
			GetPlace(psPost->uiWorkplace)->iTill += iWages * WEEKS_FIRST;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To whoever has it, or from them if it's less than 0.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayPlace(CCityBehaviour* pcPeople, uint16 uiArea, int32 iMoney)
{
	SPlaceBook*	psBook;
	SOwner		sOwner;

	psBook = GetPlace(uiArea);
	sOwner = pcPeople->GetOwning()->GetOfArea(uiArea);
	if (psBook == NULL)
	{
		PayOwner(pcPeople, sOwner, iMoney);
		return;
	}
	psBook->iTakings += (iMoney > 0) ? iMoney : 0;
	psBook->iCosts -= (iMoney < 0) ? iMoney : 0;
	if ((sOwner.uiKind == OW_City) || (sOwner.uiKind == OW_Corporation))
	{
		PayOwner(pcPeople, sOwner, iMoney);
	}
	else
	{
		psBook->iTill += iMoney;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For what isn't at a place of work.  What's nobody's is as good as outside the city.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayOwner(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney)
{
	SCorporationBook*	psBook;

	switch (sOwner.uiKind)
	{
	case OW_City:
		PayCity(iMoney);
		break;

	case OW_Corporation:
		psBook = GetCorporation(sOwner.uiWhich);
		psBook->iMoney += iMoney;
		psBook->iTakings += (iMoney > 0) ? iMoney : 0;
		psBook->iCosts -= (iMoney < 0) ? iMoney : 0;
		break;

	case OW_Person:
		PayAway(iMoney - MoveToOwner(pcPeople, pcPeople->GetPerson(sOwner.uiWhich)->uiHousehold, iMoney));
		break;

	case OW_Household:
		PayAway(iMoney - MoveToOwner(pcPeople, sOwner.uiWhich, iMoney));
		break;

	default:
		PayAway(iMoney);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For what's neither taken nor paid out in the week, so that it isn't in the book: homes that are bought and sold, and loans.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::MoveSavings(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney)
{
	if (sOwner.uiKind == OW_Corporation)
	{
		GetCorporation(sOwner.uiWhich)->iMoney += iMoney;
	}
	else
	{
		PayOwner(pcPeople, sOwner, iMoney);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those with a home of their own, or somewhere that's nobody's to let, spend it on keeping it up.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayRent(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney)
{
	if ((sOwner.uiKind == OW_Household) || (sOwner.uiKind == OW_Nobody))
	{
		PayPool(MP_Works, iMoney);
		return;
	}
	if (sOwner.uiKind == OW_Corporation)
	{
		GetCorporation(sOwner.uiWhich)->iRents += iMoney;
	}
	PayOwner(pcPeople, sOwner, iMoney);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayCity(int32 iMoney)
{
	msCity.iMoney += iMoney;
	msCity.iTakings += (iMoney > 0) ? iMoney : 0;
	msCity.iCosts -= (iMoney < 0) ? iMoney : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of what it has been paid is for a ride.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::CountFare(int32 iMoney) { msCity.iFares += iMoney; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayPool(EMoneyPool ePool, int32 iMoney) { msCity.aiPools[ePool] += iMoney; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayAway(int32 iMoney)
{
	msCity.iToAway += (iMoney > 0) ? iMoney : 0;
	msCity.iFromAway -= (iMoney < 0) ? iMoney : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of it was: they can only pay what they have.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityMoney::MoveToOwner(CCityBehaviour* pcPeople, uint16 uiHousehold, int32 iMoney)
{
	CHouseholds*	pcHouseholds;

	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return 0;
	}
	pcHouseholds = pcPeople->GetHouseholds();
	iMoney = Greater(iMoney, -Greater(pcHouseholds->Get(uiHousehold)->iMoney, 0));
	if (iMoney > 0)
	{
		pcHouseholds->Earn(uiHousehold, iMoney);
	}
	else
	{
		pcHouseholds->Spend(uiHousehold, -iMoney);
	}
	return iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
// All that businesses and the city have, with what's still to be shared out.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityMoney::GetInBusiness(void)
{
	size	ui;
	int32	iMoney;

	iMoney = msCity.iMoney;
	for (ui = 0; ui < MP_Num; ui++)
	{
		iMoney += msCity.aiPools[ui];
	}
	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		iMoney += masPlaces.Get(ui)->iTill;
	}
	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		iMoney += masCorporations.Get(ui)->iMoney;
	}
	return iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::AddAll(CArrayTemplate<SPlaceBook>* pasPlaces, CArrayTemplate<SCorporationBook>* pasCorporations)
{
	size	ui;

	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		pasPlaces->Add(masPlaces.Get(ui));
	}
	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		pasCorporations->Add(masCorporations.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shops go first, since what they buy is what the works sell, and offices last, as everybody has something done by them.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PassWeek(CCityBehaviour* pcPeople)
{
	msCity.iLastLocal = 0;
	msCity.iLastAway = 0;
	SettleShops(pcPeople);
	SettleLandlords();
	SettleCity(pcPeople);
	SettleWorks(pcPeople, MP_Works);
	SettleWorks(pcPeople, MP_Offices);
	CloseWeek(pcPeople);
	ShareCorporations(pcPeople);
	SetTax();
}


//////////////////////////////////////////////////////////////////////////
//
// What kind of business it is, or MP_Num for what isn't one: the city's own, what's everybody's in a building, the street, what's shut.
//
//////////////////////////////////////////////////////////////////////////
EMoneyPool CCityMoney::FindKind(CCityBehaviour* pcPeople, uint16 uiArea)
{
	SHomeArea*	psArea;

	psArea = pcPeople->GetParts()->pcHomes->GetArea(uiArea);
	if (((psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop)) || (pcPeople->GetOwning()->GetOfArea(uiArea).uiKind == OW_City) || (GetPlace(uiArea)->uiShut != 0))
	{
		return MP_Num;
	}
	if (psArea->uiArea == HA_Shop)
	{
		return MP_Shops;
	}
	return (psArea->uiKind >= HK_Factory) ? MP_Works : MP_Offices;
}


//////////////////////////////////////////////////////////////////////////
//
// So much of 100 of it, which is how much that came to.  MP_Num is to outside the city.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityMoney::PayPart(CCityBehaviour* pcPeople, uint16 uiArea, int32 iOf, int32 iPart, EMoneyPool ePool)
{
	int32	iMoney;

	iMoney = GetPercent(iOf, iPart);
	if (iMoney > 0)
	{
		PayPlace(pcPeople, uiArea, -iMoney);
		if (ePool == MP_Num)
		{
			PayAway(iMoney);
		}
		else
		{
			PayPool(ePool, iMoney);
		}
	}
	return iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayTax(CCityBehaviour* pcPeople, uint16 uiArea, int32 iTakings)
{
	int32	iTax;

	iTax = GetPercent(iTakings, msCity.uiTax);
	if (iTax > 0)
	{
		PayPlace(pcPeople, uiArea, -iTax);
		PayCity(iTax);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was spent in none that's known goes to those that had too few come in, by what they're short of.  What none of them needs goes to
// each by what it pays out.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::SettleShops(CCityBehaviour* pcPeople)
{
	SPlaceBook*	psBook;
	size		uiPlace;
	uint16		uiArea;
	int32		iShort;
	int32		iTakings;

	iShort = 0;
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		iShort += GetShort(pcPeople, (uint16)(muiFirst + uiPlace));
	}
	ShareAmongShops(pcPeople, Lesser(msCity.aiPools[MP_Shops], iShort), iShort, true);
	iShort = 0;
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		iShort += (FindKind(pcPeople, (uint16)(muiFirst + uiPlace)) == MP_Shops) ? masPlaces.Get(uiPlace)->iCosts : 0;
	}
	ShareAmongShops(pcPeople, msCity.aiPools[MP_Shops], iShort, false);
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		uiArea = (uint16)(muiFirst + uiPlace);
		if (FindKind(pcPeople, uiArea) != MP_Shops)
		{
			continue;
		}
		psBook = masPlaces.Get(uiPlace);
		iTakings = psBook->iTakings;
		PayTax(pcPeople, uiArea, iTakings);
		PayPart(pcPeople, uiArea, iTakings, SHOPS_STOCK, MP_Works);
		PayPart(pcPeople, uiArea, iTakings, SHOPS_IMPORTS, MP_Num);
		PayPart(pcPeople, uiArea, iTakings, SHOPS_OFFICES, MP_Offices);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much more a shop would've had to take to be no worse off, with what it buys and its tax to come out of that.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityMoney::GetShort(CCityBehaviour* pcPeople, uint16 uiArea)
{
	SPlaceBook*	psBook;

	if (FindKind(pcPeople, uiArea) != MP_Shops)
	{
		return 0;
	}
	psBook = GetPlace(uiArea);
	return Greater((int32)((int64)psBook->iCosts * 100 / (100 - SHOPS_STOCK - SHOPS_IMPORTS - SHOPS_OFFICES - msCity.uiTax)) - psBook->iTakings, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// By what each is short of, or else by what it pays out, which come to iAll.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::ShareAmongShops(CCityBehaviour* pcPeople, int32 iMoney, int32 iAll, bool bShort)
{
	size	uiPlace;
	uint16	uiArea;
	int32	iPart;

	if ((iMoney <= 0) || (iAll <= 0))
	{
		return;
	}
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		uiArea = (uint16)(muiFirst + uiPlace);
		if (FindKind(pcPeople, uiArea) != MP_Shops)
		{
			continue;
		}
		iPart = (int32)((int64)iMoney * (bShort ? GetShort(pcPeople, uiArea) : masPlaces.Get(uiPlace)->iCosts) / iAll);
		if (iPart > 0)
		{
			PayPlace(pcPeople, uiArea, iPart);
			PayPool(MP_Shops, -iPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::SettleLandlords(void)
{
	SCorporationBook*	psBook;
	size				ui;
	int32				iTax;
	int32				iRepairs;
	int32				iOffices;

	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		psBook = masCorporations.Get(ui);
		iTax = GetPercent(psBook->iRents, msCity.uiTax);
		iRepairs = GetPercent(psBook->iRents, RENTS_REPAIRS);
		iOffices = GetPercent(psBook->iRents, RENTS_OFFICES);
		psBook->iMoney -= iTax + iRepairs + iOffices;
		psBook->iCosts += iTax + iRepairs + iOffices;
		PayCity(iTax);
		PayPool(MP_Works, iRepairs);
		PayPool(MP_Offices, iOffices);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it has done for it is by what it pays its own people, so that it can still do with less when it's poor.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::SettleCity(CCityBehaviour* pcPeople)
{
	int32	iRepairs;
	int32	iOffices;

	iRepairs = GetPercent(msCity.iCosts, CITYS_REPAIRS);
	iOffices = GetPercent(msCity.iCosts, CITYS_OFFICES);
	PayCity(-(iRepairs + iOffices));
	PayPool(MP_Works, iRepairs);
	PayPool(MP_Offices, iOffices);
	PayTrains(pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives the trains lives somewhere else, and that's where what they're paid goes.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::PayTrains(CCityBehaviour* pcPeople)
{
	CCityRoutes*	pcRoutes;
	int32			iPay;

	pcRoutes = pcPeople->GetParts()->pcRoutes;
	if ((pcRoutes != NULL) && (pcRoutes->GetRides() != NULL))
	{
		iPay = (int32)pcRoutes->GetRides()->NumTrains() * TRAIN_SHIFTS * DAYS_IN_WEEK * TRAIN_WAGE;
		PayCity(-iPay);
		PayAway(iPay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each sells what it has to, to pay its people and its tax, and somewhat more or less by how good a week it had.  What there is in the
// city for all of them is shared by that, and buyers outside make up the rest.  What's more than they can do is bought from outside.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::SettleWorks(CCityBehaviour* pcPeople, EMoneyPool ePool)
{
	SPlaceBook*				psBook;
	CArrayTemplate<int32>	aiSales;
	size					uiPlace;
	uint16					uiArea;
	int32					iSales;
	int32					iAll;
	int32					iShared;
	int32					iPart;
	int32					iNeeds;

	aiSales.Init();
	iAll = 0;
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		uiArea = (uint16)(muiFirst + uiPlace);
		iSales = 0;
		if (FindKind(pcPeople, uiArea) == ePool)
		{
			psBook = masPlaces.Get(uiPlace);
			iNeeds = psBook->iCosts;
			iNeeds += (ePool == MP_Works) ? PayPart(pcPeople, uiArea, iNeeds, WORKS_OFFICES, MP_Offices) : 0;
			iSales = iNeeds / (100 - msCity.uiTax) * pcPeople->Random(SALES_LEAST, SALES_MOST);
		}
		aiSales.Add(&iSales);
		iAll += iSales;
	}
	iShared = Lesser(msCity.aiPools[ePool], iAll);
	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		iSales = *aiSales.Get(uiPlace);
		if (iSales <= 0)
		{
			continue;
		}
		uiArea = (uint16)(muiFirst + uiPlace);
		iPart = (int32)((int64)iShared * iSales / iAll);
		PayPool(ePool, -iPart);
		PayAway(iPart - iSales);
		PayPlace(pcPeople, uiArea, iSales);
		PayTax(pcPeople, uiArea, iSales);
		msCity.iLastLocal += iPart;
		msCity.iLastAway += iSales - iPart;
	}
	if (msCity.aiPools[ePool] > 0)
	{
		PayAway(msCity.aiPools[ePool]);
		msCity.aiPools[ePool] = 0;
	}
	aiSales.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::CloseWeek(CCityBehaviour* pcPeople)
{
	SPlaceBook*	psBook;
	size		uiPlace;

	for (uiPlace = 0; uiPlace < masPlaces.NumElements(); uiPlace++)
	{
		psBook = masPlaces.Get(uiPlace);
		psBook->iLast = psBook->iTakings - psBook->iCosts;
		if (psBook->iTill != 0)
		{
			ShareProfit(pcPeople, (uint16)(muiFirst + uiPlace));
		}
		psBook->iTakings = 0;
		psBook->iCosts = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of somewhere that's one person's, who puts in what it's short of if they have it.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::ShareProfit(CCityBehaviour* pcPeople, uint16 uiArea)
{
	SPlaceBook*	psBook;
	SOwner		sOwner;
	uint16		uiHousehold;
	int32		iOver;

	psBook = GetPlace(uiArea);
	sOwner = pcPeople->GetOwning()->GetOfArea(uiArea);
	if ((sOwner.uiKind != OW_Person) && (sOwner.uiKind != OW_Household))
	{
		PayOwner(pcPeople, sOwner, psBook->iTill);
		psBook->iTill = 0;
		return;
	}
	uiHousehold = (sOwner.uiKind == OW_Person) ? pcPeople->GetPerson(sOwner.uiWhich)->uiHousehold : sOwner.uiWhich;
	iOver = psBook->iTill - psBook->iCosts * WEEKS_KEPT;
	if (psBook->iTill < 0)
	{
		psBook->iTill -= MoveToOwner(pcPeople, uiHousehold, psBook->iTill);
	}
	else if (iOver > 0)
	{
		psBook->iTill -= ShareWithOwner(pcPeople, uiHousehold, iOver / PROFIT_PART);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What an owner has out of a business in a week.  They pay tax on it as the business does on what it takes, but only on what's more than
// they need to live on (CPersonHomes::GetPlenty).  It says how much came out of the business.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityMoney::ShareWithOwner(CCityBehaviour* pcPeople, uint16 uiHousehold, int32 iMoney)
{
	int32	iMoved;
	int32	iTax;

	iMoved = MoveToOwner(pcPeople, uiHousehold, iMoney);
	if (iMoved > 0)
	{
		iTax = (int32)((int64)Greater(Lesser(iMoved, pcPeople->GetHomes()->GetPlenty(uiHousehold)), 0) * msCity.uiTax / 100);
		PayCity(-MoveToOwner(pcPeople, uiHousehold, -iTax));
	}
	return iMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but that a corporation's owner doesn't put anything in.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::ShareCorporations(CCityBehaviour* pcPeople)
{
	SCorporationBook*	psBook;
	size				ui;
	int32				iOver;

	for (ui = 0; ui < masCorporations.NumElements(); ui++)
	{
		psBook = masCorporations.Get(ui);
		psBook->iLast = psBook->iTakings - psBook->iCosts;
		psBook->iLastCosts = psBook->iCosts;
		iOver = psBook->iMoney - psBook->iCosts * WEEKS_KEPT;
		if ((iOver > 0) && (pcPeople->GetOwners()->GetCorporation(ui)->uiOwner != BEHAVIOUR_NONE))
		{
			psBook->iMoney -= ShareWithOwner(pcPeople, pcPeople->GetPerson(pcPeople->GetOwners()->GetCorporation(ui)->uiOwner)->uiHousehold, iOver / PROFIT_PART);
		}
		psBook->iTakings = 0;
		psBook->iCosts = 0;
		psBook->iRents = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As far as it takes to pay its way, up while it's poor and loses money and down when it has far too much, but a step at a time, so that
// nobody's ruined by it.
//
//////////////////////////////////////////////////////////////////////////
void CCityMoney::SetTax(void)
{
	int32	iGain;
	int32	iStep;

	iGain = msCity.iTakings - msCity.iCosts;
	iStep = (int32)Lesser((int64)abs(iGain) * msCity.uiTax / Greater(msCity.iTakings, 1) + 1, (int64)TAX_STEP);
	if ((msCity.iMoney < msCity.iCosts * WEEKS_POOR) && (iGain < 0))
	{
		msCity.uiTax = (uint16)Lesser(msCity.uiTax + iStep, TAX_MOST);
	}
	else if ((msCity.iMoney > msCity.iCosts * WEEKS_RICH) && (iGain > 0))
	{
		msCity.uiTax = (uint16)Greater(msCity.uiTax - iStep, TAX_LEAST);
	}
	msCity.iLastTakings = msCity.iTakings;
	msCity.iLastCosts = msCity.iCosts;
	msCity.iLastFares = msCity.iFares;
	msCity.iTakings = 0;
	msCity.iFares = 0;
	msCity.iCosts = 0;
}
