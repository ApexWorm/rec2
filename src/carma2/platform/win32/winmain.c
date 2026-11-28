/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "c2_hooks.h"

#include "win32.h"
#include "win32net.h"

#include "52-errors.h"
#include "globvars.h"
#include "08-loading1.h"
#include "40-main.h"
#include "61-pedestrn-phys.h"
#include "platform.h"

#include "rec2_macros.h"

#include <windows.h>

#include "c2_string.h"
#include "win32_ssdx.h"

// GLOBAL: CARMA2_HW 0x006acea4
// GLOBAL: CARMA2_SW 0x006a6644
// GLOBAL: CARMA2_CHEAT 0x006b4534
HINSTANCE gHInstance;

// GLOBAL: CARMA2_HW 0x006ace9c
// GLOBAL: CARMA2_SW 0x006a663c
// GLOBAL: CARMA2_CHEAT 0x006b452c
int gNShowCmd;

// GLOBAL: CARMA2_HW 0x006ad484
// GLOBAL: CARMA2_SW 0x006a6c14
// GLOBAL: CARMA2_CHEAT 0x006b4b10
int gProgram_result;


// GLOBAL: CARMA2_HW 0x006621d0
// GLOBAL: CARMA2_SW 0x0065cac0
// GLOBAL: CARMA2_CHEAT 0x00669a38
const char* gCarma2WndClassName = "Carma2MainWndClass";

// GLOBAL: CARMA2_HW 0x00662270
// GLOBAL: CARMA2_SW 0x0065cb58
// GLOBAL: CARMA2_CHEAT 0x00669ad8
const char* gRegionDescriminator = "AUDIQUATTRO";

#ifndef REC2_MATCHING
/* LOCAL DIAGNOSTIC (integ tree only): crash capture to DIAGNOST.TXT + crash.dmp */
#include <stdio.h>
#include <stdlib.h>

extern FILE* gDiagnostic_file;

typedef BOOL (WINAPI *tMiniDumpWriteDump_fn)(HANDLE, DWORD, HANDLE, int, void*, void*, void*);
typedef struct {
    DWORD ThreadId;
    EXCEPTION_POINTERS* ExceptionPointers;
    BOOL ClientPointers;
} tCrash_minidump_exception_info;

static LONG gCrash_handling;
static int gCrash_vectored_count;

static void CrashModuleOf(DWORD pAddr, char* pBuf, int pLen, DWORD* pOffset) {
    MEMORY_BASIC_INFORMATION mbi;
    char path[MAX_PATH];
    char* slash;

    strcpy(pBuf, "?");
    *pOffset = pAddr;
    if (VirtualQuery((void*)pAddr, &mbi, sizeof(mbi)) == 0 || mbi.AllocationBase == NULL) {
        return;
    }
    if (GetModuleFileNameA((HMODULE)mbi.AllocationBase, path, sizeof(path)) == 0) {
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
    return (const char*)pPtr + pSize <= (const char*)mbi.BaseAddress + mbi.RegionSize;
}

static int CrashIsCode(DWORD pAddr) {
    MEMORY_BASIC_INFORMATION mbi;

    if (VirtualQuery((void*)pAddr, &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT || mbi.Type != MEM_IMAGE) {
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
    for (i = 0; i < 64 && CrashReadable(ebp, 8); i++) {
        CrashModuleOf(ebp[1], mod, sizeof(mod), &off);
        fprintf(pF, "  #%02d ret=%08lx %s+0x%lx\n", i, (unsigned long)ebp[1], mod, (unsigned long)off);
        if ((DWORD*)ebp[0] <= ebp) {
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

static FILE* CrashFile(void) {
    if (gDiagnostic_file == NULL) {
        OpenDiagnostics();
    }
    if (gDiagnostic_file != NULL) {
        return gDiagnostic_file;
    }
    return fopen("DIAGNOST.TXT", "a");
}

static LONG WINAPI CrashVectoredHandler(EXCEPTION_POINTERS* pInfo) {
    DWORD code;
    char mod[64];
    DWORD off;
    FILE* f;

    code = pInfo->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != EXCEPTION_INT_DIVIDE_BY_ZERO
            && code != EXCEPTION_STACK_OVERFLOW && code != EXCEPTION_PRIV_INSTRUCTION && code != EXCEPTION_ARRAY_BOUNDS_EXCEEDED) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    CrashModuleOf((DWORD)pInfo->ExceptionRecord->ExceptionAddress, mod, sizeof(mod), &off);
    /* IsBadReadPtr & co fault inside the system dlls on purpose */
    if (_stricmp(mod, "KERNELBASE.dll") == 0 || _stricmp(mod, "kernel32.dll") == 0 || _stricmp(mod, "ntdll.dll") == 0) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (gCrash_vectored_count >= 4) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    gCrash_vectored_count++;
    f = CrashFile();
    if (f != NULL) {
        CrashLog(f, pInfo, "first chance (may still be handled)");
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static LONG WINAPI CrashUnhandledFilter(EXCEPTION_POINTERS* pInfo) {
    FILE* f;
    HMODULE dbghelp;
    tMiniDumpWriteDump_fn write_dump;
    tCrash_minidump_exception_info mei;
    char path[MAX_PATH];
    char* slash;
    HANDLE h;
    BOOL ok;

    if (InterlockedExchange(&gCrash_handling, 1) != 0) {
        return EXCEPTION_EXECUTE_HANDLER;
    }
    f = CrashFile();
    if (f != NULL) {
        CrashLog(f, pInfo, "unhandled");
    }
    GetModuleFileNameA(NULL, path, sizeof(path));
    slash = strrchr(path, '\\');
    strcpy(slash != NULL ? slash + 1 : path, "crash.dmp");
    dbghelp = LoadLibraryA("dbghelp.dll");
    write_dump = dbghelp != NULL ? (tMiniDumpWriteDump_fn)GetProcAddress(dbghelp, "MiniDumpWriteDump") : NULL;
    if (write_dump != NULL) {
        h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            mei.ThreadId = GetCurrentThreadId();
            mei.ExceptionPointers = pInfo;
            mei.ClientPointers = FALSE;
            /* MiniDumpWithDataSegs | MiniDumpWithIndirectlyReferencedMemory */
            ok = write_dump(GetCurrentProcess(), GetCurrentProcessId(), h, 0x1 | 0x40, &mei, NULL, NULL);
            CloseHandle(h);
            if (f != NULL) {
                fprintf(f, "minidump %s: %s\n", ok ? "written" : "FAILED", path);
            }
        }
    }
    if (f != NULL) {
        fflush(f);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

static void CrashAtExit(void) {
    if (gDiagnostic_file != NULL) {
        fprintf(gDiagnostic_file, "atexit: process exiting through exit()\n");
        fflush(gDiagnostic_file);
    }
}

static void InstallCrashCapture(void) {
    SetUnhandledExceptionFilter(CrashUnhandledFilter);
    AddVectoredExceptionHandler(1, CrashVectoredHandler);
    atexit(CrashAtExit);
    dr_dprintf("Crash capture installed (exe image base %08lx)", (unsigned long)(DWORD)GetModuleHandleA(NULL));
}
#endif

// FUNCTION: CARMA2_HW 0x0051aaa0
// FUNCTION: CARMA2_SW 0x00514580
// FUNCTION: CARMA2_CHEAT 0x00520210
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    char* currentArgument;
    WNDCLASSA wndCls;
    int langId;
    const char* args[1];
    int lencwd;
#ifdef REC2_SW
    HDC hdc;
#endif

    args[0] = "Carmageddon";
#ifndef REC2_MATCHING
    InstallCrashCapture();
#endif
#ifdef REC2_CHEAT
    CheckIfRunningOnServer();
#endif
#ifdef REC2_HW
    gAFE = 0;
    SetDefaultPedFolderNames();
    if (strlen(lpCmdLine) > 0) {
        _strupr(lpCmdLine);
        currentArgument = strtok(lpCmdLine, " \t\n");
        if (currentArgument != NULL) {
            while (1) {
                if (strcmp(currentArgument, "-NOCUTSCENE") == 0) {
                    gNoCutscenes = 1;
                } else if (strcmp(currentArgument, "-NOCUTSCENES") == 0) {
                    gNoCutscenes = 1;
                } else if (strcmp(currentArgument, "-D3D") == 0) {
                    gRenderer = "D3D";
                } else if (strcmp(currentArgument, "-ZOMBIE") == 0) {
                    SetZombiePedFolderNames();
                } else if (strcmp(currentArgument, "-BLOOD") == 0) {
                    SetBloodPedFolderNames();
                } else if (strcmp(currentArgument, "-ALIEN") == 0) {
                    SetAlienPedFolderNames();
                } else if (strcmp(currentArgument, "-AFE") == 0) {
                    gAFE = 1;
#ifdef REC2_V101A
                } else if (strcmp(currentArgument, "-OLDMOUSE") == 0) {
                    gOld_mouse = 0;
#endif
#ifdef REC2_V102A
                } else if (strcmp(currentArgument, "-SCALEMOUSE") == 0) {
                    gScale_mouse = 1;
#endif
                }
#ifdef REC2_FIX_BUGS
                else {
                    dr_dprintf("Unknown argument: \"%s\"", currentArgument);
                }
#endif
                currentArgument = strtok(NULL, " \t\n");
                if (currentArgument == NULL) {
                    break;
                }
            }
        }
    }
#endif
    if (FindWindowA(gCarma2WndClassName, NULL) != NULL) {
        ExitProcess(703);
    }
    wndCls.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    wndCls.lpfnWndProc = Carma2MainWndProc;
    wndCls.cbClsExtra = 0;
    wndCls.cbWndExtra = 0;
#ifdef REC2_FIX_BUGS
    wndCls.hInstance = hInstance;
#else
    wndCls.hInstance = gHInstance;
#endif
    wndCls.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wndCls.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wndCls.hbrBackground = GetStockObject(BLACK_BRUSH);
    wndCls.lpszMenuName = NULL;
    wndCls.lpszClassName = gCarma2WndClassName;
    RegisterClassA(&wndCls);
    gHWnd = CreateWindowExA(0, gCarma2WndClassName, "Carmageddon II", WS_POPUP | WS_VISIBLE,
                                 0, 0, 4, 4, NULL, NULL, gHInstance, NULL);
#ifdef REC2_SW
    SSDXWindowPosOrSizeChanged(gHWnd);
    hdc = GetDC(gHWnd);
    GetSystemPaletteEntries(hdc, 0, REC2_ASIZE(gPD_palette_entries), gPD_palette_entries);
    ReleaseDC(gHWnd, hdc);
#endif
    UpdateWindow(gHWnd);
    SetFocus(gHWnd);
    langId = GetSystemDefaultLangID();
    if (gRegionDescriminator[8] == 'T' && gRegionDescriminator[0] == 'A' &&
        gRegionDescriminator[2] == 'D' && gRegionDescriminator[4] == 'Q' &&
        gRegionDescriminator[1] == 'U' && gRegionDescriminator[6] == 'A' &&
        gRegionDescriminator[10] == 'O' && gRegionDescriminator[7] == 'T' &&
        gRegionDescriminator[3] == 'I' && gRegionDescriminator[5] == 'U' &&
        gRegionDescriminator[9] == 'R' && PRIMARYLANGID(langId) == LANG_JAPANESE) {
        MessageBoxA(NULL, "Sorry, this is the Western European version of Carmageddon II - Carpocalypse Now.\n\nThis version can not run on this machine.\n",
                    "Carmageddon II - Carpocalypse Now", MB_ICONERROR);
        ExitProcess(704);
    }

#ifdef REC2_SW
    gAFE = 0;
    gDefault_spec_index = 1;
    SetDefaultPedFolderNames();
    if (strlen(lpCmdLine) > 0) {
        _strupr(lpCmdLine);
        currentArgument = strtok(lpCmdLine, " \t\n");
        if (currentArgument != NULL) {
            while (1) {
                if (strcmp(currentArgument, "-NOCUTSCENE") == 0) {
                    gNoCutscenes = 1;
                } else if (strcmp(currentArgument, "-NOCUTSCENES") == 0) {
                    gNoCutscenes = 1;
                } else if (strcmp(currentArgument, "-ZOMBIE") == 0) {
                    SetZombiePedFolderNames();
                } else if (strcmp(currentArgument, "-BLOOD") == 0) {
                    SetBloodPedFolderNames();
                } else if (strcmp(currentArgument, "-ALIEN") == 0) {
                    SetAlienPedFolderNames();
                } else if (strcmp(currentArgument, "-AFE") == 0) {
                    gAFE = 1;
                }
#ifdef REC2_FIX_BUGS
                else {
                    dr_dprintf("Unknown argument: \"%s\"", currentArgument);
                }
#endif
                currentArgument = strtok(NULL, " \t\n");
                if (currentArgument == NULL) {
                    break;
                }
            }
        }
    }
#endif
#ifdef REC2_HW
    gScreenWidth = GetSystemMetrics(SM_CXSCREEN);
    gScreenHeight = GetSystemMetrics(SM_CYSCREEN);
#endif
    gHInstance = hInstance;
    gNShowCmd = nShowCmd;
    gPathNetworkIni[0] = '\0';
    lencwd = GetCurrentDirectoryA(REC2_ASIZE(gPathNetworkIni), gPathNetworkIni);
    if (lencwd != 0 && strlen(gPathNetworkIni) == lencwd) {
        gPathNetworkIniValid = 1;
        strcat(gPathNetworkIni, "\\");
        strcat(gPathNetworkIni, "NETWORK.INI");
    }

    GameMain(REC2_ASIZE(args), args);
    return gProgram_result;
}
