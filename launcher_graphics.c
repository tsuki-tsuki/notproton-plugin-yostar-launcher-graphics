#include "routing.h"
#include <crt_externs.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h>

/* This plugin never writes CX_GRAPHICS_BACKEND. Children inherit the original
   session choice and CrossOver resolves their own DLL search paths normally. */
static char *environment(const char *name) {
    size_t n=strlen(name);
    for(char **e=*_NSGetEnviron();e&&*e;e++)
        if (!strncmp(*e,name,n) && (*e)[n]=='=') return *e+n+1;
    return NULL;
}
static int ready;
static _Thread_local int resolving;
static int current_matches(void) {
    void *(*get_teb)(void)=dlsym(RTLD_DEFAULT,"NtCurrentTeb");
    unsigned char *teb=get_teb?get_teb():NULL;
    unsigned char *peb=teb?*(void **)(teb+0x60):NULL;
    unsigned char *params=peb?*(void **)(peb+0x20):NULL;
    if (!params) return 0;
    unsigned bytes=*(uint16_t *)(params+0x60);
    const uint16_t *image=*(void **)(params+0x68);
    char path[PATH_MAX];
    return image && !(bytes&1) && np_utf16_utf8(image,bytes/2,path,sizeof(path)) &&
           np_yostar_dxmt(path,environment("CX_GRAPHICS_BACKEND"),environment("YOSTAR_LAUNCHER_DXMT"));
}
static const char *selected(void) {
    if (!current_matches()) return NULL;
    const char *root=environment("CX_ROOT");
    char path[PATH_MAX];
    if (!root || root[0]!='/') return NULL;
#ifdef __arm64__
    const char *arch="aarch64";
#else
    const char *arch="x86_64";
#endif
    const char *dlls[]={"dxgi.dll","d3d11.dll"};
    for(unsigned i=0;i<2;i++) {
        int n=snprintf(path,sizeof(path),"%s/lib/dxmt/%s-windows/%s",root,arch,dlls[i]);
        if(n<0 || (size_t)n>=sizeof(path) || access(path,R_OK)) return NULL;
    }
    return "dxmt";
}

/* Rosetta: CrossOver asks getenv during cxcompatdb initialization. Interpose only
   this key for the matching image; do not mutate either Unix or Windows env. */
static char *backend_getenv(const char *name) {
    if (ready && !strcmp(name,"CX_GRAPHICS_BACKEND") && !resolving) {
        resolving=1;const char *s=selected();resolving=0;
        if(s) return (char *)s;
    }
    return environment(name);
}
__attribute__((used,section("__DATA,__interpose")))
static struct {const void *replacement,*original;} interpose={backend_getenv,getenv};

__attribute__((constructor)) static void initialize(void) {
    resolving=1;resolving=0; /* Initialize TLS before interposing loader lookups. */
    ready=1;
#ifdef __arm64__
    /* FEX's npload runs after cxcompatdb initialization but before the guest
       imports DXGI/D3D11. Use the same Wine export as CrossOver's backend
       selector to prepend DXMT for this process, leaving inherited env intact. */
    if (selected()) {
        void (*prepend)(const char *)=dlsym(RTLD_DEFAULT,"prepend_dll_path");
        const char *root=environment("CX_ROOT");
        static char path[PATH_MAX]; /* Wine retains this pointer. */
        int n=snprintf(path,sizeof(path),"%s/lib/dxmt",root);
        if(prepend && n>0 && (size_t)n<sizeof(path)) prepend(path);
    }
#endif
}
