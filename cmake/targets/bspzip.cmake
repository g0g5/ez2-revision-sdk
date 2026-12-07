include("${CMAKE_CURRENT_LIST_DIR}/bsp_pack_common.cmake")
list(APPEND revision_sources
    "${REVISION_SRC}/utils/bspzip/bspzip.cpp"
    "${REVISION_SRC}/utils/lzma/bsp_lzma.cpp"
    "${REVISION_SRC}/utils/lzma/C/LzFind.c"
    "${REVISION_SRC}/utils/lzma/C/LzmaEnc.c"
)
list(APPEND revision_definitions ZIP_SUPPORT_LZMA_ENCODE _7ZIP_ST)
