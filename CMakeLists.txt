cmake_minimum_required(VERSION 3.16)
project(cognativeRadio VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Sql SerialPort)

add_executable(cognativeRadio
    main.cpp
    mainwindow.h
    mainwindow.cpp
    simulationengine.h
    simulationengine.cpp
    livegraphs.h
    livegraphs.cpp
    packet.h
    messenger.h
    messenger.cpp
    channelmonitor.h
    channelmonitor.cpp
    virtualesp32.h
    virtualesp32.cpp
    devicemonitor.h
    devicemonitor.cpp
    linkanalyzer.h
    linkanalyzer.cpp
    analysispage.h
    analysispage.cpp
    reportsdatabase.h
    reportsdatabase.cpp
    reportspage.h
    reportspage.cpp
    hardwareprotocol.h
    hardwareprotocol.cpp
    hardwarepage.h
    hardwarepage.cpp
    hardwarepage.h
    hardwareprotocol.h
    hardwarepage.cpp
    hardwareprotocol.cpp
    validationpage.cpp
    validationpage.h
)

target_link_libraries(cognativeRadio PRIVATE
    Qt6::Widgets
    Qt6::Charts
    Qt6::Sql
    Qt6::SerialPort
)
