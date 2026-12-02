cmake_minimum_required(VERSION 3.12)
project(GameProject_LR5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Исходники в UTF-8: без этого флага MSVC читает русские строки в кодировке 1251.
if(MSVC)
    add_compile_options(/utf-8 /EHsc)
endif()

include_directories(
    01_Core 02_Units 03_Terrain 04_NeutralObjects
    05_LR4/Legacy_LR3/Buildings 05_LR4/Legacy_LR3/Systems 05_LR4/Legacy_LR3/Commands
    05_LR4/Legacy_LR3/Facade 05_LR4/Legacy_LR3/Handlers
    05_LR4/Logging 09_LR5_Serialization/Memento 09_LR5_Serialization/Storage
    09_LR5_Serialization/Commands 10_LR6_GameSession
)

set(COMMON_SOURCES
    01_Core/Base.cpp 01_Core/GameController.cpp 05_LR4/Logging/Logger.cpp
    02_Units/Unit.cpp 02_Units/UnitFactory.cpp
    03_Terrain/TerrainMap.cpp 03_Terrain/TerrainProxy.cpp
    04_NeutralObjects/Strategies.cpp
    05_LR4/Legacy_LR3/Buildings/Building.cpp
    05_LR4/Legacy_LR3/Systems/UnitManager.cpp 05_LR4/Legacy_LR3/Systems/ResourceSystem.cpp
    05_LR4/Legacy_LR3/Systems/CombatSystem.cpp 05_LR4/Legacy_LR3/Systems/BuildingManager.cpp
    05_LR4/Legacy_LR3/Systems/GameMediator.cpp
    05_LR4/Legacy_LR3/Commands/Command.cpp
    05_LR4/Legacy_LR3/Facade/GameFacade.cpp
    05_LR4/Legacy_LR3/Handlers/Handler.cpp
    09_LR5_Serialization/Storage/GameSnapshotAdapter.cpp
    09_LR5_Serialization/Storage/GameSaver.cpp
    09_LR5_Serialization/Storage/GameLoader.cpp
    09_LR5_Serialization/Storage/FileValidator.cpp
)

add_executable(GameProject 06_Run/main.cpp 10_LR6_GameSession/State.cpp ${COMMON_SOURCES})
# Единое приложение для предыдущих лабораторных работ и ЛР6.

option(BUILD_TESTING "Собирать автоматизированные сценарии ЛР5" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_executable(lr5_scenarios
        09_LR5_Serialization/Tests/test_scenarios.cpp
        09_LR5_Serialization/Storage/GameSaver.cpp
        09_LR5_Serialization/Storage/GameLoader.cpp
        09_LR5_Serialization/Storage/FileValidator.cpp)
    target_include_directories(lr5_scenarios PRIVATE
        09_LR5_Serialization/Memento 09_LR5_Serialization/Storage)
    add_test(NAME lr5_four_scenarios COMMAND lr5_scenarios)
endif()

# ЛР6: параметризованная игровая сессия, State и Singleton

option(BUILD_LR6_TESTS "Собирать автоматизированные тесты ЛР6" OFF)
if(BUILD_LR6_TESTS)
    enable_testing()
    add_executable(lr6_session_tests
        10_LR6_GameSession/lr6_session_tests.cpp
        10_LR6_GameSession/State.cpp
        ${COMMON_SOURCES})
    add_test(NAME lr6_session_scenarios COMMAND lr6_session_tests)
endif()