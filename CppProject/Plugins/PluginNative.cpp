#ifdef OS_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#endif
#include "PluginNative.hpp"
#ifdef OS_WINDOWS
#include <windows.h>
#include <bcrypt.h>
#include <userenv.h>
#include <aclapi.h>
#include <QTemporaryDir>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUuid>
#include <QElapsedTimer>
#include <vector>
namespace MotionForge::Plugins {
bool nativeSignature(const QByteArray& pub,const QByteArray& payload,const QByteArray& sig)
{
 if(pub.size()!=64||sig.size()!=64)return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_KEY_HANDLE key=nullptr;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDSA_P256_ALGORITHM,nullptr,0)<0)return false;
 BCRYPT_ECCKEY_BLOB header{BCRYPT_ECDSA_PUBLIC_P256_MAGIC,32};QByteArray blob(reinterpret_cast<const char*>(&header),sizeof(header));blob+=pub;
 bool ok=false;auto hash=QCryptographicHash::hash(payload,QCryptographicHash::Sha256);
 if(BCryptImportKeyPair(alg,nullptr,BCRYPT_ECCPUBLIC_BLOB,&key,reinterpret_cast<PUCHAR>(blob.data()),ULONG(blob.size()),0)>=0){
  ok=BCryptVerifySignature(key,nullptr,reinterpret_cast<PUCHAR>(hash.data()),ULONG(hash.size()),reinterpret_cast<PUCHAR>(const_cast<char*>(sig.constData())),ULONG(sig.size()),0)>=0;
  BCryptDestroyKey(key);
 }
 BCryptCloseAlgorithmProvider(alg,0);return ok;
}
namespace {
struct Handle {HANDLE h=nullptr;Handle()=default;explicit Handle(HANDLE v):h(v){}~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;bool valid()const{return h&&h!=INVALID_HANDLE_VALUE;}};
struct Profile {
 std::wstring name;PSID sid=nullptr;bool created=false;
 ~Profile(){if(sid)FreeSid(sid);if(created)DeleteAppContainerProfile(name.c_str());}
};
struct Attributes {
 std::vector<unsigned char> bytes;LPPROC_THREAD_ATTRIBUTE_LIST p=nullptr;
 ~Attributes(){if(p)DeleteProcThreadAttributeList(p);}
};
void grant(const QString& filename,PSID sid)
{
 auto path=QDir::toNativeSeparators(filename).toStdWString();
 PACL old=nullptr,acl=nullptr;PSECURITY_DESCRIPTOR desc=nullptr;
 auto result=GetNamedSecurityInfoW(&path[0],SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,&old,nullptr,&desc);
 if(result!=ERROR_SUCCESS){if(desc)LocalFree(desc);throw std::runtime_error("Cannot inspect worker directory ACL");}
 EXPLICIT_ACCESSW access{};access.grfAccessPermissions=FILE_GENERIC_READ|FILE_GENERIC_EXECUTE;access.grfAccessMode=GRANT_ACCESS;access.grfInheritance=SUB_CONTAINERS_AND_OBJECTS_INHERIT;access.Trustee.TrusteeForm=TRUSTEE_IS_SID;access.Trustee.TrusteeType=TRUSTEE_IS_UNKNOWN;access.Trustee.ptstrName=reinterpret_cast<LPWSTR>(sid);
 result=SetEntriesInAclW(1,&access,old,&acl);
 if(result==ERROR_SUCCESS)result=SetNamedSecurityInfoW(&path[0],SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,acl,nullptr);
 if(acl)LocalFree(acl);if(desc)LocalFree(desc);
 require(result==ERROR_SUCCESS,"Cannot grant restricted worker package access");
}
void checkedToken(HANDLE process,PSID sid)
{
 Handle token;require(OpenProcessToken(process,TOKEN_QUERY,&token.h),"Cannot inspect worker token");
 DWORD value=0,got=0;
 require(GetTokenInformation(token.h,TokenIsAppContainer,&value,sizeof(value),&got)&&value==1,"Worker process is not an AppContainer");
 GetTokenInformation(token.h,TokenAppContainerSid,nullptr,0,&got);require(got>0&&got<65536,"Invalid worker token SID");
 std::vector<unsigned char> data(got);require(GetTokenInformation(token.h,TokenAppContainerSid,data.data(),got,&got),"Cannot inspect worker SID");
 auto info=reinterpret_cast<TOKEN_APPCONTAINER_INFORMATION*>(data.data());require(info->TokenAppContainer&&EqualSid(info->TokenAppContainer,sid),"Unexpected AppContainer identity");
}
}
PluginRuntime::Output runNativeWorker(const QByteArray& archive,const RuntimeAction& action,const PluginRuntime::Context& context)
{
 // Always revalidate the archive; callers must separately enforce project pins and consent.
 auto verified=nativePackage(archive);bool declared=false;
 for(const auto& a:verified.data.runtime)if(a.id==action.id&&a.target==action.target)declared=true;
 require(declared,"Native action not declared");
 const auto files=PluginArchive::parse(std::string_view(archive.constData(),size_t(archive.size())));
 Profile profile;profile.name=(QStringLiteral("MotionForge.Plugin.")+QUuid::createUuid().toString(QUuid::WithoutBraces)).toStdWString();
 require(SUCCEEDED(CreateAppContainerProfile(profile.name.c_str(),L"MotionForge plugin worker",L"Temporary isolated worker",nullptr,0,&profile.sid)),"Cannot create AppContainer; native plugin was not run");profile.created=true;
 QTemporaryDir temp;require(temp.isValid(),"Cannot create worker staging directory");grant(temp.path(),profile.sid);
 QDir dir(temp.path());
 for(const auto& [relative,content]:files){if(relative=="signature.mf")continue;
  const auto filename=dir.filePath(QString::fromStdString(relative));require(dir.mkpath(QFileInfo(filename).path()),"Cannot create worker resource directory");
  QFile f(filename);require(f.open(QIODevice::WriteOnly|QIODevice::NewOnly)&&f.write(content.data(),qint64(content.size()))==qint64(content.size()),"Cannot stage worker resource");
 }
 const bool dll=verified.manifest.value("runtime").toObject().value("engine").toString()=="native-dll-v1";
 const auto executable=dll?dir.filePath("MotionForgePluginHost.exe"):dir.filePath("binaries/plugin.exe");
 if(dll){
  const auto trusted=QDir(QCoreApplication::applicationDirPath()).filePath("MotionForgePluginHost.exe");
  QFileInfo source(trusted);require(source.isFile()&&!source.isSymLink()&&source.size()>0&&source.size()<=32*1024*1024,"Trusted DLL host missing or invalid; plugin was not run");
  QFile original(trusted),staged(executable);require(original.open(QIODevice::ReadOnly)&&staged.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot stage trusted DLL host");auto bytes=original.read(32*1024*1024+1);require(bytes.size()==source.size()&&staged.write(bytes)==bytes.size(),"Cannot copy trusted DLL host");
 }
 const auto request=PluginWorker::request(action.id.toStdString(),context);
 // Read-only inherited stdin file; cannot deadlock while writing a request into a full pipe.
 const auto inputPath=dir.filePath("worker-input.tmp");
 {QFile input(inputPath);require(input.open(QIODevice::WriteOnly|QIODevice::NewOnly)&&input.write(request.data(),qint64(request.size()))==qint64(request.size()),"Cannot stage worker input");}
 SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
 const auto inputName=QDir::toNativeSeparators(inputPath).toStdWString();
 Handle input(CreateFileW(inputName.c_str(),GENERIC_READ,FILE_SHARE_READ,&inheritable,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
 require(input.valid(),"Cannot open worker input");
 Handle read,write;require(CreatePipe(&read.h,&write.h,&inheritable,0)&&SetHandleInformation(read.h,HANDLE_FLAG_INHERIT,0),"Cannot create bounded worker output");
 Handle job(CreateJobObjectW(nullptr,nullptr));require(job.valid(),"Cannot create worker job");
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};limit.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS|JOB_OBJECT_LIMIT_PROCESS_MEMORY|JOB_OBJECT_LIMIT_PROCESS_TIME;
 limit.BasicLimitInformation.ActiveProcessLimit=1;limit.ProcessMemoryLimit=256u*1024*1024;limit.BasicLimitInformation.PerProcessUserTimeLimit.QuadPart=50000000;
 require(SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&limit,sizeof(limit)),"Cannot enforce worker quota");
 Attributes attrs;SIZE_T count=0;InitializeProcThreadAttributeList(nullptr,2,0,&count);require(count>0&&count<65536,"Cannot allocate worker attributes");attrs.bytes.resize(count);attrs.p=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrs.bytes.data());
 if(!InitializeProcThreadAttributeList(attrs.p,2,0,&count)){attrs.p=nullptr;throw std::runtime_error("Cannot initialize worker attributes");}
 SECURITY_CAPABILITIES security{};security.AppContainerSid=profile.sid;
 HANDLE allowed[]={input.h,write.h};
 require(UpdateProcThreadAttribute(attrs.p,0,PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,&security,sizeof(security),nullptr,nullptr)&&UpdateProcThreadAttribute(attrs.p,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,allowed,sizeof(allowed),nullptr,nullptr),"Cannot enforce AppContainer and handle policy");
 STARTUPINFOEXW startup{};startup.StartupInfo.cb=sizeof(startup);startup.StartupInfo.dwFlags=STARTF_USESTDHANDLES;startup.StartupInfo.hStdInput=input.h;startup.StartupInfo.hStdOutput=write.h;startup.StartupInfo.hStdError=write.h;startup.lpAttributeList=attrs.p;
 auto exe=QDir::toNativeSeparators(executable).toStdWString();auto cwd=QDir::toNativeSeparators(temp.path()).toStdWString();
 std::wstring command=L"\""+exe+L"\"";wchar_t windows[MAX_PATH+1]{};auto wn=GetWindowsDirectoryW(windows,MAX_PATH);require(wn>0&&wn<MAX_PATH,"Cannot locate system directory");
 const std::wstring sys(windows);std::wstring env=L"PATH="+sys+L"\\System32";env.push_back(0);env+=L"SystemRoot="+sys;env.push_back(0);env+=L"WINDIR="+sys;env.push_back(0);env.push_back(0);
 PROCESS_INFORMATION pi{};
 require(CreateProcessW(exe.c_str(),&command[0],nullptr,nullptr,TRUE,EXTENDED_STARTUPINFO_PRESENT|CREATE_SUSPENDED|CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,&env[0],cwd.c_str(),&startup.StartupInfo,&pi),"AppContainer worker launch failed; no unrestricted fallback");
 Handle process(pi.hProcess),thread(pi.hThread);
 struct Stop{HANDLE process;~Stop(){TerminateProcess(process,1);WaitForSingleObject(process,2000);}}stop{process.h};
 CloseHandle(write.h);write.h=nullptr;
 require(AssignProcessToJobObject(job.h,process.h),"Cannot attach worker to restricted job");checkedToken(process.h,profile.sid);
 require(ResumeThread(thread.h)!=DWORD(-1),"Cannot resume isolated worker");
 QElapsedTimer timer;timer.start();std::string output;char buf[4096];bool finished=false;
 while(true){require(timer.elapsed()<5000,"Native worker timed out");DWORD available=0;
  if(!PeekNamedPipe(read.h,nullptr,0,nullptr,&available,nullptr)){require(GetLastError()==ERROR_BROKEN_PIPE,"Worker output pipe error");available=0;}
  if(available){DWORD n=0;require(ReadFile(read.h,buf,std::min<DWORD>(available,sizeof(buf)),&n,nullptr)&&n,"Cannot read worker response");require(output.size()+n<=PluginWorker::MaxMessage,"Native worker output exceeded limit");output.append(buf,n);continue;}
  if(finished)break;auto status=WaitForSingleObject(process.h,20);if(status==WAIT_OBJECT_0)finished=true;else require(status==WAIT_TIMEOUT,"Cannot wait for worker");
 }
 DWORD exit=0;require(GetExitCodeProcess(process.h,&exit)&&exit==0,"Native worker failed");return PluginWorker::response(output);
}
}
#else
namespace MotionForge::Plugins {
bool nativeSignature(const QByteArray&,const QByteArray&,const QByteArray&){return false;}
PluginRuntime::Output runNativeWorker(const QByteArray&,const RuntimeAction&,const PluginRuntime::Context&){throw std::runtime_error("Native worker requires Windows x64 AppContainer support");}
}
#endif
