#include <windows.h>
#include <stdio.h>
#include <d3d11.h>
static void report(const char *role) {
 char s[32768], p[MAX_PATH];
 GetEnvironmentVariableA("CX_GRAPHICS_BACKEND",s,sizeof(s)); printf("%s requested=%s\n",role,s);
 const char *mods[]={"dxgi.dll","d3d11.dll"};
 for(int i=0;i<2;i++){HMODULE h=LoadLibraryA(mods[i]); if(h){GetModuleFileNameA(h,p,sizeof(p));IMAGE_DOS_HEADER *dh=(void*)h; IMAGE_NT_HEADERS *nh=(void*)((char*)h+dh->e_lfanew); printf("%s %s=%s stamp=%08lx image=%08lx\n",role,mods[i],p,nh->FileHeader.TimeDateStamp,nh->OptionalHeader.SizeOfImage);}else printf("%s %s error=%lu\n",role,mods[i],GetLastError());}
 fflush(stdout);
}
int main(int argc,char **argv){
 printf("startup D3D11 import=%p\n",D3D11CreateDevice);
 report(argc>1?"child":"parent");
 if(argc>1)return 0;
 char self[MAX_PATH],cmd[1024];GetModuleFileNameA(NULL,self,sizeof(self));
 char *slash=strrchr(self,'\\');if(!slash)return 2;strcpy(slash+1,"game.exe");
 snprintf(cmd,sizeof(cmd),"\"%s\" child",self);
 STARTUPINFOA si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
 if(!CreateProcessA(NULL,cmd,NULL,NULL,TRUE,0,NULL,NULL,&si,&pi)){printf("create error=%lu\n",GetLastError());return 1;}
 WaitForSingleObject(pi.hProcess,30000);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 0;
}
