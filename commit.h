#ifndef COMMIT_H
#define COMMIT_H

#include "pes.h"

// Create a commit from current index
int commit_create(const char *message);

// Print commit history
void commit_walk(void);

#endif