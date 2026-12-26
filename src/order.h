/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * order.h: keeps the frames in order on the graphics chip. Without this the game can freeze at 60 fps.
 *
 * The game hands a frame over in three steps: the drawing, then the lighting and other work that runs
 * beside it on queues of its own, then the picture change. The two sides wait for each other with
 * numbers in memory, the same ones in every frame: the drawing sets 1 ("you can start"), the other
 * side waits for at least 1 and answers with 2, the drawing waits for 2 and sets it back to 0.
 * At 30 fps the chip is done with a frame long before the next one comes. At 60 the next frame's side
 * work can come while the last frame still draws: it finds the old 2, starts at once and answers too
 * early. Then the drawing sets 1 and waits for an answer that was already given. The picture stands
 * still ("GPU failed to become idle within 500 ms after submitDone" in the kernel's log).
 *
 * The drawing of a frame starts with a number of its own: the chip writes it to memory when everything
 * before it is done. So the call that hands the drawing over goes through a few lines of code here that
 * wait for this number, a second at most. Only then does the game go on to the side work. */
#ifndef PORT_ORDER_H
#define PORT_ORDER_H

#define ORDER_RVA 0x5456e2eu   /* call: hand the drawing to the chip (rsi, rdx: the list, its size) */
#define ORDER_SUBMIT 0x1458f0u /* the function it calls */
#define ORDER_SLEEP 0x6b5dbc0u /* sceKernelUsleep */
#define ORDER_CAVE 0x754ae00u  /* in the empty end of the code, before GFX_CAVE */
#define ORDER_LEN 167u
#define ORDER_CALL 5u
#define ORDER_CALLS_SUBMIT 0x7du /* where the two distances in it are */
#define ORDER_CALLS_SLEEP 0x99u

/* 64 bytes of the clean 1.32 eboot, the call at +32 */
static const uint8_t ORDER_CTX[64] = {
    0x04,0x81,0x48,0x01,0xc8,0xff,0xe0,0x48,0x8d,0x0d,0xf4,0xfd,0x9b,0x01,0x49,0x8d,
    0x74,0x24,0x08,0x49,0x8d,0x54,0x24,0x10,0xbf,0x01,0x00,0x00,0x00,0x49,0x89,0xc8,
    0xe8,0xbd,0xea,0xce,0xfa,0xe9,0xd7,0x00,0x00,0x00,0x0f,0x1f,0x84,0x00,0x00,0x00,
    0x00,0x00,0x89,0xd8,0x4d,0x89,0xfe,0x44,0x8b,0x3d,0xec,0xbf,0xd6,0x03,0x4c,0x8d
};

static const uint8_t ORDER_CODE[ORDER_LEN] = {
    0x53, 0x41,0x56, 0x41,0x57,         /* push rbx; push r14; push r15 */
    0x45,0x31,0xf6,                     /* xor r14d, r14d       ; nothing to wait for yet */
    0x4c,0x8b,0x0e,                     /* mov r9, [rsi]        ; the list */
    0x44,0x8b,0x12, 0x41,0xc1,0xea,0x02,/* mov r10d, [rdx]; shr r10d, 2 */
    0x41,0x83,0xfa,0x40, 0x76,0x06,     /* cmp r10d, 64; jbe +6 */
    0x41,0xba,0x40,0x00,0x00,0x00,      /* mov r10d, 64         ; look at its start only */
    0x45,0x31,0xdb,                     /* xor r11d, r11d */
    0x41,0x8d,0x43,0x05, 0x44,0x39,0xd0,/* next: lea eax, [r11+5]; cmp eax, r10d */
    0x77,0x52,                          /* ja go */
    0x43,0x8b,0x04,0x99,                /* mov eax, [r9+r11*4]  ; a command */
    0x3d,0x00,0x47,0x04,0xc0, 0x74,0x19,/* cmp eax, "write when done"; je found */
    0x89,0xc3, 0xc1,0xeb,0x1e,          /* mov ebx, eax; shr ebx, 30 */
    0x83,0xfb,0x03, 0x75,0x3d,          /* cmp ebx, 3; jne go   ; not a command */
    0xc1,0xe8,0x10,                     /* shr eax, 16 */
    0x25,0xff,0x3f,0x00,0x00,           /* and eax, 0x3fff      ; its length - 2 */
    0x45,0x8d,0x5c,0x03,0x02, 0xeb,0xd3,/* lea r11d, [r11+rax+2]; jmp next */
    0x43,0x81,0x7c,0x99,0x04,0x04,0x05,0x00,0x00, 0x75,0x23, /* found: cmp dword [r9+r11*4+4], 0x504; jne go */
    0x43,0x8b,0x44,0x99,0x0c,           /* mov eax, [r9+r11*4+12] */
    0x89,0xc3, 0xc1,0xeb,0x1d,          /* mov ebx, eax; shr ebx, 29 */
    0x83,0xfb,0x01, 0x75,0x14,          /* cmp ebx, 1; jne go   ; not a 32-bit number */
    0x0f,0xb7,0xc0, 0x48,0xc1,0xe0,0x20,/* movzx eax, ax; shl rax, 32 */
    0x47,0x8b,0x74,0x99,0x08,           /* mov r14d, [r9+r11*4+8] */
    0x49,0x09,0xc6,                     /* or r14, rax          ; where it writes */
    0x47,0x8b,0x7c,0x99,0x10,           /* mov r15d, [r9+r11*4+16] ; what */
    0xe8,0,0,0,0,                       /* go: call submit */
    0x4d,0x85,0xf6, 0x74,0x1b,          /* test r14, r14; je out */
    0xbb,0x20,0x4e,0x00,0x00,           /* mov ebx, 20000 */
    0x41,0x8b,0x06, 0x44,0x29,0xf8,     /* wait: mov eax, [r14]; sub eax, r15d */
    0x79,0x0e,                          /* jns out              ; there, or already past it */
    0xbf,0x32,0x00,0x00,0x00,           /* mov edi, 50 */
    0xe8,0,0,0,0,                       /* call sceKernelUsleep */
    0xff,0xcb, 0x75,0xea,               /* dec ebx; jnz wait */
    0x41,0x5f, 0x41,0x5e, 0x5b, 0xc3    /* out: pop r15; pop r14; pop rbx; ret */
};

static void order_put32(uint8_t *to, uint32_t v) {
    to[0] = (uint8_t)v, to[1] = (uint8_t)(v >> 8), to[2] = (uint8_t)(v >> 16), to[3] = (uint8_t)(v >> 24);
}
/* The code, and the call that reaches it. Only distances within the game are in them. */
static void order_build(uint8_t code[ORDER_LEN], uint8_t call[ORDER_CALL]) {
    memcpy(code, ORDER_CODE, ORDER_LEN);
    order_put32(code + ORDER_CALLS_SUBMIT, ORDER_SUBMIT - (ORDER_CAVE + ORDER_CALLS_SUBMIT + 4));
    order_put32(code + ORDER_CALLS_SLEEP, ORDER_SLEEP - (ORDER_CAVE + ORDER_CALLS_SLEEP + 4));
    call[0] = 0xe8;
    order_put32(call + 1, ORDER_CAVE - (ORDER_RVA + ORDER_CALL));
}

#endif
