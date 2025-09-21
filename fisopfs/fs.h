#include "fs_structs.h"
#include <sys/file.h>


#define READ_AVAILABLE 1
#define ENTRIES_ENDED 0
#define CURRENT_DIR_NAME "."
#define PARENT_DIR_NAME ".."
#define SUCCESS 0

#define INIT_OPEN_ERR -1
#define INIT_MALLOC_ERR -2
#define INIT_WARNING_SCRATCH 1
#define DESTROY_OPEN_ERR -1
#define DESTROY_WRITE_ERR -2


int fs_get_attribute(void *private_data, const char *path, struct stat *st);

int fs_create_file(void *private_data,
                   const char *path,
                   mode_t mode,
                   uid_t uid,
                   gid_t gid,
                   int *new_inode_id,
                   int *parent_inode_id);

int fs_remove_file(void *private_data, const char *path);

int fs_read(void *private_data,
            const char *path,
            char *buffer,
            size_t size,
            off_t offset);

int fs_write(void *private_data,
             const char *path,
             const char *buffer,
             size_t size,
             off_t offset);

int fs_truncate(void *private_data, const char *path, off_t size, int *old_size);

int fs_utimens(void *private_data, const char *path, const struct timespec tv[2]);

int fs_create_directory(void *private_data,
                        const char *path,
                        mode_t mode,
                        uid_t uid,
                        gid_t gid,
                        int *new_inode_id,
                        int *parent_inode_id);

int fs_remove_directory(void *private_data, const char *path);

int fs_read_dir_entry(void *private_data,
                      const char *path,
                      void *buffer,
                      char entry[MAX_PATH_LENGTH],
                      int read_index);

void *fs_init(int *error_code, const char *filedisk_path);

void fs_destroy(void *private_data, const char *filedisk_path, int *error_code);

int fs_flush(void *private_data, const char *filedisk_path);

int fs_create_symlink(void *private_data,
                      const char *path,
                      const char *linkname,
                      mode_t mode,
                      uid_t uid,
                      gid_t gid,
                      int *new_inode_id,
                      int *parent_inode_id);

int fs_readlink(void *private_data, const char *path, char *buf, size_t size);
