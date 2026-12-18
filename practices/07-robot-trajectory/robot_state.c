#include "robot_internal.h"

struct RobotStateObject {
    enum RobotState state;
    RobotHandler on_event;
};

static enum RobotState idle_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_START) {
        robot->index = 0;
        return ROBOT_CHECKING;
    }
    return ROBOT_IDLE;
}

static enum RobotState fault_transition(struct Robot *robot) {
    robot_trip(robot);
    return ROBOT_FAULT;
}

static enum RobotState checking_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_TICK) {
        if (robot->count > 0 && robot->io.ready(robot->io.context)) {
            return ROBOT_SELECTING;
        }
        return fault_transition(robot);
    }
    if (event == ROBOT_DRIVE_FAULT) {
        return fault_transition(robot);
    }
    return ROBOT_CHECKING;
}

static enum RobotState selecting_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_TICK) {
        robot_move(robot);
        return ROBOT_MOVING;
    }
    if (event == ROBOT_DRIVE_FAULT) {
        return fault_transition(robot);
    }
    return ROBOT_SELECTING;
}

static enum RobotState moving_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_ARRIVED) {
        robot_stop(robot);
        return ROBOT_STOPPING;
    }
    if (event == ROBOT_PAUSE) {
        robot_stop(robot);
        return ROBOT_PAUSED;
    }
    if (event == ROBOT_TIMEOUT || event == ROBOT_DRIVE_FAULT) {
        return fault_transition(robot);
    }
    return ROBOT_MOVING;
}

static enum RobotState stopping_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_STOPPED) {
        if (robot->index + 1 < robot->count) {
            ++robot->index;
            return ROBOT_SELECTING;
        }
        robot_done(robot);
        return ROBOT_DONE;
    }
    if (event == ROBOT_TIMEOUT || event == ROBOT_DRIVE_FAULT) {
        return fault_transition(robot);
    }
    return ROBOT_STOPPING;
}

static enum RobotState done_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_RESET) {
        robot_clear(robot);
        return ROBOT_IDLE;
    }
    return ROBOT_DONE;
}

static enum RobotState fault_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_RESET && robot->io.stopped(robot->io.context)) {
        robot_clear(robot);
        return ROBOT_IDLE;
    }
    return ROBOT_FAULT;
}

static enum RobotState paused_event(struct Robot *robot, enum RobotEvent event) {
    if (event == ROBOT_RESUME && robot->io.stopped(robot->io.context)) {
        return ROBOT_SELECTING;
    }
    if (event == ROBOT_TIMEOUT || event == ROBOT_DRIVE_FAULT) {
        return fault_transition(robot);
    }
    return ROBOT_PAUSED;
}

static const struct RobotStateObject states[ROBOT_STATE_COUNT] = {
        {ROBOT_IDLE, idle_event},           {ROBOT_CHECKING, checking_event},
        {ROBOT_SELECTING, selecting_event}, {ROBOT_MOVING, moving_event},
        {ROBOT_STOPPING, stopping_event},   {ROBOT_DONE, done_event},
        {ROBOT_FAULT, fault_event},         {ROBOT_PAUSED, paused_event},
};

enum RobotState robot_state_pattern(struct Robot *robot, enum RobotEvent event) {
    if (robot->state_object == NULL) {
        robot->state_object = &states[ROBOT_IDLE];
    }
    robot->state_object = &states[robot->state_object->on_event(robot, event)];
    return robot->state_object->state;
}
