#ifndef ROBOT_TRAJECTORY_SIMULATION_H
#define ROBOT_TRAJECTORY_SIMULATION_H

/** @file Simulation and reproducible scenarios for the console demo. */

/** Runs one named scenario with all three controllers and prints the traces. */
int robot_demo(const char *scenario);

/** Runs the whole suite, checks trace equivalence and prints transition coverage. */
int robot_verify(void);

#endif
