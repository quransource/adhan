cmake_minimum_required(VERSION 3.22)
project(QuranSourceAdhan VERSION 0.1.12 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(QSA_BUILD_CPP "Build the C++ wrapper tests and install its header" ON)
option(QSA_BUILD_OBJC "Build the Apple Objective-C wrapper" ${APPLE})

# The solar kernel is also shipped as C source in the Rust crate and compiled by SwiftPM.
set(QSA_SOLAR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../rust/engine")
add_library(qsa_native SHARED
    src/astronomy.c
    src/civil.c
    src/prayer.c
    src/schedule.c
    src/time_zone/zone.c
    "${QSA_SOLAR_DIR}/solar.c"
    "${QSA_SOLAR_DIR}/sky.c"
    "${QSA_SOLAR_DIR}/astronomy/astronomy.c"
)
add_library(QuranSourceAdhan::c ALIAS qsa_native)
target_include_directories(qsa_native
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${QSA_SOLAR_DIR}/include"
)
target_compile_definitions(qsa_native PRIVATE QSA_BUILD_SHARED)
set_target_properties(qsa_native PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
    C_VISIBILITY_PRESET hidden
    OUTPUT_NAME quransource_adhan_native
)
if(MSVC)
    set_source_files_properties("${QSA_SOLAR_DIR}/astronomy/astronomy.c" PROPERTIES COMPILE_OPTIONS "/w")
    target_compile_options(qsa_native PRIVATE /W4)
else()
    set_source_files_properties("${QSA_SOLAR_DIR}/astronomy/astronomy.c" PROPERTIES COMPILE_OPTIONS "-w")
    target_compile_options(qsa_native PRIVATE -Wall -Wextra -Wpedantic -Wstrict-prototypes)
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(qsa_native PRIVATE m)
endif()

set(QSA_LIBRARY "${CMAKE_SHARED_LIBRARY_PREFIX}quransource_adhan_native${CMAKE_SHARED_LIBRARY_SUFFIX}")
set(QSA_RUNTIME_DESTINATION "${CMAKE_INSTALL_LIBDIR}")
set(QSA_NATIVE_DIR "$<TARGET_FILE_DIR:qsa_native>")
if(WIN32)
    set_target_properties(qsa_native PROPERTIES PREFIX "")
    set(QSA_LIBRARY "quransource_adhan_native${CMAKE_SHARED_LIBRARY_SUFFIX}")
    set(QSA_RUNTIME_DESTINATION "${CMAKE_INSTALL_BINDIR}")
    set(QSA_IMPLIB "${CMAKE_IMPORT_LIBRARY_PREFIX}quransource_adhan_native${CMAKE_IMPORT_LIBRARY_SUFFIX}")
endif()
if(APPLE)
    set(QSA_INSTALL_NAME "@rpath/${QSA_LIBRARY}")
endif()

if(BUILD_TESTING)
    add_executable(qsa_c_test tests/test_adhan.c)
    target_compile_features(qsa_c_test PRIVATE c_std_11)
    target_link_libraries(qsa_c_test PRIVATE QuranSourceAdhan::c)
    if(UNIX AND NOT APPLE)
        target_link_libraries(qsa_c_test PRIVATE m)
    endif()
    add_test(NAME adhan-c COMMAND qsa_c_test "${CMAKE_CURRENT_SOURCE_DIR}/../test-fixtures")
    set_tests_properties(adhan-c PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QSA_NATIVE_DIR}")
endif()
if(QSA_BUILD_CPP)
    enable_language(CXX)
    add_subdirectory(../cpp cpp)
endif()
if(QSA_BUILD_OBJC)
    if(NOT APPLE)
        message(FATAL_ERROR "The Objective-C wrapper requires an Apple SDK")
    endif()
    enable_language(OBJC)
    add_subdirectory(../objective-c objective-c)
endif()

set(QSA_CONFIG_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/QuranSourceAdhan")
configure_package_config_file(cmake/QuranSourceAdhanConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfig.cmake"
    INSTALL_DESTINATION "${QSA_CONFIG_DIR}"
    PATH_VARS CMAKE_INSTALL_LIBDIR CMAKE_INSTALL_INCLUDEDIR QSA_RUNTIME_DESTINATION
)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfigVersion.cmake"
    COMPATIBILITY ExactVersion)
install(TARGETS qsa_native
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${QSA_RUNTIME_DESTINATION}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES include/quransource_adhan.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/QuranSourceAdhan")
install(FILES "${QSA_SOLAR_DIR}/astronomy/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/QuranSourceAdhan"
        RENAME AstronomyEngine-LICENSE)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfigVersion.cmake"
        DESTINATION "${QSA_CONFIG_DIR}")
