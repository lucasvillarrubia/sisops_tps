#include "fs.h"
#include "fs_utils.h"

int
fs_get_attribute(void *private_data, const char *path, struct stat *st)
{
	int error_code;
	filesystem_t *fs = (filesystem_t *) private_data;
	inode_t *inode =
	        fs_get_inode(fs, path, &error_code, FILETYPE_NOT_SPECIFIED);
	if (!inode)
		return error_code;
	memset(st, 0, sizeof(struct stat));
	st->st_uid = inode->uid;
	st->st_gid = inode->gid;
	st->st_mode = inode->mode;
	st->st_nlink = (inode->type == FILETYPE_DIR) ? 2 : 1;
	st->st_size =
	        (inode->type == FILETYPE_REG) ? fs->reg_data[inode->id].size : 0;
	st->st_atime = inode->atime.tv_sec;
	st->st_mtime = inode->mtime.tv_sec;
	return SUCCESS;
}

int
fs_read(void *private_data, const char *path, char *buffer, size_t size, off_t offset)
{
	int error_code;
	filesystem_t *fs = (filesystem_t *) private_data;
	inode_t *inode = fs_get_inode(fs, path, &error_code, FILETYPE_REG);
	if (!inode || !is_size_valid(size, offset, &error_code))
		return error_code;
	reg_t *reg_data = &fs->reg_data[inode->id];
	if (offset >= reg_data->size)
		return 0;
	size_t bytes_available = reg_data->size - offset;
	size_t bytes_to_read = size < bytes_available ? size : bytes_available;
	if (bytes_to_read <= 0)
		return 0;
	char *file_data = fs->all_data + (inode->id * MAX_FILE_SIZE);
	memcpy(buffer, file_data + offset, bytes_to_read);
	clock_gettime(CLOCK_REALTIME, &inode->atime);
	return bytes_to_read;
}

int
fs_write(void *private_data, const char *path, const char *buf, size_t size, off_t offset)
{
	int error_code;
	filesystem_t *fs = (filesystem_t *) private_data;
	inode_t *inode = fs_get_inode(fs, path, &error_code, FILETYPE_REG);
	if (!inode || !is_size_valid(size, offset, &error_code))
		return error_code;
	reg_t *reg_data = &fs->reg_data[inode->id];
	char *file_data = fs->all_data + (inode->id * MAX_FILE_SIZE);
	memcpy(file_data + offset, buf, size);
	if (offset + size > reg_data->size)
		reg_data->size = offset + size;
	clock_gettime(CLOCK_REALTIME, &inode->mtime);
	clock_gettime(CLOCK_REALTIME, &inode->atime);
	return size;
}

int
fs_create_file(void *private_data,
               const char *path,
               mode_t mode,
               uid_t uid,
               gid_t gid,
               int *new_inode_id,
               int *parent_inode_id)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	return fs_create_inode(fs,
	                       path,
	                       mode,
	                       uid,
	                       gid,
	                       new_inode_id,
	                       parent_inode_id,
	                       FILETYPE_REG,
	                       NULL);
}

int
fs_truncate(void *private_data, const char *path, off_t size, int *old_size)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	if (size < 0 || size > MAX_FILE_SIZE) {
		return -EINVAL;
	}
	int error_code;
	inode_t *inode = fs_get_inode(fs, path, &error_code, FILETYPE_REG);
	if (!inode)
		return error_code;
	reg_t *reg_data = &fs->reg_data[inode->id];
	*old_size = reg_data->size;
	if (size < reg_data->size)
		memset(fs->all_data + (inode->id * MAX_FILE_SIZE) + size,
		       0,
		       reg_data->size - size);
	clock_gettime(CLOCK_REALTIME, &inode->mtime);
	reg_data->size = size;
	return SUCCESS;
}

int
fs_remove_file(void *private_data, const char *path)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	return fs_remove_inode(fs, path, FILETYPE_NOT_SPECIFIED);
}

int
fs_create_directory(void *private_data,
                    const char *path,
                    mode_t mode,
                    uid_t uid,
                    gid_t gid,
                    int *new_inode_id,
                    int *parent_inode_id)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	return fs_create_inode(fs,
	                       path,
	                       mode,
	                       uid,
	                       gid,
	                       new_inode_id,
	                       parent_inode_id,
	                       FILETYPE_DIR,
	                       NULL);
}

int
fs_remove_directory(void *private_data, const char *path)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	return fs_remove_inode(fs, path, FILETYPE_DIR);
}

int
fs_read_dir_entry(void *private_data,
                  const char *path,
                  void *buffer,
                  char entry[MAX_PATH_LENGTH],
                  int read_index)
{
	int error_code;
	filesystem_t *fs = (filesystem_t *) private_data;
	inode_t *dir_inode = fs_get_inode(fs, path, &error_code, FILETYPE_DIR);
	if (!dir_inode)
		return error_code;
	if (read_index == 0) {
		strcpy(entry, CURRENT_DIR_NAME);
		return READ_AVAILABLE;
	} else if (read_index == 1) {
		strcpy(entry, PARENT_DIR_NAME);
		return READ_AVAILABLE;
	}
	dir_t *dir_data = &fs->dir_data[dir_inode->id];
	if (read_index < 0 || read_index >= dir_data->size + 2)
		return ENTRIES_ENDED;
	int i = read_index - 2;
	int dir_child_id = dir_data->children[i];
	if (dir_child_id < 0 || dir_child_id >= MAX_INODES ||
	    !fs->inodes[dir_child_id].used)
		return -ENOENT;
	int entry_id = fs->inodes[dir_child_id].id;
	const char *full_name = fs->inodes[entry_id].name;
	const char *slash = strrchr(full_name, '/');
	const char *basename = (slash) ? slash + 1 : full_name;
	if (!basename || basename[0] == '\0')
		return -EFAULT;
	strcpy(entry, basename);
	return READ_AVAILABLE;
}

int
fs_utimens(void *private_data, const char *path, const struct timespec tv[2])
{
	int error_code;
	filesystem_t *fs = (filesystem_t *) private_data;
	inode_t *inode =
	        fs_get_inode(fs, path, &error_code, FILETYPE_NOT_SPECIFIED);
	if (!inode)
		return error_code;
	inode->atime = tv[0];
	inode->mtime = tv[1];
	return SUCCESS;
}

void *
fs_init(int *error_code, const char *filedisk_path)
{
	int fd = open(filedisk_path, O_RDONLY);
	if (fd < 0 && errno != ENOENT) {
		*error_code = INIT_OPEN_ERR;
		return NULL;
	}

	filesystem_t *fs = malloc(sizeof(filesystem_t));
	if (!fs) {
		*error_code = INIT_MALLOC_ERR;
		return NULL;
	}

	ssize_t read_bytes = read(fd, fs, sizeof(filesystem_t));
	close(fd);
	if (read_bytes != sizeof(filesystem_t)) {
		memset(fs, 0, sizeof(filesystem_t));
		inode_t *inode = &fs->inodes[ROOT_INODE_ID];
		init_inode(fs,
		           inode,
		           ROOT_INODE_ID,
		           ROOT_NAME,
		           FILETYPE_DIR,
		           ROOT_INODE_ID,
		           NULL);
		*error_code = INIT_WARNING_SCRATCH;
	} else
		*error_code = SUCCESS;
	return fs;
}

void
fs_destroy(void *private_data, const char *filedisk_path, int *error_code)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	if (!fs)
		return;
	int fd = open(filedisk_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		*error_code = DESTROY_OPEN_ERR;
		return;
	} else if (write(fd, fs, sizeof(filesystem_t)) != sizeof(filesystem_t)) {
		*error_code = DESTROY_WRITE_ERR;
	} else
		*error_code = SUCCESS;
	close(fd);
	free(fs);
}

int
fs_flush(void *private_data, const char *filedisk_path)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	if (!fs)
		return -EINVAL;
	int fd = open(filedisk_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		perror("[error] fs_flush - error al abrir el archivo de disco");
		return -EIO;
	}
	ssize_t written = write(fd, fs, sizeof(filesystem_t));
	close(fd);
	if (written != sizeof(filesystem_t))
		return -EIO;
	return SUCCESS;
}

int
fs_create_symlink(void *private_data,
                  const char *path,
                  const char *linkname,
                  mode_t mode,
                  uid_t uid,
                  gid_t gid,
                  int *new_inode_id,
                  int *parent_inode_id)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	if (!fs || !linkname || !path) {
		return -EINVAL;
	} else if (strlen(linkname) >= MAX_PATH_LENGTH ||
	           strlen(path) >= MAX_PATH_LENGTH) {
		return -ENAMETOOLONG;
	}
	return fs_create_inode(fs,
	                       linkname,
	                       mode,
	                       uid,
	                       gid,
	                       new_inode_id,
	                       parent_inode_id,
	                       FILETYPE_SYMLINK,
	                       path);
}

int
fs_readlink(void *private_data, const char *path, char *buf, size_t size)
{
	filesystem_t *fs = (filesystem_t *) private_data;
	if (!fs) {
		return -EINVAL;
	}
	inode_t *inode = find_inode_by_path(fs, path);
	if (!inode || inode->type != FILETYPE_SYMLINK) {
		return -EINVAL;
	}
	const char *target = fs->symlink_data[inode->id].target;
	if (strlen(target) >= size)
		return -ENAMETOOLONG;
	if (!target || target[0] == '\0') {
		return -EFAULT;
	}
	strncpy(buf, target, strlen(target) + 1);
	buf[size - 1] = '\0';
	clock_gettime(CLOCK_REALTIME, &inode->atime);
	return 0;
}
