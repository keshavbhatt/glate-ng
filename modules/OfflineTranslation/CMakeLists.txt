# Offline translation: model catalogue, downloads, on-disk store and the engine
# wrapper (DOCS/DECISIONS.md ADR-003, ADR-004). Held to the strict standards (ADR-002).

option(GLATE_OFFLINE_ENGINE "Build Mozilla's translation engine for offline mode" ON)

qt_add_library(offline_translation STATIC
    EngineConfig.cpp
    EngineConfig.h
    EngineInterface.h
    Fetch.cpp
    Fetch.h
    LanguageDetector.cpp
    LanguageDetector.h
    Languages.cpp
    Languages.h
    ModelCatalog.cpp
    ModelCatalog.h
    ModelManager.cpp
    ModelManager.h
    ModelStore.cpp
    ModelStore.h
    OfflineTranslator.cpp
    OfflineTranslator.h
    TranslationEngine.cpp
    TranslationEngine.h
)
set_target_properties(offline_translation PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    AUTOMOC ON
)
glate_set_warnings(offline_translation)

target_include_directories(offline_translation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
include(FetchCld2)
target_link_libraries(offline_translation PUBLIC Qt6::Core Qt6::Network PRIVATE glate::cld2)

# Qt hygiene, as in omnidict: explicit string conversions, no keyword macros.
target_compile_definitions(offline_translation PRIVATE
    QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII
    QT_NO_CAST_FROM_BYTEARRAY
    QT_NO_KEYWORDS
    QT_NO_FOREACH
    QT_USE_QSTRINGBUILDER
)

if(MSVC)
    target_compile_options(offline_translation PRIVATE /utf-8)
endif()

if(GLATE_OFFLINE_ENGINE)
    include(FetchTranslationsEngine)
    # A library of its own, loaded at run time: the engine needs a newer processor
    # than Glate does (ADR-013).
    add_library(glate_offline_engine MODULE EngineLibrary.cpp EngineInterface.h)
    set_target_properties(glate_offline_engine PROPERTIES
        PREFIX ""
        OUTPUT_NAME glate-offline-engine
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/glate"
        # The engine's headers (marian's bundled spdlog) use constructor forms that
        # C++20 removed; GCC 13, as on Ubuntu 24.04 and core24, rejects them.
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
    glate_set_warnings(glate_offline_engine)
    # Not warning-clean, so its headers come in as system headers.
    target_link_libraries(glate_offline_engine PRIVATE glate::translations_engine)
    if(UNIX AND NOT APPLE)
        # Its bundled protobuf and zlib stay inside.
        target_link_options(glate_offline_engine PRIVATE "LINKER:--exclude-libs,ALL" "LINKER:-Bsymbolic")
    endif()
    add_dependencies(offline_translation glate_offline_engine)
    if(WIN32)
        install(TARGETS glate_offline_engine LIBRARY DESTINATION bin)
    else()
        install(TARGETS glate_offline_engine LIBRARY DESTINATION lib/glate)
    endif()
endif()
