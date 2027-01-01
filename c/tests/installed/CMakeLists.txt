cmake_minimum_required(VERSION 3.22)
project(QuranSourceAdhanInstalledTests LANGUAGES C)

enable_testing()
option(QSA_TEST_CPP "Test the installed C++ package" ON)
option(QSA_TEST_OBJC "Test the installed Foundation package" ${APPLE})

set(components c)
if(QSA_TEST_CPP)
    enable_language(CXX)
    list(APPEND components cpp)
endif()
if(QSA_TEST_OBJC)
    enable_language(OBJC)
    list(APPEND components objc)
endif()
find_package(QuranSourceAdhan CONFIG REQUIRED COMPONENTS ${components})

get_filename_component(repository "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(fixtures "${repository}/test-fixtures")

# Run the public API suites against the headers and binaries from the install prefix.
add_executable(installed_c ../test_adhan.c)
target_compile_features(installed_c PRIVATE c_std_11)
target_link_libraries(installed_c PRIVATE QuranSourceAdhan::c)
if(UNIX AND NOT APPLE)
    target_link_libraries(installed_c PRIVATE m)
endif()

if(QSA_TEST_CPP)
    add_executable(installed_cpp "${repository}/cpp/tests/test_adhan.cpp")
    target_link_libraries(installed_cpp PRIVATE QuranSourceAdhan::cpp)
endif()

if(QSA_TEST_OBJC)
    add_executable(installed_objc "${repository}/objective-c/tests/test_adhan.m")
    target_compile_options(installed_objc PRIVATE -fobjc-arc)
    target_link_libraries(installed_objc PRIVATE QuranSourceAdhan::objc)
endif()

foreach(component IN LISTS components)
    add_test(NAME installed_${component} COMMAND installed_${component} "${fixtures}")
    set_tests_properties(installed_${component} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:QuranSourceAdhan::c>")
endforeach()
