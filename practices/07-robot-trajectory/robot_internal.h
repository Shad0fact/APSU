#ifndef ROBOT_TRAJECTORY_INTERNAL_H
#define ROBOT_TRAJECTORY_INTERNAL_H

#include "robot.h"

/** Common output actions. None of these dispatches events or changes the state. */
void robot_move(struct Robot *robot);
void robot_stop(struct Robot *robot);
void robot_trip(struct Robot *robot);
void robot_done(struct Robot *robot);
void robot_clear(struct Robot *robot);

#endif
