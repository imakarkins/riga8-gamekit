/* the pictures (nametable + attributes) live in PRG banks 5 and 6; this loader is in HOME */
#include "rooms_api.h"
#include "ntlist.h"

void __fastcall__ scene_upload(u8 n)
{
    static const u8 *p;
    static u8 i;
    p = nt_of[n];
    bank_push(n >= PER_BANK ? 6 : 5);
    vram_adr(0x2000);
    for (i = 0; i < 32; ++i) { vram_write(p, 32); p += 32; }
    p -= 64;
    for (i = 0; i < 64; ++i) attr_ram[i] = p[i];
    bank_pop();
}
