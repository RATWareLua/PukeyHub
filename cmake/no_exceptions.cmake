# Fails if the sources use C++ exceptions, SEH or thread_local: a manually mapped DLL has no tables for them.
# The compiler rejects only try/catch (C4530), "throw" and "__try" would pass unnoticed.
# cmake -DROOT=<project folder> -P no_exceptions.cmake
cmake_minimum_required(VERSION 3.25)
string(JOIN "|" words throw try catch __try __except __finally __leave thread_local RaiseException
  SetUnhandledExceptionFilter AddVectoredExceptionHandler _set_se_translator)
set(forbidden "(^|[^A-Za-z0-9_])(${words})([^A-Za-z0-9_]|$)")
file(GLOB_RECURSE sources ${ROOT}/src/*.cc ${ROOT}/src/*.hh ${ROOT}/src/*.hpp ${ROOT}/tests/*.cc ${ROOT}/tests/*.hh
  ${ROOT}/tools/*.cc ${ROOT}/tools/*.hh)
list(LENGTH sources count)
if(count EQUAL 0)
  message(FATAL_ERROR "no sources in '${ROOT}'")
endif()
set(failures 0)
foreach(source IN LISTS sources)
  file(STRINGS ${source} lines REGEX "${forbidden}" ENCODING UTF-8)
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "\"([^\"\\\\]|\\\\.)*\"" "\"\"" code "${line}")
    string(REGEX REPLACE "//.*" "" code "${code}")
    if(code MATCHES "${forbidden}")
      message(SEND_ERROR "${source}: ${line}")
      math(EXPR failures "${failures} + 1")
    endif()
  endforeach()
endforeach()
if(failures EQUAL 0)
  message(STATUS "no exceptions in ${count} files")
endif()
