cmake_minimum_required(VERSION 3.10.2)

# Add 16 KB page size support
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384")

# Allow deprecated 'register' keyword
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-register")

add_library( djvulibrejni

             SHARED

             src/main/cpp/jni.cpp )

include_directories( src/main/cpp )

add_definitions( -DHAVE_CONFIG_H )

# one day we will be able to replace those lines with find_library(djvulibre-lib djvulibre)
add_library(djvulibre SHARED IMPORTED)
# Use the libdjvu project's output directory
get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
set(DJVU_TARGET "${PROJECT_ROOT}/libdjvu/build/intermediates/cxx/${CMAKE_BUILD_TYPE}/4m1f6u2g/obj/${ANDROID_ABI}/libdjvu.so")
include_directories(libdjvu/src/main/cpp)
set_target_properties(djvulibre PROPERTIES IMPORTED_LOCATION ${DJVU_TARGET})

find_library( log-lib log )
find_library( android-lib android )
find_library( jnigraphics-lib jnigraphics )

target_link_libraries( djvulibrejni ${log-lib} ${android-lib} ${jnigraphics-lib} djvulibre )
