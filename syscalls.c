#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/times.h>

#undef errno
extern int errno;

int _close(int file) {
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *st) {
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file) {
    (void)file;
    return 1;
}

int _lseek(int file, int ptr, int dir) {
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

int _read(int file, char *ptr, int len) {
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

extern void blit_debug(const char *message);

int _write(int file, char *ptr, int len) {
    (void)file;
    static char log_buf[256];
    static int log_idx = 0;
    for (int i = 0; i < len; i++) {
        char c = ptr[i];
        if (c == '\n' || log_idx >= 254) {
            log_buf[log_idx] = '\0';
            blit_debug(log_buf);
            log_idx = 0;
        } else if (c != '\r') {
            log_buf[log_idx++] = c;
        }
    }
    return len;
}

/**
 * @brief  Dynamic memory allocator increments.
 *         Protects the memory region by preventing the heap from colliding 
 *         with the LTDC frame buffer start.
 */
caddr_t _sbrk(int incr) {
    extern char end; // Symbol defined at the end of BSS by linker script
    extern char __ltdc_start; // Symbol defining start of LTDC buffer
    static char *heap_end = NULL;
    char *prev_heap_end;

    if (heap_end == NULL) {
        heap_end = &end;
    }
    prev_heap_end = heap_end;

    if (heap_end + incr > &__ltdc_start) {
        errno = ENOMEM;
        return (caddr_t)-1;
    }

    heap_end += incr;
    return (caddr_t) prev_heap_end;
}

int _getpid(void) {
    return 1;
}

int _kill(int pid, int sig) {
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

void _init(void) {}
void _fini(void) {}

int _open(const char *name, int flags, int mode) {
    (void)name;
    (void)flags;
    (void)mode;
    return -1;
}

int _unlink(const char *name) {
    (void)name;
    return -1;
}

#include "engine/engine.h"
#include "engine/file.h"

bool blit_file_exists(const char *filename) {
    blit_file_t f = blit_file_open(filename, BLIT_FILE_READ);
    if (f.fh) {
        blit_file_close(&f);
        return true;
    }
    return false;
}

#include <string.h>

bool blit_directory_exists(const char *path) {
    if (path == NULL) return false;
    size_t len = strlen(path);
    if (len == 0) return false;
    if (path[len - 1] == '/' || path[len - 1] == '\\') return true;
    
    const char *last_slash = strrchr(path, '/');
    if (!last_slash) last_slash = strrchr(path, '\\');
    const char *component = last_slash ? last_slash + 1 : path;
    
    if (strchr(component, '.')) {
        return false;
    }
    return true;
}

bool blit_file_mkdir(const char *path) {
    (void)path;
    return true;
}

bool blit_file_remove(const char *filename) {
    (void)filename;
    return true;
}

bool blit_file_rename(const char *old_name, const char *new_name) {
    (void)old_name;
    (void)new_name;
    return false;
}

uint32_t blit_now_us(void) {
    return blit_now() * 1000;
}