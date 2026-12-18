set(WEIGHTS ${CMAKE_CURRENT_SOURCE_DIR}/resource/person_detector.bin)
set(WEIGHTS_HEADER ${CMAKE_CURRENT_BINARY_DIR}/generated/PersonDetectorWeights.hpp)
add_custom_command(
        OUTPUT ${WEIGHTS_HEADER}
        COMMAND ${CMAKE_COMMAND} -DINPUT=${WEIGHTS} -DOUTPUT=${WEIGHTS_HEADER}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/resource/embed.cmake
        DEPENDS ${WEIGHTS} resource/embed.cmake
)

add_library(ApplicationSolver STATIC
        ${WEIGHTS_HEADER}
        src/Calibration.cpp
        src/FrontEnd.cpp
        src/PersonDetector.cpp
        src/Pronunciation.cpp
        src/SessionFactory.cpp
        src/SpeechSession.cpp
        src/Text.cpp
        src/pipeline/Beamformer.cpp
        src/pipeline/EchoCanceller.cpp
        src/pipeline/Stft.cpp
)
target_include_directories(ApplicationSolver PUBLIC include src PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
