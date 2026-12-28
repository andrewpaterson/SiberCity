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
#ifndef __TREE_PICTURE_H__
#define __TREE_PICTURE_H__
#include "TreeSettings.h"
#include "TreeTracer.h"


//A picture of a tree, and all there is to say about it: the same one is the same picture, whether it's drawn in the window or from the command line.
struct STreePicture
{
	int32			iKind;
	int32			iStage;
	STreeSettings	sSettings;
	int32			iTurn;		//Or TREE_ALL_TURNS.
	STreeDrawing	sDrawing;
};


void	AppendTreeCommand(CChars* pszDest, STreePicture* psPicture);	//What draws the picture, without the settings that are its kind's anyway.
void	AppendPictureName(CChars* pszDest, STreePicture* psPicture);	//What its file's called: plane lush 1.png, or plane lush.png for all of its turns.


#endif // __TREE_PICTURE_H__
