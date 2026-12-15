#pragma once
#include "session.hpp"
#include <windows.h>
#include <sddl.h>
namespace vf {
enum Cmd:u32 {None,Host,Join,Leave};
enum Phase:u32{Offline,Ready,Connecting,Online,Denied,Failed};
struct Mail {
    u32 version{0x56460502};u32 command{},phase{},lan{},guest{},isHost{};
    u64 epoch{},request{},ack{};
    u64 gameTick{},netTick{};u16 port{37941};char ip[16]{},name[17]{};
    State local{},remote{};Stats metrics{};Score board{};StreetView localRoad{},remoteRoad{};
    u64 roadTick{},boardTick{};char endpoint[16]{},hamachi[16]{};u16 invitePort{};
};
static_assert(std::is_trivially_copyable_v<Mail>);
class Bridge {
    HANDLE mapping{},mutex{};Mail* data{};
#ifdef VF_TEST_IPC
    static constexpr auto file=L"Local\\ViceFusion.Tests.Data.0502",lock=L"Local\\ViceFusion.Tests.Lock.0502";
#else
    static constexpr auto file=L"Local\\ViceFusion.Data.0502",lock=L"Local\\ViceFusion.Lock.0502";
#endif
public:
    Bridge()=default;Bridge(const Bridge&)=delete;
    void close(){if(data)UnmapViewOfFile(data);if(mapping)CloseHandle(mapping);if(mutex)CloseHandle(mutex);
        mapping=mutex=nullptr;data=nullptr;}
    ~Bridge(){close();}
    bool open(bool create){
        if(data)return true;
        close();
        if(create){
            // Session-local namespace, non-inheritable handles, token default DACL (never a NULL DACL).
            mutex=CreateMutexW(nullptr,FALSE,lock);
            if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){close();return false;}
            mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Mail),file);
            const bool ok=mapping&&GetLastError()!=ERROR_ALREADY_EXISTS;
            if(!ok){close();return false;}
        }else{
            mutex=OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,lock);
            if(mutex)mapping=OpenFileMappingW(FILE_MAP_WRITE,FALSE,file);
        }
        if(mapping)data=static_cast<Mail*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(Mail)));
        if(!data){
#ifdef VF_TEST_IPC
            std::fprintf(stderr,"IPC open failure %lu mutex=%d map=%d\n",GetLastError(),mutex!=nullptr,mapping!=nullptr);
#endif
            close();return false;
        }
        if(create){*data=Mail{};data->epoch=(now()<<16)^GetCurrentProcessId();}
        return true;
    }
    template<class F> bool access(F f){
        if(!data)return false;
        auto r=WaitForSingleObject(mutex,0);
        if(r==WAIT_ABANDONED){ReleaseMutex(mutex);close();return false;}
        if(r!=WAIT_OBJECT_0)return false;
        bool ok=data->version==0x56460502;
        if(ok)f(*data);
        ReleaseMutex(mutex);return ok;
    }
};
// A leave request takes priority over queued joins. A replacement companion is a new session.
struct Departure {
    u64 epoch{},request{},until{};
    bool pending()const{return request!=0;}
    void begin(u64 session,u64 t){epoch=session;request=t?t:1;until=t+4200;}
    void deliver(Mail& m){
        if(!pending())return;
        if(m.epoch!=epoch||m.ack==request){*this={};return;}
        m.gameTick=0;m.local={};m.localRoad={};m.command=Leave;m.request=request;
    }
};
inline bool currentCapture(const State& s,u64 t){return s.valid()&&s.stamp<=t&&t-s.stamp<=125;}
} // vf
