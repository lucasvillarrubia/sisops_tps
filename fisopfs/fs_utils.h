#include "fs_structs.h"


inode_t *fs_get_inode(filesystem_t *fs,
                      const char *path,
                      int *ret_code,
                      filetype_t expected_type);

bool is_size_valid(size_t size, off_t offset, int *ret_code);

bool does_path_exist(filesystem_t *fs, const char *path);

void remove_child_from_directory(filesystem_t *fs, int dir_id, int child_id);

inode_t *find_inode_by_path(filesystem_t *, const char *);

int find_free_inode_id(filesystem_t *);

void init_inode(
        filesystem_t *, inode_t *, int, const char *, filetype_t, int, const char *);

int fs_create_inode(filesystem_t *fs,
                    const char *path,
                    mode_t mode,
                    uid_t uid,
                    gid_t gid,
                    int *new_inode_id,
                    int *parent_inode_id,
                    filetype_t type,
                    const char *target);

int fs_remove_inode(filesystem_t *fs, const char *path, filetype_t type);

void get_parent_path(const char *, char *);
