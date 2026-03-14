cmake_minimum_required(VERSION 3.24)

project(VPNBypass
    VERSION 1.0.0
    DESCRIPTION "VPN + DPI Bypass Manager"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(WIN32)
    set(CMAKE_WIN32_EXECUTABLE ON)
endif()

# Qt6 configuration
find_package(Qt6 COMPONENTS
    Core
    Gui
    Widgets
    Network
    Concurrent
    REQUIRED
)

# Source files
set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/Logger.h
    src/Logger.cpp
    src/SingBoxCore.h
    src/SingBoxCore.cpp
    src/DpiBypassManager.h
    src/DpiBypassManager.cpp
    src/KernelManager.h
    src/KernelManager.cpp
    src/Profile.h
    src/Profile.cpp
    src/ProfileManager.h
    src/ProfileManager.cpp
    src/SettingsDialog.h
    src/SettingsDialog.cpp
    src/ImportDialog.h
    src/ImportDialog.cpp
    src/LatencyTester.h
    src/LatencyTester.cpp
    src/SubscriptionManager.h
    src/SubscriptionManager.cpp
    src/RoutingEditor.h
    src/RoutingEditor.cpp
    src/ProfileEditor.h
    src/ProfileEditor.cpp
    src/BinaryManager.h
    src/BinaryManager.cpp
    src/SystemIntegrator.h
    src/SystemIntegrator.cpp
    src/AdvancedFeatures.h
    src/AdvancedFeatures.cpp
    src/UpdateManager.h
    src/UpdateManager.cpp
    src/PerformanceMonitor.h
    src/PerformanceMonitor.cpp
    src/StatsPanel.h
    src/StatsPanel.cpp
    src/resources.qrc
)

# Create executable
add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Windows specific settings
if(WIN32)
    target_link_libraries(${PROJECT_NAME} shell32 ole32)
endif()
