cmake_minimum_required(VERSION 3.14)

include(ExternalProject)
include(CheckCCompilerFlag)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
  check_c_compiler_flag("-march=native" COMPILER_SUPPORTS_MARCH_NATIVE)
  if(COMPILER_SUPPORTS_MARCH_NATIVE)
    add_compile_options(-march=native)
  endif()
endif()

add_compile_options(-O3 -Wall -Wextra -Wshadow -Wno-implicit-function-declaration)

# Build ENT entropy testing tool
ExternalProject_Add(ent_lib
  URL http://www.fourmilab.ch/random/random.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  CONFIGURE_COMMAND ""
  BUILD_COMMAND sh -c "cd <SOURCE_DIR> && make"
  INSTALL_COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/ent ${CMAKE_CURRENT_BINARY_DIR}/ent
)

# Entropy tests reuse practrand source files
set(ENTROPY_TESTS
  testwidynski
  testlehmer64
  testsplitmix64
  testxoroshiro128plus
  testxorshift128plus
  testxorshift32
  testpcg32
  testpcg64
  testmitchellmoore
  testmersennetwister
  testxorshift-k4
  testxorshift-k5
  testw1rand
  testsirius64
  testra64
)

# AES-based tests only on x86
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
  list(APPEND ENTROPY_TESTS testaesctr)
endif()

foreach(test ${ENTROPY_TESTS})
  add_executable(entropy_${test} ${PROJECT_SOURCE_DIR}/practrand/src/${test}.c)
  target_include_directories(entropy_${test} PRIVATE ${SOURCE_DIR})
  set_target_properties(entropy_${test} PROPERTIES
    OUTPUT_NAME ${test}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  )
endforeach()

# Copy scripts into the build directory
file(COPY
  ${CMAKE_CURRENT_SOURCE_DIR}/runtests.sh
  DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
  FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)
