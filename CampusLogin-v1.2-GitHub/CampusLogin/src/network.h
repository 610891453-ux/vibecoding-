#pragma once
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <wlanapi.h>
#include <winhttp.h>
#include <vector>
#include "rules.h"

// 使用默认路由所在的网卡，避免把 VMware 等虚拟网卡误认为校园网。
inline bool campusWifi(const char* adapter) {
    HANDLE client=nullptr;
    DWORD version=0;
    if(WlanOpenHandle(2,nullptr,&version,&client)!=0) return false;
    WLAN_INTERFACE_INFO_LIST* list=nullptr;
    bool ok=false;
    if(WlanEnumInterfaces(client,nullptr,&list)==0) {
        for(DWORD i=0;i<list->dwNumberOfItems;i++) {
            auto& info=list->InterfaceInfo[i];
            wchar_t id[48]={};
            StringFromGUID2(info.InterfaceGuid,id,48);
            if(_wcsicmp(id,wstring(adapter,adapter+strlen(adapter)).c_str())) continue;
            DWORD bytes=0;
            void* data=nullptr;
            if(WlanQueryInterface(client,&info.InterfaceGuid,wlan_intf_opcode_current_connection,
                                  nullptr,&bytes,&data,nullptr)==0) {
                auto& ssid=((WLAN_CONNECTION_ATTRIBUTES*)data)->wlanAssociationAttributes.dot11Ssid;
                ok=std::string((char*)ssid.ucSSID,ssid.uSSIDLength)=="CMCC-NCEPU5G";
                WlanFreeMemory(data);
            }
        }
        WlanFreeMemory(list);
    }
    WlanCloseHandle(client,nullptr);
    return ok;
}
inline bool ready() {
    DWORD index=0;
    if(GetBestInterface(0x01010101,&index)!=NO_ERROR) return false;
    ULONG bytes=16384;
    std::vector<unsigned char> buf(bytes);
    for(int i=0;i<3;i++) {
        auto head=(IP_ADAPTER_ADDRESSES*)buf.data();
        auto result=GetAdaptersAddresses(AF_INET,0,nullptr,head,&bytes);
        if(result==ERROR_BUFFER_OVERFLOW){buf.resize(bytes);continue;}
        if(result!=NO_ERROR) return false;
        for(auto a=head;a;a=a->Next) {
            if(a->IfIndex!=index || a->OperStatus!=IfOperStatusUp) continue;
            if(a->IfType==IF_TYPE_IEEE80211) return campusWifi(a->AdapterName);
            wstring name=a->Description;
            std::transform(name.begin(),name.end(),name.begin(),::towlower);
            return a->IfType==IF_TYPE_ETHERNET_CSMACD && name.find(L"vmware")==wstring::npos
                && name.find(L"virtual")==wstring::npos && name.find(L"hyper-v")==wstring::npos;
        }
        break;
    }
    return false;
}

// 只检查 HTTPS 响应状态，不跟随重定向，也不忽略证书错误。
inline bool reachable(const wchar_t* host,const wchar_t* path) {
    HINTERNET s=WinHttpOpen(L"CampusLogin/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0);
    if(!s) return false;
    WinHttpSetTimeouts(s,1800,1800,1800,2200);
    HINTERNET c=WinHttpConnect(s,host,443,0);
    HINTERNET r=c?WinHttpOpenRequest(c,L"GET",path,nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE):nullptr;
    DWORD status=0,size=sizeof(status),policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(r) {
        if(WinHttpSetOption(r,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy))
           && WinHttpSendRequest(r,nullptr,0,nullptr,0,0,0) && WinHttpReceiveResponse(r,nullptr))
            WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr);
        WinHttpCloseHandle(r);
    }
    if(c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return status>=200 && status<300;
}
inline bool online() {
    return reachable(L"www.baidu.com",L"/") || reachable(L"www.microsoft.com",L"/zh-cn/");
}
