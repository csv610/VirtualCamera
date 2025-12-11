cmake_minimum_required(VERSION 3.18)

project(ImageCapture)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "-O3 -DNDEBUG -DWITH_OPENCL=ON -DWITH_GSTREAMER=ON")
set(THREADS_PREFER_PTHREAD_FLAG ON)

set(GLX_INCLUDE_DIR /opt/X11/include)

find_package( OpenCV REQUIRED)
find_package( OpenCL REQUIRED)
find_package( GTest REQUIRED)
find_package(Threads REQUIRED)

find_path(AVCODEC_INCLUDE_DIR libavcodec/avcodec.h)
find_library(AVCODEC_LIBRARY avcodec)

find_path(AVFORMAT_INCLUDE_DIR libavformat/avformat.h)
find_library(AVFORMAT_LIBRARY avformat)

find_path(AVUTIL_INCLUDE_DIR libavutil/avutil.h)
find_library(AVUTIL_LIBRARY avutil)

find_path(AVDEVICE_INCLUDE_DIR libavdevice/avdevice.h)
find_library(AVDEVICE_LIBRARY avdevice)

find_path(AVSWSCALE_INCLUDE_DIR libswscale/swscale.h)
find_library(AVSWSCALE_LIBRARY swscale)

set(ffmpeg_path "/usr/local/Cellar/ffmpeg/4.3.2")
set(prefix "${ffmpeg_path}")
set(exec_prefix "${prefix}")
set(libdir "${exec_prefix}/lib")
set(FFMPEG_PREFIX "${ffmpeg_path}")
set(FFMPEG_EXEC_PREFIX "${ffmpeg_path}")
set(FFMPEG_LIBDIR "${exec_prefix}/lib")
set(FFMPEG_INCLUDE_DIRS "${prefix}/include")
set(FFMPEG_LIBRARIES "-L${FFMPEG_LIBDIR} -lavcodec -lavformat -lpostproc -lavdevice -lavresample -lswresample -lavfilter -lavutil -lswscale")

add_executable( ipcam  IPCamera.cpp main_ipcamera.cpp)
include_directories( ipcam  ${FFMPEG_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries( ipcam ${FFMPEG_LIBRARIES} ${OpenCV_LIBRARIES})

