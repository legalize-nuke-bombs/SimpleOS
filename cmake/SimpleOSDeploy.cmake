set(SIMPLEOS_DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy" CACHE PATH "Root directory for the SimpleOS EFI deployment")

set(SIMPLEOS_DEPLOY_BOOT_DIR "${SIMPLEOS_DEPLOY_DIR}/EFI/BOOT")
add_custom_target(deploy
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SIMPLEOS_DEPLOY_BOOT_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:loader>"
        "$<TARGET_FILE:kernel>"
        "$<TARGET_FILE:hello_world>"
        "$<TARGET_FILE:entropy>"
        "${CMAKE_SOURCE_DIR}/kernel/data/config.ini"
        "${CMAKE_SOURCE_DIR}/kernel/data/signatures.ini"
        "${SIMPLEOS_DEPLOY_BOOT_DIR}"
    DEPENDS loader kernel hello_world entropy
    COMMENT "Deploying SimpleOS to ${SIMPLEOS_DEPLOY_BOOT_DIR}"
    VERBATIM
)
