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
#ifndef __aarch64__
static _Thread_local int resolving;
#endif
static int current_matches(void) {
    const char *target=environment("NOTPROTON_LAUNCH_EXECUTABLE");
    if (!target || !*target) return 0;
    void *(*get_teb)(void)=dlsym(RTLD_DEFAULT,"NtCurrentTeb");
    unsigned char *teb=get_teb?get_teb():NULL;
    unsigned char *peb=teb?*(void **)(teb+0x60):NULL;
    unsigned char *params=peb?*(void **)(peb+0x20):NULL;
    if (!params) return 0;
    unsigned bytes=*(uint16_t *)(params+0x60);
    const uint16_t *image=*(void **)(params+0x68);
    char path[PATH_MAX];
    return image && !(bytes&1) && np_utf16_utf8(image,bytes/2,path,sizeof(path)) &&
           np_image_matches(target,path,environment("WINEPREFIX"));
}
static int backend_path(const char *backend,char *out,size_t cap) {
    const char *root=environment("CX_ROOT");
    if (!root || *root!='/') return 0;
    const char *dir=!strcmp(backend,"wined3d")?"lib/wine":!strcmp(backend,"dxmt")?"lib/dxmt":"lib/dxvk";
    if (!strcmp(backend,"d3dmetal")) {
        const char *version=environment("CX_GRAPHICS_BACKEND_VERSION");
        dir=version&&!strcmp(version,"3")?"lib/apple_gptk3/wine":"lib/apple_gptk/wine";
    }
    int n=snprintf(out,cap,"%s/%s",root,dir);
    if(n<0 || (size_t)n>=cap) return 0;
    if (!access(out,R_OK|X_OK)) return 1;
    if (!strcmp(backend,"d3dmetal") && (!environment("CX_GRAPHICS_BACKEND_VERSION") ||
        strcmp(environment("CX_GRAPHICS_BACKEND_VERSION"),"3"))) {
        n=snprintf(out,cap,"%s/lib64/apple_gptk/wine",root);
        return n>0 && (size_t)n<cap && !access(out,R_OK|X_OK);
    }
    return 0;
}
static const char *selected(void) {
    const char *s=environment("NOTPROTON_LAUNCHER_GRAPHICS");
#ifdef __aarch64__
    const int fex=1;
#else
    const int fex=0;
#endif
    char path[PATH_MAX];
    return np_backend_valid(s,fex) && current_matches() && backend_path(s,path,sizeof(path)) ? s:NULL;
}

#ifndef __aarch64__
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
#endif

__attribute__((constructor)) static void initialize(void) {
#ifndef __aarch64__
    resolving=1;resolving=0; /* Initialize TLS before interposing loader lookups. */
#endif
    ready=1;
#ifdef __aarch64__
    /* FEX's plugin-pt3 npload runs after backend selection, before the guest's
       graphics imports. Prepend a process-local path instead of changing env. */
    const char *s=selected();char path[PATH_MAX];
    void (*prepend)(const char *)=dlsym(RTLD_DEFAULT,"prepend_dll_path");
    if(!s || !prepend || !backend_path(s,path,sizeof(path))) return;
    if(!strcmp(s,"dxvk")) {
        char vk[PATH_MAX];int n=snprintf(vk,sizeof(vk),"%s/lib/vkd3d-proton",environment("CX_ROOT"));
        if(n>0 && n<(int)sizeof(vk) && !access(vk,R_OK|X_OK)) {
            char *owned=strdup(vk);if(owned)prepend(owned);
        }
    }
    char *owned=strdup(path);if(!owned)return;
    prepend(owned); /* ntdll retains the pointer for this process's lifetime. */
    setenv("CX_ACTIVE_GRAPHICS_BACKEND",s,1);
#endif
}
