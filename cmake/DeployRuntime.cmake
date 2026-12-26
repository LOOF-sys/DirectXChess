# Post-build deployment helper (run with cmake -P).
#
# Copies the Qt DLLs the executable needs (plus their non-system dependencies),
# the Qt plugins used at runtime, a qt.conf pointing at them, and the asset
# folder next to the built executable.
#
# Inputs: EXE, QT_BIN_DIR, QT_DEBUG_BIN_DIR, QT_PLUGIN_DIR, QT_DEBUG_PLUGIN_DIR,
#         CONFIG, ASSET_DIR

cmake_minimum_required(VERSION 3.20)

get_filename_component(EXE_DIR "${EXE}" DIRECTORY)

set(_debug FALSE)
if(CONFIG STREQUAL "Debug" AND EXISTS "${QT_DEBUG_BIN_DIR}")
    set(_debug TRUE)
endif()

if(_debug)
    set(_bin_dirs "${QT_DEBUG_BIN_DIR}" "${QT_BIN_DIR}")
    set(_plugin_dir "${QT_DEBUG_PLUGIN_DIR}")
    set(_suffix "d")
else()
    set(_bin_dirs "${QT_BIN_DIR}")
    set(_plugin_dir "${QT_PLUGIN_DIR}")
    set(_suffix "")
endif()

# Plugins Qt loads at runtime. Only the ones that exist are deployed.
set(_plugins
    "platforms/qwindows${_suffix}.dll"
    "styles/qwindowsvistastyle${_suffix}.dll"
    "imageformats/qsvg${_suffix}.dll"
    "imageformats/qico${_suffix}.dll"
    "imageformats/qjpeg${_suffix}.dll"
    "imageformats/qgif${_suffix}.dll"
    "iconengines/qsvgicon${_suffix}.dll"
)

set(_plugin_targets "")
foreach(_plugin IN LISTS _plugins)
    set(_src "${_plugin_dir}/${_plugin}")
    if(EXISTS "${_src}")
        get_filename_component(_sub "${_plugin}" DIRECTORY)
        file(MAKE_DIRECTORY "${EXE_DIR}/plugins/${_sub}")
        file(COPY_FILE "${_src}" "${EXE_DIR}/plugins/${_plugin}" ONLY_IF_DIFFERENT)
        list(APPEND _plugin_targets "${EXE_DIR}/plugins/${_plugin}")
    endif()
endforeach()

file(WRITE "${EXE_DIR}/qt.conf.tmp" "[Paths]\nPlugins = plugins\n")
file(COPY_FILE "${EXE_DIR}/qt.conf.tmp" "${EXE_DIR}/qt.conf" ONLY_IF_DIFFERENT)
file(REMOVE "${EXE_DIR}/qt.conf.tmp")

# Resolve every DLL the executable and the plugins load from the Qt tree.
file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES "${EXE}"
    LIBRARIES ${_plugin_targets}
    RESOLVED_DEPENDENCIES_VAR _resolved
    UNRESOLVED_DEPENDENCIES_VAR _unresolved
    CONFLICTING_DEPENDENCIES_PREFIX _conflicts
    DIRECTORIES ${_bin_dirs}
    PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
    POST_EXCLUDE_REGEXES ".*[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\].*"
)

foreach(_dll IN LISTS _resolved)
    get_filename_component(_name "${_dll}" NAME)
    get_filename_component(_dir "${_dll}" DIRECTORY)
    # Only copy what came from the Qt/vcpkg tree; never touch files that were
    # resolved from the executable's own folder.
    file(TO_CMAKE_PATH "${_dir}" _dir)
    file(TO_CMAKE_PATH "${EXE_DIR}" _exe_dir)
    if(_dir STREQUAL _exe_dir)
        continue()
    endif()
    file(COPY_FILE "${_dll}" "${EXE_DIR}/${_name}" ONLY_IF_DIFFERENT)
endforeach()

# A DLL that already sits next to the executable (from an earlier deploy) is
# reported as a conflict; refresh it from the Qt/vcpkg copy.
foreach(_name IN LISTS _conflicts_FILENAMES)
    foreach(_candidate IN LISTS _conflicts_${_name})
        get_filename_component(_dir "${_candidate}" DIRECTORY)
        file(TO_CMAKE_PATH "${_dir}" _dir)
        file(TO_CMAKE_PATH "${EXE_DIR}" _exe_dir)
        if(NOT _dir STREQUAL _exe_dir)
            file(COPY_FILE "${_candidate}" "${EXE_DIR}/${_name}" ONLY_IF_DIFFERENT)
            break()
        endif()
    endforeach()
endforeach()

if(EXISTS "${ASSET_DIR}")
    file(COPY "${ASSET_DIR}" DESTINATION "${EXE_DIR}")
endif()
