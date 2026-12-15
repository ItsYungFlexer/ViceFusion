#pragma once
#include "identity.hpp"
#include <iphlpapi.h>
#include <netioapi.h>

namespace vf {
// 25/8 is not private address space. A room may use it only through an active
// Hamachi interface. A user-renamed LAN adapter is not a Hamachi interface.
inline bool hamachiDriver(std::wstring_view description){
    constexpr std::wstring_view base=L"LogMeIn Hamachi Virtual Ethernet Adapter";
    if(description==base)return true;
    if(!description.starts_with(base))return false;
    auto suffix=description.substr(base.size());
    return suffix.starts_with(L" #")&&suffix.size()>2&&suffix.size()<=6&&
        suffix.find_first_not_of(L"0123456789",2)==suffix.npos;
}
struct HamachiLink {
    ULONG index{};
    IN_ADDR local{};
    std::string ip;
    bool matches(std::string_view target,bool hosting)const{
        return index&&hamachiAddress(ip)&&hamachiAddress(target)&&(!hosting||target==ip);
    }
    // Local host + its own companion use the same assigned address.
    bool route(IN_ADDR destination)const{
        if(!index)return false;
        if(destination.s_addr==local.s_addr)return true;
        SOCKADDR_INET from{},to{},best{};
        from.Ipv4.sin_family=to.Ipv4.sin_family=AF_INET;
        from.Ipv4.sin_addr=local;to.Ipv4.sin_addr=destination;
        MIB_IPFORWARD_ROW2 entry{};
        return GetBestRoute2(nullptr,index,&from,&to,0,&entry,&best)==NO_ERROR&&
            entry.InterfaceIndex==index&&entry.DestinationPrefix.PrefixLength>=8&&
            best.si_family==AF_INET&&best.Ipv4.sin_addr.s_addr==local.s_addr;
    }
    bool bindClient(SOCKET s,IN_ADDR destination)const{
        if(!index)return false;
        if(destination.s_addr!=local.s_addr){
            const DWORD selected=htonl(index);
            if(setsockopt(s,IPPROTO_IP,IP_UNICAST_IF,reinterpret_cast<const char*>(&selected),sizeof selected)!=0)return false;
        }
        sockaddr_in src{};src.sin_family=AF_INET;src.sin_addr=local;
        return ::bind(s,reinterpret_cast<const sockaddr*>(&src),sizeof src)==0;
    }
};
inline HamachiLink findHamachi(){
    ULONG bytes=16384;
    constexpr ULONG flags=GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER;
    for(unsigned attempt=0;attempt<3&&bytes&&bytes<=1024*1024;attempt++){
        auto data=std::make_unique<unsigned char[]>(bytes);
        auto head=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(data.get());
        auto result=GetAdaptersAddresses(AF_INET,flags,nullptr,head,&bytes);
        if(result==ERROR_BUFFER_OVERFLOW)continue;
        if(result!=NO_ERROR)return {};
        HamachiLink link;
        for(auto a=head;a;a=a->Next){
            if(!a->IfIndex||a->OperStatus!=IfOperStatusUp||!a->Description||!hamachiDriver(a->Description))continue;
            for(auto p=a->FirstUnicastAddress;p;p=p->Next){
                if(!p->Address.lpSockaddr||p->Address.iSockaddrLength<int(sizeof(sockaddr_in))||
                   p->Address.lpSockaddr->sa_family!=AF_INET||p->DadState!=IpDadStatePreferred)continue;
                auto ip=reinterpret_cast<const sockaddr_in*>(p->Address.lpSockaddr)->sin_addr;
                char text[INET_ADDRSTRLEN]{};
                if(!InetNtopA(AF_INET,&ip,text,sizeof text)||!hamachiAddress(text))continue;
                if(link.index)return {}; // Do not guess between two possible source addresses.
                link={a->IfIndex,ip,text};
            }
        }
        return link;
    }
    return {};
}
} // namespace vf
