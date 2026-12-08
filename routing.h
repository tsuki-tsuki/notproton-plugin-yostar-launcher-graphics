#ifndef NP_LAUNCHER_ROUTING_H
#define NP_LAUNCHER_ROUTING_H
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* Match .../YostarGames/<name>_JP_Gamelauncher/<name>_JP_Gamelauncher.exe.
   Equal folder/image stems avoid matching uninstallers and nested resources. */
static int np_yostar_dxmt(const char *image,const char *backend,const char *enabled) {
    if (!image || !backend || strcmp(backend,"d3dmetal") || !enabled || strcmp(enabled,"1")) return 0;
    const char *name=image,*folder=NULL,*parent=NULL;
    for(const char *p=image;*p;p++) if(*p=='/' || *p=='\\') {
        parent=folder;folder=name;name=p+1;
    }
    if(!parent || !folder || !*name) return 0;
    size_t parent_len=(size_t)(folder-parent-1), folder_len=(size_t)(name-folder-1), len=strlen(name);
    const char suffix[]="_JP_Gamelauncher";
    size_t tail=sizeof(suffix)-1;
    return parent_len==11 && !strncasecmp(parent,"YostarGames",11) &&
           folder_len>tail && len==folder_len+4 && !strcasecmp(name+folder_len,".exe") &&
           !strncasecmp(folder+folder_len-tail,suffix,tail) && !strncasecmp(folder,name,folder_len);
}

static int np_utf16_utf8(const uint16_t *s, size_t n, char *out, size_t cap) {
    size_t used=0;
    for (size_t i=0;i<n;i++) {
        uint32_t c=s[i];
        if (c>=0xd800 && c<=0xdbff) {
            if (++i>=n || s[i]<0xdc00 || s[i]>0xdfff) return 0;
            c=0x10000+((c-0xd800)<<10)+(s[i]-0xdc00);
        } else if (c>=0xdc00 && c<=0xdfff) return 0;
        unsigned bytes=c<0x80?1:c<0x800?2:c<0x10000?3:4;
        if (!c || used+bytes>=cap) return 0;
        if (bytes==1) out[used++]=(char)c;
        else {
            out[used++]=(char)((bytes==2?0xc0:bytes==3?0xe0:0xf0)|(c>>(6*(bytes-1))));
            for(unsigned j=bytes-1;j;j--) out[used++]=(char)(0x80|((c>>(6*(j-1)))&0x3f));
        }
    }
    if (used>=cap) return 0;
    out[used]=0;return 1;
}

#endif
