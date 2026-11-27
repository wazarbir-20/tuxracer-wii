/* Hand-written Jim Tcl config for Wii (devkitPPC / newlib + libfat) */
#ifndef _JIMAUTOCONF_H
#define _JIMAUTOCONF_H
#define HAVE_DIRENT_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_UNISTD_H 1
#define HAVE_ISASCII 1
#define HAVE_DECL_ISINF 1
#define HAVE_DECL_ISNAN 1
#define HAVE_LONG_LONG 1
#define JIM_REGEXP 1
#define JIM_MATH_FUNCTIONS 1
#define JIM_VERSION 83
#define TCL_LIBRARY "/apps/tuxracer/lib"
#define TCL_PLATFORM_OS "wii"
#define TCL_PLATFORM_PLATFORM "unix"
#define TCL_PLATFORM_PATH_SEPARATOR ":"
#define jim_ext_aio 1
#define jim_ext_file 1
#define jim_ext_readdir 1
#define jim_ext_glob 1
#define jim_ext_regexp 1
#define jim_ext_package 1
#define jim_ext_array 1
#define jim_ext_stdlib 1
#define jim_ext_tclcompat 1
#endif
