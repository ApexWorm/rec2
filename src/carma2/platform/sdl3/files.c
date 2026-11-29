/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2026 rec2 developers
 */

#include "files.h"

#include <errno.h>
#include <fcntl.h>
#include <physfs.h>
#include <stdlib.h>
#include <string.h>
#ifdef SDL_PLATFORM_WINDOWS
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct tMount {
    struct tMount *next;
    char *source;
    char prefix[32];
    bool directory;
} tMount;

typedef struct tListing {
    char path[PD_PATH_CAPACITY];
    char **names;
    SDL_Time modified;
} tListing;

static tMount *gMounts;
static const tMount *gWriteMount;
static unsigned int gMountCount;
static char *gWorkingDir;
static char *gWriteDir;
static tListing gListings[64];
static unsigned int gNextListing;
static SDL_Mutex *gListingLock;

static void ClearListing(tListing *listing) {
    PHYSFS_freeList(listing->names);
    listing->names = NULL;
    listing->path[0] = '\0';
}

void SDL3FileQuit(void) {
    unsigned int i;

    for (i = 0; i < SDL_arraysize(gListings); i++) {
        ClearListing(&gListings[i]);
    }
    while (gMounts != NULL) {
        tMount *mount = gMounts;

        gMounts = mount->next;
        SDL_free(mount->source);
        SDL_free(mount);
    }
    gWriteMount = NULL;
    gMountCount = 0;
    SDL_DestroyMutex(gListingLock);
    gListingLock = NULL;
    SDL_free(gWorkingDir);
    gWorkingDir = NULL;
    SDL_free(gWriteDir);
    gWriteDir = NULL;
    PHYSFS_deinit();
}

bool SDL3FileInit(const char *argv0, const char *working_dir, const char *write_dir) {
    if (!PHYSFS_init(argv0)) {
        return SDL_SetError("PhysicsFS initialization: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    }
    gWorkingDir = SDL_strdup(working_dir);
    gWriteDir = SDL_strdup(write_dir);
    gListingLock = SDL_CreateMutex();
    if (gWorkingDir == NULL || gWriteDir == NULL || gListingLock == NULL) {
        SDL3FileQuit();
        return SDL_OutOfMemory();
    }
    PDNormalizePathSeparators(gWorkingDir);
    if (!PHYSFS_setWriteDir(gWriteDir)) {
        SDL_SetError("PhysicsFS write directory '%s': %s", gWriteDir,
                     PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        SDL3FileQuit();
        return false;
    }
    return true;
}

bool SDL3FileMount(const char *path) {
    char resolved[PD_PATH_CAPACITY];
    SDL_PathInfo info;
    tMount *mount;
    const char *point;

    path = SDL3ResolveHostPath(path, resolved, sizeof(resolved));
    if (!SDL_GetPathInfo(path, &info)) {
        return false;
    }
    mount = SDL_calloc(1, sizeof(*mount));
    if (mount == NULL) {
        return SDL_OutOfMemory();
    }
    mount->source = SDL_strdup(path);
    if (mount->source == NULL) {
        SDL_free(mount);
        return SDL_OutOfMemory();
    }
    /* Isolate the native spellings of each layer so case folding never
       causes a lower-priority mount to hide a higher-priority one. */
    SDL_snprintf(mount->prefix, sizeof(mount->prefix), "%u", gMountCount++);
    point = PHYSFS_getMountPoint(mount->source);
    if (point != NULL) {
        SDL_SetError("PhysicsFS source '%s' is already mounted", path);
    } else if (!PHYSFS_mount(mount->source, mount->prefix, 0)) {
        SDL_SetError("PhysicsFS mount '%s': %s", path,
                     PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    } else {
        mount->directory = info.type == SDL_PATHTYPE_DIRECTORY;
        mount->next = gMounts;
        gMounts = mount;
        return true;
    }
    SDL_free(mount->source);
    SDL_free(mount);
    return false;
}

bool SDL3FileMountWrites(void) {
    if (!SDL3FileMount(gWriteDir)) {
        return false;
    }
    gWriteMount = gMounts;
    return true;
}

/* Empty means the virtual root. NULL means an explicit host path (or no VFS). */
static const char *VirtualPath(const char *path, char *buffer) {
    const char *relative;

    if (gWorkingDir == NULL || SDL_strlcpy(buffer, path, PD_PATH_CAPACITY) >= PD_PATH_CAPACITY) {
        return NULL;
    }
    PDNormalizePathSeparators(buffer);
    relative = buffer;
    if (*relative == '/' || (relative[0] != '\0' && relative[1] == ':')) {
        relative = PDPathSuffix(relative, gWorkingDir);
        if (relative == NULL) {
            return NULL;
        }
    }
    while (relative[0] == '.' && relative[1] == '/') {
        relative += 2;
    }
    return SDL_strcmp(relative, ".") == 0 ? relative + 1 : relative;
}

static bool MountPath(char *buffer, const tMount *mount, const char *relative) {
    return SDL_snprintf(buffer, PD_PATH_CAPACITY, "%s/%s", mount->prefix, relative) < PD_PATH_CAPACITY;
}

static bool NativeMountPath(char *buffer, size_t capacity, const tMount *mount, const char *relative) {
    return SDL_snprintf(buffer, capacity, "%s/%s", mount->source, relative) < (int)capacity;
}

/* The returned list stays valid while the caller holds gListingLock. */
static char **GetListing(const tMount *mount, const char *path) {
    tListing *listing = NULL;
    SDL_Time modified = 0;
    unsigned int i;
    size_t length = SDL_strlen(path);

    if (mount->directory) {
        char native[PD_PATH_CAPACITY];
        const char *relative = length == SDL_strlen(mount->prefix) ? "" : path + SDL_strlen(mount->prefix) + 1;
        SDL_PathInfo info;

        if (NativeMountPath(native, sizeof(native), mount, relative) && SDL_GetPathInfo(native, &info)) {
            modified = info.modify_time;
        }
    }
    for (i = 0; i < SDL_arraysize(gListings); i++) {
        if (SDL_strcmp(gListings[i].path, path) == 0) {
            listing = &gListings[i];
            break;
        }
    }
    if (listing == NULL) {
        listing = &gListings[gNextListing];
        gNextListing = (gNextListing + 1) % SDL_arraysize(gListings);
        ClearListing(listing);
        SDL_strlcpy(listing->path, path, sizeof(listing->path));
    }
    if (listing->names == NULL || listing->modified != modified) {
        PHYSFS_freeList(listing->names);
        listing->names = PHYSFS_enumerateFiles(path);
        listing->modified = modified;
    }
    return listing->names;
}

static bool MatchComponent(const tMount *mount, char *path, char *component) {
    const char *match = NULL;
    size_t length = component - path - 1;
    char **name;

    path[length] = '\0';
    SDL_LockMutex(gListingLock);
    for (name = GetListing(mount, path); name != NULL && *name != NULL; name++) {
        const char *candidate = *name;

        if (SDL_strlen(candidate) == SDL_strlen(component)
                && SDL_strcasecmp(candidate, component) == 0) {
            /* PhysicsFS returns a sorted list. */
            match = candidate;
            break;
        }
    }
    if (match != NULL) {
        SDL_memcpy(component, match, SDL_strlen(match));
    }
    SDL_UnlockMutex(gListingLock);
    path[length] = '/';
    return match != NULL;
}

static bool ResolveInMount(const tMount *mount, const char *relative, char *buffer, PHYSFS_Stat *info) {
    char *component;
    char *end;

    if (!MountPath(buffer, mount, relative)) {
        return false;
    }
    if (PHYSFS_stat(buffer, info)) {
        return true;
    }
    for (component = buffer + SDL_strlen(mount->prefix) + 1; *component != '\0'; component = end) {
        if (*component == '/') {
            end = component + 1;
            continue;
        }
        end = component + strcspn(component, "/");
        if (*end == '\0') {
            if (!MatchComponent(mount, buffer, component)) {
                return false;
            }
            break;
        }
        *end = '\0';
        if (!PHYSFS_stat(buffer, info) && !MatchComponent(mount, buffer, component)) {
            return false;
        }
        *end++ = '/';
    }
    return PHYSFS_stat(buffer, info);
}

static const tMount *Resolve(const char *relative, char *buffer, PHYSFS_Stat *info) {
    const tMount *mount;

    for (mount = gMounts; mount != NULL; mount = mount->next) {
        if (ResolveInMount(mount, relative, buffer, info)) {
            return mount;
        }
    }
    return NULL;
}

const char *PDResolvePath(const char *path, char *buffer, size_t capacity) {
    char normalized[PD_PATH_CAPACITY], resolved[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    PHYSFS_Stat info;
    const tMount *mount;

    if (relative == NULL) {
        return SDL3ResolveHostPath(path, buffer, capacity);
    }
    mount = Resolve(relative, resolved, &info);
    if (mount != NULL) {
        size_t length = relative - normalized;
        const char *name = resolved + SDL_strlen(mount->prefix) + 1;

        if (length + SDL_strlen(name) >= capacity) {
            return path;
        }
        SDL_memcpy(buffer, normalized, length);
        SDL_strlcpy(buffer + length, name, capacity - length);
        return buffer;
    }
    return SDL_strlcpy(buffer, normalized, capacity) < capacity ? buffer : path;
}

static bool SafeRelativePath(const char *path) {
    for (; *path != '\0'; path += strcspn(path, "/")) {
        if (*path == '/') {
            path++;
        }
        if (path[0] == '.' && path[1] == '.' && (path[2] == '/' || path[2] == '\0')) {
            return false;
        }
        if (SDL_strchr(path, ':') != NULL) {
            return false;
        }
    }
    return true;
}

const char *SDL3WritePath(const char *path, char *buffer, size_t capacity, bool create_parents) {
    char normalized[PD_PATH_CAPACITY], existing[PD_PATH_CAPACITY], native[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    PHYSFS_Stat info;
    const tMount *mount;

    if (relative == NULL) {
        return SDL3ResolveHostPath(path, buffer, capacity);
    }
    if (!SafeRelativePath(relative)) {
        errno = EINVAL;
        return NULL;
    }
    mount = Resolve(relative, existing, &info);
    if (mount != NULL) {
        relative = existing + SDL_strlen(mount->prefix) + 1;
    }
    if (SDL_snprintf(native, sizeof(native), "%s/%s", gWriteDir, relative) >= (int)sizeof(native)
            || SDL3ResolveHostPath(native, buffer, capacity) != buffer) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (create_parents) {
        char *leaf = SDL_strrchr(buffer, '/');

        *leaf = '\0';
        if (!SDL_CreateDirectory(buffer)) {
            *leaf = '/';
            return NULL;
        }
        *leaf = '/';
    }
    return buffer;
}

static bool ReadPath(const char *path, char *native, char *virtual_name) {
    char normalized[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    PHYSFS_Stat info;
    const tMount *mount;

    if (relative == NULL) {
        virtual_name[0] = '\0';
        path = SDL3ResolveHostPath(path, native, PD_PATH_CAPACITY);
        return path == native || SDL_strlcpy(native, path, PD_PATH_CAPACITY) < PD_PATH_CAPACITY;
    }
    mount = Resolve(relative, virtual_name, &info);
    if (mount == NULL || info.filetype != PHYSFS_FILETYPE_REGULAR) {
        errno = ENOENT;
        return false;
    }
    if (mount->directory) {
        return NativeMountPath(native, PD_PATH_CAPACITY, mount, virtual_name + SDL_strlen(mount->prefix) + 1);
    }
    native[0] = '\0';
    return true;
}

#ifdef SDL_PLATFORM_WINDOWS
static wchar_t *WidePath(const char *path) {
    return (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", path, SDL_strlen(path) + 1);
}
#endif

static FILE *NativeOpen(const char *path, const char *mode) {
#ifdef SDL_PLATFORM_WINDOWS
    wchar_t *wide_path = WidePath(path);
    wchar_t wide_mode[16];
    size_t i;
    FILE *file;

    if (wide_path == NULL || SDL_strlen(mode) >= SDL_arraysize(wide_mode)) {
        SDL_free(wide_path);
        return NULL;
    }
    for (i = 0; i <= SDL_strlen(mode); i++) {
        wide_mode[i] = (unsigned char)mode[i];
    }
    file = _wfopen(wide_path, wide_mode);
    SDL_free(wide_path);
    return file;
#else
    return fopen(path, mode);
#endif
}

static FILE *TemporaryFile(void) {
#ifdef SDL_PLATFORM_WINDOWS
    wchar_t directory[MAX_PATH], path[MAX_PATH];
    DWORD length = GetTempPathW(SDL_arraysize(directory), directory);
    int fd;
    FILE *file;

    if (length == 0 || length >= SDL_arraysize(directory)
            || GetTempFileNameW(directory, L"rec", 0, path) == 0) {
        return NULL;
    }
    fd = _wopen(path, _O_RDWR | _O_BINARY | _O_TEMPORARY | _O_NOINHERIT);
    if (fd < 0) {
        DeleteFileW(path);
        return NULL;
    }
    file = _fdopen(fd, "w+b");
    if (file == NULL) {
        _close(fd);
    }
    return file;
#else
    return tmpfile();
#endif
}

static int DuplicateFileDescriptor(FILE *file) {
#ifdef SDL_PLATFORM_WINDOWS
    return _dup(_fileno(file));
#else
    return dup(fileno(file));
#endif
}

static FILE *ReopenTemporaryReadOnly(FILE *file, const char *mode) {
    int descriptor = DuplicateFileDescriptor(file);
    FILE *reader = NULL;

    fclose(file);
    if (descriptor < 0) {
        return NULL;
    }
#ifdef SDL_PLATFORM_WINDOWS
    if (_setmode(descriptor, SDL_strchr(mode, 'b') == NULL ? _O_TEXT : _O_BINARY) != -1) {
        reader = _fdopen(descriptor, mode);
    }
#else
    reader = fdopen(descriptor, mode);
#endif
    if (reader == NULL) {
        PDFileCloseDescriptor(descriptor);
    }
    return reader;
}

static FILE *ArchiveStdio(const char *path, const char *mode) {
    PHYSFS_File *source = PHYSFS_openRead(path);
    FILE *file;
    char data[64 * 1024];
    PHYSFS_sint64 count;

    if (source == NULL) {
        errno = EIO;
        return NULL;
    }
    file = TemporaryFile();
    if (file != NULL) {
        /* A real stdio stream also covers unwrapped libc calls and descriptors. */
        while ((count = PHYSFS_readBytes(source, data, sizeof(data))) > 0) {
            if (fwrite(data, 1, (size_t)count, file) != (size_t)count) {
                count = -1;
                break;
            }
        }
        if (count < 0 || fseek(file, 0, SEEK_SET) != 0) {
            fclose(file);
            file = NULL;
            errno = EIO;
        } else {
            file = ReopenTemporaryReadOnly(file, mode);
        }
    }
    PHYSFS_close(source);
    return file;
}

FILE *PDFileOpenOverride(const char *path, const char *mode) {
    char normalized[PD_PATH_CAPACITY], resolved[PD_PATH_CAPACITY], native[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    PHYSFS_Stat info;

    if (relative == NULL || gWriteMount == NULL
            || !ResolveInMount(gWriteMount, relative, resolved, &info)
            || info.filetype != PHYSFS_FILETYPE_REGULAR
            || !NativeMountPath(native, sizeof(native), gWriteMount, resolved + SDL_strlen(gWriteMount->prefix) + 1)) {
        return NULL;
    }
    return NativeOpen(native, mode);
}

/* For append and update modes, bring the existing bytes into the writable
   layer before opening it. Publish only after the copy has closed cleanly. */
static bool SeedWriteFile(const char *path, const char *destination) {
    static SDL_AtomicInt serial;
    char temporary[PD_PATH_CAPACITY];
    char bytes[16384];
    SDL_PathInfo info;
    SDL_IOStream *source;
    FILE *copy = NULL;
    size_t count;
    bool copied;
    int fd;
#ifdef SDL_PLATFORM_WINDOWS
    unsigned long pid = GetCurrentProcessId();
#else
    unsigned long pid = (unsigned long)getpid();
#endif

    if (SDL_GetPathInfo(destination, &info) || !SDL3FileInfo(path, &info)) {
        return true;
    }
    source = SDL3OpenReadStream(path);
    if (source == NULL) {
        return false;
    }
    if (SDL_snprintf(temporary, sizeof(temporary), "%s.rec2-%lu-%u.tmp", destination,
                     pid, (unsigned int)SDL_AddAtomicInt(&serial, 1)) >= (int)sizeof(temporary)) {
        SDL_CloseIO(source);
        return false;
    }
#ifdef SDL_PLATFORM_WINDOWS
    wchar_t *wide = WidePath(temporary);

    fd = wide == NULL ? -1 : _wopen(wide, _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY | _O_NOINHERIT, 0600);
    SDL_free(wide);
    if (fd >= 0) {
        copy = _fdopen(fd, "wb");
    }
#else
    fd = open(temporary, O_CREAT | O_EXCL | O_WRONLY, 0600);
    if (fd >= 0) {
        copy = fdopen(fd, "wb");
    }
#endif
    copied = copy != NULL;
    if (copy != NULL) {
        while ((count = SDL_ReadIO(source, bytes, sizeof(bytes))) != 0) {
            if (fwrite(bytes, 1, count, copy) != count) {
                copied = false;
                break;
            }
        }
        copied = fclose(copy) == 0 && copied && SDL_GetIOStatus(source) == SDL_IO_STATUS_EOF;
    } else if (fd >= 0) {
        PDFileCloseDescriptor(fd);
    }
    SDL_CloseIO(source);
    if (copied) {
#ifdef SDL_PLATFORM_WINDOWS
        wchar_t *wide_source = WidePath(temporary);
        wchar_t *wide_destination = WidePath(destination);

        copied = wide_source != NULL && wide_destination != NULL && MoveFileW(wide_source, wide_destination);
        SDL_free(wide_source);
        SDL_free(wide_destination);
#else
        copied = link(temporary, destination) == 0;
#endif
    }
    if (fd >= 0) {
        SDL_RemovePath(temporary);
    }
    return copied || SDL_GetPathInfo(destination, &info);
}

FILE *PDFileOpen(const char *path, const char *mode) {
    char native[PD_PATH_CAPACITY], virtual_name[PD_PATH_CAPACITY];

    if (mode[0] != 'r' || SDL_strchr(mode, '+') != NULL) {
        const char *destination = SDL3WritePath(path, native, sizeof(native), true);

        if (destination == NULL || (destination == native && mode[0] != 'w'
                && VirtualPath(path, virtual_name) != NULL && !SeedWriteFile(path, destination))) {
            return NULL;
        }
        return NativeOpen(destination, mode);
    }
    if (!ReadPath(path, native, virtual_name)) {
        return NULL;
    }
    return native[0] == '\0' ? ArchiveStdio(virtual_name, mode) : NativeOpen(native, mode);
}

int PDFileOpenDescriptor(const char *path, const char *mode) {
    FILE *file = PDFileOpen(path, mode);
    int fd;

    if (file == NULL) {
        return -1;
    }
    fd = DuplicateFileDescriptor(file);
    fclose(file);
    return fd;
}

void PDFileCloseDescriptor(int fd) {
#ifdef SDL_PLATFORM_WINDOWS
    _close(fd);
#else
    close(fd);
#endif
}

int PDFileOpenReadOnly(const char *path) {
    return PDFileOpenDescriptor(path, "rb");
}

bool SDL3FileInfo(const char *path, SDL_PathInfo *info) {
    char normalized[PD_PATH_CAPACITY], resolved[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    PHYSFS_Stat stat;

    if (relative == NULL) {
        return SDL_GetPathInfo(SDL3ResolveHostPath(path, resolved, sizeof(resolved)), info);
    }
    if (Resolve(relative, resolved, &stat) == NULL) {
        return false;
    }
    SDL_zero(*info);
    info->type = stat.filetype == PHYSFS_FILETYPE_DIRECTORY ? SDL_PATHTYPE_DIRECTORY
        : stat.filetype == PHYSFS_FILETYPE_REGULAR ? SDL_PATHTYPE_FILE : SDL_PATHTYPE_OTHER;
    info->size = stat.filesize < 0 ? 0 : (Uint64)stat.filesize;
    info->modify_time = stat.modtime < 0 ? 0 : SDL_SECONDS_TO_NS(stat.modtime);
    return true;
}

int PDFileExists(const char *path) {
    SDL_PathInfo info;

    return SDL3FileInfo(path, &info);
}

int PDGetLastModificationTime(const char *path) {
    SDL_PathInfo info;

    return SDL3FileInfo(path, &info) ? (int)(info.modify_time / SDL_NS_PER_SECOND) : 0;
}

int PDFileReplace(const char *source, const char *destination) {
    char resolved_source[PD_PATH_CAPACITY], resolved_destination[PD_PATH_CAPACITY];

    source = SDL3WritePath(source, resolved_source, sizeof(resolved_source), false);
    destination = SDL3WritePath(destination, resolved_destination, sizeof(resolved_destination), true);
    if (source == NULL || destination == NULL) {
        return -1;
    }
#ifdef SDL_PLATFORM_WINDOWS
    return SDL_RenamePath(source, destination) ? 0 : -1;
#else
    return rename(source, destination);
#endif
}

char **SDL3ListDirectory(const char *path, const char *pattern, int *count) {
    char normalized[PD_PATH_CAPACITY], resolved[PD_PATH_CAPACITY];
    const char *relative = VirtualPath(path, normalized);
    const tMount *mount;
    char **names = NULL;
    char **result = NULL;
    size_t bytes = 0;
    int used = 0, i;

    *count = 0;
    if (relative == NULL) {
        return SDL_GlobDirectory(SDL3ResolveHostPath(path, resolved, sizeof(resolved)), pattern, 0, count);
    }
    for (mount = gMounts; mount != NULL; mount = mount->next) {
        PHYSFS_Stat info;
        char **name;

        if (!ResolveInMount(mount, relative, resolved, &info) || info.filetype != PHYSFS_FILETYPE_DIRECTORY) {
            continue;
        }
        SDL_LockMutex(gListingLock);
        for (name = GetListing(mount, resolved); name != NULL && *name != NULL; name++) {
            const char *extension = SDL_strrchr(*name, '.');
            char **grown;

            /* The only filtered listing used by the game is "*.???". */
            if (pattern != NULL && (extension == NULL || SDL_strlen(extension) != 4)) {
                continue;
            }
            for (i = 0; i < used && SDL_strcasecmp(names[i], *name) != 0; i++) {}
            if (i != used) {
                continue;
            }
            grown = SDL_realloc(names, (used + 1) * sizeof(*names));
            if (grown == NULL) {
                SDL_UnlockMutex(gListingLock);
                goto done;
            }
            names = grown;
            names[used] = SDL_strdup(*name);
            if (names[used] == NULL) {
                SDL_UnlockMutex(gListingLock);
                goto done;
            }
            bytes += SDL_strlen(*name) + 1;
            used++;
        }
        SDL_UnlockMutex(gListingLock);
    }
    result = SDL_malloc((used + 1) * sizeof(*result) + bytes);
    if (result != NULL) {
        char *storage = (char *)(result + used + 1);

        for (i = 0; i < used; i++) {
            size_t length = SDL_strlen(names[i]) + 1;
            result[i] = storage;
            SDL_memcpy(storage, names[i], length);
            storage += length;
        }
        result[used] = NULL;
        *count = used;
    }

done:
    for (i = 0; i < used; i++) {
        SDL_free(names[i]);
    }
    SDL_free(names);
    return result;
}

static Sint64 StreamSize(void *userdata) {
    return PHYSFS_fileLength(userdata);
}

static Sint64 StreamSeek(void *userdata, Sint64 offset, SDL_IOWhence whence) {
    Sint64 base = 0;

    if (whence == SDL_IO_SEEK_CUR) {
        base = PHYSFS_tell(userdata);
    } else if (whence == SDL_IO_SEEK_END) {
        base = PHYSFS_fileLength(userdata);
    }
    if (base < 0 || offset < -base || offset > SDL_MAX_SINT64 - base
            || !PHYSFS_seek(userdata, base + offset)) {
        SDL_SetError("PhysicsFS seek failed");
        return -1;
    }
    return base + offset;
}

static size_t StreamRead(void *userdata, void *buffer, size_t size, SDL_IOStatus *status) {
    PHYSFS_sint64 got = PHYSFS_readBytes(userdata, buffer, size);

    if (got < 0) {
        *status = SDL_IO_STATUS_ERROR;
        SDL_SetError("PhysicsFS read: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        return 0;
    }
    if ((size_t)got < size && PHYSFS_eof(userdata)) {
        *status = SDL_IO_STATUS_EOF;
    }
    return (size_t)got;
}

static bool StreamClose(void *userdata) {
    return PHYSFS_close(userdata) != 0;
}

SDL_IOStream *SDL3OpenReadStream(const char *path) {
    char native[PD_PATH_CAPACITY], virtual_name[PD_PATH_CAPACITY];
    SDL_IOStreamInterface callbacks;
    PHYSFS_File *file;
    SDL_IOStream *stream;

    if (!ReadPath(path, native, virtual_name)) {
        return NULL;
    }
    if (virtual_name[0] == '\0') {
        return SDL_IOFromFile(native, "rb");
    }
    file = PHYSFS_openRead(virtual_name);
    if (file == NULL) {
        return NULL;
    }
    SDL_INIT_INTERFACE(&callbacks);
    callbacks.size = StreamSize;
    callbacks.seek = StreamSeek;
    callbacks.read = StreamRead;
    callbacks.close = StreamClose;
    stream = SDL_OpenIO(&callbacks, file);
    if (stream == NULL) {
        PHYSFS_close(file);
    }
    return stream;
}

bool SDL3LoadWAV(const char *path, SDL_AudioSpec *spec, Uint8 **data, Uint32 *length) {
    SDL_IOStream *stream = SDL3OpenReadStream(path);

    return stream != NULL && SDL_LoadWAV_IO(stream, true, spec, data, length);
}
