#include "network.h"
#include "browser.h"

// 空字符串表示成功。已联网时不会打开 Chrome。
wstring run() {
    auto deadline=GetTickCount64()+networkSeconds*1000;
    while(!ready()){
        if(GetTickCount64()>=deadline) {
            if(online()) return {};
            return L"未检测到可用的以太网或 CMCC-NCEPU5G。请检查网线、Wi-Fi 和系统位置权限。";
        }
        Sleep(1000);
    }
    if(online()) return {};
    Browser browser;
    if(!browser.open()) return L"未能定位新开的 Chrome 窗口。请确认 Chrome 已安装且默认用户正确。";
    for(int attempt=0;attempt<=maxRetries;attempt++) {
        if(attempt) {
            Sleep(retrySeconds*1000);
            if(online()){browser.closePortal();return {};}
            if(!browser.active() || !ready()) break;
            if(browser.canRefresh() && browser.active()) {
                PostMessageW(browser.h,WM_KEYDOWN,VK_F5,0);
                PostMessageW(browser.h,WM_KEYUP,VK_F5,0);
            }
        }
        Form form;
        for(int i=0;i<25 && browser.active();i++) {
            Sleep(280);
            form=getForm(browser.portal());
            if(form.user) break;
        }
        if(!browser.active()) return L"Chrome 窗口已切换，自动操作已停止。请在认证页手动登录。";
        if(!form.user) continue;
        if(!ready()) break;
        if(valueOf(form.user).empty()) {
            auto problem=selectAccount(browser,form.user);
            if(!problem.empty()) return problem+L"\n请在 Chrome 中手动完成登录。";
        }
        Sleep(450);
        form=getForm(browser.portal());
        if(!form.user || valueOf(form.user).empty() || !ready() || !click(browser,browser.h,form.button))
            return L"无法确认自动填充或登录按钮。请在 Chrome 中手动完成认证。";
        // 提交一次后只重试联网验证，避免网络慢时重复提交。
        for(int check=0;check<=maxRetries;check++){
            Sleep(check?retrySeconds*1000:1800);
            if(online()){browser.closePortal();return {};}
            auto doc=browser.portal();
            if(!doc) continue;
            for(auto e:findAll(doc,UIA_TextControlTypeId)){
                auto text=nameOf(e);
                if(text.find(L"密码错误")!=wstring::npos || text==L"认证失败")
                    return L"网页提示认证失败，请检查 Chrome 保存的账号密码。";
            }
        }
        return L"已点击登录，但没有确认联网。请查看认证页面，程序不会重复提交。";
    }
    return L"未找到可信的校园网登录表单。请检查当前网络，或在 Chrome 中访问 http://1.1.1.1/ 手动登录。";
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int) {
    HANDLE lock=CreateMutexW(nullptr,FALSE,L"Local\\NCEPU_CampusLogin_v1");
    if(!lock || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    SetProcessDPIAware();
    wstring error=L"无法初始化 Windows 自动化接口。";
    if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
        if(SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&ui)))) {
            try {error=run();} catch(...) {error=L"运行异常，请手动登录校园网。";}
        }
        ui.Reset();
        CoUninitialize();
    }
    if(!error.empty()) MessageBoxW(nullptr,error.c_str(),L"校园网自动登录 v1.2",MB_OK|MB_ICONWARNING);
    CloseHandle(lock);
    return error.empty()?0:1;
}


