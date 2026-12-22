# IxodesFlags.cmake: warnings, hardening and sanitizers for C/C++ targets.
# Compilers: MSVC (cl), clang-cl and Clang (GNU driver). CMake counts clang-cl as MSVC.
#
# Usage:
#   list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
#   include(IxodesFlags)
#   ix_apply_flags(my_target)
#   ix_apply_flags(cpu_gate NO_ISA_BASELINE)   # a target that checks the CPU at start
#
# Controls (cache variables, set in presets or with -D):
#   IX_WARNINGS_AS_ERRORS  ON/OFF  /WX or -Werror (development/CI, not a distributed build)
#   IX_HARDENING           ON/OFF  hardening (ON by default)
#   IX_X64_BASELINE        SSE4.2 (default) | "": minimal instruction set, only for x86-64
#       targets: MSVC /arch:SSE4.2, Clang -march=x86-64-v2 (SSE4.2 + POPCNT). AVX2 only in
#       kernels chosen by CPUID; AVX-512 is not used. Other architectures are not affected
#       (AArch64: NEON is the base set anyway).
#   IX_SANITIZER           ""|address|hwaddress|thread|memory
#       MSVC:     address: /fsanitize=address (MSVC has no UBSan)
#       clang-cl: address: ASan + UBSan in trap mode (without the UBSan runtime)
#       Clang:    address: ASan + UBSan; hwaddress: HWASan + UBSan (trap), AArch64
#                 (Android arm64-v8a: ASan is obsolete there, use HWASan); thread/memory only
#                 on Linux and other non-Windows systems
#
# The target OS and architecture may be any (Windows, Linux, Android, ...; x86-64, AArch64, ARMv7, ...).
# The architecture is found from macros of the compiler itself (IX_TARGET_ARCH), not from
# CMAKE_SYSTEM_PROCESSOR: without cross-compiling that one describes the host (Visual Studio with
# -A ARM64 on an x64 machine gives AMD64).
#
# Flags the compiler lacks are dropped by check_*_compiler_flag.
include_guard(GLOBAL)
include(CheckCCompilerFlag)
include(CheckCXXCompilerFlag)

option(IX_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(IX_HARDENING "Enable hardening flags" ON)
set(IX_X64_BASELINE "SSE4.2" CACHE STRING "x64 ISA baseline: SSE4.2 or empty for compiler default")
set(IX_SANITIZER "" CACHE STRING "Sanitizer: empty, address, hwaddress, thread or memory")
set_property(CACHE IX_SANITIZER PROPERTY STRINGS "" address hwaddress thread memory)

get_property(_ix_languages GLOBAL PROPERTY ENABLED_LANGUAGES)

# ---- Target architecture: x86_64 | x86 | aarch64 | arm | other ------------------------
# A trial compilation with the toolchain flags (Android NDK, -A ARM64, --target=...). ARM64EC
# defines _M_X64 too, so it counts as other: neither x86 nor AArch64 flags are meant for it.
include(CheckCSourceCompiles)
include(CheckCXXSourceCompiles)
macro(_ix_arch_probe name condition)
  if(_ix_arch STREQUAL "other")
    set(_ix_src "#if !(${condition})\n#error not ${name}\n#endif\nint main(void) { return 0; }\n")
    if("C" IN_LIST _ix_languages)
      check_c_source_compiles("${_ix_src}" IX_ARCH_IS_${name})
    else()
      check_cxx_source_compiles("${_ix_src}" IX_ARCH_IS_${name})
    endif()
    if(IX_ARCH_IS_${name})
      set(_ix_arch "${name}")
    endif()
  endif()
endmacro()
set(_ix_arch "other")
_ix_arch_probe(x86_64 "(defined(__x86_64__) || defined(_M_X64)) && !defined(_M_ARM64EC)")
_ix_arch_probe(x86 "defined(__i386__) || defined(_M_IX86)")
_ix_arch_probe(aarch64 "defined(__aarch64__) || defined(_M_ARM64)")
_ix_arch_probe(arm "defined(__arm__) || defined(_M_ARM)")
set(IX_TARGET_ARCH "${_ix_arch}" CACHE INTERNAL "Target architecture detected by IxodesFlags")

# Returns in out_var those flags of the list that the compiler of the language lang accepts.
function(_ix_supported_flags lang out_var)
  # The check treats warnings as errors: otherwise a flag that the compiler only ignores with a
  # warning (clang-cl: "argument unused during compilation") would count as supported, and a
  # build with /WX would fail.
  if(MSVC)
    set(CMAKE_REQUIRED_FLAGS "/WX")
  else()
    set(CMAKE_REQUIRED_FLAGS "-Werror")
  endif()
  set(result "")
  foreach(flag IN LISTS ARGN)
    string(MAKE_C_IDENTIFIER "IX_WX_HAS_${lang}_${flag}" var)
    if(lang STREQUAL "C")
      check_c_compiler_flag("${flag}" ${var})
    else()
      check_cxx_compiler_flag("${flag}" ${var})
    endif()
    if(${var})
      list(APPEND result "${flag}")
    endif()
  endforeach()
  set(${out_var} "${result}" PARENT_SCOPE)
endfunction()

if(MSVC)
  # ---- MSVC and clang-cl -------------------------------------------------------
  # /utf-8 is required: otherwise UTF-8 sources give C4819 on Windows with a non-Latin code page.
  # /external:W0 + /external:anglebrackets keep third-party and system headers silent.
  set(_ix_common_warnings /W4 /utf-8 /external:anglebrackets /external:W0
    /w14242 /w14254 /w14287 /we4289 /w14296 /w14311 /w14545 /w14546 /w14547
    /w14549 /w14555 /w14826 /w14905 /w14906 /w14928)
  set(_ix_c_warnings "")
  set(_ix_cxx_warnings /permissive- /Zc:__cplusplus /Zc:preprocessor /w14263 /w14265
    /w14619 /w14640)
  # /Qspectre is off by default: it needs the Spectre libraries in the VS installation (MSB8040).
  # /DYNAMICBASE, /NXCOMPAT, /HIGHENTROPYVA are on by default on x64 anyway.
  set(_ix_hardening_compile /sdl /guard:cf /GS)
  set(_ix_hardening_link /guard:cf)
  if(IX_TARGET_ARCH STREQUAL "x86_64")
    list(APPEND _ix_hardening_link /CETCOMPAT)  # CET shadow stack: x64 only
  endif()
  set(_ix_werror /WX)
else()
  # ---- Clang (GNU driver) ------------------------------------------------------
  set(_ix_common_warnings
    -Wall -Wextra -Wpedantic
    -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion
    -Wformat=2 -Wformat -Werror=format-security
    -Wimplicit-fallthrough -Wnull-dereference -Wcast-qual -Wundef
    -Wmissing-declarations)
  set(_ix_c_warnings
    -Wstrict-prototypes -Wmissing-prototypes -Wvla
    -Werror=implicit -Werror=incompatible-pointer-types -Werror=int-conversion)
  set(_ix_cxx_warnings -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Wextra-semi)
  set(_ix_hardening_compile
    -fstrict-flex-arrays=3 -fstack-clash-protection -fstack-protector-strong)
  if(IX_TARGET_ARCH MATCHES "^(x86_64|x86)$")
    list(APPEND _ix_hardening_compile -fcf-protection=full -fzero-call-used-regs=used-gpr)
  elseif(IX_TARGET_ARCH STREQUAL "aarch64")
    list(APPEND _ix_hardening_compile -mbranch-protection=standard -fzero-call-used-regs=used-gpr)
  endif()
  set(_ix_werror -Werror)
endif()

# The minimal instruction set: the first group of flags that the compiler accepts as a whole.
function(_ix_pick_isa lang out_var)
  set(groups "/arch:SSE4.2" "-march=x86-64-v2" "-msse4.2|-mpopcnt")
  foreach(group IN LISTS groups)
    string(REPLACE "|" ";" flags "${group}")
    _ix_supported_flags(${lang} ok ${flags})
    if(ok STREQUAL flags)
      set(${out_var} "${flags}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  set(${out_var} "" PARENT_SCOPE)
endfunction()

set(_ix_c_isa "")
set(_ix_cxx_isa "")
# x86-64 only: on AArch64 the base SIMD (NEON) is always on, 32-bit x86 does not fit the
# minimum of the profile, the rest is up to the compiler defaults.
if(IX_X64_BASELINE STREQUAL "SSE4.2" AND IX_TARGET_ARCH STREQUAL "x86_64")
  if("C" IN_LIST _ix_languages)
    _ix_pick_isa(C _ix_c_isa)
  endif()
  if("CXX" IN_LIST _ix_languages)
    _ix_pick_isa(CXX _ix_cxx_isa)
  endif()
  if(NOT _ix_c_isa AND NOT _ix_cxx_isa)
    message(WARNING "IxodesFlags: compiler accepts no SSE4.2 baseline flag; keeping its default ISA")
  endif()
endif()

# Initialization of automatic variables: recognizable garbage in debug (0xAA..), zeros in release
# (deterministic). The flag is probed: Clang before 16 (NDK r25 and older) does not accept =zero
# without an extra flag, and then it is simply absent.
set(_ix_autoinit_debug "")
set(_ix_autoinit_release "")
if(NOT MSVC)
  if("C" IN_LIST _ix_languages)
    set(_ix_autoinit_lang C)
  else()
    set(_ix_autoinit_lang CXX)
  endif()
  _ix_supported_flags(${_ix_autoinit_lang} _ix_autoinit_debug -ftrivial-auto-var-init=pattern)
  _ix_supported_flags(${_ix_autoinit_lang} _ix_autoinit_release -ftrivial-auto-var-init=zero)
endif()

if("C" IN_LIST _ix_languages)
  _ix_supported_flags(C _ix_c_flags ${_ix_common_warnings} ${_ix_c_warnings})
  _ix_supported_flags(C _ix_c_hardening ${_ix_hardening_compile})
endif()
if("CXX" IN_LIST _ix_languages)
  _ix_supported_flags(CXX _ix_cxx_flags ${_ix_common_warnings} ${_ix_cxx_warnings})
  _ix_supported_flags(CXX _ix_cxx_hardening ${_ix_hardening_compile})
endif()

# ix_apply_flags(<target> [NO_ISA_BASELINE])
#   NO_ISA_BASELINE: without the ISA minimum, for a small target that checks the CPU at start,
#   so that the compiler does not use SSE4.x/POPCNT in it before the check itself.
function(ix_apply_flags target)
  cmake_parse_arguments(_ix "NO_ISA_BASELINE" "" "" ${ARGN})
  target_compile_options(${target} PRIVATE
    "$<$<COMPILE_LANGUAGE:C>:${_ix_c_flags}>"
    "$<$<COMPILE_LANGUAGE:CXX>:${_ix_cxx_flags}>")
  if(IX_WARNINGS_AS_ERRORS)
    target_compile_options(${target} PRIVATE ${_ix_werror})
  endif()
  if(NOT _ix_NO_ISA_BASELINE)
    target_compile_options(${target} PRIVATE
      "$<$<COMPILE_LANGUAGE:C>:${_ix_c_isa}>"
      "$<$<COMPILE_LANGUAGE:CXX>:${_ix_cxx_isa}>")
  endif()

  # Checks of the C++ standard library: cheap, do not change the ABI, work in release too.
  # MSVC STL: _MSVC_STL_HARDENING=1 (VS 2022 17.14+) checks preconditions (operator[], front()
  # and the like), a violation calls __fastfail: a deterministic crash.
  target_compile_definitions(${target} PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:_MSVC_STL_HARDENING=1>"
    "$<$<COMPILE_LANGUAGE:CXX>:_GLIBCXX_ASSERTIONS>"
    "$<$<COMPILE_LANGUAGE:CXX>:_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST>")

  get_target_property(_type ${target} TYPE)
  if(IX_SANITIZER STREQUAL "")
    if(IX_HARDENING)
      target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:C>:${_ix_c_hardening}>"
        "$<$<COMPILE_LANGUAGE:CXX>:${_ix_cxx_hardening}>")
      if(MSVC)
        if(_type STREQUAL "EXECUTABLE" OR _type STREQUAL "SHARED_LIBRARY")
          target_link_options(${target} PRIVATE ${_ix_hardening_link})
        endif()
      else()
        target_compile_options(${target} PRIVATE
          # _FORTIFY_SOURCE works only with optimization (-O1+); level 3 needs glibc 2.34+ (older ones
          # treat it as 2). Android: the NDK turns FORTIFY on itself, so it is left alone.
          "$<$<AND:$<PLATFORM_ID:Linux>,$<CONFIG:Release,RelWithDebInfo,MinSizeRel>>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=3>"
          # Debug: garbage in uninitialized variables is recognizable (0xAA..).
          # Release: zeros, deterministic behaviour instead of a random one.
          "$<IF:$<CONFIG:Debug>,${_ix_autoinit_debug},${_ix_autoinit_release}>")
        if(NOT WIN32 AND NOT APPLE)
          target_link_options(${target} PRIVATE
            -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--as-needed)
        endif()
        if(_type STREQUAL "EXECUTABLE")
          set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
          if(NOT WIN32)
            target_link_options(${target} PRIVATE -pie)
          endif()
        endif()
      endif()
    endif()
    return()
  endif()

  # ---- Sanitizers ----------------------------------------------------------------
  if(MSVC AND NOT CMAKE_C_COMPILER_ID STREQUAL "Clang" AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    if(NOT IX_SANITIZER STREQUAL "address")
      message(FATAL_ERROR "MSVC supports only IX_SANITIZER=address")
    endif()
    # /RTC* and incremental linking are incompatible with /fsanitize=address.
    target_compile_options(${target} PRIVATE /fsanitize=address /Zi)
    # The asan preset uses RelWithDebInfo, which has no /RTC1. The MSVC_RUNTIME_CHECKS property
    # works since CMake 4.0 (CMP0184); older versions simply ignore it.
    target_link_options(${target} PRIVATE /INCREMENTAL:NO)
    set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_CHECKS "")
  elseif(MSVC)
    # clang-cl: ASan + UBSan in trap mode: undefined behaviour becomes an immediate crash
    # without a separate UBSan runtime library.
    if(NOT IX_SANITIZER STREQUAL "address")
      message(FATAL_ERROR "clang-cl: only IX_SANITIZER=address is supported here")
    endif()
    target_compile_options(${target} PRIVATE
      /fsanitize=address -fsanitize=undefined -fsanitize-trap=undefined /Zi)
    target_link_options(${target} PRIVATE /INCREMENTAL:NO)
    set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_CHECKS "")
  else()
    set(_san_flags -fno-omit-frame-pointer -fno-sanitize-recover=all)
    if(IX_SANITIZER STREQUAL "address")
      if(ANDROID)
        message(WARNING "IxodesFlags: ASan is obsolete on Android (not supported since 2023), "
          "use IX_SANITIZER=hwaddress for arm64-v8a")
      endif()
      list(APPEND _san_flags -fsanitize=address,undefined)
    elseif(IX_SANITIZER STREQUAL "hwaddress")
      if(NOT IX_TARGET_ARCH STREQUAL "aarch64")
        message(FATAL_ERROR "IX_SANITIZER=hwaddress: AArch64 only (now ${IX_TARGET_ARCH})")
      endif()
      # Android: needs the shared STL (ANDROID_STL=c++_shared), Android 14+ on the device and wrap.sh
      # with LD_HWASAN=1 (or a HWASan system image).
      if(ANDROID AND "CXX" IN_LIST _ix_languages AND NOT ANDROID_STL STREQUAL "c++_shared")
        message(FATAL_ERROR "IX_SANITIZER=hwaddress on Android needs -DANDROID_STL=c++_shared "
          "(HWASan does not work with the static STL), now: '${ANDROID_STL}'")
      endif()
      list(APPEND _san_flags -fsanitize=hwaddress -fsanitize=undefined -fsanitize-trap=undefined)
    elseif(IX_SANITIZER STREQUAL "thread")
      list(APPEND _san_flags -fsanitize=thread)
    elseif(IX_SANITIZER STREQUAL "memory")
      list(APPEND _san_flags -fsanitize=memory -fsanitize-memory-track-origins)
    else()
      message(FATAL_ERROR "IX_SANITIZER: unknown value '${IX_SANITIZER}'")
    endif()
    # Sanitizers are incompatible with _FORTIFY_SOURCE: turn it off explicitly.
    target_compile_options(${target} PRIVATE ${_san_flags} -U_FORTIFY_SOURCE)
    target_link_options(${target} PRIVATE ${_san_flags})
  endif()
endfunction()
