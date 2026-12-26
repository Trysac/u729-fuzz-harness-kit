# The libFuzzer option and the helper that builds a harness. It also runs alone, without a project, to check the option:
#   cmake -DFUZZKIT_LIBFUZZER=ON -DCMAKE_CXX_COMPILER_ID=GNU -P cmake/fuzzkit.cmake
option(FUZZKIT_LIBFUZZER "Build harnesses with libFuzzer (Clang only) instead of the replay driver" OFF)

if(FUZZKIT_LIBFUZZER AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "libFuzzer needs Clang")
endif()

# fuzzkit_add_harness(<target> <source>...): an executable from sources that define LLVMFuzzerTestOneInput. libFuzzer
# supplies main when the option is on; otherwise a main that replays the files and folders given as arguments does.
function(fuzzkit_add_harness target)
  add_executable(${target} ${ARGN})
  target_link_libraries(${target} PRIVATE trysac::fuzz_harness_kit)
  if(FUZZKIT_LIBFUZZER)
    target_compile_options(${target} PRIVATE -fsanitize=fuzzer)
    target_link_options(${target} PRIVATE -fsanitize=fuzzer)
  else()
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/replay_main.cpp")
  endif()
endfunction()
