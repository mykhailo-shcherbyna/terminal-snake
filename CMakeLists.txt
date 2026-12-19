cmake_minimum_required(VERSION 3.16)

project(TerminalSnake LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# std::thread needs the system's thread library (pthread on Linux)
find_package(Threads REQUIRED)

add_executable(${PROJECT_NAME}
    main.cpp

    include/Snake.h
    include/Point.h
    include/Direction.h
    include/Grid.h
    include/Terminal.h
    include/Game.h
)

target_include_directories(${PROJECT_NAME}
    PRIVATE include
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE Threads::Threads
)

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
