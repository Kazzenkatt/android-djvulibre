# Sets the minimum version of CMake required to build the native
# library. You should either keep the default value or only pass a
# value of 3.4.0 or lower.

cmake_minimum_required(VERSION 3.4.1)

# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
# You can define multiple libraries, and CMake builds it for you.
# Gradle automatically packages shared libraries with your APK.

add_library( # Sets the name of the library.
             djvu

             # Sets the library as a shared library.
             SHARED

             # Provides a relative path to your source file(s).
             # Associated headers in the same location as their source
             # file are automatically included.
             src/main/cpp//GPixmap.cpp
             src/main/cpp//atomic.cpp
             src/main/cpp//JB2EncodeCodec.cpp
             src/main/cpp//DataPool.cpp
             src/main/cpp//ZPCodec.cpp
             src/main/cpp//GScaler.cpp
             src/main/cpp//JPEGDecoder.cpp
             src/main/cpp//DjVuDumpHelper.cpp
             src/main/cpp//DjVuGlobalMemory.cpp
             src/main/cpp//DjVuToPS.cpp
             src/main/cpp//IW44Image.cpp
             src/main/cpp//DjVuPort.cpp
             src/main/cpp//GString.cpp
             src/main/cpp//GURL.cpp
             src/main/cpp//GUnicode.cpp
             src/main/cpp//ByteStream.cpp
             src/main/cpp//MMX.cpp
             src/main/cpp//DjVuDocument.cpp
             src/main/cpp//GMapAreas.cpp
             src/main/cpp//DjVmNav.cpp
             src/main/cpp//DjVuFileCache.cpp
             src/main/cpp//DjVuNavDir.cpp
             src/main/cpp//DjVuText.cpp
             src/main/cpp//DjVuGlobal.cpp
             src/main/cpp//GException.cpp
             src/main/cpp//miniexp.cpp
             src/main/cpp//GSmartPointer.cpp
             src/main/cpp//MMRDecoder.cpp
             src/main/cpp//DjVuPalette.cpp
             src/main/cpp//DjVuMessage.cpp
             src/main/cpp//DjVuFile.cpp
             src/main/cpp//UnicodeByteStream.cpp
             src/main/cpp//DjVmDoc.cpp
             src/main/cpp//DjVuErrorList.cpp
             src/main/cpp//DjVuAnno.cpp
             src/main/cpp//DjVmDir0.cpp
             src/main/cpp//XMLParser.cpp
             src/main/cpp//DjVuInfo.cpp
             src/main/cpp//XMLTags.cpp
             src/main/cpp//GBitmap.cpp
             src/main/cpp//DjVmDir.cpp
             src/main/cpp//GIFFManager.cpp
             src/main/cpp//DjVuMessageLite.cpp
             src/main/cpp//GRect.cpp
             src/main/cpp//GOS.cpp
             src/main/cpp//DjVuDocEditor.cpp
             src/main/cpp//Arrays.cpp
             src/main/cpp//BSByteStream.cpp
             src/main/cpp//GContainer.cpp
             src/main/cpp//IW44EncodeCodec.cpp
             src/main/cpp//ddjvuapi.cpp
             src/main/cpp//DjVuImage.cpp
             src/main/cpp//debug.cpp
             src/main/cpp//JB2Image.cpp
             src/main/cpp//IFFByteStream.cpp
             src/main/cpp//BSEncodeByteStream.cpp
             src/main/cpp//GThreads.cpp )

include_directories(src/main/cpp src/main/cpp/include)

add_definitions(-DHAVE_CONFIG_H -DHAVE_STDINT_H -DDIR_DATADIR="./" -DHAVE_WCHAR_T -DHAVE_DIRENT_H -DHAVE_MBSTATE_T -DHAVE_WCRTOMB -DHAVE_STDINCLUDES -DHAVE_MEMCPY -DHAVE_STRCHR -DHAVE_EXCEPTIONS -DHAVE_PTHREAD -DUNIX -DHAVE_STRERROR -fexceptions)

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
                       djvu

                       # Links the target library to the log library
                       # included in the NDK.
                       ${log-lib} )

