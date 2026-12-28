/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TREE_SETTINGS_H__
#define __TREE_SETTINGS_H__
#include "BaseLib/Chars.h"
#include "ProceduralLib/MeshGenerator.h"
#include "TreeKinds.h"


//What a tree is grown from: a number for each of its generator's settings, in its table's order.
struct STreeSettings
{
	float64	afValues[MESH_GENERATOR_SETTINGS];	//0 past the last.

	void	Init(const STreeKind* psKind);		//The kind's own.
	void	ReadFrom(CMeshGenerator* pcTree);
	void	GiveTo(CMeshGenerator* pcTree) const;
	bool	Equals(const STreeSettings* psOther) const;
};


//A setting is told on the command line by its name: Branch angle is --branch-angle.
void	AppendSettingOption(CChars* pszDest, const char* szSetting);
int32	FindSettingOption(CMeshGenerator* pcTree, const char* szOption);		//-1 if there's none.
bool	ReadSettingOption(CMeshGenerator* pcTree, int32 iSetting, const char* szValue, float64* pfValue);	//False if it's no value for it.


#endif // __TREE_SETTINGS_H__
