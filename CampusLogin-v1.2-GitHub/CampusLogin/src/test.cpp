#include "network.h"
#include "browser.h"
#include <cassert>
#include <cstdio>
int main(){
    wstring args=L"?wlanuserip=x&wlanacname=y&mac=a&vlan=b&hostname=c&rand=d&url=http://example.com";
    assert(isPortal(L"http://10.99.0.16/portal.do"+args));
    assert(isPortal(L"10.99.0.16/portal.do"+args));
    assert(!isPortal(L"http://10.99.0.16/portal.do"));
    assert(!isPortal(L"http://10.99.0.16.evil.com/portal.do"+args));
    assert(!isPortal(L"http://10.99.0.16@other/portal.do"+args));
    assert(!isPortal(L"http://10.99.0.16/portal.do?wlanuserip=x&wlanacname=y&rand="));
    assert(compact(L"登 录")==L"登录");
    RECT field={690,520,836,545},popup={742,552,898,660},area={};
    assert(accountArea(field,popup,96,area));
    POINT pt={(area.left+area.right)/2,(area.top+area.bottom)/2};
    RECT row={749,558,892,609};
    assert(PtInRect(&row,pt));
    assert(accountArea({1380,1040,1672,1090},{1484,1104,1796,1320},192,area));
    assert(!accountArea(field,{742,552,898,604},96,area));
    assert(!accountArea(field,{742,710,898,818},96,area));
    assert(!accountArea(field,{900,552,1060,660},96,area));
    assert(retryRow(1,false,popup,popup,field,96,area));
    assert(!retryRow(1,true,popup,popup,field,96,area));
    assert(!retryRow(2,false,popup,popup,field,96,area));
    assert(!retryRow(1,false,popup,{743,552,899,660},field,96,area));
    assert(!chromePath().empty());
    assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)));
    assert(SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&ui))));
    ui.Reset();CoUninitialize();
    printf("Assertions OK; route=%d\n",ready());
}

