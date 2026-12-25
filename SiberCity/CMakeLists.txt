# Linux build of SiberCity (BaseLib + StandardLib + SupportLib + RasterLib + RenderLib + RasterRenderLib + VulkanLib +
# InputLib + WindowLib + X11Lib + WinRefLib + SiberCityLib + SiberCity's sources).
# VulkanLib needs Vulkan's headers to build (the SDK, or libvulkan-dev); it loads libvulkan.so.1 when a scene is shown.
#
# SiberCity shows its window on the X display; SiberCityRef draws it on WinRefLib's reference screen, in memory with
# nothing on any display (see SiberCityRef.cpp).
#
# 64-bit only: there is no 32-bit libX11 installed.  Needs libx11-dev and libxext-dev.
#
# From the folder the SiberCity repository and CommonLibraries are in:
#
#   cmake -S SiberCity/SiberCity -B build/SiberCity -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/SiberCity
#   cd SiberCity/SiberCity/SiberCity && ../../../build/SiberCity/SiberCity
#
# Its arguments are in CityWindow.h (CCityWindow): --snapshot <file> --exit saves a picture of its window and closes it.
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from SiberCity.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's sources
# from its .vcxproj, so Visual Studio stays the source of truth.  SiberCity.vcxproj's configurations say which main each
# program has: SiberCity_Linux.cpp the X11 one's, SiberCityRef.cpp the reference screen's (its Reference configuration),
# whose rows build WinRefLib and no X11Lib.

cmake_minimum_required(VERSION 3.24)
project(SiberCity CXX)


# This repository is beside CommonLibraries.
get_filename_component(SIBERCITY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component(CODAPHELA_ROOT "${SIBERCITY_ROOT}/.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
codaphela_options(ONLY_64 "${COMMON_DIR}" "${SIBERCITY_ROOT}/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/SiberCity.sln"
	PROGRAMS SiberCity
	REFERENCE SiberCity=SiberCityRef)
