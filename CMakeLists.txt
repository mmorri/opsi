cmake_minimum_required(VERSION 3.21)
project(opsi LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB opsi_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM opsi_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(opsi_core STATIC ${opsi_sources})
target_include_directories(opsi_core PUBLIC src)
target_link_libraries(opsi_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
target_compile_options(opsi_core PUBLIC -Wall -Wextra)

add_executable(opsi src/main.cpp src/resources.qrc)
target_link_libraries(opsi PRIVATE opsi_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(opsi_tests tests/opsi_tests.cpp src/resources.qrc)
target_link_libraries(opsi_tests PRIVATE opsi_core Qt6::Test)
add_test(NAME opsi_tests COMMAND opsi_tests)
set_tests_properties(opsi_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS opsi RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/opsi.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/opsi.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/opsi)
add_test(NAME migration COMMAND python3 ${CMAKE_SOURCE_DIR}/tests/pack.py $<TARGET_FILE:opsi>)
