/*
 * File: borg_cth.c
 * Purpose: Native LDLBorg for CthAngbandTk 4.1.0 (Phase 1: Modular Dungeon-Diver)
 *
 * Copyright (c) 2026 Dan Luera (LDLBorg for CthAngbandTk)
 *
 * Distributed under the traditional Angband Licence (see repository LICENSE.md).
 *
 * Architecture (designed for clean Phase 2 expansion):
 *   borg_think() dispatches through prioritized modular decision stages:
 *     1. borg_check_survival()  -- Healing potions, Phase/Teleport escape, food
 *     2. borg_check_combat()    -- Adjacent melee targeting / tactical retreat
 *     3. borg_check_town()      -- [Phase 2 hook] Town navigation & store shopping
 *     4. borg_check_spells()    -- [Phase 2 hook] Skill-based Arcane/Shaman casting
 *     5. borg_check_rest()      -- Safe resting to recover HP/SP
 *     6. borg_check_pickup()    -- Pick up useful items on current grid
 *     7. borg_check_explore()   -- BFS pathfinding to monsters, loot, doors, frontiers, stairs
 */

#include "angband.h"

#ifdef BORG_TK
#include "tnb.h"
#endif /* BORG_TK */

#include <time.h>

#ifdef ALLOW_BORG

#include "borg_probe.h"

#ifdef PLATFORM_WIN
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

/* Imported hook from util.c */
ANG_EXTERN char (*inkey_hack)(int flush_first);

/* Keypress ring buffer */
#define KEY_BUF_SIZE 512
static char key_buf[KEY_BUF_SIZE];
static int key_head = 0;
static int key_tail = 0;

/* Core Borg state */
static bool borg_active = FALSE;
static bool borg_initialized = FALSE;
static byte borg_delay_factor = 0;
static FILE *borg_log_fp = NULL;
static cptr BORG_DIR_ROOT = NULL;
static cptr BORG_DIR_DATA = NULL;

/* Automated test-loop state (driven by LDLBORG_* env vars) */
static bool borg_auto_mode = FALSE;
static int borg_auto_seconds = 0;
static time_t borg_auto_start_time = 0;
static time_t borg_auto_end_time = 0;
static s32b borg_auto_start_turn = 0;
static char borg_auto_summary_path[1024] = "";

/* Level tracking, exploration memory & anti-stuck state */
static s16b borg_last_depth = -1;
static s32b borg_level_enter_turn = 0;
static s16b borg_last_y = -1;
static s16b borg_last_x = -1;
static s16b borg_prev2_y = -1;
static s16b borg_prev2_x = -1;
static int borg_same_pos_count = 0;
static int borg_osc_count = 0;
static int borg_last_dir = 5;
static byte borg_visited[MAX_HGT][MAX_WID];
static byte borg_tile_fail[MAX_HGT][MAX_WID];

/* Rolling 40-turn bounding-box loop detector */
#define BORG_HIST_LEN 40
static s16b borg_hist_y[BORG_HIST_LEN];
static s16b borg_hist_x[BORG_HIST_LEN];
static int borg_hist_idx = 0;
static int borg_hist_count = 0;
static s32b borg_hist_exp = -1;
static bool borg_bailout_stairs = FALSE;

static void borg_reset_loop_history(void)
{
    borg_hist_idx = 0;
    borg_hist_count = 0;
    borg_osc_count = 0;
    borg_same_pos_count = 0;
}

static void borg_mark_visited_area(int cy, int cx)
{
    int dy, dx;
    for (dy = -2; dy <= 2; dy++)
    {
        for (dx = -2; dx <= 2; dx++)
        {
            int ny = cy + dy;
            int nx = cx + dx;
            if (ny >= 0 && ny < cur_hgt && nx >= 0 && nx < cur_wid)
            {
                borg_visited[ny][nx] = 1;
            }
        }
    }
}

/* Tunable settings (loaded from borg.prf & exposed to Options -> Borg) */
static int cfg_heal_hp_pct = 80;
static int cfg_escape_hp_pct = 30;
static int cfg_retreat_hp_pct = 60;
static int cfg_rest_hp_pct = 85;
static int cfg_rest_sp_pct = 70;
static int cfg_max_monster_hp_pct = 150;
static int cfg_avoid_uniques_below_hp = 50;
static int cfg_food_eat_threshold = 5000;
static int cfg_dive_min_turns = 2500;
static int cfg_max_dive_depth = 10;
static int cfg_hp_per_depth = 15;
static int cfg_target_heal_potions = 4;
static int cfg_target_escape_scrolls = 2;
static int cfg_monster_chase_range = 14;
static int cfg_item_chase_range = 10;

/* Per-town-visit shopping state (prevents infinite shop loops) */
static int borg_shop_attempts = 0;
static int borg_shop_target_y = -1;
static int borg_shop_target_x = -1;
static bool borg_flee_to_stairs = FALSE;

static bool cfg_plays_risky = FALSE;
static bool cfg_fight_sleeping = TRUE;
static bool cfg_open_doors = TRUE;
static bool cfg_pickup_loot = TRUE;
static bool cfg_auto_equip = TRUE;

/* Direction tables (keypad 1..9) */
static const int dir_dy[10] = { 0,  1,  1,  1,  0,  0,  0, -1, -1, -1 };
static const int dir_dx[10] = { 0, -1,  0,  1, -1,  0,  1, -1,  0,  1 };
static const char dir_key[10] = { '5', '1', '2', '3', '4', '5', '6', '7', '8', '9' };

/* --- Logging & Keypress Helpers --- */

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
    int next = (key_head + 1) % KEY_BUF_SIZE;
    if (next == key_tail) return;
    key_buf[key_head] = k;
    key_head = next;
}

static void borg_keypresses(cptr s)
{
    while (*s)
    {
        borg_keypress(*s++);
    }
}

static char borg_pop_key(void)
{
    char k;
    if (key_head == key_tail) return 0;
    k = key_buf[key_tail];
    key_tail = (key_tail + 1) % KEY_BUF_SIZE;
    return k;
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

        /* Trim key */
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
            else if (strcmp(key, "max_monster_hp_pct") == 0) cfg_max_monster_hp_pct = atoi(val);
            else if (strcmp(key, "avoid_uniques_below_hp") == 0) cfg_avoid_uniques_below_hp = atoi(val);
            else if (strcmp(key, "food_eat_threshold") == 0) cfg_food_eat_threshold = atoi(val);
            else if (strcmp(key, "dive_min_turns") == 0) cfg_dive_min_turns = atoi(val);
            else if (strcmp(key, "max_dive_depth") == 0) cfg_max_dive_depth = atoi(val);
            else if (strcmp(key, "hp_per_depth") == 0) cfg_hp_per_depth = atoi(val);
            else if (strcmp(key, "target_heal_potions") == 0) cfg_target_heal_potions = atoi(val);
            else if (strcmp(key, "target_escape_scrolls") == 0) cfg_target_escape_scrolls = atoi(val);
            else if (strcmp(key, "monster_chase_range") == 0) cfg_monster_chase_range = atoi(val);
            else if (strcmp(key, "item_chase_range") == 0) cfg_item_chase_range = atoi(val);
            else if (strcmp(key, "borg_plays_risky") == 0) cfg_plays_risky = parse_bool_val(val);
            else if (strcmp(key, "borg_fight_sleeping") == 0) cfg_fight_sleeping = parse_bool_val(val);
            else if (strcmp(key, "borg_open_doors") == 0) cfg_open_doors = parse_bool_val(val);
            else if (strcmp(key, "borg_pickup_loot") == 0) cfg_pickup_loot = parse_bool_val(val);
            else if (strcmp(key, "borg_auto_equip") == 0) cfg_auto_equip = parse_bool_val(val);
        }
    }

    my_fclose(fp);
}

/* --- Automated Test Summary & Exit --- */

static void borg_auto_write_summary_and_exit(const char *reason)
{
    if (!death && inkey_flag)
    {
        const char *env_save = getenv("LDLBORG_SAVE");
        if (env_save && env_save[0] && env_save[0] != '0')
        {
            char saved_died[80];
            strncpy(saved_died, died_from, sizeof(saved_died) - 1);
            saved_died[sizeof(saved_died) - 1] = '\0';
            strcpy(died_from, "(saved)");
            if (save_player())
            {
                borg_note("# Auto-test saved character progress.");
            }
            strncpy(died_from, saved_died, sizeof(died_from) - 1);
        }
    }

    if (borg_log_fp)
    {
        fflush(borg_log_fp);
        my_fclose(borg_log_fp);
        borg_log_fp = NULL;
    }

    if (borg_auto_summary_path[0])
    {
        FILE *sf = my_fopen(borg_auto_summary_path, "w");
        if (sf)
        {
            long elapsed = borg_auto_start_time ? (long)(time(NULL) - borg_auto_start_time) : 0;
            int max_dlv = (cur_dungeon < MAX_CAVES) ? (int)p_ptr->max_dlv[cur_dungeon] : (int)dun_level;
            fprintf(sf, "{\n");
            fprintf(sf, "  \"borg\": \"ldl410\",\n");
            fprintf(sf, "  \"stop_reason\": \"%s\",\n", reason ? reason : "unknown");
            fprintf(sf, "  \"elapsed_seconds\": %ld,\n", elapsed);
            fprintf(sf, "  \"turns_start\": %ld,\n", (long)borg_auto_start_turn);
            fprintf(sf, "  \"turns_end\": %ld,\n", (long)turn);
            fprintf(sf, "  \"turns_elapsed\": %ld,\n", (long)(turn - borg_auto_start_turn));
            fprintf(sf, "  \"name\": \"%s\",\n", player_name);
            fprintf(sf, "  \"race\": \"%s\",\n", rp_ptr ? rp_ptr->title : "Unknown");
            fprintf(sf, "  \"class\": \"%s\",\n", cp_ptr ? cp_ptr->title : "Unknown");
            fprintf(sf, "  \"clevel\": %d,\n", 1);
            fprintf(sf, "  \"dlevel\": %d,\n", (int)dun_level);
            fprintf(sf, "  \"max_dlevel\": %d,\n", max_dlv);
            fprintf(sf, "  \"hp\": %d,\n", (int)p_ptr->chp);
            fprintf(sf, "  \"max_hp\": %d,\n", (int)p_ptr->mhp);
            fprintf(sf, "  \"gold\": %ld,\n", (long)p_ptr->au);
            fprintf(sf, "  \"exp\": %ld,\n", (long)p_ptr->exp);
            fprintf(sf, "  \"y\": %d,\n", (int)py);
            fprintf(sf, "  \"x\": %d,\n", (int)px);
            fprintf(sf, "  \"alive\": %s,\n", death ? "false" : "true");
            fprintf(sf, "  \"died_from\": \"%s\"\n", died_from);
            fprintf(sf, "}\n");
            fflush(sf);
            my_fclose(sf);
        }
    }

    exit(0);
}

/* --- Grid & Inventory Helpers --- */

static bool grid_in_bounds(int y, int x)
{
    return (y >= 0 && y < cur_hgt && x >= 0 && x < cur_wid);
}

static bool grid_is_closed_door(int feat)
{
    return (feat >= FEAT_DOOR_HEAD && feat <= FEAT_DOOR_TAIL);
}

static bool grid_is_passable(int y, int x)
{
    int feat;
    if (!grid_in_bounds(y, x)) return FALSE;
    feat = cave[y][x].feat;
    if (feat == FEAT_FLOOR || feat == FEAT_OPEN || feat == FEAT_BROKEN ||
        feat == FEAT_LESS || feat == FEAT_MORE || feat == FEAT_INVIS ||
        (feat >= FEAT_TRAP_HEAD && feat <= FEAT_TRAP_TAIL))
        return TRUE;
    if (cfg_open_doors && grid_is_closed_door(feat))
        return TRUE;
    return FALSE;
}

static bool monster_is_hostile(const monster_type *m_ptr)
{
    if (!m_ptr || !m_ptr->r_idx) return FALSE;
    if (m_ptr->smart & SM_ALLY) return FALSE;
    return TRUE;
}

static int monster_max_melee_dmg(const monster_race *r_ptr)
{
    int b, total = 0;
    for (b = 0; b < 4; b++)
    {
        if (!r_ptr->blow[b].method) break;
        total += (int)r_ptr->blow[b].d_dice * (int)r_ptr->blow[b].d_side;
    }
    return total;
}

static bool monster_is_too_dangerous(const monster_type *m_ptr)
{
    monster_race *r_ptr;
    int max_dmg, hp_limit, b;

    if (!m_ptr || !m_ptr->r_idx) return FALSE;
    r_ptr = &r_info[m_ptr->r_idx];

    /* Never melee paralyzers (Floating eye, Gelatinous cube, etc.) without Free Action */
    if (!p_ptr->free_act)
    {
        for (b = 0; b < 4; b++)
        {
            if (r_ptr->blow[b].effect == RBE_PARALYZE)
                return TRUE;
        }
    }

    max_dmg = monster_max_melee_dmg(r_ptr);

    /* Never trade blows with a monster that can kill us in <= 2 hits */
    if (max_dmg * 2 >= p_ptr->chp && p_ptr->chp < 40)
        return TRUE;
    if (max_dmg >= p_ptr->chp)
        return TRUE;

    /* Avoid Uniques (e.g. Fang, Grip, Wolf) while low on max HP */
    if (!cfg_plays_risky && (r_ptr->flags1 & RF1_UNIQUE) && p_ptr->mhp < cfg_avoid_uniques_below_hp)
        return TRUE;

    /* Avoid high-HP monsters relative to our max HP (unless plays_risky) */
    hp_limit = (p_ptr->mhp * cfg_max_monster_hp_pct) / 100;
    if (!cfg_plays_risky && hp_limit > 0 && m_ptr->hp > hp_limit * 1.5 && m_ptr->hp < p_ptr->mhp * 2) return TRUE;
        return TRUE;

    return FALSE;
}

static bool has_visible_dangerous_monster(void)
{
    int i;
    for (i = 1; i < m_max; i++)
    {
        monster_type *m_ptr = &m_list[i];
        if (!monster_is_hostile(m_ptr) || !m_ptr->ml) continue;
        if (m_ptr->csleep) continue;
        if (monster_is_too_dangerous(m_ptr)) return TRUE;
    }
    return FALSE;
}

static int borg_retreat_dir(void)
{
    int d, best_dir = 0, best_score = -999999;

    for (d = 1; d <= 9; d++)
    {
        int ny, nx, i, min_dist = 999, los_count = 0, score;
        if (d == 5) continue;
        ny = py + dir_dy[d];
        nx = px + dir_dx[d];
        if (!grid_is_passable(ny, nx)) continue;
        if (cave[ny][nx].m_idx > 0) continue;

        for (i = 1; i < m_max; i++)
        {
            monster_type *m_ptr = &m_list[i];
            int dy, dx, dist;
            if (!monster_is_hostile(m_ptr) || !m_ptr->ml) continue;
            dy = ny - m_ptr->fy;
            dx = nx - m_ptr->fx;
            dist = dy * dy + dx * dx;
            if (dist < min_dist) min_dist = dist;
            if (los(ny, nx, m_ptr->fy, m_ptr->fx)) los_count++;
        }

        /* Strongly prefer breaking line-of-sight (ducking around corners from archers/casters) */
        score = min_dist - (los_count * 200);

        /* Bonus for stepping onto up-stairs while fleeing */
        if (cave[ny][nx].feat == FEAT_LESS) score += 150;

        if (score > best_score)
        {
            best_score = score;
            best_dir = d;
        }
    }
    return best_dir;
}

static int item_equip_slot(const object_type *o_ptr)
{
    if (!o_ptr || !o_ptr->k_idx) return -1;
    switch (o_ptr->tval)
    {
        case TV_SWORD:
        case TV_POLEARM:
        case TV_HAFTED:
            return INVEN_WIELD;
        case TV_BOW:
            return INVEN_BOW;
        case TV_LITE:
            return INVEN_LITE;
        case TV_SOFT_ARMOR:
        case TV_HARD_ARMOR:
        case TV_DRAG_ARMOR:
            return INVEN_BODY;
        case TV_CLOAK:
            return INVEN_OUTER;
        case TV_SHIELD:
            return INVEN_ARM;
        case TV_HELM:
        case TV_CROWN:
            return INVEN_HEAD;
        case TV_GLOVES:
            return INVEN_HANDS;
        case TV_BOOTS:
            return INVEN_FEET;
        default:
            return -1;
    }
}

static int item_equip_score(const object_type *o_ptr)
{
    int score = 0;
    bool known;

    if (!o_ptr || !o_ptr->k_idx) return -1;
    if (o_ptr->ident & IDENT_CURSED) return -9999;
    known = ((o_ptr->ident & IDENT_KNOWN) != 0);

    switch (o_ptr->tval)
    {
        case TV_SWORD:
        case TV_POLEARM:
        case TV_HAFTED:
            score = ((int)o_ptr->dd * ((int)o_ptr->ds + 1) * 5);
            if (known) score += ((int)o_ptr->to_d * 10) + ((int)o_ptr->to_h * 4);
            return score;
        case TV_BOW:
            score = 100;
            if (known) score += ((int)o_ptr->to_d * 8) + ((int)o_ptr->to_h * 4);
            return score;
        case TV_LITE:
            /* Prefer fueled torches/lanterns and artifact lights */
            if (o_ptr->sval >= SV_LITE_GALADRIEL) return 50000;
            return (o_ptr->pval > 0) ? (100 + (int)o_ptr->pval) : -1;
        case TV_SOFT_ARMOR:
        case TV_HARD_ARMOR:
        case TV_DRAG_ARMOR:
        case TV_CLOAK:
        case TV_SHIELD:
        case TV_HELM:
        case TV_CROWN:
        case TV_GLOVES:
        case TV_BOOTS:
            score = (int)o_ptr->ac * 10;
            if (known) score += (int)o_ptr->to_a * 10;
            return score;
        default:
            return -1;
    }
}

static bool item_is_upgrade(const object_type *o_ptr)
{
    int slot = item_equip_slot(o_ptr);
    int new_score, cur_score;
    object_type *cur_ptr;

    if (slot < 0) return FALSE;
    new_score = item_equip_score(o_ptr);
    if (new_score <= 0) return FALSE;

    cur_ptr = &inventory[slot];
    if (!cur_ptr->k_idx) return TRUE;
    if (cur_ptr->ident & IDENT_CURSED) return FALSE;

    /* For lights, don't swap every turn as fuel ticks down; only upgrade type or replace low fuel */
    if (o_ptr->tval == TV_LITE)
    {
        if (o_ptr->sval > cur_ptr->sval) return TRUE;
        if (cur_ptr->sval < SV_LITE_GALADRIEL && cur_ptr->pval < 200 && o_ptr->pval > cur_ptr->pval)
            return TRUE;
        return FALSE;
    }

    cur_score = item_equip_score(cur_ptr);
    return (new_score > cur_score);
}

static bool item_is_wanted(const object_type *o_ptr)
{
    if (!o_ptr || !o_ptr->k_idx) return FALSE;
    if (o_ptr->tval == TV_GOLD) return TRUE;
    if (o_ptr->tval == TV_FOOD) return TRUE;
    if (o_ptr->tval == TV_POTION)
    {
        if (o_ptr->sval == SV_POTION_CURE_LIGHT ||
            o_ptr->sval == SV_POTION_CURE_SERIOUS ||
            o_ptr->sval == SV_POTION_CURE_CRITICAL ||
            o_ptr->sval == SV_POTION_HEALING)
            return TRUE;
    }
    if (o_ptr->tval == TV_SCROLL)
    {
        if (o_ptr->sval == SV_SCROLL_PHASE_DOOR ||
            o_ptr->sval == SV_SCROLL_TELEPORT ||
            o_ptr->sval == SV_SCROLL_WORD_OF_RECALL)
            return TRUE;
    }
    /* Always want light/fuel if we don't have a permanent artifact light */
    if (o_ptr->tval == TV_FLASK || (o_ptr->tval == TV_LITE && (o_ptr->pval > 0 || o_ptr->sval >= SV_LITE_GALADRIEL)))
    {
        object_type *cur_lite = &inventory[INVEN_LITE];
        if (!cur_lite->k_idx || cur_lite->sval < SV_LITE_GALADRIEL)
        {
            int i, fuel_items = 0;
            for (i = 0; i < INVEN_PACK; i++)
            {
                if (inventory[i].k_idx && (inventory[i].tval == TV_FLASK || inventory[i].tval == TV_LITE))
                    fuel_items += inventory[i].number;
            }
            if (fuel_items < 3) return TRUE;
        }
    }
    if (cfg_auto_equip && item_is_upgrade(o_ptr))
    {
        return TRUE;
    }
    return FALSE;
}

static int find_inven_item(int tval, int sval)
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

static int count_visible_hostiles(void)
{
    int i, count = 0;
    for (i = 1; i < m_max; i++)
    {
        monster_type *m_ptr = &m_list[i];
        if (!monster_is_hostile(m_ptr)) continue;
        if (!m_ptr->ml) continue;
        if (m_ptr->csleep && !cfg_fight_sleeping) continue;
        count++;
    }
    return count;
}

/* --- BFS Pathfinder --- */
/* Returns keypad direction (1..9, or 0 if no path) toward the nearest goal grid */

#define BFS_MAX_CELLS (MAX_HGT * MAX_WID)
static s16b bfs_dist[MAX_HGT][MAX_WID];
static byte bfs_first_dir[MAX_HGT][MAX_WID];
static s16b bfs_qy[BFS_MAX_CELLS];
static s16b bfs_qx[BFS_MAX_CELLS];

typedef enum {
    GOAL_HOSTILE = 1,
    GOAL_ITEM,
    GOAL_DOOR,
    GOAL_EXPLORE,
    GOAL_STAIR_DOWN,
    GOAL_STAIR_UP,
    GOAL_SHOP
} bfs_goal_t;

static bool grid_matches_goal(int y, int x, bfs_goal_t goal)
{
    cave_type *c_ptr = &cave[y][x];

    switch (goal)
    {
        case GOAL_HOSTILE:
        {
            if (c_ptr->m_idx > 0)
            {
                monster_type *m_ptr = &m_list[c_ptr->m_idx];
                if (monster_is_hostile(m_ptr) && m_ptr->ml && !monster_is_too_dangerous(m_ptr))
                {
                    if (!m_ptr->csleep || cfg_fight_sleeping)
                        return TRUE;
                }
            }
            return FALSE;
        }
        case GOAL_ITEM:
        {
            if (c_ptr->o_idx > 0 && !(y == py && x == px) && borg_tile_fail[y][x] < 3)
            {
                object_type *o_ptr = &o_list[c_ptr->o_idx];
                if (item_is_wanted(o_ptr)) return TRUE;
            }
            return FALSE;
        }
        case GOAL_DOOR:
        {
            if (borg_tile_fail[y][x] >= 6) return FALSE;
            return (grid_is_closed_door(c_ptr->feat) || c_ptr->feat == FEAT_SECRET);
        }
        case GOAL_EXPLORE:
        {
            /* Target passable grids we haven't visited yet on this level */
            return (grid_is_passable(y, x) && !borg_visited[y][x]);
        }
        case GOAL_STAIR_DOWN:
        {
            return (c_ptr->feat == FEAT_MORE);
        }
        case GOAL_STAIR_UP:
        {
            return (c_ptr->feat == FEAT_LESS);
        }
        case GOAL_SHOP:
        {
            return (y == borg_shop_target_y && x == borg_shop_target_x);
        }
    }
    return FALSE;
}

static int borg_bfs_dir(bfs_goal_t goal, int max_dist, int *out_dist)
{
    int y, x, qh = 0, qt = 0;

    for (y = 0; y < cur_hgt; y++)
    {
        for (x = 0; x < cur_wid; x++)
        {
            bfs_dist[y][x] = -1;
            bfs_first_dir[y][x] = 0;
        }
    }

    bfs_dist[py][px] = 0;
    bfs_qy[qt] = py;
    bfs_qx[qt] = px;
    qt++;

    while (qh < qt)
    {
        int cy = bfs_qy[qh];
        int cx = bfs_qx[qh];
        int cd = bfs_dist[cy][cx];
        int d;
        qh++;

        if (cd >= max_dist) continue;

        for (d = 1; d <= 9; d++)
        {
            int ny, nx, fdir;
            if (d == 5) continue;
            ny = cy + dir_dy[d];
            nx = cx + dir_dx[d];
            if (!grid_in_bounds(ny, nx)) continue;
            if (bfs_dist[ny][nx] >= 0) continue;

            fdir = (cd == 0) ? d : bfs_first_dir[cy][cx];

            if (grid_matches_goal(ny, nx, goal))
            {
                if (out_dist) *out_dist = cd + 1;
                return fdir;
            }

            if (!grid_is_passable(ny, nx)) continue;
            /* Don't walk through hostile monsters when pathing to non-combat goals */
            if (goal != GOAL_HOSTILE && cave[ny][nx].m_idx > 0 &&
                monster_is_hostile(&m_list[cave[ny][nx].m_idx]))
                continue;

            bfs_dist[ny][nx] = (s16b)(cd + 1);
            bfs_first_dir[ny][nx] = (byte)fdir;
            if (qt < BFS_MAX_CELLS)
            {
                bfs_qy[qt] = (s16b)ny;
                bfs_qx[qt] = (s16b)nx;
                qt++;
            }
        }
    }

    return 0;
}

/* --- Modular Decision Stages (Phase 1 + Phase 2 Hooks) --- */

/* Stage 1: Survival (healing, escape, food) */
static bool borg_check_survival(void)
{
    int hp_pct = (p_ptr->mhp > 0) ? (100 * p_ptr->chp / p_ptr->mhp) : 100;
    int idx;
    int adj_danger = count_visible_hostiles();

    /* Emergency escape if critically wounded with hostiles nearby */
    if (hp_pct <= cfg_escape_hp_pct && adj_danger > 0)
    {
        idx = find_inven_item(TV_SCROLL, SV_SCROLL_TELEPORT);
        if (idx >= 0)
        {
            borg_note("# Survival: reading Scroll of Teleportation.");
            borg_keypress('r');
            borg_keypress(index_to_label(idx));
            return TRUE;
        }
        idx = find_inven_item(TV_SCROLL, SV_SCROLL_PHASE_DOOR);
        if (idx >= 0)
        {
            borg_note("# Survival: reading Scroll of Phase Door.");
            borg_keypress('r');
            borg_keypress(index_to_label(idx));
            return TRUE;
        }
    }

    /* Quaff healing potion if below heal threshold */
    if (hp_pct <= cfg_heal_hp_pct)
    {
        static const int heal_svals[] = {
            SV_POTION_HEALING,
            SV_POTION_CURE_CRITICAL,
            SV_POTION_CURE_SERIOUS,
            SV_POTION_CURE_LIGHT
        };
        int h;
        for (h = 0; h < 4; h++)
        {
            idx = find_inven_item(TV_POTION, heal_svals[h]);
            if (idx >= 0)
            {
                borg_note("# Survival: quaffing healing potion.");
                borg_keypress('q');
                borg_keypress(index_to_label(idx));
                return TRUE;
            }
        }
    }

    /* Eat food when hungry */
    if (p_ptr->food < cfg_food_eat_threshold)
    {
        idx = find_inven_item(TV_FOOD, -1);
        if (idx >= 0)
        {
            borg_note("# Survival: eating food.");
            borg_keypress('E');
            borg_keypress(index_to_label(idx));
            return TRUE;
        }
    }

    /* Light source management (always active even if cfg_auto_equip is FALSE) */
    {
        object_type *cur_lite = &inventory[INVEN_LITE];
        bool cur_is_artifact = (cur_lite->k_idx && cur_lite->sval >= SV_LITE_GALADRIEL);
        bool need_lite = (!cur_lite->k_idx || (!cur_is_artifact && cur_lite->pval < 250));

        if (need_lite)
        {
            int i;
            /* 1. Refuel equipped lantern with flask of oil */
            if (cur_lite->k_idx && cur_lite->sval == SV_LITE_LANTERN)
            {
                idx = find_inven_item(TV_FLASK, -1);
                if (idx >= 0)
                {
                    borg_note("# Survival: refueling lantern with flask of oil.");
                    borg_keypress('F');
                    borg_keypress(index_to_label(idx));
                    return TRUE;
                }
            }
            /* 2. Refuel equipped torch with another fueled torch */
            if (cur_lite->k_idx && cur_lite->sval == SV_LITE_TORCH && cur_lite->pval > 0)
            {
                for (i = 0; i < INVEN_PACK; i++)
                {
                    object_type *o_ptr = &inventory[i];
                    if (o_ptr->k_idx && o_ptr->tval == TV_LITE &&
                        o_ptr->sval == SV_LITE_TORCH && o_ptr->pval > 0)
                    {
                        borg_note("# Survival: refueling torch.");
                        borg_keypress('F');
                        borg_keypress(index_to_label(i));
                        return TRUE;
                    }
                }
            }
            /* 3. Wield any fueled light or artifact light from inventory */
            for (i = 0; i < INVEN_PACK; i++)
            {
                object_type *o_ptr = &inventory[i];
                if (!o_ptr->k_idx || o_ptr->tval != TV_LITE) continue;
                if (o_ptr->sval >= SV_LITE_GALADRIEL || o_ptr->pval > (cur_lite->k_idx ? cur_lite->pval : 0))
                {
                    borg_note("# Survival: wielding fueled light source.");
                    borg_keypress('w');
                    borg_keypress(index_to_label(i));
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/* Stage 2: Adjacent Combat & Tactical Retreat */
static bool borg_check_combat(void)
{
    int d;
    int best_dir = 0;
    int best_score = -1;
    int hp_pct = (p_ptr->mhp > 0) ? (100 * p_ptr->chp / p_ptr->mhp) : 100;
    bool danger_adjacent = FALSE;

    for (d = 1; d <= 9; d++)
    {
        int ny, nx, m_idx;
        monster_type *m_ptr;
        monster_race *r_ptr;
        int score;

        if (d == 5) continue;
        ny = py + dir_dy[d];
        nx = px + dir_dx[d];
        if (!grid_in_bounds(ny, nx)) continue;

        m_idx = cave[ny][nx].m_idx;
        if (m_idx <= 0) continue;

        m_ptr = &m_list[m_idx];
        if (!monster_is_hostile(m_ptr)) continue;
        if (m_ptr->csleep && !cfg_fight_sleeping) continue;

        if (monster_is_too_dangerous(m_ptr))
        {
            danger_adjacent = TRUE;
            continue;
        }

        if (p_ptr->afraid) continue;

        r_ptr = &r_info[m_ptr->r_idx];
        score = (int)r_ptr->level * 10 + (m_ptr->csleep ? 0 : 50);
        if (score > best_score)
        {
            best_score = score;
            best_dir = d;
        }
    }

    /* Retreat early if low HP, adjacent to danger, or an awake dangerous/Unique monster is in sight */
    if (danger_adjacent || has_visible_dangerous_monster())
    {
        if (dun_level > 0) borg_flee_to_stairs = TRUE;
    }

    if (danger_adjacent || borg_flee_to_stairs ||
        (hp_pct <= cfg_retreat_hp_pct && count_visible_hostiles() > 0))
    {
        int rdir, sdist = 0;
        if (dun_level > 0 && cave[py][px].feat == FEAT_LESS)
        {
            borg_note("# Retreat: ascending stairs to escape dangerous/Unique monster.");
            borg_keypress('<');
            return TRUE;
        }
        if (dun_level > 0 && cave[py][px].feat == FEAT_MORE && dun_level < cfg_max_dive_depth)
        {
            borg_note("# Retreat: descending stairs to escape dangerous/Unique monster.");
            borg_keypress('>');
            return TRUE;
        }
        /* Prefer fleeing toward up-stairs (whole-level BFS), or down-stairs if up-stairs blocked */
        if (dun_level > 0)
        {
            rdir = borg_bfs_dir(GOAL_STAIR_UP, 200, &sdist);
            if (rdir)
            {
                borg_note(format("# Retreat: fleeing toward up-stairs (dist %d, HP %d%%).", sdist, hp_pct));
                borg_keypress(dir_key[rdir]);
                return TRUE;
            }
            if (dun_level < cfg_max_dive_depth)
            {
                rdir = borg_bfs_dir(GOAL_STAIR_DOWN, 200, &sdist);
                if (rdir)
                {
                    borg_note(format("# Retreat: fleeing toward down-stairs (dist %d, HP %d%%).", sdist, hp_pct));
                    borg_keypress(dir_key[rdir]);
                    return TRUE;
                }
            }
        }
        /* Don't retreat from thin air if no hostile is actually visible */
        if (count_visible_hostiles() == 0)
        {
            borg_flee_to_stairs = FALSE;
            return FALSE;
        }
        rdir = borg_retreat_dir();
        if (rdir)
        {
            borg_note(format("# Retreat: backing away from danger (HP %d%%, dir %d).", hp_pct, rdir));
            borg_keypress(dir_key[rdir]);
            return TRUE;
        }
    }

    if (best_dir)
    {
        int ny = py + dir_dy[best_dir];
        int nx = px + dir_dx[best_dir];
        monster_type *m_ptr = &m_list[cave[ny][nx].m_idx];
        cptr mname = r_name + r_info[m_ptr->r_idx].name;
        borg_note(format("# Combat: attacking %s (HP %d) dir %d.", mname, (int)m_ptr->hp, best_dir));
        borg_keypress(dir_key[best_dir]);
        return TRUE;
    }

    return FALSE;
}

static int count_inven_kind(int tval, int sval)
{
    int i, total = 0;
    for (i = 0; i < INVEN_PACK; i++)
    {
        object_type *o_ptr = &inventory[i];
        if (!o_ptr->k_idx) continue;
        if (o_ptr->tval == tval && (sval < 0 || o_ptr->sval == sval))
            total += o_ptr->number;
    }
    return total;
}

static int count_inven_heals(void)
{
    return count_inven_kind(TV_POTION, SV_POTION_CURE_LIGHT) +
           count_inven_kind(TV_POTION, SV_POTION_CURE_SERIOUS) +
           count_inven_kind(TV_POTION, SV_POTION_CURE_CRITICAL) +
           count_inven_kind(TV_POTION, SV_POTION_HEALING);
}

static int count_inven_escapes(void)
{
    return count_inven_kind(TV_SCROLL, SV_SCROLL_PHASE_DOOR) +
           count_inven_kind(TV_SCROLL, SV_SCROLL_TELEPORT);
}

/* Find a store in cur_town selling a wanted consumable we can afford */
static int borg_find_shop_purchase(int *out_store_idx, int *out_stock_idx)
{
    int s, k;
    bool need_heal   = (count_inven_heals() < cfg_target_heal_potions);
    bool need_escape = (count_inven_escapes() < cfg_target_escape_scrolls);
    bool need_food   = (count_inven_kind(TV_FOOD, -1) < 2);
    object_type *cur_lite = &inventory[INVEN_LITE];
    bool need_light  = ((!cur_lite->k_idx || (cur_lite->sval < SV_LITE_GALADRIEL && cur_lite->pval < 1200)) &&
                        (count_inven_kind(TV_LITE, -1) + count_inven_kind(TV_FLASK, -1) < 2));

    if (p_ptr->au < 15 || (!need_heal && !need_escape && !need_food && !need_light))
        return 0;

    for (s = 0; s < town_defs[cur_town].numstores; s++)
    {
        int st_idx = town_defs[cur_town].store[s];
        store_type *st_ptr = &store[st_idx];
        if (!st_ptr->stock || st_ptr->stock_num <= 0) continue;

        /* Only inspect first page (12 items) for clean single-key buying */
        for (k = 0; k < st_ptr->stock_num && k < 12; k++)
        {
            object_type *o_ptr = &st_ptr->stock[k];
            if (!o_ptr->k_idx) continue;

            if (need_heal && o_ptr->tval == TV_POTION &&
                (o_ptr->sval == SV_POTION_CURE_LIGHT ||
                 o_ptr->sval == SV_POTION_CURE_SERIOUS ||
                 o_ptr->sval == SV_POTION_CURE_CRITICAL ||
                 o_ptr->sval == SV_POTION_HEALING) &&
                p_ptr->au >= 40)
            {
                *out_store_idx = st_idx;
                *out_stock_idx = k;
                return 1;
            }
            if (need_escape && o_ptr->tval == TV_SCROLL &&
                (o_ptr->sval == SV_SCROLL_PHASE_DOOR || o_ptr->sval == SV_SCROLL_TELEPORT) &&
                p_ptr->au >= 50)
            {
                *out_store_idx = st_idx;
                *out_stock_idx = k;
                return 2;
            }
            if (need_food && o_ptr->tval == TV_FOOD && p_ptr->au >= 20)
            {
                *out_store_idx = st_idx;
                *out_stock_idx = k;
                return 3;
            }
            if (need_light &&
                ((o_ptr->tval == TV_LITE && (o_ptr->sval == SV_LITE_TORCH || o_ptr->sval == SV_LITE_LANTERN)) ||
                 (cur_lite->k_idx && cur_lite->sval == SV_LITE_LANTERN && o_ptr->tval == TV_FLASK)) &&
                p_ptr->au >= 15)
            {
                *out_store_idx = st_idx;
                *out_stock_idx = k;
                return 4;
            }
        }
    }
    return 0;
}

/* Stage 3: Town Behavior (Shop for healing/escapes/food, then descend) */
static bool borg_check_town(void)
{
    int dir, dist = 0;
    int st_idx = -1, stock_idx = -1;

    if (dun_level != 0) return FALSE;

    /* Buy essential consumables before descending (capped per town visit) */
    if (borg_shop_attempts < 8 && borg_find_shop_purchase(&st_idx, &stock_idx))
    {
        store_type *st_ptr = &store[st_idx];
        borg_shop_target_y = st_ptr->y;
        borg_shop_target_x = st_ptr->x;

        dir = borg_bfs_dir(GOAL_SHOP, 120, &dist);
        if (dir)
        {
            if (dist == 1)
            {
                borg_shop_attempts++;
                borg_note(format("# Town: entering store %d to buy slot '%c'.", st_idx, 'a' + stock_idx));
                /* Step onto store -> purchase item -> qty 1 -> confirm -> exit store */
                borg_keypress(dir_key[dir]);
                borg_keypress('p');
                borg_keypress((char)('a' + stock_idx));
                borg_keypresses("1\n\ny\033\033\033");
                return TRUE;
            }
            borg_note(format("# Town: walking to store %d (dist %d).", st_idx, dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* Standing on down-stairs -> enter dungeon */
    if (cave[py][px].feat == FEAT_MORE)
    {
        borg_note("# Town: descending into dungeon.");
        borg_keypress('>');
        return TRUE;
    }

    /* Path toward dungeon entrance stairs */
    dir = borg_bfs_dir(GOAL_STAIR_DOWN, 120, &dist);
    if (dir)
    {
        borg_note(format("# Town: heading to dungeon entrance (dist %d).", dist));
        borg_keypress(dir_key[dir]);
        return TRUE;
    }

    return FALSE;
}

/* Stage 4: Skill-based Spells & Shaman Spirits (Phase 2 hook) */
static bool borg_check_spells(void)
{
    /* Phase 2: inspect skill_set[] & spell_learned[] to cast Arcane/Shaman spells */
    return FALSE;
}

/* Stage 5: Safe Resting */
static bool borg_check_rest(void)
{
    int hp_pct = (p_ptr->mhp > 0) ? (100 * p_ptr->chp / p_ptr->mhp) : 100;
    int sp_pct = (p_ptr->msp > 0) ? (100 * p_ptr->csp / p_ptr->msp) : 100;

    if (dun_level == 0) return FALSE;
    if (count_visible_hostiles() > 0) return FALSE;
    if (p_ptr->food < PY_FOOD_ALERT) return FALSE;

    if (hp_pct < cfg_rest_hp_pct || (p_ptr->msp > 0 && sp_pct < cfg_rest_sp_pct))
    {
        borg_note(format("# Resting to restore HP (%d%%) / SP (%d%%).", hp_pct, sp_pct));
        borg_keypresses("R&\n");
        return TRUE;
    }

    return FALSE;
}

/* Stage 6: Pick up useful item on current tile */
static bool borg_check_pickup(void)
{
    s16b o_idx;
    if (!cfg_pickup_loot) return FALSE;
    o_idx = cave[py][px].o_idx;
    if (o_idx > 0 && borg_tile_fail[py][px] < 3 && item_is_wanted(&o_list[o_idx]))
    {
        borg_tile_fail[py][px]++;
        borg_note("# Pickup: grabbing useful item on floor.");
        borg_keypress('g');
        return TRUE;
    }
    return FALSE;
}

/* Stage 6b: Auto-equip better weapons, armor, and light sources */
static bool borg_check_equip(void)
{
    int i;
    if (!cfg_auto_equip) return FALSE;

    for (i = 0; i < INVEN_PACK; i++)
    {
        object_type *o_ptr = &inventory[i];
        if (!o_ptr->k_idx) continue;
        if (item_is_upgrade(o_ptr))
        {
            char o_name[80];
            object_desc(o_name, o_ptr, TRUE, 3);
            borg_note(format("# Equip: wielding/wearing %s (slot %d).", o_name, item_equip_slot(o_ptr)));
            borg_keypress('w');
            borg_keypress(index_to_label(i));
            return TRUE;
        }
    }
    return FALSE;
}

static bool borg_ready_for_depth(int target_depth)
{
    if (target_depth <= 1) return TRUE;
    if (target_depth > cfg_max_dive_depth) return FALSE;
    if (p_ptr->mhp < target_depth * cfg_hp_per_depth) return FALSE;
    return TRUE;
}

/* Stage 7: Exploration, Chasing, Loot, Doors, and Stairs */
static bool borg_check_explore(void)
{
    int dir, dist = 0;
    int hp_pct = (p_ptr->mhp > 0) ? (100 * p_ptr->chp / p_ptr->mhp) : 100;
    bool can_dive = borg_ready_for_depth(dun_level + 1);
    bool ready_to_dive = can_dive && ((turn - borg_level_enter_turn) >= cfg_dive_min_turns);

    /* Persistent bailout mode: leave the level when loop detector triggered */
    if (borg_bailout_stairs && dun_level > 0)
    {
        if (cave[py][px].feat == FEAT_LESS)
        {
            borg_note("# Bailout: ascending stairs to escape loop.");
            borg_keypress('<');
            return TRUE;
        }
        if (can_dive && cave[py][px].feat == FEAT_MORE)
        {
            borg_note("# Bailout: descending stairs to escape loop.");
            borg_keypress('>');
            return TRUE;
        }
        dir = borg_bfs_dir(GOAL_STAIR_UP, 200, &dist);
        if (dir)
        {
            borg_note(format("# Bailout: marching to up-stairs (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
        dir = borg_bfs_dir(GOAL_STAIR_DOWN, 200, &dist);
        if (dir)
        {
            borg_note(format("# Bailout: marching to down-stairs (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
        /* Neither stair reachable: clear bailout and fall through to explore */
        borg_bailout_stairs = FALSE;
    }

    /* If standing on down-stairs and ready to dive */
    if (ready_to_dive && cave[py][px].feat == FEAT_MORE)
    {
        borg_note(format("# Diving deeper from DLvl %d.", (int)dun_level));
        borg_keypress('>');
        return TRUE;
    }

    /* 1. Chase nearby hostile monster when healthy */
    if (hp_pct >= cfg_heal_hp_pct)
    {
        dir = borg_bfs_dir(GOAL_HOSTILE, cfg_monster_chase_range, &dist);
        if (dir)
        {
            borg_note(format("# Explore: moving toward hostile (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* 2. Walk toward nearby useful loot */
    if (cfg_pickup_loot)
    {
        dir = borg_bfs_dir(GOAL_ITEM, cfg_item_chase_range, &dist);
        if (dir)
        {
            borg_note(format("# Explore: moving toward item (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* 3. Dive toward down-stairs if we've spent enough time on this level */
    if (ready_to_dive)
    {
        dir = borg_bfs_dir(GOAL_STAIR_DOWN, 90, &dist);
        if (dir)
        {
            borg_note(format("# Explore: heading to down-stairs (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* 4. Open nearby closed door */
    if (cfg_open_doors)
    {
        dir = borg_bfs_dir(GOAL_DOOR, 25, &dist);
        if (dir)
        {
            int ny = py + dir_dy[dir];
            int nx = px + dir_dx[dir];
            if (dist == 1 && cave[ny][nx].feat == FEAT_SECRET)
            {
                borg_tile_fail[ny][nx]++;
                borg_note(format("# Explore: searching secret door (%d/6).", (int)borg_tile_fail[ny][nx]));
                borg_keypress('s');
                return TRUE;
            }
            if (dist == 1 && grid_is_closed_door(cave[ny][nx].feat))
            {
                borg_tile_fail[ny][nx]++;
                borg_note(format("# Explore: opening closed door (%d/6).", (int)borg_tile_fail[ny][nx]));
                borg_keypress('o');
                borg_keypress(dir_key[dir]);
                return TRUE;
            }
            borg_note(format("# Explore: moving toward door (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* 5. Explore unmarked frontier */
    dir = borg_bfs_dir(GOAL_EXPLORE, 80, &dist);
    if (dir)
    {
        borg_note(format("# Explore: moving toward frontier (dist %d).", dist));
        borg_keypress(dir_key[dir]);
        return TRUE;
    }

    /* 6. Level fully explored -> take down-stairs if ready for next depth, else up-stairs to reset */
    if (can_dive)
    {
        if (cave[py][px].feat == FEAT_MORE)
        {
            borg_note("# Explore: level explored, descending.");
            borg_keypress('>');
            return TRUE;
        }
        dir = borg_bfs_dir(GOAL_STAIR_DOWN, 200, &dist);
        if (dir)
        {
            borg_note(format("# Explore: level explored, heading to down-stairs (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    if (dun_level > 0)
    {
        if (cave[py][px].feat == FEAT_LESS)
        {
            borg_note("# Explore: ascending stairs to reset level.");
            borg_keypress('<');
            return TRUE;
        }
        dir = borg_bfs_dir(GOAL_STAIR_UP, 200, &dist);
        if (dir)
        {
            borg_note(format("# Explore: heading to up-stairs (dist %d).", dist));
            borg_keypress(dir_key[dir]);
            return TRUE;
        }
    }

    /* Fallback: step in a valid passable direction */
    {
        int d;
        for (d = 1; d <= 9; d++)
        {
            int try_d = ((borg_last_dir + d) % 9) + 1;
            int ny, nx;
            if (try_d == 5) continue;
            ny = py + dir_dy[try_d];
            nx = px + dir_dx[try_d];
            if (grid_is_passable(ny, nx))
            {
                borg_last_dir = try_d;
                borg_note("# Explore: fallback random step.");
                borg_keypress(dir_key[try_d]);
                return TRUE;
            }
        }
    }

    borg_keypress('5');
    return TRUE;
}

static void borg_think(void)
{
    /* Track level transitions & reset exploration memory */
    if (dun_level != borg_last_depth)
    {
        borg_last_depth = dun_level;
        borg_level_enter_turn = turn;
        borg_flee_to_stairs = FALSE;
        borg_bailout_stairs = FALSE;
        borg_reset_loop_history();
        if (dun_level == 0) borg_shop_attempts = 0;
        memset(borg_visited, 0, sizeof(borg_visited));
        memset(borg_tile_fail, 0, sizeof(borg_tile_fail));
        borg_note(format("# Entered DLvl %d at turn %ld.", (int)dun_level, (long)turn));
    }

    /* Reset loop history whenever we earn Exp (making real progress) */
    if (p_ptr->exp != borg_hist_exp)
    {
        borg_hist_exp = p_ptr->exp;
        borg_reset_loop_history();
    }

    /* Record rolling position history for bounding-box loop detection */
    borg_hist_y[borg_hist_idx] = py;
    borg_hist_x[borg_hist_idx] = px;
    borg_hist_idx = (borg_hist_idx + 1) % BORG_HIST_LEN;
    if (borg_hist_count < BORG_HIST_LEN) borg_hist_count++;

    if (!borg_bailout_stairs && borg_hist_count >= BORG_HIST_LEN)
    {
        int i, min_y = py, max_y = py, min_x = px, max_x = px;
        for (i = 0; i < BORG_HIST_LEN; i++)
        {
            if (borg_hist_y[i] < min_y) min_y = borg_hist_y[i];
            if (borg_hist_y[i] > max_y) max_y = borg_hist_y[i];
            if (borg_hist_x[i] < min_x) min_x = borg_hist_x[i];
            if (borg_hist_x[i] > max_x) max_x = borg_hist_x[i];
        }
        if ((max_y - min_y) <= 5 && (max_x - min_x) <= 5)
        {
            borg_reset_loop_history();
            if (dun_level == 0)
            {
                borg_shop_attempts = 99;
                borg_note("# Loop-breaker: stuck in town box, heading straight to dungeon.");
            }
            else
            {
                borg_bailout_stairs = TRUE;
                borg_note("# Loop-breaker: stuck in 6x6 box for 40 turns, bailing out to stairs!");
            }
        }
    }

    /* Mark current position and immediate surroundings as explored */
    borg_mark_visited_area(py, px);

    /* Anti-stuck & 2-tile oscillation guard (e.g. A <-> B loop) */
    if (py == borg_last_y && px == borg_last_x)
    {
        borg_same_pos_count++;
    }
    else
    {
        if (py == borg_prev2_y && px == borg_prev2_x)
        {
            borg_osc_count++;
        }
        else
        {
            borg_osc_count = 0;
        }
        borg_prev2_y = borg_last_y;
        borg_prev2_x = borg_last_x;
        borg_last_y = py;
        borg_last_x = px;
        borg_same_pos_count = 0;
    }

    if (borg_osc_count >= 6)
    {
        borg_osc_count = 0;
        borg_flee_to_stairs = FALSE;
        borg_note("# Anti-oscillation: breaking A<->B loop!");
        if (dun_level == 0)
        {
            borg_shop_attempts = 99;
        }
        else
        {
            borg_bailout_stairs = TRUE;
        }
    }

    /* If stuck inside a store prompt (store loop sets inkey_flag=TRUE while on a shop grid), press ESC */
    if (borg_same_pos_count >= 2 &&
        cave[py][px].feat >= FEAT_SHOP_HEAD &&
        cave[py][px].feat <= FEAT_SHOP_TAIL)
    {
        borg_note("# Town: sending ESC to exit store.");
        borg_keypress('\033');
        return;
    }

    if (borg_same_pos_count > 12)
    {
        int d;
        borg_same_pos_count = 0;
        for (d = 1; d <= 9; d++)
        {
            int try_d = ((borg_last_dir + d) % 9) + 1;
            if (try_d == 5) continue;
            if (grid_is_passable(py + dir_dy[try_d], px + dir_dx[try_d]))
            {
                borg_last_dir = try_d;
                borg_note("# Anti-stuck: stepping to break stall.");
                borg_keypress(dir_key[try_d]);
                return;
            }
        }
    }

    borg_note(format("# Loc:%d,%d Dep:%d HP:%d/%d SP:%d/%d Gold:%ld",
        (int)py, (int)px, (int)dun_level, (int)p_ptr->chp, (int)p_ptr->mhp,
        (int)p_ptr->csp, (int)p_ptr->msp, (long)p_ptr->au));

    if (borg_probe_tick()) return;
    if (borg_check_survival()) return;
    if (borg_check_combat()) return;
    if (borg_check_equip()) return;
    if (borg_check_town()) return;
    if (borg_check_spells()) return;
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
        if (death)
        {
            borg_note("# Auto-test stopping: player died.");
            borg_active = FALSE;
        }
        else if (borg_auto_end_time > 0 && time(NULL) >= borg_auto_end_time &&
                 (inkey_flag || time(NULL) >= borg_auto_end_time + 5))
        {
            borg_note("# Auto-test stopping: time limit reached.");
            borg_active = FALSE;
        }
    }

    if (!borg_active)
    {
        borg_note("# Removing keypress hook");
        inkey_hack = NULL;
        borg_flush_keys();
        flush();
        if (borg_log_fp) fflush(borg_log_fp);
        if (borg_auto_mode)
        {
            borg_auto_write_summary_and_exit(death ? "death" : "timer");
        }
#ifdef BORG_TK
        angtk_eval("angband_borg", "deactivate", NULL);
        do_cmd_redraw();
#endif
        return 0;
    }

    /* Check for user keypress abort (interactive mode) */
    if (!borg_auto_mode && Term_inkey(&ch, FALSE, TRUE) == 0 && ch != 0)
    {
        borg_note("# Aborting (user abort).");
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

    /* Optional UI delay */
    if (borg_delay_factor > 0)
    {
        Term_xtra(TERM_XTRA_DELAY, borg_delay_factor * borg_delay_factor * 5);
    }

    if (flush_first)
    {
        borg_flush_keys();
    }

    /* Pop queued key if available */
    ch = borg_pop_key();
    if (ch) return ch;

    /* If we're at a non-command prompt (e.g. --More-- or yes/no), clear it safely */
    if (!inkey_flag)
    {
        return ' ';
    }

    /* Decide next action */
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
        borg_initialized = TRUE;
    }

    if (!get_com("Borg command: ", &cmd)) return;

    switch (cmd)
    {
        case 'z':
        case 'Z':
        {
            borg_active = TRUE;
            borg_flush_keys();
            inkey_hack = borg_inkey_hack;
            borg_note("# Installing keypress hook (LDLBorg CthAngband 4.1.0)");
            if (borg_auto_seconds > 0)
            {
                borg_auto_start_time = time(NULL);
                borg_auto_end_time = borg_auto_start_time + borg_auto_seconds;
                borg_auto_start_turn = turn;
                borg_note(format("# Auto-test running for %d seconds.", borg_auto_seconds));
            }
#ifdef BORG_TK
            angtk_eval("angband_borg", "activate", NULL);
#endif
            break;
        }
        case 'l':
        case 'L':
        {
            char buf[80];
            if (borg_log_fp) my_fclose(borg_log_fp);
            strcpy(buf, "borg.log");
            if (get_string("Borg Log File: ", buf, sizeof(buf)))
            {
                borg_log_fp = my_fopen(buf, "w");
                if (!borg_log_fp) msg_print("Cannot open that file.");
            }
            break;
        }
        case 'v':
        case 'V':
        {
            msg_format("LDLBorg for CthAngband 4.1.0 (Dan Luera) Version: %s", __DATE__);
            break;
        }
        default:
        {
            msg_print("Borg commands: z (start), l (log file), v (version).");
            break;
        }
    }
}

/* SettingType table matching src/common/setting.c */
static struct
{
    cptr name;
    cptr desc;
    void (*proc)(void);
    void *data;
    int detail;
} settings[] = {
    {"borg_plays_risky",    "Borg plays risky",                NULL, (void *)&cfg_plays_risky,     0},
    {"borg_fight_sleeping", "Attack sleeping monsters",        NULL, (void *)&cfg_fight_sleeping,  0},
    {"borg_open_doors",     "Open closed doors",               NULL, (void *)&cfg_open_doors,      0},
    {"borg_pickup_loot",    "Pick up useful consumables/gold", NULL, (void *)&cfg_pickup_loot,     0},
    {"borg_auto_equip",     "Auto-equip gear upgrades",        NULL, (void *)&cfg_auto_equip,      0},
    {"delay_factor",        "Delay factor",                    NULL, (void *)&borg_delay_factor,   0},
    {NULL, NULL, NULL, NULL, 0}
};

DLLEXPORT void *Borg_GetSettings(void);
void *Borg_GetSettings(void)
{
    return settings;
}

#define TCL_OK 0
typedef struct Tcl_Interp Tcl_Interp;

/* --- Empirical Power Prober Callbacks --- */

static int cth_probe_read_line(int row, char *buf, int len)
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

static void cth_probe_get_state(borg_probe_state_snap *out)
{
    int i, best_d = 999;
    memset(out, 0, sizeof(*out));
    out->hp = (int)p_ptr->chp;
    out->sp = (int)p_ptr->csp;
    out->clevel = 1;
    out->depth = (int)dun_level;
    out->y = (int)py;
    out->x = (int)px;
    out->turns = (long)turn;
    out->dead = death ? 1 : 0;
    out->nearest_mon_dir = 5;
    if (rp_ptr && rp_ptr->title) strncpy(out->race, rp_ptr->title, sizeof(out->race) - 1);
    if (cp_ptr && cp_ptr->title) strncpy(out->pclass, cp_ptr->title, sizeof(out->pclass) - 1);

    for (i = 1; i < m_max; i++)
    {
        monster_type *m_ptr = &m_list[i];
        int dy, dx, d;
        if (!m_ptr->r_idx || !m_ptr->ml) continue;
        dy = (int)m_ptr->fy - (int)py;
        dx = (int)m_ptr->fx - (int)px;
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

static int cth_probe_get_msg(char *buf, int len)
{
    cptr m = message_str(0);
    if (!m || !buf || len <= 1) return 0;
    strncpy(buf, m, (size_t)(len - 1));
    buf[len - 1] = '\0';
    return (int)strlen(buf);
}

static void cth_probe_setup(void)
{
    borg_probe_ops ops;
    ops.keypress = borg_keypress;
    ops.read_screen_line = cth_probe_read_line;
    ops.get_state = cth_probe_get_state;
    ops.get_last_msg = cth_probe_get_msg;
    borg_probe_init(&ops, "UPh");
}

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

    if (env_auto && env_auto[0] && env_auto[0] != '0')
        borg_auto_mode = TRUE;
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
    cth_probe_setup();
    borg_initialized = TRUE;
    return TCL_OK;
}

#endif /* ALLOW_BORG */
