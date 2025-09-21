#define FUSE_USE_VERSION 30

#include <fuse.h>
#include "fs.h"


#define DEFAULT_FILE_DISK "persistence_file.fisopfs"
bool using_default_filedisk = true;
char *filedisk = NULL;

static int
fisopfs_getattr(const char *path, struct stat *st)
{
	printf("[debug] fisopfs_getattr - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int result = fs_get_attribute(fs, path, st);
	if (result == -ENOENT) {
		printf("[getattr] archivo o directorio no encontrado: %s\n", path);
	} else if (result != 0)
		fprintf(stderr,
		        "[error] en getattr para %s: %s\n",
		        path,
		        strerror(-result));
	return result;
}

static int
fisopfs_readdir(const char *path,
                void *buffer,
                fuse_fill_dir_t filler,
                off_t offset,
                struct fuse_file_info *fi)
{
	printf("[debug] fisopfs_readdir - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	char entry[MAX_PATH_LENGTH];
	int reading_status = READ_AVAILABLE;
	for (int i = 0; reading_status == READ_AVAILABLE; i++) {
		reading_status = fs_read_dir_entry(fs, path, buffer, entry, i);
		if (reading_status == ENTRIES_ENDED)
			break;
		if (reading_status < 0) {
			fprintf(stderr,
			        "[error] fisopfs_readdir - error al leer "
			        "directorio %s: %s\n",
			        path,
			        strerror(reading_status));
			return reading_status;
		}
		filler(buffer, entry, NULL, 0);
		printf("[readdir] entrada %d: %s\n", i, entry);
	}
	printf("[readdir] directorio %s leído correctamente\n", path);
	return 0;
}

static int
fisopfs_read(const char *path,
             char *buffer,
             size_t size,
             off_t offset,
             struct fuse_file_info *fi)
{
	printf("[debug] fisopfs_read - path: %s, size: %lu, offset: %ld\n",
	       path,
	       size,
	       offset);
	void *fs = fuse_get_context()->private_data;
	int bytes_read = fs_read(fs, path, buffer, size, offset);
	if (bytes_read < 0) {
		fprintf(stderr,
		        "[error] fisopfs_read - error al leer %s, size: %lu, "
		        "offset: %ld: %s\n",
		        path,
		        size,
		        offset,
		        strerror(-bytes_read));
	} else {
		printf("[read] archivo %s leído, offset %ld, size %d\n",
		       path,
		       offset,
		       bytes_read);
	}
	return bytes_read;
}

static int
fisopfs_create(const char *path, mode_t mode, struct fuse_file_info *fi)
{
	printf("[debug] fisopfs_create - path: %s, mode: %o\n", path, mode);
	void *fs = fuse_get_context()->private_data;
	int free_index, parent_id;
	int result = fs_create_file(
	        fs, path, mode, getuid(), getgid(), &free_index, &parent_id);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_create - error al crear %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[create] archivo %s creado en inode %d y directorio "
		       "%d\n",
		       path,
		       free_index,
		       parent_id);
	}
	return result;
}

static int
fisopfs_write(const char *path,
              const char *buf,
              size_t size,
              off_t offset,
              struct fuse_file_info *fi)
{
	printf("[debug] fisopfs_write - path: %s, size: %lu, offset: %ld\n",
	       path,
	       size,
	       offset);
	void *fs = fuse_get_context()->private_data;
	int new_file_size = fs_write(fs, path, buf, size, offset);
	if (new_file_size < 0) {
		fprintf(stderr,
		        "[error] fisopfs_write - error al escribir %s, size: "
		        "%lu, offset: %ld: %s\n",
		        path,
		        size,
		        offset,
		        strerror(-new_file_size));
	} else {
		printf("[write] archivo %s escrito, offset %ld, size %lu\n",
		       path,
		       offset,
		       size);
	}
	return new_file_size;
}

static int
fisopfs_truncate(const char *path, off_t size)
{
	printf("[debug] fisopfs_truncate - path: %s, size: %ld\n", path, size);
	void *fs = fuse_get_context()->private_data;
	int old_size;
	int result = fs_truncate(fs, path, size, &old_size);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_truncate - error al truncar %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		if (size == old_size) {
			printf("[truncate] archivo %s ya tiene el tamaño %ld, "
			       "no se requiere truncar\n",
			       path,
			       size);
		} else if (size > old_size) {
			printf("[truncate] archivo %s ampliado a %ld bytes, no "
			       "se requiere truncar\n",
			       path,
			       size);
		} else {
			printf("[truncate] archivo %s truncado, nuevo tamaño "
			       "%ld\n",
			       path,
			       size);
		}
	}
	return result;
}

static int
fisopfs_unlink(const char *path)
{
	printf("[debug] fisopfs_unlink - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int result = fs_remove_file(fs, path);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_unlink - error al eliminar %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[unlink] se eliminó %s\n", path);
	}
	return result;
}

static int
fisopfs_mkdir(const char *path, mode_t mode)
{
	printf("[debug] fisopfs_mkdir - path: %s, mode: %o\n", path, mode);
	void *fs = fuse_get_context()->private_data;
	int free_index, parent_id;
	int result = fs_create_directory(
	        fs, path, mode, getuid(), getgid(), &free_index, &parent_id);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_mkdir - error al crear el directorio "
		        "%s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[mkdir] directorio %s creado en inode %d y padre %d\n",
		       path,
		       free_index,
		       parent_id);
	}
	return 0;
}

static int
fisopfs_rmdir(const char *path)
{
	printf("[debug] fisopfs_rmdir - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int result = fs_remove_directory(fs, path);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_rmdir - error al eliminar el "
		        "directorio %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[rmdir] se eliminó el directorio %s\n", path);
	}
	return result;
}

static int
fisopfs_utimens(const char *path, const struct timespec tv[2])
{
	printf("[debug] fisopfs_utimens - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int result = fs_utimens(fs, path, tv);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_utimens - error al actualizar tiempos "
		        "de %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[utimens] actualizó el tiempo para: %s\n", path);
	}
	return result;
}

static void *
fisopfs_init(struct fuse_conn_info *conn)
{
	printf("[debug] fisopfs_init - inicializando sistema de archivos\n");
	int init_result;
	void *private_data = fs_init(&init_result, filedisk);
	if (!private_data) {
		if (init_result == INIT_OPEN_ERR) {
			fprintf(stderr,
			        "[error] fisopfs_init - error al abrir el "
			        "archivo de disco: %s\n",
			        strerror(errno));
		} else if (init_result == INIT_MALLOC_ERR) {
			fprintf(stderr, "[error] fisopfs_init - error al asignar memoria para el sistema de archivos\n");
		}
		return NULL;
	}
	if (init_result == INIT_WARNING_SCRATCH)
		printf("[init] no se leyó todo del archivo, se inicializa el "
		       "sistema de archivos vacío\n");
	printf("[init] inicializó\n");
	return private_data;
}

static void
fisopfs_destroy(void *private_data)
{
	printf("\n[debug] fisopfs_destroy - liberando recursos del fs\n");
	void *fs = private_data;
	int destroy_result;
	fs_destroy(fs, filedisk, &destroy_result);
	if (destroy_result == DESTROY_OPEN_ERR) {
		perror("[error] fisopfs_destroy - error al abrir el archivo");
	} else if (destroy_result == DESTROY_WRITE_ERR) {
		fprintf(stderr, "[error] fisopfs_destroy - no se escribieron todos los bytes\n");
	} else
		printf("[destroy] se escribió el fs al archivo de disco: %s\n",
		       filedisk);
	if (using_default_filedisk) {
		printf("[destroy] se liberó filedisk por defecto: %s\n",
		       DEFAULT_FILE_DISK);
		free(filedisk);
	} else
		printf("[destroy] se liberó filedisk ingresado en ejecución: "
		       "%s\n",
		       filedisk);
	printf("[destroy] se liberó todo\n");
}

static int
fisopfs_flush(const char *path, struct fuse_file_info *fi)
{
	printf("[debug] fisopfs_flush - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int flush_result = fs_flush(fs, filedisk);
	if (flush_result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_flush - error al escribir el archivo "
		        "de disco %s: %s\n",
		        filedisk,
		        strerror(-flush_result));
	} else
		printf("[flush] se escribió el archivo de disco correctamente: "
		       "%s\n",
		       filedisk);
	return flush_result;
}

static int
fisopfs_symlink(const char *path, const char *linkname)
{
	printf("[debug] fisopfs_symlink - linkname: %s, path: %s\n", linkname, path);
	void *fs = fuse_get_context()->private_data;
	int free_index, parent_id;
	int result = fs_create_symlink(fs,
	                               path,
	                               linkname,
	                               SYMLINK_MODE,
	                               getuid(),
	                               getgid(),
	                               &free_index,
	                               &parent_id);
	if (result != 0) {
		fprintf(stderr,
		        "[error] fisopfs_symlink - error al crear el enlace "
		        "simbolico %s -> %s: %s\n",
		        linkname,
		        path,
		        strerror(-result));
	} else {
		printf("[symlink] enlace simbolico %s creado en inode %d y "
		       "padre %d\n",
		       linkname,
		       free_index,
		       parent_id);
	}
	return result;
}

static int
fisopfs_readlink(const char *path, char *buf, size_t size)
{
	printf("[debug] fisopfs_readlink - path: %s\n", path);
	void *fs = fuse_get_context()->private_data;
	int result = fs_readlink(fs, path, buf, size);
	if (result < 0) {
		fprintf(stderr,
		        "[error] fisopfs_readlink - error al leer el enlace "
		        "simbolico %s: %s\n",
		        path,
		        strerror(-result));
	} else {
		printf("[readlink] enlace simbolico %s leído correctamente\n",
		       path);
	}
	return result;
}

static struct fuse_operations operations = { .getattr = fisopfs_getattr,
	                                     .readdir = fisopfs_readdir,
	                                     .read = fisopfs_read,
	                                     .create = fisopfs_create,
	                                     .write = fisopfs_write,
	                                     .truncate = fisopfs_truncate,
	                                     .unlink = fisopfs_unlink,
	                                     .mkdir = fisopfs_mkdir,
	                                     .rmdir = fisopfs_rmdir,
	                                     .utimens = fisopfs_utimens,
	                                     .init = fisopfs_init,
	                                     .destroy = fisopfs_destroy,
	                                     .flush = fisopfs_flush,
	                                     .symlink = fisopfs_symlink,
	                                     .readlink = fisopfs_readlink };

int
main(int argc, char *argv[])
{
	char cwd[MAX_PATH_LENGTH];
	if (!getcwd(cwd, sizeof(cwd))) {
		perror("[error] Error en main: getcwd");
		return 1;
	}

	for (int i = 1; i < argc - 1; i++) {
		if (strcmp(argv[i], "--filedisk") == 0) {
			filedisk = argv[i + 1];
			using_default_filedisk = false;
			for (int j = i; j < argc - 1; j++) {
				argv[j] = argv[j + 2];
			}
			argc = argc - 2;
			break;
		}
	}

	if (using_default_filedisk) {
		size_t absolute_filedisk_length =
		        strlen(cwd) + strlen(DEFAULT_FILE_DISK) + 2;
		filedisk = malloc(absolute_filedisk_length);
		if (!filedisk) {
			perror("[error] Error en main: malloc");
			return 1;
		}
		snprintf(filedisk,
		         absolute_filedisk_length,
		         "%s/%s",
		         cwd,
		         DEFAULT_FILE_DISK);
	}

	return fuse_main(argc, argv, &operations, NULL);
}
