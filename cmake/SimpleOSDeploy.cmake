set(SIMPLEOS_DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy" CACHE PATH "Root directory for the SimpleOS EFI deployment")

set(SIMPLEOS_DEPLOY_BOOT_DIR "${SIMPLEOS_DEPLOY_DIR}/EFI/BOOT")
get_property(SIMPLEOS_APPLICATION_TARGETS GLOBAL PROPERTY SIMPLEOS_APPLICATION_TARGETS)
set(SIMPLEOS_DEPLOY_DATA_COMMANDS)
foreach(application IN LISTS SIMPLEOS_APPLICATION_TARGETS)
    list(APPEND SIMPLEOS_APPLICATION_FILES "$<TARGET_FILE:${application}>")
    get_target_property(application_data_dir ${application} SIMPLEOS_DATA_DIR)
    if(application_data_dir)
        list(APPEND SIMPLEOS_DEPLOY_DATA_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy_directory "${application_data_dir}" "${SIMPLEOS_DEPLOY_BOOT_DIR}"
        )
    endif()
endforeach()

add_custom_target(deploy
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SIMPLEOS_DEPLOY_BOOT_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:loader>"
        "$<TARGET_FILE:kernel>"
        ${SIMPLEOS_APPLICATION_FILES}
        "${CMAKE_SOURCE_DIR}/kernel/data/config.ini"
        "${CMAKE_SOURCE_DIR}/kernel/data/signatures.ini"
        "${SIMPLEOS_DEPLOY_BOOT_DIR}"
    ${SIMPLEOS_DEPLOY_DATA_COMMANDS}
    DEPENDS loader kernel ${SIMPLEOS_APPLICATION_TARGETS}
    COMMENT "Deploying SimpleOS to ${SIMPLEOS_DEPLOY_BOOT_DIR}"
    VERBATIM
)
