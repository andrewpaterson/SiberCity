# Linux build of TestSiberCityLib (BaseLib + TestLib + StandardLib + SupportLib + SiberCityLib + TestSiberCityLib).
#
#   cmake -S SiberCity/Tests/TestSiberCityLib -B build/TestSiberCityLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
#   cmake --build build/TestSiberCityLib64Release
#   ctest --test-dir build/TestSiberCityLib64Release -V
#
# BASELIB_64, BASELIB_ASAN and the rest are CMake/Codaphela.cmake's in CommonLibraries.
#
# The targets are read from TestSiberCityLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.

cmake_minimum_required(VERSION 3.24)
project(TestSiberCityLib CXX)


get_filename_component(CODAPHELA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")
set(SIBERCITY_LIBRARIES_DIR "${CODAPHELA_ROOT}/SiberCity/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}" "${SIBERCITY_LIBRARIES_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestSiberCityLib.sln" TESTS TestSiberCityLib)
