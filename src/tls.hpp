#pragma once
#include "identity.hpp"
#include "hamachi.hpp"
#define SECURITY_WIN32
#define SCHANNEL_USE_BLACKLISTS
#include <winternl.h>
#include <security.h>
#include <schannel.h>
#include <deque>
#include <vector>
#define VF_LAN 1
namespace vf {
struct Transport {
    Transport(){WSADATA data{};check(WSAStartup(MAKEWORD(2,2),&data)==0,"Winsock");}
    ~Transport(){WSACleanup();}
    Transport(const Transport&)=delete;
};
struct Credentials {
    CredHandle handle{};bool valid{};
    void init(Identity* server){
        SCH_CREDENTIALS c{};c.dwVersion=SCH_CREDENTIALS_VERSION;
        TLS_PARAMETERS params{};params.grbitDisabledProtocols=SP_PROT_TLS1_2|SP_PROT_TLS1_1|SP_PROT_TLS1|SP_PROT_SSL3|SP_PROT_SSL2;
        c.cTlsParameters=1;c.pTlsParameters=&params;
        c.dwFlags=SCH_USE_STRONG_CRYPTO|SCH_CRED_DISABLE_RECONNECTS;
        if(server){c.cCreds=1;c.paCred=&server->cert;}
        else c.dwFlags|=SCH_CRED_MANUAL_CRED_VALIDATION|SCH_CRED_NO_DEFAULT_CREDS;
        TimeStamp expiry{};
        status(AcquireCredentialsHandleW(nullptr,const_cast<wchar_t*>(UNISP_NAME_W),server?SECPKG_CRED_INBOUND:SECPKG_CRED_OUTBOUND,
            nullptr,&c,nullptr,nullptr,&handle,&expiry),"TLS credentials");
        valid=true;
    }
    ~Credentials(){if(valid)FreeCredentialsHandle(&handle);}
};
struct Slot {
    SOCKET socket=INVALID_SOCKET;Credentials* credentials{};CtxtHandle ctx{};SecPkgContext_StreamSizes sizes{};
    Hash expected{};bool server{},initialized{},connected{},done{},bad{},closing{},pinned{},dialing{};
    int phase{};std::atomic<long> failure{};u64 started{},rx{},tx{};Rate input{};
    std::vector<u8> incoming,outgoing;std::deque<Packet> ready;Frame partial{};size_t used{};
    Slot()=default;Slot(const Slot&)=delete;
    void init(Credentials& c,bool serve,Hash pin,SOCKET sock=INVALID_SOCKET){
        credentials=&c;server=serve;expected=pin;socket=sock;phase=2;started=now();
        if(sock!=INVALID_SOCKET){
            u_long one=1;int yes=1;
            if(ioctlsocket(sock,FIONBIO,&one)||setsockopt(sock,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&yes),sizeof yes))bad=true;
        }
    }
    void stop(){closing=done=true;}
    void release(){
        if(initialized)DeleteSecurityContext(&ctx);
        if(socket!=INVALID_SOCKET)closesocket(socket);
        socket=INVALID_SOCKET;credentials=nullptr;
        initialized=connected=done=bad=closing=pinned=dialing=false;phase=0;failure=0;used=rx=tx=0;input={};
        incoming.clear();outgoing.clear();ready.clear();SecureZeroMemory(partial.data(),partial.size());
    }
    ~Slot(){release();}
    static constexpr size_t cap=65536;
    bool feed(Bytes bytes){
        if(bytes.size()>cap-incoming.size()){bad=true;return false;}
        incoming.insert(incoming.end(),bytes.begin(),bytes.end());return true;
    }
    bool verify(){
        SecPkgContext_ConnectionInfo ci{};
        if(QueryContextAttributesW(&ctx,SECPKG_ATTR_CONNECTION_INFO,&ci)!=SEC_E_OK||!(ci.dwProtocol&SP_PROT_TLS1_3))return false;
        if(QueryContextAttributesW(&ctx,SECPKG_ATTR_STREAM_SIZES,&sizes)!=SEC_E_OK||sizes.cbMaximumMessage<roadSize||
            sizes.cbHeader>2048||sizes.cbTrailer>2048)return false;
        if(server)return true;
        PCCERT_CONTEXT peer{};
        if(QueryContextAttributesW(&ctx,SECPKG_ATTR_REMOTE_CERT_CONTEXT,&peer)!=SEC_E_OK||!peer)return false;
        try{pinned=digest({peer->pbCertEncoded,peer->cbCertEncoded})==expected;}catch(...){pinned=false;}
        CertFreeCertificateContext(peer);return pinned;
    }
    bool handshake(){
        bool first=!initialized;
        if(incoming.empty()&&(server||!first))return false;
        SecBuffer in[2]={{ULONG(incoming.size()),SECBUFFER_TOKEN,incoming.data()},{0,SECBUFFER_EMPTY,nullptr}};
        SecBufferDesc src{SECBUFFER_VERSION,2,in};
        SecBuffer out{0,SECBUFFER_TOKEN,nullptr};SecBufferDesc dst{SECBUFFER_VERSION,1,&out};
        ULONG flags{};TimeStamp expiry{};
        auto current=first?nullptr:&ctx;
        auto hr=server?
            AcceptSecurityContext(&credentials->handle,current,&src,ASC_REQ_ALLOCATE_MEMORY|ASC_REQ_CONFIDENTIALITY|ASC_REQ_STREAM|
                ASC_REQ_REPLAY_DETECT|ASC_REQ_SEQUENCE_DETECT,SECURITY_NATIVE_DREP,&ctx,&dst,&flags,&expiry):
            InitializeSecurityContextW(&credentials->handle,current,const_cast<wchar_t*>(L"vicefusion.local"),ISC_REQ_ALLOCATE_MEMORY|
                ISC_REQ_CONFIDENTIALITY|ISC_REQ_STREAM|ISC_REQ_REPLAY_DETECT|ISC_REQ_SEQUENCE_DETECT|ISC_REQ_MANUAL_CRED_VALIDATION,
                0,SECURITY_NATIVE_DREP,first?nullptr:&src,0,&ctx,&dst,&flags,&expiry);
        if(out.pvBuffer){
            if(out.cbBuffer>cap-outgoing.size())bad=true;
            else {auto p=static_cast<u8*>(out.pvBuffer);outgoing.insert(outgoing.end(),p,p+out.cbBuffer);}
            FreeContextBuffer(out.pvBuffer);
        }
        if(hr==SEC_E_INCOMPLETE_MESSAGE)return false;
        if(hr!=SEC_E_OK&&hr!=SEC_I_CONTINUE_NEEDED){bad=true;failure=hr;return false;}
        initialized=true;
        size_t extra=in[1].BufferType==SECBUFFER_EXTRA?in[1].cbBuffer:0;
        if(extra>incoming.size()){bad=true;return false;}
        if(!first||server)incoming.erase(incoming.begin(),incoming.end()-ptrdiff_t(extra));
        if(hr==SEC_E_OK){if(!verify()){bad=true;failure=SEC_E_WRONG_PRINCIPAL;return false;}connected=true;}
        return true;
    }
    bool decrypt(){
        if(incoming.empty())return false;
        SecBuffer b[4]={{ULONG(incoming.size()),SECBUFFER_DATA,incoming.data()},{},{},{}};
        SecBufferDesc d{SECBUFFER_VERSION,4,b};auto hr=DecryptMessage(&ctx,&d,0,nullptr);
        if(hr==SEC_E_INCOMPLETE_MESSAGE)return false;
        if(hr!=SEC_E_OK){bad=true;failure=hr;return false;}
        size_t extra=0;
        for(auto& part:b){
            if(part.BufferType==SECBUFFER_EXTRA)extra=part.cbBuffer;
            if(part.BufferType!=SECBUFFER_DATA)continue;
            auto p=static_cast<u8*>(part.pvBuffer);size_t n=part.cbBuffer;
            while(n){
                size_t k=std::min(readGoal(partial,used)-used,n);std::memcpy(partial.data()+used,p,k);p+=k;n-=k;used+=k;
                if(used==payloadSize(partial[4])){
                    used=0;auto t=now();if(ready.size()>=128||!input.take(t)){bad=true;return false;}
                    ready.push_back({partial,partial[4]!=Movement,t});
                }
            }
        }
        if(extra>=incoming.size()){bad=true;return false;}
        incoming.erase(incoming.begin(),incoming.end()-ptrdiff_t(extra));return true;
    }
    void process(){
        for(int i=0;i<32&&!bad&&!done;++i)if(!(connected?decrypt():handshake()))break;
    }
    bool pop(Packet& p){if(ready.empty())return false;p=ready.front();ready.pop_front();rx+=payloadSize(p.data[4]);return true;}
    bool send(const Message& message,bool reliable=true){
        if(!connected||done||bad||(!server&&!pinned))return false;
        if(!reliable&&outgoing.size()>2048)return false;
        auto length=payloadSize(message.kind);
        if(message.kind==Street&&outgoing.size()>1024)return true;
        if(outgoing.size()+sizes.cbHeader+length+sizes.cbTrailer>cap){bad=true;return false;}
        auto f=message.encode();std::array<u8,roadSize+4096> temp{};
        auto p=temp.data()+sizes.cbHeader;std::memcpy(p,f.data(),length);
        SecBuffer b[4]={{sizes.cbHeader,SECBUFFER_STREAM_HEADER,temp.data()},{ULONG(length),SECBUFFER_DATA,p},
            {sizes.cbTrailer,SECBUFFER_STREAM_TRAILER,p+length},{}};
        SecBufferDesc d{SECBUFFER_VERSION,4,b};
        if(EncryptMessage(&ctx,0,&d,0)!=SEC_E_OK){bad=true;return false;}
        for(int i=0;i<3;i++){auto start=static_cast<u8*>(b[i].pvBuffer);outgoing.insert(outgoing.end(),start,start+b[i].cbBuffer);}
        tx+=length;return true;
    }
    void pump(){
        if(bad||done||socket==INVALID_SOCKET)return;
        if(dialing){
            WSAPOLLFD fd{socket,POLLWRNORM,0};int result=WSAPoll(&fd,1,0);
            if(result==SOCKET_ERROR){bad=true;failure=WSAGetLastError();return;}
            if(!result)return;
            if(fd.revents&(POLLERR|POLLHUP|POLLNVAL)){
                int code=0,len=sizeof code;
                if(getsockopt(socket,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&code),&len))code=WSAGetLastError();
                failure=code?code:WSAECONNABORTED;bad=true;return;
            }
            if(!(fd.revents&POLLWRNORM))return;
            dialing=false;
        }
        std::array<u8,8192> block{};int n=recv(socket,reinterpret_cast<char*>(block.data()),int(block.size()),0);
        if(n>0)feed({block.data(),size_t(n)});
        else if(n==0){stop();return;}else if(auto err=WSAGetLastError();err!=WSAEWOULDBLOCK){bad=true;failure=err;return;}
        process();
        if(!bad&&!outgoing.empty()){
            int sent=::send(socket,reinterpret_cast<const char*>(outgoing.data()),int(outgoing.size()),0);
            if(sent>0)outgoing.erase(outgoing.begin(),outgoing.begin()+sent);
            else if(auto err=WSAGetLastError();err!=WSAEWOULDBLOCK){bad=true;failure=err;}
        }
    }
};
struct Endpoint {
    Identity identity;Credentials cred;SOCKET listener=INVALID_SOCKET;std::array<Slot,6> slots{};
    HamachiLink tunnel{};
    explicit Endpoint(Transport&){}
    Endpoint(const Endpoint&)=delete;
    void open(const Config& config,bool server,Hash pin={}){
        check(config.valid(),"Invalid private endpoint");
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(config.port);
        check(InetPtonA(AF_INET,config.ip.c_str(),&addr.sin_addr)==1,"Address format");
        if(hamachiAddress(config.ip)){
            tunnel=findHamachi();
            check(tunnel.index!=0,"Start Hamachi. One active Hamachi IPv4 adapter is required.");
            check(tunnel.matches(config.ip,server),"Host with this PC's Hamachi IPv4 address.");
            check(tunnel.route(addr.sin_addr),"No route through Hamachi. Check the shared network.");
        }
        if(server)identity.create();
        cred.init(server?&identity:nullptr);
        SOCKET s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);check(s!=INVALID_SOCKET,"TCP socket");
        if(server){
            listener=s;u_long one=1;int yes=1;
            check(ioctlsocket(s,FIONBIO,&one)==0&&setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&yes),sizeof yes)==0&&
                bind(s,reinterpret_cast<sockaddr*>(&addr),sizeof addr)==0&&listen(s,6)==0,"Bind private TCP listener");
        }else{
            auto& a=slots[0];a.init(cred,false,pin,s);
            check(!a.bad,"TCP mode");
            if(tunnel.index)check(tunnel.bindClient(s,addr.sin_addr),"Cannot use Hamachi interface. Check the adapter.");
            if(::connect(s,reinterpret_cast<sockaddr*>(&addr),sizeof addr)==SOCKET_ERROR){
                check(WSAGetLastError()==WSAEWOULDBLOCK,"Connect refused");a.dialing=true;
            }
        }
    }
    void pump(){
        if(listener!=INVALID_SOCKET){
            sockaddr_in peer{};int len=sizeof peer;
            SOCKET s=accept(listener,reinterpret_cast<sockaddr*>(&peer),&len);
            if(s!=INVALID_SOCKET){
                char ip[INET_ADDRSTRLEN]{};
                if(InetNtopA(AF_INET,&peer.sin_addr,ip,sizeof ip)&&peerAllowed(tunnel.index!=0,ip)&&
                   (!tunnel.index||tunnel.route(peer.sin_addr)))
                    for(auto& a:slots)if(!a.phase){a.init(cred,true,{},s);s=INVALID_SOCKET;break;}
                if(s!=INVALID_SOCKET)closesocket(s);
            }
        }
        for(auto& a:slots)if(a.phase==2)a.pump();
    }
    ~Endpoint(){if(listener!=INVALID_SOCKET)closesocket(listener);}
};
} // vf
