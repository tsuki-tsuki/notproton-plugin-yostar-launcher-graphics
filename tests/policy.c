#include "../routing.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void) {
 const char *launchers[]={"StellaSora_JP_Gamelauncher.exe","BlueArchive_JP_Gamelauncher.exe","AZUPRO_JP_Gamelauncher.exe"};
 for(unsigned i=0;i<3;i++) {
  char image[512];snprintf(image,sizeof(image),"C:\\YostarGames\\%.*s\\%s",(int)(strlen(launchers[i])-4),launchers[i],launchers[i]);
  assert(np_yostar_dxmt(image,"d3dmetal","1"));
  assert(!np_yostar_dxmt(image,"dxmt","1"));
  assert(!np_yostar_dxmt(image,"d3dmetal",NULL));
  assert(!np_yostar_dxmt(image,"d3dmetal","0"));
 }
 assert(np_yostar_dxmt("Z:/games/yostargames/bluearchive_jp_gamelauncher/bluearchive_jp_gamelauncher.EXE","d3dmetal","1"));
 assert(!np_yostar_dxmt("BlueArchive.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("StellaSora.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("AzurPromiliaJP.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Uninstall AZUPRO_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("other_BlueArchive_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(np_yostar_dxmt("Z:/YostarGames/Future_JP_Gamelauncher/Future_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/OtherGames/BlueArchive_JP_Gamelauncher/BlueArchive_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/YostarGames/BlueArchive_JP_Gamelauncher/resources/BlueArchive_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/YostarGames/BlueArchive_JP_Gamelauncher/Uninstall BlueArchive_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/NotYostarGames/BlueArchive_JP_Gamelauncher/BlueArchive_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(np_yostar_dxmt("\\??\\Z:\\games\\YOSTARGAMES\\Test_JP_Gamelauncher\\Test_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/YostarGames/Other_JP_Gamelauncher/Test_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt("Z:/YostarGames/_JP_Gamelauncher/_JP_Gamelauncher.exe","d3dmetal","1"));
 assert(!np_yostar_dxmt(NULL,"d3dmetal","1"));
 assert(!np_yostar_dxmt(launchers[0],NULL,"1"));
 uint16_t unicode[]={0x65e5,0x672c,0xd83c,0xdf19,0};char utf8[32];
 assert(np_utf16_utf8(unicode,4,utf8,sizeof(utf8)));assert(!strcmp(utf8,"日本🌙"));
 assert(!np_utf16_utf8(unicode,3,utf8,sizeof(utf8)));

 puts("routing policy tests passed");
}
