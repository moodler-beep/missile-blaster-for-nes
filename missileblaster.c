#include "neslib.h"
#include <stdlib.h>
#include <string.h>

//#link "chr_generic.s"

#define APU_PULSE1_CTRL (*(unsigned char*)0x4000)
#define APU_PULSE1_SWP  (*(unsigned char*)0x4001)
#define APU_PULSE1_LO   (*(unsigned char*)0x4002)
#define APU_PULSE1_HI   (*(unsigned char*)0x4003)
#define APU_TRI_CTRL    (*(unsigned char*)0x4008)
#define APU_TRI_LO      (*(unsigned char*)0x400A)
#define APU_TRI_HI      (*(unsigned char*)0x400B)
#define APU_NOISE_CTRL  (*(unsigned char*)0x400C)
#define APU_NOISE_LO    (*(unsigned char*)0x400E)
#define APU_NOISE_HI    (*(unsigned char*)0x400F)
#define APU_STATUS      (*(unsigned char*)0x4015)

#define MAX_MISSILES 4
#define ENEMY_MAX_HP 5
#define BOSS_MAX_HP  15
#define MAX_LEVELS   30

#define NES_F3  0x027E
#define NES_A3  0x01FC
#define NES_B3  0x01C4
#define NES_C4  0x01AB
#define NES_E4  0x0152
#define NES_F4  0x013F
#define NES_G4  0x011C
#define NES_A4  0x00FE
#define NES_B4  0x00E2
#define NES_C5  0x00D5
#define NES_E5  0x00A9
#define NES_G5  0x008E
#define NES_OFF 0x0000

const unsigned int theme_v1[16] = {
    NES_C4, NES_E4, NES_G4, NES_C5, NES_E5, NES_G5, NES_C4, NES_E4,
    NES_G4, NES_C5, NES_E5, NES_G5, NES_C4, NES_E4, NES_G4, NES_C5
};

const unsigned int theme_v2[16] = {
    NES_F3, NES_A3, NES_C4, NES_F4, NES_A4, NES_C5, NES_F4, NES_C4,
    NES_A3, NES_F3, NES_C4, NES_A3, NES_F3, NES_A3, NES_C4, NES_F4
};

const unsigned char theme_v3[16] = {
    1, 0, 3, 0, 2, 0, 1, 1, 3, 1, 2, 0, 3, 0, 0, 0
};

const unsigned int gameover_v1[16] = {
    NES_C5, NES_C5, NES_C5, NES_B4, NES_B4, NES_B4, NES_A4, NES_A4,
    NES_A4, NES_G4, NES_G4, NES_G4, NES_F4, NES_F4, NES_F4, NES_OFF
};

const unsigned char palette[32] = {
    0x0F, 0x00, 0x10, 0x30,
    0x0F, 0x06, 0x16, 0x27,
    0x0F, 0x0A, 0x1A, 0x2A,
    0x0F, 0x01, 0x21, 0x31,
    0x0F, 0x06, 0x16, 0x27,
    0x0F, 0x0A, 0x1A, 0x2A,
    0x0F, 0x17, 0x27, 0x38,
    0x0F, 0x01, 0x21, 0x31
};

const unsigned char code_inv[7] = {
    PAD_UP, PAD_UP, PAD_DOWN, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_LEFT
};

const unsigned char code_inf[7] = {
    PAD_DOWN, PAD_A, PAD_LEFT, PAD_B, PAD_A, PAD_B, PAD_A
};

unsigned char cheat_hist[7];
unsigned char cheat_inv = 0;
unsigned char cheat_inf = 0;

unsigned char music_tick = 0;
unsigned char music_step = 0;
unsigned char sfx_p1_timer = 0;
unsigned char sfx_noise_timer = 0;
unsigned char go_step = 0;
unsigned char go_done = 0;

void init_apu(void) {
    APU_STATUS = 0x0F;
    APU_PULSE1_SWP = 0x00;
}

void play_laser(void) {
    APU_PULSE1_CTRL = 0x9F;
    APU_PULSE1_SWP  = 0x8B;
    APU_PULSE1_LO   = 0x60;
    APU_PULSE1_HI   = 0x18;
    sfx_p1_timer    = 8;
}

void play_explosion(void) {
    APU_NOISE_CTRL  = 0x1F;
    APU_NOISE_LO    = 0x0C;
    APU_NOISE_HI    = 0x28;
    sfx_noise_timer = 18;
}

void update_music(unsigned char is_gameover) {
    unsigned int freq;
    unsigned char drm;

    if (is_gameover) {
        if (go_done) return;
        if (++music_tick >= 8) {
            music_tick = 0;
            APU_TRI_CTRL = 0x00;
            APU_NOISE_CTRL = 0x10;
            freq = gameover_v1[go_step];
            if (freq != NES_OFF) {
                APU_PULSE1_SWP  = 0x00;
                APU_PULSE1_CTRL = 0x56;
                APU_PULSE1_LO   = freq & 0xFF;
                APU_PULSE1_HI   = (freq >> 8) | 0x18;
            } else {
                APU_PULSE1_CTRL = 0x10;
            }
            if (++go_step >= 16) {
                go_done = 1;
                APU_PULSE1_CTRL = 0x10;
            }
        }
        return;
    }

    if (sfx_p1_timer > 0) {
        sfx_p1_timer--;
        if (sfx_p1_timer == 0) {
            APU_PULSE1_SWP  = 0x00;
            APU_PULSE1_CTRL = 0x10;
        }
    }

    if (sfx_noise_timer > 0) {
        sfx_noise_timer--;
        if (sfx_noise_timer == 0) {
            APU_NOISE_CTRL = 0x10;
        }
    }

    if (++music_tick >= 7) {
        music_tick = 0;
        if (sfx_p1_timer == 0) {
            freq = theme_v1[music_step];
            APU_PULSE1_SWP  = 0x00;
            APU_PULSE1_CTRL = 0x55;
            APU_PULSE1_LO   = freq & 0xFF;
            APU_PULSE1_HI   = (freq >> 8) | 0x18;
        }

        freq = theme_v2[music_step];
        APU_TRI_CTRL = 0x98;
        APU_TRI_LO   = freq & 0xFF;
        APU_TRI_HI   = (freq >> 8) | 0x18;

        if (sfx_noise_timer == 0) {
            drm = theme_v3[music_step];
            if (drm == 1) {
                APU_NOISE_CTRL = 0x18;
                APU_NOISE_LO   = 0x0D;
                APU_NOISE_HI   = 0x08;
            } else if (drm == 2) {
                APU_NOISE_CTRL = 0x17;
                APU_NOISE_LO   = 0x07;
                APU_NOISE_HI   = 0x08;
            } else if (drm == 3) {
                APU_NOISE_CTRL = 0x14;
                APU_NOISE_LO   = 0x02;
                APU_NOISE_HI   = 0x08;
            } else {
                APU_NOISE_CTRL = 0x10;
            }
        }
        music_step = (music_step + 1) & 15;
    }
}

void put_str(unsigned int adr, const char *str) {
    vram_adr(adr);
    while (*str) {
        vram_put(*str++);
    }
}

void draw_title_screen(void) {
    ppu_off();
    vram_adr(NAMETABLE_A);
    vram_fill(0x20, 1024);
    put_str(NTADR_A(8,  7),  "MISSILE BLASTER");
    put_str(NTADR_A(6,  9),  "NINTENDO NES EDITION");
    put_str(NTADR_A(4,  15), "30 LEVELS - BOSS EVERY 5");
    put_str(NTADR_A(4,  17), "DPAD: MOVE   A/B: SHOT");
    put_str(NTADR_A(6,  20), "PRESS START TO PLAY");
    if (cheat_inv) put_str(NTADR_A(8, 22), "INVINCIBILITY ON");
    if (cheat_inf) put_str(NTADR_A(8, 23), "INFINITE LIVES ON");
    ppu_on_all();
}

void draw_hud_bg(unsigned char level, unsigned char is_boss) {
    char lv_str[6];
    lv_str[0] = 'L';
    lv_str[1] = 'V';
    lv_str[2] = ':';
    lv_str[3] = '0' + (level / 10);
    lv_str[4] = '0' + (level % 10);
    lv_str[5] = 0;

    ppu_off();
    vram_adr(NAMETABLE_A);
    vram_fill(0x20, 1024);
    put_str(NTADR_A(1, 1), lv_str);
    if (is_boss) {
        put_str(NTADR_A(8, 1), "MEGA ROCKETOS");
    } else {
        put_str(NTADR_A(8, 1), "ENEMY WAVE   ");
    }
    put_str(NTADR_A(25, 1), "LIVES:");
    ppu_on_all();
}

void check_nes_cheats(unsigned char pressed) {
    unsigned char i;
    if (!pressed) return;
    for (i = 0; i < 6; i++) {
        cheat_hist[i] = cheat_hist[i + 1];
    }
    cheat_hist[6] = pressed;

    if (memcmp(cheat_hist, code_inv, 7) == 0) {
        cheat_inv = !cheat_inv;
        play_laser();
        draw_title_screen();
    } else if (memcmp(cheat_hist, code_inf, 7) == 0) {
        cheat_inf = !cheat_inf;
        play_laser();
        draw_title_screen();
    }
}

void main(void) {
    unsigned char state = 0;
    unsigned char level = 1, lives = 3, is_boss = 0, enemy_hp = ENEMY_MAX_HP;
    unsigned char px = 124, py = 196, p_exp = 0;
    unsigned char ex = 124, ey = 44, e_exp = 0;
    signed char edx = 2;
    unsigned char mx[MAX_MISSILES];
    unsigned char my[MAX_MISSILES];
    unsigned char m_act[MAX_MISSILES];
    unsigned char cooldown = 0;
    unsigned char f0_x = 0, f0_y = 0, f0_act = 0;
    unsigned char f1_x = 0, f1_y = 0, f1_act = 0;
    unsigned char f_timer = 0;
    unsigned char star_x[12] = {20, 55, 90, 130, 170, 210, 35, 75, 115, 155, 195, 235};
    unsigned char star_y[12] = {24, 48, 80, 110, 140, 175, 32, 65, 95, 125, 160, 205};
    unsigned char pad, prev_pad = 0, pressed, i, oam_id, target_x, tick = 0;

    memset(m_act, 0, MAX_MISSILES);
    memset(cheat_hist, 0, 7);

    pal_all(palette);
    init_apu();
    draw_title_screen();

    while (1) {
        ppu_wait_nmi();
        tick++;
        update_music(state == 2);
        oam_id = 0;

        pad = pad_poll(0);
        pressed = pad & ~prev_pad;

        for (i = 0; i < 12; i++) {
            star_y[i] += (i & 1) ? 2 : 1;
            if (star_y[i] > 230) star_y[i] = 20;
            oam_id = oam_spr(star_x[i], star_y[i], 46, 0x20, oam_id);
        }

        if (state == 0) {
            check_nes_cheats(pressed);

            oam_id = oam_spr(84,  102, 94, (cheat_inv && (tick & 4)) ? 2 : 0, oam_id);
            oam_id = oam_spr(124, 102, 87, 1, oam_id);
            oam_id = oam_spr(160, 98,  47, 0, oam_id);
            oam_id = oam_spr(168, 98,  92, 0, oam_id);
            oam_id = oam_spr(160, 106, 72, 0, oam_id);
            oam_id = oam_spr(168, 106, 72, 0, oam_id);

            if (pressed & PAD_START) {
                state = 1;
                level = 1;
                lives = cheat_inf ? 9 : 3;
                is_boss = 0;
                enemy_hp = ENEMY_MAX_HP;
                px = 124; py = 196; p_exp = 0;
                ex = 124; ey = 44;  e_exp = 0;
                memset(m_act, 0, MAX_MISSILES);
                f0_act = 0;
                f1_act = 0;
                draw_hud_bg(level, is_boss);
            }
        } else if (state == 1) {
            if (p_exp > 0) {
                p_exp--;
                if (p_exp == 0) {
                    if (cheat_inf) {
                        lives = 9;
                        px = 124; py = 196;
                    } else if (lives > 1) {
                        lives--;
                        px = 124; py = 196;
                    } else {
                        state = 2;
                        go_step = 0;
                        go_done = 0;
                        oam_hide_rest(oam_id);
                        ppu_off();
                        vram_adr(NAMETABLE_A);
                        vram_fill(0x20, 1024);
                        put_str(NTADR_A(11, 11), "GAME OVER");
                        put_str(NTADR_A(6,  14), "PRESS START TO RETRY");
                        ppu_on_all();
                        prev_pad = pad;
                        continue;
                    }
                }
            } else {
                if ((pad & PAD_LEFT)  && px > 12)  px -= 3;
                if ((pad & PAD_RIGHT) && px < 236) px += 3;
                if ((pad & PAD_UP)    && py > 100) py -= 2;
                if ((pad & PAD_DOWN)  && py < 216) py += 2;
if (!(pad & (PAD_A | PAD_B))) cooldown = 0;
else if (cooldown > 0) cooldown--;
if ((pad & (PAD_A | PAD_B)) && cooldown == 0) {
for (i = 0; i < MAX_MISSILES; i++) {
if (!m_act[i]) {
m_act[i] = 1;
mx[i] = px;
my[i] = py - 8;
cooldown = 9;
play_laser();
break;
}
}
}
}
if (e_exp > 0) {
e_exp--;
if (e_exp == 0) {
level++;
if (level > MAX_LEVELS) level = 1;
is_boss  = ((level % 5) == 0);
enemy_hp = is_boss ? BOSS_MAX_HP : ENEMY_MAX_HP;
ex = 124; ey = 44;
draw_hud_bg(level, is_boss);
}
} else {
ex += edx;
if (ex <= 16 || ex >= (is_boss ? 216 : 232)) edx = -edx;
if (++f_timer >= (is_boss ? 35 : 55) && p_exp == 0) {
f_timer = 0;
if (!f0_act) {
f0_act = 1;
f0_x = ex + (is_boss ? 4 : 0);
f0_y = ey + (is_boss ? 16 : 8);
} else if (is_boss && enemy_hp <= 10 && !f1_act) {
f1_act = 1;
f1_x = ex + 12;
f1_y = ey + 16;
}
}
}
target_x = ex + (is_boss ? 4 : 0);
for (i = 0; i < MAX_MISSILES; i++) {
if (m_act[i]) {
if (e_exp == 0) {
if (mx[i] < target_x) mx[i] += 2;
else if (mx[i] > target_x) mx[i] -= 2;
}
if (my[i] > 24) my[i] -= 4;
else m_act[i] = 0;
if (e_exp == 0 &&
abs((int)mx[i] - (int)target_x) < (is_boss ? 14 : 9) &&
abs((int)my[i] - (int)(ey + 4)) < (is_boss ? 14 : 9)) {
m_act[i] = 0;
if (enemy_hp > 1) {
enemy_hp--;
} else {
enemy_hp = 0;
e_exp = 24;
f0_act = 0;
f1_act = 0;
play_explosion();
}
}
}
}
if (f0_act) {
if (f0_y + 8 < py) {
if (f0_x < px) f0_x += (is_boss ? 2 : 1);
else if (f0_x > px) f0_x -= (is_boss ? 2 : 1);
}
if (f0_y < 228) f0_y += 3;
else f0_act = 0;
if (!cheat_inv && p_exp == 0 &&
abs((int)f0_x - (int)px) < 8 &&
abs((int)f0_y - (int)py) < 8) {
f0_act = 0;
f1_act = 0;
p_exp = 26;
play_explosion();
}
}
if (f1_act) {
if (f1_y + 8 < py) {
if (f1_x < px) f1_x += 2;
else if (f1_x > px) f1_x -= 2;
}
if (f1_y < 228) f1_y += 3;
else f1_act = 0;
if (!cheat_inv && p_exp == 0 &&
abs((int)f1_x - (int)px) < 8 &&
abs((int)f1_y - (int)py) < 8) {
f0_act = 0;
f1_act = 0;
p_exp = 26;
play_explosion();
}
}
oam_id = oam_spr(px, py, p_exp ? 42 : 94, (p_exp || (cheat_inv && (tick & 4))) ? 2 : 0, oam_id);
if (e_exp) {
oam_id = oam_spr(ex, ey, 42, 2, oam_id);
} else if (is_boss) {
oam_id = oam_spr(ex,     ey,     47, 0, oam_id);
oam_id = oam_spr(ex + 8, ey,     92, 0, oam_id);
oam_id = oam_spr(ex,     ey + 8, 72, 0, oam_id);
oam_id = oam_spr(ex + 8, ey + 8, 72, 0, oam_id);
} else {
oam_id = oam_spr(ex, ey, 87, 1, oam_id);
}
for (i = 0; i < MAX_MISSILES; i++) {
if (m_act[i]) {
oam_id = oam_spr(mx[i], my[i], 124, 2, oam_id);
}
}
if (f0_act) oam_id = oam_spr(f0_x, f0_y, 111, 0, oam_id);
if (f1_act) oam_id = oam_spr(f1_x, f1_y, 111, 0, oam_id);
oam_id = oam_spr(248, 7, cheat_inf ? 42 : (48 + lives), 1, oam_id);
for (i = 0; i < enemy_hp; i++) {
oam_id = oam_spr(64 + (i * 8), 16, 45, 3, oam_id);
}
} else if (state == 2) {
if (pressed & PAD_START) {
state = 0;
draw_title_screen();
}
}
oam_hide_rest(oam_id);
prev_pad = pad;
}
}