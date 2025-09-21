#include <sys/types.h>
#include <stdbool.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>


#ifndef FS_STRUCTS_H
#define FS_STRUCTS_H


#define MAX_INODES 128
#define MAX_FILE_SIZE 16384                           // 16 KB
#define MAX_DATA_BLOCKS (MAX_INODES * MAX_FILE_SIZE)  // 2 MB
#define MAX_PATH_LENGTH 4095
#define MAX_FILENAME 255
#define MAX_CHILDREN 16
#define MAX_DIR_DEPTH 5
#define ROOT_INODE_ID 0
#define DIRECTORY_MODE __S_IFDIR | 0755
#define REGULAR_FILE_MODE __S_IFREG | 0644
#define SYMLINK_MODE __S_IFLNK | 0777

#define ROOT_NAME "/"
#define ROOT_CHAR '/'
#define SLASH_CHAR '/'
#define NULL_TERMINATOR '\0'
#define NOT_FOUND -1


typedef enum {
	FILETYPE_REG,
	FILETYPE_DIR,
	FILETYPE_SYMLINK,
	FILETYPE_NOT_SPECIFIED,
} filetype_t;

typedef struct {
	int children[MAX_CHILDREN];
	int size;
	int depth;
} dir_t;

typedef struct {
	off_t size;
} reg_t;

typedef struct {
	char target[MAX_PATH_LENGTH];
} symlink_t;

typedef struct {
	int id;
	char name[MAX_FILENAME];
	int directory;
	bool used;
	filetype_t type;
	mode_t mode;
	uid_t uid;
	gid_t gid;
	struct timespec atime;
	struct timespec mtime;
} inode_t;

typedef struct {
	inode_t inodes[MAX_INODES];
	reg_t reg_data[MAX_INODES];
	dir_t dir_data[MAX_INODES];
	symlink_t symlink_data[MAX_INODES];
	char all_data[MAX_DATA_BLOCKS];
} filesystem_t;


#endif  // FS_STRUCTS_H
