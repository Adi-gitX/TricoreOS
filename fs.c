#include <stdio.h>
#include <stddef.h>
#include "fs.h"
#include "memory.h"
#include "string.h"

typedef struct {
    char  name[FS_MAX_NAME + 1];
    char *data;
    int   size;
    int   in_use;
} File;

static File files[FS_MAX_FILES];

static int find_slot(const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (files[i].in_use && my_strcmp(files[i].name, name) == 0) return i;
    }
    return -1;
}

static int find_free_slot(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!files[i].in_use) return i;
    }
    return -1;
}

void fs_init(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        files[i].in_use   = 0;
        files[i].data     = NULL;
        files[i].size     = 0;
        files[i].name[0]  = '\0';
    }
    printf("[fs] Virtual file system ready (%d slots, %d-char names).\n",
           FS_MAX_FILES, FS_MAX_NAME);
}

int fs_exists(const char *name) {
    return find_slot(name) >= 0;
}

int fs_create(const char *name) {
    if (name == NULL || name[0] == '\0') {
        printf("fs: filename cannot be empty.\n");
        return 0;
    }
    if (my_strlen(name) > FS_MAX_NAME) {
        printf("fs: filename too long (max %d chars).\n", FS_MAX_NAME);
        return 0;
    }
    if (find_slot(name) >= 0) {
        printf("fs: '%s' already exists.\n", name);
        return 0;
    }

    int slot = find_free_slot();
    if (slot < 0) {
        printf("fs: file table full (max %d files).\n", FS_MAX_FILES);
        return 0;
    }

    my_strncpy(files[slot].name, name, FS_MAX_NAME);
    files[slot].name[FS_MAX_NAME] = '\0';
    files[slot].data    = NULL;
    files[slot].size    = 0;
    files[slot].in_use  = 1;
    return 1;
}

int fs_write(const char *name, const char *content) {
    int slot = find_slot(name);
    if (slot < 0) {
        if (!fs_create(name)) return 0;
        slot = find_slot(name);
    }

    int len = (content == NULL) ? 0 : my_strlen(content);

    if (files[slot].data != NULL) {
        os_free(files[slot].data);
        files[slot].data = NULL;
        files[slot].size = 0;
    }

    if (len == 0) return 1;

    char *buf = (char *)os_alloc(len + 1);
    if (buf == NULL) {
        return 0;
    }

    for (int i = 0; i < len; i++) buf[i] = content[i];
    buf[len] = '\0';

    files[slot].data = buf;
    files[slot].size = len;
    return 1;
}

int fs_read(const char *name, const char **out_data, int *out_size) {
    int slot = find_slot(name);
    if (slot < 0) return 0;
    if (out_data) *out_data = files[slot].data;
    if (out_size) *out_size = files[slot].size;
    return 1;
}

int fs_delete(const char *name) {
    int slot = find_slot(name);
    if (slot < 0) {
        printf("fs: '%s' not found.\n", name);
        return 0;
    }
    if (files[slot].data != NULL) {
        os_free(files[slot].data);
    }
    files[slot].data    = NULL;
    files[slot].size    = 0;
    files[slot].in_use  = 0;
    files[slot].name[0] = '\0';
    return 1;
}

void fs_list(void) {
    int count = 0, total_bytes = 0;
    printf("┌────────────────────────────────┬──────────┐\n");
    printf("│ Name                           │   Size   │\n");
    printf("├────────────────────────────────┼──────────┤\n");
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!files[i].in_use) continue;
        printf("│ %-30s │ %6d B │\n", files[i].name, files[i].size);
        count++;
        total_bytes += files[i].size;
    }
    if (count == 0) {
        printf("│  (no files)                    │          │\n");
    }
    printf("├────────────────────────────────┴──────────┤\n");
    printf("│  %2d file(s), %5d byte(s) total            │\n", count, total_bytes);
    printf("└───────────────────────────────────────────┘\n");
}

int fs_stat(const char *name) {
    int slot = find_slot(name);
    if (slot < 0) {
        printf("stat: '%s' not found.\n", name);
        return 0;
    }
    printf("Name : %s\n",     files[slot].name);
    printf("Slot : %d\n",     slot);
    printf("Size : %d byte(s)\n", files[slot].size);
    printf("Data : %s\n",     files[slot].data ? "allocated in pool" : "(empty)");
    return 1;
}
