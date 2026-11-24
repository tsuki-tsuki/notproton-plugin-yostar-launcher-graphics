#ifndef NP_LAUNCHER_ROUTING_H
#define NP_LAUNCHER_ROUTING_H
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static int np_backend_valid(const char *s, int fex) {
    return s && (!strcmp(s,"dxmt") || !strcmp(s,"dxvk") || !strcmp(s,"wined3d") ||
                 (!fex && !strcmp(s,"d3dmetal")));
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

/* Resolve the current image through the prefix's actual drive mappings. Comparing
   file identity handles symlinks and filesystem case rules without basename matches. */
static int np_image_matches(const char *configured,const char *image,const char *prefix) {
    if (!configured || *configured!='/' || !image || !prefix || *prefix!='/') return 0;
    if (!strncmp(image,"\\??\\",4)) image+=4;
    char path[PATH_MAX];int n;
    if (!strncmp(image,"unix/",5) || !strncmp(image,"unix\\",5)) {
        n=snprintf(path,sizeof(path),"/%s",image+5);
    } else {
        if (!isalpha((unsigned char)image[0]) || image[1]!=':' || (image[2]!='\\' && image[2]!='/')) return 0;
        n=snprintf(path,sizeof(path),"%s/dosdevices/%c:%s",prefix,tolower((unsigned char)image[0]),image+2);
    }
    if (n<0 || n>=(int)sizeof(path)) return 0;
    for(char *p=path;*p;p++) if (*p=='\\') *p='/';
    struct stat a,b;
    return !stat(configured,&a) && !stat(path,&b) && S_ISREG(a.st_mode) &&
           a.st_dev==b.st_dev && a.st_ino==b.st_ino;
}
#endif
