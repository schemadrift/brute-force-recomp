/* Online play in step (Dec 3, after the third match; part of input.c). The game's online mode is lockstep: every PC runs the whole match itself from
   the players' inputs (a 36-byte record per player and step, 30 steps a second) and every ~2 s the host compares a checksum of all the characters.
   The smallest difference ends the match ("Peers out of sync!"). The mouse turn, sprint, aim-assist-off, re-aimed shots and our camera were applied on
   the player's own PC only, so the first mouse turn broke it. Now, while online:
   - the mouse's turn, the aim pitch and the flags travel in the record's unused bytes +0xA..+0x13 (the raw stick values, which only the sending PC
     uses; net_fill) and are applied on every PC, for every player, in the step the record belongs to (net_rec, net_apply);
   - everything else that changes the match on one PC only is off: our camera, the re-aimed shots, the arm poses (see g_online in input.c);
   - rsqrtss / rcpss are only estimates and differ between Intel and AMD: the game's 267 are replaced by exact ones (rs_patch; norsqrt.txt = off).
   Log: [sync] lines; when a match ends, the last 900 steps are listed, so the logs of two PCs show the first step that differs. */
typedef short s16;
u32 g_online;
typedef struct { u32 step, flags, hash; s16 yaw, pitch; u8 *c; } NetP;
static NetP g_np[9];   /* players 1-8 */
#define NET_MARK 0xBF09
static u32 g_step(void) { return *(volatile u32 *)0x4698D0; }
static NetP *net_of(u8 *c) { if (c) for (int n = 1; n < 9; n++) if (g_np[n].c == c) return &g_np[n]; return 0; }
u32 net_flags(u8 *c) { NetP *p = net_of(c); return p ? p->flags : 0; }   /* 1 mouse, 2 sprint, 4 aiming, 8 lock-on special, 0x10 X held */
u32 net_blank(u8 *c) { u32 f = net_flags(c); return (f & 1) && !(f & 0x18); }   /* the lock-on's target is hidden (aim assist off), as offline */
u32 net_fric(u8 *c) { u32 f = net_flags(c); if (!(f & 1)) return 1; return f & 0x18 ? *(u32 *)(c + 0x5E4) : 0; }   /* 1 = the game's own friction and pull */
static u32 g_nettest;   /* nettest.txt: the online way of playing (mouse through the record, the game's camera) in a mission, to try it on one PC */
static float g_net_pend; static s32 g_net_lx, g_net_ly; static int g_net_init; static u8 *g_net_pc;
void net_fill(u32 pad, u8 *rec) {   /* this PC's record for step + 3, just before it is queued and sent (once per step) */
    for (int i = 0xA; i < 0x14; i++) rec[i] = 0;
    if (pad) return;
    int view_mouse(s32 *, s32 *), view_key(int); s32 mx, my; u32 on = view_mouse(&mx, &my) != 0, f = 0; mx += g_fake_dx; my += g_fake_dy;
    if (!on) g_net_init = 0; if (on && !g_net_init) { g_net_init = 1; g_net_lx = mx; g_net_ly = my; g_net_pend = 0; }
    u8 *c = (u8 *)g_player_char; if (!c || !readable(c, 0x800)) c = 0; if (c != g_net_pc) { g_net_pc = c; g_net_pend = 0; if (c) g_view_pitch = *(float *)(c + 0x5F4); }
    extern float g_pose_t; g_pose_t = 0;
    if (on) { s32 dx = mx - g_net_lx, dy = my - g_net_ly; g_net_lx = mx; g_net_ly = my; f |= 1; g_aiming = view_key(0x02);
        float k = (float)g_sens[scoped() ? 2 : g_aiming ? 1 : 0] * 0.00006f; { extern u32 g_sprint_pct; if (g_sprinting && g_sprint_pct) k *= (float)g_sprint_pct * 0.01f; }
        if (c && lock_mode()) { f |= 8; g_view_pitch = *(float *)(c + 0x5F4); g_net_pend = 0; }
        else { g_net_pend += (float)(dx * g_yaw_sign) * k; if (g_net_pend > 3.0f) g_net_pend = 3.0f; if (g_net_pend < -3.0f) g_net_pend = -3.0f;
            g_view_pitch += (float)(-dy * g_pitch_sign) * k; if (g_view_pitch > 1.047f) g_view_pitch = 1.047f; if (g_view_pitch < -1.047f) g_view_pitch = -1.047f; }
        float st = g_net_pend; if (st > 1.5f) st = 1.5f; if (st < -1.5f) st = -1.5f; s32 y = (s32)(st * 20000.0f); g_net_pend -= (float)y / 20000.0f;   /* the rest waits for the next step */
        *(s16 *)(rec + 0xA) = (s16)y; *(s16 *)(rec + 0xC) = (s16)(s32)(g_view_pitch * 20000.0f);
        if (g_aiming) f |= 4; if (x_held()) f |= 0x10; }
    if (g_sprinting) f |= 2;
    *(u16 *)(rec + 0xE) = (u16)f; *(u16 *)(rec + 0x12) = NET_MARK; }
void net_rec(u8 *dev, u8 *rec) {   /* every PC, every player: the record of the step that is about to run */
    u32 n = *(u32 *)(dev + 0xC0); if (n < 1 || n > 8) return; NetP *p = &g_np[n]; int ok = *(u16 *)(rec + 0x12) == NET_MARK;
    p->step = g_step(); p->flags = ok ? *(u16 *)(rec + 0xE) : 0; p->yaw = ok ? *(s16 *)(rec + 0xA) : 0; p->pitch = ok ? *(s16 *)(rec + 0xC) : 0;
    u32 h = 2166136261u; for (int i = 0; i < 36; i++) h = (h ^ rec[i]) * 16777619u; p->hash = h; }
void net_apply(u8 *pl, u8 *c) {   /* in CharacterType_HandlePlayerInput: only the record, the character and the fixed step length are used */
    if ((u32)pl < 0x10000) return; u32 n = *(u32 *)(pl + 0x18); if (n < 1 || n > 8) return; NetP *p = &g_np[n];
    for (int k = 1; k < 9; k++) if (g_np[k].c == c) g_np[k].c = 0; p->c = c;
    if (p->step != g_step() || !(p->flags & 1) || (p->flags & 8)) return;
    float dt = *(float *)0x469B4C; if (!(dt > 0.001f)) return;
    if (p->yaw && !*(u32 *)(c + 0x604) && !*(u32 *)(c + 0x638)) { float st = (float)p->yaw / 20000.0f, ts = *(float *)(c + 0x7EC); if (ts < 0.001f) ts = 1.0f; *(float *)(c + 0x5F8) = st / (ts * dt);
        u8 *ty = *(u8 **)(c + 0xC); float tr = (u32)ty > 0x10000 ? *(float *)(ty + 0x2D0) : 1.57f; if (tr < 0.01f) tr = 1.57f; *(float *)(c + 0x600) = st / (tr * dt); }
    float a = (float)p->pitch / 20000.0f; if (a != *(float *)(c + 0x5F4)) { ((float (__stdcall *)(void *, float))0x11E7C0)(c, a); __asm__ volatile("fstp %%st(0)" ::: "memory"); } }

/* ---- what each step looked like, for comparing two PCs' logs ---- */
#define SYNC_N 900
typedef struct { u32 n, hash, ck, x[3], yaw, hp; } SyncC; typedef struct { u32 step, seed; SyncC c[4]; } SyncS;
static SyncS g_sy[SYNC_N]; static u32 g_sy_i, g_sync_state, g_sync_checks;
static void hx(u32 v) { hex(v); out(" "); }
static void sync_dump(void) { out("  [sync] the last steps: step seed | player input checksum x y z facing health (raw bits)\r\n");
    for (u32 k = 0; k < SYNC_N; k++) { SyncS *s = &g_sy[(g_sy_i + k) % SYNC_N]; if (!s->step) continue; out("  [step] "); dec(s->step); out(" "); hx(s->seed);
        for (int j = 0; j < 4; j++) if (s->c[j].n) { SyncC *q = &s->c[j]; out("| "); dec(q->n); out(" "); hx(q->hash); hx(q->ck); hx(q->x[0]); hx(q->x[1]); hx(q->x[2]); hx(q->yaw); hx(q->hp); }
        out("\r\n"); s->step = 0; } }
static u8 *sync_char(u32 n) { u8 *w = *(u8 **)0x469AB4; if (!*(u32 *)0x469AAC || (u32)w < 0x10000) return 0; u8 *o = ((u8 *(__thiscall *)(void *, u32))(*(u32 **)w)[8 / 4])(w, n); return o ? *(u8 **)(o + 0x10) : 0; }
void step_begin(u8 *net) {   /* the start of every game step */
    u32 st = *(u32 *)(net + 0x1C);
    if (st != g_sync_state) { out("  [sync] network state "); dec(g_sync_state); out(" -> "); dec(st); out(" at step "); dec(g_step()); out("\r\n");
        if (g_sync_state == 5) sync_dump(); g_sync_state = st; if (st != 5) { for (int n = 0; n < 9; n++) { g_np[n].c = 0; g_np[n].flags = 0; g_np[n].step = 0; } g_net_init = 0; g_net_pc = 0; } }
    g_online = st != 0 || g_nettest; if (g_online) { extern float g_pose_t; g_pose_t = 0; g_forced = 0; }
    if (st != 5 && !(g_nettest && g_player_char)) return;
    SyncS *s = &g_sy[g_sy_i]; g_sy_i = (g_sy_i + 1) % SYNC_N; s->step = g_step(); s->seed = *(u32 *)0x46CFD8; int j = 0; for (int q = 0; q < 4; q++) s->c[q].n = 0;
    for (u32 n = 1; n < 8 && j < 4; n++) { u8 *c = sync_char(n); if (!c) continue; SyncC *q = &s->c[j++]; float *x = char_xf(c);
        q->n = n; q->hash = g_np[n].hash; q->ck = ((u32 (__thiscall *)(void *))(*(u32 **)c)[0x84 / 4])(c);
        for (int k = 0; k < 3; k++) q->x[k] = *(u32 *)&x[9 + k]; q->yaw = *(u32 *)(c + 0x5BC); q->hp = *(u32 *)(c + 0x54); }
    if (g_nettest && st != 5) { static u32 n; if (++n == 600) sync_dump(); return; }
    if (*(u32 *)(net + 0x2E1C) == g_step()) { g_sync_checks++; out("  [sync] check "); dec(g_sync_checks); out(" at step "); dec(g_step()); out(": seed "); hx(s->seed); for (int q = 0; q < j; q++) { out("player "); dec(s->c[q].n); out(" "); hx(s->c[q].ck); } out("\r\n"); } }
void sync_bad(u8 *net) { out("  [sync] OUT OF SYNC at step "); dec(*(u32 *)(net + 0x5738)); out(": the host ends the match. Reports (in use, seed, count, checksum):");
    for (int i = 0; i < 4; i++) { u32 *r = (u32 *)(net + 0x563C + 0x18 * i); out(" | "); hx(r[0]); hx(r[1]); hx(r[2]); } out("\r\n"); }
__attribute__((naked)) static void step_stub(void) { __asm__ volatile("pushal\n\t pushl %esi\n\t call _step_begin\n\t addl $4, %esp\n\t popal\n\t pushl $0x1EE700\n\t ret"); }
__attribute__((naked)) static void bad_stub(void) { __asm__ volatile("pushal\n\t pushl %esi\n\t call _sync_bad\n\t addl $4, %esp\n\t popal\n\t pushl $0x2E8C40\n\t ret"); }
__attribute__((naked)) static void rec_stub(void) { __asm__ volatile("pushal\n\t pushl %edx\n\t pushl %ecx\n\t call _net_rec\n\t addl $8, %esp\n\t popal\n\t pushl $0x1F2CF0\n\t ret"); }
void off_rec(u8 *dev, u8 *rec) { if (!g_nettest) return; u8 *b = *(u8 **)(dev + 0xC4); net_fill(b ? *(u32 *)(b + 0xBC) : 4, rec); net_rec(dev, rec); }
__attribute__((naked)) static void off_stub(void) { __asm__ volatile("pushal\n\t pushl %edx\n\t pushl %ecx\n\t call _off_rec\n\t addl $8, %esp\n\t popal\n\t pushl $0x1F2CF0\n\t ret"); }
__attribute__((naked)) static void fill_stub(void) { __asm__ volatile(   /* 0x1EDD1A: mov esi, [esp+0xC]; imul ecx, ecx, 0x2C */
    "movl 0xc(%esp), %esi\n\t pushal\n\t pushl %esi\n\t pushl %ecx\n\t call _net_fill\n\t addl $8, %esp\n\t popal\n\t imull $0x2c, %ecx, %ecx\n\t pushl $0x1EDD21\n\t ret"); }
static int hook_call(u32 at, u32 to, void *fn) { u8 *p = (u8 *)at; if (p[0] != 0xE8 || (u32)(p + 5) + *(s32 *)(p + 1) != to) return 0; *(s32 *)(p + 1) = (s32)((u32)fn - (at + 5)); return 1; }

/* ---- the same square roots and reciprocals on every CPU ---- */
#include "rstab.h"
static u32 rs_patch(void) {   /* each instruction becomes a jump to: the exact operation, the next instruction if it was moved, a jump back */
    IMP void *WINAPI VirtualAlloc(void *, u32, DWORD, DWORD); static const u32 one[8] __attribute__((aligned(16))) = {0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000};
    u32 cnt = sizeof g_rs / sizeof g_rs[0], ok = 0; u8 *t = VirtualAlloc(0, cnt * 64, 0x3000, 0x40); if (!t) return 0;
    for (u32 i = 0; i < cnt; i++) { u8 *p = (u8 *)g_rs[i].a; u32 n = g_rs[i].n, x = g_rs[i].x, ss = p[0] == 0xF3; u8 *o = p + ss;
        if (o[0] != 0x0F || (o[1] != 0x52 && o[1] != 0x53) || n + x < 5) continue;
        u8 *q = t, mr = o[2]; u32 d = (mr >> 3) & 7, src = mr >= 0xC0 ? mr & 7u : 8u, v = 0; while (v == d || v == src) v++;   /* v: a register to borrow */
        if (o[1] == 0x52) { for (u32 k = 0; k < n; k++) *q++ = p[k]; q[(s32)(ss + 1) - (s32)n] = 0x51; }   /* d = sqrt(source) */
        *q++ = 0x0F; *q++ = 0x11; *q++ = (u8)(0x44 | v << 3); *q++ = 0x24; *q++ = 0xC0;                     /* movups [esp-64], v */
        if (ss) *q++ = 0xF3; *q++ = 0x0F; *q++ = 0x10; *q++ = (u8)(5 | v << 3); *(u32 *)q = (u32)one; q += 4;   /* v = 1 */
        if (o[1] == 0x52) { if (ss) *q++ = 0xF3; *q++ = 0x0F; *q++ = 0x5E; *q++ = (u8)(0xC0 | v << 3 | d); }   /* v /= d */
        else { for (u32 k = 0; k < n; k++) *q++ = p[k]; u8 *e = q - n + ss; e[1] = 0x5E; e[2] = (u8)((mr & 0xC7) | v << 3); }   /* v /= source */
        if (ss) *q++ = 0xF3; *q++ = 0x0F; *q++ = 0x10; *q++ = (u8)(0xC0 | d << 3 | v);                         /* d = v (the upper parts stay for ss) */
        *q++ = 0x0F; *q++ = 0x10; *q++ = (u8)(0x44 | v << 3); *q++ = 0x24; *q++ = 0xC0;                     /* v back */
        for (u32 k = 0; k < x; k++) *q++ = p[n + k];
        *q++ = 0xE9; *(s32 *)q = (s32)(p + n + x - (q + 4)); q += 4;
        p[0] = 0xE9; *(s32 *)(p + 1) = (s32)(t - (p + 5)); for (u32 k = 5; k < n + x; k++) p[k] = 0x90; t += 64; ok++; }
    return ok; }
static void cpu_log(void) {   /* the CPU, and a fingerprint of its sine / cosine / arc tangent (stored as float, as the game does): must be the same on both PCs */
    u32 r[13] = {0}; for (u32 k = 0; k < 3; k++) { u32 a = 0x80000002 + k, b, c, d; __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d)); r[k * 4] = a; r[k * 4 + 1] = b; r[k * 4 + 2] = c; r[k * 4 + 3] = d; }
    out("CPU: "); out((char *)r); u32 h = 2166136261u; float v = -10.0f;
    for (u32 i = 0; i < 20000; i++, v += 0.001f) { float s, c, t; __asm__("fsin" : "=t"(s) : "0"(v)); __asm__("fcos" : "=t"(c) : "0"(v)); __asm__("fpatan" : "=t"(t) : "0"(c), "u"(v) : "st(1)"); volatile float f[3] = {s, c, t}; for (int k = 0; k < 3; k++) h = (h ^ *(volatile u32 *)&f[k]) * 16777619u; }
    out(", trigonometry "); hex(h); out("\r\n"); }
static void net_patch(void) {
    cpu_log();
    if (fattr_cached("norsqrt.txt") == 0xFFFFFFFF) { out("Exact square roots: "); dec(rs_patch()); out(" of "); dec(sizeof g_rs / sizeof g_rs[0]); out("\r\n"); }
    u32 n = hook_call(0x68FD6, 0x1EE700, step_stub) + hook_call(0x1F0C90, 0x1F2CF0, rec_stub) + hook_call(0x1EE88F, 0x2E8C40, bad_stub);
    g_nettest = fattr_cached("nettest.txt") != 0xFFFFFFFF; if (g_nettest && hook_call(0x1F0C3F, 0x1F2CF0, off_stub)) out("Online play test in missions (nettest.txt)\r\n");
    u8 *p = (u8 *)0x1EDD1A; static const u8 e[7] = {0x8B, 0x74, 0x24, 0x0C, 0x6B, 0xC9, 0x2C}; int ok = 1; for (int k = 0; k < 7; k++) if (p[k] != e[k]) ok = 0;
    if (ok) { p[0] = 0xE9; *(s32 *)(p + 1) = (s32)((u32)fill_stub - (0x1EDD1A + 5)); p[5] = p[6] = 0x90; n++; }
    out("Online play in step: "); dec(n); out(" of 4 hooks\r\n"); }
