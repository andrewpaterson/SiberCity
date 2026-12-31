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
#include "CityNumbers.h"
#include "SmokeKinds.h"


static const SSmokeKind	gasSmokeKinds[SO_Max] =
{
	{4500,	80,		0.16f,	0.24f,	1.7f,	0.5f,	0.55f,	0.8f,	0.0f,	0.3f,	1.6f,	1.0f,	SMOKE_STEAM_TONE,	0,	0.0f},
	{9600,	100,	0.22f,	0.22f,	2.2f,	0.6f,	0.8f,	0.8f,	0.0f,	1.0f,	1.0f,	0.0f,	SMOKE_TONES - 1,	0,	0.0f},
	{7000,	100,	0.36f,	0.2f,	1.2f,	0.5f,	1.7f,	2.1f,	0.35f,	0.6f,	1.3f,	0.6f,	84,	24,	1.0f},
	{7500,	90,		0.3f,	0.2f,	1.8f,	0.65f,	3.0f,	2.0f,	0.35f,	0.6f,	1.3f,	0.7f,	4,	36,	1.9f},
	{3200,	100,	0.14f,	0.1f,	1.1f,	0.35f,	0.9f,	1.5f,	0.35f,	0.8f,	1.2f,	0.6f,	100,	24,	0.25f},
	{2400,	120,	0.09f,	0.1f,	0.9f,	0.3f,	0.5f,	1.3f,	0.0f,	0.7f,	1.1f,	0.9f,	150,	18,	0.0f},
	{3600,	50,		0.15f,	0.13f,	0.6f,	0.5f,	0.7f,	1.3f,	0.0f,	0.8f,	1.2f,	0.7f,	118,	24,	0.0f},
};


const SSmokeKind* GetSmokeKind(uint8 uiKind) { return &gasSmokeKinds[uiKind]; }
float32 GetSmokePart(uint32 uiOwn, uint32 uiWhich) { return (MixNumber(uiOwn + uiWhich * 0x9e3779b9) & 0xffff) / 65535.0f; }	//From 0 to 1, and always the same.
