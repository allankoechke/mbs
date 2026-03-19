# CMake generated Testfile for 
# Source directory: D:/Repos/cpp-projects/mantis-script
# Build directory: D:/Repos/cpp-projects/mantis-script/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(mantis_tests "D:/Repos/cpp-projects/mantis-script/build/Debug/mantis_tests.exe")
  set_tests_properties(mantis_tests PROPERTIES  _BACKTRACE_TRIPLES "D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;40;add_test;D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(mantis_tests "D:/Repos/cpp-projects/mantis-script/build/Release/mantis_tests.exe")
  set_tests_properties(mantis_tests PROPERTIES  _BACKTRACE_TRIPLES "D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;40;add_test;D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(mantis_tests "D:/Repos/cpp-projects/mantis-script/build/MinSizeRel/mantis_tests.exe")
  set_tests_properties(mantis_tests PROPERTIES  _BACKTRACE_TRIPLES "D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;40;add_test;D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(mantis_tests "D:/Repos/cpp-projects/mantis-script/build/RelWithDebInfo/mantis_tests.exe")
  set_tests_properties(mantis_tests PROPERTIES  _BACKTRACE_TRIPLES "D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;40;add_test;D:/Repos/cpp-projects/mantis-script/CMakeLists.txt;0;")
else()
  add_test(mantis_tests NOT_AVAILABLE)
endif()
subdirs("_deps/nlohmann_json-build")
subdirs("_deps/catch2-build")
