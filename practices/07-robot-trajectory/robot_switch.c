#include "robot_internal.h"

enum RobotState robot_switch(struct Robot *robot, enum RobotEvent event) {
    switch (robot->state) {
    case ROBOT_IDLE:
        switch (event) {
        case ROBOT_START:
            robot->index = 0;
            return ROBOT_CHECKING;
        default:
            break;
        }
        break;

    case ROBOT_CHECKING:
        switch (event) {
        case ROBOT_TICK:
            if (robot->count > 0 && robot->io.ready(robot->io.context)) {
                return ROBOT_SELECTING;
            }
            robot_trip(robot);
            return ROBOT_FAULT;
        case ROBOT_DRIVE_FAULT:
            robot_trip(robot);
            return ROBOT_FAULT;
        default:
            break;
        }
        break;

    case ROBOT_SELECTING:
        switch (event) {
        case ROBOT_TICK:
            robot_move(robot);
            return ROBOT_MOVING;
        case ROBOT_DRIVE_FAULT:
            robot_trip(robot);
            return ROBOT_FAULT;
        default:
            break;
        }
        break;

    case ROBOT_MOVING:
        switch (event) {
        case ROBOT_ARRIVED:
            robot_stop(robot);
            return ROBOT_STOPPING;
        case ROBOT_PAUSE:
            robot_stop(robot);
            return ROBOT_PAUSED;
        case ROBOT_TIMEOUT:
        case ROBOT_DRIVE_FAULT:
            robot_trip(robot);
            return ROBOT_FAULT;
        default:
            break;
        }
        break;

    case ROBOT_STOPPING:
        switch (event) {
        case ROBOT_STOPPED:
            if (robot->index + 1 < robot->count) {
                ++robot->index;
                return ROBOT_SELECTING;
            }
            robot_done(robot);
            return ROBOT_DONE;
        case ROBOT_TIMEOUT:
        case ROBOT_DRIVE_FAULT:
            robot_trip(robot);
            return ROBOT_FAULT;
        default:
            break;
        }
        break;

    case ROBOT_DONE:
        switch (event) {
        case ROBOT_RESET:
            robot_clear(robot);
            return ROBOT_IDLE;
        default:
            break;
        }
        break;

    case ROBOT_FAULT:
        switch (event) {
        case ROBOT_RESET:
            if (robot->io.stopped(robot->io.context)) {
                robot_clear(robot);
                return ROBOT_IDLE;
            }
            break;
        default:
            break;
        }
        break;

    case ROBOT_PAUSED:
        switch (event) {
        case ROBOT_RESUME:
            if (robot->io.stopped(robot->io.context)) {
                return ROBOT_SELECTING;
            }
            break;
        case ROBOT_TIMEOUT:
        case ROBOT_DRIVE_FAULT:
            robot_trip(robot);
            return ROBOT_FAULT;
        default:
            break;
        }
        break;

    default:
        break;
    }
    return robot->state;
}
