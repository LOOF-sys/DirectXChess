cmake_minimum_required(VERSION 3.20)
project(DirectXChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Qt 5 (Widgets + Svg). Point CMAKE_PREFIX_PATH at your Qt install, use the
# vcpkg toolchain file, or let the fallback below find a vcpkg tree.
# ---------------------------------------------------------------------------
set(DXCHESS_QT_PREFIX "" CACHE PATH "Optional Qt 5 prefix (folder containing lib/cmake/Qt5)")
if(DXCHESS_QT_PREFIX)
    list(APPEND CMAKE_PREFIX_PATH "${DXCHESS_QT_PREFIX}")
endif()
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE OR NOT CMAKE_TOOLCHAIN_FILE MATCHES "vcpkg")
    foreach(_vcpkg_root "$ENV{VCPKG_ROOT}" "C:/vcpkg")
        if(_vcpkg_root AND EXISTS "${_vcpkg_root}/installed/x64-windows/share/cmake/Qt5")
            list(APPEND CMAKE_PREFIX_PATH "${_vcpkg_root}/installed/x64-windows")
            break()
        endif()
    endforeach()
endif()

find_package(Qt5 5.14 REQUIRED COMPONENTS Core Gui Widgets Svg)

set(CMAKE_AUTOMOC ON)

set(DIRECTXCHESS_SOURCES
    src/analysis/AccuracyModel.cpp
    src/analysis/AnalysisPlanner.cpp
    src/analysis/AnalysisRunner.cpp
    src/analysis/ChesskitBoard.cpp
    src/analysis/GameReview.cpp
    src/analysis/MoveExplanation.cpp
    src/analysis/MoveQuality.cpp
    src/analysis/PvNotation.cpp
    src/analysis/Variations.cpp
    src/app/ChessApp.cpp
    src/app/MessageHandling.cpp
    src/app/Modes.cpp
    src/app/Resources.cpp
    src/app/ViewModel.cpp
    src/audio/CachedDirectSound.cpp
    src/engine/EngineLifecycle.cpp
    src/engine/EngineMoves.cpp
    src/engine/EngineSettings.cpp
    src/engine/EngineStartup.cpp
    src/engine/HumanMove.cpp
    src/engine/StockfishEngine.cpp
    src/engine/UciDiscovery.cpp
    src/export/BrilliantPathway.cpp
    src/export/ExportCommon.cpp
    src/export/ExportFrames.cpp
    src/export/FramePainter.cpp
    src/export/FramePipeline.cpp
    src/export/GifImport.cpp
    src/export/GifWriter.cpp
    src/export/Mp4Writer.cpp
    src/game/CustomBoard.cpp
    src/game/GameClock.cpp
    src/game/GameState.cpp
    src/game/History.cpp
    src/game/MoveGen.cpp
    src/game/Notation.cpp
    src/game/OpeningBook.cpp
    src/gui/AnalysisPanel.cpp
    src/gui/AnalysisPanel.h
    src/gui/BoardView.cpp
    src/gui/BoardView.h
    src/gui/MainWindow.cpp
    src/gui/MainWindow.h
    src/gui/Paint.cpp
    src/gui/PieceSet.cpp
    src/gui/PieceSet.h
    src/gui/PuzzlePanel.cpp
    src/gui/PuzzlePanel.h
    src/gui/Theme.cpp
    src/gui/Theme.h
    src/gui/UiControls.cpp
    src/gui/UiControls.h
    src/input/BoardEditor.cpp
    src/input/MouseInput.cpp
    src/input/PromotionPremove.cpp
    src/main.cpp
    src/pgn/AnalysisResume.cpp
    src/pgn/Pgn.cpp
    src/pgn/PgnLoad.cpp
    src/pgn/PlayerNames.cpp
    src/puzzles/GameSimulator.cpp
    src/puzzles/HumanModel.cpp
    src/puzzles/PuzzleEngine.cpp
    src/puzzles/PuzzleFinder.cpp
    src/puzzles/PuzzleGenerator.cpp
    src/puzzles/PuzzleMode.cpp
    src/puzzles/PuzzlePosition.cpp
    src/puzzles/PuzzleRating.cpp
    src/puzzles/PuzzleStore.cpp
    src/puzzles/PuzzleThemes.cpp
    src/remote/RemotePlay.cpp
    src/render/Animation.cpp
    src/settings/Settings.cpp
    src/ui/Controls.cpp
    src/ui/CustomOptions.cpp
    src/ui/OptionsPopups.cpp
    src/util/DebugLog.cpp
    src/util/Util.cpp
    src/variants/Checkers.cpp
    src/variants/Fog.cpp
)

add_executable(DirectXChess WIN32 ${DIRECTXCHESS_SOURCES})

target_include_directories(DirectXChess PRIVATE src)

# Windows/D2D/Qt/STL headers are large; share them across all translation units.
target_precompile_headers(DirectXChess PRIVATE src/Common.h)

target_compile_definitions(DirectXChess PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    # Qt's signals/slots/emit macros collide with ordinary identifiers in the
    # engine code; GUI code uses Q_SIGNALS / Q_SLOTS / Q_EMIT instead.
    QT_NO_KEYWORDS
    QT_DISABLE_DEPRECATED_BEFORE=0x050F00
)

if(MSVC)
    # /utf-8 keeps non-ASCII literals portable across system code pages.
    # /MP parallelises the build. /Zc:__cplusplus lets Qt see the real standard.
    target_compile_options(DirectXChess PRIVATE /utf-8 /MP /Zc:__cplusplus /permissive-)
endif()

target_link_libraries(DirectXChess PRIVATE
    Qt5::Widgets
    Qt5::Svg
    windowscodecs
    Comdlg32
    Winmm
    dsound
    dxguid
    Ws2_32
    Ole32
    Uxtheme
    Dwmapi
    mfplat
    mfreadwrite
    mfuuid
    Evr
)

# ---------------------------------------------------------------------------
# Runtime deployment: copy Qt DLLs (and their dependencies), the plugins Qt
# needs, and the asset folder next to the executable so the build output runs
# directly from the build directory.
# ---------------------------------------------------------------------------
get_target_property(_qt_core_location Qt5::Core IMPORTED_LOCATION_RELEASE)
if(NOT _qt_core_location)
    get_target_property(_qt_core_location Qt5::Core LOCATION)
endif()
get_filename_component(_qt_bin_dir "${_qt_core_location}" DIRECTORY)
get_filename_component(_qt_prefix "${_qt_bin_dir}" DIRECTORY)
set(_qt_plugin_dir "${_qt_prefix}/plugins")
if(NOT EXISTS "${_qt_plugin_dir}")
    set(_qt_plugin_dir "${Qt5_DIR}/../../../plugins")
endif()

add_custom_command(TARGET DirectXChess POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -DEXE=$<TARGET_FILE:DirectXChess>
        -DQT_BIN_DIR=${_qt_bin_dir}
        -DQT_DEBUG_BIN_DIR=${_qt_prefix}/debug/bin
        -DQT_PLUGIN_DIR=${_qt_plugin_dir}
        -DQT_DEBUG_PLUGIN_DIR=${_qt_prefix}/debug/plugins
        -DCONFIG=$<CONFIG>
        -DASSET_DIR=${CMAKE_SOURCE_DIR}/assets
        -P ${CMAKE_SOURCE_DIR}/cmake/DeployRuntime.cmake
    VERBATIM)
