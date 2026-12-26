/* room.c at its place in the game (src/room.h), all addresses counted from the start of the game's
 * code as it is in 1.32. Calls and data are reached by their distance, so it works wherever that is. */
ENTRY(room_alloc)
game_main = 0x7b5cda8;
game_pool_lock = 0x9124838;
game_lock = 0x6b5cc10;
game_unlock = 0x6b5cbf0;
game_main_alloc = 0x537fdb0;
game_main_free = 0x537d480;
game_main_fits = 0x537d7a0;
game_main_kind = 0x538b4c0;
game_pool_take = 0x537bef0;
game_pool_alloc = 0x537b8f0;
game_pool_free = 0x537b970;
game_pool_size = 0x537b9d0;
room = 0x9734040;
SECTIONS
{
    . = 0x7549000;
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
