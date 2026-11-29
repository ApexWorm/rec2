/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "crash.h"
#include "files.h"
#include "platform.h"

#if !defined(REC2_MATCHING) && defined(_WIN32)

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern FILE* gDiagnostic_file;

static LONG gCrash_handling;
static LONG gCrash_vectored_count;

static void CrashModuleOf(DWORD pAddr, char* pBuf, int pLen, DWORD* pOffset) {
    MEMORY_BASIC_INFORMATION mbi;
    char path[MAX_PATH];
    DWORD length;
    char* slash;

    strcpy(pBuf, "?");
    *pOffset = pAddr;
    if (VirtualQuery((void*)pAddr, &mbi, sizeof(mbi)) == 0 || mbi.AllocationBase == NULL) {
        return;
    }
    length = GetModuleFileNameA((HMODULE)mbi.AllocationBase, path, sizeof(path));
    if (length == 0 || length >= sizeof(path)) {
        return;
    }
    slash = strrchr(path, '\\');
    strncpy(pBuf, slash != NULL ? slash + 1 : path, pLen - 1);
    pBuf[pLen - 1] = '\0';
    *pOffset = pAddr - (DWORD)mbi.AllocationBase;
}

static int CrashReadable(const void* pPtr, size_t pSize) {
    MEMORY_BASIC_INFORMATION mbi;

    if (VirtualQuery(pPtr, &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT) {
        return 0;
    }
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) {
        return 0;
    }
    return pSize <= mbi.RegionSize - ((uintptr_t)pPtr - (uintptr_t)mbi.BaseAddress);
}

static int CrashIsCode(DWORD pAddr) {
    MEMORY_BASIC_INFORMATION mbi;

    if (VirtualQuery((void*)pAddr, &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT || mbi.Type != MEM_IMAGE
            || (mbi.Protect & PAGE_GUARD)) {
        return 0;
    }
    return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

static void CrashLog(FILE* pF, EXCEPTION_POINTERS* pInfo, const char* pWhat) {
    EXCEPTION_RECORD* rec;
    CONTEXT* ctx;
    char mod[64];
    DWORD off;
    DWORD* ebp;
    DWORD* esp;
    int i;
    int n;

    rec = pInfo->ExceptionRecord;
    ctx = pInfo->ContextRecord;
    CrashModuleOf((DWORD)rec->ExceptionAddress, mod, sizeof(mod), &off);
    fprintf(pF, "\n===== CRASH (%s) at %lu ms =====\n", pWhat, (unsigned long)GetTickCount());
    fprintf(pF, "code=%08lx flags=%08lx address=%08lx = %s+0x%lx (exe image base %08lx)\n",
        (unsigned long)rec->ExceptionCode, (unsigned long)rec->ExceptionFlags, (unsigned long)(DWORD)rec->ExceptionAddress,
        mod, (unsigned long)off, (unsigned long)(DWORD)GetModuleHandleA(NULL));
    if (rec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && rec->NumberParameters >= 2) {
        fprintf(pF, "access violation: %s address %08lx\n",
            rec->ExceptionInformation[0] == 0 ? "read" : (rec->ExceptionInformation[0] == 1 ? "write" : "execute"),
            (unsigned long)rec->ExceptionInformation[1]);
    }
    fprintf(pF, "eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx\n",
        ctx->Eax, ctx->Ebx, ctx->Ecx, ctx->Edx, ctx->Esi, ctx->Edi);
    fprintf(pF, "eip=%08lx esp=%08lx ebp=%08lx eflags=%08lx\n", ctx->Eip, ctx->Esp, ctx->Ebp, ctx->EFlags);
    fprintf(pF, "ebp chain:\n");
    ebp = (DWORD*)ctx->Ebp;
    for (i = 0; i < 64 && (uintptr_t)ebp >= ctx->Esp && CrashReadable(ebp, 2 * sizeof(*ebp)); i++) {
        if (!CrashIsCode(ebp[1])) {
            break;
        }
        CrashModuleOf(ebp[1], mod, sizeof(mod), &off);
        fprintf(pF, "  #%02d ret=%08lx %s+0x%lx\n", i, (unsigned long)ebp[1], mod, (unsigned long)off);
        if (ebp[0] <= (uintptr_t)ebp) {
            break;
        }
        ebp = (DWORD*)ebp[0];
    }
    fprintf(pF, "stack scan (code addresses found on the stack from esp):\n");
    esp = (DWORD*)ctx->Esp;
    for (i = 0, n = 0; i < 2048 && n < 80 && CrashReadable(esp + i, 4); i++) {
        if (CrashIsCode(esp[i])) {
            CrashModuleOf(esp[i], mod, sizeof(mod), &off);
            fprintf(pF, "  [esp+%04x] %08lx %s+0x%lx\n", i * 4, (unsigned long)esp[i], mod, (unsigned long)off);
            n++;
        }
    }
    fflush(pF);
}

static void CrashReport(EXCEPTION_POINTERS* info, const char* reason) {
    FILE* file = gDiagnostic_file;

    if (file != NULL) {
        CrashLog(file, info, reason);
    } else {
        file = PDFileOpen("DIAGNOST.TXT", "a");
        if (file != NULL) {
            CrashLog(file, info, reason);
            fclose(file);
        }
    }
}

static LONG WINAPI CrashVectoredHandler(EXCEPTION_POINTERS* info) {
    EXCEPTION_RECORD* record = info->ExceptionRecord;
    MEMORY_BASIC_INFORMATION region;
    LONG count;

    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION
        && record->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION
        && record->ExceptionCode != EXCEPTION_INT_DIVIDE_BY_ZERO
        && record->ExceptionCode != EXCEPTION_FLT_DIVIDE_BY_ZERO) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (VirtualQuery(record->ExceptionAddress, &region, sizeof(region)) == 0
        || region.AllocationBase != GetModuleHandleA(NULL)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (InterlockedCompareExchange(&gCrash_handling, 1, 0) == 0) {
        count = gCrash_vectored_count;
        if (count < 4) {
            gCrash_vectored_count = count + 1;
            CrashReport(info, "first chance (may still be handled)");
        }
        InterlockedExchange(&gCrash_handling, 0);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static LONG WINAPI CrashUnhandledFilter(EXCEPTION_POINTERS* info) {
    if (InterlockedExchange(&gCrash_handling, 1) == 0) {
        CrashReport(info, "unhandled");
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

void SDL3InstallCrashCapture(void) {
    SetUnhandledExceptionFilter(CrashUnhandledFilter);
    AddVectoredExceptionHandler(1, CrashVectoredHandler);
}

#elif !defined(REC2_MATCHING) && defined(__linux__)

#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

/* Resolve before installing the handler. Directory lookup can allocate and lock. */
static char gCrashLogPath[PD_PATH_CAPACITY];

static void CrashSignalHandler(int signal_number) {
    static const char segv[] = "\n===== CRASH (SIGSEGV) =====\n";
    static const char ill[] = "\n===== CRASH (SIGILL) =====\n";
    static const char fpe[] = "\n===== CRASH (SIGFPE) =====\n";
    void* frames[64];
    int fd = open(gCrashLogPath, O_WRONLY | O_CREAT | O_APPEND, 0666);

    if (fd >= 0) {
        switch (signal_number) {
        case SIGSEGV: write(fd, segv, sizeof(segv) - 1); break;
        case SIGILL: write(fd, ill, sizeof(ill) - 1); break;
        case SIGFPE: write(fd, fpe, sizeof(fpe) - 1); break;
        }
        /* Best effort. Warm up the unwinder before any signal arrives. */
        backtrace_symbols_fd(frames, backtrace(frames, sizeof(frames) / sizeof(frames[0])), fd);
        fsync(fd);
        close(fd);
    }
    /* SA_RESETHAND restores the default action. Deliver it on return. */
    raise(signal_number);
}

void SDL3InstallCrashCapture(void) {
    void* frame;
    struct sigaction action = { 0 };

    const char *path = SDL3WritePath("DIAGNOST.TXT", gCrashLogPath, sizeof(gCrashLogPath), false);

    if (path == NULL) {
        return;
    }

    if (path != gCrashLogPath) {
        strcpy(gCrashLogPath, path);
    }
    backtrace(&frame, 1);
    action.sa_handler = CrashSignalHandler;
    action.sa_flags = SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGILL, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
}

#endif
