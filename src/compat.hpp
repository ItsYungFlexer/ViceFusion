#pragma once
// Offline only. Strict subset of the documented Menyoo C99 layouts.
// No packet is dispatched into the game, loaded as code or forwarded to another service.
#include "core.hpp"
#include <vector>
namespace vf::compat {
using Binary=std::vector<u8>;
enum class Type {State,World,Appearance,Emote,Vote,Probe};
struct Inspected {Type type;u32 peer;u16 count;};
inline std::optional<Inspected> inspect(Bytes b){
    if(b.size()<8||b.size()>1200)return {};
    if(std::memcmp(b.data(),"MYRL",4)==0){
        if(b[4]!=1||b[5]!=17||b.size()!=24||read<u16>(b,6)!=16||b[20]>1||b[21]||b[22]||b[23])return {};
        return Inspected{Type::Probe,0,1};
    }
    if(b.size()<12||std::memcmp(b.data(),"MYCP",4)||b[4]!=3)return {};
    u32 id=read<u32>(b,8);if(!id)return {};
    auto coords=[&](size_t off,float cap){return read<Vec>(b,off).bounded(cap);};
    switch(b[5]){
        case 1:case 2:case 3:{
            if(b.size()!=160||!coords(32,100000)||!coords(44,1000)||!coords(68,100000)||!coords(112,100000)
                ||!std::isfinite(read<float>(b,56))||!std::isfinite(read<float>(b,80))
                ||b[92]>23||b[93]>59||(b[103]>7&&b[103]!=255)||b[110]>100||b[111]>1||b[128]<1||b[128]>3||
                b[129]>2||b[133]>2||b[136]>100||b[137]>5||b[158]>63||((b[135]&63)!=b[158]))return {};
            bool padding=false;
            for(size_t i=12;i<24;i++){if(!b[i])padding=true;else if(padding||b[i]<32||b[i]>126)return {};}
            return Inspected{Type::State,id,1};
        }
        case 4:
            if(b[6]!=6||b[7]!=2||b.size()!=14)return {};
            return Inspected{Type::Emote,id,1};
        case 5:{
            size_t count=size_t(b[6])+b[7];if(b[6]>12||b[7]>32||count>36||b.size()!=12+32*count)return {};
            for(size_t i=12;i<b.size();i+=32){
                if(!read<u32>(b,i)||!read<u64>(b,i+4)||!coords(i+12,100000))return {};
                for(size_t j=12;j<i;j+=32)if(read<u32>(b,i)==read<u32>(b,j))return {};
            }
            return Inspected{Type::World,id,u16(count)};
        }
        case 6:{
            if((b[6]!=1&&b[6]!=2)||b[7]>3)return {};
            size_t base=b[6]==1?34:54;if(b.size()<base||!read<u64>(b,16))return {};
            u8 count=b[base-2];
            if(count>24||b[base-1]||b.size()!=base+8u*count||read<u16>(b,14)!=b.size()-16)return {};
            if(b[6]==2)for(size_t i=40;i<48;i++)if(b[i]&&(b[i]<32||b[i]>126))return {};
            return Inspected{Type::Appearance,id,count};
        }
        case 7:
            if(b.size()!=24||b[6]!=2||read<u16>(b,14)!=8||b[20]>1||b[23]||b[21]>b[22]||b[22]>4)return {};
            return Inspected{Type::Vote,id,1};
        default:return {};
    }
}
template<size_t N>Binary checked(const std::array<u8,N>& a){
    if(!inspect(a))return {};return Binary(a.begin(),a.end());
}
inline Binary probe(u32 nonce,u64 ms,bool alt){
    std::array<u8,24>b{'M','Y','R','L',1,17,16,0};put(b,8,nonce);put(b,12,ms);b[20]=u8(alt);return checked(b);
}
inline Binary state(u8 kind,const State& s,std::string_view name){
    if(!s.valid()||kind<1||kind>3||!nameOK(name)||name.size()>12||s.car)return {};
    std::array<u8,160>b{'M','Y','C','P',3,kind};put(b,8,s.id);std::memcpy(b.data()+12,name.data(),name.size());
    put(b,32,s.ped.p);put(b,44,s.ped.v);put(b,56,s.ped.q.degrees().z);b[92]=u8(s.minutes/60);b[93]=u8(s.minutes%60);
    put(b,94,u16(s.seq));b[103]=255;b[110]=100;put(b,124,u32(s.stamp));b[128]=1;return checked(b);
}
inline Binary world(u32 host,u32 id,u64 model,Vec p,bool car){
    std::array<u8,44>b{'M','Y','C','P',3,5,u8(car),u8(!car)};put(b,8,host);put(b,12,id);put(b,16,model);put(b,24,p);return checked(b);
}
inline Binary appearance(u32 peer,u64 model,u32 slot,u32 item){
    std::array<u8,42>b{'M','Y','C','P',3,6,1,2};put(b,8,peer);b[14]=26;put(b,16,model);
    b[32]=1;put(b,34,slot);put(b,38,item);return checked(b);
}
inline Binary emote(u32 peer,u16 animation){
    std::array<u8,14>b{'M','Y','C','P',3,4,6,2};put(b,8,peer);put(b,12,animation);return checked(b);
}
inline Binary vote(u32 peer,u32 mission,bool skip,u8 yes,u8 needed){
    std::array<u8,24>b{'M','Y','C','P',3,7,2,0};put(b,8,peer);b[14]=8;put(b,16,mission);b[20]=u8(skip);b[21]=yes;b[22]=needed;return checked(b);
}
} // vf::compat
