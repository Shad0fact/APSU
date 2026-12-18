#include "robot_internal.h"

static void signal_command(struct Robot *robot, enum RobotCommand command) {
    const struct RobotPoint unused = {0, 0};

    robot->io.command(robot->io.context, command, unused);
}

void robot_init(struct Robot *robot, const struct RobotPoint *route, size_t count,
                struct RobotIO io, RobotHandler handler) {
    robot->state = ROBOT_IDLE;
    robot->index = 0;
    robot->count = route == NULL ? 0 : count;
    robot->route = route;
    robot->io = io;
    robot->handler = handler;
    robot->state_object = NULL;
}

void robot_step(struct Robot *robot, enum RobotEvent event) {
    if (event >= ROBOT_START && event < ROBOT_EVENT_COUNT) {
        robot->state = robot->handler(robot, event);
    }
}

void robot_move(struct Robot *robot) {
    robot->io.command(robot->io.context, ROBOT_MOVE_TO, robot->route[robot->index]);
}

void robot_stop(struct Robot *robot) {
    signal_command(robot, ROBOT_STOP);
}

void robot_trip(struct Robot *robot) {
    robot_stop(robot);
    signal_command(robot, ROBOT_SIGNAL_FAULT);
}

void robot_done(struct Robot *robot) {
    signal_command(robot, ROBOT_SIGNAL_DONE);
}

void robot_clear(struct Robot *robot) {
    signal_command(robot, ROBOT_CLEAR_SIGNAL);
}
