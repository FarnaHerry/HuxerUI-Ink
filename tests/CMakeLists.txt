if (NOT TARGET HuxerUI::testing)
    find_package(HuxerUI CONFIG REQUIRED COMPONENTS static testing HINTS "${HUXERUI_HOME}")
endif ()

add_executable(ink_tests ink_tests.cpp)
target_link_libraries(ink_tests PRIVATE Ink::Ink HuxerUI::testing)
add_test(NAME ink_tests COMMAND ink_tests)
