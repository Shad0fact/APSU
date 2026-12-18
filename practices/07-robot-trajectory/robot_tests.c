#include <stdio.h>
#include <stdlib.h>

#include "robot.h"

#define COUNT_OF(items) (sizeof(items) / sizeof((items)[0]))
#define OUTPUT_CAPACITY 2

enum Fixture {
    IDLE,
    CHECK_READY,
    CHECK_NOT_READY,
    CHECK_EMPTY_ROUTE,
    SELECT,
    MOVE,
    STOP_MORE,
    STOP_LAST,
    DONE,
    FAULT_STOPPED,
    FAULT_MOVING,
    PAUSE_BRAKING,
    PAUSE_STOPPED,
    FIXTURE_COUNT
};

struct TestIO {
    int ready;
    int stopped;
    size_t output_count;
    enum RobotCommand outputs[OUTPUT_CAPACITY];
    struct RobotPoint destination;
};

struct TestCase {
    enum Fixture fixture;
    enum RobotEvent event;
    enum RobotState next;
    enum RobotCommand first;
    enum RobotCommand second;
    size_t index;
};

static const struct RobotPoint route[] = {{2, 0}, {2, 2}};
static const RobotHandler implementations[] = {robot_switch, robot_table, robot_state_pattern};
static const enum RobotState initial_states[FIXTURE_COUNT] = {
        ROBOT_IDLE,   ROBOT_CHECKING, ROBOT_CHECKING, ROBOT_CHECKING, ROBOT_SELECTING,
        ROBOT_MOVING, ROBOT_STOPPING, ROBOT_STOPPING, ROBOT_DONE,     ROBOT_FAULT,
        ROBOT_FAULT,  ROBOT_PAUSED,   ROBOT_PAUSED,
};

/* Pairs omitted here must leave the state, waypoint and command stream intact. */
static const struct TestCase expected[] = {
        {IDLE, ROBOT_START, ROBOT_CHECKING, ROBOT_NO_COMMAND, ROBOT_NO_COMMAND, 0},
        {CHECK_READY, ROBOT_TICK, ROBOT_SELECTING, ROBOT_NO_COMMAND, ROBOT_NO_COMMAND, 0},
        {CHECK_NOT_READY, ROBOT_TICK, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {CHECK_EMPTY_ROUTE, ROBOT_TICK, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {CHECK_READY, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {CHECK_NOT_READY, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {CHECK_EMPTY_ROUTE, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {SELECT, ROBOT_TICK, ROBOT_MOVING, ROBOT_MOVE_TO, ROBOT_NO_COMMAND, 0},
        {SELECT, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {MOVE, ROBOT_ARRIVED, ROBOT_STOPPING, ROBOT_STOP, ROBOT_NO_COMMAND, 0},
        {MOVE, ROBOT_TIMEOUT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {MOVE, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {STOP_MORE, ROBOT_STOPPED, ROBOT_SELECTING, ROBOT_NO_COMMAND, ROBOT_NO_COMMAND, 1},
        {STOP_MORE, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {STOP_MORE, ROBOT_TIMEOUT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {STOP_LAST, ROBOT_STOPPED, ROBOT_DONE, ROBOT_SIGNAL_DONE, ROBOT_NO_COMMAND, 0},
        {STOP_LAST, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {STOP_LAST, ROBOT_TIMEOUT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {DONE, ROBOT_RESET, ROBOT_IDLE, ROBOT_CLEAR_SIGNAL, ROBOT_NO_COMMAND, 0},
        {FAULT_STOPPED, ROBOT_RESET, ROBOT_IDLE, ROBOT_CLEAR_SIGNAL, ROBOT_NO_COMMAND, 0},
        {MOVE, ROBOT_PAUSE, ROBOT_PAUSED, ROBOT_STOP, ROBOT_NO_COMMAND, 0},
        {PAUSE_BRAKING, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {PAUSE_BRAKING, ROBOT_TIMEOUT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {PAUSE_STOPPED, ROBOT_DRIVE_FAULT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {PAUSE_STOPPED, ROBOT_TIMEOUT, ROBOT_FAULT, ROBOT_STOP, ROBOT_SIGNAL_FAULT, 0},
        {PAUSE_STOPPED, ROBOT_RESUME, ROBOT_SELECTING, ROBOT_NO_COMMAND, ROBOT_NO_COMMAND, 0},
};

static int ready(void *context) {
    return ((struct TestIO *)context)->ready;
}

static int stopped(void *context) {
    return ((struct TestIO *)context)->stopped;
}

static void record(void *context, enum RobotCommand command, struct RobotPoint point) {
    struct TestIO *output = context;

    if (output->output_count < OUTPUT_CAPACITY) {
        output->outputs[output->output_count] = command;
    }
    ++output->output_count;
    if (command == ROBOT_MOVE_TO) {
        output->destination = point;
    }
}

static void reach_fixture(struct Robot *robot, enum Fixture fixture) {
    if (fixture == IDLE) {
        return;
    }
    robot_step(robot, ROBOT_START);
    if (fixture == CHECK_READY || fixture == CHECK_NOT_READY || fixture == CHECK_EMPTY_ROUTE) {
        return;
    }
    robot_step(robot, ROBOT_TICK);
    if (fixture == SELECT) {
        return;
    }
    robot_step(robot, ROBOT_TICK);
    if (fixture == MOVE) {
        return;
    }
    if (fixture == FAULT_STOPPED || fixture == FAULT_MOVING) {
        robot_step(robot, ROBOT_DRIVE_FAULT);
        return;
    }
    if (fixture == PAUSE_BRAKING || fixture == PAUSE_STOPPED) {
        robot_step(robot, ROBOT_PAUSE);
        return;
    }
    robot_step(robot, ROBOT_ARRIVED);
    if (fixture == DONE) {
        robot_step(robot, ROBOT_STOPPED);
    }
}

static struct TestCase expected_result(enum Fixture fixture, enum RobotEvent event) {
    struct TestCase unchanged
            = {IDLE, ROBOT_START, ROBOT_IDLE, ROBOT_NO_COMMAND, ROBOT_NO_COMMAND, 0};
    size_t i;

    unchanged.fixture = fixture;
    unchanged.event = event;
    unchanged.next = initial_states[fixture];
    for (i = 0; i < COUNT_OF(expected); ++i) {
        if (expected[i].fixture == fixture && expected[i].event == event) {
            return expected[i];
        }
    }
    return unchanged;
}

static int verify_pair(RobotHandler handler, enum Fixture fixture, enum RobotEvent event) {
    struct TestIO output = {0};
    struct RobotIO io = {NULL, ready, stopped, record};
    struct Robot robot;
    struct TestCase result = expected_result(fixture, event);
    size_t expected_count = 0;
    size_t route_count = COUNT_OF(route);

    if (fixture == CHECK_EMPTY_ROUTE) {
        route_count = 0;
    } else if (fixture == STOP_LAST || fixture == DONE) {
        route_count = 1;
    }
    io.context = &output;
    output.ready = fixture != CHECK_NOT_READY;
    output.stopped = fixture != FAULT_MOVING && fixture != PAUSE_BRAKING;
    robot_init(&robot, route, route_count, io, handler);
    reach_fixture(&robot, fixture);
    if (robot.state != initial_states[fixture]) {
        return 0;
    }
    output.output_count = 0;
    output.outputs[0] = ROBOT_NO_COMMAND;
    output.outputs[1] = ROBOT_NO_COMMAND;
    robot_step(&robot, event);
    if (result.first != ROBOT_NO_COMMAND) {
        ++expected_count;
    }
    if (result.second != ROBOT_NO_COMMAND) {
        ++expected_count;
    }
    return robot.state == result.next && robot.index == result.index
           && output.output_count == expected_count && output.outputs[0] == result.first
           && output.outputs[1] == result.second
           && (result.first != ROBOT_MOVE_TO
               || (output.destination.x == route[result.index].x
                   && output.destination.y == route[result.index].y));
}

int main(void) {
    size_t i;
    enum Fixture fixture;
    enum RobotEvent event;

    for (i = 0; i < COUNT_OF(implementations); ++i) {
        for (fixture = IDLE; fixture < FIXTURE_COUNT; ++fixture) {
            for (event = ROBOT_START; event < ROBOT_EVENT_COUNT; ++event) {
                if (!verify_pair(implementations[i], fixture, event)) {
                    fprintf(stderr, "Implementation %u, fixture %d, event %d failed\n",
                            (unsigned int)i + 1, (int)fixture, (int)event);
                    return EXIT_FAILURE;
                }
            }
        }
    }
    printf("OK: %u checks, including ignored events and guard outcomes.\n",
           (unsigned int)(COUNT_OF(implementations) * FIXTURE_COUNT * ROBOT_EVENT_COUNT));
    return EXIT_SUCCESS;
}
