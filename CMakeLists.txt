#----------------------------------------------------------------------------
# pERDI Geant4 simulation build configuration
#----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.16...3.27)
project(pERDI_sim)

#----------------------------------------------------------------------------
# Find Geant4 package, activating all available UI and Vis drivers by default
#----------------------------------------------------------------------------
find_package(Geant4 REQUIRED ui_all vis_all)

#----------------------------------------------------------------------------
# Setup Geant4 include directories and compile definitions
#----------------------------------------------------------------------------
include(${Geant4_USE_FILE})

# All .cc/.hh files sit directly in the project root - there is no separate
# src/ or include/ folder - so point CMake at the project root itself.
include_directories(${PROJECT_SOURCE_DIR}/include)

#----------------------------------------------------------------------------
# Locate sources and headers for this project (flat layout, see note above)
#----------------------------------------------------------------------------
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

#----------------------------------------------------------------------------
# Add the executable, and link it to the Geant4 libraries
# (main.cc is already picked up by the *.cc glob above, so it is not listed
# a second time here)
#----------------------------------------------------------------------------
add_executable(pERDI_sim main.cc ${sources} ${headers})
target_link_libraries(pERDI_sim ${Geant4_LIBRARIES})

#----------------------------------------------------------------------------
# Copy macros and any other data files to the build directory
#----------------------------------------------------------------------------
file(GLOB PERDI_SCRIPTS ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(_script ${PERDI_SCRIPTS})
  get_filename_component(_scriptname ${_script} NAME)
  configure_file(
    ${_script}
    ${PROJECT_BINARY_DIR}/macros/${_scriptname}
    COPYONLY
    )
endforeach()

#----------------------------------------------------------------------------
# Install the executable
#----------------------------------------------------------------------------
install(TARGETS pERDI_sim DESTINATION bin)
