/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "PropBoxes.h"


static const SBoxedThing	gasThings[] =
{
	{PR_WaterTank,	2,	2,	"water tank"},
	{PR_BigCooler,	2,	2,	"big cooler"},
	{PR_ComputerCabinet,	1,	1,	"computer cabinet"},
	{PR_Skylight,	1,	1,	"skylight"},
	{PR_RoofNeon,	2,	1,	"roof neon"},
	{PR_RoofNeonCyan,	2,	1,	"roof neon cyan"},
	{PR_BigBillboard,	2,	1,	"big billboard"},
	{PR_MeshDish,	1,	1,	"mesh dish"},
	{PR_BarScanner,	1,	1,	"bar scanner"},
	{PR_CradleDish,	2,	2,	"cradle dish"},
	{PR_RadarDome,	2,	2,	"radar dome"},
	{PR_WhipAerials,	1,	1,	"whip aerials"},
	{PR_CombAerial,	1,	1,	"comb aerial"},
	{PR_LatticeMast,	1,	1,	"lattice mast"},
	{PR_MastTop,	1,	1,	"mast top"},
	{PR_DrumRelay,	1,	1,	"drum relay"},
	{PR_DipoleRing,	1,	1,	"dipole ring"},
	{PR_HomeAerials,	1,	1,	"home aerials"},
	{PR_RoofHut,	1,	1,	"roof hut"},
	{PR_RoofPipes,	1,	1,	"roof pipes"},
	{PR_RoofDuct,	1,	1,	"roof duct"},
	{PR_RoofCoolerRow,	1,	1,	"roof cooler row"},
};


//By prop, each prop's from the ground up.
static const SPropBox	gasBoxes[] =
{
	{PR_WaterTank,	{3, 3, 0},	{4, 4, 9},	FK_SteelGirder},
	{PR_WaterTank,	{4, 3, 7},	{8, 8, 8},	FK_SteelGirder},
	{PR_WaterTank,	{3, 4, 7},	{4, 8, 8},	FK_SteelGirder},
	{PR_WaterTank,	{4, 3, 8},	{5, 4, 9},	FK_SteelGirder},
	{PR_WaterTank,	{5, 3, 8},	{8, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank,	{3, 4, 8},	{4, 5, 9},	FK_SteelGirder},
	{PR_WaterTank,	{4, 4, 8},	{5, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank,	{3, 5, 8},	{4, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank,	{7, 2, 9},	{8, 3, 17},	FK_CorrugatedSteel},
	{PR_WaterTank,	{2, 7, 9},	{3, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank,	{5, 4, 17},	{8, 8, 18},	FK_CorrugatedSteel},
	{PR_WaterTank,	{4, 5, 17},	{5, 8, 18},	FK_CorrugatedSteel},
	{PR_WaterTank,	{6, 6, 18},	{8, 8, 19},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{4, 3, 0},	{5, 4, 9},	FK_SteelGirder},
	{PR_WaterTank + 1,	{0, 3, 7},	{4, 8, 8},	FK_SteelGirder},
	{PR_WaterTank + 1,	{4, 4, 7},	{5, 8, 8},	FK_SteelGirder},
	{PR_WaterTank + 1,	{0, 3, 8},	{3, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{3, 3, 8},	{4, 4, 9},	FK_SteelGirder},
	{PR_WaterTank + 1,	{3, 4, 8},	{4, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{4, 4, 8},	{5, 5, 9},	FK_SteelGirder},
	{PR_WaterTank + 1,	{4, 5, 8},	{5, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{0, 2, 9},	{1, 3, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{5, 7, 9},	{6, 8, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{0, 4, 17},	{3, 8, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{3, 5, 17},	{4, 8, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 1,	{0, 6, 18},	{2, 8, 19},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{3, 4, 0},	{4, 5, 9},	FK_SteelGirder},
	{PR_WaterTank + 2,	{3, 0, 7},	{8, 4, 8},	FK_SteelGirder},
	{PR_WaterTank + 2,	{4, 4, 7},	{8, 5, 8},	FK_SteelGirder},
	{PR_WaterTank + 2,	{3, 0, 8},	{8, 3, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{3, 3, 8},	{4, 4, 9},	FK_SteelGirder},
	{PR_WaterTank + 2,	{4, 3, 8},	{8, 4, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{4, 4, 8},	{5, 5, 9},	FK_SteelGirder},
	{PR_WaterTank + 2,	{5, 4, 8},	{8, 5, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{2, 0, 9},	{3, 1, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{7, 5, 9},	{8, 6, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{4, 0, 17},	{8, 3, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{5, 3, 17},	{8, 4, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 2,	{6, 0, 18},	{8, 2, 19},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{4, 4, 0},	{5, 5, 9},	FK_SteelGirder},
	{PR_WaterTank + 3,	{0, 0, 7},	{5, 4, 8},	FK_SteelGirder},
	{PR_WaterTank + 3,	{0, 4, 7},	{4, 5, 8},	FK_SteelGirder},
	{PR_WaterTank + 3,	{0, 0, 8},	{6, 1, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{0, 1, 8},	{5, 3, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{0, 3, 8},	{4, 4, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{4, 3, 8},	{5, 4, 9},	FK_SteelGirder},
	{PR_WaterTank + 3,	{0, 4, 8},	{3, 5, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{3, 4, 8},	{4, 5, 9},	FK_SteelGirder},
	{PR_WaterTank + 3,	{0, 5, 9},	{1, 6, 17},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{0, 0, 17},	{4, 3, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{0, 3, 17},	{3, 4, 18},	FK_CorrugatedSteel},
	{PR_WaterTank + 3,	{0, 0, 18},	{2, 2, 19},	FK_CorrugatedSteel},
	{PR_BigCooler,	{2, 2, 0},	{8, 8, 1},	FK_SteelGirder},
	{PR_BigCooler,	{1, 3, 0},	{2, 8, 1},	FK_SteelGirder},
	{PR_BigCooler,	{2, 3, 1},	{8, 8, 8},	FK_MachineRoomAirConditioner},
	{PR_BigCooler,	{4, 5, 8},	{6, 8, 9},	FK_VentGrille},
	{PR_BigCooler,	{3, 6, 8},	{4, 8, 9},	FK_VentGrille},
	{PR_BigCooler,	{6, 6, 8},	{7, 8, 9},	FK_VentGrille},
	{PR_BigCooler,	{2, 7, 8},	{3, 8, 9},	FK_VentGrille},
	{PR_BigCooler,	{7, 7, 8},	{8, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 1,	{0, 2, 0},	{6, 8, 1},	FK_SteelGirder},
	{PR_BigCooler + 1,	{6, 3, 0},	{7, 8, 1},	FK_SteelGirder},
	{PR_BigCooler + 1,	{0, 3, 1},	{6, 8, 8},	FK_MachineRoomAirConditioner},
	{PR_BigCooler + 1,	{2, 5, 8},	{4, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 1,	{1, 6, 8},	{2, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 1,	{4, 6, 8},	{5, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 1,	{0, 7, 8},	{1, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 1,	{5, 7, 8},	{6, 8, 9},	FK_VentGrille},
	{PR_BigCooler + 2,	{1, 0, 0},	{8, 5, 1},	FK_SteelGirder},
	{PR_BigCooler + 2,	{2, 5, 0},	{8, 6, 1},	FK_SteelGirder},
	{PR_BigCooler + 2,	{2, 0, 1},	{8, 5, 8},	FK_MachineRoomAirConditioner},
	{PR_BigCooler + 2,	{3, 5, 1},	{7, 8, 2},	FK_CoolingPipe},
	{PR_BigCooler + 2,	{2, 0, 8},	{8, 1, 9},	FK_VentGrille},
	{PR_BigCooler + 2,	{3, 1, 8},	{7, 2, 9},	FK_VentGrille},
	{PR_BigCooler + 2,	{4, 2, 8},	{6, 3, 9},	FK_VentGrille},
	{PR_BigCooler + 3,	{0, 0, 0},	{7, 5, 1},	FK_SteelGirder},
	{PR_BigCooler + 3,	{0, 5, 0},	{6, 6, 1},	FK_SteelGirder},
	{PR_BigCooler + 3,	{0, 0, 1},	{6, 5, 8},	FK_MachineRoomAirConditioner},
	{PR_BigCooler + 3,	{0, 0, 8},	{6, 1, 9},	FK_VentGrille},
	{PR_BigCooler + 3,	{1, 1, 8},	{5, 2, 9},	FK_VentGrille},
	{PR_BigCooler + 3,	{2, 2, 8},	{4, 3, 9},	FK_VentGrille},
	{PR_ComputerCabinet,	{1, 1, 0},	{7, 7, 10},	FK_MainframeCabinet},
	{PR_Skylight,	{1, 0, 0},	{7, 8, 1},	FK_SteelGirder},
	{PR_Skylight,	{0, 1, 0},	{1, 7, 1},	FK_SteelGirder},
	{PR_Skylight,	{7, 1, 0},	{8, 7, 1},	FK_SteelGirder},
	{PR_Skylight,	{0, 1, 1},	{8, 2, 2},	FK_LitGlassPane},
	{PR_Skylight,	{1, 2, 1},	{7, 6, 2},	FK_SteelGirder},
	{PR_Skylight,	{0, 6, 1},	{8, 7, 2},	FK_LitGlassPane},
	{PR_Skylight,	{1, 1, 2},	{7, 7, 3},	FK_LitGlassPane},
	{PR_Skylight,	{0, 2, 2},	{1, 3, 3},	FK_LitGlassPane},
	{PR_Skylight,	{7, 2, 2},	{8, 3, 3},	FK_LitGlassPane},
	{PR_Skylight,	{0, 5, 2},	{1, 6, 3},	FK_LitGlassPane},
	{PR_Skylight,	{7, 5, 2},	{8, 6, 3},	FK_LitGlassPane},
	{PR_Skylight,	{0, 3, 3},	{8, 5, 4},	FK_LitGlassPane},
	{PR_RoofNeon,	{1, 1, 0},	{2, 3, 1},	FK_SteelGirder},
	{PR_RoofNeon,	{1, 2, 1},	{2, 4, 2},	FK_SteelGirder},
	{PR_RoofNeon,	{1, 3, 2},	{2, 5, 3},	FK_SteelGirder},
	{PR_RoofNeon,	{1, 4, 3},	{2, 5, 4},	FK_SteelGirder},
	{PR_RoofNeon,	{1, 4, 4},	{8, 6, 13},	FK_NeonSign},
	{PR_RoofNeon,	{0, 5, 4},	{1, 6, 13},	FK_NeonSign},
	{PR_RoofNeon + 1,	{0, 1, 0},	{1, 3, 1},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{6, 1, 0},	{7, 3, 1},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{0, 2, 1},	{1, 4, 2},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{6, 2, 1},	{7, 4, 2},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{0, 3, 2},	{1, 5, 3},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{6, 3, 2},	{7, 5, 3},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{0, 4, 3},	{1, 5, 4},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{6, 4, 3},	{7, 5, 4},	FK_SteelGirder},
	{PR_RoofNeon + 1,	{0, 4, 4},	{7, 6, 13},	FK_NeonSign},
	{PR_RoofNeon + 1,	{7, 5, 4},	{8, 6, 13},	FK_NeonSign},
	{PR_RoofNeonCyan,	{1, 1, 0},	{2, 3, 1},	FK_SteelGirder},
	{PR_RoofNeonCyan,	{1, 2, 1},	{2, 4, 2},	FK_SteelGirder},
	{PR_RoofNeonCyan,	{1, 3, 2},	{2, 5, 3},	FK_SteelGirder},
	{PR_RoofNeonCyan,	{1, 4, 3},	{2, 5, 4},	FK_SteelGirder},
	{PR_RoofNeonCyan,	{1, 4, 4},	{8, 6, 13},	FK_NeonSign},
	{PR_RoofNeonCyan,	{0, 5, 4},	{1, 6, 13},	FK_NeonSign},
	{PR_RoofNeonCyan + 1,	{0, 1, 0},	{1, 3, 1},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{6, 1, 0},	{7, 3, 1},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{0, 2, 1},	{1, 4, 2},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{6, 2, 1},	{7, 4, 2},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{0, 3, 2},	{1, 5, 3},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{6, 3, 2},	{7, 5, 3},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{0, 4, 3},	{1, 5, 4},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{6, 4, 3},	{7, 5, 4},	FK_SteelGirder},
	{PR_RoofNeonCyan + 1,	{0, 4, 4},	{7, 6, 13},	FK_NeonSign},
	{PR_RoofNeonCyan + 1,	{7, 5, 4},	{8, 6, 13},	FK_NeonSign},
	{PR_BigBillboard,	{2, 1, 0},	{3, 2, 1},	FK_SteelGirder},
	{PR_BigBillboard,	{2, 2, 1},	{3, 3, 3},	FK_SteelGirder},
	{PR_BigBillboard,	{2, 3, 2},	{3, 4, 4},	FK_SteelGirder},
	{PR_BigBillboard,	{2, 4, 3},	{3, 5, 4},	FK_SteelGirder},
	{PR_BigBillboard,	{3, 6, 3},	{4, 7, 4},	FK_FluorescentTube},
	{PR_BigBillboard,	{7, 6, 3},	{8, 7, 4},	FK_FluorescentTube},
	{PR_BigBillboard,	{0, 4, 4},	{8, 5, 13},	FK_RooftopBillboard},
	{PR_BigBillboard,	{1, 5, 4},	{8, 6, 13},	FK_RooftopBillboard},
	{PR_BigBillboard + 1,	{0, 1, 0},	{1, 2, 1},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{6, 1, 0},	{7, 2, 1},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{0, 2, 1},	{1, 3, 3},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{6, 2, 1},	{7, 3, 3},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{0, 3, 2},	{1, 4, 4},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{6, 3, 2},	{7, 4, 4},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{0, 4, 3},	{1, 5, 4},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{6, 4, 3},	{7, 5, 4},	FK_SteelGirder},
	{PR_BigBillboard + 1,	{0, 6, 3},	{1, 7, 4},	FK_FluorescentTube},
	{PR_BigBillboard + 1,	{4, 6, 3},	{5, 7, 4},	FK_FluorescentTube},
	{PR_BigBillboard + 1,	{0, 4, 4},	{8, 5, 13},	FK_RooftopBillboard},
	{PR_BigBillboard + 1,	{0, 5, 4},	{7, 6, 13},	FK_RooftopBillboard},
	{PR_MeshDish,	{3, 2, 0},	{5, 6, 2},	FK_SteelGirder},
	{PR_MeshDish,	{2, 3, 0},	{3, 5, 2},	FK_SteelGirder},
	{PR_MeshDish,	{5, 3, 0},	{6, 5, 2},	FK_SteelGirder},
	{PR_MeshDish,	{3, 3, 2},	{5, 5, 3},	FK_Pole},
	{PR_MeshDish,	{3, 3, 3},	{5, 5, 6},	FK_MicrowaveDish},
	{PR_MeshDish,	{1, 4, 3},	{3, 5, 4},	FK_MicrowaveDish},
	{PR_MeshDish,	{5, 4, 3},	{7, 5, 4},	FK_MicrowaveDish},
	{PR_MeshDish,	{1, 3, 4},	{3, 4, 10},	FK_MicrowaveDish},
	{PR_MeshDish,	{5, 3, 4},	{7, 4, 10},	FK_MicrowaveDish},
	{PR_MeshDish,	{0, 4, 4},	{2, 5, 5},	FK_MicrowaveDish},
	{PR_MeshDish,	{6, 4, 4},	{8, 5, 5},	FK_MicrowaveDish},
	{PR_MeshDish,	{2, 2, 5},	{6, 3, 9},	FK_MicrowaveDish},
	{PR_MeshDish,	{0, 4, 5},	{1, 5, 8},	FK_MicrowaveDish},
	{PR_MeshDish,	{7, 4, 5},	{8, 5, 8},	FK_MicrowaveDish},
	{PR_MeshDish,	{0, 3, 6},	{1, 4, 8},	FK_MicrowaveDish},
	{PR_MeshDish,	{7, 3, 6},	{8, 4, 8},	FK_MicrowaveDish},
	{PR_MeshDish,	{3, 3, 8},	{5, 4, 11},	FK_MicrowaveDish},
	{PR_MeshDish,	{1, 4, 9},	{2, 5, 10},	FK_MicrowaveDish},
	{PR_MeshDish,	{6, 4, 9},	{7, 5, 10},	FK_MicrowaveDish},
	{PR_MeshDish,	{3, 4, 10},	{5, 5, 11},	FK_MicrowaveDish},
	{PR_BarScanner,	{2, 1, 0},	{6, 7, 1},	FK_SteelGirder},
	{PR_BarScanner,	{1, 2, 0},	{2, 6, 1},	FK_SteelGirder},
	{PR_BarScanner,	{6, 2, 0},	{7, 6, 1},	FK_SteelGirder},
	{PR_BarScanner,	{2, 2, 1},	{6, 6, 2},	FK_SteelGirder},
	{PR_BarScanner,	{3, 3, 2},	{5, 5, 4},	FK_Pole},
	{PR_BarScanner,	{0, 3, 4},	{8, 5, 6},	FK_MicrowaveDish},
	{PR_CradleDish,	{2, 3, 0},	{8, 8, 1},	FK_Concrete},
	{PR_CradleDish,	{3, 4, 1},	{4, 5, 3},	FK_SteelGirder},
	{PR_CradleDish,	{6, 5, 1},	{8, 8, 5},	FK_SteelGirder},
	{PR_CradleDish,	{3, 5, 3},	{5, 6, 4},	FK_SteelGirder},
	{PR_CradleDish,	{4, 5, 4},	{5, 6, 5},	FK_SteelGirder},
	{PR_CradleDish,	{4, 6, 5},	{5, 8, 7},	FK_SteelGirder},
	{PR_CradleDish,	{6, 6, 5},	{8, 8, 6},	FK_SteelGirder},
	{PR_CradleDish,	{7, 6, 7},	{8, 8, 8},	FK_MicrowaveDish},
	{PR_CradleDish,	{6, 7, 7},	{7, 8, 9},	FK_MicrowaveDish},
	{PR_CradleDish,	{7, 5, 8},	{8, 7, 9},	FK_MicrowaveDish},
	{PR_CradleDish,	{5, 6, 8},	{7, 7, 10},	FK_MicrowaveDish},
	{PR_CradleDish,	{4, 7, 8},	{6, 8, 9},	FK_MicrowaveDish},
	{PR_CradleDish,	{5, 5, 9},	{8, 6, 10},	FK_MicrowaveDish},
	{PR_CradleDish,	{4, 6, 9},	{5, 8, 10},	FK_MicrowaveDish},
	{PR_CradleDish,	{3, 7, 9},	{4, 8, 12},	FK_MicrowaveDish},
	{PR_CradleDish,	{6, 4, 10},	{8, 5, 13},	FK_MicrowaveDish},
	{PR_CradleDish,	{5, 5, 10},	{7, 6, 11},	FK_MicrowaveDish},
	{PR_CradleDish,	{3, 6, 10},	{5, 7, 12},	FK_MicrowaveDish},
	{PR_CradleDish,	{5, 4, 11},	{6, 6, 13},	FK_MicrowaveDish},
	{PR_CradleDish,	{4, 5, 11},	{5, 6, 14},	FK_MicrowaveDish},
	{PR_CradleDish,	{2, 7, 11},	{3, 8, 12},	FK_MicrowaveDish},
	{PR_CradleDish,	{7, 3, 12},	{8, 4, 14},	FK_MicrowaveDish},
	{PR_CradleDish,	{3, 5, 12},	{4, 7, 13},	FK_MicrowaveDish},
	{PR_CradleDish,	{6, 3, 13},	{7, 5, 14},	FK_MicrowaveDish},
	{PR_CradleDish,	{4, 4, 13},	{6, 5, 14},	FK_MicrowaveDish},
	{PR_CradleDish,	{3, 5, 13},	{4, 6, 14},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 3, 0},	{6, 8, 1},	FK_Concrete},
	{PR_CradleDish + 1,	{4, 4, 1},	{5, 5, 3},	FK_SteelGirder},
	{PR_CradleDish + 1,	{0, 5, 1},	{2, 8, 5},	FK_SteelGirder},
	{PR_CradleDish + 1,	{4, 5, 3},	{5, 6, 4},	FK_SteelGirder},
	{PR_CradleDish + 1,	{3, 5, 4},	{4, 6, 5},	FK_SteelGirder},
	{PR_CradleDish + 1,	{0, 6, 5},	{2, 8, 6},	FK_SteelGirder},
	{PR_CradleDish + 1,	{3, 6, 5},	{4, 8, 6},	FK_SteelGirder},
	{PR_CradleDish + 1,	{3, 6, 6},	{4, 7, 7},	FK_SteelGirder},
	{PR_CradleDish + 1,	{0, 7, 6},	{4, 8, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 6, 7},	{5, 7, 9},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{4, 7, 7},	{6, 8, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 5, 8},	{5, 6, 10},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{5, 6, 8},	{7, 8, 9},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 4, 9},	{4, 5, 12},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{5, 5, 9},	{6, 7, 10},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{6, 6, 9},	{7, 7, 10},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{4, 4, 10},	{6, 6, 11},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 3, 11},	{4, 4, 13},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{4, 4, 11},	{6, 5, 12},	FK_MicrowaveDish},
	{PR_CradleDish + 1,	{0, 3, 13},	{3, 4, 14},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{2, 0, 0},	{8, 5, 1},	FK_Concrete},
	{PR_CradleDish + 2,	{3, 3, 1},	{4, 4, 2},	FK_SteelGirder},
	{PR_CradleDish + 2,	{3, 2, 2},	{4, 3, 4},	FK_SteelGirder},
	{PR_CradleDish + 2,	{3, 1, 3},	{4, 2, 4},	FK_SteelGirder},
	{PR_CradleDish + 2,	{4, 0, 4},	{5, 2, 5},	FK_SteelGirder},
	{PR_CradleDish + 2,	{4, 0, 5},	{5, 1, 6},	FK_SteelGirder},
	{PR_CradleDish + 2,	{7, 2, 5},	{8, 5, 6},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{6, 4, 5},	{7, 5, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{6, 0, 6},	{8, 4, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{5, 1, 6},	{6, 5, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{4, 4, 6},	{5, 5, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{5, 0, 7},	{7, 1, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{4, 1, 7},	{6, 3, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{3, 3, 7},	{5, 4, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{3, 0, 8},	{5, 2, 9},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{3, 2, 8},	{4, 4, 9},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{3, 0, 9},	{4, 2, 10},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{2, 1, 9},	{3, 3, 10},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{2, 0, 10},	{4, 1, 11},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{2, 1, 10},	{3, 2, 11},	FK_MicrowaveDish},
	{PR_CradleDish + 2,	{2, 0, 11},	{3, 1, 12},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{0, 0, 0},	{6, 5, 1},	FK_Concrete},
	{PR_CradleDish + 3,	{4, 3, 1},	{5, 4, 2},	FK_SteelGirder},
	{PR_CradleDish + 3,	{4, 2, 2},	{5, 3, 4},	FK_SteelGirder},
	{PR_CradleDish + 3,	{4, 1, 3},	{5, 2, 4},	FK_SteelGirder},
	{PR_CradleDish + 3,	{3, 0, 4},	{4, 2, 5},	FK_SteelGirder},
	{PR_CradleDish + 3,	{3, 0, 5},	{4, 1, 6},	FK_SteelGirder},
	{PR_CradleDish + 3,	{0, 1, 5},	{4, 4, 6},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{4, 2, 5},	{5, 4, 6},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{0, 4, 5},	{3, 5, 6},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{0, 0, 6},	{5, 2, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{5, 1, 6},	{6, 3, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{3, 2, 6},	{5, 3, 7},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{4, 0, 7},	{7, 1, 8},	FK_MicrowaveDish},
	{PR_CradleDish + 3,	{1, 2, 12},	{2, 4, 14},	FK_MicrowaveDish},
	{PR_RadarDome,	{6, 3, 0},	{8, 8, 3},	FK_Concrete},
	{PR_RadarDome,	{4, 4, 0},	{6, 8, 3},	FK_Concrete},
	{PR_RadarDome,	{3, 6, 0},	{4, 8, 3},	FK_Concrete},
	{PR_RadarDome,	{5, 3, 3},	{8, 8, 4},	FK_SteelGirder},
	{PR_RadarDome,	{4, 4, 3},	{5, 8, 4},	FK_SteelGirder},
	{PR_RadarDome,	{3, 5, 3},	{4, 8, 4},	FK_SteelGirder},
	{PR_RadarDome,	{6, 3, 4},	{8, 5, 5},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 4, 4},	{6, 6, 5},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 6, 4},	{5, 8, 5},	FK_MicrowaveDish},
	{PR_RadarDome,	{7, 2, 5},	{8, 4, 6},	FK_MicrowaveDish},
	{PR_RadarDome,	{5, 3, 5},	{7, 4, 7},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 4, 5},	{6, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 5, 5},	{5, 6, 6},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 6, 5},	{4, 8, 6},	FK_MicrowaveDish},
	{PR_RadarDome,	{2, 7, 5},	{3, 8, 11},	FK_MicrowaveDish},
	{PR_RadarDome,	{6, 2, 6},	{8, 3, 10},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 3, 6},	{5, 5, 10},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 4, 6},	{4, 7, 7},	FK_MicrowaveDish},
	{PR_RadarDome,	{2, 6, 6},	{3, 7, 10},	FK_MicrowaveDish},
	{PR_RadarDome,	{5, 2, 7},	{6, 4, 9},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 4, 7},	{4, 6, 10},	FK_MicrowaveDish},
	{PR_RadarDome,	{2, 5, 7},	{3, 6, 9},	FK_MicrowaveDish},
	{PR_RadarDome,	{5, 3, 9},	{7, 4, 11},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 6, 9},	{4, 7, 12},	FK_MicrowaveDish},
	{PR_RadarDome,	{7, 2, 10},	{8, 4, 11},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 4, 10},	{6, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 5, 10},	{5, 6, 11},	FK_MicrowaveDish},
	{PR_RadarDome,	{3, 7, 10},	{4, 8, 12},	FK_MicrowaveDish},
	{PR_RadarDome,	{6, 3, 11},	{8, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 5, 11},	{6, 6, 12},	FK_MicrowaveDish},
	{PR_RadarDome,	{4, 6, 11},	{5, 8, 13},	FK_MicrowaveDish},
	{PR_RadarDome,	{6, 4, 12},	{8, 6, 13},	FK_MicrowaveDish},
	{PR_RadarDome,	{5, 5, 12},	{6, 8, 13},	FK_MicrowaveDish},
	{PR_RadarDome,	{6, 6, 12},	{7, 7, 14},	FK_MicrowaveDish},
	{PR_RadarDome,	{7, 5, 13},	{8, 8, 14},	FK_MicrowaveDish},
	{PR_RadarDome,	{5, 7, 13},	{7, 8, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 3, 0},	{2, 8, 3},	FK_Concrete},
	{PR_RadarDome + 1,	{2, 4, 0},	{4, 8, 3},	FK_Concrete},
	{PR_RadarDome + 1,	{4, 6, 0},	{5, 8, 3},	FK_Concrete},
	{PR_RadarDome + 1,	{0, 3, 3},	{3, 8, 4},	FK_SteelGirder},
	{PR_RadarDome + 1,	{3, 4, 3},	{4, 8, 4},	FK_SteelGirder},
	{PR_RadarDome + 1,	{4, 5, 3},	{5, 8, 4},	FK_SteelGirder},
	{PR_RadarDome + 1,	{0, 3, 4},	{2, 5, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 4, 4},	{4, 6, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{3, 6, 4},	{5, 8, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 2, 5},	{1, 4, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{1, 3, 5},	{3, 4, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 4, 5},	{4, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{3, 5, 5},	{5, 6, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{4, 6, 5},	{5, 8, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{5, 7, 5},	{6, 8, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 2, 6},	{2, 3, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{3, 3, 6},	{4, 5, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{4, 4, 6},	{5, 7, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{5, 6, 6},	{6, 7, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 2, 7},	{3, 4, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{4, 4, 7},	{5, 6, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{5, 5, 7},	{6, 6, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{1, 3, 9},	{3, 4, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{4, 6, 9},	{5, 7, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 2, 10},	{1, 4, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 4, 10},	{4, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{3, 5, 10},	{5, 6, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{4, 7, 10},	{5, 8, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 3, 11},	{2, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 5, 11},	{4, 6, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{3, 6, 11},	{4, 8, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 4, 12},	{2, 6, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{2, 5, 12},	{3, 8, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{1, 6, 12},	{2, 7, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{0, 5, 13},	{1, 8, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 1,	{1, 7, 13},	{3, 8, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{3, 0, 0},	{8, 2, 3},	FK_Concrete},
	{PR_RadarDome + 2,	{4, 2, 0},	{8, 4, 3},	FK_Concrete},
	{PR_RadarDome + 2,	{6, 4, 0},	{8, 5, 3},	FK_Concrete},
	{PR_RadarDome + 2,	{3, 0, 3},	{8, 3, 4},	FK_SteelGirder},
	{PR_RadarDome + 2,	{4, 3, 3},	{8, 4, 4},	FK_SteelGirder},
	{PR_RadarDome + 2,	{5, 4, 3},	{8, 5, 4},	FK_SteelGirder},
	{PR_RadarDome + 2,	{3, 0, 4},	{5, 2, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 2, 4},	{6, 4, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 3, 4},	{8, 5, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{2, 0, 5},	{4, 1, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{3, 1, 5},	{4, 3, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 2, 5},	{5, 4, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 3, 5},	{6, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 4, 5},	{8, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{7, 5, 5},	{8, 6, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{2, 0, 6},	{3, 2, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{3, 3, 6},	{5, 4, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 4, 6},	{7, 5, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 5, 6},	{7, 6, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{2, 2, 7},	{4, 3, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 4, 7},	{6, 5, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 5, 7},	{6, 6, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{3, 1, 9},	{4, 3, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 4, 9},	{7, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{2, 0, 10},	{4, 1, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 2, 10},	{5, 4, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 3, 10},	{6, 5, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{7, 4, 10},	{8, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{3, 0, 11},	{5, 2, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 2, 11},	{6, 4, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 3, 11},	{8, 4, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{4, 0, 12},	{6, 2, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 1, 12},	{7, 3, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 2, 12},	{6, 3, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{7, 2, 12},	{8, 3, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{5, 0, 13},	{8, 1, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 2,	{6, 1, 13},	{8, 2, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 0, 0},	{5, 2, 3},	FK_Concrete},
	{PR_RadarDome + 3,	{0, 2, 0},	{4, 4, 3},	FK_Concrete},
	{PR_RadarDome + 3,	{0, 4, 0},	{2, 5, 3},	FK_Concrete},
	{PR_RadarDome + 3,	{0, 0, 3},	{5, 3, 4},	FK_SteelGirder},
	{PR_RadarDome + 3,	{0, 3, 3},	{4, 4, 4},	FK_SteelGirder},
	{PR_RadarDome + 3,	{0, 4, 3},	{3, 5, 4},	FK_SteelGirder},
	{PR_RadarDome + 3,	{3, 0, 4},	{5, 2, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 2, 4},	{4, 4, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 3, 4},	{2, 5, 5},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{4, 0, 5},	{6, 1, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{4, 1, 5},	{5, 3, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{3, 2, 5},	{4, 4, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 3, 5},	{3, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 4, 5},	{2, 5, 6},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 5, 5},	{1, 6, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{5, 0, 6},	{6, 2, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{3, 3, 6},	{5, 4, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{1, 4, 6},	{4, 5, 7},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{1, 5, 6},	{2, 6, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{4, 2, 7},	{6, 3, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 4, 7},	{4, 5, 10},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 5, 7},	{3, 6, 9},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{4, 1, 9},	{5, 3, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{1, 4, 9},	{2, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{4, 0, 10},	{6, 1, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{3, 2, 10},	{4, 4, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 3, 10},	{3, 5, 11},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 4, 10},	{1, 5, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{3, 0, 11},	{5, 2, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 2, 11},	{3, 4, 12},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 3, 11},	{2, 4, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 0, 12},	{4, 2, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{1, 1, 12},	{2, 3, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 2, 12},	{1, 3, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{2, 2, 12},	{3, 3, 13},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 0, 13},	{3, 1, 14},	FK_MicrowaveDish},
	{PR_RadarDome + 3,	{0, 1, 13},	{2, 2, 14},	FK_MicrowaveDish},
	{PR_WhipAerials,	{1, 1, 0},	{7, 7, 1},	FK_Concrete},
	{PR_WhipAerials,	{2, 2, 1},	{6, 6, 3},	FK_JunctionBox},
	{PR_WhipAerials,	{6, 2, 1},	{7, 3, 11},	FK_Aerial},
	{PR_WhipAerials,	{2, 6, 1},	{3, 7, 13},	FK_Aerial},
	{PR_WhipAerials,	{6, 6, 1},	{7, 7, 18},	FK_Aerial},
	{PR_WhipAerials,	{2, 2, 3},	{3, 3, 15},	FK_Aerial},
	{PR_WhipAerials,	{4, 4, 3},	{5, 5, 20},	FK_Aerial},
	{PR_CombAerial,	{3, 2, 0},	{5, 6, 1},	FK_Concrete},
	{PR_CombAerial,	{2, 3, 0},	{3, 5, 1},	FK_Concrete},
	{PR_CombAerial,	{5, 3, 0},	{6, 5, 1},	FK_Concrete},
	{PR_CombAerial,	{3, 4, 3},	{5, 5, 5},	FK_JunctionBox},
	{PR_CombAerial,	{4, 1, 10},	{5, 7, 11},	FK_Aerial},
	{PR_CombAerial,	{0, 4, 14},	{8, 5, 15},	FK_Aerial},
	{PR_LatticeMast,	{2, 2, 0},	{3, 3, 21},	FK_SteelGirder},
	{PR_LatticeMast,	{5, 2, 0},	{6, 3, 21},	FK_SteelGirder},
	{PR_LatticeMast,	{2, 5, 0},	{3, 6, 21},	FK_SteelGirder},
	{PR_LatticeMast,	{5, 5, 0},	{6, 6, 21},	FK_SteelGirder},
	{PR_MastTop,	{2, 2, 0},	{3, 3, 12},	FK_SteelGirder},
	{PR_MastTop,	{5, 2, 0},	{6, 3, 2},	FK_SteelGirder},
	{PR_MastTop,	{2, 5, 0},	{3, 6, 7},	FK_SteelGirder},
	{PR_MastTop,	{5, 5, 0},	{6, 6, 12},	FK_SteelGirder},
	{PR_MastTop,	{5, 2, 2},	{6, 4, 4},	FK_MicrowaveDish},
	{PR_MastTop,	{6, 3, 3},	{7, 4, 4},	FK_MicrowaveDish},
	{PR_MastTop,	{5, 4, 3},	{6, 5, 4},	FK_MicrowaveDish},
	{PR_MastTop,	{5, 2, 4},	{6, 3, 12},	FK_SteelGirder},
	{PR_MastTop,	{5, 3, 4},	{6, 4, 5},	FK_MicrowaveDish},
	{PR_MastTop,	{3, 3, 5},	{5, 5, 6},	FK_CatwalkGrating},
	{PR_MastTop,	{2, 5, 7},	{5, 6, 9},	FK_MicrowaveDish},
	{PR_MastTop,	{2, 6, 7},	{4, 7, 10},	FK_MicrowaveDish},
	{PR_MastTop,	{1, 5, 8},	{2, 6, 9},	FK_MicrowaveDish},
	{PR_MastTop,	{4, 6, 8},	{5, 7, 9},	FK_MicrowaveDish},
	{PR_MastTop,	{2, 5, 9},	{4, 6, 10},	FK_MicrowaveDish},
	{PR_MastTop,	{2, 5, 10},	{3, 6, 12},	FK_SteelGirder},
	{PR_MastTop,	{3, 3, 17},	{5, 5, 18},	FK_WarningBeacon},
	{PR_DrumRelay,	{2, 2, 0},	{6, 6, 1},	FK_Concrete},
	{PR_DrumRelay,	{3, 4, 2},	{5, 6, 4},	FK_JunctionBox},
	{PR_DrumRelay,	{5, 2, 3},	{7, 5, 7},	FK_MicrowaveDish},
	{PR_DrumRelay,	{4, 3, 3},	{5, 4, 7},	FK_MicrowaveDish},
	{PR_DrumRelay,	{7, 3, 3},	{8, 4, 7},	FK_MicrowaveDish},
	{PR_DrumRelay,	{5, 1, 4},	{7, 2, 6},	FK_MicrowaveDish},
	{PR_DrumRelay,	{4, 2, 4},	{5, 3, 6},	FK_MicrowaveDish},
	{PR_DrumRelay,	{7, 2, 4},	{8, 3, 6},	FK_MicrowaveDish},
	{PR_DrumRelay,	{4, 4, 4},	{5, 5, 6},	FK_MicrowaveDish},
	{PR_DrumRelay,	{7, 4, 4},	{8, 5, 6},	FK_MicrowaveDish},
	{PR_DrumRelay,	{3, 4, 7},	{5, 7, 12},	FK_MicrowaveDish},
	{PR_DrumRelay,	{2, 4, 8},	{3, 8, 11},	FK_MicrowaveDish},
	{PR_DrumRelay,	{5, 4, 8},	{6, 8, 11},	FK_MicrowaveDish},
	{PR_DrumRelay,	{3, 7, 8},	{5, 8, 11},	FK_MicrowaveDish},
	{PR_DrumRelay,	{1, 5, 9},	{2, 7, 10},	FK_MicrowaveDish},
	{PR_DrumRelay,	{6, 5, 9},	{7, 7, 10},	FK_MicrowaveDish},
	{PR_DrumRelay,	{2, 4, 12},	{4, 6, 15},	FK_MicrowaveDish},
	{PR_DrumRelay,	{4, 4, 13},	{5, 6, 14},	FK_MicrowaveDish},
	{PR_DrumRelay,	{1, 5, 13},	{2, 6, 14},	FK_MicrowaveDish},
	{PR_DrumRelay,	{2, 6, 13},	{4, 7, 14},	FK_MicrowaveDish},
	{PR_DipoleRing,	{3, 2, 0},	{5, 6, 1},	FK_Concrete},
	{PR_DipoleRing,	{2, 3, 0},	{3, 5, 1},	FK_Concrete},
	{PR_DipoleRing,	{5, 3, 0},	{6, 5, 1},	FK_Concrete},
	{PR_DipoleRing,	{3, 0, 7},	{4, 1, 11},	FK_Aerial},
	{PR_DipoleRing,	{1, 1, 7},	{2, 2, 11},	FK_Aerial},
	{PR_DipoleRing,	{6, 1, 7},	{7, 2, 11},	FK_Aerial},
	{PR_DipoleRing,	{0, 4, 7},	{1, 5, 11},	FK_Aerial},
	{PR_DipoleRing,	{7, 4, 7},	{8, 5, 11},	FK_Aerial},
	{PR_DipoleRing,	{1, 6, 7},	{2, 7, 11},	FK_Aerial},
	{PR_DipoleRing,	{6, 6, 7},	{7, 7, 11},	FK_Aerial},
	{PR_DipoleRing,	{4, 7, 7},	{5, 8, 11},	FK_Aerial},
	{PR_DipoleRing,	{2, 0, 9},	{3, 1, 10},	FK_Aerial},
	{PR_DipoleRing,	{4, 0, 9},	{6, 1, 10},	FK_Aerial},
	{PR_DipoleRing,	{0, 2, 9},	{1, 4, 10},	FK_Aerial},
	{PR_DipoleRing,	{7, 2, 9},	{8, 4, 10},	FK_Aerial},
	{PR_DipoleRing,	{0, 5, 9},	{1, 6, 10},	FK_Aerial},
	{PR_DipoleRing,	{7, 5, 9},	{8, 6, 10},	FK_Aerial},
	{PR_DipoleRing,	{2, 7, 9},	{4, 8, 10},	FK_Aerial},
	{PR_DipoleRing,	{5, 7, 9},	{6, 8, 10},	FK_Aerial},
	{PR_HomeAerials,	{3, 1, 0},	{5, 5, 1},	FK_CinderBlock},
	{PR_HomeAerials,	{2, 2, 0},	{3, 4, 1},	FK_CinderBlock},
	{PR_HomeAerials,	{5, 2, 0},	{6, 5, 1},	FK_CinderBlock},
	{PR_HomeAerials,	{6, 6, 0},	{7, 7, 9},	FK_Pole},
	{PR_HomeAerials,	{3, 2, 1},	{5, 4, 2},	FK_CinderBlock},
	{PR_HomeAerials,	{4, 3, 2},	{5, 4, 13},	FK_Pole},
	{PR_HomeAerials,	{4, 5, 3},	{5, 7, 4},	FK_MicrowaveDish},
	{PR_HomeAerials,	{3, 6, 3},	{4, 7, 5},	FK_MicrowaveDish},
	{PR_HomeAerials,	{3, 5, 4},	{6, 6, 6},	FK_MicrowaveDish},
	{PR_HomeAerials,	{2, 6, 4},	{3, 7, 6},	FK_MicrowaveDish},
	{PR_HomeAerials,	{2, 5, 5},	{3, 6, 7},	FK_MicrowaveDish},
	{PR_HomeAerials,	{3, 5, 6},	{5, 6, 7},	FK_MicrowaveDish},
	{PR_HomeAerials,	{3, 1, 8},	{4, 3, 9},	FK_Aerial},
	{PR_HomeAerials,	{4, 2, 8},	{5, 3, 9},	FK_Aerial},
	{PR_HomeAerials,	{4, 4, 8},	{5, 7, 9},	FK_Aerial},
	{PR_HomeAerials,	{5, 5, 8},	{8, 6, 9},	FK_Aerial},
	{PR_HomeAerials,	{5, 6, 8},	{6, 7, 9},	FK_Aerial},
	{PR_HomeAerials,	{1, 2, 11},	{4, 3, 12},	FK_Aerial},
	{PR_HomeAerials,	{3, 3, 11},	{4, 4, 12},	FK_Aerial},
	{PR_HomeAerials,	{5, 3, 11},	{6, 4, 12},	FK_Aerial},
	{PR_HomeAerials,	{6, 4, 11},	{8, 5, 12},	FK_Aerial},
	{PR_RoofHut,	{0, 0, 0},	{8, 7, 10},	FK_Concrete},
	{PR_RoofHut,	{3, 7, 8},	{4, 8, 9},	FK_FluorescentTube},
	{PR_RoofHut,	{0, 0, 10},	{8, 7, 11},	FK_CorrugatedSteel},
	{PR_RoofPipes,	{1, 2, 0},	{2, 3, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{2, 2, 0},	{3, 3, 1},	FK_SteelGirder},
	{PR_RoofPipes,	{5, 2, 0},	{6, 3, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{6, 2, 0},	{7, 3, 1},	FK_SteelGirder},
	{PR_RoofPipes,	{1, 4, 0},	{2, 5, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{2, 4, 0},	{3, 5, 1},	FK_SteelGirder},
	{PR_RoofPipes,	{5, 4, 0},	{6, 5, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{6, 4, 0},	{7, 5, 1},	FK_SteelGirder},
	{PR_RoofPipes,	{0, 1, 1},	{8, 2, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{0, 2, 1},	{1, 5, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{2, 2, 1},	{5, 5, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{6, 2, 1},	{8, 5, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{1, 3, 1},	{2, 4, 2},	FK_CoolingPipe},
	{PR_RoofPipes,	{5, 3, 1},	{6, 4, 2},	FK_CoolingPipe},
	{PR_RoofDuct,	{1, 2, 0},	{3, 6, 1},	FK_SteelGirder},
	{PR_RoofDuct,	{5, 2, 0},	{7, 6, 1},	FK_SteelGirder},
	{PR_RoofDuct,	{0, 1, 1},	{8, 7, 5},	FK_VentGrille},
	{PR_RoofCoolerRow,	{1, 1, 0},	{7, 7, 1},	FK_SteelGirder},
	{PR_RoofCoolerRow,	{1, 1, 1},	{7, 7, 6},	FK_MachineRoomAirConditioner},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsBoxed(uint16 uiProp) { return (uiProp >= PR_Boxed) && (uiProp < PR_OtherColours); }


//////////////////////////////////////////////////////////////////////////
//
// The thing that a prop is all or some of.  NULL if it isn't made of
// boxes.
//
//////////////////////////////////////////////////////////////////////////
const SBoxedThing* GetBoxedThing(uint16 uiProp)
{
	size	ui;

	if (!IsBoxed(uiProp))
	{
		return NULL;
	}
	ui = 0;
	while (gasThings[ui].uiProp + gasThings[ui].iWide * gasThings[ui].iDeep <= uiProp)
	{
		ui++;
	}
	return &gasThings[ui];
}


//////////////////////////////////////////////////////////////////////////
//
// Its thing's, and which of it it is if there are more.
//
//////////////////////////////////////////////////////////////////////////
void GetBoxedName(char* szDest, size uiSize, uint16 uiProp)
{
	static const char*	aszParts[] = {" one", " two", " three", " four"};
	const SBoxedThing*	psThing;

	psThing = GetBoxedThing(uiProp);
	snprintf(szDest, uiSize, "%s%s", psThing->szName, (psThing->iWide * psThing->iDeep > 1) ? aszParts[uiProp - psThing->uiProp] : "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeBoxedProp(uint16 uiProp, SFinePattern* pasLevels)
{
	const SPropBox*	psBox;
	size			ui;
	int32			x;
	int32			y;
	int32			z;

	for (ui = 0; ui < sizeof(gasBoxes) / sizeof(SPropBox); ui++)
	{
		psBox = &gasBoxes[ui];
		if (psBox->uiProp != uiProp)
		{
			continue;
		}
		for (z = psBox->auiLow[2] + PROP_FOOT; z < psBox->auiHigh[2] + PROP_FOOT; z++)
		{
			for (y = psBox->auiLow[1]; y < psBox->auiHigh[1]; y++)
			{
				for (x = psBox->auiLow[0]; x < psBox->auiHigh[0]; x++)
				{
					pasLevels[z >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, z & (PATTERN_SIZE - 1))] = psBox->uiKind;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells the whole of a thing covers once it's turned, from
// its first prop.  One, for any other prop.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetThingSize(uint16 uiProp, uint8 uiTurn)
{
	const SBoxedThing*	psThing;
	SInt32Vec2			sSize;

	psThing = GetBoxedThing(uiProp);
	sSize.Init(1, 1);
	if (psThing != NULL)
	{
		sSize.Init(((uiTurn & 1) == 0) ? psThing->iWide : psThing->iDeep, ((uiTurn & 1) == 0) ? psThing->iDeep : psThing->iWide);
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The prop that's on one of those game cells.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetThingPart(uint16 uiProp, uint8 uiTurn, int32 x, int32 y)
{
	const SBoxedThing*	psThing;

	psThing = GetBoxedThing(uiProp);
	if (psThing == NULL)
	{
		return uiProp;
	}
	switch (uiTurn)
	{
	case CS_North:	return (uint16)(psThing->uiProp + y * psThing->iWide + x);
	case CS_East:	return (uint16)(psThing->uiProp + (psThing->iDeep - 1 - x) * psThing->iWide + y);
	case CS_South:	return (uint16)(psThing->uiProp + (psThing->iDeep - 1 - y) * psThing->iWide + psThing->iWide - 1 - x);
	default:		return (uint16)(psThing->uiProp + x * psThing->iWide + psThing->iWide - 1 - y);
	}
}

