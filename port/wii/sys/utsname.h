#ifndef WII_SYS_UTSNAME_H
#define WII_SYS_UTSNAME_H
struct utsname {
    char sysname[16], nodename[16], release[16], version[16], machine[16];
};
int uname(struct utsname *u);
#endif
