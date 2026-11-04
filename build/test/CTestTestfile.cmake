# CMake generated Testfile for 
# Source directory: /Users/slcderek/5785 Lab5/test
# Build directory: /Users/slcderek/5785 Lab5/build/test
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(simulate_mytest "/Applications/Renode.app/Contents/MacOS/renode" "--disable-xwt" "--port" "-2" "--pid-file" "renode.pid" "--console" "-e" [[$ELF=@/Users/slcderek/5785 Lab5/build/test/mytest.elf; $WORKING=@/Users/slcderek/5785 Lab5; include @/Users/slcderek/5785 Lab5/test/simulate.resc; start]])
set_tests_properties(simulate_mytest PROPERTIES  _BACKTRACE_TRIPLES "/Users/slcderek/5785 Lab5/test/CMakeLists.txt;39;add_test;/Users/slcderek/5785 Lab5/test/CMakeLists.txt;0;")
