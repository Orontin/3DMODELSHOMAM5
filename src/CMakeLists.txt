cmake_minimum_required(VERSION 3.16)
project(3DMODELSHOMAM5 LANGUAGES CXX)

# Включаем C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# В Qt6 qt_standard_project_setup сам включает AUTOMOC/AUTOUIC/AUTORCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Ищем Qt6
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Xml)

# В Qt6 используется qt_add_executable
qt_add_executable(3DMODELSHOMAM5
    main.cpp

)

# Линкуем библиотеки Qt6
target_link_libraries(3DMODELSHOMAM5 PRIVATE Qt6::Core Qt6::Xml)

# Флаг UTF-8 для MSVC, чтобы русский текст в qCritical не ломался на этапе компиляции
if(MSVC)
    target_compile_options(3DMODELSHOMAM5 PRIVATE /utf-8)
endif()

include(GNUInstallDirs)

install(TARGETS 3DMODELSHOMAM5
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
