#pragma once
#include "core.hpp"
namespace vf {
struct PanelChanges{
    u8 open{},close{},flat{},fix{},down{},up{};
};
inline PanelChanges compareParts(Parts old,Parts next){
    auto moving=u8(next.known&~next.damaged);
    return {u8(moving&next.open&~old.open),u8(moving&~next.open&old.open),
        u8(next.flat&~old.flat),u8(old.flat&~next.flat),
        u8(next.glass&~old.glass),u8(old.glass&~next.glass)};
}
struct Selection{
    std::array<bool,roadCapacity> show{};
    int first=-1;
};
// Sort from the listener's position. Retaining an existing car avoids repeatedly recycling it at the cutoff.
inline Selection selectRoad(const StreetView& road,Vec here,Vec there,const std::array<u32,roadCapacity>& live,
                            int limit,const std::array<bool,roadCapacity>& deferred={}){
    struct Rank {int index;float rank,distance;};
    std::array<Rank,roadCapacity> ranks{};int count=0;Selection result{};
    for(int i=0;i<roadCapacity;i++){
        auto& c=road.cars[i];if(!c.serial)continue;
        float d=(here-c.p).norm();if(d>180||(there-c.p).norm()>170)continue;
        ranks[count++]={i,d-(c.siren?300.f:0.f)-(live[i]==c.serial?22.f:0.f),d};
    }
    std::sort(ranks.begin(),ranks.begin()+count,[](Rank a,Rank b){return a.rank==b.rank?a.index<b.index:a.rank<b.rank;});
    for(int k=0;k<std::min(count,limit);k++){
        int i=ranks[k].index;result.show[i]=true;
        if(result.first<0&&!deferred[i]&&live[i]!=road.cars[i].serial&&ranks[k].distance>9)result.first=i;
    }
    return result;
}
} // namespace vf
