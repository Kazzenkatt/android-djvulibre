# Sets the minimum version of CMake required to build the native
# library. You should either keep the default value or only pass a
# value of 3.4.0 or lower.

cmake_minimum_required(VERSION 3.4.1)

# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
# You can define multiple libraries, and CMake builds it for you.
# Gradle automatically packages shared libraries with your APK.

add_library( # Sets the name of the library.
             djvulibrejni

             # Sets the library as a shared library.
             SHARED

             # Provides a relative path to your source file(s).
             # Associated headers in the same location as their source
             # file are automatically included.
             src/main/cpp/jni.cpp )

include_directories(src/main/cpp)

add_definitions(-DHAVE_CONFIG_H -DHAVE_STDINT_H -DDIR_DATADIR="./" -DHAVE_WCHAR_T -DHAVE_DIRENT_H -DHAVE_MBSTATE_T -DHAVE_WCRTOMB -DHAVE_STDINCLUDES -DHAVE_MEMCPY -DHAVE_STRCHR -DHAVE_EXCEPTIONS -DHAVE_PTHREAD -DUNIX -DHAVE_STRERROR -fexceptions)

# one day we will be able to replace those lines with find_library(djvulibre-lib djvulibre)
add_library(djvulibre SHARED IMPORTED)
string(REPLACE "/android-djvulibre/intermediates/" "/libdjvu/intermediates/" DJVU_TARGET "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/libdjvu.so")
include_directories(libdjvu/src/main/cpp)
set_target_properties(djvulibre PROPERTIES IMPORTED_LOCATION ${DJVU_TARGET})

# Searches for a specified prebuilt library and stores the path as a
# variable. Because system libraries are included in the search path by
# default, you only need to specify the name of the public NDK library
# you want to add. CMake verifies that the library exists before
# completing its build.

find_library( # Sets the name of the path variable.
              log-lib

              # Specifies the name of the NDK library that
              # you want CMake to locate.
              log )

# Specifies libraries CMake should link to your target library. You
# can link multiple libraries, such as libraries you define in the
# build script, prebuilt third-party libraries, or system libraries.

target_link_libraries( # Specifies the target library.
                       djvulibrejni

                       # Links the target library to the log library
                       # included in the NDK.
                       ${log-lib} djvulibre)

