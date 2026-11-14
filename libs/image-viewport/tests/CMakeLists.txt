# SPDX-FileCopyrightText: 2026 KIM Hyunjae
# SPDX-License-Identifier: AGPL-3.0-or-later

# Shared test-support headers define internal helpers that each test uses selectively.
add_compile_options(-Wno-unused-function)

add_library(imageviewport_core_test_support INTERFACE)

target_link_libraries(imageviewport_core_test_support INTERFACE ImageViewport Qt6::Test)

target_include_directories(imageviewport_core_test_support INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}
                                                                     ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(imageviewport_core_test_support
                           INTERFACE IMAGEVIEWPORT_PRIVATE_TEST_PROBES=1)

add_library(imageviewport_test_support INTERFACE)

target_link_libraries(
    imageviewport_test_support INTERFACE imageviewport_core_test_support ImageViewportTestPlugin
                                         Qt6::Qml Qt6::Quick)

target_compile_definitions(imageviewport_test_support
                           INTERFACE IMAGEVIEWPORT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/src")

# Reject dependencies that would violate a supported subject target's runtime boundary.
function(assert_imageviewport_dependencies_absent target)
    foreach(property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(dependencies ${target} ${property})
        if(NOT dependencies)
            continue()
        endif()
        foreach(dependency IN LISTS dependencies)
            foreach(forbidden_dependency IN LISTS ARGN)
                if(dependency MATCHES "(^|[^A-Za-z0-9_])${forbidden_dependency}([^A-Za-z0-9_]|$)")
                    message(
                        FATAL_ERROR
                            "${target} ${property} must not include forbidden dependency ${dependency}"
                    )
                endif()
            endforeach()
        endforeach()
    endforeach()
endfunction()

assert_imageviewport_dependencies_absent(ImageViewportStateSubjects Qt6::Qml Qt6::Quick
                                         ImageViewportNonItemSubjects ImageViewport)
assert_imageviewport_dependencies_absent(ImageViewportNonItemSubjects Qt6::Qml Qt6::Quick
                                         ImageViewport)

# Add a public-header isolation compile target.
function(add_imageviewport_public_header_compile_test target source)
    add_library(${target} OBJECT ${source})
    target_link_libraries(${target} PRIVATE ${ARGN})
endfunction()

add_imageviewport_public_header_compile_test(imageviewport_types_header_compile
                                             public_headers/types.cpp ImageViewportStateSubjects)
add_imageviewport_public_header_compile_test(
    imageviewport_sequence_header_compile public_headers/sequence.cpp ImageViewportNonItemSubjects)
add_imageviewport_public_header_compile_test(
    imageviewport_provider_header_compile public_headers/provider.cpp ImageViewportNonItemSubjects)
add_imageviewport_public_header_compile_test(imageviewport_state_header_compile
                                             public_headers/state.cpp ImageViewportStateSubjects)
add_imageviewport_public_header_compile_test(imageviewport_umbrella_header_compile
                                             public_headers/umbrella.cpp ImageViewport Qt6::Quick)
add_library(imageviewport_private_header_unreachable_compile OBJECT
            public_headers/private_unreachable.cpp)
target_link_libraries(imageviewport_private_header_unreachable_compile PRIVATE ImageViewport)
add_library(imageviewport_viewport_header_compile OBJECT public_headers/viewport.cpp)
target_link_libraries(imageviewport_viewport_header_compile PRIVATE ImageViewport Qt6::Quick)

add_executable(imageviewport_provider_subject_link public_headers/provider_link.cpp)
target_link_libraries(imageviewport_provider_subject_link PRIVATE ImageViewportNonItemSubjects)
add_test(NAME imageviewport_provider_subject_link COMMAND imageviewport_provider_subject_link)
add_executable(imageviewport_state_subject_link public_headers/state_link.cpp)
target_link_libraries(imageviewport_state_subject_link PRIVATE ImageViewportStateSubjects)
add_test(NAME imageviewport_state_subject_link COMMAND imageviewport_state_subject_link)
add_test(
    NAME imageviewport_state_subject_boundary
    COMMAND
        ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DBINARY=$<TARGET_FILE:imageviewport_state_subject_link>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/check_state_subject_boundary.cmake)

add_library(imageviewport_core_contract_header_compile OBJECT private_headers/core_contracts.cpp)
target_include_directories(imageviewport_core_contract_header_compile
                           PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(imageviewport_core_contract_header_compile PRIVATE ImageViewport)

# Add a Qt test executable without private probe declarations.
function(add_imageviewport_core_qt_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE imageviewport_core_test_support)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

# Add a Qt test executable with private probe declarations and QML plugin imports.
function(add_imageviewport_qt_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE imageviewport_test_support)
    qt_import_qml_plugins(${target})
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

add_imageviewport_qt_test(imageviewport_public_api tst_imageviewport_public_api.cpp)
add_imageviewport_qt_test(imageviewport_public_api_commands
                          tst_imageviewport_public_api_commands.cpp)
add_imageviewport_qt_test(imageviewport_public_api_provider_roles
                          tst_imageviewport_public_api_provider_roles.cpp)
add_imageviewport_qt_test(imageviewport_public_api_qml tst_imageviewport_public_api_qml.cpp)
add_imageviewport_qt_test(imageviewport_state_snapshot tst_imageviewport_state_snapshot.cpp)
add_imageviewport_qt_test(imagesequence_factory tst_imagesequence_factory.cpp)
add_imageviewport_core_qt_test(playback_clock tst_playback_clock.cpp)
add_imageviewport_core_qt_test(playback_timeline tst_playback_timeline.cpp)
add_imageviewport_core_qt_test(viewportengine tst_viewportengine.cpp)
add_imageviewport_core_qt_test(imageviewport_host_boundary tst_imageviewport_host_boundary.cpp)
add_imageviewport_core_qt_test(viewportproviderbridge_cleanup
                               tst_viewportproviderbridge_cleanup.cpp)
add_executable(viewportengine_capability_contract tst_viewportengine_capability_contract.cpp)
target_link_libraries(viewportengine_capability_contract PRIVATE ImageViewport)
target_include_directories(viewportengine_capability_contract PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(viewportengine_capability_contract
                           PRIVATE IMAGEVIEWPORT_PRIVATE_TEST_PROBES=1)
add_test(NAME viewportengine_capability_contract COMMAND viewportengine_capability_contract)
add_imageviewport_qt_test(imageviewport_still tst_imageviewport_still.cpp)
add_imageviewport_qt_test(imageviewport_timed tst_imageviewport_timed.cpp)
add_imageviewport_qt_test(imageviewport_provider_contract tst_imageviewport_provider_contract.cpp)
add_imageviewport_qt_test(imageviewport_provider_lifecycle tst_imageviewport_provider_lifecycle.cpp)
add_imageviewport_qt_test(imageviewport_provider_metadata tst_imageviewport_provider_metadata.cpp)
add_imageviewport_qt_test(imageviewport_provider_requests tst_imageviewport_provider_requests.cpp)
add_imageviewport_qt_test(imageviewport_provider_refinement
                          tst_imageviewport_provider_refinement.cpp)
add_imageviewport_qt_test(imageviewport_provider_frame_admission
                          tst_imageviewport_provider_frame_admission.cpp)
add_imageviewport_qt_test(imageviewport_provider_terminal tst_imageviewport_provider_terminal.cpp)
add_imageviewport_qt_test(imageviewport_provider_terminal_diagnostics
                          tst_imageviewport_provider_terminal_diagnostics.cpp)
add_imageviewport_qt_test(imageviewport_provider_terminal_playback
                          tst_imageviewport_provider_terminal_playback.cpp)
add_imageviewport_qt_test(imageviewport_provider_terminal_projection
                          tst_imageviewport_provider_terminal_projection.cpp)
add_imageviewport_qt_test(imageviewport_provider_terminal_recovery
                          tst_imageviewport_provider_terminal_recovery.cpp)
add_imageviewport_qt_test(imageviewport_provider_playback tst_imageviewport_provider_playback.cpp)
add_imageviewport_qt_test(imageviewport_render_scenegraph tst_imageviewport_render_scenegraph.cpp)
add_imageviewport_qt_test(imageviewport_render_commit tst_imageviewport_render_commit.cpp)
add_imageviewport_qt_test(imageviewport_presentation_state tst_imageviewport_presentation_state.cpp)
add_imageviewport_qt_test(source_ingress_contract tst_source_ingress_contract.cpp)
