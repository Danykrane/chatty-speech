add_library(ApplicationModels STATIC
        src/AudioFile.cpp
        src/SpeakerEncoder.cpp
        src/SpeechRecognizer.cpp
        src/SpeechSynthesizer.cpp
)
target_include_directories(ApplicationModels PUBLIC include)
target_link_libraries(ApplicationModels PUBLIC ApplicationSolver PRIVATE SherpaOnnx SndFile::sndfile)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
