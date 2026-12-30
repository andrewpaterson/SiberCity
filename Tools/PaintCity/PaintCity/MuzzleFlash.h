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
#ifndef __MUZZLE_FLASH_H__
#define __MUZZLE_FLASH_H__
#include "Sheet.h"


//The flash at the end of a gun's barrel, which points as that does, or nothing for a weapon that has none.  iWeapon and iFace say which picture
//on Weapons.png it is, and sHand's where the hand that has it is on the sheet.  If it's pointed away from us it's only where the sheet's uiBehind,
//as whoever has it is in front of it.
void	DrawMuzzleFlash(CSheet* pcSheet, const SInt32Vec2& sHand, int32 iWeapon, int32 iFace, bool bMirror, uint32 uiBehind);


#endif // __MUZZLE_FLASH_H__

