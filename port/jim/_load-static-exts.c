#include <jim.h>
#define EXT(n) extern int Jim_##n##Init(Jim_Interp *); if (Jim_##n##Init(interp) != JIM_OK) return JIM_ERR
int Jim_InitStaticExtensions(Jim_Interp *interp)
{
    EXT(aio); EXT(array); EXT(file); EXT(readdir); EXT(regexp); EXT(package);
    EXT(stdlib); EXT(tclcompat); EXT(glob);
    return JIM_OK;
}
