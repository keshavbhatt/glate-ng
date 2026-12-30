# Fetches CLD2 (github.com/CLD2Owners/cld2, Apache-2.0) at a pinned commit and adds it to the
# build with its small tables (DOCS/DECISIONS.md ADR-014). It finds the language of a text for
# Auto Detect in offline mode.
#
# Only the files listed here are fetched. The checkout lives in GLATE_CLD2_SOURCE_DIR (outside
# the build tree by default); set it to an existing one, with GLATE_CLD2_PREFETCHED, to build
# without a connection, as the Flatpak build must.
#
# Defines the target glate::cld2.

set(GLATE_CLD2_REPOSITORY "https://github.com/CLD2Owners/cld2.git" CACHE STRING "Git repository of CLD2")
set(GLATE_CLD2_COMMIT "84b58a5d7690ebf05a91406f371ce00c3daf31c0" CACHE STRING "Pinned commit of CLD2")
set(GLATE_CLD2_SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/cld2" CACHE PATH
    "Checkout of CLD2 (fetched when missing)")
option(GLATE_CLD2_PREFETCHED "GLATE_CLD2_SOURCE_DIR already holds CLD2 at GLATE_CLD2_COMMIT" OFF)

set(_glate_cld2_sources
    cldutil cldutil_shared compact_lang_det compact_lang_det_hint_code compact_lang_det_impl debug
    fixunicodevalue generated_entities generated_language generated_ulscript getonescriptspan
    lang_script offsetmap scoreonescriptspan tote utf8statetable
    # The small tables.
    generated_distinct_bi_0 cld_generated_cjk_uni_prop_80 cld2_generated_cjk_compatible
    cld_generated_cjk_delta_bi_4 cld2_generated_quadchrome_2 cld2_generated_deltaoctachrome
    cld2_generated_distinctoctachrome cld_generated_score_quad_octa_2
)
list(TRANSFORM _glate_cld2_sources REPLACE "(.+)" "internal/\\1.cc")

set(_glate_cld2_stamp "${GLATE_CLD2_SOURCE_DIR}/.glate-fetched-${GLATE_CLD2_COMMIT}")
if(GLATE_CLD2_PREFETCHED)
    if(NOT EXISTS "${GLATE_CLD2_SOURCE_DIR}/public/compact_lang_det.h")
        message(FATAL_ERROR "GLATE_CLD2_PREFETCHED is ON but ${GLATE_CLD2_SOURCE_DIR} has no CLD2")
    endif()
elseif(NOT EXISTS "${_glate_cld2_stamp}")
    find_package(Git REQUIRED)
    message(STATUS "Fetching CLD2 at ${GLATE_CLD2_COMMIT}")
    file(REMOVE_RECURSE "${GLATE_CLD2_SOURCE_DIR}")
    file(MAKE_DIRECTORY "${GLATE_CLD2_SOURCE_DIR}")
    list(TRANSFORM _glate_cld2_sources PREPEND "/" OUTPUT_VARIABLE _glate_cld2_wanted)
    foreach(_arguments IN ITEMS
            "init;--quiet"
            "remote;add;origin;${GLATE_CLD2_REPOSITORY}"
            "sparse-checkout;set;--no-cone;/LICENSE;/public/;/internal/*.h;${_glate_cld2_wanted}"
            "fetch;--quiet;--depth;1;--filter=blob:none;origin;${GLATE_CLD2_COMMIT}"
            "checkout;--quiet;FETCH_HEAD")
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" ${_arguments}
            WORKING_DIRECTORY "${GLATE_CLD2_SOURCE_DIR}"
            RESULT_VARIABLE _result
            OUTPUT_QUIET
            ERROR_VARIABLE _error)
        if(NOT _result EQUAL 0)
            message(FATAL_ERROR "git ${_arguments} failed in ${GLATE_CLD2_SOURCE_DIR}:\n${_error}")
        endif()
    endforeach()
    file(REMOVE_RECURSE "${GLATE_CLD2_SOURCE_DIR}/.git")
    file(TOUCH "${_glate_cld2_stamp}")
endif()

list(TRANSFORM _glate_cld2_sources PREPEND "${GLATE_CLD2_SOURCE_DIR}/")
add_library(glate_cld2 STATIC ${_glate_cld2_sources})
add_library(glate::cld2 ALIAS glate_cld2)
# Its tables narrow integers in braces, which C++11 and later refuse.
set_target_properties(glate_cld2 PROPERTIES
    CXX_STANDARD 98 CXX_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON CXX_CLANG_TIDY "" AUTOMOC OFF)
target_include_directories(glate_cld2 SYSTEM PUBLIC "${GLATE_CLD2_SOURCE_DIR}")
# Third-party code: its warnings are not ours to fix.
if(MSVC)
    target_compile_options(glate_cld2 PRIVATE /w)
else()
    target_compile_options(glate_cld2 PRIVATE -w)
endif()
