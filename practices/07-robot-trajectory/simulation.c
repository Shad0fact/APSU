#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "robot.h"
#include "simulation.h"

#define WATCHDOG_TICKS 8
#define COMMAND_CAPACITY 2
#define COUNT_OF(items) (sizeof(items) / sizeof((items)[0]))

enum PlantMode { PLANT_IDLE, PLANT_TRAVELLING, PLANT_AT_TARGET, PLANT_BRAKING };
enum PlantCondition { PLANT_HEALTHY, PLANT_NOT_READY, PLANT_STUCK_MOVE, PLANT_STUCK_STOP };

struct Plant {
    struct RobotPoint position;
    struct RobotPoint target;
    enum PlantMode mode;
    enum PlantCondition condition;
    unsigned int ticks;
    enum RobotCommand signal;
    enum RobotCommand commands[COMMAND_CAPACITY];
    struct RobotPoint destinations[COMMAND_CAPACITY];
    size_t command_count;
    unsigned int move_count;
    int drive_fault;
};

struct Scenario {
    const char *name;
    const char *steps;
    enum PlantCondition condition;
    size_t route_count;
    enum RobotState final_state;
    size_t final_index;
    struct RobotPoint final_position;
    enum RobotCommand final_signal;
    unsigned int move_count;
};

struct Edge {
    enum RobotState from;
    enum RobotEvent event;
    enum RobotState to;
};

static const struct RobotPoint route[] = {{2, 0}, {2, 2}, {4, 2}};

static const struct Scenario scenarios[] = {
        {"normal",
         "s................",
         PLANT_HEALTHY,
         3,
         ROBOT_DONE,
         2,
         {4, 2},
         ROBOT_SIGNAL_DONE,
         3},
        {"restart",
         "s......rs......",
         PLANT_HEALTHY,
         1,
         ROBOT_DONE,
         0,
         {2, 0},
         ROBOT_SIGNAL_DONE,
         2},
        {"not-ready", "s.", PLANT_NOT_READY, 3, ROBOT_FAULT, 0, {0, 0}, ROBOT_SIGNAL_FAULT, 0},
        {"empty", "s.", PLANT_HEALTHY, 0, ROBOT_FAULT, 0, {0, 0}, ROBOT_SIGNAL_FAULT, 0},
        {"fault-checking", "sf", PLANT_HEALTHY, 3, ROBOT_FAULT, 0, {0, 0}, ROBOT_SIGNAL_FAULT, 0},
        {"fault-selecting", "s.f", PLANT_HEALTHY, 3, ROBOT_FAULT, 0, {0, 0}, ROBOT_SIGNAL_FAULT, 0},
        {"timeout",
         "s..........",
         PLANT_STUCK_MOVE,
         3,
         ROBOT_FAULT,
         0,
         {0, 0},
         ROBOT_SIGNAL_FAULT,
         1},
        {"fault", "s...fr..r", PLANT_HEALTHY, 3, ROBOT_IDLE, 0, {1, 0}, ROBOT_NO_COMMAND, 1},
        {"fault-stopping",
         "s....f",
         PLANT_HEALTHY,
         3,
         ROBOT_FAULT,
         0,
         {2, 0},
         ROBOT_SIGNAL_FAULT,
         1},
        {"timeout-stopping",
         "s............",
         PLANT_STUCK_STOP,
         3,
         ROBOT_FAULT,
         0,
         {2, 0},
         ROBOT_SIGNAL_FAULT,
         1},
        {"pause",
         "s........pc..c.........",
         PLANT_HEALTHY,
         3,
         ROBOT_DONE,
         2,
         {4, 2},
         ROBOT_SIGNAL_DONE,
         4},
        {"fault-paused", "s...pf", PLANT_HEALTHY, 3, ROBOT_FAULT, 0, {1, 0}, ROBOT_SIGNAL_FAULT, 1},
        {"timeout-paused",
         "s...p........",
         PLANT_STUCK_STOP,
         3,
         ROBOT_FAULT,
         0,
         {1, 0},
         ROBOT_SIGNAL_FAULT,
         1},
};

/* Behavioural edges, including each guard outcome that affects a transition.
 * Default self-loops are checked independently by the matrix test. */
static const struct Edge expected_edges[] = {
        {ROBOT_IDLE, ROBOT_START, ROBOT_CHECKING},
        {ROBOT_CHECKING, ROBOT_TICK, ROBOT_SELECTING},
        {ROBOT_CHECKING, ROBOT_TICK, ROBOT_FAULT},
        {ROBOT_CHECKING, ROBOT_DRIVE_FAULT, ROBOT_FAULT},
        {ROBOT_SELECTING, ROBOT_TICK, ROBOT_MOVING},
        {ROBOT_SELECTING, ROBOT_DRIVE_FAULT, ROBOT_FAULT},
        {ROBOT_MOVING, ROBOT_ARRIVED, ROBOT_STOPPING},
        {ROBOT_MOVING, ROBOT_TIMEOUT, ROBOT_FAULT},
        {ROBOT_MOVING, ROBOT_DRIVE_FAULT, ROBOT_FAULT},
        {ROBOT_STOPPING, ROBOT_STOPPED, ROBOT_SELECTING},
        {ROBOT_STOPPING, ROBOT_STOPPED, ROBOT_DONE},
        {ROBOT_STOPPING, ROBOT_TIMEOUT, ROBOT_FAULT},
        {ROBOT_STOPPING, ROBOT_DRIVE_FAULT, ROBOT_FAULT},
        {ROBOT_DONE, ROBOT_RESET, ROBOT_IDLE},
        {ROBOT_FAULT, ROBOT_RESET, ROBOT_FAULT},
        {ROBOT_FAULT, ROBOT_RESET, ROBOT_IDLE},
        {ROBOT_MOVING, ROBOT_PAUSE, ROBOT_PAUSED},
        {ROBOT_PAUSED, ROBOT_RESUME, ROBOT_PAUSED},
        {ROBOT_PAUSED, ROBOT_RESUME, ROBOT_SELECTING},
        {ROBOT_PAUSED, ROBOT_DRIVE_FAULT, ROBOT_FAULT},
        {ROBOT_PAUSED, ROBOT_TIMEOUT, ROBOT_FAULT},
};

struct Coverage {
    int seen[COUNT_OF(expected_edges)];
    size_t total;
    size_t last;
};

static const RobotHandler implementations[] = {robot_switch, robot_table, robot_state_pattern};
static const char *const state_names[] = {
        "idle", "checking", "selecting", "moving", "stopping", "done", "fault", "paused",
};
static const char *const event_names[] = {
        "start", "tick", "arrived", "stopped", "timeout", "drive_fault", "reset", "pause", "resume",
};
static const char *const command_names[] = {
        "-", "move_to", "stop", "done_signal", "fault_signal", "clear_signal",
};

static int points_equal(struct RobotPoint a, struct RobotPoint b) {
    return a.x == b.x && a.y == b.y;
}

static int plant_ready(void *context) {
    const struct Plant *plant = context;

    return plant->condition != PLANT_NOT_READY;
}

static int plant_stopped(void *context) {
    const struct Plant *plant = context;

    return plant->mode == PLANT_IDLE;
}

static void plant_command(void *context, enum RobotCommand command, struct RobotPoint point) {
    struct Plant *plant = context;

    if (plant->command_count < COMMAND_CAPACITY) {
        plant->commands[plant->command_count] = command;
        plant->destinations[plant->command_count] = point;
    }
    ++plant->command_count;

    switch (command) {
    case ROBOT_MOVE_TO:
        plant->target = point;
        plant->ticks = 0;
        plant->mode = PLANT_TRAVELLING;
        ++plant->move_count;
        break;
    case ROBOT_STOP:
        if (plant->mode == PLANT_TRAVELLING || plant->mode == PLANT_AT_TARGET) {
            plant->mode = PLANT_BRAKING;
            plant->ticks = 0;
        }
        break;
    case ROBOT_SIGNAL_DONE:
    case ROBOT_SIGNAL_FAULT:
        plant->signal = command;
        break;
    case ROBOT_CLEAR_SIGNAL:
        plant->signal = ROBOT_NO_COMMAND;
        break;
    default:
        break;
    }
}

static int coordinate_step(int current, int target) {
    if (current < target) {
        return current + 1;
    }
    if (current > target) {
        return current - 1;
    }
    return current;
}

static enum RobotEvent plant_tick(struct Plant *plant) {
    if (plant->drive_fault) {
        plant->drive_fault = 0;
        return ROBOT_DRIVE_FAULT;
    }
    if (plant->mode == PLANT_TRAVELLING) {
        ++plant->ticks;
        if (plant->condition != PLANT_STUCK_MOVE) {
            if (plant->position.x != plant->target.x) {
                plant->position.x = coordinate_step(plant->position.x, plant->target.x);
            } else {
                plant->position.y = coordinate_step(plant->position.y, plant->target.y);
            }
            if (points_equal(plant->position, plant->target)) {
                plant->mode = PLANT_AT_TARGET;
                return ROBOT_ARRIVED;
            }
        }
        if (plant->ticks == WATCHDOG_TICKS) {
            return ROBOT_TIMEOUT;
        }
    } else if (plant->mode == PLANT_BRAKING) {
        ++plant->ticks;
        if (plant->condition != PLANT_STUCK_STOP && plant->ticks == 2) {
            plant->mode = PLANT_IDLE;
            return ROBOT_STOPPED;
        }
        if (plant->ticks == WATCHDOG_TICKS) {
            return ROBOT_TIMEOUT;
        }
    }
    return ROBOT_TICK;
}

static enum RobotEvent next_event(struct Plant *plant, char step) {
    if (step == 's') {
        return ROBOT_START;
    }
    if (step == 'r') {
        return ROBOT_RESET;
    }
    if (step == 'p') {
        return ROBOT_PAUSE;
    }
    if (step == 'c') {
        return ROBOT_RESUME;
    }
    if (step == 'f') {
        plant->drive_fault = 1;
    }
    return plant_tick(plant);
}

static int plants_equal(const struct Plant *a, const struct Plant *b) {
    size_t i;

    if (a->command_count != b->command_count || a->command_count > COMMAND_CAPACITY
        || !points_equal(a->position, b->position) || a->mode != b->mode
        || a->signal != b->signal) {
        return 0;
    }
    for (i = 0; i < a->command_count; ++i) {
        if (a->commands[i] != b->commands[i]
            || !points_equal(a->destinations[i], b->destinations[i])) {
            return 0;
        }
    }
    return 1;
}

static void print_step(unsigned int step, enum RobotState from, enum RobotEvent event,
                       const struct Robot *robot, const struct Plant *plant) {
    size_t i;

    printf("%2u  %-9s %-11s -> %-9s point=%u pos=(%d,%d)", step, state_names[from],
           event_names[event], state_names[robot->state], (unsigned int)robot->index + 1,
           plant->position.x, plant->position.y);
    for (i = 0; i < plant->command_count; ++i) {
        printf(" %s", command_names[plant->commands[i]]);
        if (plant->commands[i] == ROBOT_MOVE_TO) {
            printf("(%d,%d)", plant->destinations[i].x, plant->destinations[i].y);
        }
    }
    puts("");
}

static void cover(struct Coverage *coverage, enum RobotState from, enum RobotEvent event,
                  enum RobotState to) {
    size_t i;

    for (i = 0; i < COUNT_OF(expected_edges); ++i) {
        const struct Edge *edge = &expected_edges[i];

        if (edge->from == from && edge->event == event && edge->to == to && !coverage->seen[i]) {
            coverage->seen[i] = 1;
            coverage->last = i;
            ++coverage->total;
            return;
        }
    }
}

static int run_scenario(const struct Scenario *scenario, struct Coverage *coverage,
                        struct Coverage *suite, int verbose) {
    struct Plant plants[COUNT_OF(implementations)] = {0};
    struct Robot robots[COUNT_OF(implementations)];
    size_t i;
    const char *step;

    if (verbose) {
        printf("Scenario: %s\n", scenario->name);
    }
    for (i = 0; i < COUNT_OF(implementations); ++i) {
        struct RobotIO io;

        plants[i].condition = scenario->condition;
        io.context = &plants[i];
        io.ready = plant_ready;
        io.stopped = plant_stopped;
        io.command = plant_command;
        robot_init(&robots[i], route, scenario->route_count, io, implementations[i]);
    }

    for (step = scenario->steps; *step != '\0'; ++step) {
        enum RobotState from = robots[0].state;
        enum RobotEvent events[COUNT_OF(implementations)];

        for (i = 0; i < COUNT_OF(implementations); ++i) {
            plants[i].command_count = 0;
            events[i] = next_event(&plants[i], *step);
        }
        for (i = 0; i < COUNT_OF(implementations); ++i) {
            /* Replay the same input to all implementations. Compare plant feedback too. */
            robot_step(&robots[i], events[0]);
            if (events[i] != events[0] || robots[i].state != robots[0].state
                || robots[i].index != robots[0].index || !plants_equal(&plants[i], &plants[0])) {
                fprintf(stderr, "%s: trace mismatch at step %u, implementation %u\n",
                        scenario->name, (unsigned int)(step - scenario->steps + 1),
                        (unsigned int)i + 1);
                return EXIT_FAILURE;
            }
        }
        cover(coverage, from, events[0], robots[0].state);
        if (suite != NULL) {
            cover(suite, from, events[0], robots[0].state);
        }
        if (verbose) {
            print_step((unsigned int)(step - scenario->steps + 1), from, events[0], &robots[0],
                       &plants[0]);
        }
    }
    if (robots[0].state != scenario->final_state || robots[0].index != scenario->final_index
        || !points_equal(plants[0].position, scenario->final_position)
        || plants[0].signal != scenario->final_signal
        || plants[0].move_count != scenario->move_count) {
        fprintf(stderr, "%s: unexpected final result (state=%s, pos=(%d,%d), moves=%u)\n",
                scenario->name, state_names[robots[0].state], plants[0].position.x,
                plants[0].position.y, plants[0].move_count);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int robot_demo(const char *scenario) {
    struct Coverage coverage = {{0}, 0, 0};
    size_t i;

    for (i = 0; i < COUNT_OF(scenarios); ++i) {
        if (strcmp(scenario, scenarios[i].name) == 0) {
            int result = run_scenario(&scenarios[i], &coverage, NULL, 1);

            if (result == EXIT_SUCCESS) {
                puts("OK: switch, table and State traces match the expected outcome.");
            }
            return result;
        }
    }
    fprintf(stderr, "Unknown scenario '%s'. Available:", scenario);
    for (i = 0; i < COUNT_OF(scenarios); ++i) {
        fprintf(stderr, " %s", scenarios[i].name);
    }
    fputs("\n", stderr);
    return EXIT_FAILURE;
}

int robot_verify(void) {
    struct Coverage coverage = {{0}, 0, 0};
    size_t i;

    for (i = 0; i < COUNT_OF(scenarios); ++i) {
        struct Coverage scenario_coverage = {{0}, 0, 0};
        size_t previous_total = coverage.total;

        if (run_scenario(&scenarios[i], &scenario_coverage, &coverage, 0) != EXIT_SUCCESS) {
            return EXIT_FAILURE;
        }
        printf("%-18s traces equal, %2u transitions, %2u new\n", scenarios[i].name,
               (unsigned int)scenario_coverage.total,
               (unsigned int)(coverage.total - previous_total));
    }
    printf("Transition coverage: %u/%u (%u%%)\n", (unsigned int)coverage.total,
           (unsigned int)COUNT_OF(expected_edges),
           (unsigned int)(100 * coverage.total / COUNT_OF(expected_edges)));
    for (i = 0; i < COUNT_OF(expected_edges); ++i) {
        if (!coverage.seen[i]) {
            const struct Edge *edge = &expected_edges[i];
            printf("Uncovered: %s + %s -> %s\n", state_names[edge->from], event_names[edge->event],
                   state_names[edge->to]);
        }
    }
    if (coverage.total != COUNT_OF(expected_edges)) {
        return EXIT_FAILURE;
    }
    {
        const struct Edge *last = &expected_edges[coverage.last];
        printf("Last newly covered: %s + %s -> %s\n", state_names[last->from],
               event_names[last->event], state_names[last->to]);
    }
    return EXIT_SUCCESS;
}
