#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <string>
#include <vector>

namespace rush {
inline constexpr int gameVersion=20700;
inline std::wstring versionText(unsigned version){
    using std::to_wstring;
    return to_wstring(version/10000)+L"."+to_wstring(version/100%100)+L"."+to_wstring(version%100);
}
struct BuildId{
    unsigned version=0;
    std::array<unsigned char,32> digest{};
    bool available()const{return version!=0 && digest!=std::array<unsigned char,32>{};}
    bool sameBuild(const BuildId& b)const{return available() && version==b.version && digest==b.digest;}
    std::wstring display()const{
        if(!available())return L"Chưa có ID";
        std::wstring id=versionText(version)+L" · ";
        // Sáu ký tự chỉ để đối chiếu bằng mắt. Khi kết nối phải so toàn bộ 256 bit.
        unsigned n=0;
        for(int k=0;k<4;++k)n=(n<<8)|digest[k];
        for(int k=0;k<6;++k)id+=L"ABCDEFGHJKLMNPQRSTUVWXYZ23456789"[(n>>(27-5*k))&31];
        return id;
    }
};
inline BuildId executableId(){
    std::vector<wchar_t> path(32768);
    DWORD size=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
    if(!size || size>=path.size())return {};
    HANDLE file=CreateFileW(path.data(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                          OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(file==INVALID_HANDLE_VALUE)return {};
    BuildId id;
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0 &&
            BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)==0;
    std::vector<unsigned char> buf(65536);
    while(ok){
        DWORD bytes=0;
        if(!ReadFile(file,buf.data(),DWORD(buf.size()),&bytes,nullptr)){ok=false;break;}
        if(!bytes)break;
        ok=BCryptHashData(hash,buf.data(),bytes,0)==0;
    }
    if(ok && BCryptFinishHash(hash,id.digest.data(),32,0)==0)id.version=gameVersion;
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(file);
    return id;
}
inline const BuildId& localBuild(){
    static const BuildId id=executableId();
    return id;
}
}
