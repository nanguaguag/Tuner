cmake_minimum_required(VERSION 3.22)

project(pitchfinder)

include(FetchContent)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the build type" FORCE)

    # Include "None" as option to disable any additional (optimization) flags,
    # relying on just CMAKE_C_FLAGS and CMAKE_CXX_FLAGS (which are empty by
    # default). These strings are presented in cmake-gui.
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        "None" "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

option(PITCHFINDER_WITH_TESTS "Compile tests" ON)
option(PITCHFINDER_WITH_PYTHON_BINDINGS "Compile python bindings" ON)
option(PITCHFINDER_WITH_OBOE "Compile with oboe backend" OFF)

# might help for reproducible builds
add_link_options("LINKER:--build-id=none")
#add_compile_options("-no-canonical-prefixes") # seems to be added anyway
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options("-Wa,-fdebug-compilation-dir=.")
endif()
add_compile_options("-Werror=date-time")
# the following could also be used, but the other options should be enough
#add_compile_options("-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=.")

set(PITCHFINDER_LIBS "")
set(PITCHFINDER_DEFINITIONS "")
set(CPPFILES 
  src/accurate_spectrum_peak_frequency.cpp
  src/acoustic_weighting.cpp
  src/autocorrelation.cpp
  src/autocorrelation_based_frequency.cpp
  src/chunk_generator.cpp
  src/harmonic_finder.cpp
  src/harmonic_predictor.cpp
  src/harmonics_energy.cpp
  src/harmonics_statistics.cpp
  src/maximum_of_polynomial_fit.cpp
  src/pitch_finder.cpp
  src/result_queue.cpp
  src/updatable_statistics.cpp
  src/windowing.cpp
  src/wave_reader.cpp
)

if (PITCHFINDER_WITH_OBOE)
  # Find the Oboe package
  find_package (oboe REQUIRED CONFIG)
  set(PITCHFINDER_DEFINITIONS ${PITCHFINDER_DEFINITIONS} -DPITCHFINDER_HAS_JNI)
  set(CPPFILES ${CPPFILES}
    src/oboe_source.cpp
    src/jnibridge.cpp
  )
  set(PITCHFINDER_LIBS ${PITCHFINDER_LIBS}
    oboe::oboe
    android
    log
  )
endif()

# use the x to avoid conflicts with python lib
add_library(pitchfindercxx SHARED
  ${CPPFILES}
)
add_library(pitchfinder::pitchfinder ALIAS pitchfindercxx)

set_target_properties(pitchfindercxx PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_include_directories(pitchfindercxx PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_compile_features(pitchfindercxx PUBLIC cxx_std_23)
target_compile_definitions(pitchfindercxx PUBLIC ${PITCHFINDER_DEFINITIONS})
target_link_libraries(pitchfindercxx ${PITCHFINDER_LIBS})

include(GNUInstallDirs)
install(
  TARGETS pitchfindercxx
  EXPORT pitchfinder-targets
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )
install(
  DIRECTORY "${PROJECT_SOURCE_DIR}/include/"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT pitchfinder-targets
 DESTINATION cmake/pitchfinder
 NAMESPACE pitchfinder::
 )
export(TARGETS pitchfindercxx
  NAMESPACE pitchfinder::
  FILE "${PROJECT_BINARY_DIR}/pitchfinder-config.cmake"
)

if (PITCHFINDER_WITH_PYTHON_BINDINGS)
  find_package(Python COMPONENTS Interpreter Development)

  mark_as_advanced(NB_TEST NB_TEST_CUDA NB_TEST_FREE_THREADED
    NB_TEST_SANITIZERS_ASAN NB_TEST_SANITIZERS_TSAN NB_TEST_SANITIZERS_UBSAN
    NB_TEST_SHARED_BUILD NB_TEST_STABLE_ABI NB_USE_SUBMODULE_DEPS
    NB_CREATE_INSTALL_RULES
  )
  mark_as_advanced(FETCHCONTENT_UPDATES_DISCONNECTED_NANOBIND)
  mark_as_advanced(FETCHCONTENT_SOURCE_DIR_NANOBIND)

  FetchContent_Declare(
    nanobind
    GIT_REPOSITORY https://github.com/wjakob/nanobind.git
    GIT_TAG v2.12.0
  )
  FetchContent_MakeAvailable(nanobind)
  
  nanobind_add_module(pitchfinder
    NB_STATIC STABLE_ABI LTO
    python_wrappers/py_main.cpp
  )

  target_link_libraries(pitchfinder PRIVATE pitchfindercxx Python::Python)

  install(TARGETS pitchfinder
  COMPONENT python
  LIBRARY DESTINATION "lib/python${Python_VERSION_MAJOR}.${Python_VERSION_MINOR}/site-packages"
)
endif()

if (PITCHFINDER_WITH_TESTS)
  mark_as_advanced(FETCHCONTENT_UPDATES_DISCONNECTED_GOOGLETEST)
  mark_as_advanced(FETCHCONTENT_SOURCE_DIR_GOOGLETEST)
  set(BUILD_GMOCK  OFF CACHE BOOL "Builds the googlemock subproject" FORCE)
  mark_as_advanced(BUILD_GMOCK)
  set(GTEST_HAS_ABSL OFF CACHE BOOL "Use Abseil and RE2." FORCE)
  mark_as_advanced(GTEST_HAS_ABSL)
  set(INSTALL_GTEST OFF CACHE BOOL "Enable installation of googletest." FORCE)
  mark_as_advanced(INSTALL_GTEST)
  
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
    
  enable_testing()

  add_executable(tests
    tests/test.cpp
    tests/acoustic_weighting_test.cpp
    tests/accurate_spectrum_peak_frequency_test.cpp
    tests/autocorrelation_based_frequency_test.cpp
    tests/autocorrelation_test.cpp
    tests/circular_buffer_test.cpp
    tests/chunk_generator_test.cpp
    tests/harmonic_finder_test.cpp
    tests/harmonic_predictor_test.cpp
    tests/harmonics_statistics_test.cpp
    tests/maximum_of_polynomial_fit_test.cpp
    tests/minmax_test.cpp
    tests/result_queue_test.cpp
    tests/updatable_statistics_test.cpp
    tests/wave_reader_test.cpp
    tests/windowing_test.cpp
  )    
  target_link_libraries(tests
    GTest::gtest_main
    pitchfindercxx
  )

  # file needed for tests
  file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sinewave.wav
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

  include(GoogleTest)
  gtest_discover_tests(tests)

endif()
