// Copyright 2025-2026 Erdem Ersoy (eersoy93)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <linux/kd.h>
#include <linux/keyboard.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <stdio.h>
#include "../include/colors.h"

// Helper macros for key types
#define LETTER(c) K(KT_LETTER, (c))

// Letter keysyms use Latin-5 byte values, translated to Unicode by the kernel.
// Lowercase
#define TR_g_breve  0xF0  // ğ (Latin-5: 240)
#define TR_u_diaer  0xFC  // ü (Latin-1: 252)
#define TR_s_cedil  0xFE  // ş (Latin-5: 254)
#define TR_i_nodot  0xFD  // ı (Latin-5: 253)
#define TR_o_diaer  0xF6  // ö (Latin-1: 246)
#define TR_c_cedil  0xE7  // ç (Latin-1: 231)
// Uppercase
#define TR_G_breve  0xD0  // Ğ (Latin-5: 208)
#define TR_U_diaer  0xDC  // Ü (Latin-1: 220)
#define TR_S_cedil  0xDE  // Ş (Latin-5: 222)
#define TR_I_dot    0xDD  // İ (Latin-5: 221)
#define TR_O_diaer  0xD6  // Ö (Latin-1: 214)
#define TR_C_cedil  0xC7  // Ç (Latin-1: 199)

// Simple write wrapper
static void write_str(const char *str)
{
    ssize_t ret = write(1, str, strlen(str));
    (void)ret;  // Ignore return value intentionally
}

static int setup_keyboard_unicode_map(int fd, int turkish)
{
    unsigned short map[E_TABSZ];
    if (ioctl(fd, GIO_UNISCRNMAP, map) < 0)
    {
        return -1;
    }
    map[TR_G_breve] = turkish ? 0x011e : TR_G_breve;
    map[TR_g_breve] = turkish ? 0x011f : TR_g_breve;
    map[TR_I_dot] = turkish ? 0x0130 : TR_I_dot;
    map[TR_i_nodot] = turkish ? 0x0131 : TR_i_nodot;
    map[TR_S_cedil] = turkish ? 0x015e : TR_S_cedil;
    map[TR_s_cedil] = turkish ? 0x015f : TR_s_cedil;
    if (turkish)
    {
        map[TR_C_cedil] = 0x00c7;
        map[TR_O_diaer] = 0x00d6;
        map[TR_U_diaer] = 0x00dc;
        map[TR_c_cedil] = 0x00e7;
        map[TR_o_diaer] = 0x00f6;
        map[TR_u_diaer] = 0x00fc;
        map[0xe9] = 0x00e9;
    }
    return ioctl(fd, PIO_UNISCRNMAP, map);
}

static int enable_console_utf8(int fd)
{
    const char sequence[] = "\033%G";
    size_t written = 0;
    if (ioctl(fd, KDSKBMODE, K_UNICODE) < 0)
    {
        return -1;
    }
    while (written < sizeof(sequence) - 1)
    {
        ssize_t n = write(fd, sequence + written, sizeof(sequence) - 1 - written);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return -1;
        }
        if (n == 0)
        {
            errno = EIO;
            return -1;
        }
        written += (size_t)n;
    }
    return 0;
}

// Turkish Q layout modifications (scan code -> key code mapping)
static int load_turkish_q(int fd)
{
    struct kbentry entry;
    
    // Turkish specific keys for Turkish Q layout
    // These are common modifications from US layout
    
    // Normal (unshifted) keys - Table 0
    entry.kb_table = 0;

    entry.kb_index = 0x17;
    entry.kb_value = LETTER(TR_i_nodot);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x1a (US: [) -> Turkish: ğ (letter type)
    entry.kb_index = 0x1a;
    entry.kb_value = LETTER(TR_g_breve);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x1b (US: ]) -> Turkish: ü (letter type)
    entry.kb_index = 0x1b;
    entry.kb_value = LETTER(TR_u_diaer);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x27 (US: ;) -> Turkish: ş (letter type)
    entry.kb_index = 0x27;
    entry.kb_value = LETTER(TR_s_cedil);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x28 (US: ') -> Turkish: i (letter type)
    entry.kb_index = 0x28;
    entry.kb_value = LETTER('i');
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x29 (US: `) -> Turkish: "
    entry.kb_index = 0x29;
    entry.kb_value = '"';
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x2b (US: \) -> Turkish: ,
    entry.kb_index = 0x2b;
    entry.kb_value = ',';
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x33 (US: ,) -> Turkish: ö (letter type)
    entry.kb_index = 0x33;
    entry.kb_value = LETTER(TR_o_diaer);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x34 (US: .) -> Turkish: ç (letter type)
    entry.kb_index = 0x34;
    entry.kb_value = LETTER(TR_c_cedil);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x35 (US: /) -> Turkish: .
    entry.kb_index = 0x35;
    entry.kb_value = '.';
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Numbers row - unshifted (Table 0)
    entry.kb_index = 0x02; entry.kb_value = '1'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x03; entry.kb_value = '2'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x04; entry.kb_value = '3'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x05; entry.kb_value = '4'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x06; entry.kb_value = '5'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x07; entry.kb_value = '6'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x08; entry.kb_value = '7'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x09; entry.kb_value = '8'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0a; entry.kb_value = '9'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0b; entry.kb_value = '0'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0c; entry.kb_value = '*'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0d; entry.kb_value = '-'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Shifted keys - Table 1
    entry.kb_table = 1;
    
    // Numbers row - shifted (Turkish Q specific)
    entry.kb_index = 0x02; entry.kb_value = '!'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x03; entry.kb_value = '\''; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x04; entry.kb_value = '^'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x05; entry.kb_value = '+'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x06; entry.kb_value = '%'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x07; entry.kb_value = '&'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x08; entry.kb_value = '/'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x09; entry.kb_value = '('; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0a; entry.kb_value = ')'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0b; entry.kb_value = '='; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0c; entry.kb_value = '?'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0d; entry.kb_value = '_'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Letter keys shifted (use letter type)
    
    // Scan code 0x1a -> Ğ (uppercase letter type)
    entry.kb_index = 0x1a;
    entry.kb_value = LETTER(TR_G_breve);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x1b -> Ü (uppercase letter type)
    entry.kb_index = 0x1b;
    entry.kb_value = LETTER(TR_U_diaer);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x27 -> Ş (uppercase letter type)
    entry.kb_index = 0x27;
    entry.kb_value = LETTER(TR_S_cedil);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x28 -> İ (uppercase letter type)
    entry.kb_index = 0x28;
    entry.kb_value = LETTER(TR_I_dot);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x29 -> é
    entry.kb_index = 0x29;
    entry.kb_value = 0xe9; // é
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x2b -> ;
    entry.kb_index = 0x2b;
    entry.kb_value = ';';
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x33 -> Ö (uppercase letter type)
    entry.kb_index = 0x33;
    entry.kb_value = LETTER(TR_O_diaer);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x34 -> Ç (uppercase letter type)
    entry.kb_index = 0x34;
    entry.kb_value = LETTER(TR_C_cedil);
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Scan code 0x35 -> :
    entry.kb_index = 0x35;
    entry.kb_value = ':';
    if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;

    return 0;
}

// Turkish F layout modifications
static int load_turkish_f(int fd)
{
    struct kbentry entry;
    
    // Turkish F is a different layout with keys rearranged
    
    // Normal (unshifted) keys - Table 0
    entry.kb_table = 0;
    
    // Row 1 (QWERTY row becomes FGĞIOD) - use letter type
    entry.kb_index = 0x10; entry.kb_value = LETTER('f'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x11; entry.kb_value = LETTER('g'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x12; entry.kb_value = LETTER(TR_g_breve); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x13; entry.kb_value = LETTER(TR_i_nodot); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x14; entry.kb_value = LETTER('o'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x15; entry.kb_value = LETTER('d'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x16; entry.kb_value = LETTER('r'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x17; entry.kb_value = LETTER('n'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x18; entry.kb_value = LETTER('h'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x19; entry.kb_value = LETTER('p'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1a; entry.kb_value = LETTER('q'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1b; entry.kb_value = LETTER('w'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 2 (ASDF row becomes UİEAÜT) - use letter type
    entry.kb_index = 0x1e; entry.kb_value = LETTER('u'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1f; entry.kb_value = LETTER('i'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x20; entry.kb_value = LETTER('e'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x21; entry.kb_value = LETTER('a'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x22; entry.kb_value = LETTER(TR_u_diaer); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x23; entry.kb_value = LETTER('t'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x24; entry.kb_value = LETTER('k'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x25; entry.kb_value = LETTER('m'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x26; entry.kb_value = LETTER('l'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x27; entry.kb_value = LETTER('y'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x28; entry.kb_value = LETTER(TR_s_cedil); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2b; entry.kb_value = LETTER('x'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 3 (ZXCV row becomes JÖVCÇ) - use letter type
    entry.kb_index = 0x2c; entry.kb_value = LETTER('j'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2d; entry.kb_value = LETTER(TR_o_diaer); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2e; entry.kb_value = LETTER('v'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2f; entry.kb_value = LETTER('c'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x30; entry.kb_value = LETTER(TR_c_cedil); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x31; entry.kb_value = LETTER('z'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x32; entry.kb_value = LETTER('s'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x33; entry.kb_value = LETTER('b'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x34; entry.kb_value = '.'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x35; entry.kb_value = ','; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Shifted keys - Table 1
    entry.kb_table = 1;
    
    // Row 1 (shifted: FGĞIOD -> uppercase) - use letter type
    entry.kb_index = 0x10; entry.kb_value = LETTER('F'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x11; entry.kb_value = LETTER('G'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x12; entry.kb_value = LETTER(TR_G_breve); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x13; entry.kb_value = LETTER('I'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x14; entry.kb_value = LETTER('O'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x15; entry.kb_value = LETTER('D'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x16; entry.kb_value = LETTER('R'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x17; entry.kb_value = LETTER('N'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x18; entry.kb_value = LETTER('H'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x19; entry.kb_value = LETTER('P'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1a; entry.kb_value = LETTER('Q'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1b; entry.kb_value = LETTER('W'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 2 (shifted: UİEAÜT -> uppercase) - use letter type
    entry.kb_index = 0x1e; entry.kb_value = LETTER('U'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1f; entry.kb_value = LETTER(TR_I_dot); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x20; entry.kb_value = LETTER('E'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x21; entry.kb_value = LETTER('A'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x22; entry.kb_value = LETTER(TR_U_diaer); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x23; entry.kb_value = LETTER('T'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x24; entry.kb_value = LETTER('K'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x25; entry.kb_value = LETTER('M'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x26; entry.kb_value = LETTER('L'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x27; entry.kb_value = LETTER('Y'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x28; entry.kb_value = LETTER(TR_S_cedil); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2b; entry.kb_value = LETTER('X'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 3 (shifted: JÖVCÇ -> uppercase) - use letter type
    entry.kb_index = 0x2c; entry.kb_value = LETTER('J'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2d; entry.kb_value = LETTER(TR_O_diaer); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2e; entry.kb_value = LETTER('V'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2f; entry.kb_value = LETTER('C'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x30; entry.kb_value = LETTER(TR_C_cedil); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x31; entry.kb_value = LETTER('Z'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x32; entry.kb_value = LETTER('S'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x33; entry.kb_value = LETTER('B'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x34; entry.kb_value = ':'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x35; entry.kb_value = ';'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;

    return 0;
}

// US English layout (restore defaults)
static int load_us_english(int fd)
{
    struct kbentry entry;
    
    // Normal (unshifted) keys - Table 0
    entry.kb_table = 0;
    
    // Row 1 (letter type for a-z)
    entry.kb_index = 0x10; entry.kb_value = LETTER('q'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x11; entry.kb_value = LETTER('w'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x12; entry.kb_value = LETTER('e'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x13; entry.kb_value = LETTER('r'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x14; entry.kb_value = LETTER('t'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x15; entry.kb_value = LETTER('y'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x16; entry.kb_value = LETTER('u'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x17; entry.kb_value = LETTER('i'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x18; entry.kb_value = LETTER('o'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x19; entry.kb_value = LETTER('p'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1a; entry.kb_value = '['; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1b; entry.kb_value = ']'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 2 (letter type for a-z)
    entry.kb_index = 0x1e; entry.kb_value = LETTER('a'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1f; entry.kb_value = LETTER('s'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x20; entry.kb_value = LETTER('d'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x21; entry.kb_value = LETTER('f'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x22; entry.kb_value = LETTER('g'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x23; entry.kb_value = LETTER('h'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x24; entry.kb_value = LETTER('j'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x25; entry.kb_value = LETTER('k'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x26; entry.kb_value = LETTER('l'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x27; entry.kb_value = ';'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x28; entry.kb_value = '\''; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x29; entry.kb_value = '`'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2b; entry.kb_value = '\\'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 3 (letter type for a-z)
    entry.kb_index = 0x2c; entry.kb_value = LETTER('z'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2d; entry.kb_value = LETTER('x'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2e; entry.kb_value = LETTER('c'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2f; entry.kb_value = LETTER('v'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x30; entry.kb_value = LETTER('b'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x31; entry.kb_value = LETTER('n'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x32; entry.kb_value = LETTER('m'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x33; entry.kb_value = ','; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x34; entry.kb_value = '.'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x35; entry.kb_value = '/'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Shifted keys - Table 1
    entry.kb_table = 1;
    
    // Row 1 (shifted - letter type)
    entry.kb_index = 0x10; entry.kb_value = LETTER('Q'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x11; entry.kb_value = LETTER('W'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x12; entry.kb_value = LETTER('E'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x13; entry.kb_value = LETTER('R'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x14; entry.kb_value = LETTER('T'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x15; entry.kb_value = LETTER('Y'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x16; entry.kb_value = LETTER('U'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x17; entry.kb_value = LETTER('I'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x18; entry.kb_value = LETTER('O'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x19; entry.kb_value = LETTER('P'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1a; entry.kb_value = '{'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1b; entry.kb_value = '}'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 2 (shifted - letter type)
    entry.kb_index = 0x1e; entry.kb_value = LETTER('A'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x1f; entry.kb_value = LETTER('S'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x20; entry.kb_value = LETTER('D'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x21; entry.kb_value = LETTER('F'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x22; entry.kb_value = LETTER('G'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x23; entry.kb_value = LETTER('H'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x24; entry.kb_value = LETTER('J'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x25; entry.kb_value = LETTER('K'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x26; entry.kb_value = LETTER('L'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x27; entry.kb_value = ':'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x28; entry.kb_value = '"'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x29; entry.kb_value = '~'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2b; entry.kb_value = '|'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Row 3 (shifted - letter type)
    entry.kb_index = 0x2c; entry.kb_value = LETTER('Z'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2d; entry.kb_value = LETTER('X'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2e; entry.kb_value = LETTER('C'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x2f; entry.kb_value = LETTER('V'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x30; entry.kb_value = LETTER('B'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x31; entry.kb_value = LETTER('N'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x32; entry.kb_value = LETTER('M'); if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x33; entry.kb_value = '<'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x34; entry.kb_value = '>'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x35; entry.kb_value = '?'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Numbers row - unshifted (Table 0)
    entry.kb_table = 0;
    entry.kb_index = 0x02; entry.kb_value = '1'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x03; entry.kb_value = '2'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x04; entry.kb_value = '3'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x05; entry.kb_value = '4'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x06; entry.kb_value = '5'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x07; entry.kb_value = '6'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x08; entry.kb_value = '7'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x09; entry.kb_value = '8'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0a; entry.kb_value = '9'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0b; entry.kb_value = '0'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0c; entry.kb_value = '-'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0d; entry.kb_value = '='; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    
    // Numbers row - shifted (Table 1)
    entry.kb_table = 1;
    entry.kb_index = 0x02; entry.kb_value = '!'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x03; entry.kb_value = '@'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x04; entry.kb_value = '#'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x05; entry.kb_value = '$'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x06; entry.kb_value = '%'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x07; entry.kb_value = '^'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x08; entry.kb_value = '&'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x09; entry.kb_value = '*'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0a; entry.kb_value = '('; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0b; entry.kb_value = ')'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0c; entry.kb_value = '_'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;
    entry.kb_index = 0x0d; entry.kb_value = '+'; if (ioctl(fd, KDSKBENT, &entry) < 0) return -1;

    return 0;
}

// Load keyboard layout
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        write_str(ERDEMOS_ERROR_COLOR "Usage: loadkeys [us|trq|trf]\n" COLOR_RESET);
        write_str(ERDEMOS_PRIMARY_COLOR "  us  - English (US) keyboard layout\n");
        write_str(ERDEMOS_PRIMARY_COLOR "  trq - Turkish Q keyboard layout\n");
        write_str(ERDEMOS_PRIMARY_COLOR "  trf - Turkish F keyboard layout\n" COLOR_RESET);
        return 1;
    }

    const char *layout = argv[1];
    
    // Validate layout parameter
    if (strcmp(layout, "us") != 0 && 
        strcmp(layout, "trq") != 0 && 
        strcmp(layout, "trf") != 0)
    {
        write_str(ERDEMOS_ERROR_COLOR "loadkeys: invalid layout: " COLOR_RESET);
        write_str(layout);
        write_str("\n");
        write_str(ERDEMOS_PRIMARY_COLOR "Valid layouts: us, trq, trf\n" COLOR_RESET);
        return 1;
    }

    // Open console device
    int fd = open("/dev/console", O_RDWR);
    if (fd < 0)
    {
        // Try /dev/tty0 as fallback
        fd = open("/dev/tty0", O_RDWR);
        if (fd < 0)
        {
            // Try current tty
            fd = open("/dev/tty", O_RDWR);
            if (fd < 0)
            {
                write_str(ERDEMOS_ERROR_COLOR "loadkeys: cannot open console device\n" COLOR_RESET);
                write_str(ERDEMOS_WARNING_COLOR "Note: This command requires console access\n" COLOR_RESET);
                return 1;
            }
        }
    }

    int turkish = strcmp(layout, "us") != 0;
    if ((turkish && enable_console_utf8(fd) < 0) ||
        setup_keyboard_unicode_map(fd, turkish) < 0 ||
        load_us_english(fd) < 0 ||
        (strcmp(layout, "trq") == 0 && load_turkish_q(fd) < 0) ||
        (strcmp(layout, "trf") == 0 && load_turkish_f(fd) < 0))
    {
        perror("loadkeys: cannot set keyboard layout (layout may be partially applied)");
        close(fd);
        return 1;
    }

    if (!turkish)
    {
        write_str(ERDEMOS_PRIMARY_COLOR "Keyboard layout set to: " ERDEMOS_COMMAND_COLOR "English (US)" COLOR_RESET "\n");
    }
    else if (strcmp(layout, "trq") == 0)
    {
        write_str(ERDEMOS_PRIMARY_COLOR "Keyboard layout set to: " ERDEMOS_COMMAND_COLOR "Turkish Q" COLOR_RESET "\n");
    }
    else
    {
        write_str(ERDEMOS_PRIMARY_COLOR "Keyboard layout set to: " ERDEMOS_COMMAND_COLOR "Turkish F" COLOR_RESET "\n");
    }

    close(fd);
    return 0;
}
