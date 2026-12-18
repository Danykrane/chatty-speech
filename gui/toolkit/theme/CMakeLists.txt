add_library(GuiToolkitTheme STATIC
        src/Palette.cpp
        src/ThemeLoader.cpp
        ${PROJECT_SOURCE_DIR}/resources/fonts/noto_sans.qrc
        ${PROJECT_SOURCE_DIR}/resources/themes/SatelliteDark/SatelliteDark.qrc
        ${PROJECT_SOURCE_DIR}/resources/themes/SatelliteLight/SatelliteLight.qrc
)
set_target_properties(GuiToolkitTheme PROPERTIES AUTORCC ON)
target_include_directories(GuiToolkitTheme PUBLIC include)
target_link_libraries(GuiToolkitTheme PUBLIC Qt6::Widgets)
