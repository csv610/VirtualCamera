cmake_minimum_required(VERSION 3.19)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
project(vircam)

find_package(PkgConfig)
pkg_check_modules(PC_ZeroMQ QUIET zmq)

## use the hint from above to find where 'zmq.hpp' is located
find_path(ZeroMQ_INCLUDE_DIR
        NAMES zmq.hpp
        PATHS ${PC_ZeroMQ_INCLUDE_DIRS}
        )

## use the hint from about to find the location of libzmq
find_library(ZeroMQ_LIBRARY
        NAMES zmq
        PATHS ${PC_ZeroMQ_LIBRARY_DIRS}
        )

set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Ofast")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_EXE_LINKER_FLAGS "-framework Cocoa -framework AppKit -framework CoreData -framework Foundation -framework AVFoundation -framework CoreVideo -framework CoreMedia")

find_package(OpenCV REQUIRED)

set(CPP_SRC main_obsvircam.mm)
file( GLOB YUV_SRC ./libyuv/source/*.cc)

IF (APPLE)
	set(OBJC_SRC ./server/OBSDALMachServer.mm VirtualCamera.mm)
	set_source_files_properties(${OBJC_SRC} PROPERTIES COMPILE_FLAGS -fobjc-arc)
ENDIF ()

set(CAMLIB /Users/csverma/Github/cvMEDIA-189/availvideodriver/obs_virtualcam/libcam.a)

add_executable(obs_cam  ${CPP_SRC} ${OBJC_SRC} ${YUV_SRC} )
include_directories(obs_cam  ./libyuv/include ${OpenCV_INCLUDE_DIRS} ${ZeroMQ_INCLUDE_DIR})
target_link_libraries(obs_cam ${OpenCV_LIBRARIES}  ${ZeroMQ_LIBRARY})

add_executable(vircam  example_obscamera.cpp OBSCamera.cpp)
include_directories(vircam  ./libyuv/include ${OpenCV_INCLUDE_DIRS} ${ZeroMQ_INCLUDE_DIR} )
target_link_libraries(vircam ${OpenCV_LIBRARIES} ${ZeroMQ_LIBRARY})

