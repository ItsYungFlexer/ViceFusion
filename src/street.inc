// Included only in addon.cpp. No game handle or model key is read from a packet.
using NearbyFn=unsigned(*)(Entity*,unsigned);
using ProjectFn=BOOL(*)(Vector3,float*,float*);
NearbyFn nearby{};ProjectFn project{};
void findTrainer(const KeroseneApiV1* a){
    HMODULE module{};nearby=nullptr;project=nullptr;
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(a->get_state),&module)){
        nearby=std::bit_cast<NearbyFn>(GetProcAddress(module,"vf_near_0501"));
        project=std::bit_cast<ProjectFn>(GetProcAddress(module,"vf_project_0501"));
    }
}
bool screen(Vec pos,float& x,float& y){
    return project&&pos.bounded(30000)&&project(game(pos),&x,&y)&&x>0&&x<1&&y>0&&y<1;
}
u8 modelIndex(u64 key){
    for(u8 i=1;i<=modelCount;i++)if(models[i]==key)return i;
    return 0;
}
struct Ghost {
    Replay replay{};Entity handle{};CarView frame{},from{};
    u64 updated{},nextDraw{},retryAt{};u32 version{};
    void release(){
        ++version;
        if(handle.valid()&&frame.model&&frame.model<=modelCount&&exists(handle)&&model(handle)==models[frame.model]){
            if(ownsCar(handle)&&!VEHICLE::GET_PED_IN_VEHICLE_SEAT(handle,-1).valid())removeProxy(handle,true);
            else{
                ENTITY::FREEZE_ENTITY_POSITION(handle,FALSE);ENTITY::SET_ENTITY_COLLISION(handle,TRUE,TRUE,FALSE);
                ENTITY::SET_ENTITY_INVINCIBLE(handle,FALSE);ENTITY::SET_ENTITY_ALPHA(handle,255,FALSE);
                VEHICLE::SET_VEHICLE_DOORS_LOCKED_FOR_ALL_PLAYERS(handle,FALSE);
                ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&handle));
            }
        }
        replay={};handle={};frame={};from={};updated=nextDraw=retryAt=0;
    }
    Vec at(u64 time)const{
        float f=time<=updated?0.f:std::clamp(float(time-updated)*.01f,0.f,1.f);
        return from.p+(frame.p-from.p)*f;
    }
};
Ghost ghosts[roadCapacity]{};
constexpr const char* densities[]={"Auto (up to 24)","Light (8)","Balanced (16)","Full (24)"};
int density=0,adaptive=24;u64 sampleAt{},pressure{},recovery{};
int budget(){return density?density*8:adaptive;}
void adjustBudget(u64 t){
    if(t<sampleAt+500||!fps||density)return;
    sampleAt=t;
    pressure=fps<32?pressure+1:0;recovery=fps>52?recovery+1:0;
    if(pressure>=6){adaptive=std::max(8,adaptive-4);pressure=0;}
    if(recovery>=12){adaptive=std::min(roadCapacity,adaptive+4);recovery=0;}
}

Entity observed[roadCapacity]{};StreetView localRoad{};u64 observedAt{},lastRoadJob{},lastRoadTick{};
u32 roadSerial{},roadSeq{};int ghostJob=-1;bool streetQueued=false;u32 jobVersion{};
unsigned roadCount(){
    unsigned n=0;
    if(localRoad.seq){for(auto& f:localRoad.cars)n+=!!f.serial;}
    else for(auto& g:ghosts)n+=g.handle.valid();
    return n;
}
void clearRoad(){
    for(auto& g:ghosts)if(g.frame.serial||g.handle.valid())g.release();
    for(auto& e:observed)e={};
    localRoad={};lastRoadTick=0;
}
void roadJob(void*){
    int index=ghostJob;
    struct Done{~Done(){streetQueued=false;}} done;
    if(index<0||index>=roadCapacity)return;
    Ghost& g=ghosts[index];const u32 expected=jobVersion;
    auto valid=[&](){return active&&streetEnabled&&g.frame.serial&&g.version==expected&&
        now()<=g.updated+450&&!g.handle.valid()&&captured.id&&(g.frame.p-captured.active().p).norm()>9;};
    if(!valid()||g.frame.model==0||g.frame.model>modelCount)return;
    u64 key=models[g.frame.model];
    constexpr u64 request=0x9DB903CF05D701C5ULL,loaded=0x622A2E49ED7C4747ULL,release=0xD742B065B5269106ULL;
    if(!nativeExists(request)||!nativeExists(loaded)||!nativeExists(release))return;
    vh::invoke<void>(request,key,FALSE);
    for(int i=0;i<24&&valid()&&!vh::invoke<bool>(loaded,key);i++)scriptWait(40);
    Entity fresh{};
    if(valid()&&vh::invoke<bool>(loaded,key))spawnVehicle(key,game(g.frame.p),g.frame.angles.z,&fresh);
    vh::invoke<void>(release,key);
    if(!exists(fresh)||model(fresh)!=key)return;
    if(!valid()||!ownsCar(fresh)){if(ownsCar(fresh))removeProxy(fresh,true);return;}
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(fresh,TRUE,TRUE);
    ENTITY::SET_ENTITY_COLLISION(fresh,FALSE,FALSE,FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(fresh,TRUE);
    ENTITY::SET_ENTITY_INVINCIBLE(fresh,TRUE);
    ENTITY::SET_ENTITY_ALPHA(fresh,205,FALSE);
    VEHICLE::SET_VEHICLE_DOORS_LOCKED_FOR_ALL_PLAYERS(fresh,TRUE);
    g.handle=fresh;g.replay={};g.retryAt=0;
}
void observeRoad(u64 time){
    if(time<observedAt+100||!nearby)return;
    observedAt=time;
    Entity list[48]{};unsigned n=std::min(48u,nearby(list,48));
    struct Candidate {Entity e;CarView frame;float rank;};
    std::array<Candidate,48> pool{};int count=0;
    for(unsigned i=0;i<n;i++){
        Entity e=list[i];
        if(e==vehicle||e==lastLocalCar||e==parkedCar||!exists(e))continue;
        auto occupant=VEHICLE::GET_PED_IN_VEHICLE_SEAT(e,-1);
        if(!exists(occupant)||occupant==driver||PED::IS_PED_A_PLAYER(occupant))continue;
        bool duplicate=false;for(int k=0;k<count;k++)if(pool[k].e==e)duplicate=true;
        if(duplicate)continue;
        CarView f{};f.p=vec(ENTITY::GET_ENTITY_COORDS(e,FALSE));
        float dist=(f.p-captured.active().p).norm();if(!f.p.bounded(30000)||dist>130)continue;
        f.angles=vec(ENTITY::GET_ENTITY_ROTATION(e,0));if(!f.angles.bounded(721))continue;
        f.siren=nativeExists(0x2BD8340A7E0612F6ULL)&&VEHICLE::IS_VEHICLE_SIREN_ON(e);
        f.model=modelIndex(model(e));if(!f.model)f.model=f.siren?6:22;
        for(auto prior:observed)if(prior==e)dist-=28.f;
        float peer=view.remote.valid()?(f.p-view.remote.active().p).norm():dist;
        pool[count++]={e,f,dist+.75f*peer-(f.siren?400.f:0.f)};
    }
    std::sort(pool.begin(),pool.begin()+count,[](auto& a,auto& b){return a.rank<b.rank;});
    bool used[roadCapacity]{};StreetView next{};next.seq=++roadSeq;
    Entity ids[roadCapacity]{};int top=std::min(count,roadCapacity);
    for(int pass=0;pass<2;pass++)for(int k=0;k<top;k++){
        auto& c=pool[k];if(!c.e.valid())continue;
        for(int i=0;i<roadCapacity;i++){
            if(used[i]||(!pass&&observed[i]!=c.e))continue;
            ids[i]=c.e;used[i]=true;next.cars[i]=c.frame;c.e={};
            auto& row=next.cars[i];
            row.serial=pass?++roadSerial:localRoad.cars[i].serial;
            if(!pass&&row.model==localRoad.cars[i].model)row.parts=localRoad.cars[i].parts;
            // Amortise detailed inspection over six sweeps. Never use parts from a substitute model.
            if((k<3||unsigned(i)%6==next.seq%6)&&models[row.model]==model(ids[i]))row.parts=inspectParts(ids[i]);
            break;
        }
    }
    for(int i=0;i<roadCapacity;i++)observed[i]=ids[i];
    localRoad=next;
}
void streetTick(u64 t){
    const bool ok=streetEnabled&&nearby&&captured.id&&view.phase==Online&&view.board.valid()&&
        view.boardTick&&view.boardTick<=t&&t-view.boardTick<=500&&view.board.source;
    if(!ok){clearRoad();return;}
    if(view.board.source==(view.isHost?1:2)){
        for(auto& g:ghosts)if(g.frame.serial)g.release();
        observeRoad(t);return;
    }
    if(localRoad.seq)clearRoad();
    if(!view.roadTick||view.roadTick>t||t-view.roadTick>450||!view.remoteRoad.valid()||!view.remote.valid()){
        clearRoad();return;
    }
    adjustBudget(t);
    std::array<u32,roadCapacity> live{};
    std::array<bool,roadCapacity> deferred{};
    for(int i=0;i<roadCapacity;i++){
        if(ghosts[i].handle.valid())live[i]=ghosts[i].frame.serial;
        deferred[i]=t<ghosts[i].retryAt&&ghosts[i].frame.serial==view.remoteRoad.cars[i].serial;
    }
    auto selection=selectRoad(view.remoteRoad,captured.active().p,view.remote.active().p,live,budget(),deferred);
    for(int i=0;i<roadCapacity;i++){
        auto& g=ghosts[i];auto& f=view.remoteRoad.cars[i];
        if(!selection.show[i]){
            if(g.frame.serial)g.release();continue;
        }
        if(g.frame.serial&&(g.frame.serial!=f.serial||g.frame.model!=f.model))g.release();
        if(lastRoadTick!=view.roadTick||!g.frame.serial){
            g.from=f;
            if(g.frame.serial&&(g.frame.p-f.p).norm()<20){g.from.p=g.at(t);g.from.angles=g.frame.angles;}
            g.frame=f;g.updated=t;
        }
        if(g.handle.valid()&&t<g.nextDraw)continue;
        if(g.handle.valid()&&(!exists(g.handle)||model(g.handle)!=models[f.model]))g.handle={};
        if(!g.handle.valid()){
            if(selection.first==i&&!streetQueued&&!queued&&t>=lastRoadJob+(fps>0&&fps<32?300:125)){
                lastRoadJob=t;ghostJob=i;jobVersion=g.version;g.retryAt=t+4000;
                streetQueued=api.post_job(api.context,"Street mirror",roadJob,nullptr)==KEROSENE_OK;
            }
            continue;
        }
        if(!ownsCar(g.handle)||VEHICLE::GET_PED_IN_VEHICLE_SEAT(g.handle,-1).valid()){g.release();continue;}
        float dist=(f.p-captured.active().p).norm();
        g.nextDraw=t+(f.siren||dist<45.f?0:dist<95.f?30:55);
        g.replay.apply(g.handle,f.parts,t);
        place(g.handle,g.at(t));
        float k=t<=g.updated?0.f:std::min(1.f,float(t-g.updated)*.01f);
        auto rot=slerp(Quat::fromDegrees(g.from.angles),Quat::fromDegrees(f.angles),k);
        ENTITY::SET_ENTITY_ROTATION(g.handle,game(rot.degrees()),0,FALSE);
    }
    lastRoadTick=view.roadTick;
}
