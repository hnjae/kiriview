# SPDX-FileCopyrightText: 2026 KIM Hyunjae
# SPDX-License-Identifier: AGPL-3.0-or-later

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    message(FATAL_ERROR "Configure KiriView tests through the application CMake project")
endif()

find_package(Qt6 6.11 REQUIRED COMPONENTS Test)
find_program(MSGFMT_EXECUTABLE msgfmt REQUIRED)

set(KIRIVIEW_TEST_LOCALE_DIR "${CMAKE_CURRENT_BINARY_DIR}/locale")
set(KIRIVIEW_TEST_KO_PO "${CMAKE_CURRENT_SOURCE_DIR}/../fixtures/i18n/ko/kiriview.po")
set(KIRIVIEW_TEST_KO_MO "${KIRIVIEW_TEST_LOCALE_DIR}/ko/LC_MESSAGES/kiriview.mo")

add_custom_command(
    OUTPUT "${KIRIVIEW_TEST_KO_MO}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${KIRIVIEW_TEST_LOCALE_DIR}/ko/LC_MESSAGES"
    COMMAND "${MSGFMT_EXECUTABLE}" --output-file "${KIRIVIEW_TEST_KO_MO}" "${KIRIVIEW_TEST_KO_PO}"
    DEPENDS "${KIRIVIEW_TEST_KO_PO}"
    COMMENT "Compile the Korean test translation catalog"
    VERBATIM)

add_custom_target(
    kiriview_test_i18n ALL
    DEPENDS "${KIRIVIEW_TEST_KO_MO}"
    COMMENT "Build the test translation catalogs")

# Register a C++ test executable with the application-owned targets.
function(add_kiriview_cpp_test target source)
    add_executable(${target} ${source})
    target_compile_features(${target} PRIVATE cxx_std_23)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    target_compile_definitions(
        ${target} PRIVATE KIRIVIEW_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
                          KIRIVIEW_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}")
    target_link_libraries(${target} PRIVATE KiriViewCore Qt6::Test)
    add_test(NAME ${target} COMMAND ${target})
    # A host input method such as fcitx can open a candidate window when a text field gains focus.
    # Under the offscreen platform that window takes window focus, so focus assertions fail
    # intermittently.
    set_tests_properties(${target} PROPERTIES ENVIRONMENT_MODIFICATION
                                              "QT_IM_MODULE=unset:;QT_IM_MODULES=unset:")
endfunction()

file(GLOB KIRIVIEW_CPP_TEST_SOURCES CONFIGURE_DEPENDS "tst_*.cpp")
list(SORT KIRIVIEW_CPP_TEST_SOURCES)
foreach(test_source IN LISTS KIRIVIEW_CPP_TEST_SOURCES)
    get_filename_component(test_target "${test_source}" NAME_WE)
    add_kiriview_cpp_test("${test_target}" "${test_source}")
endforeach()

find_package(KF6Archive CONFIG REQUIRED)
foreach(
    test_target IN
    ITEMS tst_imageactions
          tst_imageshortcuts
          tst_mainwindowtoolbar
          tst_mediaentrysourcebackend
          tst_zipentryname
          tst_toolbarapplicationmenu
          tst_videoplaybackurlresolver)
    target_link_libraries(${test_target} PRIVATE KF6::Archive)
endforeach()

foreach(test_target IN ITEMS tst_heiftilingplan tst_kiriimagedecoder)
    target_link_libraries(${test_target} PRIVATE PkgConfig::LibHeif)
endforeach()

foreach(test_target IN
        ITEMS tst_imagestateoverlay tst_imagezoomcontrols tst_mainwindowtoolbar
              tst_mainwindowvideointegration tst_thumbnailpanel tst_videofloatingcontrols)
    target_link_libraries(${test_target} PRIVATE Qt6::QuickControls2)
endforeach()

foreach(
    test_target IN
    ITEMS tst_applicationactionregistry
          tst_applicationactionruntime
          tst_applicationactionsourceattachment
          tst_applicationmenupresentationruntime
          tst_imageactions
          tst_imageshortcuts
          tst_kiriviewapplication
          tst_localization)
    target_link_libraries(${test_target} PRIVATE Qt6::Widgets)
endforeach()

foreach(test_target IN ITEMS tst_powerprofilemonitor tst_powerprofileportalevents
                             tst_videoplaybackurlresolver)
    target_link_libraries(${test_target} PRIVATE Qt6::DBus)
endforeach()

if(TARGET tst_localization)
    add_dependencies(tst_localization kiriview_test_i18n)
    target_compile_definitions(tst_localization
                               PRIVATE KIRIVIEW_TEST_LOCALE_DIR="${KIRIVIEW_TEST_LOCALE_DIR}")
    set_tests_properties(tst_localization PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_filedeletion)
    set_tests_properties(tst_filedeletion PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imageactions)
    set_tests_properties(tst_imageactions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_menuaccesskeyrouter)
    set_tests_properties(tst_menuaccesskeyrouter PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_menuactionitem)
    set_tests_properties(tst_menuactionitem PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_mainwindowtoolbar)
    set_tests_properties(tst_mainwindowtoolbar
                         PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=2.075")
endif()

if(TARGET tst_mainwindowvideointegration)
    set_tests_properties(tst_mainwindowvideointegration PROPERTIES ENVIRONMENT
                                                                   "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imagezoomcontrols)
    set_tests_properties(tst_imagezoomcontrols PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imagestateoverlay)
    set_tests_properties(tst_imagestateoverlay PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_thumbnailpanel)
    set_tests_properties(tst_thumbnailpanel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_videofloatingcontrols)
    set_tests_properties(tst_videofloatingcontrols PROPERTIES ENVIRONMENT
                                                              "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_toolbarapplicationmenu)
    set_tests_properties(tst_toolbarapplicationmenu PROPERTIES ENVIRONMENT
                                                               "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imageshortcuts)
    set_tests_properties(tst_imageshortcuts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

foreach(
    test_target IN
    ITEMS tst_kiridocumentsessioncollectionvideo
          tst_kiridocumentsessiondeletion
          tst_kiridocumentsessionmediainformation
          tst_kiridocumentsessionmediaoperations
          tst_kiridocumentsessionnavigation
          tst_kiridocumentsessionrouting
          tst_kiridocumentsessionthumbnail)
    set_tests_properties(${test_target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

if(TARGET tst_imageviewportcomponentboundary)
    set_tests_properties(tst_imageviewportcomponentboundary PROPERTIES ENVIRONMENT
                                                                       "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imageviewportsequenceprovider)
    set_tests_properties(tst_imageviewportsequenceprovider PROPERTIES ENVIRONMENT
                                                                      "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_imageviewportintegrationruntime)
    set_tests_properties(tst_imageviewportintegrationruntime PROPERTIES ENVIRONMENT
                                                                        "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_videodocumentruntimezoom)
    set_tests_properties(tst_videodocumentruntimezoom PROPERTIES ENVIRONMENT
                                                                 "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_videooutputruntime)
    set_tests_properties(tst_videooutputruntime PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_shortcuthelpdialog)
    set_tests_properties(tst_shortcuthelpdialog PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(TARGET tst_shortcuthelpmodel)
    set_tests_properties(tst_shortcuthelpmodel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
