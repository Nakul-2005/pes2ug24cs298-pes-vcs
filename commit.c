#include "commit.h"
#include "index.h"
#include "tree.h"
#include "pes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ─── CREATE COMMIT ──────────────────────────────────────────────────────────

int commit_create(const char *message) {
    Index idx;

    if (index_load(&idx) != 0) {
        printf("error: failed to load index\n");
        return -1;
    }

    if (idx.count == 0) {
        printf("nothing to commit\n");
        return -1;
    }

    // ✅ USE CORRECT TREE FUNCTION
    ObjectID tree_id;
    if (tree_from_index(&idx, &tree_id) != 0) {
        printf("error: failed to create tree\n");
        return -1;
    }

    char tree_hash[HASH_HEX_SIZE + 1];
    hash_to_hex(&tree_id, tree_hash);

    // build commit content
    char commit_data[8192] = {0};

    strcat(commit_data, "tree ");
    strcat(commit_data, tree_hash);
    strcat(commit_data, "\n");

    // parent commit
    FILE *head = fopen(HEAD_FILE, "r");
    if (head) {
        char ref_line[256];

        if (fgets(ref_line, sizeof(ref_line), head)) {
            ref_line[strcspn(ref_line, "\n")] = 0;

            if (strncmp(ref_line, "ref:", 4) == 0) {
                char *ref_path = ref_line + 5;

                FILE *ref = fopen(ref_path, "r");
                if (ref) {
                    char parent_hash[HASH_HEX_SIZE + 1];

                    if (fgets(parent_hash, sizeof(parent_hash), ref)) {
                        parent_hash[strcspn(parent_hash, "\n")] = 0;

                        strcat(commit_data, "parent ");
                        strcat(commit_data, parent_hash);
                        strcat(commit_data, "\n");
                    }
                    fclose(ref);
                }
            }
        }
        fclose(head);
    }

    // author
    strcat(commit_data, "author ");
    strcat(commit_data, pes_author());
    strcat(commit_data, "\n");

    // message
    strcat(commit_data, "message ");
    strcat(commit_data, message);
    strcat(commit_data, "\n");

    ObjectID commit_id;
    if (object_write(OBJ_COMMIT, commit_data, strlen(commit_data), &commit_id) != 0) {
        return -1;
    }

    char commit_hash[HASH_HEX_SIZE + 1];
    hash_to_hex(&commit_id, commit_hash);

    // update HEAD
    FILE *head_file = fopen(HEAD_FILE, "r");
    if (!head_file) return -1;

    char ref_line[256];
    fgets(ref_line, sizeof(ref_line), head_file);
    fclose(head_file);

    if (strncmp(ref_line, "ref:", 4) != 0) return -1;

    char *ref_path = ref_line + 5;
    ref_path[strcspn(ref_path, "\n")] = 0;

    FILE *ref = fopen(ref_path, "w");
    if (!ref) return -1;

    fprintf(ref, "%s\n", commit_hash);
    fclose(ref);

    return 0;
}

// ─── LOG / WALK COMMITS ─────────────────────────────────────────────────────

void commit_walk(void) {
    FILE *head = fopen(HEAD_FILE, "r");
    if (!head) {
        printf("No commits yet.\n");
        return;
    }

    char ref_line[256];
    if (!fgets(ref_line, sizeof(ref_line), head)) {
        fclose(head);
        printf("No commits yet.\n");
        return;
    }
    fclose(head);

    if (strncmp(ref_line, "ref:", 4) != 0) {
        printf("No commits yet.\n");
        return;
    }

    char *ref_path = ref_line + 5;
    ref_path[strcspn(ref_path, "\n")] = 0;

    FILE *ref = fopen(ref_path, "r");
    if (!ref) {
        printf("No commits yet.\n");
        return;
    }

    char commit_hash[HASH_HEX_SIZE + 1];
    if (!fgets(commit_hash, sizeof(commit_hash), ref)) {
        fclose(ref);
        printf("No commits yet.\n");
        return;
    }
    fclose(ref);

    commit_hash[strcspn(commit_hash, "\n")] = 0;

    while (1) {
        printf("commit %s\n", commit_hash);

        ObjectID id;
        if (hex_to_hash(commit_hash, &id) != 0) break;

        ObjectType type;
        void *data;
        size_t len;

        if (object_read(&id, &type, &data, &len) != 0) break;

        char *content = (char *)data;

        char *msg = strstr(content, "message ");
        if (msg) {
            msg += 8;
            printf("    %s\n\n", msg);
        }

        char *parent = strstr(content, "parent ");
        if (!parent) {
            free(data);
            break;
        }

        parent += 7;
        char next_hash[HASH_HEX_SIZE + 1];
        sscanf(parent, "%s", next_hash);

        free(data);

        strcpy(commit_hash, next_hash);
    }
}