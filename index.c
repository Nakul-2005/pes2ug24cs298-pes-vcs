#include "index.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Load index from .pes/index
int index_load(Index *idx) {
    FILE *f = fopen(INDEX_FILE, "r");

    // If index doesn't exist → treat as empty
    if (!f) {
        idx->count = 0;
        return 0;
    }

    idx->count = 0;

    while (fscanf(f, "%s %s",
                  idx->entries[idx->count].filename,
                  idx->entries[idx->count].hash_hex) == 2) {
        idx->count++;
    }

    fclose(f);
    return 0;
}

// Save index to .pes/index
int index_save(Index *idx) {
    FILE *f = fopen(INDEX_FILE, "w");
    if (!f) return -1;

    for (int i = 0; i < idx->count; i++) {
        fprintf(f, "%s %s\n",
                idx->entries[i].filename,
                idx->entries[i].hash_hex);
    }

    fclose(f);
    return 0;
}

// Add file to index
int index_add(Index *idx, const char *filename) {
    // Load existing index
    if (index_load(idx) != 0) return -1;

    FILE *f = fopen(filename, "rb");
    if (!f) return -1;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char *buffer = malloc(size);
    if (!buffer) {
        fclose(f);
        return -1;
    }

    fread(buffer, 1, size, f);
    fclose(f);

    ObjectID id;
    if (object_write(OBJ_BLOB, buffer, size, &id) != 0) {
        free(buffer);
        return -1;
    }

    free(buffer);

    char hash_hex[HASH_HEX_SIZE + 1];
    hash_to_hex(&id, hash_hex);

    // If file already exists → update hash
    for (int i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].filename, filename) == 0) {
            strcpy(idx->entries[i].hash_hex, hash_hex);
            return index_save(idx);
        }
    }

    // Add new entry
    strcpy(idx->entries[idx->count].filename, filename);
    strcpy(idx->entries[idx->count].hash_hex, hash_hex);
    idx->count++;

    return index_save(idx);
}

// Show staged files
void index_status(Index *idx) {
    if (index_load(idx) != 0) {
        printf("error: failed to load index\n");
        return;
    }

    if (idx->count == 0) {
        printf("No files staged.\n");
        return;
    }

    printf("Staged files:\n");
    for (int i = 0; i < idx->count; i++) {
        printf("  %s\n", idx->entries[i].filename);
    }
}