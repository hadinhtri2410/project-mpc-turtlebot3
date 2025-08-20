################################################################################
# Set minimum required version of CMake, project name and compile options
################################################################################
cmake_minimum_required(VERSION 3.0.2)
project(mpc_navigation)

add_compile_options(-std=c++11)

################################################################################
# Find catkin packages and libraries
################################################################################
find_package(catkin REQUIRED
  geometry_msgs
  sensor_msgs
  nav_msgs
  roscpp
  rospy
  tf2
  tf
)

################################################################################
# ----------  CasADi (local, NOT installed system-wide)  -----------------------
#   • You built CasADi in  ~/casadi/build
#   • Headers live in     ~/casadi/build/include/casadi/…
#   • libcasadi.so lives  ~/casadi/build/lib/libcasadi.so
################################################################################
set(CASADI_PATH "/home/hadinhtri07/casadi/build")
set(CASADI_INCLUDE_DIR "${CASADI_PATH}/include")      # <-- header root
set(CASADI_LIBRARY_DIR "${CASADI_PATH}/lib")          # <-- library root

# Tell the compiler where to find headers
include_directories(${CASADI_INCLUDE_DIR})

# Tell the linker where to look for shared libraries
link_directories(${CASADI_LIBRARY_DIR})

# Locate the actual library file
find_library(CASADI_LIBRARY
             NAMES casadi
             PATHS ${CASADI_LIBRARY_DIR}
             NO_DEFAULT_PATH)

if(NOT CASADI_LIBRARY)
  message(FATAL_ERROR "CasADi library not found in ${CASADI_LIBRARY_DIR}")
endif()

################################################################################
# Declare catkin-specific configuration
################################################################################
catkin_package(
  INCLUDE_DIRS include
  CATKIN_DEPENDS nav_msgs sensor_msgs geometry_msgs roscpp rospy tf2 tf
)

################################################################################
# Build
################################################################################
include_directories(
  include                 # your package’s own headers
  ${catkin_INCLUDE_DIRS}
)

add_executable(${PROJECT_NAME}_node
  src/main.cpp
  src/nmcp.cpp
  src/nmcp_navigation.cpp
)

add_dependencies(${PROJECT_NAME}_node
  ${${PROJECT_NAME}_EXPORTED_TARGETS}
  ${catkin_EXPORTED_TARGETS}
)

target_link_libraries(${PROJECT_NAME}_node
  ${catkin_LIBRARIES}
  ${CASADI_LIBRARY}       # <- libcasadi.so
)

################################################################################
# Install
################################################################################
install(DIRECTORY launch
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)

install(TARGETS ${PROJECT_NAME}_node
  RUNTIME DESTINATION ${CATKIN_GLOBAL_BIN_DESTINATION}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CATKIN
