/**
 * @file solenoids.h
 * @brief Cutter solenoid (binary). Force control uses proportional pressure regulator.
 */

#ifndef SOLENOIDS_H
#define SOLENOIDS_H

#include <stdbool.h>

void solenoids_init(void);
void solenoid_cutter(bool on);

#endif /* SOLENOIDS_H */
