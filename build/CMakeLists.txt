cmake_minimum_required(VERSION 3.10)

project(resources)

if(desktop)
    # Install Engine and Editor Resources (matching QBS behavior)
    # Install UUID list
    install(FILES "${RESOURCE_ROOT}/uuid.txt"
        DESTINATION "${SDK_PATH}/resources"
    )

    # Install Engine resources
    install(DIRECTORY "${RESOURCE_ROOT}/engine/shaders"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/engine/materials"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/engine/fonts"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/engine/meshes"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/engine/pipelines"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/engine/textures"
        DESTINATION "${SDK_PATH}/resources/engine"
        FILES_MATCHING PATTERN "*"
    )

    # Install Editor resources
    install(DIRECTORY "${RESOURCE_ROOT}/editor/shaders"
        DESTINATION "${SDK_PATH}/resources/editor"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/editor/materials"
        DESTINATION "${SDK_PATH}/resources/editor"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/editor/meshes"
        DESTINATION "${SDK_PATH}/resources/editor"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/editor/templates"
        DESTINATION "${SDK_PATH}/resources"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/editor/textures"
        DESTINATION "${SDK_PATH}/resources/editor"
        FILES_MATCHING PATTERN "*"
    )

    install(DIRECTORY "${RESOURCE_ROOT}/editor/gizmos"
        DESTINATION "${SDK_PATH}/resources/editor"
        FILES_MATCHING PATTERN "*"
    )

endif()
