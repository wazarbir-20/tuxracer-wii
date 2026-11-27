/*
 * Tcl 8.3 C-API subset implemented with Jim Tcl (see tcl.h).
 * Part of the Tux Racer Wii port (GPL v2).
 */
#include <stdarg.h>
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>
#include "tcl.h"

extern int Jim_InitStaticExtensions(Jim_Interp *interp);

Tcl_Interp *Tcl_CreateInterp(void)
{
    Jim_Interp *ip = Jim_CreateInterp();
    extern Jim_Interp *tcl_compat_main_ip;
    tcl_compat_main_ip = ip;
    Jim_RegisterCoreCommands(ip);
    if (Jim_InitStaticExtensions(ip) != JIM_OK) {
        Jim_MakeErrorMessage(ip);
        fprintf(stderr, "Jim init: %s\n", Jim_String(Jim_GetResult(ip)));
    }
    return ip;
}

int Tcl_InterpDeleted(Tcl_Interp *ip) { (void)ip; return 0; }

/* ---- commands ---- */
typedef struct { Tcl_CmdProc *proc; ClientData cd; Tcl_CmdDeleteProc *del; } cmd_wrap_t;

static int cmd_trampoline(Jim_Interp *ip, int argc, Jim_Obj *const *argv)
{
    cmd_wrap_t *w = Jim_CmdPrivData(ip);
    char *stackv[32];
    char **cargv = argc < 31 ? stackv : malloc(sizeof(char *) * (argc + 1));
    int i, ret;
    for (i = 0; i < argc; i++)
        cargv[i] = strdup(Jim_String(argv[i]));
    cargv[argc] = NULL;
#ifdef WII_TRACE_TCL
    fprintf(stderr, "[tcl] %s %s\n", cargv[0], argc > 1 ? cargv[1] : "");
#endif
    wii_crumb("tcl command", cargv[0]);
    Jim_SetEmptyResult(ip);
    ret = w->proc(w->cd, ip, argc, cargv);
    for (i = 0; i < argc; i++) free(cargv[i]);
    if (cargv != stackv) free(cargv);
    return ret;
}

static void cmd_delete(Jim_Interp *ip, void *priv)
{
    cmd_wrap_t *w = priv;
    (void)ip;
    if (w->del) w->del(w->cd);
    free(w);
}

void Tcl_CreateCommand(Tcl_Interp *ip, const char *name, Tcl_CmdProc *proc,
                       ClientData cd, Tcl_CmdDeleteProc *del)
{
    cmd_wrap_t *w = malloc(sizeof *w);
    w->proc = proc; w->cd = cd; w->del = del;
    Jim_CreateCommand(ip, name, cmd_trampoline, w, cmd_delete);
}

/* ---- results ---- */
void Tcl_AppendResult(Tcl_Interp *ip, ...)
{
    va_list ap;
    const char *s;
    Jim_Obj *res = Jim_GetResult(ip);
    if (Jim_IsShared(res)) res = Jim_DuplicateObj(ip, res);
    va_start(ap, ip);
    while ((s = va_arg(ap, const char *)) != NULL)
        Jim_AppendString(ip, res, s, -1);
    va_end(ap);
    Jim_SetResult(ip, res);
}

void Tcl_SetResult(Tcl_Interp *ip, char *s, void *freeProc)
{
    (void)freeProc;
    Jim_SetResultString(ip, s ? s : "", -1);
}

void Tcl_ResetResult(Tcl_Interp *ip) { Jim_SetEmptyResult(ip); }

const char *Tcl_GetStringResult(Tcl_Interp *ip)
{
    return Jim_String(Jim_GetResult(ip));
}

void Tcl_SetObjResult(Tcl_Interp *ip, Tcl_Obj *obj) { Jim_SetResult(ip, obj); }

/* Objects are created on a dummy interp-less path: Jim needs an interp, so keep
 * the last created one. Tux Racer only ever has one interpreter. */
Jim_Interp *tcl_compat_main_ip;
static Jim_Interp *cur_ip(void)
{
    if (!tcl_compat_main_ip) Tcl_CreateInterp();
    return tcl_compat_main_ip;
}

Tcl_Obj *Tcl_NewBooleanObj(int v) { return Jim_NewIntObj(cur_ip(), v != 0); }
Tcl_Obj *Tcl_NewIntObj(int v)     { return Jim_NewIntObj(cur_ip(), v); }
Tcl_Obj *Tcl_NewStringObj(const char *s, int len)
{
    return Jim_NewStringObj(cur_ip(), s, len);
}

/* ---- conversions ---- */
static void conv_error(Tcl_Interp *ip, const char *what, const char *s)
{
    Tcl_AppendResult(ip, "expected ", what, " but got \"", s, "\"", (char *)NULL);
}

int Tcl_GetDouble(Tcl_Interp *ip, const char *s, double *out)
{
    char *end;
    double d;
    while (*s == ' ' || *s == '\t') s++;
    d = strtod(s, &end);
    if (end == s) { conv_error(ip, "floating-point number", s); return TCL_ERROR; }
    while (*end == ' ' || *end == '\t' || *end == '\n') end++;
    if (*end) { conv_error(ip, "floating-point number", s); return TCL_ERROR; }
    *out = d;
    return TCL_OK;
}

int Tcl_GetInt(Tcl_Interp *ip, const char *s, int *out)
{
    char *end;
    long v;
    while (*s == ' ' || *s == '\t') s++;
    v = strtol(s, &end, 0);
    if (end == s) { conv_error(ip, "integer", s); return TCL_ERROR; }
    while (*end == ' ' || *end == '\t' || *end == '\n') end++;
    if (*end) { conv_error(ip, "integer", s); return TCL_ERROR; }
    *out = (int)v;
    return TCL_OK;
}

int Tcl_GetBoolean(Tcl_Interp *ip, const char *s, int *out)
{
    static const char *t[] = { "1", "true", "yes", "on", NULL };
    static const char *f[] = { "0", "false", "no", "off", NULL };
    int i;
    for (i = 0; t[i]; i++) if (!strcasecmp(s, t[i])) { *out = 1; return TCL_OK; }
    for (i = 0; f[i]; i++) if (!strcasecmp(s, f[i])) { *out = 0; return TCL_OK; }
    if (Tcl_GetInt(ip, s, out) == TCL_OK) { *out = *out != 0; return TCL_OK; }
    conv_error(ip, "boolean", s);
    return TCL_ERROR;
}

/* Tcl treats backslash-newline (plus following blanks) between list elements
 * as a separator; Jim keeps it as a literal newline element. Normalize it. */
static char *fold_backslash_newlines(const char *s)
{
    char *out = malloc(strlen(s) + 1), *o = out;
    while (*s) {
        if (s[0] == '\\' && (s[1] == '\n' || (s[1] == '\r' && s[2] == '\n'))) {
            s += (s[1] == '\r') ? 3 : 2;
            while (*s == ' ' || *s == '\t') s++;
            *o++ = ' ';
        } else {
            *o++ = *s++;
        }
    }
    *o = 0;
    return out;
}

/* Returns one malloc'ed block: argv array followed by the strings. */
int Tcl_SplitList(Tcl_Interp *ip, const char *list, int *argcPtr, char ***argvPtr)
{
    char *folded = fold_backslash_newlines(list);
    Jim_Obj *lo = Jim_NewStringObj(ip, folded, -1);
    int n, i;
    size_t total;
    char **v, *p;

    free(folded);
    Jim_IncrRefCount(lo);
    n = Jim_ListLength(ip, lo);
    if (n < 0) { Jim_DecrRefCount(ip, lo); *argvPtr = NULL; return TCL_ERROR; }
    total = sizeof(char *) * (n + 1);
    for (i = 0; i < n; i++)
        total += strlen(Jim_String(Jim_ListGetIndex(ip, lo, i))) + 1;
    v = malloc(total);
    p = (char *)(v + n + 1);
    for (i = 0; i < n; i++) {
        const char *s = Jim_String(Jim_ListGetIndex(ip, lo, i));
        size_t l = strlen(s) + 1;
        memcpy(p, s, l);
        v[i] = p;
        p += l;
    }
    v[n] = NULL;
    Jim_DecrRefCount(ip, lo);
    *argcPtr = n;
    *argvPtr = v;
    return TCL_OK;
}

char *Tcl_Merge(int argc, char **argv)
{
    Jim_Interp *ip = cur_ip();
    Jim_Obj *lo = Jim_NewListObj(ip, NULL, 0);
    char *r;
    int i;
    Jim_IncrRefCount(lo);
    for (i = 0; i < argc; i++)
        Jim_ListAppendElement(ip, lo, Jim_NewStringObj(ip, argv[i], -1));
    r = strdup(Jim_String(lo));
    Jim_DecrRefCount(ip, lo);
    return r;
}

void Tcl_Free(char *p) { free(p); }

/* ---- evaluation ---- */
static int finish_eval(Tcl_Interp *ip, int ret)
{
    if (ret == JIM_ERR) {
        Jim_MakeErrorMessage(ip);
        return TCL_ERROR;
    }
    if (ret == JIM_RETURN || ret == JIM_EXIT) return TCL_OK;
    return ret;
}

int Tcl_EvalFile(Tcl_Interp *ip, const char *file)
{
    return finish_eval(ip, Jim_EvalFile(ip, file));
}

int Tcl_Eval(Tcl_Interp *ip, const char *script)
{
    return finish_eval(ip, Jim_Eval(ip, script));
}

/* Returned strings stay valid while the variable is unchanged (as in Tcl). */
char *Tcl_GetVar(Tcl_Interp *ip, const char *name, int flags)
{
    Jim_Obj *o;
    (void)flags;
    o = Jim_GetGlobalVariableStr(ip, name, JIM_NONE);
    return o ? (char *)Jim_String(o) : NULL;
}

char *Tcl_SetVar(Tcl_Interp *ip, const char *name, const char *val, int flags)
{
    (void)flags;
    if (Jim_SetGlobalVariableStr(ip, name, Jim_NewStringObj(ip, val, -1)) != JIM_OK)
        return NULL;
    return Tcl_GetVar(ip, name, flags);
}

/* ---- hash tables ---- */
static unsigned hash_str(const char *s)
{
    unsigned h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return h;
}

void Tcl_InitHashTable(Tcl_HashTable *t, int keyType)
{
    (void)keyType;
    t->numBuckets = 64;
    t->numEntries = 0;
    t->buckets = calloc(t->numBuckets, sizeof(Tcl_HashEntry *));
}

void Tcl_DeleteHashTable(Tcl_HashTable *t)
{
    int i;
    for (i = 0; i < t->numBuckets; i++) {
        Tcl_HashEntry *e = t->buckets[i], *n;
        for (; e; e = n) { n = e->next; free(e->key); free(e); }
    }
    free(t->buckets);
    t->buckets = NULL;
    t->numEntries = 0;
}

static void rehash(Tcl_HashTable *t)
{
    int nb = t->numBuckets * 4, i;
    Tcl_HashEntry **b = calloc(nb, sizeof *b);
    for (i = 0; i < t->numBuckets; i++) {
        Tcl_HashEntry *e = t->buckets[i], *n;
        for (; e; e = n) {
            unsigned h = hash_str(e->key) % nb;
            n = e->next;
            e->next = b[h];
            b[h] = e;
        }
    }
    free(t->buckets);
    t->buckets = b;
    t->numBuckets = nb;
}

Tcl_HashEntry *Tcl_FindHashEntry(Tcl_HashTable *t, const char *key)
{
    Tcl_HashEntry *e = t->buckets[hash_str(key) % t->numBuckets];
    for (; e; e = e->next)
        if (!strcmp(e->key, key)) return e;
    return NULL;
}

Tcl_HashEntry *Tcl_CreateHashEntry(Tcl_HashTable *t, const char *key, int *newPtr)
{
    Tcl_HashEntry *e = Tcl_FindHashEntry(t, key);
    unsigned h;
    if (e) { if (newPtr) *newPtr = 0; return e; }
    if (t->numEntries >= t->numBuckets * 3) rehash(t);
    h = hash_str(key) % t->numBuckets;
    e = calloc(1, sizeof *e);
    e->key = strdup(key);
    e->table = t;
    e->next = t->buckets[h];
    t->buckets[h] = e;
    t->numEntries++;
    if (newPtr) *newPtr = 1;
    return e;
}

void Tcl_DeleteHashEntry(Tcl_HashEntry *e)
{
    Tcl_HashTable *t = e->table;
    Tcl_HashEntry **pp = &t->buckets[hash_str(e->key) % t->numBuckets];
    while (*pp && *pp != e) pp = &(*pp)->next;
    if (*pp) *pp = e->next;
    t->numEntries--;
    free(e->key);
    free(e);
}

Tcl_HashEntry *Tcl_NextHashEntry(Tcl_HashSearch *s)
{
    Tcl_HashEntry *e;
    while (!s->nextEntryPtr) {
        if (s->nextIndex >= s->tablePtr->numBuckets) return NULL;
        s->nextEntryPtr = s->tablePtr->buckets[s->nextIndex++];
    }
    e = s->nextEntryPtr;
    s->nextEntryPtr = e->next;
    return e;
}

Tcl_HashEntry *Tcl_FirstHashEntry(Tcl_HashTable *t, Tcl_HashSearch *s)
{
    s->tablePtr = t;
    s->nextIndex = 0;
    s->nextEntryPtr = NULL;
    return Tcl_NextHashEntry(s);
}
