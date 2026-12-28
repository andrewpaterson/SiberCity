# Linux build of TreeBuilder (BaseLib + StandardLib + ProceduralLib + SupportLib + SiberCityLib + the tool), the same way as the tests'.
#
#   cmake -S SiberCity/Tools/TreeBuilder -B build/TreeBuilder -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/TreeBuilder
#
# The targets are read from TreeBuilder.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.

cmake_minimum_required(VERSION 3.24)
project(TreeBuilder CXX)


get_filename_component(CODAPHELA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

codaphela_options(ONLY_64 "${COMMON_DIR}" "${CODAPHELA_ROOT}/SiberCity/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TreeBuilder.sln" PROGRAMS TreeBuilder)
