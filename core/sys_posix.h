//
//  Created by Matt Hartley on 26/10/2023.
//  Copyright 2023 GiantJelly. All rights reserved.
//

#include "sys.h"

#include <sys/mman.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <dirent.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <libgen.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>

// char* error_with_source_location(char* errstr, char* file, int line_number) {
// 	char* buffer = malloc(64);
// 	snprintf(buffer, 64, "%s (%s:%i)", errstr, file, line_number);
// 	return buffer;
// }
// #define strerror(err)\
// 	error_with_source_location(strerror(errno), __FILE__, __LINE__)


#ifndef assert
#	define assert(exp) if(!(exp)) { printf("Assertion failed (" #exp ") in function \"%s\" \n", __FUNCTION__); fflush(stdout); (*(volatile int*)0 = 0); }
#endif


#if defined(CORE_SYS_DEBUG_PRINT) || defined(CORE_DEBUG_PRINT)
#	define CORE_PRINT_ERROR(err) sys_print_err_with_function((char*)__FUNCTION__, err)
#	define CORE_PRINT_FILE_ERROR() sys_print_err_with_function((char*)__FUNCTION__, strerror(errno))
#	define CORE_PRINT_FILE_ERROR_EX(extra) sys_print_err_with_function_ex((char*)__FUNCTION__, strerror(errno), extra)
#else
#	define CORE_PRINT_ERROR(err)
#	define CORE_PRINT_FILE_ERROR()
#	define CORE_PRINT_FILE_ERROR_EX(extra)
#endif


file_t logFileDescriptor = -1;


void sys_init_log(char* filename) {
	logFileDescriptor = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0666);
}


void sys_print(char* str) {
	write(STDOUT_FILENO, str, strlen(str));
	if (logFileDescriptor != -1) {
		write(logFileDescriptor, str, strlen(str));
	}
}

void sys_print_err(char* str) {
	// int fd = open()
	char* esc_red = "\x1B[1;91m";
	char* esc_reset = "\x1B[0m";
	write(STDERR_FILENO, esc_red, strlen(esc_red));
	write(STDERR_FILENO, str, strlen(str));
	write(STDERR_FILENO, esc_reset, strlen(esc_reset));
	if (logFileDescriptor != -1) {
		write(logFileDescriptor, esc_red, strlen(esc_red));
		write(logFileDescriptor, str, strlen(str));
		write(logFileDescriptor, esc_reset, strlen(esc_reset));
	}
}

void sys_print_err_with_function(char* function, char* err)
{
	sys_print_err(function);
	sys_print_err(": ");
	sys_print_err(err);
	sys_print_err("\n");
}

void sys_print_err_with_function_ex(char* function, char* err, char* extra)
{
	sys_print_err(function);
	sys_print_err(": ");
	sys_print_err(err);

	sys_print_err(" (");
	sys_print_err(extra);
	sys_print_err(")\n");
}


// Virtual memory
CORE_MEMORY_FUNC void* sys_reserve_memory(size_t size) {
	return mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
}

CORE_MEMORY_FUNC void* sys_commit_memory(void* addr, size_t size) {
	int result = mprotect(addr, size, PROT_READ | PROT_WRITE);
	if (!result) {
		return addr;
	} else {
		return NULL;
	}
}

CORE_MEMORY_FUNC void* sys_alloc_memory(size_t size) {
	return mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
}

CORE_MEMORY_FUNC void sys_free_memory(void* addr, size_t size) {
	munmap(addr, size);
}

CORE_MEMORY_FUNC void sys_zero_memory(void* addr, size_t size) {
	uint8_t* p = addr;
	uint8_t* end = p+size;
	while(p<end) {
		*p++ = 0;
	}
}

CORE_MEMORY_FUNC void sys_copy_memory(void* dest, void* src, size_t size) {
	uint8_t* out = dest;
	uint8_t* in = src;
	uint8_t* end = out+size;
	// while(out<end) {
	// 	*out++ = *in++;
	// }
	for (size_t i=0; i<size; ++i) {
		out[i] = in[i];
	}
}


// Multi-Threading
// typedef struct {
// 	pthread_t handle;
// } sys_thread_t;

int sys_num_logical_procesors()
{
	// long processors = sysconf(_SC_NPROCESSORS_ONLN);
	int processors = get_nprocs();
	return processors;
}

sys_thread_t sys_create_thread(sys_thread_routine_t routine, void* userData)
{
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	sys_thread_t thread;
	pthread_create(&thread, &attr, routine, userData);
	pthread_attr_destroy(&attr);
	return thread;
}

sys_thread_t sys_get_thread()
{
	sys_thread_t thread = pthread_self();
	return thread;
}

void sys_thread_affinity(sys_thread_t thread, int core)
{
#if 0
	cpu_set_t cpuset = {0};
	cpuset.__bits[0] = 1 << i;
#else
	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);
	CPU_SET(core, &cpuset);
#endif

	pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpuset);
}

void sys_thread_affinity_mask(sys_thread_t thread, int mask)
{
#if 0
	cpu_set_t cpuset = {0};
	cpuset.__bits[0] = mask;
#else
	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);
	for (int i=0; i<sizeof(mask); ++i) {
		if (mask & (1<<i)) {
			CPU_SET(i, &cpuset);
		}
	}
#endif

	pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpuset);
}

void* sys_wait_for_thread(sys_thread_t thread)
{
	void* returnValue;
	pthread_join(thread, &returnValue);
	return returnValue;
}

void sys_init_mutex(sys_mutex_t* mutex)
{
	if (!mutex->initialized) {
		pthread_mutex_init(&mutex->handle, NULL);
		mutex->initialized = true;
	}
}

void sys_lock_mutex(sys_mutex_t* mutex)
{
	assert(mutex->initialized);

	pthread_mutex_lock(&mutex->handle);
}

void sys_unlock_mutex(sys_mutex_t* mutex)
{
	pthread_mutex_unlock(&mutex->handle);
}

void sys_init_cond(sys_cond_t* cond)
{
	if (!cond->initialized) {
		pthread_cond_init(&cond->handle, NULL);
		cond->initialized = true;
	}
}

void sys_wait_for_cond(sys_cond_t* cond, sys_mutex_t* mutex)
{
	assert(cond->initialized);

	pthread_cond_wait(&cond->handle, &mutex->handle);
}

void sys_signal_cond(sys_cond_t* cond)
{
	assert(cond->initialized);

	// NOTE: Don't get confused that this function is called signal but calls broadcast
	// 		maybe it's not a good idea
	pthread_cond_broadcast(&cond->handle);
}

void sys_init_sem(sys_sem_t* sem, uint32_t initialValue)
{
	if (!sem->initialized) {
		sem_init(&sem->handle, 0, initialValue);
		sem->initialized = true;
	}
}

void sys_post_sem(sys_sem_t* sem)
{
	assert(sem->initialized);

	sem_post(&sem->handle);
}

void sys_wait_for_sem(sys_sem_t* sem)
{
	assert(sem->initialized);

	sem_wait(&sem->handle);
}

int sys_atomic_swap32(int *ptr, int swap)
{
	return __sync_lock_test_and_set_4((long volatile*)ptr, swap);

	// int ret;
	// __atomic_exchange(ptr, &swap, &ret, __ATOMIC_RELAXED);
}

bool sys_atomic_compare_swap32(void *ptr, int cmp, int swap)
{
	return __sync_val_compare_and_swap_4((long volatile*)ptr, swap, cmp) == cmp;
}

int sys_atomic_add32(void *ptr, int value)
{
	return __sync_fetch_and_add((long volatile*)ptr, value);
}

int sys_atomic_sub32(void *ptr, int value)
{
	return __sync_fetch_and_sub_4((long volatile*)ptr, value);
}

int sys_atomic_read32(int32_t *ptr)
{
	// __atomic_load(ptr, ptr, __ATOMIC_RELAXED);
	return __sync_fetch_and_add((long volatile*)ptr, 0);
}

// typedef b32 core_barrier_t;

// void core_barrier_start(volatile core_barrier_t* barrier) {
// 	int num = 0;
// 	while (!__sync_bool_compare_and_swap((long volatile*)barrier, TRUE, FALSE)) {
// 		++num;
// 	}
// 	printf("SPIN LOCK %i\n", num);
// }

// void core_barrier_end(volatile core_barrier_t* barrier) {
// 	__sync_lock_test_and_set((long volatile*)barrier, FALSE);
// }

// int sync_swap32(void *ptr, int swap) {
// 	return __sync_lock_test_and_set((long volatile*)ptr, swap);
// }

// _Bool sync_compare_swap32(void *ptr, int cmp, int swap) {
// 	return __sync_val_compare_and_swap((long volatile*)ptr, swap, cmp) == cmp;
// }

// int sync_add32(void *ptr, int value) {
// 	return __sync_fetch_and_add((long volatile*)ptr, value);
// }

// int sync_sub32(void *ptr, int value) {
// 	return __sync_fetch_and_sub((long volatile*)ptr, value);
// }

// int sync_read32(void *ptr) {
// 	return __sync_fetch_and_add((long volatile*)ptr, 0);
// }


// Message Box
void core_message_box(char* msg, char* caption, int type) {
	// TODO
	// Manually create message box window with X11 :(
}


// Time and Dates
CORE_TIME_FUNC time_t sys_timeofday() {
	// number of 100-nanosecond intervals
	// FILETIME time;
	// GetSystemTimeAsFileTime(&time);
	// u64 result2 = ((u64)time.dwHighDateTime << 32) | time.dwLowDateTime;
	// u64 nsec100 = *(u64*)&time;
	// timestamp_t result = {
	// 	nsec100 / 10000
	// };
	// return result;

	struct timeval systime;
	// struct timezone zone;
	int gtod = gettimeofday(&systime, NULL);

	time_t result = systime.tv_sec*1000 + systime.tv_usec/1000;
	// timestamp.sec = systime.tv_sec;
	// timestamp.msec = systime.tv_sec*1000 + systime.tv_usec/1000;

	return result;
}

CORE_TIME_FUNC char* sys_format_time(time_t timestamp) {
	char* months[] = {
		"January",
		"February",
		"March",
		"April",
		"May",
		"June",
		"July",
		"August",
		"September",
		"October",
		"November",
		"December",
	};

	char* short_months[] = {
		"Jan",
		"Feb",
		"Mar",
		"Apr",
		"May",
		"Jun",
		"Jul",
		"Aug",
		"Sep",
		"Oct",
		"Nov",
		"Dec",
	};

	char* days[] = {
		"Monday",
		"Tuesday",
		"Wednesday",
		"Thursday",
		"Friday",
		"Saturday",
		"Sunday",
	};
	char* short_days[] = {
		"Mon",
		"Tue",
		"Wed",
		"Thu",
		"Fri",
		"Sat",
		"Sun",
	};

	time_t t = time(NULL);
	struct tm* date = gmtime(&t);

	char buffer[64];
	snprintf(
		buffer,
		64,
		"%s, %i %s %i %i:%i:%i GMT",
		short_days[date->tm_wday],
		date->tm_mday,
		short_months[date->tm_mon],
		date->tm_year,
		date->tm_hour,
		date->tm_min,
		date->tm_sec);

	// Todo: EW
	char* result = malloc(strlen(buffer) + 1);
	strcpy(result, buffer);
	return result;
}


// Files
_Bool core_file_handle_valid(file_t file) {
	return (file != -1);
}

// #define _print_file_error()\
// 	print_error("%s: %s", path, strerror(errno))

CORE_FILE_FUNC file_t sys_open(char* path) {
	int handle = open(path, O_RDWR);
	if (handle == 0) {
		// Note: Somehow we got stdout,
		// dup new handle so 0 can be NULL
		int newFd = dup(handle);
		close(handle);
		handle = newFd;
	}
	if(!core_file_handle_valid(handle)) {
		CORE_PRINT_FILE_ERROR_EX(path);
		return 0;
	}
	return handle;
}

CORE_FILE_FUNC file_t sys_create(char* path) {
	int handle = open(path, O_RDWR | O_CREAT, 0644);
	if (handle == 0) {
		// Note: Somehow we got stdout,
		// dup new handle so 0 can be NULL
		int newFd = dup(handle);
		close(handle);
		handle = newFd;
	}
	if(!core_file_handle_valid(handle)) {
		CORE_PRINT_FILE_ERROR_EX(path);
		return 0;
	}
	return handle;
}

CORE_FILE_FUNC size_t sys_read(file_t file, size_t offset, void* buffer, size_t size) {
	ssize_t result = pread(file, buffer, size, offset);
	if (result == -1) {
		CORE_PRINT_FILE_ERROR();
		return 0;
	}
	if (result != size) {
		CORE_PRINT_FILE_ERROR();
	}
	return result;
}

CORE_FILE_FUNC size_t sys_write(file_t file, size_t offset, void* buffer, size_t size) {
	ssize_t result = pwrite(file, buffer, size, offset);
	if (result == -1) {
		CORE_PRINT_FILE_ERROR();
		return 0;
	}
	if (result != size) {
		CORE_PRINT_FILE_ERROR();
	}
	return result;
}

CORE_FILE_FUNC size_t sys_write_seq(file_t file, void* buffer, size_t size) {
	ssize_t result = write(file, buffer, size);
	if (result == -1) {
		CORE_PRINT_FILE_ERROR();
		return 0;
	}
	if (result != size) {
		CORE_PRINT_FILE_ERROR();
	}
	return result;
}

CORE_FILE_FUNC _Bool sys_truncate(file_t file, size_t size) {
    int result = ftruncate(file, size);
    if (result != 0) {
        CORE_PRINT_FILE_ERROR();
		return _False;
    }
    return _True;
}

CORE_FILE_FUNC void sys_close(file_t file) {
	if(file != -1) {
		close(file);
	}
}

CORE_FILE_FUNC stat_t sys_stat(char* path)
{
	stat_t result = {0};
	struct stat stats;
	int stat_result = stat(path, &stats);
	if (stat_result == -1) {
		CORE_PRINT_FILE_ERROR_EX(path);
		return result;
	}
#ifdef __MACOS__
	result.created = 0;
	result.modified = stats.st_mtimespec.tv_sec*1000 + (stats.st_mtimespec.tv_nsec/1000000);
#endif
#ifdef __LINUX__
	result.created = stats.st_ctim.tv_sec*1000 + (stats.st_ctim.tv_nsec/1000000);
	result.modified = stats.st_mtim.tv_sec*1000 + (stats.st_mtim.tv_nsec/1000000);
#endif
	result.size = stats.st_size;
	if ((stats.st_mode & S_IFMT) == S_IFDIR) {
		result.is_directory = _True;
	}

	strncpy(result.filename, path, sizeof(result.filename));

	return result;
}

CORE_FILE_FUNC stat_t sys_fstat(file_t file)
{
	stat_t result = {0};
	struct stat stats;
	int stat_result = fstat(file, &stats);
	if (stat_result == -1) {
		CORE_PRINT_FILE_ERROR();
		return result;
	}
#ifdef __MACOS__
	result.created = 0;
	result.modified = stats.st_mtimespec.tv_sec*1000 + (stats.st_mtimespec.tv_nsec/1000000);
#endif
#ifdef __LINUX__
	result.created = stats.st_ctim.tv_sec*1000 + (stats.st_ctim.tv_nsec/1000000);
	result.modified = stats.st_mtim.tv_sec*1000 + (stats.st_mtim.tv_nsec/1000000);
#endif
	result.size = stats.st_size;
	if ((stats.st_mode & S_IFMT) == S_IFDIR) {
		result.is_directory = _True;
	}

	return result;
}

CORE_FILE_FUNC file_t sys_open_dir(char* path) {
	int handle = open(path, O_RDONLY | O_DIRECTORY);
	if (handle == 0) {
		// Note: Somehow we got stdout,
		// dup new handle so 0 can be NULL
		int newFd = dup(handle);
		close(handle);
		handle = newFd;
	}
	if(!core_file_handle_valid(handle)) {
		CORE_PRINT_FILE_ERROR_EX(path);
		return 0;
	}
	return handle;
}

CORE_FILE_FUNC file_t sys_create_dir(char* path) {
	int handle = open(path, O_RDONLY | O_CREAT | O_DIRECTORY);
	if (handle == 0) {
		// Note: Somehow we got stdout,
		// dup new handle so 0 can be NULL
		int newFd = dup(handle);
		close(handle);
		handle = newFd;
	}
	if(!core_file_handle_valid(handle)) {
		CORE_PRINT_FILE_ERROR_EX(path);
	}
	return handle;
}

CORE_FILE_FUNC int sys_list_files(char* path, _Bool recursive, stat_t* output, int length) {
	int output_index = 0;

	// printf("sys_list_dir %s \n", path);
	DIR* dir = opendir(path);
	struct dirent* ent;
	while ((ent = readdir(dir))) {
		if ((ent->d_name[0]=='.' && ent->d_name[1]==0) ||
			(ent->d_name[0]=='.' && ent->d_name[1]=='.' && ent->d_name[2]==0)) {
			// skip
			continue;
		}

		if (ent->d_type == DT_DIR) {
			if (recursive) {
				char dirpath[256];
				char* name = ent->d_name;
				snprintf(dirpath, 256, "%s/%s", path, name);
				output_index += sys_list_files(
					dirpath,
					_True,
					output+output_index,
					length-output_index);
				continue;
			}
		}

		if (output_index < length) {
			stat_t* file = output + output_index++;
			// assert(s_len(ent->d_name) < sizeof(file->filename));
			strncpy(file->filename, ent->d_name, sizeof(file->filename));
			// printf("d_type %i \n", ent->d_type);
			// file->is_directory = ent->d_type == DT_DIR;
			// TODO: Is this right to be commented out?
			// file->created = find_data.ftCreationTime.dwLowDateTime;
			// file->created |= (u64)find_data.ftCreationTime.dwHighDateTime<<32;
			// file->modified = find_data.ftLastWriteTime.dwLowDateTime;
			// file->modified |= (u64)find_data.ftLastWriteTime.dwHighDateTime<<32;
			// file->size = ((u64)find_data.nFileSizeHigh<<32) | find_data.nFileSizeLow;
		}
	}
	closedir(dir);
	return output_index;
}

CORE_FILE_FUNC sys_listing_t sys_listing(char* path)
{
	sys_listing_t listing;
	listing.dir = opendir(path);
	return listing;
}

CORE_FILE_FUNC bool sys_next(sys_listing_t* listing)
{
	listing->file = (stat_t){0};
	struct dirent* ent = readdir(listing->dir);

	if (!ent) {
		return NULL;
	}

	if (ent->d_name[0] == '.') {
		return sys_next(listing);
	}

	strncpy(listing->file.filename, ent->d_name, sizeof(listing->file.filename));
	if (ent->d_type == DT_DIR) {
		listing->file.is_directory = 1;
	}

	// return &listing->curr;
	return 1;
}

CORE_FILE_FUNC int sys_read_dir(char* path, stat_t* output, int length) {
	int count = 0;
	DIR* dir = opendir(path);

	struct dirent* ent;
	while ((ent = readdir(dir))) {
		if (count < length) {
			stat_t* file = output + count;
			strncpy(file->filename, ent->d_name, sizeof(file->filename));
			if (ent->d_type == DT_DIR) {
				file->is_directory = 1;
			}
		}

		++count;
	}

	closedir(dir);
	return count;
}

CORE_FILE_FUNC void sys_current_dir(char* output, size_t size)
{
	char* result = getcwd(output, size);
}

CORE_FILE_FUNC void sys_change_dir(char* path)
{
	chdir(path);
}

CORE_FILE_FUNC char* sys_file_dir(char* path)
{
	return dirname(path);
}


// Dynamic libraries
CORE_DYLIB_FUNC dylib_t sys_load_lib(char *file) {
	dylib_t lib;
	char path[256];
// #ifdef __MACOS__
// 	char* format = "%s.dylib";
// #endif
// #ifdef __LINUX__
// 	char* format = "%s.so";
// #endif

	snprintf(path, 255, file, file);

	// TODO: I think we probably want some kind define flag
	// 		like CORE_ENABLE_ERROR_PRINTING, and only print stuff
	// 		like this when its defined, cause it's possibly usful for
	// 		debugging but you don't really want it in real code
	// file_t test = sys_open(path);
	// if (!test) {
	// 	// print_error("Unable to open library: %s", path);
	// 	sys_print_err("Unable to open library: ");
	// 	sys_print_err(path);
	// 	sys_print_err("\n");
	// }
	// sys_close(test);

	lib.handle = dlopen(path, RTLD_LAZY);

	if (!lib.handle) {
		char* error = dlerror();
		CORE_PRINT_ERROR(error);
	}

	return lib;
}

CORE_DYLIB_FUNC void sys_close_lib(dylib_t lib) {
	dlclose(lib.handle);

	char* error = dlerror();
	if (error) {
		CORE_PRINT_ERROR(error);
	}
}

CORE_DYLIB_FUNC void *sys_load_lib_sym(dylib_t lib, char *proc) {
	return dlsym(lib.handle, proc);
}
