/*
 * File: borg_probe.h
 * Purpose: Self-contained, variant-agnostic empirical power prober for OmnibandTk borgs.
 *
 * Strictly C89-compatible and zero-dependency: copy into a variant's borg src/ directory
 * (never link across variants) and wire a tiny borg_probe_ops callback table.
 *
 * Workflow:
 *   1. On birth or level-up, call borg_probe_request_scan() to scrape configured
 *      action-menu keys (e.g. "U", "UPh", "UPhxO]") from the in-game screen buffer.
 *   2. Call borg_probe_tick() once per borg decision turn before normal AI; when idle,
 *      it returns 0 immediately. When scanning or probing an unprobed power, it queues
 *      safe keypresses (with hard ESC bailout on unexpected prompts) and appends one
 *      JSONL observation to getenv("LDLBORG_POWERS_LOG").
 *   3. Evolution-authored tactics call borg_use_power("Power Name", dir) to activate
 *      any discovered power without writing fragile raw keypress/menu logic.
 */

#ifndef INCLUDED_BORG_PROBE_H
#define INCLUDED_BORG_PROBE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define BORG_PROBE_MAX_POWERS  32
#define BORG_PROBE_MAX_MENUS    8
#define BORG_PROBE_NAME_LEN    48
#define BORG_PROBE_MSG_LEN    120
#define BORG_PROBE_MAX_MSGS     3
#define BORG_PROBE_ESC         27

typedef struct borg_probe_state_snap
{
    int hp;
    int sp;
    int clevel;
    int depth;
    int y;
    int x;
    long turns;
    int nearest_mon_hp;   /* 0 if no visible monster */
    int nearest_mon_dir;  /* keypad dir 1..9 toward nearest monster, or 5 */
    int dead;             /* non-zero if player died */
    char race[32];
    char pclass[32];
} borg_probe_state_snap;

typedef struct borg_probe_ops
{
    void (*keypress)(char k);
    /* Read screen row `row` (0-based) into `buf` (up to `len` chars). Returns length. */
    int  (*read_screen_line)(int row, char *buf, int len);
    /* Fill current player/monster snapshot. */
    void (*get_state)(borg_probe_state_snap *out);
    /* Copy most recent game message into `buf`. Returns length. */
    int  (*get_last_msg)(char *buf, int len);
} borg_probe_ops;

typedef struct borg_power_entry
{
    char menu_key;
    char key;
    char name[BORG_PROBE_NAME_LEN];
    int  min_lvl;
    int  cost;
    int  fail;
    int  needs_dir;
    int  needs_item;
    int  probed_safe;
    int  probed_combat;
    int  last_probe_turn;
} borg_power_entry;

typedef enum borg_probe_phase
{
    BPROBE_IDLE = 0,
    BPROBE_SCAN_OPEN,
    BPROBE_SCAN_READ,
    BPROBE_ACT_OPEN,
    BPROBE_ACT_SELECT,
    BPROBE_ACT_PROMPT,
    BPROBE_ACT_FINISH
} borg_probe_phase;

static borg_probe_ops    bp_ops;
static int               bp_initialized = 0;
static char              bp_menu_keys[BORG_PROBE_MAX_MENUS + 1];
static int               bp_num_menus = 0;
static borg_power_entry  bp_powers[BORG_PROBE_MAX_POWERS];
static int               bp_num_powers = 0;

static borg_probe_phase  bp_phase = BPROBE_IDLE;
static int               bp_scan_menu_idx = 0;
static int               bp_active_idx = -1;
static int               bp_active_combat = 0;
static int               bp_step_budget = 0;
static int               bp_last_scan_clvl = -1;
static borg_probe_state_snap bp_before;
static char              bp_msgs[BORG_PROBE_MAX_MSGS][BORG_PROBE_MSG_LEN];
static int               bp_msg_count = 0;

/* Initialize the prober with variant callbacks and action-menu keys (e.g. "U" or "UPh"). */
static void borg_probe_init(const borg_probe_ops *ops, const char *action_keys)
{
    int i, n;
    memset(&bp_ops, 0, sizeof(bp_ops));
    if (ops) bp_ops = *ops;
    memset(bp_powers, 0, sizeof(bp_powers));
    bp_num_powers = 0;
    bp_phase = BPROBE_IDLE;
    bp_active_idx = -1;
    bp_last_scan_clvl = -1;

    bp_num_menus = 0;
    memset(bp_menu_keys, 0, sizeof(bp_menu_keys));
    if (action_keys)
    {
        n = (int)strlen(action_keys);
        for (i = 0; i < n && bp_num_menus < BORG_PROBE_MAX_MENUS; i++)
        {
            if (action_keys[i] != ' ' && action_keys[i] != ',')
            {
                bp_menu_keys[bp_num_menus++] = action_keys[i];
            }
        }
    }
    bp_initialized = (bp_ops.keypress && bp_ops.read_screen_line && bp_ops.get_state) ? 1 : 0;
}

static void borg_probe_request_scan(void)
{
    if (!bp_initialized || bp_num_menus <= 0) return;
    if (bp_phase == BPROBE_IDLE)
    {
        bp_scan_menu_idx = 0;
        bp_phase = BPROBE_SCAN_OPEN;
    }
}

static int borg_probe_find_power(char menu_key, char key, const char *name)
{
    int i;
    for (i = 0; i < bp_num_powers; i++)
    {
        if (bp_powers[i].menu_key == menu_key && bp_powers[i].key == key)
            return i;
        if (name && name[0] && strcmp(bp_powers[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* Parse a standard Angband menu line like: "  a) Spit Acid          5    9  15%" */
static int borg_probe_parse_menu_line(char menu_key, const char *line)
{
    const char *p = line;
    char key;
    char name[BORG_PROBE_NAME_LEN];
    int nlen = 0;
    int nums[3];
    int ncount = 0;
    int idx;

    while (*p == ' ' || *p == '\t') p++;
    if (!isalpha((unsigned char)p[0]) || p[1] != ')' || p[2] != ' ') return 0;
    key = p[0];
    p += 3;
    while (*p == ' ') p++;

    /* Read name until double-space or digit column */
    while (*p && nlen < BORG_PROBE_NAME_LEN - 1)
    {
        if (p[0] == ' ' && (p[1] == ' ' || isdigit((unsigned char)p[1]))) break;
        name[nlen++] = *p++;
    }
    while (nlen > 0 && name[nlen - 1] == ' ') nlen--;
    name[nlen] = '\0';
    if (nlen < 2) return 0;

    /* Parse optional trailing integers: min_lvl, cost, fail% */
    nums[0] = 1; nums[1] = 0; nums[2] = 0;
    while (*p && ncount < 3)
    {
        while (*p && !isdigit((unsigned char)*p)) p++;
        if (!*p) break;
        nums[ncount++] = atoi(p);
        while (*p && isdigit((unsigned char)*p)) p++;
    }

    idx = borg_probe_find_power(menu_key, key, name);
    if (idx < 0)
    {
        if (bp_num_powers >= BORG_PROBE_MAX_POWERS) return 0;
        idx = bp_num_powers++;
        memset(&bp_powers[idx], 0, sizeof(borg_power_entry));
    }
    bp_powers[idx].menu_key = menu_key;
    bp_powers[idx].key = key;
    strncpy(bp_powers[idx].name, name, BORG_PROBE_NAME_LEN - 1);
    bp_powers[idx].name[BORG_PROBE_NAME_LEN - 1] = '\0';
    if (ncount >= 1) bp_powers[idx].min_lvl = nums[0];
    if (ncount >= 2) bp_powers[idx].cost    = nums[1];
    if (ncount >= 3) bp_powers[idx].fail    = nums[2];
    return 1;
}

static void borg_probe_json_escape(FILE *fp, const char *s)
{
    while (s && *s)
    {
        unsigned char c = (unsigned char)*s++;
        if (c == '"' || c == '\\') { fputc('\\', fp); fputc(c, fp); }
        else if (c >= 32 && c < 127) { fputc(c, fp); }
        else { fputc(' ', fp); }
    }
}

static void borg_probe_log_result(const borg_power_entry *pw,
                                  const borg_probe_state_snap *before,
                                  const borg_probe_state_snap *after)
{
    const char *path = getenv("LDLBORG_POWERS_LOG");
    FILE *fp;
    int i, d_hp, d_sp, d_pos, d_mon;

    if (!path || !path[0]) return;
    fp = fopen(path, "a");
    if (!fp) return;

    d_hp  = after->hp - before->hp;
    d_sp  = after->sp - before->sp;
    d_pos = abs(after->y - before->y) + abs(after->x - before->x);
    d_mon = (before->nearest_mon_hp > 0 && after->nearest_mon_hp < before->nearest_mon_hp)
            ? (before->nearest_mon_hp - after->nearest_mon_hp) : 0;

    fprintf(fp, "{\"race\":\""); borg_probe_json_escape(fp, before->race);
    fprintf(fp, "\",\"class\":\""); borg_probe_json_escape(fp, before->pclass);
    fprintf(fp, "\",\"menu_key\":\"%c\",\"key\":\"%c\",\"name\":\"", pw->menu_key, pw->key);
    borg_probe_json_escape(fp, pw->name);
    fprintf(fp, "\",\"cost\":%d,\"needs_dir\":%s,\"needs_item\":%s",
            pw->cost, pw->needs_dir ? "true" : "false", pw->needs_item ? "true" : "false");
    fprintf(fp, ",\"d_hp\":%d,\"d_sp\":%d,\"d_pos\":%d,\"d_mon_dmg\":%d,\"d_turns\":%ld,\"died\":%s,\"msgs\":[",
            d_hp, d_sp, d_pos, d_mon, (long)(after->turns - before->turns),
            after->dead ? "true" : "false");
    for (i = 0; i < bp_msg_count; i++)
    {
        if (i > 0) fputc(',', fp);
        fputc('"', fp); borg_probe_json_escape(fp, bp_msgs[i]); fputc('"', fp);
    }
    fprintf(fp, "]}\n");
    fclose(fp);
}

static int borg_probe_str_icontains(const char *hay, const char *needle)
{
    int i, j;
    if (!hay || !needle || !needle[0]) return 0;
    for (i = 0; hay[i]; i++)
    {
        for (j = 0; needle[j]; j++)
        {
            if (!hay[i + j]) return 0;
            if (tolower((unsigned char)hay[i + j]) != tolower((unsigned char)needle[j])) break;
        }
        if (!needle[j]) return 1;
    }
    return 0;
}

static void borg_probe_capture_msg(void)
{
    char tmp[BORG_PROBE_MSG_LEN];
    int i;
    if (!bp_ops.get_last_msg || bp_msg_count >= BORG_PROBE_MAX_MSGS) return;
    tmp[0] = '\0';
    if (bp_ops.get_last_msg(tmp, sizeof(tmp) - 1) <= 0 || !tmp[0]) return;
    for (i = 0; i < bp_msg_count; i++)
    {
        if (strcmp(bp_msgs[i], tmp) == 0) return;
    }
    strncpy(bp_msgs[bp_msg_count], tmp, BORG_PROBE_MSG_LEN - 1);
    bp_msgs[bp_msg_count][BORG_PROBE_MSG_LEN - 1] = '\0';
    bp_msg_count++;
}

/*
 * Advance the empirical prober by one decision step.
 * Returns 1 if the prober queued a keypress this turn (caller should yield to it),
 * or 0 when idle so normal borg AI proceeds.
 */
static int borg_probe_tick(void)
{
    borg_probe_state_snap st;
    char line[160];
    int r, i;

    if (!bp_initialized || bp_num_menus <= 0) return 0;
    bp_ops.get_state(&st);

    /* Trigger a fresh menu scan on birth or level-up */
    if (bp_phase == BPROBE_IDLE && st.clevel != bp_last_scan_clvl)
    {
        bp_last_scan_clvl = st.clevel;
        borg_probe_request_scan();
    }

    /* Phase: scan each configured action menu */
    if (bp_phase == BPROBE_SCAN_OPEN)
    {
        if (bp_scan_menu_idx >= bp_num_menus)
        {
            bp_phase = BPROBE_IDLE;
            return 0;
        }
        bp_ops.keypress(bp_menu_keys[bp_scan_menu_idx]);
        bp_ops.keypress('*');
        bp_phase = BPROBE_SCAN_READ;
        return 1;
    }
    if (bp_phase == BPROBE_SCAN_READ)
    {
        char mk = bp_menu_keys[bp_scan_menu_idx];
        for (r = 1; r < 22; r++)
        {
            line[0] = '\0';
            if (bp_ops.read_screen_line(r, line, sizeof(line) - 1) > 0)
            {
                borg_probe_parse_menu_line(mk, line);
            }
        }
        bp_ops.keypress((char)BORG_PROBE_ESC);
        bp_ops.keypress((char)BORG_PROBE_ESC);
        bp_scan_menu_idx++;
        bp_phase = (bp_scan_menu_idx < bp_num_menus) ? BPROBE_SCAN_OPEN : BPROBE_IDLE;
        return 1;
    }

    /* Phase: consider starting a probe on an unprobed power */
    if (bp_phase == BPROBE_IDLE && getenv("LDLBORG_POWERS_LOG") != NULL)
    {
        int has_mon = (st.nearest_mon_hp > 0);
        for (i = 0; i < bp_num_powers; i++)
        {
            borg_power_entry *pw = &bp_powers[i];
            if (pw->needs_item) continue;
            if (st.clevel < pw->min_lvl || st.sp < pw->cost || pw->fail >= 80) continue;
            if (pw->last_probe_turn > 0 && (st.turns - pw->last_probe_turn) < 50) continue;
            if (!pw->probed_safe && !has_mon)
            {
                bp_active_idx = i;
                bp_active_combat = 0;
                bp_before = st;
                bp_msg_count = 0;
                bp_step_budget = 3;
                bp_phase = BPROBE_ACT_OPEN;
                break;
            }
            if (pw->probed_safe && !pw->probed_combat && has_mon && pw->needs_dir)
            {
                bp_active_idx = i;
                bp_active_combat = 1;
                bp_before = st;
                bp_msg_count = 0;
                bp_step_budget = 3;
                bp_phase = BPROBE_ACT_OPEN;
                break;
            }
        }
    }

    if (bp_phase == BPROBE_ACT_OPEN)
    {
        bp_ops.keypress(bp_powers[bp_active_idx].menu_key);
        bp_phase = BPROBE_ACT_SELECT;
        return 1;
    }
    if (bp_phase == BPROBE_ACT_SELECT)
    {
        bp_ops.keypress(bp_powers[bp_active_idx].key);
        bp_phase = BPROBE_ACT_PROMPT;
        return 1;
    }
    if (bp_phase == BPROBE_ACT_PROMPT)
    {
        line[0] = '\0';
        bp_ops.read_screen_line(0, line, sizeof(line) - 1);
        borg_probe_capture_msg();
        if (borg_probe_str_icontains(line, "Direction") || borg_probe_str_icontains(line, "Target"))
        {
            int dir = (st.nearest_mon_dir >= 1 && st.nearest_mon_dir <= 9) ? st.nearest_mon_dir : 6;
            bp_powers[bp_active_idx].needs_dir = 1;
            bp_ops.keypress((char)('0' + dir));
            bp_phase = BPROBE_ACT_FINISH;
            return 1;
        }
        if (borg_probe_str_icontains(line, "Which item") || borg_probe_str_icontains(line, "[y/n]") ||
            borg_probe_str_icontains(line, "Really"))
        {
            bp_powers[bp_active_idx].needs_item = 1;
            bp_ops.keypress((char)BORG_PROBE_ESC);
            bp_ops.keypress((char)BORG_PROBE_ESC);
            bp_phase = BPROBE_ACT_FINISH;
            return 1;
        }
        if (bp_step_budget-- > 0 && st.turns == bp_before.turns)
        {
            bp_ops.keypress((char)BORG_PROBE_ESC);
            return 1;
        }
        bp_phase = BPROBE_ACT_FINISH;
    }
    if (bp_phase == BPROBE_ACT_FINISH)
    {
        borg_power_entry *pw = &bp_powers[bp_active_idx];
        borg_probe_capture_msg();
        if (bp_active_combat) pw->probed_combat = 1;
        else pw->probed_safe = 1;
        pw->last_probe_turn = (int)st.turns;
        borg_probe_log_result(pw, &bp_before, &st);
        bp_active_idx = -1;
        bp_phase = BPROBE_IDLE;
        return 0;
    }
    return 0;
}

/*
 * Evolution-friendly 1-line helper: activate any discovered power by (partial) name.
 * `dir` is keypad 1..9 (pass 5 or 0 for non-directional powers). Returns 1 if queued.
 */
static int borg_use_power(const char *name, int dir)
{
    borg_probe_state_snap st;
    int i;
    if (!bp_initialized || !name || !name[0]) return 0;
    bp_ops.get_state(&st);
    for (i = 0; i < bp_num_powers; i++)
    {
        borg_power_entry *pw = &bp_powers[i];
        if (pw->needs_item) continue;
        if (!borg_probe_str_icontains(pw->name, name)) continue;
        if (st.clevel < pw->min_lvl || st.sp < pw->cost || pw->fail >= 80) return 0;
        bp_ops.keypress(pw->menu_key);
        bp_ops.keypress(pw->key);
        if (pw->needs_dir)
        {
            int d = (dir >= 1 && dir <= 9) ? dir : 5;
            bp_ops.keypress((char)('0' + d));
        }
        return 1;
    }
    return 0;
}

#endif /* INCLUDED_BORG_PROBE_H */
