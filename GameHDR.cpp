#include <stdlib.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>

static wchar_t iniPath[MAX_PATH];
static wchar_t games[4096];

// 每次扫描前刷新名单，前台窗口回调复用最近一次的结果。
static bool loadGames() {
  DWORD n=GetPrivateProfileSectionW(L"Games",games,_countof(games),iniPath);
  if(n==_countof(games)-2) return false;
  if(!n) games[0]=0;
  for(auto entry=games;*entry;entry+=wcslen(entry)+1){
    auto eq=wcschr(entry,L'=');
    if(!eq || eq==entry || (wcscmp(eq+1,L"1") && wcscmp(eq+1,L"0"))) return false;
  }
  return true;
}

static bool game(const wchar_t* name) {
  if(!games[0]) return !_wcsicmp(name,L"TslGame.exe");
  for(auto entry=games;*entry;entry+=wcslen(entry)+1){
    auto eq=wcschr(entry,L'=');
    if(eq && eq[1]==L'1' && CompareStringOrdinal(entry,int(eq-entry),name,-1,TRUE)==CSTR_EQUAL) return true;
  }
  return false;
}

// 只需等待一款游戏退出，随后重新检查是否还有其他游戏。
static int scan(HANDLE& watch) {
  HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
  if(snap==INVALID_HANDLE_VALUE) return -1;
  PROCESSENTRY32 e{};
  e.dwSize=sizeof(e);
  int result=-1;
  for(BOOL more=Process32First(snap,&e);more;more=Process32Next(snap,&e)){
    if(!game(e.szExeFile)) continue;
    watch=OpenProcess(SYNCHRONIZE,FALSE,e.th32ProcessID);
    result=1;
    break;
  }
  if(result<0 && GetLastError()==ERROR_NO_MORE_FILES) result=0;
  CloseHandle(snap);
  return result;
}

static wchar_t monitor[128];
static LONG display(int playing,char* state) {
  UINT32 n,m;
  LONG err=GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&n,&m);
  if(err) return err;
  DISPLAYCONFIG_PATH_INFO paths[32];
  DISPLAYCONFIG_MODE_INFO modes[128];
  if(n>_countof(paths)||m>_countof(modes)) return ERROR_INSUFFICIENT_BUFFER;
  err=QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&n,paths,&m,modes,nullptr);
  if(err) return err;
  for(UINT32 i=0;i<n;i++) {
    auto& t=paths[i].targetInfo;
    DISPLAYCONFIG_TARGET_DEVICE_NAME name{};
    name.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(name),t.adapterId,t.id};
    if(DisplayConfigGetDeviceInfo(&name.header) || wcscmp(name.monitorFriendlyDeviceName,monitor)) continue;
    DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 c{};
    c.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2,sizeof(c),t.adapterId,t.id};
    err=DisplayConfigGetDeviceInfo(&c.header);
    if(err) return err;
    if(!c.highDynamicRangeSupported) return ERROR_NOT_SUPPORTED;
    sprintf_s(state,160,"Playing=%d Display=%u HDR=%u Active=%d",playing,t.id,c.highDynamicRangeUserEnabled,c.activeColorMode==DISPLAYCONFIG_ADVANCED_COLOR_MODE_HDR);
    if(playing>=0 && playing!=int(c.highDynamicRangeUserEnabled)){
      DISPLAYCONFIG_SET_HDR_STATE set{};
      set.header={DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE,sizeof(set),t.adapterId,t.id};
      set.enableHdr=playing!=0;
      err=DisplayConfigSetDeviceInfo(&set.header);
      if(!err) strcat_s(state,160," switching");
    }
    return err;
  }
  return ERROR_NOT_FOUND;
}

static bool changed=false,playingNow=false;
static void CALLBACK foreground(HWINEVENTHOOK,DWORD,HWND window,LONG,LONG,DWORD,DWORD){
  if(playingNow || changed || !window) return;
  DWORD pid=0;
  GetWindowThreadProcessId(window,&pid);
  HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  if(!h){
    changed=GetLastError()==ERROR_ACCESS_DENIED;
    return;
  }
  wchar_t path[1024];
  DWORD n=_countof(path);
  if(QueryFullProcessImageName(h,0,path,&n)){
    auto name=wcsrchr(path,L'\\');
    changed=game(name?name+1:path);
  } else changed=true;
  CloseHandle(h);
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int) {
  char state[160]{},last[160]{};
  wchar_t file[MAX_PATH];
  DWORD len=GetModuleFileName(nullptr,file,MAX_PATH);
  if(!len || len>=MAX_PATH) return 2;
  auto base=wcsrchr(file,L'\\');
  if(!base) return 2;
  size_t room=MAX_PATH-(base+1-file);
  if(room<12) return 2;
  wcscpy_s(base+1,room,L"GameHDR.ini");
  wcscpy_s(iniPath,file);
  GetPrivateProfileStringW(L"Display",L"Name",L"P2710V",monitor,_countof(monitor),file);
  wcscpy_s(base+1,room,L"status.txt");
  if(*args){
    if(!loadGames()){ puts("Error=13"); return ERROR_INVALID_DATA; }
    HANDLE h=nullptr;
    int p=scan(h);
    if(h) CloseHandle(h);
    if(p<0) return ERROR_RETRY;
    LONG err=display(-1,state);
    printf("Playing=%d %s Error=%ld%c",p,err?"":state+11,err,10);
    return err;
  }
  HANDLE mutex=CreateMutex(nullptr,FALSE,L"Local\\GameHDR.Monitor");
  if(!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return 1;
  auto hook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,foreground,0,0,WINEVENT_OUTOFCONTEXT);
  bool startup=true;
  for(;;){
    HANDLE watch=nullptr;
    bool valid=loadGames();
    if(!valid) games[0]=0;
    int p=valid?scan(watch):-1;
    playingNow=p==1;
    LONG err=!valid?ERROR_INVALID_DATA:p<0?ERROR_RETRY:display(p,state);
    if(err) sprintf_s(state,"Playing=%d Error=%ld",p,err);
    if(strcmp(last,state)){
      SYSTEMTIME t;
      GetLocalTime(&t);
      FILE* f=nullptr;
      if(!_wfopen_s(&f,file,L"wb")){
        fprintf(f,"%04u-%02u-%02uT%02u:%02u:%02u %s",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,state);
        if(!fclose(f)) strcpy_s(last,state);
      }
    }
    // 前台事件触发检查，定时补查后台启动、显示器重连和权限受限的进程。
    DWORD delay=err||strstr(state," switching")||!hook||(p==1&&!watch)?2000:15000;
    // 启动后只释放一次初始化工作集，后续由系统正常管理驻留页。
    if(startup){
      startup=false;
      SetProcessWorkingSetSize(GetCurrentProcess(),SIZE_T(-1),SIZE_T(-1));
    }
    ULONGLONG end=GetTickCount64()+delay;
    changed=false;
    while(!changed){
      auto now=GetTickCount64();
      if(now>=end) break;
      DWORD count=watch?1:0;
      DWORD r=MsgWaitForMultipleObjects(count,&watch,FALSE,DWORD(end-now),QS_ALLINPUT);
      if(r==WAIT_FAILED){ Sleep(2000); break; }
      if(r!=WAIT_OBJECT_0+count) break;
      MSG msg;
      while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
        if(msg.message==WM_QUIT) return 0;
        DispatchMessage(&msg);
      }
    }
    if(watch) CloseHandle(watch);
  }
}
