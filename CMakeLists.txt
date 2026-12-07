cmake_minimum_required(VERSION 3.16)
project(FoodPantry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

#all additional implementation files must be added here.
add_library(pantry_lib
    src/Distribution.cpp
    src/FoodItem.cpp
    src/InventoryService.cpp
    src/DateUtils.cpp
    src/ConsoleInput.cpp
)
target_include_directories(pantry_lib PUBLIC include)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(
        distribution_tests
        tests/test_distribution.cpp
    )

    target_link_libraries(
        distribution_tests
        PRIVATE pantry_lib GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(distribution_tests)
    
    add_executable(
    inventory_service_tests
    tests/test_InventoryService.cpp
    )

    target_link_libraries(
        inventory_service_tests
        PRIVATE pantry_lib GTest::gtest_main
    )

    gtest_discover_tests(inventory_service_tests)

    add_executable(
        console_input_tests
        tests/test_ConsoleInput.cpp
    )

    target_link_libraries(
        console_input_tests
        PRIVATE pantry_lib GTest::gtest_main
    )

    gtest_discover_tests(console_input_tests)

    add_executable(
        date_utils_tests
        tests/test_DateUtils.cpp
    )

    target_link_libraries(
        date_utils_tests
        PRIVATE pantry_lib GTest::gtest_main
    )

    gtest_discover_tests(date_utils_tests)
    
endif()

find_package(SQLite3 REQUIRED)

if(TARGET SQLite3::SQLite3)
    set(pantry_sqlite_target SQLite3::SQLite3)
else()
    set(pantry_sqlite_target SQLite::SQLite3)
endif()

if(BUILD_TESTING)
    add_executable(
        pantry_database_tests
        tests/test_PantryDatabase.cpp
        src/PantryDatabase.cpp
    )

    target_link_libraries(
        pantry_database_tests
        PRIVATE pantry_lib GTest::gtest_main ${pantry_sqlite_target}
    )

    gtest_discover_tests(pantry_database_tests)
endif()

add_executable(food_pantry src/main.cpp src/PantryDatabase.cpp)
target_link_libraries(food_pantry PRIVATE pantry_lib ${pantry_sqlite_target})

if(BUILD_TESTING)
    add_test(
        NAME pantry_menu_workflow
        COMMAND ${CMAKE_COMMAND}
            "-DAPP=$<TARGET_FILE:food_pantry>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_menu.cmake"
    )
    add_test(
        NAME pantry_low_stock_workflow
        COMMAND ${CMAKE_COMMAND}
            "-DAPP=$<TARGET_FILE:food_pantry>"
            -DLOW_STOCK=ON
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_menu.cmake"
    )
endif()
