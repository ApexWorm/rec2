/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "pmmemops.h"

#include "brender/br_defs.h"

#include "c2_stdlib.h"
#include "c2_string.h"


// GLOBAL: CARMA2_HW 0x0066fd0c
br_uint_8 g_startMasks[9] = {
    0xff, 0x7f, 0x3f, 0x1f,
    0x0f, 0x07, 0x03, 0x01,
    0x00,
};

// GLOBAL: CARMA2_HW 0x0066fd15
br_uint_8 g_endMasks[9] = {
    0x00,
    0x80, 0xc0, 0xe0, 0xf0,
    0xf8, 0xfc, 0xfe, 0xff,
};

// GLOBAL: CARMA2_HW 0x0066fd1e
// GLOBAL: CARMA2_SW 0x0066a4ae
// GLOBAL: CARMA2_CHEAT 0x006775ce
br_uint_16 fpu_cw = 0x1f3f;

// GLOBAL: CARMA2_HW 0x0066fd20
// GLOBAL: CARMA2_SW 0x0066a4b0
// GLOBAL: CARMA2_CHEAT 0x006775d0
br_uint_32 g_align24[8] = {
    0, 3, 6, 1, 4, 7, 2, 5,
};

#define WRITE_COLOUR_U8(DEST, COLOUR)               \
    do {                                            \
        *(br_uint_8*)(DEST) = (br_uint_8)(COLOUR);  \
    } while (0)
#define WRITE_COLOUR_U16(DEST, COLOUR)                  \
    do {                                                \
        *(br_uint_16*)(DEST) = (br_uint_16)(COLOUR);    \
    } while (0)
#define WRITE_COLOUR_U24(DEST, COLOUR)  \
    do {                                \
        ((br_uint_8*)(DEST))[0] = b0;   \
        ((br_uint_8*)(DEST))[1] = b1;   \
        ((br_uint_8*)(DEST))[2] = b2;   \
    } while (0)
#define WRITE_COLOUR_U32(DEST, COLOUR)                  \
    do {                                                \
        *(br_uint_32*)(DEST) = (br_uint_32)(COLOUR);    \
    } while (0)

#define COLOR_BITS_BYTE(SIZE, WRITE, BITS, DEST, SRC, COLOUR)   \
    do {                                                        \
        if ((BITS) & 0x80) {                                    \
            WRITE(((br_uint_8*)(DEST) + 0 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x40) {                                    \
            WRITE(((br_uint_8*)(DEST) + 1 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x20) {                                    \
            WRITE(((br_uint_8*)(DEST) + 2 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x10) {                                    \
            WRITE(((br_uint_8*)(DEST) + 3 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x08) {                                    \
            WRITE(((br_uint_8*)(DEST) + 4 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x04) {                                    \
            WRITE(((br_uint_8*)(DEST) + 5 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x02) {                                    \
            WRITE(((br_uint_8*)(DEST) + 6 * (SIZE)), COLOUR);   \
        }                                                       \
        if ((BITS) & 0x01) {                                    \
            WRITE(((br_uint_8*)(DEST) + 7 * (SIZE)), COLOUR);   \
        }                                                       \
    } while (0)

#define COLOR_BITS_BLOCK(SIZE, WRITE, SRC, DEST, COLOUR)                                                    \
    do {                                                                                                    \
        br_uint_8* src_ptr = (SRC);                                                                         \
        void* dest_ptr = (DEST);                                                                            \
        for (; height != 0; height--, src_ptr += s_stride, dest_ptr = (br_uint_8*)dest_ptr + dest_stride) { \
            br_uint_32 remaining_row = row_bytes;                                                           \
            br_uint_8 bits = *src_ptr & start_mask;                                                         \
                                                                                                            \
            for (; remaining_row >= 0; remaining_row--) {                                                   \
                COLOR_BITS_BYTE((SIZE), WRITE, bits, dest_ptr, src_ptr, (COLOUR));                          \
                ++src_ptr;                                                                                  \
                dest_ptr = (br_uint_8*)dest_ptr + 8 * (SIZE);                                               \
                bits = *src_ptr;                                                                            \
                if (remaining_row == 0) {                                                                   \
                    bits &= end_mask;                                                                       \
                }                                                                                           \
            }                                                                                               \
        }                                                                                                   \
    } while (0)

// FUNCTION: CARMA2_HW 0x0053df30
// FUNCTION: CARMA2_SW 0x005395d0
void C2_HOOK_CDECL pm_mem_copy_bits(void* dest, br_uint_32 qual, br_uint_32 dest_stride, void* src, br_uint_32 s_stride, br_uint_32 start_bit, br_uint_32 end_bit, br_uint_32 height, br_uint_32 bpp, br_uint_32 colour) {
    br_uint_8 start_mask;
    br_uint_8 end_mask;
    br_uint_32 row_bytes;

    start_mask = g_startMasks[start_bit];
    end_mask = g_endMasks[end_bit & 0x7];
    row_bytes = end_bit >> 3;

    if (row_bytes == 0) {
        switch (bpp) {
        case 1:
            for (; height != 0; height--, src = (br_uint_8*)src + s_stride, dest = (br_uint_8*)dest + dest_stride) {
                br_uint_8 bits = *(br_uint_8*)src & start_mask & end_mask;
                COLOR_BITS_BYTE(1, WRITE_COLOUR_U8, bits, dest, src, colour);
            }
            break;
        case 2:
            for (; height != 0; height--, src = (br_uint_8*)src + s_stride, dest = (br_uint_8*)dest + dest_stride) {
                br_uint_8 bits = *(br_uint_8*)src & start_mask & end_mask;
                COLOR_BITS_BYTE(2, WRITE_COLOUR_U16, bits, dest, src, colour);
            }
            break;
        case 3: {
            br_uint_8 b0 = (br_uint_8)((colour >>  0) & 0xff);
            br_uint_8 b1 = (br_uint_8)((colour >>  8) & 0xff);
            br_uint_8 b2 = (br_uint_8)((colour >> 16) & 0xff);
            for (; height != 0; height--, src = (br_uint_8*)src + s_stride, dest = (br_uint_8*)dest + dest_stride) {
                br_uint_8 bits = *(br_uint_8*)src & start_mask & end_mask;
                COLOR_BITS_BYTE(3, WRITE_COLOUR_U24, bits, dest, src, colour);
            }
            break;
        }
        case 4: {
            for (; height != 0; height--, src = (br_uint_8*)src + s_stride, dest = (br_uint_8*)dest + dest_stride) {
                br_uint_8 bits = *(br_uint_8*)src & start_mask & end_mask;
                COLOR_BITS_BYTE(4, WRITE_COLOUR_U32, bits, dest, src, colour);
            }
            break;
        }
        default:
            abort();
            break;
        }
    } else {
        switch (bpp) {
        case 1:
            COLOR_BITS_BLOCK(1, WRITE_COLOUR_U8, src, dest, colour);
            break;
        case 2:
            COLOR_BITS_BLOCK(2, WRITE_COLOUR_U16, src, dest, colour);
            break;
        case 3: {
            br_uint_8 b0 = (br_uint_8)((colour >>  0) & 0xff);
            br_uint_8 b1 = (br_uint_8)((colour >>  8) & 0xff);
            br_uint_8 b2 = (br_uint_8)((colour >> 16) & 0xff);
            COLOR_BITS_BLOCK(3, WRITE_COLOUR_U24, src, dest, colour);
            break;
        }
        case 4:
            COLOR_BITS_BLOCK(4, WRITE_COLOUR_U32, src, dest, colour);
            break;
        default:
            abort();
            break;
        }
    }
}

// FUNCTION: CARMA2_HW 0x0053e686
// FUNCTION: CARMA2_SW 0x00539d26
// FUNCTION: CARMA2_CHEAT 0x00544276
C2_MATCHING_NAKED void C2_HOOK_CDECL pm_mem_fill_colour(br_uint_8 *dest, br_uint_32 qual, br_uint_32 nbpixels, br_uint_32 bpp, br_uint_32 colour) {
#ifdef REC2_MATCHING
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0xc
        push ebx
        push ecx
        push edx
        push edi
        push ds
        push es
        fnstcw word ptr [ebp - 0xa]
        fldcw word ptr [fpu_cw]
        _emit 0x66
        mov es, word ptr [ebp + 0xc]
        mov ebx, dword ptr [ebp + 0x14]
        cmp ebx, 4
        je L_53e94c
        cmp ebx, 3
        je L_53e859
        cmp ebx, 2
        je L_53e792
        cmp ebx, 1
        je L_53e6cd
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e6cd:
        mov eax, dword ptr [ebp + 0x18]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ah, al
        shl eax, 0x10
        mov ecx, 8
        mov al, bl
        sub ecx, edi
        mov ah, bl
        and ecx, 7
        mov ebx, dword ptr [ebp + 0x10]
        je L_53e6f3
L_53e6ed:
        sub ebx, ecx
        jle L_53e741
        rep stosb
L_53e6f3:
        mov ecx, ebx
        and ebx, 7
        and ecx, -8
        je L_53e783
        mov edx, ecx
        and ecx, 0x38
        shr edx, 6
        add edi, ecx
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
        shr ecx, 1
        _emit 0x66
        mov ds, word ptr [ebp + 0xc]
        jecxz L_53e750
        shr ecx, 2
        imul ecx, ecx, -5
        add ecx, offset L_53e77e
        jmp ecx
L_53e741:
        add ecx, ebx
        rep stosb
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e750:
        dec edx
        jl L_53e781
L_53e753:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53e77e:
        dec edx
        jge L_53e753
L_53e781:
        fstp st(0)
L_53e783:
        mov ecx, ebx
        rep stosb
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e792:
        mov eax, dword ptr [ebp + 0x18]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ecx, 8
        shl eax, 0x10
        sub ecx, edi
        mov al, bl
        and ecx, 6
        shr ecx, 1
        mov ah, bh
        mov ebx, dword ptr [ebp + 0x10]
        je L_53e7b9
        sub ebx, ecx
        jle L_53e806
        rep stosw
L_53e7b9:
        mov ecx, ebx
        and ebx, 3
        and ecx, -4
        je L_53e849
        mov edx, ecx
        and ecx, 0x1c
        shr edx, 5
        lea edi, [edi + ecx*2]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
        _emit 0x66
        mov ds, word ptr [ebp + 0xc]
        jecxz L_53e816
        shr ecx, 2
        imul ecx, ecx, -5
        add ecx, offset L_53e844
        jmp ecx
L_53e806:
        add ecx, ebx
        rep stosw
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e816:
        dec edx
        jl L_53e847
L_53e819:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53e844:
        dec edx
        jge L_53e819
L_53e847:
        fstp st(0)
L_53e849:
        mov ecx, ebx
        rep stosw
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e859:
        mov eax, dword ptr [ebp + 0x18]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ecx, 8
        ror ebx, 0x10
        sub ecx, edi
        cmp al, ah
        jne L_53e88c
        cmp bl, al
        jne L_53e88c
        rol eax, 8
        mov ebx, dword ptr [ebp + 0x10]
        mov al, ah
        and ecx, 7
        lea ebx, [ebx + ebx*2]
        je L_53e6f3
        jmp L_53e6ed
L_53e88c:
        rol eax, 8
        mov bh, ah
        mov edx, eax
        mov al, bl
        rol edx, 8
        mov esi, dword ptr [ebp + 0x10]
        ror ebx, 0x10
        and ecx, 7
        mov dh, dl
        mov dl, bh
        mov ecx, dword ptr g_align24[ecx*4]
        _emit 0x66
        mov ds, word ptr [ebp + 0xc]
        sub esi, ecx
        jle L_53e92f
        dec ecx
        js L_53e8c5
L_53e8b7:
        mov byte ptr [edi], bl
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec ecx
        jns L_53e8b7
L_53e8c5:
        mov ecx, esi
        and esi, 0xf
        shr ecx, 4
        je L_53e913
        mov dword ptr [ebp - 8], edx
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], ebx
        fild qword ptr [ebp - 8]
        mov dword ptr [ebp - 8], ebx
        mov dword ptr [ebp - 4], edx
        fild qword ptr [ebp - 8]
L_53e8ea:
        fld st(0)
        fistp qword ptr [edi]
        fld st(1)
        fistp qword ptr [edi + 8]
        fld st(2)
        fistp qword ptr [edi + 0x10]
        fld st(0)
        fistp qword ptr [edi + 0x18]
        fld st(1)
        fistp qword ptr [edi + 0x20]
        fld st(2)
        fistp qword ptr [edi + 0x28]
        lea edi, [edi + 0x30]
        dec ecx
        jne L_53e8ea
        fstp st(0)
        fstp st(0)
        fstp st(0)
L_53e913:
        dec esi
        js L_53e924
L_53e916:
        mov byte ptr [edi], bl
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec esi
        jns L_53e916
L_53e924:
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e92f:
        add esi, ecx
        je L_53e924
L_53e933:
        mov byte ptr [edi], bl
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec esi
        jne L_53e933
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53e94c:
        mov eax, dword ptr [ebp + 0x18]
        mov edi, dword ptr [ebp + 8]
        mov ebx, dword ptr [ebp + 0x10]
        test edi, 4
        je L_53e964
        mov dword ptr es:[edi], eax
        add edi, 4
        dec ebx
L_53e964:
        mov ecx, ebx
        and ebx, 1
        and ecx, -2
        je L_53e9e1
        mov edx, ecx
        and ecx, 0xe
        shr edx, 4
        lea edi, [edi + ecx*4]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
        _emit 0x66
        mov ds, word ptr [ebp + 0xc]
        jecxz L_53e9ae
        shr ecx, 1
        imul ecx, ecx, -5
        add ecx, offset L_53e9dc
        jmp ecx
L_53e9ae:
        dec edx
        jl L_53e9df
L_53e9b1:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53e9dc:
        dec edx
        jge L_53e9b1
L_53e9df:
        fstp st(0)
L_53e9e1:
        test ebx, ebx
        je L_53e9e8
        mov dword ptr es:[edi], eax
L_53e9e8:
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    }
#else

    switch (bpp) {
    case 1:
        memset(dest, colour, nbpixels);
        break;
    case 2: {
        br_uint_16 p = colour;
        int i;
        for (i = nbpixels; i != 0; i--, dest += 2) {
            *(br_uint_16*)dest = p;
        }
        break;
    }
    break;
    case 3: {
        int i;
        br_uint_8 b0, b1, b2;

        b0 = (br_uint_8)((colour >>  0) & 0xff);
        b1 = (br_uint_8)((colour >>  8) & 0xff);
        b2 = (br_uint_8)((colour >> 16) & 0xff);
        for (i = nbpixels; i != 0; i--, dest += 3) {
            dest[0] = b0;
            dest[1] = b1;
            dest[2] = b2;
        }
        break;
    }
    case 4: {
        int i;
        for (i = nbpixels; i != 0; i--, dest += 4) {
            *(br_uint_32*)dest = colour;
        }
        break;
    }
    default:
        abort();
        return;
    }
#endif
}

// FUNCTION: CARMA2_HW 0x0053e9f3
// FUNCTION: CARMA2_SW 0x0053a093
// FUNCTION: CARMA2_CHEAT 0x005445e3
C2_MATCHING_NAKED void C2_HOOK_CDECL pm_mem_fill_colour_rect(br_uint_8* dest, br_uint_32 qual, br_uint_32 width, br_uint_32 height, br_uint_32 stride, br_uint_32 bpp, br_uint_32 colour) {
#ifdef REC2_MATCHING
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x1c
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ds
        push es
        fnstcw word ptr [ebp - 0xa]
        fldcw word ptr [fpu_cw]
        _emit 0x66
        mov ds, word ptr [ebp + 0xc]
        _emit 0x66
        mov es, word ptr [ebp + 0xc]
        mov ebx, dword ptr [ebp + 0x1c]
        cmp ebx, 4
        je L_53ed48
        cmp ebx, 3
        je L_53ec26
        cmp ebx, 2
        je L_53eb33
        cmp ebx, 1
        je L_53ea40
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53ea40:
        mov eax, dword ptr [ebp + 0x20]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ah, al
        shl eax, 0x10
        mov ecx, 8
        mov al, bl
        sub ecx, edi
        mov ah, bl
        and ecx, 7
        mov dword ptr [ebp - 0x10], ecx
        mov ebx, dword ptr [ebp + 0x10]
L_53ea61:
        sub ebx, ecx
        jle L_53eb12
        mov ecx, ebx
        and ebx, 7
        mov dword ptr [ebp - 0x1c], ebx
        and ecx, -8
        mov ebx, ecx
        and ecx, 0x38
        shr ebx, 6
        mov dword ptr [ebp - 0x14], ecx
        mov dword ptr [ebp - 0x18], ebx
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
L_53ea91:
        push edi
        mov ecx, dword ptr [ebp - 0x10]
        rep stosb
        mov ecx, dword ptr [ebp - 0x14]
        mov edx, dword ptr [ebp - 0x18]
        add edi, ecx
        shr ecx, 1
        jecxz L_53eac8
        shr ecx, 2
        imul ecx, ecx, -5
        add ecx, offset L_53eaf6
        jmp ecx
L_53eac8:
        dec edx
        jl L_53eaf9
L_53eacb:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53eaf6:
        dec edx
        jge L_53eacb
L_53eaf9:
        mov ecx, dword ptr [ebp - 0x1c]
        rep stosb
        pop edi
        add edi, esi
        dec ebx
        jne L_53ea91
        fstp st(0)
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53eb12:
        add ecx, ebx
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
        mov edx, ecx
L_53eb1c:
        push edi
        rep stosb
        pop edi
        add edi, esi
        mov ecx, edx
        dec ebx
        jne L_53eb1c
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53eb33:
        mov eax, dword ptr [ebp + 0x20]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ecx, 8
        shl eax, 0x10
        sub ecx, edi
        mov al, bl
        and ecx, 6
        mov ah, bh
        mov dword ptr [ebp - 0x10], ecx
        mov ebx, dword ptr [ebp + 0x10]
        sub ebx, ecx
        jle L_53ec04
        mov ecx, ebx
        and ebx, 3
        mov dword ptr [ebp - 0x1c], ebx
        and ecx, -4
        mov ebx, ecx
        and ecx, 0x1c
        shr ebx, 5
        mov dword ptr [ebp - 0x14], ecx
        mov dword ptr [ebp - 0x18], ebx
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
L_53eb82:
        push edi
        mov ecx, dword ptr [ebp - 0x10]
        rep stosw
        mov ecx, dword ptr [ebp - 0x14]
        mov edx, dword ptr [ebp - 0x18]
        lea edi, [edi + ecx*2]
        jecxz L_53ebb9
        shr ecx, 2
        imul ecx, ecx, -5
        add ecx, offset L_53ebe7
        jmp ecx
L_53ebb9:
        dec edx
        jl L_53ebea
L_53ebbc:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53ebe7:
        dec edx
        jge L_53ebbc
L_53ebea:
        mov ecx, dword ptr [ebp - 0x1c]
        rep stosw
        pop edi
        add edi, esi
        dec ebx
        jne L_53eb82
        fstp st(0)
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53ec04:
        add ecx, ebx
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
        mov edx, ecx
L_53ec0e:
        push edi
        rep stosw
        pop edi
        add edi, esi
        mov ecx, edx
        dec ebx
        jne L_53ec0e
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53ec26:
        mov eax, dword ptr [ebp + 0x20]
        mov edi, dword ptr [ebp + 8]
        mov ebx, eax
        mov ecx, 8
        ror ebx, 0x10
        sub ecx, edi
        cmp al, ah
        jne L_53ec56
        cmp bl, al
        jne L_53ec56
        rol eax, 8
        mov ebx, dword ptr [ebp + 0x10]
        mov al, ah
        and ecx, 7
        lea ebx, [ebx + ebx*2]
        mov dword ptr [ebp - 0x10], ecx
        jmp L_53ea61
L_53ec56:
        rol eax, 8
        mov bh, ah
        mov edx, eax
        mov al, bl
        rol edx, 8
        mov esi, dword ptr [ebp + 0x10]
        ror ebx, 0x10
        and ecx, 7
        mov dh, dl
        mov dl, bh
        mov ecx, dword ptr g_align24[ecx*4]
        mov dword ptr [ebp - 0x10], ecx
        sub esi, ecx
        jle L_53ed1b
        mov ecx, esi
        and esi, 0xf
        shr ecx, 4
        mov dword ptr [ebp - 0x1c], esi
        mov dword ptr [ebp - 0x18], ecx
        mov dword ptr [ebp - 8], edx
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], ebx
        fild qword ptr [ebp - 8]
        mov dword ptr [ebp - 8], ebx
        mov dword ptr [ebp - 4], edx
        fild qword ptr [ebp - 8]
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
L_53ecb0:
        push edi
        mov ecx, dword ptr [ebp - 0x10]
        dec ecx
        js L_53ecc5
L_53ecb7:
        mov byte ptr [edi], ah
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec ecx
        jns L_53ecb7
L_53ecc5:
        mov ecx, dword ptr [ebp - 0x18]
        test ecx, ecx
        je L_53ecef
L_53eccc:
        fld st(0)
        fistp qword ptr [edi]
        fld st(1)
        fistp qword ptr [edi + 8]
        fld st(2)
        fistp qword ptr [edi + 0x10]
        fld st(0)
        fistp qword ptr [edi + 0x18]
        fld st(1)
        fistp qword ptr [edi + 0x20]
        fld st(2)
        fistp qword ptr [edi + 0x28]
        lea edi, [edi + 0x30]
        dec ecx
        jne L_53eccc
L_53ecef:
        mov ecx, dword ptr [ebp - 0x1c]
        dec ecx
        js L_53ed03
L_53ecf5:
        mov byte ptr [edi], ah
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec ecx
        jns L_53ecf5
L_53ed03:
        pop edi
        add edi, esi
        dec ebx
        jne L_53ecb0
        fstp st(0)
        fstp st(0)
        fstp st(0)
L_53ed0f:
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53ed1b:
        add ecx, esi
        je L_53ed0f
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
L_53ed25:
        push ecx
        push edi
L_53ed27:
        mov byte ptr [edi], ah
        mov byte ptr [edi + 1], dl
        mov byte ptr [edi + 2], al
        add edi, 3
        dec ecx
        jne L_53ed27
        pop edi
        pop ecx
        add edi, esi
        dec ebx
        jne L_53ed25
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
L_53ed48:
        mov eax, dword ptr [ebp + 0x20]
        mov edi, dword ptr [ebp + 8]
        mov ebx, edi
        mov ecx, dword ptr [ebp + 0x10]
        test ebx, 4
        je L_53ed5c
        dec ecx
L_53ed5c:
        mov dword ptr [ebp - 0x1c], ecx
        and ecx, -2
        mov ebx, ecx
        and ecx, 0xe
        shr ebx, 4
        mov dword ptr [ebp - 0x14], ecx
        mov dword ptr [ebp - 0x18], ebx
        mov ebx, dword ptr [ebp + 0x14]
        mov esi, dword ptr [ebp + 0x18]
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], eax
        fild qword ptr [ebp - 8]
L_53ed7f:
        push edi
        test edi, 4
        je L_53ed8e
        mov dword ptr es:[edi], eax
        add edi, 4
L_53ed8e:
        mov ecx, dword ptr [ebp - 0x14]
        mov edx, dword ptr [ebp - 0x18]
        lea edi, [edi + ecx*4]
        jecxz L_53edbf
        shr ecx, 1
        imul ecx, ecx, -5
        add ecx, offset L_53eded
        jmp ecx
L_53edbf:
        dec edx
        jl L_53edf0
L_53edc2:
        lea edi, [edi + 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x40]
        fld st(0)
        fistp qword ptr [edi - 0x38]
        fld st(0)
        fistp qword ptr [edi - 0x30]
        fld st(0)
        fistp qword ptr [edi - 0x28]
        fld st(0)
        fistp qword ptr [edi - 0x20]
        fld st(0)
        fistp qword ptr [edi - 0x18]
        fld st(0)
        fistp qword ptr [edi - 0x10]
        fld st(0)
        fistp qword ptr [edi - 8]
L_53eded:
        dec edx
        jge L_53edc2
L_53edf0:
        mov ecx, dword ptr [ebp - 0x1c]
        test ecx, 1
        je L_53edfe
        mov dword ptr es:[edi], eax
L_53edfe:
        pop edi
        add edi, esi
        dec ebx
        jne L_53ed7f
        fstp st(0)
        fldcw word ptr [ebp - 0xa]
        pop es
        pop ds
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    }
#else
    br_uint_32 x;
    br_uint_32 y;

    switch (bpp) {
    case 1:
        for (y = 0; y < height; y++, dest += stride) {
            memset(dest, colour, width);
        }
        break;
    case 2:
        for (y = 0; y < height; y++, dest += stride) {
            for (x = 0; x < width; x++) {
                ((br_uint_16*)dest)[x] = colour;
            }
        }
        break;
    case 3: {
        br_uint_8 b0, b1, b2;

        b0 = (br_uint_8)((colour >>  0) & 0xff);
        b1 = (br_uint_8)((colour >>  8) & 0xff);
        b2 = (br_uint_8)((colour >> 16) & 0xff);

        for (y = 0; y < height; y++, dest += stride) {
            for (x = 0; x < width; x++) {
                ((br_uint_8*)dest)[3 * x + 0] = b0;
                ((br_uint_8*)dest)[3 * x + 1] = b1;
                ((br_uint_8*)dest)[3 * x + 2] = b2;
            }
        }
        break;
    }
    case 4:
        for (y = 0; y < height; y++, dest += stride) {
            for (x = 0; x < width; x++) {
                ((br_uint_32*)dest)[x] = colour;
            }
        }
        break;
    default:
        abort();
        return;
    }
#endif
}

// FUNCTION: CARMA2_HW 0x0053ee16
// FUNCTION: CARMA2_SW 0x0053a4b6
// FUNCTION: CARMA2_CHEAT 0x00544a06
void C2_HOOK_CDECL pm_mem_copy_colour(br_uint_8* dst, br_uint_32 dst_qual, br_uint_8* src, br_uint_32 src_qual, br_uint_32 nbpixels, br_uint_32 bpp) {

    memcpy(dst, src, nbpixels * bpp);
}

// FUNCTION: CARMA2_HW 0x0053ef0d
// FUNCTION: CARMA2_SW 0x0053a5ad
// FUNCTION: CARMA2_CHEAT 0x00544afd
void C2_HOOK_CDECL pm_mem_copy_colour_rowbyrow(br_uint_8* dest, br_uint_32 dest_qual, br_uint_8* src, br_uint_32 src_qual, br_uint_32 width, br_uint_32 height, br_uint_32 dest_stride, br_uint_32 src_stride, br_uint_32 bpp) {

    for (; height != 0; height--, dest += dest_stride, src += src_stride) {
        memcpy(dest, src, width * bpp);
    }
}

// FUNCTION: CARMA2_HW 0x0053e5c9
// FUNCTION: CARMA2_SW 0x00539c69
// FUNCTION: CARMA2_CHEAT 0x005441b9
void C2_HOOK_CDECL pm_mem_set_colour(br_uint_8* dest, br_uint_32 dest_qual, br_uint_32 bpp, br_uint_32 colour) {


    switch (bpp) {
    case 1:
        *(br_uint_8*)dest = colour;
        break;
    case 2:
        *(br_uint_16*)dest = colour;
        break;
    case 3:
        ((br_uint_8*)dest)[0] = (br_uint_8)((colour >>  0) & 0xff);
        ((br_uint_8*)dest)[1] = (br_uint_8)((colour >>  8) & 0xff);
        ((br_uint_8*)dest)[2] = (br_uint_8)((colour >> 16) & 0xff);
        break;
    case 4:
        *(br_uint_32*)dest = colour;
        break;
    default:
        abort();
    }
}

// FUNCTION: CARMA2_HW 0x0053e626
br_uint_32 C2_HOOK_CDECL pm_mem_read_colour(void* src, br_uint_32 src_qual, br_uint_32 bpp) {

    switch (bpp) {
    case 1:
        return (br_uint_32)*(br_uint_8*)src;
    case 2:
        return (br_uint_32)*(br_uint_16*)src;
    case 3: {
        return BR_COLOUR_RGB(((br_uint_8*)src)[2], ((br_uint_8*)src)[1], ((br_uint_8*)src)[0]);
    }
    case 4:
        return (br_uint_32)*(br_uint_32*)src;
    default:
        abort();
        return 0;
    }
}
