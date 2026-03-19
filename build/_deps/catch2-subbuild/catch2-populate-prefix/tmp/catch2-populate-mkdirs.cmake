# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-src")
  file(MAKE_DIRECTORY "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-src")
endif()
file(MAKE_DIRECTORY
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-build"
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix"
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/tmp"
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/src"
  "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
)

set(configSubDirs Debug)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/Repos/cpp-projects/mantis-script/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
