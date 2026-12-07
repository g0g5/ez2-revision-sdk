# Sources and link libraries common to the BSP pakfile tools.
set(revision_sources
    "${REVISION_SRC}/public/tier0/memoverride.cpp"
    "${REVISION_SRC}/public/tier0/pointeroverride.asm"
    "${REVISION_SRC}/utils/common/bsplib.cpp"
    "${REVISION_SRC}/utils/common/cmdlib.cpp"
    "${REVISION_SRC}/utils/common/filesystem_tools.cpp"
    "${REVISION_SRC}/utils/common/scriplib.cpp"
    "${REVISION_SRC}/public/filesystem_helpers.cpp"
    "${REVISION_SRC}/public/filesystem_init.cpp"
    "${REVISION_SRC}/public/lumpfiles.cpp"
    "${REVISION_SRC}/public/zip_utils.cpp"
)
set(revision_definitions
    WIN32 _WIN32 _WINDOWS
    _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
    _ALLOW_RUNTIME_LIBRARY_MISMATCH _ALLOW_ITERATOR_DEBUG_LEVEL_MISMATCH _ALLOW_MSC_VER_MISMATCH
    COMPILER_MSVC32 COMPILER_MSVC "_DLL_EXT=.dll"
    RAD_TELEMETRY_DISABLED PROTECTED_THINGS_DISABLE MAPBASE
)
set(revision_includes "${REVISION_SRC}/utils/common" "${REVISION_SRC}/utils/vmpi")
set(revision_libraries tier0 tier1 vstdlib mathlib tier2 shell32 user32 advapi32 ws2_32)
