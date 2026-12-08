#pragma once

#include <array>
#include <charconv>
#include <cstddef>
#include <cstring>
#include <string_view>

namespace long_reference {
struct State { int x,y,vx,vy,flags; };
inline bool equal(const State& a,const State& b) {
    return a.x==b.x&&a.y==b.y&&a.vx==b.vx&&a.vy==b.vy&&a.flags==b.flags;
}
struct Row {
    char name[64]{};
    unsigned index=0;
    State before{},after{};
    int keys=0,wind=0,tick=0;
};
inline bool integer(std::string_view s,int& out) {
    if(s.empty())return false;
    const auto result=std::from_chars(s.data(),s.data()+s.size(),out);
    return result.ec==std::errc{}&&result.ptr==s.data()+s.size();
}
inline bool bounded(const State& s) {
    constexpr int position=1<<25,velocity=1<<20;
    return s.x>=-position&&s.x<=position&&s.y>=-position&&s.y<=position&&
           s.vx>=-velocity&&s.vx<=velocity&&s.vy>=-velocity&&s.vy<=velocity&&
           s.flags>=0&&s.flags<=3;
}
// Parse exactly 15 CSV columns. Reject overflow, missing fields and trailing
// tokens rather than silently accepting a truncated diagnostic.
inline bool parse(std::string_view line,Row& out) {
    while(!line.empty()&&(line.back()=='\r'||line.back()=='\n'))line.remove_suffix(1);
    const auto first=line.find(',');
    if(first==std::string_view::npos||!first||first>=sizeof(out.name))return false;
    const auto name=line.substr(0,first);
    for(char c:name)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
        (c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;
    line.remove_prefix(first+1);
    std::array<int,14> v{};
    for(std::size_t i=0;i<v.size();++i){
        const auto comma=line.find(',');
        if((i+1==v.size())!=(comma==std::string_view::npos))return false;
        if(!integer(line.substr(0,comma),v[i]))return false;
        if(comma!=std::string_view::npos)line.remove_prefix(comma+1);
    }
    Row r{};
    std::memcpy(r.name,name.data(),name.size());
    if(v[0]<0||v[11]<0||v[11]>7||v[12]<-(1<<16)||v[12]>(1<<16)||v[13]<0)return false;
    r.index=static_cast<unsigned>(v[0]);
    r.before={v[1],v[2],v[3],v[4],v[5]};r.after={v[6],v[7],v[8],v[9],v[10]};
    r.keys=v[11];r.wind=v[12];r.tick=v[13];
    if(!bounded(r.before)||!bounded(r.after))return false;
    out=r;
    return true;
}
inline bool continues(const Row& previous,const Row& next) {
    return previous.index+1==next.index&&std::strcmp(previous.name,next.name)==0&&
        equal(previous.after,next.before)&&next.tick>previous.tick&&next.tick-previous.tick==1;
}
} // namespace long_reference
