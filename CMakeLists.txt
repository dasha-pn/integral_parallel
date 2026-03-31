cmake_minimum_required(VERSION 3.15)


#! Check every comment after the "#!"

#! CHANGE YOUR PROJECT NAME
#  It is used as your project's main executable name. 
set(PROJECT_NAME integrate_parallel)
project(${PROJECT_NAME} C CXX) # project(${PROJECT_NAME} C CXX ASM)

set(CMAKE_CXX_STANDARD 20)

##########################################################
# User configurable options of the template
##########################################################
# Note: symbols like WARNINGS_AS_ERRORS in configuration are intentionally variables
# and not CMake options --using options creates too many problems for students.

#! It is a good practice to set "WARNINGS_AS_ERRORS" ON,
#  but sometimes it creates too much trouble, so default is OFF.
set(WARNINGS_AS_ERRORS OFF)

#! Always use PVS Studio while developing.
set(ENABLE_PVS_STUDIO OFF)

#! Select appropriate sanitizers.
#  Definitely enable sanitizers while developing.
#  Disable it for the production builds and before submitting for grading.
#  Only one of the Memory (MSAN), Address (ASAN), or Thread (TSan)
#  sanitizers is applicable at the time -- the first defined.

#! UndefinedBehaviorSanitizer (UBSan).
#  Info: https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html
set(ENABLE_UBSan OFF)
#! AddressSanitizer -- detects use after free or after scope exit,
#  memory overflows and leaks.
#  Info: https://github.com/google/sanitizers/wiki/AddressSanitizer
set(ENABLE_ASAN OFF)
#! ThreadSanitizer -- detects data races.
#  Info: https://clang.llvm.org/docs/ThreadSanitizer.html
set(ENABLE_TSan OFF)
#! MemorySanitizer -- detects uninitialized memory reads
#  Info: https://github.com/google/sanitizers/wiki/MemorySanitizer
set(ENABLE_MSAN OFF)

#! By default -- build release version if not specified otherwise.
if (NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif ()

# Warnings as errors should be imported here -- do not move this line
include(cmake/CompilerWarnings.cmake)

##########################################################
# Project files, packages, libraries and so on
##########################################################

#! Project main executable source compilation
add_executable(integrate_parallel src/integrate_parallel.cpp
				src/functions.cpp
				src/config_parser.cpp)

add_executable(integrate_parallel_mutex src/integrate_parallel.cpp
				src/functions.cpp
				src/config_parser.cpp)
target_compile_definitions(integrate_parallel_mutex PRIVATE SYNC_MUTEX)

add_executable(integrate_parallel_atomic src/integrate_parallel.cpp
				src/functions.cpp
				src/config_parser.cpp)
target_compile_definitions(integrate_parallel_atomic PRIVATE SYNC_ATOMIC)

find_package(Boost REQUIRED COMPONENTS program_options system CONFIG)
find_package(Threads REQUIRED)

set(ALL_TARGETS integrate_parallel integrate_parallel_mutex integrate_parallel_atomic)

# Apply to all targets
foreach(target ${ALL_TARGETS})
	target_include_directories(${target} PRIVATE include/)
	target_include_directories(${target} PRIVATE ${Boost_INCLUDE_DIR})
	target_link_libraries(${target} Boost::program_options Boost::system)
	target_link_libraries(${target} Threads::Threads)
	INSTALL(PROGRAMS
		$<TARGET_FILE:${target}> # ${CMAKE_CURRENT_BINARY_DIR}/${target}
		DESTINATION bin)
endforeach()


##########################################################
# Fixed CMakeLists.txt part
##########################################################

# Include CMake setup
include(cmake/main-config.cmake)
