project(07-robot-trajectory)

statecraft_library(robot_trajectory
        SOURCES robot.c robot_switch.c robot_table.c robot_state.c robot.h robot_internal.h)

statecraft_example(${PROJECT_NAME}
        SOURCES main.c simulation.c simulation.h
        LIBS robot_trajectory)

if (STATECRAFT_BUILD_TESTS)
    statecraft_example(${PROJECT_NAME}-tests
            SOURCES robot_tests.c
            LIBS robot_trajectory)
    add_test(NAME ${PROJECT_NAME}-matrix COMMAND ${PROJECT_NAME}-tests)
    add_test(NAME ${PROJECT_NAME}-scenarios COMMAND ${PROJECT_NAME} --verify)
endif ()
