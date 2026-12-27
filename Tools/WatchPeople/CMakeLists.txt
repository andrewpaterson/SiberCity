# Linux build of WatchPeople (the libraries SiberCity is built with + the tool), the same way as SiberCity's.
#
# WatchPeople shows its window on the X display; WatchPeopleRef draws it on WinRefLib's reference screen, in memory with
# nothing on any display.  64-bit only.  Needs what SiberCity/CMakeLists.txt says.
#
# From the folder the SiberCity repository and CommonLibraries are in:
#
#   cmake -S SiberCity/Tools/WatchPeople -B build/WatchPeople -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/WatchPeople
#   cd SiberCity/Tools/WatchPeople/WatchPeople && ../../../../build/WatchPeople/WatchPeople
#
# Its arguments are in WatchWindow.h: --snapshot <file> --exit saves a picture of its window and closes it.
#
# The targets are read from WatchPeople.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.

cmake_minimum_required(VERSION 3.24)
project(WatchPeople CXX)


get_filename_component(SIBERCITY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
get_filename_component(CODAPHELA_ROOT "${SIBERCITY_ROOT}/.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
codaphela_options(ONLY_64 "${COMMON_DIR}" "${SIBERCITY_ROOT}/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/WatchPeople.sln"
	PROGRAMS WatchPeople
	REFERENCE WatchPeople=WatchPeopleRef)
