add_library(ApplicationHandlers STATIC
        resource/handlers_sql.qrc
        src/Database.cpp
        src/RecordingsHandler.cpp
        src/UtterancesHandler.cpp
)
set_target_properties(ApplicationHandlers PROPERTIES AUTORCC ON)
target_include_directories(ApplicationHandlers PUBLIC include)
target_link_libraries(ApplicationHandlers PUBLIC ApplicationSolver Qt6::Core Qt6::Sql)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
