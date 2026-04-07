cmake_minimum_required(VERSION 3.16)
project(imgproc LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(IMGPROC_BUILD_GUI "Build Qt GUI (Qt6/Qt5 Widgets)" ON)

if (WIN32)
  enable_language(RC)
endif()

if (WIN32)
  set(IMGPROC_ICON_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../参考资料/icon.ico")
  set(IMGPROC_ICON_DEST "${CMAKE_CURRENT_BINARY_DIR}/imgproc_icon.ico")

  set(IMGPROC_GUI_ICON_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../参考资料/icon.ico")
  set(IMGPROC_GUI_ICON_DEST "${CMAKE_CURRENT_BINARY_DIR}/imgproc_gui_icon.ico")

  if (EXISTS "${IMGPROC_ICON_SOURCE}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${IMGPROC_ICON_SOURCE}" "${IMGPROC_ICON_DEST}")
    file(TO_CMAKE_PATH "${IMGPROC_ICON_DEST}" IMGPROC_ICON_DEST_CMAKE)
    set(ICON_PATH "${IMGPROC_ICON_DEST_CMAKE}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/res/app.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/app.rc" @ONLY)
    set(IMGPROC_APP_RC "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
  else()
    message(STATUS "icon.ico not found at: ${IMGPROC_ICON_SOURCE} (skip app icon)")
  endif()

  if (EXISTS "${IMGPROC_GUI_ICON_SOURCE}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${IMGPROC_GUI_ICON_SOURCE}" "${IMGPROC_GUI_ICON_DEST}")
    file(TO_CMAKE_PATH "${IMGPROC_GUI_ICON_DEST}" IMGPROC_GUI_ICON_DEST_CMAKE)
    set(ICON_GUI_PATH "${IMGPROC_GUI_ICON_DEST_CMAKE}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/res/app_gui.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/app_gui.rc" @ONLY)
    set(IMGPROC_GUI_APP_RC "${CMAKE_CURRENT_BINARY_DIR}/app_gui.rc")
  else()
    message(STATUS "GUI icon not found at: ${IMGPROC_GUI_ICON_SOURCE} (skip gui icon)")
  endif()
endif()

add_library(imgproc_core
  src/pnm.cpp
  src/filters.cpp
  src/png_wic.cpp
)

target_include_directories(imgproc_core PUBLIC src)

if (WIN32)
  target_link_libraries(imgproc_core PUBLIC windowscodecs ole32)
endif()

add_executable(imgproc
  src/main.cpp
)
if (WIN32 AND DEFINED IMGPROC_APP_RC)
  target_sources(imgproc PRIVATE "${IMGPROC_APP_RC}")
endif()
target_link_libraries(imgproc PRIVATE imgproc_core)

if (IMGPROC_BUILD_GUI)
  find_package(Qt6 COMPONENTS Widgets QUIET)
  if (Qt6_FOUND)
    set(_imgproc_qt_target Qt6::Widgets)
    message(STATUS "Qt6 Widgets found: ${Qt6_DIR}")
  else()
    find_package(Qt5 COMPONENTS Widgets QUIET)
    if (Qt5_FOUND)
      set(_imgproc_qt_target Qt5::Widgets)
      message(STATUS "Qt5 Widgets found: ${Qt5_DIR}")
    endif()
  endif()

  if (DEFINED _imgproc_qt_target)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)
    add_executable(imgproc_gui WIN32
      gui/main.cpp
      gui/main_window.h
      gui/main_window.cpp
    )
    if (WIN32 AND DEFINED IMGPROC_GUI_APP_RC)
      target_sources(imgproc_gui PRIVATE "${IMGPROC_GUI_APP_RC}")
    endif()
    target_link_libraries(imgproc_gui PRIVATE imgproc_core ${_imgproc_qt_target})
  else()
    message(STATUS "Qt Widgets not found; imgproc_gui will not be built. Set CMAKE_PREFIX_PATH to your Qt installation.")
  endif()
endif()
