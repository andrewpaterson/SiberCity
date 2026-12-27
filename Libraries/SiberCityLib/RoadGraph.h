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
#ifndef __ROAD_GRAPH_H__
#define __ROAD_GRAPH_H__
#include "CityFormat.h"
#include "CityLayout.h"


typedef CArrayTemplate<SCityNode>	CArrayCityNode;
typedef CArrayTemplate<SCityEdge>	CArrayCityEdge;


//The city's roads as somewhere to go: a node wherever two roads meet or one leaves the city, in the middle of both, and
//an edge for the length of road between one node and the next.  An alley's are in it with the rest.
class CRoadGraph
{
protected:
	CCityLayout*			mpcLayout;
	CArrayCityNode			masNodes;
	CArrayCityEdge			masEdges;		//Each road's together, in order along it.
	CArrayTemplate<uint16>	mauiFirstEdges;	//Each road's first, and one more: where the last road's end.
	bool					mbGood;

public:
	void				Init(void);
	void				Kill(void);

	bool				Make(CCityLayout* pcLayout);

	size				NumNodes(void) const;
	size				NumEdges(void) const;
	SCityNode*			GetNode(size uiNode);
	CArrayCityNode*		GetNodes(void);
	SCityEdge*			GetEdge(size uiEdge);
	CArrayCityEdge*		GetEdges(void);
	uint16				FindEdge(int32 x, int32 y, uint16* puiAlong);

protected:
	void				AddRoad(uint16 uiRoad);
	void				AddMeetings(uint16 uiRoad, CArrayTemplate<int32>* paiAlong);
	uint16				FindOrAddNode(int32 x, int32 y);
};


#endif // __ROAD_GRAPH_H__

