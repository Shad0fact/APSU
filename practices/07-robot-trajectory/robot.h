#ifndef ROBOT_TRAJECTORY_H
#define ROBOT_TRAJECTORY_H

#include <stddef.h>

/** @file Portable finite-state controller for a robot following a fixed route. */

enum RobotState {
    ROBOT_IDLE,
    ROBOT_CHECKING,
    ROBOT_SELECTING,
    ROBOT_MOVING,
    ROBOT_STOPPING,
    ROBOT_DONE,
    ROBOT_FAULT,
    ROBOT_PAUSED,
    ROBOT_STATE_COUNT
};

enum RobotEvent {
    ROBOT_START,
    ROBOT_TICK,
    ROBOT_ARRIVED,
    ROBOT_STOPPED,
    ROBOT_TIMEOUT,
    ROBOT_DRIVE_FAULT,
    ROBOT_RESET,
    ROBOT_PAUSE,
    ROBOT_RESUME,
    ROBOT_EVENT_COUNT
};

enum RobotCommand {
    ROBOT_NO_COMMAND,
    ROBOT_MOVE_TO,
    ROBOT_STOP,
    ROBOT_SIGNAL_DONE,
    ROBOT_SIGNAL_FAULT,
    ROBOT_CLEAR_SIGNAL
};

struct RobotPoint {
    int x;
    int y;
};

/** The plant supplies status queries and receives commands. Point is meaningful for MOVE_TO. */
struct RobotIO {
    void *context;
    int (*ready)(void *context);
    int (*stopped)(void *context);
    void (*command)(void *context, enum RobotCommand command, struct RobotPoint point);
};

struct Robot;
struct RobotStateObject;
typedef enum RobotState (*RobotHandler)(struct Robot *robot, enum RobotEvent event);

/** Each instance owns its progress. The route and IO context must outlive the controller. */
struct Robot {
    enum RobotState state;
    size_t index;
    size_t count;
    const struct RobotPoint *route;
    struct RobotIO io;
    RobotHandler handler;
    const struct RobotStateObject *state_object;
};

/** Starts in IDLE. A NULL route is treated as empty. All IO callbacks are required. */
void robot_init(struct Robot *robot, const struct RobotPoint *route, size_t count,
                struct RobotIO io, RobotHandler handler);

/** Processes one valid event synchronously. Invalid event values are ignored. */
void robot_step(struct Robot *robot, enum RobotEvent event);

/** Implementation using nested switch statements. */
enum RobotState robot_switch(struct Robot *robot, enum RobotEvent event);
/** Implementation using a transition matrix and action pointers. */
enum RobotState robot_table(struct Robot *robot, enum RobotEvent event);
/** Implementation using State objects and their event handlers. */
enum RobotState robot_state_pattern(struct Robot *robot, enum RobotEvent event);

#endif
