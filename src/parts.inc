// The installed SDK has no verified continuous angle getter. Use the game's own animation on an edge.
constexpr int wheels[]={0,1,4,5};
u8 condition(float v){return std::isfinite(v)?u8(1+std::clamp(v*.1f,0.f,100.f)):0;}
Parts inspectParts(Entity e){
    Parts p{};
    if(nativeExists(0x187C68171888220CULL)&&nativeExists(0xC3856EF8851E6EEBULL)){
        int n=std::clamp(VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(e),0,6);
        for(int i=0;i<n;i++){
            auto bit=u8(1u<<i);p.known|=bit;
            if(nativeExists(0xFD52CBFD168644A9ULL)&&VEHICLE::_IS_VEHICLE_DOOR_BROKEN(e,i))p.damaged|=bit;
            else if(VEHICLE::IS_VEHICLE_DOOR_FULLY_OPEN(e,i))p.open|=bit;
        }
    }
    for(int i=0;i<4;i++){
        if(nativeExists(0x0522993D57192214ULL)&&VEHICLE::IS_VEHICLE_TYRE_BURST(e,wheels[i],FALSE))p.flat|=u8(1<<i);
        if(nativeExists(0xC1FA4ED3F186EF59ULL)&&!VEHICLE::IS_VEHICLE_WINDOW_INTACT(e,i))p.glass|=u8(1<<i);
    }
    if(nativeExists(0x81CC3E91BDEEC47AULL))p.body=condition(VEHICLE::GET_VEHICLE_BODY_HEALTH(e));
    if(nativeExists(0xBC4DDF7E6F240053ULL))p.engine=condition(VEHICLE::GET_VEHICLE_ENGINE_HEALTH(e));
    if(nativeExists(0x2BD8340A7E0612F6ULL)&&VEHICLE::IS_VEHICLE_SIREN_ON(e))p.signals|=1;
    if(nativeExists(0xC32047AEEAF9E21BULL)&&VEHICLE::IS_VEHICLE_SIREN_AUDIO_ON(e))p.signals|=2;
    return p;
}
struct Replay{
    Parts shown{};u64 next{};
    void apply(Entity e,Parts p,u64 t){
        if(t<next||!p.valid())return;
        next=t+65;
        PanelChanges delta=compareParts(shown,p);
        if((delta.open||delta.close)&&nativeExists(0x187C68171888220CULL)){
            int count=std::clamp(VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(e),0,6);
            for(int i=0;i<count;i++){
                if((delta.open&(1<<i))&&nativeExists(0x5B98DBEDAAF31C6DULL))VEHICLE::SET_VEHICLE_DOOR_OPEN(e,i,FALSE,FALSE);
                if((delta.close&(1<<i))&&nativeExists(0xE02F15F695C3DB46ULL))VEHICLE::SET_VEHICLE_DOOR_SHUT(e,i,FALSE);
            }
        }
        for(int i=0;i<4;i++){
            int bit=1<<i;
            if((delta.flat&bit)&&nativeExists(0x7EBEF0D1E7E88C8DULL))VEHICLE::SET_VEHICLE_TYRE_BURST(e,wheels[i],FALSE,100.f);
            if((delta.fix&bit)&&nativeExists(0xE96DF8FD94B93678ULL))VEHICLE::SET_VEHICLE_TYRE_FIXED(e,wheels[i]);
            // Reversible visual approximation. Never destroy glass on a local actor.
            if((delta.down&bit)&&nativeExists(0x295C2A6C00FD3840ULL))VEHICLE::ROLL_DOWN_WINDOW(e,i);
            if((delta.up&bit)&&nativeExists(0xDA11EA31D6B94BA3ULL))VEHICLE::ROLL_UP_WINDOW(e,i);
        }
        shown=p;
    }
};
Replay vehicleReplay{};
Entity parkedCar{};u64 parkedKey{},parkedUntil{},lastDetails{},detailKey{};Parts detailCache{};
u8 lastMotion{};u64 jumped{};
u8 motionOf(Entity e){
    if(nativeExists(0xA7E3A4AAB81B1688ULL)&&PED::IS_PED_RAGDOLL(e))return Fallen;
    if(nativeExists(0xA8DDB87144F9D4D4ULL)&&PED::IS_PED_GETTING_INTO_A_VEHICLE(e))return Entering;
    if(nativeExists(0xB74019DCAC1734B0ULL)&&PED::IS_PED_CLIMBING(e))return Climbing;
    if(nativeExists(0xED6A4B3D621CD89CULL)&&PED::IS_PED_SWIMMING(e))return Swimming;
    if(nativeExists(0xFF5F4068312543A6ULL)&&PED::IS_PED_JUMPING(e))return Jumping;
    if(nativeExists(0x4A3A181499F79EF6ULL)&&PED::IS_PED_DUCKING(e))return Ducking;
    return Regular;
}
const char* motionName(u8 motion){
    constexpr const char* labels[]={"On foot","Jumping","Climbing","Swimming","Crouched","Fallen","Getting in"};
    return motion<=Entering?labels[motion]:"On foot";
}
void captureVehicle(State& s,Entity current,u64 t){
    if(current.valid()){
        if(current!=lastLocalCar){++localSerial;lastDetails=0;}
        parkedCar=current;parkedKey=model(current);parkedUntil=t+90000;
        s.car=localSerial;s.model=modelIndex(parkedKey);if(!s.model)s.model=1;
    }else{
        if(t>parkedUntil||!exists(parkedCar)||model(parkedCar)!=parkedKey||
           VEHICLE::GET_PED_IN_VEHICLE_SEAT(parkedCar,-1).valid()){parkedCar={};return;}
        s.parked=localSerial;s.parkedModel=modelIndex(parkedKey);if(!s.parkedModel)s.parkedModel=1;
    }
    auto pos=vec(ENTITY::GET_ENTITY_COORDS(parkedCar,FALSE));
    if(!s.car&&(!pos.bounded(30000)||(pos-s.ped.p).norm()>120.f)){
        parkedCar={};s.parked=0;s.parkedModel=0;return;
    }
    s.vehicle.p=pos;s.vehicle.q=Quat::fromDegrees(vec(ENTITY::GET_ENTITY_ROTATION(parkedCar,0)));
    if(parkedKey==models[s.vehicleModel()]){
        if(!lastDetails||t>=lastDetails+60||detailKey!=parkedKey){
            detailCache=inspectParts(parkedCar);lastDetails=t;detailKey=parkedKey;
        }
        s.parts=detailCache;
    }
}
