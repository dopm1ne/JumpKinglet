#pragma once
#include "file_io.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__PSP__)
#include <pspuser.h>
#endif
namespace safe14 {
inline bool transfer(int fd,void* data,size_t n,bool writing){auto* b=static_cast<unsigned char*>(data);while(n){auto got=writing?write(fd,b,n):read(fd,b,n);if(got<0&&errno==EINTR)continue;if(got<=0)return false;b+=got;n-=size_t(got);}return true;}
// Missing is distinct from unreadable or malformed; never treat an I/O failure as a blank slot.
enum Read {Missing,Invalid,Valid};
template<class T> Read readRecord(const char* path,T& r){int fd=open(path,O_RDONLY);if(fd<0)return errno==ENOENT?Missing:Invalid;bool ok=file_io::readExact(fd,&r,sizeof(r))&&file_io::atEnd(fd);if(close(fd)!=0)ok=false;return ok?Valid:Invalid;}
inline bool syncDevice(){
#if defined(__PSP__)
 char cwd[256];const char* device="ms0:";if(getcwd(cwd,sizeof(cwd))&&std::strncmp(cwd,"ef0:",4)==0)device="ef0:";
 return sceIoSync(device,0)>=0;
#else
 return true;
#endif
}
// The game has a single writer per store. Keep a damaged copy before reusing its slot.
inline bool preserveDamagedRecord(const char* path) {
    char backup[128];
    const int length = std::snprintf(backup, sizeof(backup), "%s.damaged", path);
    if (length < 0 || static_cast<size_t>(length) >= sizeof(backup))
        return false;
    struct stat existing{};
    if (stat(backup, &existing) == 0 || errno != ENOENT)
        return false;
    return std::rename(path, backup) == 0;
}
// Only the inactive slot is passed here. A failed write never touches the active slot.
template<class T> bool writeRecord(const char* path,const T& r){T copy=r;int fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0666);if(fd<0)return false;bool ok=transfer(fd,&copy,sizeof(copy),true);
#if !defined(__PSP__)
 if(ok)ok=fsync(fd)==0;
#endif
 if(close(fd)!=0)ok=false;
 if(!ok||!syncDevice())return false;
 T verify{};return readRecord(path,verify)==Valid&&verify==r;}
inline bool newer(uint32_t a,uint32_t b){uint32_t delta=a-b;return delta&&delta<0x80000000u;}
}
