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
#include <string.h>
#include "PointSet.h"


#define LEAST_SLOTS		8
#define SLOTS_IN_ROW	9		//Looked at after the first, one after another, before it's tried somewhere else.
#define PERTURB_SHIFT	5
#define MANY_USED		50000


//////////////////////////////////////////////////////////////////////////
//
// What Python has for a pair of whole numbers.
//
//////////////////////////////////////////////////////////////////////////
static uint64 HashPoint(const SPoint& sPoint)
{
	static const uint64	uiPrime1 = 11400714785074694791ull;
	static const uint64	uiPrime2 = 14029467366897019727ull;
	static const uint64	uiPrime5 = 2870177450012600261ull;
	int64	aiParts[2];
	uint64	uiHash;
	int32	i;

	aiParts[0] = sPoint.x;
	aiParts[1] = sPoint.y;
	uiHash = uiPrime5;
	for (i = 0; i < 2; i++)
	{
		uiHash += (uint64)((aiParts[i] == -1) ? -2 : aiParts[i]) * uiPrime2;
		uiHash = (uiHash << 31) | (uiHash >> 33);
		uiHash *= uiPrime1;
	}
	return uiHash + (2 ^ (uiPrime5 ^ 3527539ull));
}


//////////////////////////////////////////////////////////////////////////
//
// The next to look at, from where the last row of them began.
//
//////////////////////////////////////////////////////////////////////////
static size GetNextRow(size i, uint64* puiPerturb, size uiMask)
{
	*puiPerturb >>= PERTURB_SHIFT;
	return (i * 5 + 1 + (size)*puiPerturb) & uiMask;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static size GetRowEnd(size i, size uiMask)
{
	return (i + SLOTS_IN_ROW <= uiMask) ? i + SLOTS_IN_ROW : i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static size GetGrown(size uiUsed)
{
	return (uiUsed > MANY_USED) ? uiUsed * 2 : uiUsed * 4;
}


//////////////////////////////////////////////////////////////////////////
//
// The next power of two that's more than uiLeast.
//
//////////////////////////////////////////////////////////////////////////
static size GetTableSize(size uiLeast)
{
	size	uiSlots;

	uiSlots = LEAST_SLOTS;
	while (uiSlots <= uiLeast)
	{
		uiSlots <<= 1;
	}
	return uiSlots;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet::CPointSet()
{
	Start(LEAST_SLOTS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet::CPointSet(const CPointSet& cSet)
{
	Duplicate(cSet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet::~CPointSet()
{
	masSlots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet& CPointSet::operator=(const CPointSet& cSet)
{
	if (this != &cSet)
	{
		masSlots.Kill();
		Duplicate(cSet);
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//
// With everything where it is in that one's table.
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Duplicate(const CPointSet& cSet)
{
	Start(cSet.masSlots.NumElements());
	memcpy(masSlots.GetData(), cSet.masSlots.GetData(), masSlots.NumElements() * sizeof(SPointSlot));
	muiFilled = cSet.muiFilled;
	muiUsed = cSet.muiUsed;
	muiFinger = cSet.muiFinger;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Start(size uiSlots)
{
	masSlots.Init();
	masSlots.Resize(uiSlots);
	memset(masSlots.GetData(), 0, uiSlots * sizeof(SPointSlot));
	muiFilled = 0;
	muiUsed = 0;
	muiFinger = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What was removed is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Resize(size uiLeast)
{
	CArrayTemplate<SPointSlot>	asOld;
	SPointSlot*					psOld;
	size						uiFinger;
	size						ui;

	asOld.Init();
	asOld.Copy(&masSlots);
	masSlots.Kill();
	uiFinger = muiFinger;
	Start(GetTableSize(uiLeast));
	muiFinger = uiFinger;
	for (ui = 0; ui < asOld.NumElements(); ui++)
	{
		psOld = asOld.Get(ui);
		if (psOld->uiState == PS_Used)
		{
			AddClean(psOld->uiHash, psOld->sPoint);
		}
	}
	asOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One that isn't there yet, where nothing's been removed.
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::AddClean(uint64 uiHash, const SPoint& sPoint)
{
	SPointSlot*	psSlot;
	uint64		uiPerturb;
	size		uiMask;
	size		i;
	size		j;

	uiMask = masSlots.NumElements() - 1;
	uiPerturb = uiHash;
	i = (size)uiHash & uiMask;
	for (;;)
	{
		for (j = i; j <= GetRowEnd(i, uiMask); j++)
		{
			psSlot = masSlots.Get(j);
			if (psSlot->uiState == PS_Empty)
			{
				*psSlot = {uiHash, sPoint, PS_Used};
				muiFilled++;
				muiUsed++;
				return;
			}
		}
		i = GetNextRow(i, &uiPerturb, uiMask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
SPointSlot* CPointSet::Find(const SPoint& sPoint) const
{
	SPointSlot*	psSlot;
	uint64		uiPerturb;
	size		uiMask;
	size		i;
	size		j;

	uiMask = masSlots.NumElements() - 1;
	uiPerturb = HashPoint(sPoint);
	i = (size)uiPerturb & uiMask;
	for (;;)
	{
		for (j = i; j <= GetRowEnd(i, uiMask); j++)
		{
			psSlot = masSlots.GetData() + j;
			if (psSlot->uiState == PS_Empty)
			{
				return NULL;
			}
			if ((psSlot->uiState == PS_Used) && (psSlot->sPoint == sPoint))
			{
				return psSlot;
			}
		}
		i = GetNextRow(i, &uiPerturb, uiMask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was removed keeps its place until the table's made again.
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Add(const SPoint& sPoint)
{
	SPointSlot*	psSlot;
	uint64		uiPerturb;
	uint64		uiHash;
	size		uiMask;
	size		i;
	size		j;

	uiHash = HashPoint(sPoint);
	uiMask = masSlots.NumElements() - 1;
	uiPerturb = uiHash;
	i = (size)uiHash & uiMask;
	for (;;)
	{
		for (j = i; j <= GetRowEnd(i, uiMask); j++)
		{
			psSlot = masSlots.Get(j);
			if ((psSlot->uiState == PS_Used) && (psSlot->sPoint == sPoint))
			{
				return;
			}
			if (psSlot->uiState == PS_Empty)
			{
				*psSlot = {uiHash, sPoint, PS_Used};
				muiFilled++;
				muiUsed++;
				if (muiFilled * 5 >= uiMask * 3)
				{
					Resize(GetGrown(muiUsed));
				}
				return;
			}
		}
		i = GetNextRow(i, &uiPerturb, uiMask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Add(int32 x, int32 y)
{
	Add(SPoint{x, y});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::Reserve(size uiMore)
{
	if ((muiFilled + uiMore) * 5 >= (masSlots.NumElements() - 1) * 3)
	{
		Resize((muiUsed + uiMore) * 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A set that's as big, with nothing removed from it, is copied as it is.
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::AddAll(const CPointSet& cSet)
{
	SPointSlot*	psSlot;
	size		ui;
	bool		bClean;

	if ((&cSet == this) || (cSet.muiUsed == 0))
	{
		return;
	}
	Reserve(cSet.muiUsed);
	bClean = muiFilled == 0;
	if (bClean && (masSlots.NumElements() == cSet.masSlots.NumElements()) && (cSet.muiFilled == cSet.muiUsed))
	{
		memcpy(masSlots.GetData(), cSet.masSlots.GetData(), masSlots.NumElements() * sizeof(SPointSlot));
		muiFilled = cSet.muiFilled;
		muiUsed = cSet.muiUsed;
		return;
	}
	for (ui = 0; ui < cSet.masSlots.NumElements(); ui++)
	{
		psSlot = cSet.masSlots.GetData() + ui;
		if (psSlot->uiState != PS_Used)
		{
			continue;
		}
		if (bClean)
		{
			AddClean(psSlot->uiHash, psSlot->sPoint);
		}
		else
		{
			Add(psSlot->sPoint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPointSet::Remove(const SPoint& sPoint)
{
	SPointSlot*	psSlot;

	psSlot = Find(sPoint);
	if (psSlot == NULL)
	{
		return false;
	}
	psSlot->uiState = PS_Removed;
	muiUsed--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPointSet::RemoveAll(const CPointSet& cSet)
{
	for (SPoint s : cSet)
	{
		Remove(s);
	}
	if (muiFilled - muiUsed > (masSlots.NumElements() - 1) / 4)
	{
		Resize(GetGrown(muiUsed));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPointSet::TakeOne(void)
{
	SPointSlot*	psSlots;
	size		uiMask;
	size		i;

	psSlots = masSlots.GetData();
	uiMask = masSlots.NumElements() - 1;
	i = muiFinger & uiMask;
	while (psSlots[i].uiState != PS_Used)
	{
		i = (i + 1) & uiMask;
	}
	psSlots[i].uiState = PS_Removed;
	muiUsed--;
	muiFinger = i + 1;
	return psSlots[i].sPoint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPointSet::Has(const SPoint& sPoint) const
{
	return Find(sPoint) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPointSet::Has(int32 x, int32 y) const
{
	return Find(SPoint{x, y}) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPointSet::Num(void) const
{
	return muiUsed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPointSet::IsEmpty(void) const
{
	return muiUsed == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet CPointSet::Both(const CPointSet& cSet) const
{
	const CPointSet*	pcSmaller;
	const CPointSet*	pcLarger;
	CPointSet			cBoth;

	if (&cSet == this)
	{
		cBoth.AddAll(cSet);
		return cBoth;
	}
	pcSmaller = (cSet.muiUsed > muiUsed) ? this : &cSet;
	pcLarger = (cSet.muiUsed > muiUsed) ? &cSet : this;
	for (SPoint s : *pcSmaller)
	{
		if (pcLarger->Has(s))
		{
			cBoth.Add(s);
		}
	}
	return cBoth;
}


//////////////////////////////////////////////////////////////////////////
//
// Copied first, which may put it in another order.
//
//////////////////////////////////////////////////////////////////////////
CPointSet CPointSet::Either(const CPointSet& cSet) const
{
	CPointSet	cEither;

	cEither.AddAll(*this);
	cEither.AddAll(cSet);
	return cEither;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet CPointSet::Without(const CPointSet& cSet) const
{
	CPointSet	cLeft;

	if ((muiUsed >> 2) > cSet.muiUsed)
	{
		cLeft.AddAll(*this);
		cLeft.RemoveAll(cSet);
		return cLeft;
	}
	for (SPoint s : *this)
	{
		if (!cSet.Has(s))
		{
			cLeft.Add(s);
		}
	}
	return cLeft;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPointSet::NumBoth(const CPointSet& cSet) const
{
	size	uiNum;

	uiNum = 0;
	for (SPoint s : *this)
	{
		uiNum += cSet.Has(s) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet::CIterator CPointSet::begin(void) const
{
	return CIterator(masSlots.GetData(), masSlots.GetData() + masSlots.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet::CIterator CPointSet::end(void) const
{
	return CIterator(masSlots.GetData() + masSlots.NumElements(), masSlots.GetData() + masSlots.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void StartTable(CArrayTemplate<int32>* paiTable, size uiSlots)
{
	paiTable->Init();
	paiTable->Resize(uiSlots);
	memset(paiTable->GetData(), 0xff, uiSlots * sizeof(int32));
}


//////////////////////////////////////////////////////////////////////////
//
// A number's its own hash. What's empty is below 0.
//
//////////////////////////////////////////////////////////////////////////
static void AddNumber(CArrayTemplate<int32>* paiTable, int32 iNumber)
{
	uint64	uiPerturb;
	size	uiMask;
	size	i;
	size	j;

	uiMask = paiTable->NumElements() - 1;
	uiPerturb = iNumber;
	i = iNumber & uiMask;
	for (;;)
	{
		for (j = i; j <= GetRowEnd(i, uiMask); j++)
		{
			if (*paiTable->Get(j) < 0)
			{
				*paiTable->Get(j) = iNumber;
				return;
			}
		}
		i = GetNextRow(i, &uiPerturb, uiMask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GrowTable(CArrayTemplate<int32>* paiTable, size uiUsed)
{
	CArrayTemplate<int32>	aiOld;
	size					ui;

	aiOld.Init();
	aiOld.Copy(paiTable);
	paiTable->Kill();
	StartTable(paiTable, GetTableSize(GetGrown(uiUsed)));
	for (ui = 0; ui < aiOld.NumElements(); ui++)
	{
		if (*aiOld.Get(ui) >= 0)
		{
			AddNumber(paiTable, *aiOld.Get(ui));
		}
	}
	aiOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void OrderAsSet(CArrayTemplate<int32>* paiNumbers)
{
	CArrayTemplate<int32>	aiTable;
	size					uiPlace;
	size					ui;

	StartTable(&aiTable, LEAST_SLOTS);
	for (ui = 0; ui < paiNumbers->NumElements(); ui++)
	{
		AddNumber(&aiTable, *paiNumbers->Get(ui));
		if ((ui + 1) * 5 >= (aiTable.NumElements() - 1) * 3)
		{
			GrowTable(&aiTable, ui + 1);
		}
	}
	uiPlace = 0;
	for (ui = 0; ui < aiTable.NumElements(); ui++)
	{
		if (*aiTable.Get(ui) >= 0)
		{
			*paiNumbers->Get(uiPlace) = *aiTable.Get(ui);
			uiPlace++;
		}
	}
	aiTable.Kill();
}

