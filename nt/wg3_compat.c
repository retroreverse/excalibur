/* Worldgroup 3.x NT compatibility wrappers for Excalibur! (XCLIBUR.DLL). */
#include "gcomm.h"
#include "majorbbs.h"
#include "excalibr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compile-time verification of packed on-disk Btrieve record sizes. */
typedef char check_player_size[sizeof(struct player) == 272 ? 1 : -1];
typedef char check_xmsg_size[sizeof(struct xmsg) == 479 ? 1 : -1];
typedef char check_city_size[sizeof(struct city) == 38 ? 1 : -1];
typedef char check_county_size[sizeof(struct county) == 30 ? 1 : -1];
typedef char check_court_size[sizeof(struct court) == 1367 ? 1 : -1];
typedef char check_penalty_size[sizeof(struct penalty) == 42 ? 1 : -1];
typedef char check_news_size[sizeof(struct news) == 165 ? 1 : -1];

static char btv_scratch[4096];

/* Open a Btrieve database through the Worldgroup 3.x NT DFA layer. */
DFAFILE *opnbtv(char *fn, int sz) {
    return dfaOpen(fn, (USHORT)sz, NULL);
}

/* Select the active DFA file handle for subsequent Btrieve calls. */
void setbtv(DFAFILE *fp) {
    dfaSetBlk(fp);
}

/* Restore the previously active DFA file handle. */
void rstbtv(void) {
    dfaRstBlk();
}

/* Return the absolute position of the currently selected record. */
long absbtv(void) {
    return dfaAbs();
}

/* Fetch the record at an absolute position through DFA. */
void gabbtv(void *buf, long pos, int key) {
    dfaGetAbs(buf != NULL ? buf : (void *)btv_scratch, pos, (SHORT)key);
}

/* Insert a new fixed-length record into the active DFA file. */
void insbtv(void *buf) {
    dfaInsert(buf);
}

/* Insert a record returning status instead of aborting on duplicate key. */
int dinsbtv(void *buf) {
    return dfaInsertDup(buf);
}

/* Update the current record in the active DFA file. */
void updbtv(void *buf) {
    dfaUpdate(buf);
}

/* Update the current record returning status instead of aborting on duplicate key. */
int dupdbtv(void *buf) {
    return dfaUpdateDup(buf);
}

/* Delete the current record from the active DFA file. */
void delbtv(void) {
    dfaDelete();
}

/* Close a DFA file handle (NULL-safe). */
void clsbtv(DFAFILE *fp) {
    if (fp != NULL) {
        dfaClose(fp);
    }
}

/* Low-level key-only query matching DOS qrybtv(key, knum, op). */
int qrybtv(void *key, int knum, int op) {
    return dfaQuery(key, (SHORT)knum, (USHORT)op);
}

/* Low-level next/previous key-only query matching DOS qnpbtv(op). */
int qnpbtv(int op) {
    return dfaQueryNP((USHORT)op);
}

/* Position the DFA cursor equal to the key without copying a record. */
int qeqbtv(void *key, int knum) {
    return dfaQueryEQ(key, (SHORT)knum);
}

/* Position the DFA cursor above the key without copying a record. */
int qgtbtv(void *key, int knum) {
    return dfaQueryGT(key, (SHORT)knum);
}

/* Position the DFA cursor below the key without copying a record. */
int qltbtv(void *key, int knum) {
    return dfaQueryLT(key, (SHORT)knum);
}

/* Position the DFA cursor at the low end of the index without copying a record. */
int qlobtv(int knum) {
    return dfaQueryLO((SHORT)knum);
}

/* Low-level get matching DOS getbtv(buf, key, knum, op) with NULL-safe buffer. */
void getbtv(void *buf, void *key, int knum, int op) {
    dfaGetLock(buf != NULL ? buf : (void *)btv_scratch, key, (SHORT)knum, (USHORT)op, 0);
}

/* Low-level acquire matching DOS obtbtv(buf, key, knum, op) with NULL-safe buffer. */
int obtbtv(void *buf, void *key, int knum, int op) {
    return dfaAcqLock(buf != NULL ? buf : (void *)btv_scratch, key, (SHORT)knum, (USHORT)op, 0);
}

/* Low-level acquire next/previous matching DOS anpbtv(buf, op) with NULL-safe buffer. */
int anpbtv(void *buf, int op) {
    return dfaAcqNPLock(buf != NULL ? buf : (void *)btv_scratch, 1, (USHORT)op, 0);
}

#ifdef __cplusplus
}
#endif
