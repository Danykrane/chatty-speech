add_executable(chatty_gui MACOSX_BUNDLE src/main.cpp)
target_link_libraries(chatty_gui ApplicationViews)
set_target_properties(chatty_gui PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER com.chatty.speech
        MACOSX_BUNDLE_BUNDLE_NAME "Chatty Speech"
)
