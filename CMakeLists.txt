cmake_minimum_required(VERSION 3.17)
project( SprayerMods )
SET(CMAKE_CXX_STANDARD 20)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/build)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/build)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/build)

IF(${CMAKE_SYSTEM_PROCESSOR} MATCHES "x86_64")
  set(IS_JETSON FALSE)
  set(CUDA_LIB_NAME "lib64")
  set(OpenCV_Contrib_include "~/Desktop/")
  set(TENSORRT_VERSION "7.2.3.4") # Change to the version installed on your machine
  set(TENSORRT_INCLUDE "$ENV{HOME}/TensorRT-${TENSORRT_VERSION}/include")
  set(TENSORRT_LIBS "$ENV{HOME}/TensorRT-${TENSORRT_VERSION}/lib")
  set(NEMATODE_INCLUDE "$ENV{HOME}/NemaTode/include")
  set(SERIAL_INCLUDE "$ENV{HOME}/serial/include")
  set(USR_LIB "usr/local/lib")
ELSE()
  set(IS_JETSON TRUE)
  set(nlohmann_json_DIR "$ENV{HOME}/json/build")
  set(NemaTode_DIR "$ENV{HOME}/NemaTode/build/CMakeFiles/Export/_usr/local/share/NemaTode/cmake")
  set(serial_DIR "$ENV{HOME}/serial/build")
  set(OpenCV_Contrib_include "$ENV{HOME}/opencv_contrib/modules/optflow/include")
  set(JSON_INCLUDE "$ENV{HOME}/json/include")
  set(CUDA_LIB_NAME "lib64")
  set(TENSORRT_VERSION "7.1.3.1") # Change to the version installed on your machine
  set(TENSORRT_INCLUDE "/usr/include/aarch64-linux-gnu")
  set(TENSORRT_LIBS "/usr/lib/aarch64-linux-gnu")
  set(NEMATODE_INCLUDE "$ENV{HOME}/NemaTode/include")
  set(SERIAL_INCLUDE "$ENV{HOME}/serial/include")
  set(USR_LIB "/usr/local/lib")
ENDIF()

### Getting Source Files ###
file(GLOB_RECURSE SRC_FILES src/*.cpp modules/*.cpp src/*.hpp modules/*.h modules/*.hpp)
file(GLOB_RECURSE CUDA_FILES modules/*.cu)
set_source_files_properties(${CUDA_FILES} PROPERTIES LANGUAGE CUDA)
add_executable(Inference ${SRC_FILES} ${CUDA_FILES})
###

include_directories( ${CMAKE_CURRENT_BINARY_DIR}  ${GSTREAMER_INCLUDE_DIRS} ${TCAM_INCLUDE_DIRS}  )

SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread -fPIC -L/usr/local/cuda-11.2/${CUDA_LIB_NAME} -L${USR_LIB} -L${TENSORRT_LIBS} -lopencv_dnn")
Message("IS_JETSON: ${IS_JETSON}")


### Finding CUDA compiler ###
set(ENABLE_CUDA "TRUE")
enable_language(C)
enable_language(CXX)
include(CheckLanguage)
check_language(CUDA)
set_target_properties(Inference PROPERTIES CUDA_ARCHITECTURES "61;72")

if(CMAKE_CUDA_COMPILER AND ENABLE_CUDA)
  message("Enabling Cuda...")
  set(CUDA_ARCHITECTURES "Auto" CACHE STRING "\"Auto\" detects local machine GPU compute arch at runtime, \"Common\" and \"All\" cover common and entire subsets of architectures, \"Names\" is a list of architectures to enable by name, \"Numbers\" is a list of compute capabilities (version number) to enable")
  set_property(CACHE CUDA_ARCHITECTURES PROPERTY STRINGS "Auto" "Common" "All" "Kepler Maxwell Kepler+Tegra Maxwell+Tegra Pascal" "5.0 7.5 8.6")
  enable_language(CUDA)
  find_package(CUDA REQUIRED)
  cuda_select_nvcc_arch_flags(CUDA_ARCH_FLAGS ${CUDA_ARCHITECTURES})
  message(STATUS "Building with CUDA flags: " "${CUDA_ARCH_FLAGS}")
  if (NOT "arch=compute_70,code=sm_70" IN_LIST CUDA_ARCH_FLAGS AND NOT "arch=compute_72,code=sm_72" IN_LIST CUDA_ARCH_FLAGS AND NOT "arch=compute_75,code=sm_75" IN_LIST CUDA_ARCH_FLAGS AND NOT "arch=compute_80,code=sm_80" IN_LIST CUDA_ARCH_FLAGS AND NOT "arch=compute_86,code=sm_86" IN_LIST CUDA_ARCH_FLAGS)
    set(ENABLE_CUDNN_HALF "FALSE" CACHE BOOL "Enable CUDNN Half precision" FORCE)
    message(STATUS "Your setup does not supports half precision (it requires CC >= 7.0)")
  else()
    message(STATUS "Your setup supports half precision (it requires CC >= 7.0)")
  endif()
  set(CMAKE_CUDA_RUNTIME_LIBRARY "Static")
else()
  set(ENABLE_CUDA "FALSE" CACHE BOOL "Enable CUDA support" FORCE)
endif()
###

find_package(nlohmann_json 3.2.0 REQUIRED)
find_package(NemaTode REQUIRED CONFIG)
find_package(serial REQUIRED)
find_package(OpenCV REQUIRED)

if(CUDA_FOUND)
  message("Cuda Found")
endif()
if(OpenCV_FOUND)
  message("OpenCV Found at ${OpenCV_INCLUDE_DIRS}")
endif()

find_package(PkgConfig REQUIRED)
find_package(OpenCV REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0)
pkg_check_modules(TCAMLIB tcam)

target_include_directories(
  Inference PUBLIC
  ${OpenCV_Contrib_include}
  ${NEMATODE_INCLUDE}
  ${SERIAL_INCLUDE}
  ${JSON_INCLUDE}
  ${TENSORRT_INCLUDE}
  /usr/local/include 
  ${CUDA_INCLUDE_DIRS} 
  ${OpenCV_INCLUDE_DIRS} 
  ${CUDA_TOOLKIT_ROOT_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/modules 
  ${CMAKE_CURRENT_BINARY_DIR}  
  ${GSTREAMER_INCLUDE_DIRS}
  ${TCAM_INCLUDE_DIRS}  
)

find_library(libnvinferso NAMES libnvinfer.so PATHS ${TENSORRT_LIBS})

add_definitions(${GSTREAMER_CFLAGS_OTHER})  

target_link_libraries(
  Inference 
  NemaTode::NemaTode 
  serial 
  cudart 
  cublas 
  "stdc++fs"
  ${OpenCV_LIBS} 
  ${Asio_LIBS}
  ${libnvinferso}
  ${TCAMLIB_LIBRARIES} 
  ${GSTREAMER_LIBRARIES}
  nvinfer
  nvinfer_plugin
  nvcaffe_parser
  )
  
