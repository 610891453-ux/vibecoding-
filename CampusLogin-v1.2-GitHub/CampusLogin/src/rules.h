#pragma once
#include <string>
#include <algorithm>
#include <cwctype>
using std::wstring;

// 只接受本校认证页，不保存每次变化的参数值。
inline bool isPortal(wstring url) {
    if (url.rfind(L"10.99.0.16/",0)==0) url=L"http://"+url;
    auto q=url.find(L'?');
    if(q==wstring::npos || url.find(L'#')!=wstring::npos) return false;
    auto base=url.substr(0,q);
    if(base!=L"http://10.99.0.16/portal.do" && base!=L"https://10.99.0.16/portal.do") return false;
    auto args=L"&"+url.substr(q+1);
    for(auto key:{L"&wlanuserip=",L"&wlanacname=",L"&rand="}) {
        auto pos=args.find(key);
        if(pos==wstring::npos) return false;
        pos+=wcslen(key);
        if(pos==args.size() || args[pos]==L'&') return false;
    }
    return true;
}
inline wstring compact(wstring s) {
    s.erase(std::remove_if(s.begin(),s.end(),[](wchar_t c){return iswspace(c)||c==0x3000;}),s.end());
    return s;
}
constexpr int maxRetries=3, retrySeconds=5, networkSeconds=60;

