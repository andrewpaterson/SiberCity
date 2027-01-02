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
#ifndef __CHANGING_PICTURES_H__
#define __CHANGING_PICTURES_H__
#include "BaseLib/ArraySize.h"
#include "CityThreads.h"
#include "GameScreens.h"
#include "MachineDrums.h"
#include "PictureStore.h"


#define NEON_LETTERS		4		//How many parts of a sign come on one after another.
#define NEON_DIM			(1 + NEON_LETTERS)	//The frame that all of it's a little darker in, and
#define NEON_FAINT			(2 + NEON_LETTERS)	//the one that it's hardly lit in.
#define NEON_FRAMES			(3 + NEON_LETTERS)
#define SCREEN_FRAMES		4
#define PROGRAMME_SCENES	6
#define SHOW_TICKS			160		//How long a big screen has a picture.
#define WINDOW_FRAMES		2
#define SHOP_FRAMES			3
#define MOSS_FRAMES			16
#define EMBER_FRAMES		8
#define EMBER_OUT			EMBER_FRAMES	//The frame after those, in which nothing glows.


//What a picture has in it that changes.
enum EPictureChange
{
	PC_None,
	PC_Window,			//A light behind glass that isn't a window's (WindowGlass.h).  Frames: as it is, and dark.
	PC_Shop,			//The same, of a shop's: lit, a little dimmer, and nearly out.
	PC_Fan,				//FAN_TURNS, a whole turn.
	PC_Neon,			//As it is, out, with one more part of it lit in each, dim and faint.
	PC_Screen,			//As it is, SCREEN_FRAMES of lines of text going up, and then off.
	PC_Programme,		//As it is, off, and then PROGRAMME_SCENES of what may be on a television.
	PC_Show,			//Each of a big screen's pictures from its own on, and then between two of them.
	PC_Beacon,			//As it is, and out.
	PC_TrafficLight,	//As it is, and then one for each ETrafficLight.
	PC_RailSignal,		//As it is, which is never shown, with its green lamp lit, and with its red one.
	PC_Moss,			//MOSS_FRAMES, creeping about and back to how it is.
	PC_Ember,			//As it is, duller in each of EMBER_FRAMES, and out.
	PC_Weld,			//One for each EWeldArc.
	PC_Game,			//As it is, off, and then GAME_FRAMES for each EArcadeGame.
	PC_TableGame,		//As it is, off, and then GAME_FRAMES of the table's own game.
	PC_Pinball,			//As it is, which is never shown, and then PINBALL_FRAMES.
	PC_Booth,			//A toilet in an alley: as it is, which is shut with nobody in it, and then the rest of EBoothDoor.
	PC_Vending,			//A vending machine: as it is, and sold out.
	PC_Lamp,			//A light out of doors: as it is, and out.
	PC_Drum,			//A washer or a dryer: as it is, which is never shown, and then the rest of DRUM_FRAMES (GetDrumFrame).
};


//How a toilet's door in an alley is.
enum EBoothDoor
{
	BD_Free,
	BD_Half,
	BD_Open,
	BD_Engaged,
	BD_Max,
};


//A flat part of a prop that something's drawn on, in fine cells from the prop's corner as PaintCity models it: its own corner, and how far
//it goes across and along from there.
struct SFlatPart
{
	SFloat32Vec3	sCorner;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sAlong;
};


//Where a machine's glass is in its picture, for one that's along a wall.
struct SGameGlass
{
	CInt32Rect	cGlass;
	int32		iSlope;		//How many half pixels lower each column is.
	int32		iTop;		//The first column's top, in half pixels.
};


typedef bool (*IsPlainColour)(ARGB32 sColour);


struct SChangingPixel
{
	uint8		uiX;
	uint8		uiY;
};


//One picture's pixels that change, and what they are in each of its frames.  The first frame is the picture itself.
struct SChangingPicture
{
	bool							bLookedAt;
	EPictureChange					eChange;
	int32							iFrames;
	bool							bTube;			//Neon that isn't a sign.
	int32							iLate;			//Ticks that every one of it is behind others that change like it.
	CArrayTemplate<SChangingPixel>	asPixels;
	CArrayTemplate<ARGB32>			asColours;		//A frame's after another's.
};


//What changes in each picture of a store, worked out from the pictures themselves when it's first asked for: a glass
//roof's light, a sign's letters, a painted fan turned.  So nothing more is painted for them.
class CChangingPictures
{
protected:
	CPictureStore*						mpcStore;
	CPropTable*							mpcProps;
	CArrayTemplate<SChangingPicture>	masPictures;	//By the store's.

public:
	void				Init(CPictureStore* pcStore, CPropTable* pcProps);
	void				Kill(void);

	void				Make(CArraySize* pauiPictures, CCityThreads* pcThreads);
	SChangingPicture*	Get(size uiPicture);

protected:
	void				Reach(size uiPicture);
	void				LookAt(SChangingPicture* psPicture, size uiPicture);
	void				LookAtProp(SChangingPicture* psPicture, SPropPicture* psProp);
	void				AddFrames(SChangingPicture* psPicture, CColourPicture* pacFrames, int32 iFrames);
	void				MakeNeon(CColourPicture* pacFrames);
	void				MakeScreen(CColourPicture* pacFrames);
	void				MakeProgramme(CColourPicture* pacFrames);
	void				MakeShow(CColourPicture* pacFrames, SPropPicture* psProp);
	void				MakeBeacon(CColourPicture* pacFrames);
	void				MakeLamp(CColourPicture* pacFrames);
	void				MakeTrafficLight(CColourPicture* pacFrames);
	void				MakeRailSignal(CColourPicture* pacFrames);
	void				MakeMoss(CColourPicture* pacFrames);
	void				MakeEmber(CColourPicture* pacFrames);
	void				MakeWeld(CColourPicture* pacFrames);
	void				MakeGames(CColourPicture* pacFrames);
	void				MakeTableGame(CColourPicture* pacFrames, SPropPicture* psProp);
	void				MakePinball(CColourPicture* pacFrames, SPropPicture* psProp);
	void				MakeDrums(CColourPicture* pacFrames, SPropPicture* psProp);
	void				MakeBooth(CColourPicture* pacFrames, SPropPicture* psProp);
	void				FindFlat(SFloat32Vec2* psCorner, SFloat32Vec2* psAcross, SFloat32Vec2* psAlong, SPropPicture* psProp, const SFlatPart* psPart);
	void				PutOnFlat(CColourPicture* pcFrame, CColourPicture* pcPlain, SPropPicture* psProp, const SFlatPart* psPart, IsPlainColour IsPlain, CColourPicture* pcDrawn);
	void				TurnTopFan(CColourPicture* pacFrames, SPropPicture* psProp);
};


bool	HasEmbers(uint16 uiProp);
bool	IsGameGlass(ARGB32 sColour);
bool	IsPinballBed(ARGB32 sColour);
void	FindScreen(CArrayTemplate<uint8>* pauiOn, CColourPicture* pcColours);


#endif // __CHANGING_PICTURES_H__
