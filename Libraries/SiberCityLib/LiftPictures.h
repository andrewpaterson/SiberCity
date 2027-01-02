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
#ifndef __LIFT_PICTURES_H__
#define __LIFT_PICTURES_H__
#include "CityFormat.h"
#include "ColourPicture.h"
#include "Guide.h"


class CPictureStore;
struct SRoomCore;


enum ELiftLook
{
	LL_Glass,
	LL_Car,			//In a shaft, seen into from the storey over it.
	LL_Goods,		//The same of a goods lift, all steel.

	LL_Max,
};


//What a lift's car is drawn as: its floor and the walls behind whoever's in it, and then the frame that's in front of them.
enum ELiftPicture
{
	LP_Shut,
	LP_Open,		//The same with its doors open.
	LP_Frame,

	LP_Max,
};


#define LIFT_PICTURE_HEIGHT	(PICTURE_HEIGHT + PATTERN_SIZE * FINE_HEIGHT)
#define LIFT_CELLS			5		//Cars on a painted sheet (GetLiftCell).
#define LIFT_CORNER_X		(PICTURE_WIDTH / 2)						//Where the northern corner of its game cell is in one, at the storey's foot.
#define LIFT_CORNER_Y		(2 * PATTERN_SIZE * FINE_HEIGHT)


struct SLiftPicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//From that corner, and MOVER_DEPTH_MIDDLE more.
};


//The cars of lifts, put together out of the city's own kinds of fine cell.  A glass one's doors are to the north or to the west, away from whoever looks at the
//city, and any other's to any side.
class CLiftPictures
{
protected:
	SLiftPicture	maaasPictures[LL_Max][CS_Max][LP_Max];	//By the side that its doors are on.  Empty where a glass one has none.

public:
	void			Init(CPictureStore* pcStore, bool bPainted = true);
	void			Kill(void);

	SLiftPicture*	Get(ELiftLook eLook, ECitySide eDoors, ELiftPicture ePicture);

protected:
	void			Make(CPictureStore* pcStore, ELiftLook eLook, ECitySide eDoors, ELiftPicture ePicture);
	void			Paint(const char* szDirectory, ELiftLook eLook);
};


ELiftLook	GetLiftLook(SRoomCore* psCore);
const char*	GetLiftSheet(ELiftLook eLook);		//In Pictures/Insides, or NULL for one that isn't painted.
int32		GetLiftCell(ECitySide eDoors, bool bOpen);	//One whose doors would be before whoever's in it looks the same either way.


#endif // __LIFT_PICTURES_H__

