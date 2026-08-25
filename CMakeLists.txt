# CMake 4 는 3.5 미만 호환을 없앴다. 2.8.11 로 두면 configure 조차 안 된다.
# 3.16 은 Qt6 가 요구하는 최소값이기도 하다.
cmake_minimum_required(VERSION 3.16 FATAL_ERROR)

project(QTAV)

# 빌드 타입을 안 주면 최적화도 NDEBUG 도 안 걸린다. 단일 설정 생성기에서는
# 조용히 그렇게 되므로 기본을 정해 둔다.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "build type" FORCE)
  message(STATUS "CMAKE_BUILD_TYPE not set - defaulting to Release")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(QTAV_MAJOR 1)
set(QTAV_MINOR 13)
set(QTAV_PATCH 0)
set(PROJECT_VERSION ${QTAV_MAJOR}.${QTAV_MINOR}.${QTAV_PATCH})
set(SO_VERSION ${QTAV_MAJOR})

# Qt6 는 C++17 이 필요하다. REQUIRED 만 켜 두고 표준을 안 정해 놨었다
if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(POLICY CMP0063) # visibility. since 3.3
  cmake_policy(SET CMP0063 NEW)
endif()
if(POLICY CMP0071)
  cmake_policy(SET CMP0071 NEW)
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden) #use with -fdata-sections -ffunction-sections to reduce target size
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(MacroUtils)

execute_process(COMMAND uname OUTPUT_VARIABLE uname)
if (uname MATCHES "^MSYS" OR uname MATCHES "^MINGW")
	execute_process(COMMAND cygpath -m / OUTPUT_VARIABLE MSYS_ROOT OUTPUT_STRIP_TRAILING_WHITESPACE)
	message(${MSYS_ROOT})
	set(FFMPEG_DIR ${MSYS_ROOT}mingw64 CACHE PATH "path to the ffmpeg build")
	# -fpermissive 는 뺐다. FFmpeg 5.0 에서 const 가 된 반환형(avcodec_find_*,
	# av_find_input_format, av_guess_format)을 받는 자리를 전부 const 로 고쳤다.
	# 다시 켜야 할 것 같으면 그 자리를 고치는 게 맞다 - 켜 두면 새로 들어온
	# const 위반이 경고로 묻힌다.
	#
	# 플래그는 **덮어쓰지 않고 붙인다.** 통째로 넣으면 -O2 와 -DNDEBUG 가
	# 날아가 릴리스가 최적화 없이 빌드된다.
else()
	set(FFMPEG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/3rd/ffmpeg CACHE PATH "path to the ffmpeg build")
endif()

# **하위 디렉터리를 인클루드 경로에 넣으면 안 된다.**
#
# libavutil 안에는 time.h, error.h, common.h, log.h, mem.h, file.h 가 있다.
# 그 디렉터리가 -I 로 들어가면 표준 <time.h> 자리에 FFmpeg 것이 잡혀서,
# <ctime> 이 clock_t / time / mktime 을 못 찾고 무너진다(GCC 16 + Qt6 의
# <chrono> 가 <ctime> 을 타고 들어온다).
#
# FFmpeg 은 <libavutil/time.h> 로 부르는 규약이고 QtAV 도 그렇게 쓴다.
# 그러므로 필요한 것은 include 하나뿐이다.
set(FFMPEG_INCLUDE_DIRS     ${FFMPEG_DIR}/include)
set(AVCODEC_INCLUDE_DIRS    ${FFMPEG_DIR}/include)
set(AVDEVICE_INCLUDE_DIRS   ${FFMPEG_DIR}/include)
set(AVFILTER_INCLUDE_DIRS   ${FFMPEG_DIR}/include)
set(AVFORMAT_INCLUDE_DIRS   ${FFMPEG_DIR}/include)
set(AVUTIL_INCLUDE_DIRS     ${FFMPEG_DIR}/include)
set(SWSCALE_INCLUDE_DIRS    ${FFMPEG_DIR}/include)
set(SWRESAMPLE_INCLUDE_DIRS ${FFMPEG_DIR}/include)

set(AVCODEC_LIBRARIES       ${FFMPEG_DIR}/lib/libavcodec.dll.a)
set(AVDEVICE_LIBRARIES      ${FFMPEG_DIR}/lib/libavdevice.dll.a)
set(AVFILTER_LIBRARIES      ${FFMPEG_DIR}/lib/libavfilter.dll.a)
set(AVFORMAT_LIBRARIES      ${FFMPEG_DIR}/lib/libavformat.dll.a)
set(AVUTIL_LIBRARIES        ${FFMPEG_DIR}/lib/libavutil.dll.a)
set(SWRESAMPLE_LIBRARIES    ${FFMPEG_DIR}/lib/libswresample.dll.a)
set(SWSCALE_LIBRARIES       ${FFMPEG_DIR}/lib/libswscale.dll.a)

find_package(FFmpeg REQUIRED COMPONENTS AVCODEC
                                        AVDEVICE
                                        AVFILTER
                                        AVFORMAT
                                        AVUTIL
                                        SWSCALE
                                        SWRESAMPLE
)

option(BUILD_EXAMPLES "Build examples" OFF)
option(BUILD_PLAYERS "Build players" OFF)
option(BUILD_TESTS "Build tests" OFF)
option(BUILD_QT6OPENGL "Build with Qt6 OpenGL module" ON)
option(BUILD_QML "Build QML interfaces" OFF)

list(APPEND CMAKE_FIND_ROOT_PATH ${QTDIR})

find_package(Qt6 COMPONENTS Core Widgets Sql Qml Core5Compat OpenGL REQUIRED)
get_target_property(qmake Qt6::qmake LOCATION)
execute_process(
    COMMAND ${qmake} -query QT_INSTALL_HEADERS
    OUTPUT_VARIABLE QT_INSTALL_HEADERS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${qmake} -query QT_INSTALL_LIBS
    OUTPUT_VARIABLE QT_INSTALL_LIBS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${qmake} -query QT_INSTALL_BINS
    OUTPUT_VARIABLE QT_INSTALL_BINS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${qmake} -query QT_INSTALL_QML
    OUTPUT_VARIABLE QT_INSTALL_QML
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${qmake} -query QT_INSTALL_PREFIX
    OUTPUT_VARIABLE QT_INSTALL_PREFIX
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${QT6_CFLAGS}")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(POLICY CMP0063) # visibility. since 3.3
  cmake_policy(SET CMP0063 NEW)
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden) #use with -fdata-sections -ffunction-sections to reduce target size
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# Find includes in corresponding build directories
set(CMAKE_INCLUDE_CURRENT_DIR ON) # for .moc
# Instruct CMake to run moc automatically when needed.
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(QTAV_INSTALL_HEADERS ${CMAKE_INSTALL_PREFIX}/include)
  set(QTAV_INSTALL_LIBS ${CMAKE_INSTALL_PREFIX}/lib)
  set(QTAV_INSTALL_BINS ${CMAKE_INSTALL_PREFIX}/bin)
  set(QTAV_INSTALL_QML ${QTAV_INSTALL_LIBS}/qml)
else()
  set(CMAKE_INSTALL_PREFIX ${QT_INSTALL_PREFIX} CACHE PATH "default install path" FORCE)
  set(QTAV_INSTALL_HEADERS ${QT_INSTALL_HEADERS})
  set(QTAV_INSTALL_LIBS ${QT_INSTALL_LIBS})
  set(QTAV_INSTALL_BINS ${QT_INSTALL_BINS})
  set(QTAV_INSTALL_QML ${QT_INSTALL_QML})
endif()

message(STATUS "Qt version: ${Qt6Core_VERSION_STRING}")
message(STATUS "Qt prefix: ${QT_INSTALL_PREFIX}")
message(STATUS "QtAV headers prefix: ${QTAV_INSTALL_HEADERS}")
message(STATUS "QtAV libs prefix: ${QTAV_INSTALL_LIBS}")
message(STATUS "QtAV bins prefix: ${QTAV_INSTALL_BINS}")
message(STATUS "QtAV qml prefix: ${QTAV_INSTALL_QML}")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

#set(CMAKE_DEBUG_POSTFIX d)

install(FILES
  cmake/FindQtAV.cmake
  DESTINATION ${QTAV_INSTALL_LIBS}/cmake
)

if(CMAKE_GENERATOR MATCHES "Visual Studio.*")
  set(UCRT_INCLUDE $ENV{UniversalCRTSDKDir}Include\\$ENV{UCRTVersion}\\ucrt)
  set(VC_ARCH $ENV{Platform})
  if(NOT VC_ARCH)
    set(VC_ARCH x86)
  endif()
  set(UCRT_LIB $ENV{UniversalCRTSDKDir}Lib\\$ENV{UCRTVersion}\\ucrt\\${VC_ARCH})
  if(EXISTS ${UCRT_INCLUDE})
  message("VS project. ucrt: ${UCRT_LIB}")
    include_directories(${UCRT_INCLUDE})
    link_libraries(${CMAKE_LIBRARY_PATH_FLAG}${UCRT_LIB})
  endif()
endif()

add_subdirectory(src)

if(Qt6Widgets_FOUND)
  add_subdirectory(widgets)
endif()

if(BUILD_QML)
  find_package(Qt6 COMPONENTS Qml Quick)
  if(Qt6Qml_FOUND AND Qt6Quick_FOUND)
      #add_subdirectory(qml)
  endif()
endif()

if(BUILD_EXAMPLES OR BUILD_PLAYERS)
  add_subdirectory(examples)
endif()


