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
#ifndef __DEBUG_CARD_H__
#define __DEBUG_CARD_H__
#include "BaseLib/ArrayChars.h"
#include "CityArea.h"
#include "PeoplePictures.h"
#include "PeopleShown.h"


#define DEBUG_PICTURES		4		//How many of the things that are one behind another at a pixel are told of at most, the nearest first.


class CAreaMovers;
class CCitySimulation;


//What a debug card's to be of.
struct SDebugAsked
{
	CCityArea*			pcArea;			//None of them is held.
	CCitySimulation*	pcSimulation;
	CAreaMovers*		pcMovers;
	bool				bPressed;
	SInt32Vec2			sPoint;			//The pixel of the area, if it was.
	uint16				uiWho;			//Who's chosen, or BEHAVIOUR_NONE,
	uint16				uiVehicle;		//or which of the COwnedVehicles, or BEHAVIOUR_NONE,
	uint16				uiDriver;		//or the outsider who drives which, or BEHAVIOUR_NONE.
};


//What somebody, a wall or a thing is by its names, numbers, places and files, to say what's wrong with it by.  It's as it was when it was made
//(Make), and it changes nothing in the city.
//
//It's headings with lines under them, each what it's of and what that is.  What's drawn at a pixel is told of a picture at a time, as far as the
//first wall or ground, as what's behind a thing can be what's wrong.  A wall's or the ground's is the fine cell there and the picture file that the pixel was painted from.
class CDebugCard
{
public:
	CArrayChars		aszWhat;
	CArrayChars		aszValues;		//As many.  A heading's is empty.

	void	Init(void);
	void	Kill(void);

	void	Make(const SDebugAsked* psAsked);
	void	AppendText(CChars* pszDest);		//All of it, a line for each.

protected:
	void	AddHeading(const char* szHeading);
	void	Add(const char* szWhat, CChars* pszValue);		//It's killed.
	void	AddFile(const char* szWhat, CPictureStore* pcStore, CChars* pszFileName);

	void	AddView(const SDebugAsked* psAsked);
	void	AddPerson(const SDebugAsked* psAsked);
	void	AddShown(const SDebugAsked* psAsked, SPersonShown* psShown);
	void	AddPainted(const SPersonShown* psShown, const SPaintedWear* psPainted, const SPaintedFrames* psFrames);
	void	AddModelled(const SPersonShown* psShown);
	void	AddWorn(const SPersonWear* psWear);
	void	AddVehicle(const SDebugAsked* psAsked);
	void	AddRidden(const SDebugAsked* psAsked, uint16 uiVehicle);
	void	AddWay(const SDebugAsked* psAsked);
	void	AddPicture(const SDebugAsked* psAsked, SAreaPicture* psShown);
	void	AddProp(const SDebugAsked* psAsked, SAreaPicture* psShown);
	void	AddPattern(const SDebugAsked* psAsked, SAreaPicture* psShown);
	void	AddPaintedFrom(CPictureStore* pcStore, size uiPicture, const SSeenCell* psSeen);
	void	AddGround(CCityGrid* pcGrid, SInt32Vec2 sCell);
	void	AddBuilding(const SDebugAsked* psAsked, SInt32Vec2 sCell, int32 iStorey);
};


#endif // __DEBUG_CARD_H__

