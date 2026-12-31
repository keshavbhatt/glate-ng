find_package(Qt6 ${GLATE_QT_MIN_VERSION} REQUIRED COMPONENTS Test)

set(GLATE_TEST_ENV
    "QT_QPA_PLATFORM=offscreen"
    "QT_FORCE_STDERR_LOGGING=1"
)

set(GLATE_SNAP_RUNTIME "" CACHE PATH "kf6-core24 runtime snap root for running tests (dev builds)")
set(GLATE_SNAP_RUNTIME_LIB_PATH "" CACHE STRING "LD_LIBRARY_PATH for the snap runtime (dev builds)")
if(GLATE_SNAP_RUNTIME)
    list(APPEND GLATE_TEST_ENV
        "LD_LIBRARY_PATH=${GLATE_SNAP_RUNTIME_LIB_PATH}"
        "QT_PLUGIN_PATH=${GLATE_SNAP_RUNTIME}/usr/lib/x86_64-linux-gnu/qt6/plugins"
        # Qt Multimedia, for the tests that open the whole window
        "SPA_PLUGIN_DIR=${GLATE_SNAP_RUNTIME}/usr/lib/x86_64-linux-gnu/spa-0.2"
        "PIPEWIRE_MODULE_DIR=${GLATE_SNAP_RUNTIME}/usr/lib/x86_64-linux-gnu/pipewire-0.3"
    )
endif()

# glate_add_test(<name> <source> <link target> [GUI])
function(glate_add_test name source link_target)
    qt_add_executable(${name} ${source})
    set_target_properties(${name} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON AUTOMOC ON)
    glate_set_warnings(${name})
    target_link_libraries(${name} PRIVATE ${link_target} Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${GLATE_TEST_ENV}")
    if(ARGC GREATER 3 AND ARGV3 STREQUAL "GUI")
        set_tests_properties(${name} PROPERTIES LABELS "gui" TIMEOUT 120)
    else()
        set_tests_properties(${name} PROPERTIES LABELS "unit" TIMEOUT 30)
    endif()
endfunction()


# modules/OfflineTranslation
glate_add_test(tst_languages tst_languages.cpp offline_translation)
glate_add_test(tst_language_detector tst_language_detector.cpp offline_translation)
glate_add_test(tst_model_catalog tst_model_catalog.cpp offline_translation)
glate_add_test(tst_model_store tst_model_store.cpp offline_translation)
glate_add_test(tst_engine_config tst_engine_config.cpp offline_translation)
glate_add_test(tst_model_manager tst_model_manager.cpp offline_translation)
# Translates with real models when GLATE_TEST_MODELS points at a directory with
# en-de and de-en installed (scripts/fetch-test-models.sh); skipped otherwise.
glate_add_test(tst_offline_translator tst_offline_translator.cpp offline_translation)
set_tests_properties(tst_offline_translator PROPERTIES TIMEOUT 120)
set(GLATE_TEST_MODELS "${PROJECT_SOURCE_DIR}/third_party/test-models" CACHE PATH
    "Installed en-de and de-en models for tst_offline_translator")
target_compile_definitions(tst_offline_translator PRIVATE GLATE_TEST_MODELS="${GLATE_TEST_MODELS}")
if(GLATE_OFFLINE_ENGINE)
    target_compile_definitions(tst_offline_translator PRIVATE GLATE_EXPECT_ENGINE)
endif()

# The languages dialog lives in the app (src/), so the test compiles it directly.
glate_add_test(tst_offline_models_dialog tst_offline_models_dialog.cpp offline_translation GUI)
target_sources(tst_offline_models_dialog PRIVATE
    "${PROJECT_SOURCE_DIR}/src/offlinemodelsdialog.cpp"
    "${PROJECT_SOURCE_DIR}/src/offlinemodelsdialog.h"
    "${PROJECT_SOURCE_DIR}/src/listsheet.h")
target_include_directories(tst_offline_models_dialog PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(tst_offline_models_dialog PRIVATE app_shell ktechpit_style Qt6::Widgets)

# The online request lives in the app (src/); the test runs it against a local server.
glate_add_test(tst_request tst_request.cpp app_shell)
target_sources(tst_request PRIVATE
    "${PROJECT_SOURCE_DIR}/src/request.cpp"
    "${PROJECT_SOURCE_DIR}/src/request.h")
target_include_directories(tst_request PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(tst_request PRIVATE Qt6::Network)

# modules/AppShell
glate_add_test(tst_app_shell tst_app_shell.cpp app_shell)
target_compile_definitions(tst_app_shell PRIVATE
    GLATE_METAINFO_PATH="${PROJECT_SOURCE_DIR}/src/com.ktechpit.glate.metainfo.xml"
    GLATE_VERSION="${PROJECT_VERSION}")

# modules/GlobalShortcut; the portal tests run against a fake portal on a
# private D-Bus daemon (fake_portal.h), never the session's.
glate_add_test(tst_global_shortcut tst_global_shortcut.cpp global_shortcut GUI)
if(UNIX AND NOT APPLE)
    target_link_libraries(tst_global_shortcut PRIVATE Qt6::DBus)
    target_compile_definitions(tst_global_shortcut PRIVATE GLATE_SHORTCUT_PORTAL)
endif()

# Writing an email, through the portal in a sandbox (the same fake portal).
glate_add_test(tst_mail tst_mail.cpp app_shell GUI)
if(UNIX AND NOT APPLE)
    target_link_libraries(tst_mail PRIVATE global_shortcut Qt6::DBus)
    target_compile_definitions(tst_mail PRIVATE GLATE_MAIL_PORTAL)
endif()

# The service's answer, read in the app (src/).
glate_add_test(tst_translation_reply tst_translation_reply.cpp Qt6::Core)
target_sources(tst_translation_reply PRIVATE
    "${PROJECT_SOURCE_DIR}/src/translationreply.cpp"
    "${PROJECT_SOURCE_DIR}/src/translationreply.h")
target_include_directories(tst_translation_reply PRIVATE "${PROJECT_SOURCE_DIR}/src")

# The app's own window and every sheet, one process for each look so that they run side by side.
qt_add_executable(tst_guards tst_guards.cpp)
set_target_properties(tst_guards PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON AUTOMOC ON)
glate_set_warnings(tst_guards)
glate_add_resources(tst_guards ${GLATE_GLYPHS})
target_compile_definitions(tst_guards PRIVATE GLATE_VERSION="${PROJECT_VERSION}"
    GLATE_QM_DIR="${PROJECT_BINARY_DIR}/src")
target_link_libraries(tst_guards PRIVATE glate_app ktechpit_style_testing Qt6::Test)
foreach(look light dark large largest small tightest wide german french italian portuguese)
    add_test(NAME tst_guards_${look} COMMAND tst_guards guards:${look})
    set_tests_properties(tst_guards_${look} PROPERTIES ENVIRONMENT "${GLATE_TEST_ENV}"
        LABELS "gui" TIMEOUT 120)
endforeach()
add_test(NAME tst_app COMMAND tst_guards anOldVoiceIsKept theKeyboardStaysOnItsRow
    everyPlanIsNamed theEndIsSaidOnce freeReadsTwentyTextsADay
    theProQuestionLeavesTheChoiceAsItWas
    historyTakesBackWhatWasRemoved nothingIsLeftOfWhatWasRemoved longTextsAreCutForReading
    languagesHaveCodes theVoiceListIsTypedInto theTextsKeepTheirSizeAndCanBeTakenBack anOldEntryOpensAsItWas
    aRestartKeepsAutoDetect theWindowButtonsAnswerThePointer aCutLanguageKeepsItsLook
    theTopBarHasOneFocusRing theTextToShareCanBeMadeTaller
    ffmpegGetsOneChain)
set_tests_properties(tst_app PROPERTIES ENVIRONMENT "${GLATE_TEST_ENV}" LABELS "gui" TIMEOUT 60)
