#include "../routing.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void) {
 assert(!np_backend_valid("",0));assert(!np_backend_valid("auto",0));
 assert(np_backend_valid("dxmt",1));assert(!np_backend_valid("d3dmetal",1));
 assert(np_backend_valid("d3dmetal",0));assert(!np_backend_valid("unknown",0));
 char dir[]="/tmp/np-routing.XXXXXX";assert(mkdtemp(dir));
 char prefix[1024],dos[1024],file[1024],link[1024];
 snprintf(prefix,sizeof(prefix),"%s/pfx",dir);mkdir(prefix,0700);
 snprintf(dos,sizeof(dos),"%s/dosdevices",prefix);mkdir(dos,0700);
 snprintf(link,sizeof(link),"%s/z:",dos);assert(!symlink("/",link));
 snprintf(file,sizeof(file),"%s/Mod's Launcher.exe",dir);FILE *f=fopen(file,"w");assert(f);fclose(f);
 char image[2048];snprintf(image,sizeof(image),"Z:%s",file);for(char *s=image;*s;s++)if(*s=='/')*s='\\';
 assert(np_image_matches(file,image,prefix));
 assert(!np_image_matches("",image,prefix));assert(!np_image_matches(file,"C:\\other\\Mod's Launcher.exe",prefix));
 assert(!np_image_matches(file,"launcher.exe",prefix));
 char alias[1024];snprintf(alias,sizeof(alias),"%s/alias.exe",dir);assert(!symlink(file,alias));
 assert(np_image_matches(alias,image,prefix));
 uint16_t unicode[]={0x65e5,0x672c,0xd83c,0xdf19,0};char utf8[32];
 assert(np_utf16_utf8(unicode,4,utf8,sizeof(utf8)));assert(!strcmp(utf8,"日本🌙"));
 assert(!np_utf16_utf8(unicode,3,utf8,sizeof(utf8)));
 unlink(alias);unlink(file);unlink(link);rmdir(dos);rmdir(prefix);rmdir(dir);
 puts("routing policy tests passed");
}
