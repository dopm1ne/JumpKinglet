#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "parallax.hpp"
namespace clut231 {
constexpr unsigned headerBytes=512,limit=2*1024*1024;
// Per-installation slot size is measured before streaming starts. Round
// to the native cache-line boundary; reject unsupported file sizes.
constexpr unsigned slotBytes(size_t bytes){
 return bytes<headerBytes||bytes>limit?0u:unsigned((bytes+63u)&~size_t(63u));
}
constexpr bool slotFits(unsigned bytes,int total,int largest){
 constexpr unsigned reserve=4u*1024u*1024u;
 return bytes>=headerBytes&&bytes<=limit&&total>=0&&largest>=0&&
     unsigned(total)>=bytes+reserve&&unsigned(largest)>=bytes;
}
struct Entry {uint32_t w,h,tbw,bits,format,palette,indices,bytes;};
struct Header {uint32_t magic,screen,count,bytes,checksum,pad[3];Entry e[12];uint32_t reserved[24];};
static_assert(sizeof(Header)==headerBytes);
inline uint32_t checksum(const uint8_t* p,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
inline bool valid(const Header& h,size_t n,const parallax19::Header& source){
 if(n<headerBytes||n>limit||h.magic!=0x3133434a||h.screen!=source.screen||source.count>8||h.count!=source.count+4||h.bytes!=n)return false;
 for(unsigned i=0;i<h.count;++i){const auto& e=h.e[i];
  const unsigned w=i<4?512:source.layer[i-4].tw, ht=i<4?(i%2?128:256):source.layer[i-4].th;
  if(e.w!=w||e.h!=ht||e.tbw!=w||(e.bits!=4&&e.bits!=8)||e.format!=(i<2?0u:2u))return false;
  const unsigned stride=e.tbw*e.bits/8,pbytes=e.bits==4?64:1024;
  if(!stride||stride%16||ht%8||e.bytes!=stride*ht||e.palette<headerBytes||e.indices<headerBytes||e.palette%64||e.indices%64||uint64_t(e.palette)+pbytes>n||uint64_t(e.indices)+e.bytes>n)return false;
  if(uint64_t(e.palette)+pbytes>e.indices&&uint64_t(e.indices)+e.bytes>e.palette)return false;
 }
 return true;
}
}
