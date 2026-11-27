/*
 * Minimal Tcl 8.3 C-API compatibility layer on top of Jim Tcl.
 * Only the subset used by Tux Racer 0.61 is provided.
 * Part of the Tux Racer Wii port (GPL v2, like Tux Racer).
 */
#ifndef TCL_JIM_COMPAT_H
#define TCL_JIM_COMPAT_H

#include <jim.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TCL_OK       JIM_OK
#define TCL_ERROR    JIM_ERR
#define TCL_RETURN   JIM_RETURN
#define TCL_BREAK    JIM_BREAK
#define TCL_CONTINUE JIM_CONTINUE

#define TCL_GLOBAL_ONLY  1
#define TCL_STRING_KEYS  0

#define TCL_STDIN  2
#define TCL_STDOUT 4
#define TCL_STDERR 8
#define TCL_WRITABLE 4

typedef void *ClientData;
typedef Jim_Interp Tcl_Interp;
typedef Jim_Obj Tcl_Obj;
typedef void *Tcl_Channel;

typedef int (Tcl_CmdProc)(ClientData cd, Tcl_Interp *ip, int argc, char *argv[]);
typedef void (Tcl_CmdDeleteProc)(ClientData cd);

Tcl_Interp *Tcl_CreateInterp(void);
int  Tcl_InterpDeleted(Tcl_Interp *ip);
void Tcl_CreateCommand(Tcl_Interp *ip, const char *name, Tcl_CmdProc *proc,
                       ClientData cd, Tcl_CmdDeleteProc *del);
void Tcl_AppendResult(Tcl_Interp *ip, ...);
void Tcl_SetResult(Tcl_Interp *ip, char *s, void *freeProc);
void Tcl_ResetResult(Tcl_Interp *ip);
const char *Tcl_GetStringResult(Tcl_Interp *ip);
void Tcl_SetObjResult(Tcl_Interp *ip, Tcl_Obj *obj);
Tcl_Obj *Tcl_NewBooleanObj(int v);
Tcl_Obj *Tcl_NewIntObj(int v);
Tcl_Obj *Tcl_NewStringObj(const char *s, int len);
int  Tcl_GetDouble(Tcl_Interp *ip, const char *s, double *out);
int  Tcl_GetInt(Tcl_Interp *ip, const char *s, int *out);
int  Tcl_GetBoolean(Tcl_Interp *ip, const char *s, int *out);
int  Tcl_SplitList(Tcl_Interp *ip, const char *list, int *argcPtr, char ***argvPtr);
char *Tcl_Merge(int argc, char **argv);
void Tcl_Free(char *p);
int  Tcl_EvalFile(Tcl_Interp *ip, const char *file);
int  Tcl_Eval(Tcl_Interp *ip, const char *script);
char *Tcl_GetVar(Tcl_Interp *ip, const char *name, int flags);
char *Tcl_SetVar(Tcl_Interp *ip, const char *name, const char *val, int flags);

/* ---- hash tables (string keys only) ---- */
typedef struct Tcl_HashEntry {
    struct Tcl_HashEntry *next;
    struct Tcl_HashTable *table;
    ClientData value;
    char *key;
} Tcl_HashEntry;

typedef struct Tcl_HashTable {
    Tcl_HashEntry **buckets;
    int numBuckets;
    int numEntries;
} Tcl_HashTable;

typedef struct Tcl_HashSearch {
    Tcl_HashTable *tablePtr;
    int nextIndex;
    Tcl_HashEntry *nextEntryPtr;
} Tcl_HashSearch;

void Tcl_InitHashTable(Tcl_HashTable *t, int keyType);
void Tcl_DeleteHashTable(Tcl_HashTable *t);
Tcl_HashEntry *Tcl_CreateHashEntry(Tcl_HashTable *t, const char *key, int *newPtr);
Tcl_HashEntry *Tcl_FindHashEntry(Tcl_HashTable *t, const char *key);
void Tcl_DeleteHashEntry(Tcl_HashEntry *e);
Tcl_HashEntry *Tcl_FirstHashEntry(Tcl_HashTable *t, Tcl_HashSearch *s);
Tcl_HashEntry *Tcl_NextHashEntry(Tcl_HashSearch *s);

#define Tcl_GetHashValue(e)      ((e)->value)
#define Tcl_SetHashValue(e, v)   ((e)->value = (ClientData)(v))
#define Tcl_GetHashKey(t, e)     ((e)->key)

#ifdef __cplusplus
}
#endif
#endif
