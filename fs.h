#ifndef TRICOREOS_FS_H
#define TRICOREOS_FS_H

#define FS_MAX_FILES   16
#define FS_MAX_NAME    31

void fs_init(void);
int  fs_create (const char *name);
int  fs_write  (const char *name, const char *content);
int  fs_read   (const char *name, const char **out_data, int *out_size);
int  fs_delete (const char *name);
void fs_list   (void);
int  fs_stat   (const char *name);
int  fs_exists (const char *name);

#endif
