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
#include <string.h>
#include "BaseLib/Logger.h"
#include "RoadGraph.h"
#include "CityNumbers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoadGraph::Init(void)
{
	mpcLayout = NULL;
	masNodes.Init();
	masEdges.Init();
	mauiFirstEdges.Init();
	mbGood = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoadGraph::Kill(void)
{
	mauiFirstEdges.Kill();
	masEdges.Kill();
	masNodes.Kill();
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// False if more than one road leaves a node by the same side, or there are
// too many for their numbers: no layout of the planner's is like that.
//
//////////////////////////////////////////////////////////////////////////
bool CRoadGraph::Make(CCityLayout* pcLayout)
{
	size	ui;

	mpcLayout = pcLayout;
	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		*mauiFirstEdges.Add() = (uint16)masEdges.NumElements();
		AddRoad((uint16)ui);
	}
	*mauiFirstEdges.Add() = (uint16)masEdges.NumElements();
	return mbGood && (masNodes.NumElements() < CITY_NONE) && (masEdges.NumElements() < CITY_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRoadGraph::NumNodes(void) const { return masNodes.NumElements(); }
size CRoadGraph::NumEdges(void) const { return masEdges.NumElements(); }
SCityNode* CRoadGraph::GetNode(size uiNode) { return masNodes.Get(uiNode); }
CArrayCityNode* CRoadGraph::GetNodes(void) { return &masNodes; }
SCityEdge* CRoadGraph::GetEdge(size uiEdge) { return masEdges.Get(uiEdge); }
CArrayCityEdge* CRoadGraph::GetEdges(void) { return &masEdges; }


//////////////////////////////////////////////////////////////////////////
//
// Roads that meet from both sides at the same place share a node.  CITY_NONE if it can't be added.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoadGraph::FindOrAddNode(int32 x, int32 y)
{
	SCityNode*	psNode;
	size		ui;
	int32		i;

	for (ui = 0; ui < masNodes.NumElements(); ui++)
	{
		psNode = masNodes.Get(ui);
		if ((psNode->uiX == x) && (psNode->uiY == y))
		{
			return (uint16)ui;
		}
	}
	psNode = masNodes.Add();
	if (psNode == NULL)
	{
		gcLogger.Error("CRoadGraph: a node can't be added");
		mbGood = false;
		return CITY_NONE;
	}
	memset(psNode, 0, sizeof(SCityNode));
	psNode->uiX = (uint16)x;
	psNode->uiY = (uint16)y;
	for (i = 0; i < CS_Max; i++)
	{
		psNode->auiEdges[i] = CITY_NONE;
	}
	return (uint16)(masNodes.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The middles, in order along the road, of the roads that cross it, end at
// it or that it ends at, with its own ends where it ends at none.
//
//////////////////////////////////////////////////////////////////////////
void CRoadGraph::AddMeetings(uint16 uiRoad, CArrayTemplate<int32>* paiAlong)
{
	SLayoutRoad*	psRoad;
	SLayoutRoad*	psOther;
	CInt32Rect*		pcRect;
	CInt32Rect*		pcOther;
	size			ui;
	size			uiAt;
	int32			iAcross;
	int32			iDown;
	int32			iFrom;
	int32			iTo;
	int32			iMiddle;
	bool			bStart;
	bool			bEnd;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	pcRect = &psRoad->cRect;
	iFrom = GetStart(pcRect, psRoad->bAlongX);
	iTo = GetEnd(pcRect, psRoad->bAlongX);
	bStart = false;
	bEnd = false;
	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		psOther = mpcLayout->GetRoads()->Get(ui);
		pcOther = &psOther->cRect;
		iAcross = Lesser(pcRect->GetRight(), pcOther->GetRight()) - Greater(pcRect->GetLeft(), pcOther->GetLeft());
		iDown = Lesser(pcRect->GetBottom(), pcOther->GetBottom()) - Greater(pcRect->GetTop(), pcOther->GetTop());
		if ((psOther->bAlongX == psRoad->bAlongX) || (iAcross < 0) || (iDown < 0) || (iAcross + iDown == 0))
		{
			continue;	//Along it, apart from it, or only corner to corner.
		}

		iMiddle = (GetStart(pcOther, psRoad->bAlongX) + GetEnd(pcOther, psRoad->bAlongX)) / 2;
		bStart = bStart || (GetStart(pcOther, psRoad->bAlongX) <= iFrom);
		bEnd = bEnd || (GetEnd(pcOther, psRoad->bAlongX) >= iTo);
		for (uiAt = 0; (uiAt < paiAlong->NumElements()) && (*paiAlong->Get(uiAt) < iMiddle); uiAt++)
		{
		}
		if ((uiAt == paiAlong->NumElements()) || (*paiAlong->Get(uiAt) != iMiddle))
		{
			*paiAlong->InsertAt(uiAt) = iMiddle;
		}
	}
	if (!bStart)
	{
		*paiAlong->InsertAt(0) = iFrom;
	}
	if (!bEnd)
	{
		*paiAlong->Add() = iTo - 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoadGraph::AddRoad(uint16 uiRoad)
{
	CArrayTemplate<int32>	aiAlong;
	SLayoutRoad*			psRoad;
	SCityNode*				psNode;
	SCityEdge*				psEdge;
	uint16					uiNode;
	uint16					uiLast;
	size					ui;
	int32					iMiddle;
	int32					iSide;
	int32					x;
	int32					y;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iMiddle = (GetStart(&psRoad->cRect, !psRoad->bAlongX) + GetEnd(&psRoad->cRect, !psRoad->bAlongX)) / 2;
	iSide = GetSideOn(psRoad->bAlongX, false);
	aiAlong.Init();
	AddMeetings(uiRoad, &aiAlong);

	uiLast = CITY_NONE;
	for (ui = 0; ui < aiAlong.NumElements(); ui++)
	{
		x = psRoad->bAlongX ? *aiAlong.Get(ui) : iMiddle;
		y = psRoad->bAlongX ? iMiddle : *aiAlong.Get(ui);
		uiNode = FindOrAddNode(x, y);
		if (uiNode == CITY_NONE)
		{
			break;
		}
		psNode = masNodes.Get(uiNode);
		psNode->uiKinds |= 1 << psRoad->eKind;
		psNode->uiFlags |= ((*aiAlong.Get(ui) == 0) || (*aiAlong.Get(ui) == (psRoad->bAlongX ? mpcLayout->GetWidth() : mpcLayout->GetDepth()) - 1)) ? CITY_NODE_WAY_OUT : 0;
		if (ui > 0)
		{
			mbGood = mbGood && (psNode->auiEdges[GetOppositeSide(iSide)] == CITY_NONE) && (masNodes.Get(uiLast)->auiEdges[iSide] == CITY_NONE);
			psEdge = masEdges.Add();
			if (psEdge == NULL)
			{
				gcLogger.Error("CRoadGraph: an edge can't be added");
				mbGood = false;
				break;
			}
			psNode->auiEdges[GetOppositeSide(iSide)] = (uint16)(masEdges.NumElements() - 1);
			masNodes.Get(uiLast)->auiEdges[iSide] = (uint16)(masEdges.NumElements() - 1);
			memset(psEdge, 0, sizeof(SCityEdge));
			psEdge->uiFrom = uiLast;
			psEdge->uiTo = uiNode;
			psEdge->uiLength = (uint16)(*aiAlong.Get(ui) - *aiAlong.Get(ui - 1));
			psEdge->uiKind = (uint8)psRoad->eKind;
			psEdge->uiSide = (uint8)iSide;
			psEdge->uiLanes = (uint8)((psRoad->eKind == CG_Arterial) ? 2 : 1);
		}
		uiLast = uiNode;
	}
	aiAlong.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The length of road a game cell of a road is on, and how far along it
// from its first node, or CITY_NONE if the cell isn't a road's.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoadGraph::FindEdge(int32 x, int32 y, uint16* puiAlong)
{
	SLayoutCell*	psCell;
	SCityNode*		psFrom;
	SCityEdge*		psEdge;
	uint16			ui;
	uint16			uiEnd;
	int32			iAlong;

	*puiAlong = 0;
	psCell = mpcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiRoad == CITY_NONE))
	{
		return CITY_NONE;
	}

	uiEnd = *mauiFirstEdges.Get(psCell->uiRoad + 1);
	for (ui = *mauiFirstEdges.Get(psCell->uiRoad); ui < uiEnd; ui++)
	{
		psEdge = masEdges.Get(ui);
		psFrom = masNodes.Get(psEdge->uiFrom);
		iAlong = (psEdge->uiSide == CS_East) ? x - psFrom->uiX : y - psFrom->uiY;
		if ((iAlong <= psEdge->uiLength) || (ui + 1 == uiEnd))
		{
			*puiAlong = (uint16)Greater(0, Lesser(iAlong, psEdge->uiLength));
			return ui;
		}
	}
	return CITY_NONE;
}

