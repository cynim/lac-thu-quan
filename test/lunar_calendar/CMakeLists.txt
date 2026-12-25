add_executable(LunarCalendarTest LunarCalendarTest.cpp ${CMAKE_SOURCE_DIR}/../lib/LunarCalendar/LunarCalendar.cpp)
target_include_directories(LunarCalendarTest PRIVATE ${CMAKE_SOURCE_DIR}/../lib/LunarCalendar)
add_test(NAME LunarCalendarTest COMMAND LunarCalendarTest)
