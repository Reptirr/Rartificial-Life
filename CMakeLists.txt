cmake_minimum_required(VERSION 4.3)
project(Rartificial_Life)

set(CMAKE_CXX_STANDARD 23)

# что бы поведение было как с GCC
add_compile_definitions(_GLIBCXX_ASSERTIONS)

# Автоматическая обработка Qt-специфичных файлов
set(CMAKE_AUTOMOC ON)   # moc: для Q_OBJECT, сигналов и слотов
set(CMAKE_AUTORCC ON)   # rcc: для .qrc ресурсов

find_package(Qt6 REQUIRED Core Gui Widgets OpenGLWidgets Concurrent Charts)
# box2d
include(FetchContent)

set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_DOCS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# баг в обработке столкновений с mingw
set(BOX2D_DISABLE_SIMD ON CACHE BOOL "" FORCE)
set(BOX2D_AVX2 OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        box2d
        GIT_REPOSITORY https://github.com/erincatto/box2d.git
        GIT_TAG v3.2.0
)
FetchContent_Declare(
        unordered_dense
        GIT_REPOSITORY https://github.com/martinus/unordered_dense.git
        GIT_TAG v5.3.3
)
FetchContent_MakeAvailable(box2d unordered_dense)

add_executable(Rartificial_Life
        main.cpp
        Core/Brain/Components/include/Neuron.h
        Core/Brain/Components/include/Axon.h
        Core/Brain/Components/include/Synaps.h
        Core/Brain/Components/include/Dendrite.h
        Core/Brain/Managers/include/Executor.h
        Core/Brain/Managers/include/Executable.h
        Core/Brain/Managers/include/Storage.h
        Core/Brain/Utils/include/UUIDGenerator.h
        Core/Brain/Managers/include/Command.h
        Core/Brain/Managers/src/Executor.cpp
        Core/Brain/Managers/include/Brain.h
        Core/Brain/Components/include/BrainComponent.h
        my_assert.h
        Core/Brain/Managers/include/Controller.h
        Core/Brain/Managers/src/Controller.cpp
        Core/Brain/Managers/include/BrainMap.h
        Core/Brain/Model/include/ComponentTypes.h
        Core/Brain/Managers/src/BrainMap.cpp
        Core/Brain/Utils/include/BrainPoint.h
        Core/Brain/Managers/include/BrainAnalyzer.h
        BrainUI/Managers/include/BrainView.h
        BrainUI/Components/include/NeuronItem.h
        BrainUI/Components/include/UIConfig.h
        BrainUI/Components/include/SynapsItem.h
        BrainUI/Components/include/AxonItem.h
        BrainUI/Components/include/DendriteItem.h
        BrainUI/Components/include/UIComponent.h
        BrainUI/Managers/include/UIController.h
        BrainUI/Managers/include/UIStorage.h
        BrainUI/Components/include/UIDatas.h
        BrainUI/Utils/include/SceneUtils.h
        BrainUI/Managers/include/UIMapper.h
        Core/Brain/Managers/include/DataCollector.h
        Core/Brain/Utils/include/typedefs.h
        BrainUI/Managers/include/UIBatcher.h
        GeneralUI/Main/include/MainWindow.h
        Core/Brain/Model/include/NeuronType.h
        Core/Brain/Managers/src/Storage.cpp
        Core/Agent/include/Agent.h
        Core/Brain/Managers/include/SubMap.h
        Core/Brain/Model/include/Genome.h
        BrainUI/Components/include/ProteinItem.h
        Core/Brain/Model/include/Gen.h
        Core/World/Managers/include/WorldStorage.h
        Core/World/Components/include/WorldObject.h
        Core/World/Components/include/AgentBody.h
        Core/World/Managers/include/WorldController.h
        Core/World/Components/include/WorldEntity.h
        Core/World/Managers/include/World.h
        Core/World/Managers/src/WorldController.cpp
        Core/World/Managers/include/SenseGetter.h
        Core/World/Managers/src/SenseGetter.cpp
        Core/Simulation/Managers/include/Simulation.h
        Core/Simulation/Model/include/Model.h
        BrainUI/Utils/include/SizeUtils.h
        WorldUI/Managers/include/WorldView.h
        WorldUI/Model/include/WorldUIDatas.h
        WorldUI/Managers/include/WorldUIMapper.h
        Core/World/Model/include/EntityKind.h
        WorldUI/Managers/include/WorldUIBatcher.h
        WorldUI/Managers/include/WorldUIStorage.h
        WorldUI/Components/include/WorldObjectItem.h
        WorldUI/Model/include/WorldUIConfig.h
        WorldUI/Managers/include/WorldUIController.h
        Core/World/Managers/include/WorldDataCollector.h
        WorldUI/Components/include/AgentBodyItem.h
        WorldUI/Components/include/AgentBodyItem.h
        WorldUI/Utils/include/DrawUtils.h
        Core/Agent/include/AgentConfig.h
        Core/World/Model/include/AgentBodyConfig.h
        Core/Simulation/Managers/include/SimulationController.h
        Core/Simulation/Managers/include/SimulationStorage.h
        Core/Agent/src/Agent.cpp
        Core/Simulation/Utils/include/GenomeRandomizer.h
        RandomGenerator.h
        Core/World/Managers/include/WorldExecutor.h
        Core/World/Managers/src/WorldExecutor.cpp
        Core/World/Components/include/Food.h
        Core/World/Managers/src/WorldStorage.cpp
        WorldUI/Components/include/FoodItem.h
        Core/Brain/Managers/src/SubMap.cpp
        Core/Simulation/Managers/src/SimulationController.cpp
        GeneralUI/Left/include/AgentTabs.h
        WorldUI/Managers/src/WorldUIController.cpp
        Core/Simulation/Model/include/Experiment.h
        Experiments/include/MainExperiment.h
        Core/World/Managers/src/World.cpp
        Experiments/src/MainExperiment.cpp
        GeneralUI/Main/include/ControlPanel.h
        GeneralUI/Managers/include/ActionManager.h
        GeneralUI/Main/include/StatusBar.h
        GeneralUI/Managers/include/ProcessMonitor.h
        Uuid.h
        Core/Simulation/Managers/include/SimulationRunner.h
        Core/Simulation/Managers/src/SimulationRunner.cpp
        GeneralUI/Left/include/StackedWidget.h
        GeneralUI/Model/include/AppStyle.h
        GeneralUI/Left/include/StackedToolBar.h
        Core/World/Components/src/AgentBody.cpp
        my_unordered_map.h
        GeneralUI/Statistics/include/StatisticsWidget.h
        GeneralUI/Statistics/include/StatisticsChart.h
        GeneralUI/Statistics/include/ChartType.h
        GeneralUI/Statistics/include/StatisticsChartView.h
        Core/World/Components/include/RedCircle.h
        Core/Simulation/Model/src/Experiment.cpp
        Experiments/include/GenomeExperiment.h
        Core/Brain/Model/include/Protein.h
        Tools/include/GenomeUtils.h
        Tools/src/GenomeUtils.cpp
        GeneralUI/Managers/src/ActionManager.cpp
        Core/Simulation/Model/include/ExperimentVar.h
        GeneralUI/Main/include/PreSim.h
        Experiments/include/ExperimentModel.h
        Tools/include/PreConfigUtils.h
        Experiments/src/ExperimentModel.cpp
        Experiments/src/RectExperiment.cpp
        Experiments/include/RectExperiment.h
        GeneralUI/Utils/include/SpinUtils.h
        GeneralUI/Model/include/PreConfig.h
        Tools/include/FileUtils.h
        Experiments/include/ZoneExperiment.h
        Core/Brain/Components/src/Synaps.cpp
        Experiments/include/FitnesExperiment.h
        Experiments/src/FitnesExperiment.cpp
)

target_link_libraries(Rartificial_Life PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::OpenGLWidgets
        Qt6::Concurrent
        Qt6::Charts
        box2d
        unordered_dense
)

if(WIN32)
    target_link_libraries(Rartificial_Life PRIVATE psapi pdh dxgi)
endif()

if(MINGW)
    target_link_options(Rartificial_Life PRIVATE
            -static-libgcc
            -static-libstdc++
    )
endif()

# terminate funcs
target_link_libraries(Rartificial_Life PRIVATE stdc++exp)
target_link_options(Rartificial_Life PRIVATE -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va)


# assets
qt_add_resources(Rartificial_Life "rl_icons"
        PREFIX "/icons"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icons"
        FILES
        "Assets/icons/brain.svg"
        "Assets/icons/statistics.svg"
)


target_include_directories(Rartificial_Life PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${box2d_SOURCE_DIR}/include

        Core/Brain/Components/include
        Core/Brain/Managers/include
        Core/Brain/Model/include
        Core/Brain/Utils/include

        Core/Agent/include

        Core/World/Components/include
        Core/World/Managers/include
        Core/World/Model/include

        Core/Simulation/Managers/include
        Core/Simulation/Model/include
        Core/Simulation/Utils/include

        BrainUI/Managers/include
        BrainUI/Components/include
        BrainUI/Utils/include

        WorldUI/Components/include
        WorldUI/Managers/include
        WorldUI/Model/include
        WorldUI/Utils/include

        GeneralUI/Main/include
        GeneralUI/Left/include
        GeneralUI/Statistics/include
        GeneralUI/Model/include
        GeneralUI/Managers/include
        GeneralUI/Utils/include

        Experiments/include

        Tools/include
)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    include(GNUInstallDirs)

    set_target_properties(Rartificial_Life PROPERTIES
            WIN32_EXECUTABLE ON
            MACOSX_BUNDLE ON
    )

    install(TARGETS Rartificial_Life
            BUNDLE  DESTINATION .
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    qt_generate_deploy_app_script(
            TARGET Rartificial_Life
            OUTPUT_SCRIPT deploy_script
            NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${deploy_script})

    if(MINGW)
        get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        install(FILES "${MINGW_BIN_DIR}/libwinpthread-1.dll"
                DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    set(DIST_DIR "${CMAKE_BINARY_DIR}/dist")
    add_custom_target(dist
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${DIST_DIR}"
            COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}"
            --prefix "${DIST_DIR}" --config Release
            DEPENDS Rartificial_Life
            COMMENT "Creating distributable in ${DIST_DIR}"
            VERBATIM
    )
endif()

target_compile_definitions(Rartificial_Life PRIVATE
#    BRAIN_DEBUG
#    SIM_DEBUG
)