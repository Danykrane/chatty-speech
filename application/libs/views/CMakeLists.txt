add_library(ApplicationViews STATIC
        include/ConversationWidget.hpp
        include/SpeechWorker.hpp
        src/ConversationWidget.cpp
        src/SpeechWorker.cpp
)
set_target_properties(ApplicationViews PROPERTIES AUTOMOC ON)
target_include_directories(ApplicationViews PUBLIC include)
target_link_libraries(ApplicationViews
        PUBLIC ApplicationHandlers ApplicationModels GuiToolkitTheme Qt6::Widgets
        PRIVATE Qt6::Multimedia
)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
