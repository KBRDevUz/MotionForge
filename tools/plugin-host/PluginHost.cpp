// Trusted standalone host. Windows refuses to load anything outside an AppContainer job.
#define MFPLUGIN_HOST
#include "mfplugin_abi.h"
#include <iostream>
#include <string>
#include <array>
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define NOMINMAX
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <dlfcn.h>
#endif
namespace {
constexpr size_t Limit=128*1024;
int execute(mfplugin_run_v1_fn run){
 if(!run)return 4;
 std::string request;char c;
 while(std::cin.get(c)){if(request.size()==Limit)return 5;request+=c;}
 if(!std::cin.eof()||request.empty())return 6;
 std::array<char,Limit> response{};size_t length=0;
 const int32_t result=run(request.data(),request.size(),response.data(),response.size(),&length);
 if(result!=0||length==0||length>response.size())return 7;
 std::cout.write(response.data(),static_cast<std::streamsize>(length));std::cout.flush();
 return std::cout?0:8;
}
}
#ifdef _WIN32
int main(){
 HANDLE token=nullptr;DWORD value=0,got=0;BOOL insideJob=FALSE;
 if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return 10;
 const bool container=GetTokenInformation(token,TokenIsAppContainer,&value,sizeof(value),&got)&&value==1;
 CloseHandle(token);
 if(!container||!IsProcessInJob(GetCurrentProcess(),nullptr,&insideJob)||!insideJob)return 11;
 if(_setmode(_fileno(stdin),_O_BINARY)==-1||_setmode(_fileno(stdout),_O_BINARY)==-1)return 12;
 if(!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_USER_DIRS))return 13;
 wchar_t root[32768];DWORD length=GetCurrentDirectoryW(32768,root);if(!length||length>=32768)return 14;
 const std::wstring base(root,length);
 for(const auto* name:{L"\\binaries\\modules",L"\\dependencies"}){
  const auto dir=base+name;const auto attributes=GetFileAttributesW(dir.c_str());
  if(attributes!=INVALID_FILE_ATTRIBUTES&&(!(attributes&FILE_ATTRIBUTE_DIRECTORY)||!AddDllDirectory(dir.c_str())))return 15;
 }
 const auto path=base+L"\\binaries\\plugin.dll";
 HMODULE library=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_USER_DIRS);
 if(!library)return 16;
 // No pointers from DLL survive the one-shot process. Avoid executing unload hooks before flushing result.
 return execute(reinterpret_cast<mfplugin_run_v1_fn>(GetProcAddress(library,"mfplugin_run_v1")));
}
#elif defined(MOTIONFORGE_PLUGIN_DEV_TEST)
// Explicit Linux developer harness only; never packaged or used by the editor.
int main(int argc,char** argv){if(argc!=2)return 2;auto handle=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!handle)return 3;return execute(reinterpret_cast<mfplugin_run_v1_fn>(dlsym(handle,"mfplugin_run_v1")));}
#else
int main(){return 99;}
#endif
