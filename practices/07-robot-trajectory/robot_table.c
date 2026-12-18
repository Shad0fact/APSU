#include "robot_internal.h"

typedef enum RobotState (*Transition)(struct Robot *robot);

static enum RobotState start_route(struct Robot *robot) {
    robot->index = 0;
    return ROBOT_CHECKING;
}

static enum RobotState trip(struct Robot *robot) {
    robot_trip(robot);
    return ROBOT_FAULT;
}

static enum RobotState check_ready(struct Robot *robot) {
    if (robot->count > 0 && robot->io.ready(robot->io.context)) {
        return ROBOT_SELECTING;
    }
    return trip(robot);
}

static enum RobotState move_to_point(struct Robot *robot) {
    robot_move(robot);
    return ROBOT_MOVING;
}

static enum RobotState stop_at_point(struct Robot *robot) {
    robot_stop(robot);
    return ROBOT_STOPPING;
}

static enum RobotState advance_route(struct Robot *robot) {
    if (robot->index + 1 < robot->count) {
        ++robot->index;
        return ROBOT_SELECTING;
    }
    robot_done(robot);
    return ROBOT_DONE;
}

static enum RobotState clear_signal(struct Robot *robot) {
    robot_clear(robot);
    return ROBOT_IDLE;
}

static enum RobotState reset_fault(struct Robot *robot) {
    if (robot->io.stopped(robot->io.context)) {
        return clear_signal(robot);
    }
    return ROBOT_FAULT;
}

static enum RobotState pause_motion(struct Robot *robot) {
    robot_stop(robot);
    return ROBOT_PAUSED;
}

static enum RobotState resume_motion(struct Robot *robot) {
    return robot->io.stopped(robot->io.context) ? ROBOT_SELECTING : ROBOT_PAUSED;
}

static const Transition transitions[ROBOT_STATE_COUNT][ROBOT_EVENT_COUNT] = {
        /* Start, Tick, Arrived, Stopped, Timeout, Fault, Reset, Pause, Resume */
        {start_route, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
        {NULL, check_ready, NULL, NULL, NULL, trip, NULL, NULL, NULL},
        {NULL, move_to_point, NULL, NULL, NULL, trip, NULL, NULL, NULL},
        {NULL, NULL, stop_at_point, NULL, trip, trip, NULL, pause_motion, NULL},
        {NULL, NULL, NULL, advance_route, trip, trip, NULL, NULL, NULL},
        {NULL, NULL, NULL, NULL, NULL, NULL, clear_signal, NULL, NULL},
        {NULL, NULL, NULL, NULL, NULL, NULL, reset_fault, NULL, NULL},
        {NULL, NULL, NULL, NULL, trip, trip, NULL, NULL, resume_motion},
};

enum RobotState robot_table(struct Robot *robot, enum RobotEvent event) {
    Transition transition = transitions[robot->state][event];

    return transition == NULL ? robot->state : transition(robot);
}
