#pragma once
#include "core.hpp"
#include <winsock2.h>
#include <windows.h>
#include <bcrypt.h>
#include <ncrypt.h>
#include <wincrypt.h>
#include <ws2tcpip.h>
#include <atomic>
#include <mutex>
#include <cstdio>
#include <stdexcept>
#include <memory>


namespace vf {
inline void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
inline void status(HRESULT code,const char* what){
    if(FAILED(code)){char buf[160]{};sprintf_s(buf,"%s (0x%08lx)",what,static_cast<unsigned long>(code));throw std::runtime_error(buf);}
}
inline Hash digest(Bytes b){
    Hash sha{};DWORD size=32;
    check(CryptHashCertificate2(BCRYPT_SHA256_ALGORITHM,0,nullptr,b.data(),DWORD(b.size()),sha.data(),&size)&&size==32,"SHA-256 failed");return sha;
}
inline Key randomKey(){
    Key k{};check(BCryptGenRandom(nullptr,k.data(),DWORD(k.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0,"System RNG failed");return k;
}
struct Identity {
    NCRYPT_PROV_HANDLE provider{};NCRYPT_KEY_HANDLE key{};PCCERT_CONTEXT cert{};Hash pin{};
    void create(){
        status(NCryptOpenStorageProvider(&provider,MS_KEY_STORAGE_PROVIDER,0),"CNG provider");
        auto suffix=hex(randomKey());
        std::wstring keyName=L"ViceFusion-"+std::wstring(suffix.begin(),suffix.end());
        status(NCryptCreatePersistedKey(provider,&key,NCRYPT_RSA_ALGORITHM,keyName.c_str(),0,0),"Temporary RSA key");
        DWORD bits=2048;
        status(NCryptSetProperty(key,NCRYPT_LENGTH_PROPERTY,reinterpret_cast<PBYTE>(&bits),sizeof bits,0),"Set key size");
        status(NCryptFinalizeKey(key,0),"Finalize RSA");
        BYTE dn[128]{};DWORD len=sizeof dn;
        check(CertStrToNameW(X509_ASN_ENCODING,L"CN=vicefusion.local",CERT_X500_NAME_STR,nullptr,dn,&len,nullptr),"Certificate name");
        CERT_NAME_BLOB name{len,dn};CRYPT_ALGORITHM_IDENTIFIER alg{};
        alg.pszObjId=const_cast<char*>(szOID_RSA_SHA256RSA);
        CRYPT_KEY_PROV_INFO info{};info.pwszContainerName=keyName.data();
        info.pwszProvName=const_cast<wchar_t*>(MS_KEY_STORAGE_PROVIDER);info.dwKeySpec=0;
        cert=CertCreateSelfSignCertificate(key,&name,0,&info,&alg,nullptr,nullptr,nullptr);
        if(!cert)throw std::runtime_error("Session certificate creation failed");
        pin=digest({cert->pbCertEncoded,cert->cbCertEncoded});
    }
    ~Identity(){if(cert)CertFreeCertificateContext(cert);if(key&&NCryptDeleteKey(key,0)!=0){
        std::fputs("Warning: temporary ViceFusion CNG key cleanup failed.\n",stderr);NCryptFreeObject(key);}
        if(provider)NCryptFreeObject(provider);}
};
struct Packet {Frame data{};bool reliable{};u64 arrival{};};
}
