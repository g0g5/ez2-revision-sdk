include("${CMAKE_CURRENT_LIST_DIR}/bsp_pack_common.cmake")
list(APPEND revision_sources "${REVISION_SRC}/utils/bsppack/bsppack.cpp")
list(APPEND revision_definitions _USRDLL DLLNAME=bsppack)
