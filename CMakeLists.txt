#
# Usage:
#
#    cmake -B build . -- --build build
#
# You should see executable file under `build` like build/g4
#

# Modify the CMake minimum required version according to your
# system cmake version or your project needs.
cmake_minimum_required(VERSION 3.5 FATAL_ERROR)

# Modify the project name if you like.
project(g4)

# This will dump `compile_commands.json` under build folder.
# You can sym-link the `compile_commands.json` to project root:
#
#    ln -s $PROJECT_ROOT/build/compile_commands.json $PROJECT_ROOT/compile_commands.json
#
# The LSP services (syntax highlighting, completions, static
# checking) depends on the `compile_commands.json`.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)

# Note: ensure you've loaded Geant 4 environment correctly:
#
#    source $GEANT4_PREFIX/bin/geant4.sh
#
find_package(Geant4 REQUIRED)
include(${Geant4_USE_FILE})

# Note: add additional C++ dependency if you like.

include_directories(
  ${PROJECT_SOURCE_DIR}/include
  ${Geant4_INCLUDE_DIR}
)

file(GLOB sources
  ${PROJECT_SOURCE_DIR}/src/*.cc
)

file(GLOB headers
  ${PROJECT_SOURCE_DIR}/include/*.hh
)

# Modify file name and output executable name if needed.
add_executable(g4 g4.cc ${sources} ${headers})
target_link_libraries(g4 ${Geant4_LIBRARIES})