#include "fs_utils.h"


inode_t *
fs_get_inode(filesystem_t *fs, const char *path, int *ret_code, filetype_t expected_type)
{
	if (!fs || !path) {
		*ret_code = -EINVAL;
		return NULL;
	}

	inode_t *inode = find_inode_by_path(fs, path);
	if (!inode || !inode->used) {
		*ret_code = -ENOENT;
		return NULL;
	}

	if (strlen(inode->name) >= MAX_FILENAME) {
		*ret_code = -ENAMETOOLONG;
		return NULL;
	}

	if (inode->type != expected_type &&
	    expected_type != FILETYPE_NOT_SPECIFIED) {
		*ret_code = -EINVAL;
		return NULL;
	}

	*ret_code = 0;
	return inode;
}

bool
is_size_valid(size_t size, off_t offset, int *ret_code)
{
	if (offset < 0 || offset >= MAX_FILE_SIZE) {
		*ret_code = -EINVAL;
		return false;
	}
	if (size <= 0 || size > MAX_FILE_SIZE) {
		*ret_code = -EINVAL;
		return false;
	}
	if (offset + size > MAX_FILE_SIZE) {
		*ret_code = -EFBIG;
		return false;
	}
	return true;
}

bool
does_path_exist(filesystem_t *fs, const char *path)
{
	if (!fs || !path)
		return false;
	inode_t *inode = find_inode_by_path(fs, path);
	return inode && inode->used;
}

void
remove_child_from_directory(filesystem_t *fs, int dir_id, int child_id)
{
	if (dir_id < 0 || dir_id >= MAX_INODES || child_id < 0 ||
	    child_id >= MAX_INODES)
		return;
	dir_t *dir = &fs->dir_data[dir_id];
	for (int i = 0; i < dir->size; i++) {
		if (dir->children[i] == child_id) {
			for (int j = i; j < dir->size - 1; j++) {
				dir->children[j] = dir->children[j + 1];
			}
			dir->size--;
			return;
		}
	}
}

inode_t *
find_inode_by_path(filesystem_t *fs, const char *path)
{
	for (int i = 0; i < MAX_INODES; i++) {
		inode_t *inode = &fs->inodes[i];
		if (!inode->used)
			continue;
		if (strcmp(inode->name, path) == 0) {
			return inode;
		}
	}
	return NULL;
}

int
find_free_inode_id(filesystem_t *fs)
{
	for (int i = 0; i < MAX_INODES; i++) {
		inode_t *inode = &fs->inodes[i];
		if (!inode->used) {
			return i;
		}
	}
	return -1;
}

void
get_parent_path(const char *path, char *parent_path)
{
	strncpy(parent_path, path, MAX_FILENAME);
	parent_path[MAX_FILENAME - 1] = NULL_TERMINATOR;
	char *last_slash = strrchr(parent_path, SLASH_CHAR);
	if (last_slash) {
		if (last_slash == parent_path) {
			parent_path[1] = NULL_TERMINATOR;
		} else
			*last_slash = NULL_TERMINATOR;
	} else
		strcpy(parent_path, ROOT_NAME);
}

void
init_reg_metadata(filesystem_t *fs, int id, size_t size)
{
	fs->reg_data[id].size = size;
}

void
init_dir_metadata(filesystem_t *fs, int id, int size, int parent_dir_id)
{
	fs->dir_data[id].size = size;
	if (id == 0) {
		fs->dir_data[id].depth = 0;
	} else {
		fs->dir_data[id].depth = fs->dir_data[parent_dir_id].depth + 1;
	}
}

void
init_symlink_metadata(filesystem_t *fs, int id, const char *target)
{
	strncpy(fs->symlink_data[id].target, target, strlen(target) + 1);
	fs->symlink_data[id].target[strlen(target)] = NULL_TERMINATOR;
}

void
init_inode(filesystem_t *fs,
           inode_t *inode,
           int id,
           const char *name,
           filetype_t type,
           int parent_dir_id,
           const char *target)
{
	strcpy(inode->name, name);
	inode->id = id;
	inode->type = type;
	inode->used = true;
	inode->uid = getuid();
	inode->gid = getgid();
	inode->directory = parent_dir_id;
	clock_gettime(CLOCK_REALTIME, &inode->atime);
	clock_gettime(CLOCK_REALTIME, &inode->mtime);
	if (type == FILETYPE_REG) {
		inode->mode = REGULAR_FILE_MODE;
		init_reg_metadata(fs, id, 0);
	} else if (type == FILETYPE_DIR) {
		inode->mode = DIRECTORY_MODE;
		init_dir_metadata(fs, id, 0, parent_dir_id);
	} else if (type == FILETYPE_SYMLINK && target) {
		inode->mode = SYMLINK_MODE;
		init_symlink_metadata(fs, id, target);
	}
	if (id != 0) {
		fs->dir_data[parent_dir_id].size++;
		fs->dir_data[parent_dir_id]
		        .children[fs->dir_data[parent_dir_id].size - 1] = id;
	}
}

int
fs_create_inode(filesystem_t *fs,
                const char *path,
                mode_t mode,
                uid_t uid,
                gid_t gid,
                int *new_inode_id,
                int *parent_inode_id,
                filetype_t type,
                const char *target)
{
	int error_code;
	char parent_path[MAX_FILENAME];
	get_parent_path(path, parent_path);
	inode_t *parent_inode =
	        fs_get_inode(fs, parent_path, &error_code, FILETYPE_DIR);
	if (!parent_inode)
		return error_code;
	int free_index = find_free_inode_id(fs);
	if ((fs->dir_data[parent_inode->id].size >= MAX_CHILDREN) ||
	    (free_index < 0))
		return -ENOSPC;
	if ((type == FILETYPE_DIR) &&
	    (fs->dir_data[parent_inode->id].depth >= MAX_DIR_DEPTH))
		return -ENOSPC;
	inode_t *inode = &fs->inodes[free_index];
	if (!inode) {
		return -ENOSPC;
	}
	if (type == FILETYPE_DIR) {
		init_inode(fs,
		           inode,
		           free_index,
		           path,
		           FILETYPE_DIR,
		           parent_inode->id,
		           NULL);
	} else if (type == FILETYPE_REG) {
		init_inode(fs,
		           inode,
		           free_index,
		           path,
		           FILETYPE_REG,
		           parent_inode->id,
		           NULL);
	} else if (type == FILETYPE_SYMLINK && target) {
		init_inode(fs,
		           inode,
		           free_index,
		           path,
		           FILETYPE_SYMLINK,
		           parent_inode->id,
		           target);
	}
	*new_inode_id = free_index;
	*parent_inode_id = parent_inode->id;
	return 0;
}

int
fs_remove_inode(filesystem_t *fs, const char *path, filetype_t type)
{
	int error_code;
	inode_t *inode = NULL;
	inode = fs_get_inode(fs, path, &error_code, type);
	if (!inode)
		return error_code;
	if (inode->type == FILETYPE_DIR && fs->dir_data[inode->id].size != 0)
		return -ENOTEMPTY;
	clock_gettime(CLOCK_REALTIME, &fs->inodes[inode->directory].mtime);
	remove_child_from_directory(fs, inode->directory, inode->id);
	if (inode->type == FILETYPE_REG) {
		memset(fs->all_data + (inode->id * MAX_FILE_SIZE), 0, MAX_FILE_SIZE);
		memset(&fs->reg_data[inode->id], 0, sizeof(reg_t));
	} else if (inode->type == FILETYPE_DIR) {
		memset(&fs->dir_data[inode->id], 0, sizeof(dir_t));
	} else if (inode->type == FILETYPE_SYMLINK) {
		memset(&fs->symlink_data[inode->id], 0, sizeof(symlink_t));
	}
	memset(inode, 0, sizeof(inode_t));
	inode->used = false;
	return 0;
}
