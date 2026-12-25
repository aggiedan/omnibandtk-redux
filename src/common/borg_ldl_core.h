/*
 * File: borg_ldl_core.h
 * Purpose: Shared modular LDLBorg core included by variant borg_*.c adapters.
 *
 * Each variant defines only its variant-specific BORG_* adapter macros and
 * BORG_VARIANT_LABEL before #include "borg_ldl_core.h".
 */

#include "angband.h"

#ifdef BORG_TK
#include "tnb.h"
#endif

#include <time.h>

#ifdef ALLOW_BORG

#include "borg_probe.h"

ANG_EXTERN char (*inkey_hack)(int flush_first);

#ifdef PLATFORM_WIN
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

#ifndef BORG_VARIANT_LABEL
#define BORG_VARIANT_LABEL "OmnibandTk"
#endif

#ifndef BORG_ACTION_KEYS
#define BORG_ACTION_KEYS ""
#endif

/* --- Variant API Adapter Defaults --- */
#ifndef BORG_PY
#define BORG_PY          ((int)p_ptr->py)
#endif
#ifndef BORG_PX
#define BORG_PX          ((int)p_ptr->px)
#endif
#ifndef BORG_DEPTH
#define BORG_DEPTH       ((int)p_ptr->depth)
#endif
#ifndef BORG_MIN_Y
#define BORG_MIN_Y       0
#endif
#ifndef BORG_MAX_Y
#define BORG_MAX_Y       DUNGEON_HGT
#endif
#ifndef BORG_MIN_X
#define BORG_MIN_X       0
#endif
#ifndef BORG_MAX_X
#define BORG_MAX_X       DUNGEON_WID
#endif
#ifndef BORG_FEAT
#define BORG_FEAT(y,x)   (cave_feat[(y)][(x)])
#endif
#ifndef BORG_MIDX
#define BORG_MIDX(y,x)   (cave_m_idx[(y)][(x)])
#endif
#ifndef BORG_OIDX
#define BORG_OIDX(y,x)   (cave_o_idx[(y)][(x)])
#endif
#ifndef BORG_IS_DEAD
#define BORG_IS_DEAD     (p_ptr->is_dead)
#endif
#ifndef BORG_DIED_FROM
#define BORG_DIED_FROM   (p_ptr->died_from)
#endif
#ifndef BORG_PLAYER_NAME
#define BORG_PLAYER_NAME (op_ptr->full_name)
#endif
#ifndef BORG_RACE_NAME
#define BORG_RACE_NAME   (rp_ptr ? (p_name + rp_ptr->name) : "Unknown")
#endif
#ifndef BORG_CLASS_NAME
#define BORG_CLASS_NAME  (cp_ptr ? cp_ptr->title : "Unknown")
#endif
#ifndef BORG_CLEVEL
#define BORG_CLEVEL      ((int)p_ptr->lev)
#endif
#ifndef BORG_MAX_LEV
#define BORG_MAX_LEV     ((int)p_ptr->max_lev)
#endif
#ifndef BORG_MAX_DEPTH
#define BORG_MAX_DEPTH   ((int)p_ptr->max_depth)
#endif
#ifndef BORG_MAX_EXP
#define BORG_MAX_EXP     ((long)p_ptr->max_exp)
#endif
#ifndef BORG_M_MAX
#define BORG_M_MAX       m_max
#endif
#ifndef BORG_MON_SLEEP
#define BORG_MON_SLEEP(m) ((m)->csleep)
#endif
#ifndef BORG_MSG_VERSION
#define BORG_MSG_VERSION(fmt, arg) msg_format((fmt), (arg))
#endif

#ifndef BORG_KEY_BUF_SIZE
#define BORG_KEY_BUF_SIZE 512
#endif

static char key_buf[BORG_KEY_BUF_SIZE];
static int key_head = 0;
static int key_tail = 0;

static bool borg_active = FALSE;
static bool borg_initialized = FALSE;
static byte borg_delay_factor = 0;
static FILE *borg_log_fp = NULL;
static cptr BORG_DIR_ROOT = NULL;
static cptr BORG_DIR_DATA = NULL;

/* Automated test-loop state */
static bool borg_auto_mode = FALSE;
static int borg_auto_seconds = 0;
static time_t borg_auto_start_time = 0;
static time_t borg_auto_end_time = 0;
static s32b borg_auto_start_turn = 0;
static long borg_auto_start_score = 0;
static char borg_auto_summary_path[1024] = "";

/* Exploration & anti-stuck state */
static s16b borg_last_depth = -1;
static s32b borg_level_enter_turn = 0;
static s16b borg_last_y = -1;
static s16b borg_last_x = -1;
static s16b borg_prev2_y = -1;
static s16b borg_prev2_x = -1;
static int borg_same_pos_count = 0;
static int borg_osc_count = 0;
static int borg_last_dir = 5;
static bool borg_bailout_stairs = FALSE;
static byte borg_visited[256][256];

/* Tunable borg.prf parameters */
static int cfg_heal_hp_pct = 75;
static int cfg_escape_hp_pct = 30;
static int cfg_retreat_hp_pct = 55;
static int cfg_rest_hp_pct = 85;
static int cfg_rest_sp_pct = 70;
static int cfg_food_eat_threshold = 4500;
static int cfg_dive_min_turns = 2000;
static int cfg_max_dive_depth = 15;
static int cfg_monster_chase_range = 14;
static int cfg_item_chase_range = 10;

static bool cfg_plays_risky = FALSE;
static bool cfg_fight_sleeping = TRUE;
static bool cfg_open_doors = TRUE;
static bool cfg_pickup_loot = TRUE;

static const int dir_dy[10] = { 0,  1,  1,  1,  0,  0,  0, -1, -1, -1 };
static const int dir_dx[10] = { 0, -1,  0,  1, -1,  0,  1, -1,  0,  1 };
static const char dir_key[10] = { '5', '1', '2', '3', '4', '5', '6', '7', '8', '9' };

/* --- Keypress & Logging Helpers --- */

static void borg_note(cptr msg)
{
    if (borg_log_fp && msg)
    {
        fprintf(borg_log_fp, "%s\n", msg);
    }
}

static void borg_flush_keys(void)
{
    key_head = 0;
    key_tail = 0;
}

static void borg_keypress(char k)
{
    int next = (key_head + 1) % BORG_KEY_BUF_SIZE;
    if (next == key_tail) return;
    key_buf[key_head] = k;
    key_head = next;
}

static char borg_pop_key(void)
{
    char k;
    if (key_head == key_tail) return 0;
    k = key_buf[key_tail];
    key_tail = (key_tail + 1) % BORG_KEY_BUF_SIZE;
    return k;
}

static bool borg_in_bounds(int y, int x)
{
    return (y > BORG_MIN_Y && y < BORG_MAX_Y - 1 && x > BORG_MIN_X && x < BORG_MAX_X - 1);
}

static bool borg_feat_passable(int feat)
{
    if (feat == FEAT_FLOOR || feat == FEAT_OPEN || feat == FEAT_BROKEN ||
        feat == FEAT_LESS || feat == FEAT_MORE) return TRUE;
#ifdef FEAT_GRASS
    if (feat == FEAT_GRASS) return TRUE;
#endif
#ifdef FEAT_TREES
    if (feat == FEAT_TREES) return TRUE;
#endif
    return FALSE;
}

static bool borg_feat_closed_door(int feat)
{
#ifdef FEAT_DOOR_HEAD
    if (feat >= FEAT_DOOR_HEAD && feat <= FEAT_DOOR_TAIL) return TRUE;
#endif
    return FALSE;
}

static bool borg_grid_walkable(int y, int x)
{
    int feat;
    if (!borg_in_bounds(y, x)) return FALSE;
    feat = BORG_FEAT(y, x);
    if (borg_feat_passable(feat)) return TRUE;
    if (cfg_open_doors && borg_feat_closed_door(feat)) return TRUE;
    return FALSE;
}

static void borg_mark_visited(int cy, int cx)
{
    int dy, dx;
    for (dy = -2; dy <= 2; dy++)
    {
        for (dx = -2; dx <= 2; dx++)
        {
            int ny = cy + dy;
            int nx = cx + dx;
            if (ny >= 0 && ny < 256 && nx >= 0 && nx < 256)
                borg_visited[ny][nx] = 1;
        }
    }
}

/* --- Config Parser (borg.prf) --- */

static bool parse_bool_val(const char *val)
{
    while (*val == ' ' || *val == '\t') val++;
    return (*val == 'T' || *val == 't' || *val == '1');
}

static void borg_load_prf(void)
{
    char path[1024];
    char buf[512];
    FILE *fp;

    if (!BORG_DIR_ROOT) return;
    path_build(path, sizeof(path), BORG_DIR_ROOT, "borg.prf");
    fp = my_fopen(path, "r");
    if (!fp) return;

    while (my_fgets(fp, buf, sizeof(buf) - 1) == 0)
    {
        char *eq;
        if (!buf[0] || buf[0] == '#') continue;
        eq = strchr(buf, '=');
        if (!eq) continue;
        *eq = '\0';
        {
            char *key = buf;
            char *val = eq + 1;
            char *end = eq - 1;
            while (*key == ' ' || *key == '\t') key++;
            while (end >= key && (*end == ' ' || *end == '\t')) *end-- = '\0';
            while (*val == ' ' || *val == '\t') val++;

            if (strcmp(key, "heal_hp_pct") == 0) cfg_heal_hp_pct = atoi(val);
            else if (strcmp(key, "escape_hp_pct") == 0) cfg_escape_hp_pct = atoi(val);
            else if (strcmp(key, "retreat_hp_pct") == 0) cfg_retreat_hp_pct = atoi(val);
            else if (strcmp(key, "rest_hp_pct") == 0) cfg_rest_hp_pct = atoi(val);
            else if (strcmp(key, "rest_sp_pct") == 0) cfg_rest_sp_pct = atoi(val);
            else if (strcmp(key, "food_eat_threshold") == 0) cfg_food_eat_threshold = atoi(val);
            else if (strcmp(key, "dive_min_turns") == 0) cfg_dive_min_turns = atoi(val);
            else if (strcmp(key, "max_dive_depth") == 0) cfg_max_dive_depth = atoi(val);
            else if (strcmp(key, "monster_chase_range") == 0) cfg_monster_chase_range = atoi(val);
            else if (strcmp(key, "item_chase_range") == 0) cfg_item_chase_range = atoi(val);
            else if (strcmp(key, "borg_plays_risky") == 0) cfg_plays_risky = parse_bool_val(val);
            else if (strcmp(key, "borg_fight_sleeping") == 0) cfg_fight_sleeping = parse_bool_val(val);
            else if (strcmp(key, "borg_open_doors") == 0) cfg_open_doors = parse_bool_val(val);
            else if (strcmp(key, "borg_pickup_loot") == 0) cfg_pickup_loot = parse_bool_val(val);
        }
    }
    my_fclose(fp);
}

/* --- Empirical Power Prober Callbacks --- */

static int ldl_probe_read_line(int row, char *buf, int len)
{
    int col;
    byte a;
    char c;
    if (!buf || len <= 1) return 0;
    for (col = 0; col < len - 1 && col < 80; col++)
    {
        if (Term_what(col, row, &a, &c) != 0) c = ' ';
        buf[col] = (c >= 32 && c < 127) ? c : ' ';
    }
    buf[col] = '\0';
    return col;
}

static void ldl_probe_get_state(borg_probe_state_snap *out)
{
    int i, best_d = 999;
    int py0 = BORG_PY, px0 = BORG_PX;
    memset(out, 0, sizeof(*out));
    out->hp = (int)p_ptr->chp;
    out->sp = (int)p_ptr->csp;
    out->clevel = BORG_CLEVEL;
    out->depth = (int)BORG_DEPTH;
    out->y = py0;
    out->x = px0;
    out->turns = (long)turn;
    out->dead = BORG_IS_DEAD ? 1 : 0;
    out->nearest_mon_dir = 5;
    if (BORG_RACE_NAME) strncpy(out->race, BORG_RACE_NAME, sizeof(out->race) - 1);
    if (BORG_CLASS_NAME) strncpy(out->pclass, BORG_CLASS_NAME, sizeof(out->pclass) - 1);

    for (i = 1; i < BORG_M_MAX; i++)
    {
        monster_type *m_ptr = &m_list[i];
        int dy, dx, d;
        if (!m_ptr->r_idx || !m_ptr->ml) continue;
        dy = (int)m_ptr->fy - py0;
        dx = (int)m_ptr->fx - px0;
        d = (abs(dy) > abs(dx)) ? abs(dy) : abs(dx);
        if (d < best_d)
        {
            best_d = d;
            out->nearest_mon_hp = (int)m_ptr->hp;
            if (dy < 0 && dx < 0) out->nearest_mon_dir = 7;
            else if (dy < 0 && dx == 0) out->nearest_mon_dir = 8;
            else if (dy < 0 && dx > 0) out->nearest_mon_dir = 9;
            else if (dy == 0 && dx < 0) out->nearest_mon_dir = 4;
            else if (dy == 0 && dx > 0) out->nearest_mon_dir = 6;
            else if (dy > 0 && dx < 0) out->nearest_mon_dir = 1;
            else if (dy > 0 && dx == 0) out->nearest_mon_dir = 2;
            else if (dy > 0 && dx > 0) out->nearest_mon_dir = 3;
        }
    }
}

static int ldl_probe_get_msg(char *buf, int len)
{
    cptr m = message_str(0);
    if (!m || !buf || len <= 1) return 0;
    strncpy(buf, m, (size_t)(len - 1));
    buf[len - 1] = '\0';
    return (int)strlen(buf);
}

static void ldl_probe_setup(void)
{
    borg_probe_ops ops;
    ops.keypress = borg_keypress;
    ops.read_screen_line = ldl_probe_read_line;
    ops.get_state = ldl_probe_get_state;
    ops.get_last_msg = ldl_probe_get_msg;
    borg_probe_init(&ops, BORG_ACTION_KEYS);
}

/* --- Automated Summary & Ledger --- */

static long borg_current_score(void)
{
    return BORG_MAX_EXP + 100L * (long)BORG_MAX_DEPTH;
}

static void borg_auto_write_summary_and_exit(const char *reason)
{
    long score = borg_current_score();
    long reward = score - borg_auto_start_score;
    const char *ledger_path = getenv("LDLBORG_LEDGER");
    FILE *fp;

    if (!BORG_IS_DEAD && inkey_flag)
    {
        const char *env_save = getenv("LDLBORG_SAVE");
        if (env_save && env_save[0] == '1')
        {
            (void)save_player();
        }
    }

    if (borg_auto_summary_path[0])
    {
        fp = fopen(borg_auto_summary_path, "w");
        if (fp)
        {
            fprintf(fp,
                "{\"alive\":%s,\"reason\":\"%s\",\"name\":\"%s\",\"race\":\"%s\",\"class\":\"%s\","
                "\"clevel\":%d,\"dlevel\":%d,\"max_dlevel\":%d,\"exp\":%ld,\"score\":%ld,"
                "\"score_start\":%ld,\"run_reward\":%ld,\"deaths\":%d,\"turns_elapsed\":%ld,\"died_from\":\"%s\"}\n",
                BORG_IS_DEAD ? "false" : "true",
                reason ? reason : "done",
                BORG_PLAYER_NAME ? BORG_PLAYER_NAME : "Borg",
                BORG_RACE_NAME ? BORG_RACE_NAME : "Unknown",
                BORG_CLASS_NAME ? BORG_CLASS_NAME : "Unknown",
                BORG_CLEVEL, (int)BORG_DEPTH, BORG_MAX_DEPTH,
                BORG_MAX_EXP, score, borg_auto_start_score,
                (reward > 0 ? reward : 0L), BORG_IS_DEAD ? 1 : 0,
                (long)(turn - borg_auto_start_turn),
                (BORG_IS_DEAD && BORG_DIED_FROM) ? BORG_DIED_FROM : "");
            fclose(fp);
        }
    }

    if (ledger_path && ledger_path[0])
    {
        fp = fopen(ledger_path, "a");
        if (fp)
        {
            fprintf(fp,
                "{\"event\":\"%s\",\"time\":%ld,\"name\":\"%s\",\"race\":\"%s\",\"class\":\"%s\","
                "\"clevel\":%d,\"max_clevel\":%d,\"depth\":%d,\"max_depth\":%d,\"max_exp\":%ld,\"score\":%ld,\"died_from\":\"%s\"}\n",
                BORG_IS_DEAD ? "death" : "snapshot",
                (long)time(NULL),
                BORG_PLAYER_NAME ? BORG_PLAYER_NAME : "Borg",
                BORG_RACE_NAME ? BORG_RACE_NAME : "Unknown",
                BORG_CLASS_NAME ? BORG_CLASS_NAME : "Unknown",
                BORG_CLEVEL, BORG_MAX_LEV, (int)BORG_DEPTH, BORG_MAX_DEPTH,
                BORG_MAX_EXP, score,
                (BORG_IS_DEAD && BORG_DIED_FROM) ? BORG_DIED_FROM : "");
            fclose(fp);
        }
    }

    if (borg_log_fp) { fflush(borg_log_fp); my_fclose(borg_log_fp); borg_log_fp = NULL; }
    exit(0);
}

/* --- Modular Decision Stages --- */

static int borg_find_inven_item(int tval, int sval)
{
    int i;
    for (i = 0; i < INVEN_PACK; i++)
    {
        object_type *o_ptr = &inventory[i];
        if (!o_ptr->k_idx) continue;
        if (o_ptr->tval == tval && (sval < 0 || o_ptr->sval == sval))
            return i;
    }
    return -1;
}

static bool borg_check_survival(void)
{
    int hp_pct = (p_ptr->mhp > 0) ? (100 * (int)p_ptr->chp / (int)p_ptr->mhp) : 100;
    int slot;

    if (hp_pct <= cfg_escape_hp_pct)
    {
#ifdef SV_SCROLL_TELEPORT
        slot = borg_find_inven_item(TV_SCROLL, SV_SCROLL_TELEPORT);
        if (slot >= 0) { borg_keypress('r'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_SCROLL_PHASE_DOOR
        slot = borg_find_inven_item(TV_SCROLL, SV_SCROLL_PHASE_DOOR);
        if (slot >= 0) { borg_keypress('r'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_MECHANISM_TELEPORT
        slot = borg_find_inven_item(TV_MECHANISM, SV_MECHANISM_TELEPORT);
        if (slot >= 0) { borg_keypress('r'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_MECHANISM_PHASE_DOOR
        slot = borg_find_inven_item(TV_MECHANISM, SV_MECHANISM_PHASE_DOOR);
        if (slot >= 0) { borg_keypress('r'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
    }

    if (hp_pct <= cfg_heal_hp_pct)
    {
#ifdef SV_POTION_HEALING
        slot = borg_find_inven_item(TV_POTION, SV_POTION_HEALING);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_POTION_CURE_CRITICAL
        slot = borg_find_inven_item(TV_POTION, SV_POTION_CURE_CRITICAL);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_POTION_CURE_SERIOUS
        slot = borg_find_inven_item(TV_POTION, SV_POTION_CURE_SERIOUS);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_POTION_CURE_LIGHT
        slot = borg_find_inven_item(TV_POTION, SV_POTION_CURE_LIGHT);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_TONIC_HEALING
        slot = borg_find_inven_item(TV_TONIC, SV_TONIC_HEALING);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_TONIC_CURE_CRITICAL
        slot = borg_find_inven_item(TV_TONIC, SV_TONIC_CURE_CRITICAL);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_TONIC_CURE_SERIOUS
        slot = borg_find_inven_item(TV_TONIC, SV_TONIC_CURE_SERIOUS);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
#ifdef SV_TONIC_CURE_LIGHT
        slot = borg_find_inven_item(TV_TONIC, SV_TONIC_CURE_LIGHT);
        if (slot >= 0) { borg_keypress('q'); borg_keypress(index_to_label(slot)); return TRUE; }
#endif
    }

    if (p_ptr->food < cfg_food_eat_threshold)
    {
        slot = borg_find_inven_item(TV_FOOD, -1);
        if (slot >= 0) { borg_keypress('E'); borg_keypress(index_to_label(slot)); return TRUE; }
    }

    return FALSE;
}

static bool borg_check_powers(void)
{
    /* Empirical discovery prober runs first when idle powers remain */
    if (borg_probe_tick()) return TRUE;

    /* Evolution hook (D13): call borg_use_power("Name", dir) once powers.md is populated */
    return FALSE;
}

static bool borg_check_combat(void)
{
    int py0 = BORG_PY, px0 = BORG_PX;
    int hp_pct = (p_ptr->mhp > 0) ? (100 * (int)p_ptr->chp / (int)p_ptr->mhp) : 100;
    int d, best_d = 0, best_hp = 999999;

    for (d = 1; d <= 9; d++)
    {
        int ny, nx, m_idx;
        if (d == 5) continue;
        ny = py0 + dir_dy[d];
        nx = px0 + dir_dx[d];
        if (!borg_in_bounds(ny, nx)) continue;
        m_idx = BORG_MIDX(ny, nx);
        if (m_idx > 0)
        {
            monster_type *m_ptr = &m_list[m_idx];
            if (!m_ptr->r_idx) continue;
            if (!cfg_fight_sleeping && BORG_MON_SLEEP(m_ptr)) continue;
            if ((int)m_ptr->hp < best_hp)
            {
                best_hp = (int)m_ptr->hp;
                best_d = d;
            }
        }
    }

    if (best_d)
    {
        if (hp_pct < cfg_retreat_hp_pct && !cfg_plays_risky)
        {
            /* Step away from adjacent enemy if possible */
            int away = 10 - best_d;
            if (borg_grid_walkable(py0 + dir_dy[away], px0 + dir_dx[away]) &&
                BORG_MIDX(py0 + dir_dy[away], px0 + dir_dx[away]) == 0)
            {
                borg_keypress(dir_key[away]);
                return TRUE;
            }
        }
        borg_keypress(dir_key[best_d]);
        return TRUE;
    }
    return FALSE;
}

static bool borg_check_rest(void)
{
    int i;
    int hp_pct = (p_ptr->mhp > 0) ? (100 * (int)p_ptr->chp / (int)p_ptr->mhp) : 100;
    int sp_pct = (p_ptr->msp > 0) ? (100 * (int)p_ptr->csp / (int)p_ptr->msp) : 100;
    if (hp_pct >= cfg_rest_hp_pct && sp_pct >= cfg_rest_sp_pct) return FALSE;
    if (p_ptr->food < 2000) return FALSE;

    for (i = 1; i < BORG_M_MAX; i++)
    {
        if (m_list[i].r_idx && m_list[i].ml) return FALSE;
    }
    borg_keypress('R');
    borg_keypress('&');
    borg_keypress('\r');
    return TRUE;
}

static bool borg_check_pickup(void)
{
    if (!cfg_pickup_loot) return FALSE;
    if (BORG_OIDX(BORG_PY, BORG_PX) > 0)
    {
        borg_keypress('g');
        return TRUE;
    }
    return FALSE;
}

static bool borg_step_toward(int ty, int tx)
{
    int py0 = BORG_PY, px0 = BORG_PX;
    int dy = (ty > py0) ? 1 : ((ty < py0) ? -1 : 0);
    int dx = (tx > px0) ? 1 : ((tx < px0) ? -1 : 0);
    int d;
    for (d = 1; d <= 9; d++)
    {
        if (d != 5 && dir_dy[d] == dy && dir_dx[d] == dx)
        {
            int ny = py0 + dy, nx = px0 + dx;
            if (borg_grid_walkable(ny, nx))
            {
                if (borg_feat_closed_door(BORG_FEAT(ny, nx))) borg_keypress('o');
                borg_keypress(dir_key[d]);
                borg_last_dir = d;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static bool borg_check_explore(void)
{
    int py0 = BORG_PY, px0 = BORG_PX;
    int feat_here = BORG_FEAT(py0, px0);
    int i, d, y, x;
    int best_y = -1, best_x = -1, best_d = 9999;

    /* Take down stairs when ready to dive or in town */
    if (feat_here == FEAT_MORE && (BORG_DEPTH == 0 || borg_bailout_stairs ||
        (BORG_DEPTH < cfg_max_dive_depth && (turn - borg_level_enter_turn) >= cfg_dive_min_turns)))
    {
        borg_bailout_stairs = FALSE;
        borg_keypress('>');
        return TRUE;
    }

    /* Chase visible monsters */
    for (i = 1; i < BORG_M_MAX; i++)
    {
        monster_type *m_ptr = &m_list[i];
        int dist;
        if (!m_ptr->r_idx || !m_ptr->ml) continue;
        if (!cfg_fight_sleeping && BORG_MON_SLEEP(m_ptr)) continue;
        dist = abs((int)m_ptr->fy - py0) + abs((int)m_ptr->fx - px0);
        if (dist <= cfg_monster_chase_range && dist < best_d)
        {
            best_d = dist; best_y = (int)m_ptr->fy; best_x = (int)m_ptr->fx;
        }
    }
    if (best_y >= 0 && borg_step_toward(best_y, best_x)) return TRUE;

    /* Seek down stairs when in town or ready to descend */
    if (BORG_DEPTH == 0 || borg_bailout_stairs ||
        (BORG_DEPTH < cfg_max_dive_depth && (turn - borg_level_enter_turn) >= cfg_dive_min_turns))
    {
        best_d = 9999; best_y = -1;
        for (y = BORG_MIN_Y + 1; y < BORG_MAX_Y - 1; y++)
        {
            for (x = BORG_MIN_X + 1; x < BORG_MAX_X - 1; x++)
            {
                if (BORG_FEAT(y, x) == FEAT_MORE)
                {
                    int dist = abs(y - py0) + abs(x - px0);
                    if (dist < best_d) { best_d = dist; best_y = y; best_x = x; }
                }
            }
        }
        if (best_y >= 0 && borg_step_toward(best_y, best_x)) return TRUE;
    }

    /* Walk toward nearest unvisited walkable tile */
    best_d = 9999; best_y = -1;
    for (y = BORG_MIN_Y + 1; y < BORG_MAX_Y - 1; y++)
    {
        for (x = BORG_MIN_X + 1; x < BORG_MAX_X - 1; x++)
        {
            if (y < 256 && x < 256 && !borg_visited[y][x] && borg_grid_walkable(y, x))
            {
                int dist = abs(y - py0) + abs(x - px0);
                if (dist > 0 && dist < best_d) { best_d = dist; best_y = y; best_x = x; }
            }
        }
    }
    if (best_y >= 0 && borg_step_toward(best_y, best_x)) return TRUE;

    /* Fallback: step in any walkable direction */
    for (d = 1; d <= 9; d++)
    {
        int try_d = ((borg_last_dir + d) % 9) + 1;
        if (try_d == 5) continue;
        if (borg_grid_walkable(py0 + dir_dy[try_d], px0 + dir_dx[try_d]))
        {
            borg_last_dir = try_d;
            borg_keypress(dir_key[try_d]);
            return TRUE;
        }
    }
    borg_keypress('5');
    return TRUE;
}

static void borg_think(void)
{
    int py0 = BORG_PY, px0 = BORG_PX;

    if ((s16b)BORG_DEPTH != borg_last_depth)
    {
        borg_last_depth = (s16b)BORG_DEPTH;
        borg_level_enter_turn = turn;
        borg_bailout_stairs = FALSE;
        borg_osc_count = 0;
        borg_same_pos_count = 0;
        memset(borg_visited, 0, sizeof(borg_visited));
    }

    borg_mark_visited(py0, px0);

    if (py0 == borg_last_y && px0 == borg_last_x)
    {
        borg_same_pos_count++;
    }
    else
    {
        if (py0 == borg_prev2_y && px0 == borg_prev2_x) borg_osc_count++;
        else borg_osc_count = 0;
        borg_prev2_y = borg_last_y; borg_prev2_x = borg_last_x;
        borg_last_y = (s16b)py0;    borg_last_x = (s16b)px0;
        borg_same_pos_count = 0;
    }
    if (borg_osc_count >= 6 || borg_same_pos_count >= 10)
    {
        borg_osc_count = 0;
        borg_same_pos_count = 0;
        borg_bailout_stairs = TRUE;
    }

    if (borg_check_powers()) return;
    if (borg_check_survival()) return;
    if (borg_check_combat()) return;
    if (borg_check_rest()) return;
    if (borg_check_pickup()) return;
    (void)borg_check_explore();
}

/* --- Main Keypress Hook --- */

static char borg_inkey_hack(int flush_first)
{
    char ch = 0;

    if (borg_auto_mode && borg_active)
    {
        if (BORG_IS_DEAD) borg_active = FALSE;
        else if (borg_auto_end_time > 0 && time(NULL) >= borg_auto_end_time &&
                 (inkey_flag || time(NULL) >= borg_auto_end_time + 5))
            borg_active = FALSE;
    }

    if (!borg_active)
    {
        inkey_hack = NULL;
        borg_flush_keys();
        flush();
        if (borg_log_fp) fflush(borg_log_fp);
        if (borg_auto_mode) borg_auto_write_summary_and_exit(BORG_IS_DEAD ? "death" : "timer");
#ifdef BORG_TK
        angtk_eval("angband_borg", "deactivate", NULL);
        do_cmd_redraw();
#endif
        return 0;
    }

    if (!borg_auto_mode && Term_inkey(&ch, FALSE, TRUE) == 0 && ch != 0)
    {
        borg_active = FALSE;
        inkey_hack = NULL;
        borg_flush_keys();
        flush();
#ifdef BORG_TK
        angtk_eval("angband_borg", "deactivate", NULL);
        do_cmd_redraw();
#endif
        return 0;
    }

    if (borg_delay_factor > 0)
        Term_xtra(TERM_XTRA_DELAY, borg_delay_factor * borg_delay_factor * 5);

    if (flush_first) borg_flush_keys();

    ch = borg_pop_key();
    if (ch) return ch;
    if (!inkey_flag) return ' ';

    borg_think();
    ch = borg_pop_key();
    return ch ? ch : '5';
}

/* --- Command Dispatcher & DLL Exports --- */

DLLEXPORT void do_cmd_borg(void);
void do_cmd_borg(void)
{
    char cmd;
    if (!borg_initialized)
    {
        borg_load_prf();
        ldl_probe_setup();
        borg_initialized = TRUE;
    }
    if (!get_com("Borg command: ", &cmd)) return;

    switch (cmd)
    {
        case 'z':
        case 'Z':
            borg_active = TRUE;
            borg_flush_keys();
            inkey_hack = borg_inkey_hack;
            borg_auto_start_score = borg_current_score();
            if (borg_auto_seconds > 0)
            {
                borg_auto_start_time = time(NULL);
                borg_auto_end_time = borg_auto_start_time + borg_auto_seconds;
                borg_auto_start_turn = turn;
            }
#ifdef BORG_TK
            angtk_eval("angband_borg", "activate", NULL);
#endif
            break;
        case 'v':
        case 'V':
            BORG_MSG_VERSION("LDLBorg for " BORG_VARIANT_LABEL " (Version: %s)", __DATE__);
            break;
        default:
            msg_print("Borg commands: z (start), v (version).");
            break;
    }
}

static struct
{
    cptr name;
    cptr desc;
    void (*proc)(void);
    void *data;
    int detail;
} settings[] = {
    {"borg_plays_risky",    "Borg plays risky",                NULL, (void *)&cfg_plays_risky,    0},
    {"borg_fight_sleeping", "Attack sleeping monsters",        NULL, (void *)&cfg_fight_sleeping, 0},
    {"borg_open_doors",     "Open closed doors",               NULL, (void *)&cfg_open_doors,     0},
    {"borg_pickup_loot",    "Pick up useful consumables/gold", NULL, (void *)&cfg_pickup_loot,    0},
    {"delay_factor",        "Delay factor",                    NULL, (void *)&borg_delay_factor,  0},
    {NULL, NULL, NULL, NULL, 0}
};

DLLEXPORT void *Borg_GetSettings(void);
void *Borg_GetSettings(void)
{
    return settings;
}

#define TCL_OK 0
typedef struct Tcl_Interp Tcl_Interp;

DLLEXPORT int Borg_Init(Tcl_Interp *interp, char *path);
int Borg_Init(Tcl_Interp *interp, char *path)
{
    char path2[1024];
    const char *env_auto = getenv("LDLBORG_AUTO");
    const char *env_secs = getenv("LDLBORG_SECONDS");
    const char *env_log  = getenv("LDLBORG_LOG");
    const char *env_sum  = getenv("LDLBORG_SUMMARY");

    (void)interp;

    BORG_DIR_ROOT = string_make(path);
    path_build(path2, sizeof(path2), BORG_DIR_ROOT, "data");
    BORG_DIR_DATA = string_make(path2);

    if (env_auto && env_auto[0] && env_auto[0] != '0') borg_auto_mode = TRUE;
    if (env_secs && env_secs[0])
    {
        borg_auto_seconds = atoi(env_secs);
        if (borg_auto_seconds > 0) borg_auto_mode = TRUE;
    }
    if (env_log && env_log[0])
    {
        if (borg_log_fp) my_fclose(borg_log_fp);
        borg_log_fp = my_fopen(env_log, "w");
    }
    if (env_sum && env_sum[0])
    {
        strncpy(borg_auto_summary_path, env_sum, sizeof(borg_auto_summary_path) - 1);
        borg_auto_summary_path[sizeof(borg_auto_summary_path) - 1] = '\0';
    }

    borg_load_prf();
    ldl_probe_setup();
    borg_initialized = TRUE;
    return TCL_OK;
}

#endif /* ALLOW_BORG */
