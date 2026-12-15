#pragma once
#include "identity.hpp"
#include <vector>
#include <msquic.h>
#include "runtime.hpp"
#if !VF_LAN
#error Only an explicitly pinned, patched MsQuic build may be used.
#endif
namespace vf {
struct Transport {
    HMODULE mod{};const QUIC_API_TABLE* q{};
    using Close=void(QUIC_API*)(const void*);Close close{};
    Transport(){
        // Hash the same protected file while denying write/delete sharing. No DLL search by basename.
        HANDLE h=CreateFileW(VF_RUNTIME,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        check(h!=INVALID_HANDLE_VALUE,"Pinned Microsoft runtime missing");
        struct Held {HANDLE h;~Held(){CloseHandle(h);}} held{h};
        LARGE_INTEGER size{};check(GetFileSizeEx(h,&size)&&size.QuadPart>0&&size.QuadPart<16000000,"Unexpected runtime length");
        auto data=std::make_unique<u8[]>(size.LowPart);DWORD n=0;
        check(ReadFile(h,data.get(),size.LowPart,&n,nullptr)&&n==size.LowPart&&hex(digest({data.get(),n}))==VF_HASH,"Runtime changed");
        check(!GetModuleHandleW(L"msquic.dll"),"Unexpected preloaded MsQuic");
        mod=LoadLibraryExW(VF_RUNTIME,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!mod)throw std::runtime_error("Loading pinned MsQuic failed");
        using Open=QUIC_STATUS(QUIC_API*)(u32,const void**);
        auto open=std::bit_cast<Open>(GetProcAddress(mod,"MsQuicOpenVersion"));
        close=std::bit_cast<Close>(GetProcAddress(mod,"MsQuicClose"));
        if(!open||!close){FreeLibrary(mod);throw std::runtime_error("Missing MsQuic v2 exports");}
        const void* api{};status(open(2,&api),"MsQuicOpenVersion");q=static_cast<const QUIC_API_TABLE*>(api);
    }
    ~Transport(){if(q)close(q);if(mod)FreeLibrary(mod);}
    Transport(const Transport&)=delete;
};
struct Slot {
    const QUIC_API_TABLE* q{};HQUIC conn{};std::atomic<HQUIC> stream{};
    bool server{};Hash expected{};std::atomic<bool> pinned{},connected{},done{},bad{},dgram{};
    std::atomic<int> phase{}; // 0 free, 1 in listener callback, 2 owned by polling thread
    std::atomic<long> failure{};std::atomic<unsigned> pending{};
    std::mutex gate;std::vector<Packet> incoming=std::vector<Packet>(128);size_t head{},count{};Frame partial{};size_t used{};
    Rate input{};u64 started{};bool closing{};u64 rx{},tx{};
    void init(const QUIC_API_TABLE* table,HQUIC h,bool serving,Hash pin={}){
        q=table;conn=h;server=serving;expected=pin;stream=nullptr;pinned=false;connected=false;done=false;bad=false;dgram=false;
        failure=0;pending=0;count=head=used=0;input={};started=now();closing=false;rx=tx=0;
    }
    void stop(){
        if(conn&&!closing&&!done){closing=true;q->ConnectionShutdown(conn,QUIC_CONNECTION_SHUTDOWN_FLAG_NONE,1);}
    }
    void release(){
        if(auto s=stream.exchange(nullptr))q->StreamClose(s);
        if(conn)q->ConnectionClose(conn);
        conn=nullptr;SecureZeroMemory(incoming.data(),incoming.size()*sizeof(Packet));SecureZeroMemory(partial.data(),partial.size());
        phase=0;
    }
    bool enqueue(const u8* p,size_t n,bool reliable){
        if(n<wireSize||n!=payloadSize(p[4])||(!reliable&&n!=wireSize)||bad)return false;
        std::lock_guard lock(gate);u64 t=now();
        if(count>=incoming.size()||!input.take(t))return false;
        auto& x=incoming[(head+count++)%incoming.size()];std::memcpy(x.data.data(),p,n);
        x.reliable=reliable;x.arrival=t;return true;
    }
    bool pop(Packet& x){
        std::lock_guard lock(gate);if(!count)return false;
        x=incoming[head];head=(head+1)%incoming.size();--count;rx+=payloadSize(x.data[4]);return true;
    }
    struct Send {Frame f;QUIC_BUFFER buffer;explicit Send(Frame b):f(b),buffer{u32(payloadSize(f[4])),f.data()}{}};
    void complete(void* p){if(p){auto x=static_cast<Send*>(p);SecureZeroMemory(x->f.data(),roadSize);delete x;--pending;}}
    bool send(const Message& m,bool reliable=true){
        auto s=stream.load();
        if(!connected||bad||done||closing||!s||(!reliable&&!dgram)||pending>=96){
            if(reliable)bad=true;return false;
        }
        auto p=new Send(m.encode());++pending;
        auto r=reliable?q->StreamSend(s,&p->buffer,1,QUIC_SEND_FLAG_NONE,p):q->DatagramSend(conn,&p->buffer,1,QUIC_SEND_FLAG_NONE,p);
        if(QUIC_FAILED(r)){complete(p);if(reliable)bad=true;return false;}
        tx+=payloadSize(m.kind);return true;
    }
    _Function_class_(QUIC_STREAM_CALLBACK)
    static QUIC_STATUS QUIC_API onStream(HQUIC,void* ctx,QUIC_STREAM_EVENT* e)noexcept{
        auto& a=*static_cast<Slot*>(ctx);
        if(e->Type==QUIC_STREAM_EVENT_RECEIVE){
            auto& r=e->RECEIVE;
            if(r.TotalBufferLength>roadSize*128){a.bad=true;return QUIC_STATUS_SUCCESS;}
            for(u32 i=0;i<r.BufferCount&&!a.bad;i++){
                auto p=r.Buffers[i].Buffer;size_t n=r.Buffers[i].Length;
                while(n&&!a.bad){
                    auto k=std::min(n,readGoal(a.partial,a.used)-a.used);std::memcpy(a.partial.data()+a.used,p,k);
                    a.used+=k;n-=k;p+=k;
                    if(a.used==payloadSize(a.partial[4])){if(!a.enqueue(a.partial.data(),a.used,true))a.bad=true;a.used=0;}
                }
            }
        }else if(e->Type==QUIC_STREAM_EVENT_SEND_COMPLETE)a.complete(e->SEND_COMPLETE.ClientContext);
        else if(e->Type==QUIC_STREAM_EVENT_PEER_SEND_SHUTDOWN||e->Type==QUIC_STREAM_EVENT_PEER_SEND_ABORTED||
                e->Type==QUIC_STREAM_EVENT_PEER_RECEIVE_ABORTED)a.bad=true;
        return QUIC_STATUS_SUCCESS;
    }
    _Function_class_(QUIC_CONNECTION_CALLBACK)
    static QUIC_STATUS QUIC_API onConn(HQUIC c,void* ctx,QUIC_CONNECTION_EVENT* e)noexcept{
        auto& a=*static_cast<Slot*>(ctx);
        switch(e->Type){
            case QUIC_CONNECTION_EVENT_PEER_CERTIFICATE_RECEIVED:{
                auto cert=static_cast<PCCERT_CONTEXT>(e->PEER_CERTIFICATE_RECEIVED.Certificate);
                try{if(!a.server&&cert&&digest({cert->pbCertEncoded,cert->cbCertEncoded})==a.expected){
                    a.pinned=true;return QUIC_STATUS_SUCCESS;}}catch(...){}
                a.bad=true;return QUIC_STATUS_BAD_CERTIFICATE;
            }
            case QUIC_CONNECTION_EVENT_CONNECTED:
                if(!a.server){
                    if(!a.pinned){a.bad=true;return QUIC_STATUS_BAD_CERTIFICATE;}
                    HQUIC s{};auto hr=a.q->StreamOpen(c,QUIC_STREAM_OPEN_FLAG_NONE,onStream,&a,&s);
                    if(QUIC_FAILED(hr)){a.bad=true;break;}
                    a.stream=s;if(QUIC_FAILED(a.q->StreamStart(s,QUIC_STREAM_START_FLAG_IMMEDIATE))){a.bad=true;break;}
                }
                a.connected=true;break;
            case QUIC_CONNECTION_EVENT_PEER_STREAM_STARTED:{
                auto s=e->PEER_STREAM_STARTED.Stream;
                if(!a.server||a.stream.load()){a.q->StreamClose(s);a.bad=true;break;}
                a.q->SetCallbackHandler(s,reinterpret_cast<void*>(onStream),&a);a.stream=s;break;
            }
            case QUIC_CONNECTION_EVENT_DATAGRAM_STATE_CHANGED:
                a.dgram=e->DATAGRAM_STATE_CHANGED.SendEnabled&&e->DATAGRAM_STATE_CHANGED.MaxSendLength>=wireSize;break;
            case QUIC_CONNECTION_EVENT_DATAGRAM_RECEIVED:{
                auto b=e->DATAGRAM_RECEIVED.Buffer;if(!a.enqueue(b->Buffer,b->Length,false))a.bad=true;break;
            }
            case QUIC_CONNECTION_EVENT_DATAGRAM_SEND_STATE_CHANGED:
                if(QUIC_DATAGRAM_SEND_STATE_IS_FINAL(e->DATAGRAM_SEND_STATE_CHANGED.State))
                    a.complete(e->DATAGRAM_SEND_STATE_CHANGED.ClientContext);
                break;
            case QUIC_CONNECTION_EVENT_SHUTDOWN_INITIATED_BY_TRANSPORT:a.failure=e->SHUTDOWN_INITIATED_BY_TRANSPORT.Status;break;
            case QUIC_CONNECTION_EVENT_SHUTDOWN_COMPLETE:a.done=true;break;
            default:break;
        }
        return QUIC_STATUS_SUCCESS;
    }
};
struct Endpoint {
    const QUIC_API_TABLE* q;HQUIC reg{},cfg{},listener{};Identity identity;
    std::array<Slot,6> slots{};u8 label[5]={'v','f','-','0','2'};QUIC_BUFFER alpn{5,label};
    explicit Endpoint(Transport& t):q(t.q){}
    void pump(){}
    Endpoint(const Endpoint&)=delete;
    _Function_class_(QUIC_LISTENER_CALLBACK)
    static QUIC_STATUS QUIC_API accept(HQUIC,void* ctx,QUIC_LISTENER_EVENT* e)noexcept{
        if(e->Type!=QUIC_LISTENER_EVENT_NEW_CONNECTION)return QUIC_STATUS_SUCCESS;
        auto& self=*static_cast<Endpoint*>(ctx);
        auto peer=e->NEW_CONNECTION.Info->RemoteAddress;
        if(peer->si_family!=AF_INET)return QUIC_STATUS_CONNECTION_REFUSED;
        auto v=ntohl(peer->Ipv4.sin_addr.s_addr);
        if(v!=0x7f000001){
#if VF_LAN
            if(!((v>>24)==10||(v>>20)==0xac1||(v>>16)==0xc0a8))return QUIC_STATUS_CONNECTION_REFUSED;
#else
            return QUIC_STATUS_CONNECTION_REFUSED;
#endif
        }
        for(auto& a:self.slots){
            int free=0;if(!a.phase.compare_exchange_strong(free,1))continue;
            a.init(self.q,e->NEW_CONNECTION.Connection,true);
            self.q->SetCallbackHandler(a.conn,reinterpret_cast<void*>(Slot::onConn),&a);
            auto hr=self.q->ConnectionSetConfiguration(a.conn,self.cfg);
            if(QUIC_FAILED(hr)){a.conn=nullptr;a.phase=0;}else a.phase=2;
            return hr;
        }
        return QUIC_STATUS_CONNECTION_REFUSED;
    }
    void open(const Config& c,bool server,Hash pin={}){
        check(c.valid()&&!reg,"Invalid endpoint");check(VF_LAN||c.ip=="127.0.0.1","LAN blocked by runtime policy");
        check(addressOK(c.ip),"Hamachi requires the standard TCP build");
        QUIC_REGISTRATION_CONFIG rc{"ViceFusion",QUIC_EXECUTION_PROFILE_LOW_LATENCY};
        status(q->RegistrationOpen(&rc,&reg),"QUIC registration");
        QUIC_SETTINGS st{};
        st.IsSet.PeerBidiStreamCount=1;st.PeerBidiStreamCount=server?1:0;
        st.IsSet.IdleTimeoutMs=1;st.IdleTimeoutMs=5000;
        st.IsSet.HandshakeIdleTimeoutMs=1;st.HandshakeIdleTimeoutMs=3000;
        st.IsSet.DatagramReceiveEnabled=1;st.DatagramReceiveEnabled=1;
        st.IsSet.MigrationEnabled=1;st.MigrationEnabled=0;
        status(q->ConfigurationOpen(reg,&alpn,1,&st,sizeof st,nullptr,&cfg),"QUIC configuration");
        QUIC_CREDENTIAL_CONFIG cred{};
        if(server){
            identity.create();cred.Type=QUIC_CREDENTIAL_TYPE_CERTIFICATE_CONTEXT;
            cred.CertificateContext=const_cast<CERT_CONTEXT*>(identity.cert);
        }else{
            // Replace Web PKI with the full per-session DER SHA-256 pin in onConn.
            cred.Type=QUIC_CREDENTIAL_TYPE_NONE;
            cred.Flags=QUIC_CREDENTIAL_FLAG_CLIENT|QUIC_CREDENTIAL_FLAG_INDICATE_CERTIFICATE_RECEIVED|
                QUIC_CREDENTIAL_FLAG_NO_CERTIFICATE_VALIDATION|QUIC_CREDENTIAL_FLAG_DISABLE_AIA;
        }
        status(q->ConfigurationLoadCredential(cfg,&cred),"QUIC credentials");
        QUIC_ADDR addr{};addr.Ipv4.sin_family=AF_INET;addr.Ipv4.sin_port=htons(c.port);
        check(InetPtonA(AF_INET,c.ip.c_str(),&addr.Ipv4.sin_addr)==1,"Invalid IPv4 address");
        if(server){
            status(q->ListenerOpen(reg,accept,this,&listener),"Listener");
            status(q->ListenerStart(listener,&alpn,1,&addr),"Bind private address");
        }else{
            auto& a=slots[0];a.init(q,nullptr,false,pin);
            status(q->ConnectionOpen(reg,Slot::onConn,&a,&a.conn),"Client connection");
            auto hr=q->SetParam(a.conn,QUIC_PARAM_CONN_REMOTE_ADDRESS,sizeof addr,&addr);
            if(QUIC_SUCCEEDED(hr))hr=q->ConnectionStart(a.conn,cfg,QUIC_ADDRESS_FAMILY_INET,"vicefusion.local",c.port);
            if(QUIC_FAILED(hr)){a.release();status(hr,"Start client");}a.phase=2;
        }
    }
    ~Endpoint(){
        if(listener)q->ListenerClose(listener);
        if(reg)q->RegistrationShutdown(reg,QUIC_CONNECTION_SHUTDOWN_FLAG_SILENT,0);
        for(auto& a:slots)if(a.phase==2){
            while(!a.done)Sleep(1);
            a.release();
        }
        if(cfg)q->ConfigurationClose(cfg);
        if(reg)q->RegistrationClose(reg);
    }
};
} // vf
