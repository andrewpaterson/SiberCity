# Linux build of MeasureCity (BaseLib + StandardLib + SupportLib + SiberCityLib + the tool), the same way as the tests'.
#
#   cmake -S SiberCity/Tools/MeasureCity -B build/MeasureCity -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/MeasureCity
#
# The targets are read from MeasureCity.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.

cmake_minimum_required(VERSION 3.24)
project(MeasureCity CXX)


get_filename_component(CODAPHELA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}" "${CODAPHELA_ROOT}/SiberCity/Libraries")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/MeasureCity.sln" PROGRAMS MeasureCity)
