cmake_minimum_required(VERSION 3.22)
project(QuranSourceAdhan VERSION 0.1.0 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(QSA_BUILD_CPP "Build the C++ wrapper tests and install its header" ON)
option(QSA_BUILD_OBJC "Build the Apple Objective-C wrapper" ${APPLE})
find_program(QSA_CARGO cargo REQUIRED)
set(QSA_CARGO_TARGET "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(QSA_NATIVE_DIR "${QSA_CARGO_TARGET}/release")
set(QSA_LIBRARY "${CMAKE_SHARED_LIBRARY_PREFIX}quransource_adhan_native${CMAKE_SHARED_LIBRARY_SUFFIX}")
set(QSA_NATIVE_OUTPUTS "${QSA_NATIVE_DIR}/${QSA_LIBRARY}")
if(WIN32)
    if(MSVC)
        set(QSA_IMPLIB "quransource_adhan_native.dll.lib")
    else()
        set(QSA_IMPLIB "libquransource_adhan_native.dll.a")
    endif()
    list(APPEND QSA_NATIVE_OUTPUTS "${QSA_NATIVE_DIR}/${QSA_IMPLIB}")
endif()

file(GLOB_RECURSE QSA_RUST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.rs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../rust/src/*.rs"
)
add_custom_command(OUTPUT ${QSA_NATIVE_OUTPUTS}
    COMMAND "${QSA_CARGO}" build --release --locked --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/Cargo.toml"
            --target-dir "${QSA_CARGO_TARGET}"
    DEPENDS ${QSA_RUST_SOURCES} Cargo.toml Cargo.lock build.rs ../rust/Cargo.toml ../rust/README.md
            ../rust/build.rs ../rust/engine/solar.c ../rust/engine/include/qsa_solar.h
    VERBATIM
)
add_custom_target(qsa_native_build ALL DEPENDS ${QSA_NATIVE_OUTPUTS})
add_library(qsa_native SHARED IMPORTED GLOBAL)
add_library(QuranSourceAdhan::c ALIAS qsa_native)
set_target_properties(qsa_native PROPERTIES
    IMPORTED_LOCATION "${QSA_NATIVE_DIR}/${QSA_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
if(APPLE)
    set(QSA_INSTALL_NAME "@rpath/${QSA_LIBRARY}")
    set_target_properties(qsa_native PROPERTIES IMPORTED_SONAME "${QSA_INSTALL_NAME}")
elseif(UNIX)
    set_target_properties(qsa_native PROPERTIES IMPORTED_SONAME "${QSA_LIBRARY}")
endif()
add_dependencies(qsa_native qsa_native_build)

set(QSA_RUNTIME_DESTINATION "${CMAKE_INSTALL_LIBDIR}")
if(WIN32)
    set(QSA_RUNTIME_DESTINATION "${CMAKE_INSTALL_BINDIR}")
    set_target_properties(qsa_native PROPERTIES IMPORTED_IMPLIB "${QSA_NATIVE_DIR}/${QSA_IMPLIB}")
    install(FILES "${QSA_NATIVE_DIR}/${QSA_IMPLIB}" DESTINATION "${CMAKE_INSTALL_LIBDIR}")
endif()

if(BUILD_TESTING)
    add_executable(qsa_c_test tests/test_adhan.c)
    target_compile_features(qsa_c_test PRIVATE c_std_11)
    target_link_libraries(qsa_c_test PRIVATE QuranSourceAdhan::c)
    add_test(NAME adhan-c COMMAND qsa_c_test "${CMAKE_CURRENT_SOURCE_DIR}/../test-fixtures/solar-reference.csv")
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
install(FILES "${QSA_NATIVE_DIR}/${QSA_LIBRARY}" DESTINATION "${QSA_RUNTIME_DESTINATION}")
install(FILES include/quransource_adhan.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/QuranSourceAdhan")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/QuranSourceAdhanConfigVersion.cmake"
        DESTINATION "${QSA_CONFIG_DIR}")
