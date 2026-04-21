#ifndef INDEX_H
#define INDEX_H

#include "pes.h"

// Load index from disk
int index_load(Index *idx);

// Save index to disk
int index_save(Index *idx);

// Add file to index
int index_add(Index *idx, const char *filename);

// Show staged files
void index_status(Index *idx);

#endif