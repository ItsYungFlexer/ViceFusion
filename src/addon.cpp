// Windows x64. Game integration. All networking stays in the companion.
#include "bridge.hpp"
#include "detail.hpp"
#include <kerosene_addon.h>
#include <natives.h>
#include <cstdio>
using namespace vf;
namespace {
KeroseneApiV1 api{};
Bridge bridge;Config cfg;Mail view{};
Departure departure{};
bool streetEnabled=false,hud=true;
u8 activity{};KeroItem modeItem{},nameItem{},ipItem{},worldItem{},streetItem{};
const char* const modes[]={"Free Roam","Crown Run","Lock Duel","Hot Pursuit"};
u64 vehicleKey{};bool borrowed=false;
bool active=false,world=false,changedWeather=false,queued=false;
u32 pending{},generation{},localSerial{},renderID{},renderCar{};
u64 lastCheck{},lastSample{},lastSpawn{},lastWorld{},lastTask{},lastSeat{};
float fps{};State captured{},target{};Entity driver{},guide{},vehicle{},lastLocalCar{};
u8 lastGait=255;
constexpr u64 civilian=0x13bb5f7616899f6dULL;
constexpr u64 models[]={0,
    0x4892be1f9e76de37ULL, // banshee
    0x53a3f4ae497e0c3bULL, // furia
    0xc5dfeb180225a12aULL, // tempesta
    0x4a107770fe63d53aULL, // buffalo
    0x6fb8715d528caeULL, // buffalo6
    0xbf0a70c52349c98fULL, // stanierg2
    0x1226efafee3cce80ULL, // granger
    0xeaa63c6e490a96d5ULL, // granger3600lx
    0xe72c86983fef4c16ULL, // lowline
    0x90032e09079f6feULL, // bison1800
    0x1e4c5b339626c217ULL, // gauntlet4
    0x96f79e5e3405b7e9ULL, // coquette4
    0xab8a9425d879b1c4ULL, // montagne
    0x969e976d376e60bULL, // landstalker2
    0xbb9fdefc4bde3dbULL, // riot
    0x81bdc927ee9c8d03ULL, // bison
    0x2c2aed8cdc208c27ULL, // blista2
    0x9132b1fa6b156c7cULL, // emerus
    0xac66da55bed1eb5fULL, // baller2
    0x5003005b5d442414ULL, // bobcatxl
    0xe10ec77986103679ULL, // cavalcade3
    0x1a1ae9ab2380f78ULL, // dominator
    0xf859babfba9680c7ULL, // intruder
    0x334a71c4c0f2e29eULL, // primo
    0x17e47fd641c94862ULL, // sultan
    0x973e6181f0d879ddULL, // tailgater2
    0x2e0b7176d1978a5cULL, // dubsta
    0xe6d023b848f1a02cULL, // rebel
    0x109c27150483cb0fULL, // dorado
    0x3e06c57806fdecd2ULL, // asterope2
    0x8db3b5e206eaca67ULL, // emperor
    0xf061c09618df81f2ULL, // comet7
    0x98616824b640027aULL, // thrax
    0xb6d4dcd1e5accbe0ULL, // vitello
    0xe2db600c92ac9f01ULL, // zorrusso
    0xab50f48174204e80ULL, // carbonizzare
    0xd13c87879edbae35ULL, // cometretro
    0xeaaf21f38026627dULL, // coquette
    0xd3a19cece719c563ULL, // elegy
    0x45f41128d3e3cce2ULL, // growler
    0xfc18ef4cce88602dULL, // italirsx
    0x910b1f8191b0be04ULL, // jugular
    0xe37cf089bdafe9f0ULL, // neon
    0xa7f6af9f0637077cULL, // cheetah2
    0xd71b36a1bd18a62cULL, // coquette2
    0xe0e74980beb45423ULL, // devanity
    0x263bed25be0a4afaULL, // impaler6
    0x541613f9417c82baULL, // infernus2
    0xebfc100021ce01e2ULL, // lasso
    0x7bc49229355a3150ULL, // mambagt
    0x3ff96578a9e94cceULL, // manana
    0xb0be6e84d970fc62ULL, // parkland
    0xe5735c4129014981ULL, // stanier55
    0x4491dd0c59ff2889ULL, // sungrazer
    0x78bde0055076a5deULL, // woodland
    0x4d7d198c1208432dULL, // wymankitcar
    0x5e9e7a5f19dc7a1aULL, // buccaneer
    0x6b51dde796318472ULL, // chino
    0xa6476a758597b199ULL, // deviant
    0x72d7bf7ed381ca0cULL, // dominator9
    0x89a0fb6c8537830eULL, // gauntlet5
    0x7d409a35dad5745bULL, // phoenix
    0xfd7543f31248ca3aULL, // ruiner
    0x48ae8b3ad2bcf538ULL, // stallion
    0x72439f02ba1a9ac3ULL, // transgressor
    0x3d45e1e69ec09232ULL, // tulip
    0x606b327520962239ULL, // tulip2
    0x4d2a4f546914f0a4ULL, // vamos
    0x81c17fd1616d25f4ULL, // akane
    0xda58f0e6efc40711ULL, // animus
    0x6ca96923a869ba29ULL, // arcturus
    0xf2ae22b4ff884488ULL, // bogan
    0x8b52b6b0c6d8f2cULL, // chavosxs
    0x321b763d05866badULL, // cypher
    0xc9b18cf6b7ccf553ULL, // dominator7
    0x23c17ee8ed35894aULL, // drafter
    0x96412be222f408bULL, // feroci
    0xd8ad81c94214c243ULL, // fr36
    0x4c4015feb328af2cULL, // futo
    0x1a57dbc37e9f7092ULL, // greta
    0xd9b8ece077b55d68ULL, // grouse
    0xd15b07ba93b816bdULL, // hermes
    0x2f81c06cc0a606b0ULL, // hustler
    0xa8f68ce7e46e0d83ULL, // impaler5
    0xdfedafe6af0544caULL, // jubilee
    0xd955dff62d34d472ULL, // meritlx
    0xd97cb42a0c5cc67dULL, // paragon
    0xf213540d1a44a7f7ULL, // penumbra
    0xab82b7e169e2278eULL, // penumbraff
    0x3907b800d6180fb1ULL, // pmp700
    0xf2126b1fe8e6e83cULL, // raiden
    0x503d4b6178ed53ffULL, // schafter3
    0xfc18bb001eeeab2fULL, // schafters
    0x2334ad44ed971ff4ULL, // schutzen
    0xc5101d817a676095ULL, // slamvan
    0x72373068d9e0599eULL, // stanier
    0x370be17e0b6b7ed5ULL, // sugoi
    0xcad62db35e82d608ULL, // vectre
    0x30034415462a23e1ULL, // vigero3
    0xfd47a5ec186f2e11ULL, // vstr
    0xb30f87fe30ca5ac0ULL, // willard
    0xe35f4c932b2e9c3fULL, // windsor2
    0x460ae9e4bc7992d1ULL, // zion2
    0x96ced66c211414edULL, // aleutian
    0xf6a2671db763f034ULL, // allander
    0x233129ad7f008ccfULL, // astron
    0x40992ee4e6b8203dULL, // baller8
    0x8f3af4a6d6096ae5ULL, // bison3800
    0x9f29df31fb88898fULL, // bison900
    0x72ff33cb56cbafcbULL, // caracara4x4
    0xdeac79748cd8cb2cULL, // contender
    0xaebbe86dff3fac68ULL, // crawler
    0xb9b9435df4f32ce5ULL, // declasse500
    0x65a46d35b8a9cfadULL, // ganado
    0x879e06ecbd2569e2ULL, // gresleyxt
    0xfdf0d712cd97f52cULL, // hellion
    0x42dc813eb4c33611ULL, // kamacho
    0xf8725d4d916c3935ULL, // montagnepu
    0xa50f1e0137dd851fULL, // montagnexl
    0xbf60e4074345147ULL, // picador
    0xfdc2384703533c75ULL, // rancher
    0x98df87f7f6f8963dULL, // reblagts
    0x2c53994d504cb073ULL, // reclaimer
    0x1798b68c10f9c5d6ULL, // riata
    0xfd9fb6022cd2e727ULL, // riataclassic
    0x5414b212485df7c9ULL, // sandking_4dr
    0xbc314db3e5ff14fULL, // sandkingxt
    0xa01897a6cc17886aULL, // toros
    0xb74b3dc9ef39491eULL, // walton
    0x4baa0f622bbab2adULL, // xls
    0x3a3b70bc9faedee9ULL, // yosemite
    0x896c98e9e590c2ebULL, // yosemite1500
    0xbfb1b6cf400d352aULL, // mesa
    0x6034e585c058fd02ULL, // bison4
    0x3b0670bea7102573ULL, // ambulance
    0x4987c27afc041e6dULL, // ambulance2
    0x9f174535f0776a5bULL, // firetruk2
    0xbd6121ad56729dc4ULL, // stockade
    0xefbde46d13a6e565ULL, // boxville
    0x6d2e53bdc0867be1ULL, // burrito
    0x684a6b97b6b0ac27ULL, // bus2
    0x49bcb0cd2d5cee43ULL, // coach
    0x21d5061307a28edcULL, // journey
    0xafb9906d03f76a66ULL, // minivan
    0x71f190f26c024ccULL, // moocher
    0x8fdcf2bd589c7ca0ULL, // rentalbus
    0xf1f7ff01f23fe089ULL, // rumpo
    0x72b512241f9bb986ULL, // shifter
    0xc38702a78b32861bULL, // shuttle
    0xfbe64412fd712ce6ULL, // speedo
    0xcece28cc3ed61d3eULL, // spritz
    0x17cbd2686317a450ULL, // taco
    0x2559ba9e0e35b891ULL, // trotter
    0xbcaf15c845737bddULL, // vivanite
    0x2d3ad15fd56bcbc0ULL, // voyager
    0x9694ffec76339500ULL, // youga2
    0x96e180fbd7265f71ULL, // yougaxl
    0xe1548070616d0eaaULL, // bfinjection4
    0xb1aabbe379e6c06bULL, // benson
    0x2e5f37f8732e594fULL, // mule
};
static_assert(std::size(models)==modelCount+1);
constexpr u32 hash(const char* s){
    u32 h=0;while(*s){h+=u8(*s++);h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;return h+(h<<15);
}
constexpr u32 weather[]={0,hash("am_clear"),hash("am_sunny"),hash("am_clouds"),hash("am_rain"),hash("am_fog"),hash("am_thunder")};
Vector3 game(Vec v){return {v.x,v.y,v.z,0};}
Vec vec(Vector3 p){return {p.x,p.y,p.z};}
bool exists(Entity e){return e.valid()&&ENTITY::DOES_ENTITY_EXIST(e);}
u64 model(Entity e){return vh::invoke<u64>(0x6DEF2C9A2589560Cull,e);}
bool ownsPed(Entity e){return exists(e)&&e!=PLAYER::PLAYER_PED_ID()&&model(e)==civilian&&!PED::IS_PED_A_PLAYER(e);}
bool ownsCar(Entity e){
    if(!exists(e))return false;Entity me=PLAYER::PLAYER_PED_ID();
    if(exists(me)&&PED::GET_VEHICLE_PED_IS_USING(me,FALSE)==e)return false;
    u64 k=model(e);return std::find(models+1,models+modelCount+1,k)!=models+modelCount+1;
}
void removeProxy(Entity& e,bool car=false){
    Entity ref=e;e={};
    if(car){if(ownsCar(ref)&&!VEHICLE::GET_PED_IN_VEHICLE_SEAT(ref,-1).valid())VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&ref));}
    else if(ownsPed(ref))PED::DELETE_PED(reinterpret_cast<Any>(&ref));
}
void resetWeather(){if(changedWeather){MISC::CLEAR_WEATHER_TYPE_PERSIST();changedWeather=false;}}
u8 modelIndex(u64 key);
#include "parts.inc"
void cleanup(bool keep=false){
    ++generation;target={};renderID=renderCar=0;lastGait=255;
    removeProxy(driver);removeProxy(guide);
    lastMotion=0;
    if(keep)return;
    vehicleReplay={};
    if(exists(vehicle)&&model(vehicle)==vehicleKey){
        if(ownsCar(vehicle)&&!VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle,-1).valid())removeProxy(vehicle,true);
        else{
            ENTITY::SET_ENTITY_INVINCIBLE(vehicle,FALSE);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&vehicle));
        }
    }
    vehicle={};vehicleKey=0;borrowed=false;
}
void place(Entity e,Vec p){if(p.bounded(30000))ENTITY::SET_ENTITY_COORDS_NO_OFFSET(e,game(p),TRUE,TRUE,FALSE,-1.f);}
#include "street.inc"
void spawn(void*){
    const auto serial=generation;const auto s=target;
    if(!active||!s.valid()){queued=false;return;}
    auto make=[&](Entity& e,bool car,bool hide){
        if(!active||serial!=generation||e.valid())return;
        auto pose=car?s.vehicle:s.ped;
        u64 key=car?models[s.vehicleModel()]:civilian;
        // Only literal local keys. ViceHook spawn waits for creation, not model streaming.
        constexpr u64 request=0x9DB903CF05D701C5ULL,loaded=0x622A2E49ED7C4747ULL,release=0xD742B065B5269106ULL;
        if(!nativeExists(request)||!nativeExists(loaded)||!nativeExists(release))return;
        vh::invoke<void>(request,key,FALSE);
        for(int attempt=0;attempt<80&&active&&generation==serial&&!vh::invoke<bool>(loaded,key);++attempt){
            scriptWait(50);
        }
        if(!active||generation!=serial||!vh::invoke<bool>(loaded,key)){vh::invoke<void>(release,key);return;}
        pose=car?target.vehicle:target.ped;
        Entity fresh{};float yaw=pose.q.degrees().z;
        bool ok=car?spawnVehicle(key,game(pose.p),yaw,&fresh)!=0:spawnPed(key,game(pose.p),yaw,&fresh)!=0;
        vh::invoke<void>(release,key);
        if(!ok||!exists(fresh))return;
        if(!active||generation!=serial||model(fresh)!=key){removeProxy(fresh,car);return;}
        if(car?!ownsCar(fresh):!ownsPed(fresh))return;
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(fresh,TRUE,TRUE);
        ENTITY::SET_ENTITY_INVINCIBLE(fresh,TRUE);
        if(!car){PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(fresh,TRUE);PED::SET_PED_KEEP_TASK(fresh,TRUE);}
        if(hide){ENTITY::SET_ENTITY_VISIBLE(fresh,FALSE);ENTITY::SET_ENTITY_ALPHA(fresh,0,FALSE);
            ENTITY::SET_ENTITY_COLLISION(fresh,FALSE,FALSE,FALSE);ENTITY::FREEZE_ENTITY_POSITION(fresh,TRUE);}
        e=fresh;if(car){vehicleKey=key;vehicleReplay={};}
    };
    make(driver,false,false);
    if(!s.car)make(guide,false,true);
    if(s.vehicleId())make(vehicle,true,false);
    queued=false;
}
State capture(u64 t){
    auto ped=PLAYER::PLAYER_PED_ID();if(!exists(ped))return {};
    auto car=PED::GET_VEHICLE_PED_IS_USING(ped,FALSE);
    if(!exists(car)||VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,-1)!=ped)car={};
    State s{};s.id=s.seq=1;s.stamp=t;
    s.ped.p=vec(ENTITY::GET_ENTITY_COORDS(ped,FALSE));
    s.ped.q=Quat::fromDegrees({0,0,ENTITY::GET_ENTITY_HEADING(ped)});
    float dt=t>lastSample?float(t-lastSample)*.001f:0.f;
    captureVehicle(s,car,t);
    if(!car.valid())s.motion=motionOf(ped);
    if(!car.valid())s.gait=TASK::IS_PED_SPRINTING(ped)?3:TASK::IS_PED_RUNNING(ped)?2:TASK::IS_PED_WALKING(ped)?1:0;
    if(captured.id&&captured.car==s.car&&dt>.004f&&dt<.3f){
        auto v=(s.active().p-captured.active().p)*(1.f/dt);
        if(v.norm()<(s.car?150.f:18.f)){s.ped.v=v;if(s.car)s.vehicle.v=v;}
    }
    lastLocalCar=car;
    int minute=CLOCK::GET_CLOCK_HOURS()*60+CLOCK::GET_CLOCK_MINUTES();
    if(minute>=0&&minute<1440)s.minutes=u16(minute);
    auto w=MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME();for(u8 i=1;i<=6;i++)if(weather[i]==w)s.weather=i;
    s.flags=activity|(streetEnabled?ShareTraffic:0);
    if(nativeExists(0xF6740262543ACD06ULL))s.wanted=u8(std::clamp(PLAYER::GET_PLAYER_WANTED_LEVEL(ped),0,5));
    if(activity==Duel&&!s.car&&ownsPed(driver)&&!(api.get_state(api.context)&(KEROSENE_STATE_MENU_OPEN|KEROSENE_STATE_CLEAN_MODE))){
        float x{},y{};Vec point=vec(ENTITY::GET_ENTITY_COORDS(driver,FALSE));point.z+=.55f;
        if(screen(point,x,y)&&std::abs(x-.5f)<.026f&&std::abs(y-.5f)<.046f&&
           nativeExists(0xD2DC5E5303200848ULL)&&ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped,driver,TRUE,FALSE))
            s.flags|=OnTarget;
    }
    return s.valid()?s:State{};
}
void show(State s,u64 t){
    if(!world||view.isHost||!s.valid()||!captured.id)resetWeather();
    else if(t>lastWorld+2000){
        CLOCK::SET_CLOCK_TIME(s.minutes/60,s.minutes%60,0,FALSE);
        if(s.weather){MISC::SET_WEATHER_TYPE(weather[s.weather],TRUE,TRUE,FALSE,0.f,TRUE,FALSE);changedWeather=true;}
        else resetWeather();
        lastWorld=t;
    }
    if(!s.valid()||!captured.id||(s.active().p-captured.active().p).norm()>500){
        if(renderID)cleanup();return;
    }
    if(s.id!=renderID||s.vehicleId()!=renderCar||!!target.car!=!!s.car||s.vehicleModel()!=target.vehicleModel()){
        bool keep=s.id==renderID&&s.parked&&s.parked==renderCar&&!borrowed&&vehicleKey==models[s.parkedModel];
        cleanup(keep);renderID=s.id;renderCar=s.vehicleId();lastSpawn=0;
    }
    target=s;
    if(!ownsPed(driver))driver={};
    if(!ownsPed(guide))guide={};
    if(vehicle.valid()&&(!exists(vehicle)||model(vehicle)!=vehicleKey)){vehicle={};vehicleKey=0;}
    if(vehicle.valid()&&!ownsCar(vehicle)){
        if(!borrowed)api.notify(api.context,"Local vehicle in use. Remote driving paused.");
        borrowed=true;return;
    }
    if(borrowed&&vehicle.valid()){cleanup();return;}
    if(!driver.valid()||(!s.car&&!guide.valid())||(s.vehicleId()&&!vehicle.valid())){
        if(!queued&&t>=lastSpawn+2500){
            lastSpawn=t;queued=api.post_job(api.context,"ViceFusion remote",spawn,nullptr)==KEROSENE_OK;
        }
        if(!driver.valid()||!(s.car?vehicle:guide).valid())return;
    }
    if(s.car){
        auto seated=VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle,-1);
        if(seated.valid()&&seated!=driver)return;
        if(seated!=driver&&t>lastSeat+600){PED::SET_PED_INTO_VEHICLE(driver,vehicle,-1);lastSeat=t;}
        if(seated==driver)vehicleReplay.apply(vehicle,s.parts,t);
        Vec error=s.vehicle.p-vec(ENTITY::GET_ENTITY_COORDS(vehicle,FALSE));
        if(error.norm()>1.5f)place(vehicle,s.vehicle.p);
        auto v=s.vehicle.v+error*(error.norm()<=1.5f?4.f:0.f);
        if(v.norm()<160)ENTITY::SET_ENTITY_VELOCITY(vehicle,game(v));
        ENTITY::SET_ENTITY_ROTATION(vehicle,game(s.vehicle.q.degrees()),0,FALSE);
    }else{
        if(s.parked&&vehicle.valid()&&ownsCar(vehicle)&&!VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle,-1).valid()){
            if((s.vehicle.p-vec(ENTITY::GET_ENTITY_COORDS(vehicle,FALSE))).norm()>.4f){
                place(vehicle,s.vehicle.p);ENTITY::SET_ENTITY_ROTATION(vehicle,game(s.vehicle.q.degrees()),0,FALSE);
            }
            vehicleReplay.apply(vehicle,s.parts,t);
        }
        if(s.motion==Jumping&&lastMotion!=Jumping&&t>=jumped+800&&nativeExists(0xFB1F984EF51BF79EULL)){
            TASK::TASK_JUMP(driver,FALSE);jumped=t;lastGait=255;
        }
        lastMotion=s.motion;if(jumped&&t<jumped+360)return;
        auto err=s.ped.p-vec(ENTITY::GET_ENTITY_COORDS(driver,FALSE));
        if(err.norm()>(s.gait?3.5f:.30f))place(driver,s.ped.p);
        place(guide,s.ped.p+s.ped.v*.19f);
        if(lastGait!=s.gait||t>lastTask+1600){
            if(!s.gait)TASK::TASK_STAND_STILL(driver,-1);
            else TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(driver,guide,Vector3{},float(s.gait),-1,.18f,TRUE,FALSE,FALSE,FALSE,FALSE);
            lastGait=s.gait;lastTask=t;
        }
        if(!s.gait)ENTITY::SET_ENTITY_HEADING(driver,s.ped.q.degrees().z);
    }
}
#include "hud.inc"
void clearRound(){
    activity=0;world=streetEnabled=false;lastLocalCar={};captured={};lastWorld=0;
    if(active){
        if(modeItem)api.item_set_list(api.context,modeItem,0);
        if(worldItem)api.item_set_toggle(api.context,worldItem,0);
        if(streetItem)api.item_set_toggle(api.context,streetItem,0);
    }
    parkedCar={};lastDetails=parkedUntil=0;adaptive=24;pressure=recovery=0;
    cleanup();resetWeather();clearRoad();
}
void leave(){
    pending=None;
    if(!departure.pending()&&view.epoch){
        departure.begin(view.epoch,now());
        bridge.access([](Mail& m){departure.deliver(m);});
    }
    view={};clearRound();
    if(!active)bridge.close();
}
void tick(void*,double dt){
    u64 t=now();if(dt>0&&dt<1)fps=fps==0?float(1/dt):.93f*fps+.07f*float(1/dt);
    if(t>=lastCheck+800){lastCheck=t;bridge.open(false);}
    if(departure.pending()){
        bridge.access([](Mail& m){departure.deliver(m);});
        if(departure.pending()&&t>=departure.until){
            api.notify(api.context,"Leave timed out. Check the companion before reconnecting.");
            bridge.close();departure={};lastCheck=t;
        }
        return;
    }
    bool online=view.phase==Online;
    if(view.phase==Online&&t>=lastSample+14){captured=capture(t);lastSample=t;}
    bool ok=bridge.access([&](Mail& m){
        m.gameTick=t;m.local=captured;m.localRoad=localRoad;
        if(pending&&m.command==None){
            strcpy_s(m.ip,cfg.ip.c_str());strcpy_s(m.name,cfg.name.c_str());m.port=cfg.port;
            m.command=pending;pending=None;
        }
        view=m;
    });
    if(!view.netTick||t>view.netTick+1800){view={};if(ok)bridge.close();}
    if(view.phase==Online){
        t=now();show(view.remote,t);streetTick(t);drawHud(t);
    }else if(online)clearRound();
    else captured={};
}
void startSession(void*){
    if(departure.pending()){api.notify(api.context,"Finishing disconnect");return;}
    if(view.phase==Connecting||view.phase==Online){api.notify(api.context,"Disconnect first.");return;}
    if(!view.phase||!cfg.valid()||(!view.lan&&cfg.ip!="127.0.0.1")){api.notify(api.context,"Check bridge, private IP and runtime policy.");return;}
    pending=view.guest?Join:Host;
}
void disconnect(void*){leave();}
void effects(void*,const KeroEventV1*){leave();}
void nameInput(void*,const char* value){
    if(value&&nameOK(value))cfg.name=value;
    else {api.item_set_text(api.context,nameItem,cfg.name.c_str());api.notify(api.context,"Use 1-16 letters, numbers, hyphens or underscores.");}
}
void ipInput(void*,const char* value){
    if(value&&addressOK(value,true))cfg.ip=value;
    else {api.item_set_text(api.context,ipItem,cfg.ip.c_str());api.notify(api.context,"Enter a LAN or Hamachi IPv4 only. Port goes below.");}
}
void useHamachi(void*){
    if(view.phase==Online||view.phase==Connecting||departure.pending()){api.notify(api.context,"Disconnect first.");return;}
    if(view.guest){api.notify(api.context,"Guests use the host's invite. Select Enter Room.");return;}
    if(!view.phase){api.notify(api.context,"Open ViceFusion.exe and press H first.");return;}
    view.hamachi[15]=0;
    if(!hamachiAddress(view.hamachi)){api.notify(api.context,"Start Hamachi, then reopen ViceFusion.exe and press H.");return;}
    cfg.ip=view.hamachi;api.item_set_text(api.context,ipItem,cfg.ip.c_str());
    api.notify(api.context,"Hamachi selected. Go back and choose Enter Room.");
}
void portInput(void*,int v){if(v>=1024&&v<=65535)cfg.port=u16(v);}
void setWorld(void*,int v){world=v!=0;if(!world)resetWeather();}
void info(void* key,char* dst,u32 n){
    if(!dst||!n)return;
    auto& d=view.metrics;auto row=reinterpret_cast<uintptr_t>(key);
    const char* phases[]={"Start bridge","Ready","Connecting","Connected","Check settings","See console"};
    switch(row){
        case 0:snprintf(dst,n,"%s",departure.pending()?"Leaving":phases[view.phase<=Failed?view.phase:0]);break;
        case 1:snprintf(dst,n,"%s",view.phase?(view.guest?"Join session":"Host session"):"Bridge offline");break;
        case 2:snprintf(dst,n,"%.16s",d.remotes?d.peer:"Waiting");break;
        case 3:snprintf(dst,n,"%u / %u",d.remotes,d.cars);break;
        case 4:snprintf(dst,n,"%.1f / %.1f ms",d.rtt,d.jitter);break;
        case 5:snprintf(dst,n,"%.2f%%",d.loss);break;
        case 6:snprintf(dst,n,"%.1f / %.1f KB/s",d.inBps/1000,d.outBps/1000);break;
        case 7:snprintf(dst,n,"%.1f Hz / %.0f ms",d.hz,d.buffer);break;
        case 8:snprintf(dst,n,"%.2f m / %.0f FPS",d.correction,fps);break;
        case 9:snprintf(dst,n,"%s",!view.phase?"Open companion":view.lan?"LAN / Hamachi":"Loopback only");break;
        case 10:snprintf(dst,n,"TLS 1.3 / pinned");break;
        case 11:snprintf(dst,n,"Manual review");break;
        case 12:snprintf(dst,n,"0.5.0 preview 2");break;
        case 13:snprintf(dst,n,"%s",!renderID?"Inactive":driver.valid()?"Spawned":"Waiting for model");break;
        case 14:snprintf(dst,n,"%s",view.board.valid()?modes[view.board.votes[view.isHost?1:0]]:"Waiting");break;
        case 15:snprintf(dst,n,"%s",!streetEnabled?"Off":!view.board.source?"Waiting for both":view.board.source==(view.isHost?1:2)?"Sharing":"Receiving");break;
        case 16:snprintf(dst,n,"%s",rules(activity));break;
        case 17:snprintf(dst,n,"%.15s:%u",view.guest?view.endpoint:cfg.ip.c_str(),unsigned(view.guest?view.invitePort:cfg.port));break;
        case 18:snprintf(dst,n,"%u / %u",unsigned(captured.wanted),unsigned(view.remote.wanted));break;
        case 19:snprintf(dst,n,"%s",!view.remote.id?"Waiting":borrowed?"Local car in use":renderID?(driver.valid()?"In range":"Streaming"):"Outside range");break;
        case 20:snprintf(dst,n,"%s",view.phase!=Online?"Offline":view.isHost?"Owner":"Guest");break;
        case 21:snprintf(dst,n,"%u / %d",roadCount(),localRoad.seq?roadCapacity:budget());break;
        case 22:{
            auto p=view.remote.parts;
            if(!view.remote.vehicleId()||!p.body||!p.engine)snprintf(dst,n,"Unavailable");
            else snprintf(dst,n,"%u%% / %u%%",unsigned(p.body)-1,unsigned(p.engine)-1);
            break;
        }
        case 23:{
            auto p=view.remote.parts;
            if(!view.remote.vehicleId()||!p.known)snprintf(dst,n,"Unavailable");
            else snprintf(dst,n,"%d open / %d broken / %d flat",std::popcount(p.open),std::popcount(p.damaged),std::popcount(p.flat));
            break;
        }
        default:*dst=0;
    }
}
}
extern "C" KEROSENE_EXPORT int32_t kerosene_addon_info(KeroseneAddonInfoV1* out){
    if(!out||out->size<sizeof(*out))return KEROSENE_BAD_ARG;
    out->abi_major=1;out->abi_minor=1;out->flags=0;
    strcpy_s(out->id,"org.vicefusion.private");strcpy_s(out->name,"ViceFusion");strcpy_s(out->version,"0.5.0");return 0;
}
extern "C" KEROSENE_EXPORT int32_t kerosene_addon_init(const KeroseneApiV1* a){
    if(!a||!KEROSENE_API_HAS(a,item_set_saved)||a->abi_major!=1||a->abi_minor<1||
        a->game_build!=1794606036u||a->kerosene_major||a->kerosene_minor!=12||a->kerosene_patch!=0||
        getHookVersion()!=0x000305u)return KEROSENE_UNSUPPORTED_ABI;
    api=*a;auto c=api.context;findTrainer(a);departure={};activity=0;world=streetEnabled=false;
    auto root=api.menu_create(c,"ViceFusion"),settings=api.menu_create(c,"Network Settings"),
         diagnostics=api.menu_create(c,"Performance Diagnostics"),security=api.menu_create(c,"Security & About");
    auto activities=api.menu_create(c,"Activities"),city=api.menu_create(c,"Shared Streets");
    if(!root||!settings||!diagnostics||!security||!activities||!city)return KEROSENE_ERROR;
    auto label=[&](KeroMenu menu,const char* title,uintptr_t k,const char* help=""){
        api.add_info(c,menu,title,help,info,reinterpret_cast<void*>(k));
    };
    api.add_header(c,root,"PRIVATE ROOM   /   2 PLAYERS");
    label(root,"Status",0);label(root,"Companion",1,"Open ViceFusion.exe. Press H to host or J to paste a private invite.");
    label(root,"Destination",17,"Check the address first. Hosts choose LAN or Hamachi in Network Settings. Guests use the ticket.");
    auto action=api.add_action(c,root,"Enter Room","Confirm the destination above. 127.0.0.1 stays on this computer.",startSession,nullptr);
    api.add_link(c,root,"Network Settings","Set name, host address and port before entering.",settings);
    label(root,"Friend",2);label(root,"Role",20);
    api.add_header(c,root,"SANDBOX");
    api.add_link(c,root,"Activities","Free Roam, Crown Run, Lock Duel or Hot Pursuit. Both players pick the same game.",activities);
    api.add_link(c,root,"Shared Streets","Traffic, wanted status, host weather and clock.",city);
    api.add_toggle(c,root,"Show HUD","Hide the corner score, remote marker and duel reticle.",1,[](void*,int v){hud=v!=0;},nullptr);
    api.add_link(c,root,"Diagnostics","Connection quality and character status.",diagnostics);
    api.add_link(c,root,"Security & About","Privacy and build information.",security);
    api.add_action(c,root,"Disconnect","Stop sharing and clear remote actors.",disconnect,nullptr);
    api.add_header(c,activities,"MATCH YOUR FRIEND'S PICK");
    modeItem=api.add_list(c,activities,"Your pick","Select Free Roam to stop competing. Rematches start after eight seconds.",modes,4,0,
        [](void*,int value){
            if(value<0||value>3)return;
            if(value==Duel&&(!project||!nativeExists(0xD2DC5E5303200848ULL))){
                api.item_set_list(api.context,modeItem,activity);api.notify(api.context,"Duel needs projection and sight checks.");return;
            }
            activity=u8(value);
        },nullptr);
    label(activities,"Friend's pick",14);label(activities,"Goal",16);
    api.add_action(c,activities,"Return to Free Roam","Withdraw from any round immediately.",[](void*){
        activity=Roam;api.item_set_list(api.context,modeItem,0);
    },nullptr);
    api.add_header(c,activities,"HOW TO PLAY");
    api.add_info(c,activities,"Crown Run","Carry the crown for 45 seconds in total. Close to 3 m on foot or 6 m in a car to steal it. Separate after a tag.",nullptr,nullptr);
    api.add_info(c,activities,"Lock Duel","On foot, keep your rival centered for 0.7 seconds within 55 m. First to five. No health changes.",nullptr,nullptr);
    api.add_info(c,activities,"Hot Pursuit","Both drive. The runner survives for 90 seconds. The chaser must hold within 10 m for two seconds.",nullptr,nullptr);
    api.add_header(c,city,"LOCAL CHOICES");
    streetItem=api.add_toggle(c,city,"Mirror nearby cars","Both opt in. Up to 24 visual copies. Sirens get priority. Local traffic keeps running.",0,
        [](void*,int v){
            streetEnabled=v&&nearby;
            if(!streetEnabled){clearRoad();if(v){api.item_set_toggle(api.context,streetItem,0);api.notify(api.context,"Requires the matching 0.5 trainer.");}}
        },nullptr);
    api.item_set_badge(c,streetItem,KEROSENE_BADGE_EXP);
    label(city,"Street mirror",15,"The player with more wanted stars supplies nearby cars. No remote changes to police AI.");
    api.add_list(c,city,"Traffic detail","Local display limit. Auto reduces the count if the frame rate stays low.",densities,4,density,
        [](void*,int v){if(v>=0&&v<4)density=v;},nullptr);
    label(city,"Street cars",21,"Shared or spawned cars and current limit. Visual copies have no collision.");
    label(city,"Friend's body / engine",22,"Reported condition of a supported vehicle. No changes to your car.");
    label(city,"Doors and tires",23,"Door states animate on the remote copy. Broken doors are reported here.");
    label(city,"Wanted stars  /  you and friend",18);
    worldItem=api.add_toggle(c,city,"Follow host time & weather","Guest only. Six weather presets. Clock changes can remain after disconnect.",0,setWorld,nullptr);
    nameItem=api.add_text_input(c,settings,"Player name","1 to 16 letters, numbers, dash or underscore. Applies next session.","Player name",cfg.name.c_str(),nameInput,nullptr);
    api.add_action(c,settings,"Use my Hamachi IP","Host only. Start Hamachi, open ViceFusion.exe, press H, then select this option.",useHamachi,nullptr);
    ipItem=api.add_text_input(c,settings,"Direct Connect","Host IPv4 only. A guest uses the ticket address.","LAN or Hamachi IPv4",cfg.ip.c_str(),ipInput,nullptr);
    api.item_set_saved(c,nameItem,1);api.item_set_saved(c,ipItem,1);
    api.item_set_saved(c,api.add_int(c,settings,"Port","Use the same transport build and port.",cfg.port,1024,65535,1,"%d",portInput,nullptr),1);
    label(settings,"Network access",9,"Hamachi requires both PCs on the same Hamachi network. No discovery broadcasts.");
    label(diagnostics,"Friend",19);label(diagnostics,"Remote actor",13);
    label(diagnostics,"Remote players / vehicles",3);label(diagnostics,"RTT / jitter",4);
    label(diagnostics,"Snapshot gaps",5,"Relay to client only, including late packets.");
    label(diagnostics,"Payload in / out",6);label(diagnostics,"Updates / buffer",7);label(diagnostics,"Correction / frame rate",8);
    label(security,"Transport",10,"Pinned server certificate and a separate role invite.");
    label(security,"Connection policy",9);label(security,"Upstream updates",11,"Manual update review. No automatic installs.");
    label(security,"About ViceFusion",12,"Two players. Test on isolated offline saves only.");
    if(!action||!modeItem||!ipItem||!nameItem||!worldItem||!streetItem||api.subscribe(c,KEROSENE_EVENT_EFFECTS_OFF,effects,nullptr)<=0||api.register_tick(c,tick,nullptr)!=0)return KEROSENE_ERROR;
    active=true;queued=streetQueued=false;hud=true;return 0;
}
extern "C" KEROSENE_EXPORT void kerosene_addon_shutdown(){active=false;leave();}
