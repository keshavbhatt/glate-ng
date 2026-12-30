cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_standard_project_setup()

# Windows: embed application icon and version info via resource file
set(PLATFORM_SOURCES "")
if(WIN32)
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/glate.rc.in
                   ${CMAKE_CURRENT_BINARY_DIR}/generated/glate.rc @ONLY)
    list(APPEND PLATFORM_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/generated/glate.rc)
endif()

# Everything but main(), so that the tests can open the real window (tst_guards).
qt_add_library(glate_app OBJECT
    accountdialog.cpp
    accountdialog.h
    audioexportdialog.cpp
    audioexportdialog.h
    licenseservice.cpp
    licenseservice.h
    glateshell.cpp
    glateshell.h
    history.cpp
    history.h
    historysheet.cpp
    historysheet.h
    listsheet.h
    linebyline.cpp
    linebyline.h
    offlinemodelsdialog.cpp
    offlinemodelsdialog.h
    mainview.cpp
    mainview.h
    mainwindow.cpp
    mainwindow.h
    request.cpp
    request.h
    settings.cpp
    settings.h
    sharewidget.cpp
    sharewidget.h
    slider.cpp
    slider.h
    systemtraymanager.cpp
    systemtraymanager.h
    theme.cpp
    theme.h
    translationreply.cpp
    translationreply.h
    ttsdownloader.cpp
    ttsdownloader.h
    utils.cpp
    utils.h
    voices.cpp
    voices.h
    GlateLicenseConfig.h
    slider.ui
    planscomparisiondialog.h planscomparisiondialog.cpp
)

qt_add_executable(glate main.cpp ${PLATFORM_SOURCES})

file(GLOB GLATE_GLYPHS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icons/glyphs/*.svg")
set(GLATE_GLYPHS "${GLATE_GLYPHS}" PARENT_SCOPE)

# The pictures, texts and lists the app reads, for the app and for a test that opens its window.
function(glate_add_resources target)
    set(dir "${PROJECT_SOURCE_DIR}/src")
    target_sources(${target} PRIVATE "${dir}/icons.qrc" "${dir}/resources.qrc" "${dir}/slides.qrc")
    set_target_properties(${target} PROPERTIES AUTORCC ON)
    # The release notes, for What's new (modules/AppShell reads <releases>).
    qt_add_resources(${target} "metainfo" PREFIX "/meta" BASE "${dir}"
        FILES "${dir}/com.ktechpit.glate.metainfo.xml")
    # Glyphs that ktechpit-style lacks, found under the same names as its own (ADR-015).
    qt_add_resources(${target} "glyphs" PREFIX "/tk/icons" BASE "${dir}/icons/glyphs" FILES ${ARGN})
endfunction()
glate_add_resources(glate ${GLATE_GLYPHS})

qt_add_translations(glate SOURCE_TARGETS glate_app glate TS_FILES
    Locales/Glate_en_IN.ts
    Locales/Glate_de_DE.ts
    Locales/Glate_fr_FR.ts
    Locales/Glate_pt_BR.ts
    Locales/Glate_it_IT.ts
)

glate_set_legacy_warnings(glate_app)
glate_set_legacy_warnings(glate)

# On Windows: suppress the console window (GUI subsystem)
if(WIN32)
    set_target_properties(glate PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_include_directories(glate_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    # AccountAndLicense module headers (account_license PUBLIC already exposes this,
    # but list explicitly for IDE tooling)
    ${CMAKE_SOURCE_DIR}/modules/AccountAndLicense
    # AppChrome module headers (app_chrome PUBLIC already exposes this too)
    ${CMAKE_SOURCE_DIR}/modules/AppChrome
)

target_compile_definitions(glate_app PUBLIC
    QT_DEPRECATED_WARNINGS
    GLATE_APP_VERSION="${GLATE_VERSION}"
    $<$<NOT:$<CONFIG:Debug>>:QT_NO_DEBUG_OUTPUT>
)

if(MSVC)
    # Keep source decoding consistent in CI (especially with UTF-8 literals).
    target_compile_options(glate_app PUBLIC /utf-8)
endif()

target_link_libraries(glate PRIVATE glate_app)
target_link_libraries(glate_app PUBLIC
    offline_translation
    app_shell
    global_shortcut
    ktechpit_apps
    account_license
    app_chrome
    ktechpit_style
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Multimedia
)


# -------------------------
# Windows: windeployqt
# Run windeployqt after build to collect required Qt DLLs next to the exe
# -------------------------
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET glate POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --verbose 0
                --no-compiler-runtime
                --no-translations
                "$<TARGET_FILE:glate>"
            COMMENT "Running windeployqt..."
        )
    else()
        message(WARNING "windeployqt not found - Qt DLLs will not be copied automatically")
    endif()
endif()

# Installation
include(GNUInstallDirs)

install(TARGETS glate
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Linux / macOS only installs (not applicable on Windows)
if(UNIX)
    install(FILES icons/app/icon-64.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/64x64/apps/
        RENAME com.ktechpit.glate.png
    )
    install(FILES icons/app/icon-128.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps/
        RENAME com.ktechpit.glate.png
    )
    install(FILES icons/app/icon-256.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps/
        RENAME com.ktechpit.glate.png
    )
    install(FILES icons/app/icon-512.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps/
        RENAME com.ktechpit.glate.png
    )
    install(FILES glate.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications/
        RENAME com.ktechpit.glate.desktop
    )
    install(FILES com.ktechpit.glate.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo/
    )
endif()

# -------------------------
# CPack packaging
# -------------------------
set(CPACK_PACKAGE_NAME "Glate")
set(CPACK_PACKAGE_VENDOR "KtechPit")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Google Translator for Desktop")
set(CPACK_PACKAGE_VERSION "${GLATE_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Glate")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_NSIS_DISPLAY_NAME "Glate ${CPACK_PACKAGE_VERSION}")
    set(CPACK_NSIS_PACKAGE_NAME "Glate")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/icons/app/glate.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/icons/app/glate.ico")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\glate.exe")
    set(CPACK_NSIS_HELP_LINK "https://github.com/keshavbhatt/glate-ng/issues")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/keshavbhatt/glate-ng")
    set(CPACK_NSIS_CONTACT "keshavnrj@gmail.com")
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    # Create a desktop shortcut
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut '$DESKTOP\\\\Glate.lnk' '$INSTDIR\\\\bin\\\\glate.exe'"
    )
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$DESKTOP\\\\Glate.lnk'"
    )
    include(CPack)
endif()
