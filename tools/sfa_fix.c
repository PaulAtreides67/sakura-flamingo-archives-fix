/*
 * sfa_fix.exe - repair tool for Sakura Flamingo Archives (Xbox 360, title 4E5107D2)
 *
 * Fixes, in the user's own RAW-FILES copy of the game (the folder that holds default.xex):
 *  1. Chaos Field crash after character select: chaosfield\Stage1\1_1boss_B_enjin.pvr
 *     can have its first 32-byte PVR header overwritten with pixel data. We restore the
 *     known-good header, after verifying the damaged-file signature.
 *  2. FATX 42-character filename limit: 34 Radirgy Noa motion files are too long for a
 *     FATX drive and are renamed to shorter names.
 *
 * Build (from Git Bash, maintainer only):
 *   MSYS_NO_PATHCONV=1 docker run --rm --label watchdog.max=300 --memory=1g \
 *     -v "<repo>:/p" ps2x-mingw:1 sh /p/tools/build.sh
 *
 * C99, no dependencies beyond Windows/CRT. Warnings clean with -Wall -Wextra.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

#ifndef _O_U16TEXT
#define _O_U16TEXT 0x20000
#endif

/* --- CRC-32 (zlib/IEEE, reflected, poly 0xEDB88320) ----------------------- */

static uint32_t crc32_table[256];
static int crc32_table_init_done = 0;

static void crc32_init(void) {
    uint32_t i;
    if (crc32_table_init_done) return;
    for (i = 0; i < 256; i++) {
        uint32_t c = i;
        int k;
        for (k = 0; k < 8; k++) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        crc32_table[i] = c;
    }
    crc32_table_init_done = 1;
}

static uint32_t crc32_buf(const uint8_t *buf, size_t len) {
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    crc32_init();
    for (i = 0; i < len; i++) {
        c = crc32_table[(c ^ buf[i]) & 0xFFu] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

/* --- Texture repair ------------------------------------------------------- */

#define TEX_EXPECTED_SIZE 262176u
#define TEX_CRC_DAMAGED   0xBEB7A5F2u
#define TEX_CRC_TAIL      0xDEABC881u /* CRC of bytes 0x20..end of damaged file */
#define TEX_CRC_REPAIRED  0x15D88CA6u

static const uint8_t TEX_GOOD_HEADER[32] = {
    0x58, 0x49, 0x42, 0x47, /* 'G','B','I','X' */
    0x00, 0x00, 0x00, 0x08,
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
    0x54, 0x52, 0x56, 0x50, /* 'P','V','R','T' */
    0x00, 0x04, 0x00, 0x08,
    0x00, 0x00, 0x55, 0x00,
    0x01, 0x00, 0x01, 0x00
};

static const wchar_t TEX_REL_PATH[] = L"chaosfield\\Stage1\\1_1boss_B_enjin.pvr";

typedef enum {
    TEX_OK_ALREADY = 0,
    TEX_OK_REPAIRED,
    TEX_OK_LEFT_ALONE, /* valid header, different data / not our case */
    TEX_ERR
} TexResult;

/* --- Rename map ----------------------------------------------------------- */

typedef struct {
    const wchar_t *dir;      /* relative directory, backslashes */
    const wchar_t *old_name; /* old file name */
    const wchar_t *new_name; /* new file name */
} RenameEntry;

static const RenameEntry RENAME_MAP[] = {
    {L"radirgy2\\stage03\\mboss", L"CANONATTACK_L_CON_HRC_canonattack_L_con.njm", L"CANONATTACK_L_CON_HRC_canonattack_L_co.njm"},
    {L"radirgy2\\stage03\\mboss", L"CANONATTACK_R_CON_HRC_canonattack_R_con.njm", L"CANONATTACK_R_CON_HRC_canonattack_R_co.njm"},
    {L"radirgy2\\stage03\\mboss", L"GATORINGATTACK_BASE_HRC_gatoringattack_null.njm", L"GATORINGATTACK_BASE_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage03\\mboss", L"GATORINGATTACK_L_CON_HRC_gatoringattack_L_con.njm", L"GATORINGATTACK_L_CON_HRC_gatoringattac.njm"},
    {L"radirgy2\\stage03\\mboss", L"GATORINGATTACK_R_CON_HRC_gatoringattack_R_con.njm", L"GATORINGATTACK_R_CON_HRC_gatoringattac.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSBATTLEMODE_BASE_HRC_transbattlemode_null.njm", L"TRANSBATTLEMODE_BASE_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSBATTLEMODE_L_CON_HRC_transbattlemode_L_con.njm", L"TRANSBATTLEMODE_L_CON_HRC_transbattlem.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSBATTLEMODE_R_CON_HRC_transbattlemode_R_con.njm", L"TRANSBATTLEMODE_R_CON_HRC_transbattlem.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode_null.njm", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSSPEEDMODE_L_CON_HRC_transspeedmode_L_con.njm", L"TRANSSPEEDMODE_L_CON_HRC_transspeedmod.njm"},
    {L"radirgy2\\stage03\\mboss", L"TRANSSPEEDMODE_R_CON_HRC_transspeedmode_R_con.njm", L"TRANSSPEEDMODE_R_CON_HRC_transspeedmod.njm"},
    {L"radirgy2\\stage04\\mboss", L"GATORINGATTACK_BASE_HRC_gatoringattack_null.njm", L"GATORINGATTACK_BASE_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage04\\mboss", L"GATORINGATTACK_LCON_HRC_gatoringattack_LCON.njm", L"GATORINGATTACK_LCON_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage04\\mboss", L"GATORINGATTACK_RCON_HRC_gatoringattack_RCON.njm", L"GATORINGATTACK_RCON_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSBATTLEMODE_BASE_HRC_transbattlemode_null.njm", L"TRANSBATTLEMODE_BASE_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSBATTLEMODE_LCON_HRC_transbattlemode_LCON.njm", L"TRANSBATTLEMODE_LCON_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSBATTLEMODE_RCON_HRC_transbattlemode_RCON.njm", L"TRANSBATTLEMODE_RCON_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode_null.njm", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSSPEEDMODE_LCON_HRC_transspeedmode_LCON.njm", L"TRANSSPEEDMODE_LCON_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage04\\mboss", L"TRANSSPEEDMODE_RCON_HRC_transspeedmode_RCON.njm", L"TRANSSPEEDMODE_RCON_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage05\\mboss", L"GATORINGATTACK_BASE_HRC_gatoringattack_null.njm", L"GATORINGATTACK_BASE_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage05\\mboss", L"GATORINGATTACK_WING_HRC_gatoringattack_WING.njm", L"GATORINGATTACK_WING_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage05\\mboss", L"TRANSBATTLEMODE_BASE_HRC_transbattlemode_null.njm", L"TRANSBATTLEMODE_BASE_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage05\\mboss", L"TRANSBATTLEMODE_D_HRC_transbattlemode_D.njm", L"TRANSBATTLEMODE_D_HRC_transbattlemode_.njm"},
    {L"radirgy2\\stage05\\mboss", L"TRANSBATTLEMODE_WING_HRC_transbattlemode_WING.njm", L"TRANSBATTLEMODE_WING_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage05\\mboss", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode_null.njm", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage05\\mboss", L"TRANSSPEEDMODE_WING_HRC_transspeedmode_WING.njm", L"TRANSSPEEDMODE_WING_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"GATORINGATTACK_BASE_HRC_gatoringattack_null.njm", L"GATORINGATTACK_BASE_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"GATORINGATTACK_WING_HRC_gatoringattack_WING.njm", L"GATORINGATTACK_WING_HRC_gatoringattack.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"TRANSBATTLEMODE_BASE_HRC_transbattlemode_null.njm", L"TRANSBATTLEMODE_BASE_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"TRANSBATTLEMODE_D_HRC_transbattlemode_D.njm", L"TRANSBATTLEMODE_D_HRC_transbattlemode_.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"TRANSBATTLEMODE_WING_HRC_transbattlemode_WING.njm", L"TRANSBATTLEMODE_WING_HRC_transbattlemo.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode_null.njm", L"TRANSSPEEDMODE_BASE_HRC_transspeedmode.njm"},
    {L"radirgy2\\stage05_dc\\mboss", L"TRANSSPEEDMODE_WING_HRC_transspeedmode_WING.njm", L"TRANSSPEEDMODE_WING_HRC_transspeedmode.njm"},
};

#define RENAME_COUNT (sizeof(RENAME_MAP) / sizeof(RENAME_MAP[0]))

/* --- Helpers -------------------------------------------------------------- */

static void set_wide_stdio(void) {
    /* Best-effort: make stdio emit UTF-16 so non-ASCII paths work. */
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);
}

static int file_exists(const wchar_t *path) {
    DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

static int dir_exists(const wchar_t *path) {
    DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

static size_t wcs_append(wchar_t *buf, size_t cap, size_t pos, const wchar_t *s) {
    size_t n;
    if (pos >= cap) return pos;
    n = wcslen(s);
    if (n > cap - 1 - pos) n = cap - 1 - pos;
    memcpy(buf + pos, s, n * sizeof(wchar_t));
    pos += n;
    buf[pos] = L'\0';
    return pos;
}

static void path_join2(wchar_t *out, size_t cap, const wchar_t *a, const wchar_t *b) {
    size_t pos = 0;
    size_t la;
    out[0] = L'\0';
    pos = wcs_append(out, cap, pos, a);
    la = wcslen(a);
    if (la > 0 && a[la - 1] != L'\\' && a[la - 1] != L'/') {
        pos = wcs_append(out, cap, pos, L"\\");
    }
    wcs_append(out, cap, pos, b);
}

static void path_join3(wchar_t *out, size_t cap, const wchar_t *a, const wchar_t *b, const wchar_t *c) {
    wchar_t tmp[32768];
    path_join2(tmp, sizeof(tmp) / sizeof(tmp[0]), a, b);
    path_join2(out, cap, tmp, c);
}

static int read_file_all(const wchar_t *path, uint8_t **buf_out, size_t *size_out) {
    FILE *f;
    long sz;
    uint8_t *buf;
    size_t got;

    *buf_out = NULL;
    *size_out = 0;
    f = _wfopen(path, L"rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    sz = ftell(f);
    if (sz < 0) { fclose(f); return 0; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return 0; }
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return 0; }
    got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (got != (size_t)sz) { free(buf); return 0; }
    *buf_out = buf;
    *size_out = (size_t)sz;
    return 1;
}

static void print_usage(void) {
    wprintf(L"Usage: sfa_fix.exe [--check] [game folder]\n");
    wprintf(L"\n");
    wprintf(L"Repairs a RAW-FILES copy of Sakura Flamingo Archives (Xbox 360).\n");
    wprintf(L"  --check   Report what would be done, change nothing.\n");
    wprintf(L"  [folder]  Game folder containing default.xex (or drag-and-drop it onto the exe).\n");
    wprintf(L"\n");
    wprintf(L"If no folder is given, the exe's folder or current directory is used when it contains default.xex.\n");
}

/* --- Texture fix ---------------------------------------------------------- */

static TexResult fix_texture(const wchar_t *game_dir, int check, int *changed, int *ok_flag) {
    wchar_t path[32768];
    wchar_t bak[32768];
    uint8_t *buf = NULL;
    size_t size = 0;
    uint32_t crc_full, crc_tail;
    FILE *f;
    size_t wrote;
    uint8_t *verify = NULL;
    size_t vsize = 0;
    uint32_t crc_verify;

    *changed = 0;
    *ok_flag = 0;
    path_join2(path, 32768, game_dir, TEX_REL_PATH);

    if (!file_exists(path)) {
        wprintf(L"[texture] MISSING: %ls\n", TEX_REL_PATH);
        wprintf(L"          File not found; cannot verify/repair.\n");
        return TEX_ERR;
    }

    if (!read_file_all(path, &buf, &size)) {
        wprintf(L"[texture] ERROR: could not read %ls\n", TEX_REL_PATH);
        return TEX_ERR;
    }

    if (size != (size_t)TEX_EXPECTED_SIZE) {
        wprintf(L"[texture] unexpected size (%lu bytes), not changed: %ls\n",
                (unsigned long)size, TEX_REL_PATH);
        free(buf);
        *ok_flag = 1; /* not our damaged case; leave alone, not a failure per spec */
        return TEX_OK_LEFT_ALONE;
    }

    crc_full = crc32_buf(buf, size);
    if (crc_full == TEX_CRC_REPAIRED) {
        wprintf(L"[texture] already repaired / intact: %ls\n", TEX_REL_PATH);
        free(buf);
        *ok_flag = 1;
        return TEX_OK_ALREADY;
    }

    crc_tail = crc32_buf(buf + 0x20, size - 0x20);
    if (crc_tail == TEX_CRC_TAIL) {
        if (check) {
            wprintf(L"[texture] WOULD REPAIR (damaged header, CRC %08X): %ls\n", crc_full, TEX_REL_PATH);
            free(buf);
            *changed = 1;
            return TEX_OK_REPAIRED;
        }

        /* Backup original if .bak does not exist. */
        wcscpy(bak, path);
        wcscat(bak, L".bak");
        if (!file_exists(bak)) {
            if (!CopyFileW(path, bak, FALSE)) {
                wprintf(L"[texture] ERROR: could not create backup: %ls\n", bak);
                free(buf);
                return TEX_ERR;
            }
            wprintf(L"[texture] backup created: %ls.bak\n", TEX_REL_PATH);
        } else {
            wprintf(L"[texture] backup already exists: %ls.bak\n", TEX_REL_PATH);
        }

        /* Write header in place (bytes 0..31 only). */
        f = _wfopen(path, L"r+b");
        if (!f) {
            wprintf(L"[texture] ERROR: could not open for writing: %ls\n", TEX_REL_PATH);
            free(buf);
            return TEX_ERR;
        }
        wrote = fwrite(TEX_GOOD_HEADER, 1, sizeof(TEX_GOOD_HEADER), f);
        if (wrote != sizeof(TEX_GOOD_HEADER) || fflush(f) != 0) {
            fclose(f);
            wprintf(L"[texture] ERROR: failed writing header: %ls\n", TEX_REL_PATH);
            /* attempt restore */
            CopyFileW(bak, path, FALSE);
            free(buf);
            return TEX_ERR;
        }
        fclose(f);

        /* Verify. */
        if (!read_file_all(path, &verify, &vsize)) {
            wprintf(L"[texture] ERROR: could not re-read for verification: %ls\n", TEX_REL_PATH);
            CopyFileW(bak, path, FALSE);
            free(buf);
            return TEX_ERR;
        }
        crc_verify = crc32_buf(verify, vsize);
        free(verify);
        if (crc_verify != TEX_CRC_REPAIRED) {
            wprintf(L"[texture] ERROR: verification failed (CRC %08X), restoring backup: %ls\n", crc_verify, TEX_REL_PATH);
            CopyFileW(bak, path, FALSE);
            free(buf);
            return TEX_ERR;
        }

        wprintf(L"[texture] repaired: %ls (CRC %08X -> %08X)\n", TEX_REL_PATH, crc_full, crc_verify);
        free(buf);
        *changed = 1;
        *ok_flag = 1;
        return TEX_OK_REPAIRED;
    }

    if (size >= 0x14 && memcmp(buf + 0x10, "TRVP", 4) == 0) {
        wprintf(L"[texture] valid header, different data: left alone (CRC %08X): %ls\n", crc_full, TEX_REL_PATH);
        free(buf);
        *ok_flag = 1;
        return TEX_OK_LEFT_ALONE;
    }

    wprintf(L"[texture] unknown content: not changed (CRC %08X): %ls\n", crc_full, TEX_REL_PATH);
    free(buf);
    return TEX_ERR;
}

/* --- Rename fix ----------------------------------------------------------- */

typedef struct {
    int done;
    int already;
    int missing;
    int errors;
} RenameStats;

static void fix_renames(const wchar_t *game_dir, int check, RenameStats *st) {
    size_t i;
    memset(st, 0, sizeof(*st));

    for (i = 0; i < RENAME_COUNT; i++) {
        const RenameEntry *e = &RENAME_MAP[i];
        wchar_t oldp[32768];
        wchar_t newp[32768];
        int olde, newe;

        path_join3(oldp, 32768, game_dir, e->dir, e->old_name);
        path_join3(newp, 32768, game_dir, e->dir, e->new_name);
        olde = file_exists(oldp);
        newe = file_exists(newp);

        if (olde && !newe) {
            if (check) {
                wprintf(L"[rename] WOULD RENAME: %ls\\%ls -> %ls\n", e->dir, e->old_name, e->new_name);
                st->done++;
            } else {
                if (MoveFileW(oldp, newp)) {
                    wprintf(L"[rename] renamed: %ls\\%ls -> %ls\n", e->dir, e->old_name, e->new_name);
                    st->done++;
                } else {
                    wprintf(L"[rename] ERROR: could not rename %ls\\%ls -> %ls (err=%lu)\n",
                            e->dir, e->old_name, e->new_name, (unsigned long)GetLastError());
                    st->errors++;
                }
            }
        } else if (newe) {
            wprintf(L"[rename] already renamed: %ls\\%ls\n", e->dir, e->new_name);
            st->already++;
            if (olde) {
                /* Both exist - unusual; report but count as already renamed/ok-ish. */
                wprintf(L"         note: old name also exists, left alone: %ls\\%ls\n", e->dir, e->old_name);
            }
        } else {
            /* old missing, new missing */
            wprintf(L"[rename] not found: %ls\\%ls\n", e->dir, e->old_name);
            st->missing++;
        }
    }
}

/* --- Game dir resolution -------------------------------------------------- */

static int has_default_xex(const wchar_t *dir) {
    wchar_t p[32768];
    path_join2(p, 32768, dir, L"default.xex");
    return file_exists(p);
}

static int get_exe_dir(wchar_t *out, size_t cap) {
    DWORD n = GetModuleFileNameW(NULL, out, (DWORD)cap);
    wchar_t *slash;
    if (n == 0 || n >= cap) return 0;
    slash = wcsrchr(out, L'\\');
    if (!slash) slash = wcsrchr(out, L'/');
    if (slash) *slash = L'\0';
    else out[0] = L'\0';
    return 1;
}

static int get_cwd_dir(wchar_t *out, size_t cap) {
    DWORD n = GetCurrentDirectoryW((DWORD)cap, out);
    return n > 0 && n < cap;
}

static int resolve_game_dir(int argc, wchar_t **argv, int *check, wchar_t *out, size_t cap) {
    int i;
    const wchar_t *arg_dir = NULL;
    *check = 0;

    for (i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"--check") == 0) {
            *check = 1;
        } else if (argv[i][0] == L'-') {
            wprintf(L"Unknown option: %ls\n", argv[i]);
            return 0;
        } else if (!arg_dir) {
            arg_dir = argv[i];
        } else {
            wprintf(L"Too many arguments.\n");
            return 0;
        }
    }

    if (arg_dir) {
        wcsncpy(out, arg_dir, cap - 1);
        out[cap - 1] = L'\0';
        /* Strip trailing slashes */
        {
            size_t len = wcslen(out);
            while (len > 0 && (out[len - 1] == L'\\' || out[len - 1] == L'/')) {
                out[len - 1] = L'\0';
                len--;
            }
        }
        return 1;
    }

    /* No folder argument: exe dir if has default.xex, else cwd if has default.xex */
    if (get_exe_dir(out, cap) && has_default_xex(out)) return 1;
    if (get_cwd_dir(out, cap) && has_default_xex(out)) return 1;

    out[0] = L'\0';
    return 0;
}

/* --- main ----------------------------------------------------------------- */

static int should_pause(void) {
    /* Pause when this process owns the console window (started from Explorer by
     * double-click or drag-and-drop). When run from cmd/PowerShell/Git Bash the
     * console outlives us and pausing would be annoying. */
    DWORD ids[4];
    return GetConsoleProcessList(ids, 4) == 1;
}

int wmain(int argc, wchar_t **argv) {
    wchar_t game_dir[32768];
    int check = 0;
    int pause_at_end;
    int tex_changed = 0;
    int tex_ok = 0;
    TexResult tex_res;
    RenameStats rs;
    int overall_ok;

    set_wide_stdio();
    pause_at_end = should_pause();

    wprintf(L"sfa_fix - Sakura Flamingo Archives RAW-FILES fix tool\n");
    wprintf(L"=====================================================\n\n");

    if (!resolve_game_dir(argc, argv, &check, game_dir, 32768)) {
        print_usage();
        if (pause_at_end) {
            wprintf(L"\nPress Enter to close...");
            fflush(stdout);
            /* read from console */
            {
                int c;
                /* switch stdin back to wide text? we didn't change it. */
                c = getwchar();
                (void)c;
            }
        }
        return 1;
    }

    if (!dir_exists(game_dir)) {
        wprintf(L"ERROR: folder does not exist: %ls\n", game_dir);
        if (pause_at_end) { wprintf(L"\nPress Enter to close..."); fflush(stdout); getwchar(); }
        return 1;
    }

    if (!has_default_xex(game_dir)) {
        wprintf(L"ERROR: default.xex not found in: %ls\n", game_dir);
        wprintf(L"       Please provide the game folder that contains default.xex.\n");
        if (pause_at_end) { wprintf(L"\nPress Enter to close..."); fflush(stdout); getwchar(); }
        return 1;
    }

    wprintf(L"Game folder: %ls\n", game_dir);
    if (check) wprintf(L"Mode: --check (no changes will be made)\n");
    wprintf(L"\n");

    /* 1) Texture */
    wprintf(L"--- Texture fix ---\n");
    tex_res = fix_texture(game_dir, check, &tex_changed, &tex_ok);
    wprintf(L"\n");

    /* 2) Renames */
    wprintf(L"--- FATX filename renames ---\n");
    fix_renames(game_dir, check, &rs);
    wprintf(L"\n");

    /* Summary */
    wprintf(L"=== Summary ===\n");
    if (tex_res == TEX_OK_ALREADY) {
        wprintf(L"Texture: already repaired / intact\n");
    } else if (tex_res == TEX_OK_REPAIRED && check) {
        wprintf(L"Texture: would repair\n");
    } else if (tex_res == TEX_OK_REPAIRED) {
        wprintf(L"Texture: repaired\n");
    } else if (tex_res == TEX_OK_LEFT_ALONE) {
        wprintf(L"Texture: left alone (not the known damaged copy)\n");
    } else {
        wprintf(L"Texture: problem (see above)\n");
    }

    wprintf(L"Renames: %d %s, %d already renamed, %d not found",
            rs.done, check ? "would rename" : "renamed", rs.already, rs.missing);
    if (rs.errors > 0) wprintf(L", %d errors", rs.errors);
    wprintf(L"\n");

    /*
     * Exit 0 if everything is fine afterwards, 1 otherwise.
     * "Fine afterwards" means: texture is ok/repaired/valid-different (not error/unknown),
     * no rename errors, and no missing entries (old missing + new missing).
     * In --check mode, fine means no changes needed and no problems.
     */
    if (check) {
        overall_ok = (tex_res == TEX_OK_ALREADY || tex_res == TEX_OK_LEFT_ALONE) &&
                     (tex_changed == 0) && (rs.done == 0) && (rs.errors == 0) && (rs.missing == 0);
    } else {
        overall_ok = (tex_res == TEX_OK_ALREADY || tex_res == TEX_OK_REPAIRED || tex_res == TEX_OK_LEFT_ALONE) &&
                     (rs.errors == 0) && (rs.missing == 0);
    }

    if (overall_ok) {
        wprintf(L"\nResult: OK\n");
    } else {
        wprintf(L"\nResult: issues found (see above)\n");
    }

    if (pause_at_end) {
        wprintf(L"\nPress Enter to close...");
        fflush(stdout);
        getwchar();
    }

    return overall_ok ? 0 : 1;
}
