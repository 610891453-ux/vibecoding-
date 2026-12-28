#pragma once
#include <initguid.h>
#include <uiautomation.h>
#include <wrl/client.h>
#include <set>
#include <shellapi.h>
#include "rules.h"
using Microsoft::WRL::ComPtr;
using Element=ComPtr<IUIAutomationElement>;
using Elements=std::vector<Element>;
inline ComPtr<IUIAutomation> ui;

inline Elements findAll(Element parent,int type) {
    Elements result;
    if(!parent) return result;
    VARIANT v={}; v.vt=VT_I4; v.lVal=type;
    ComPtr<IUIAutomationCondition> condition;
    ComPtr<IUIAutomationElementArray> arr;
    if(FAILED(ui->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&condition)) ||
       FAILED(parent->FindAll(TreeScope_Descendants,condition.Get(),&arr)) || !arr) return result;
    int n=0; arr->get_Length(&n);
    for(int i=0;i<n;i++){
        Element e;
        BOOL hidden=TRUE;
        if(SUCCEEDED(arr->GetElement(i,&e)) && e && SUCCEEDED(e->get_CurrentIsOffscreen(&hidden)) && !hidden)
            result.push_back(e);
    }
    return result;
}
inline Element root(HWND h) {
    Element e;
    if(h) ui->ElementFromHandle(h,&e);
    return e;
}
inline RECT rect(Element e) {
    RECT r={}; if(e) e->get_CurrentBoundingRectangle(&r); return r;
}
inline wstring nameOf(Element e) {
    BSTR b=nullptr; e->get_CurrentName(&b);
    wstring name=b?b:L""; SysFreeString(b); return name;
}
// 只向地址栏、文档或非密码登录名框请求值。密码框只用于识别页面结构。
inline wstring valueOf(Element e) {
    BOOL secret=TRUE;
    if(!e || FAILED(e->get_CurrentIsPassword(&secret)) || secret) return {};
    VARIANT v; VariantInit(&v);
    e->GetCurrentPropertyValue(UIA_ValueValuePropertyId,&v);
    wstring value=v.vt==VT_BSTR && v.bstrVal?v.bstrVal:L"";
    VariantClear(&v); return value;
}
inline DWORD pid(HWND h) {DWORD p=0; GetWindowThreadProcessId(h,&p);return p;}
inline bool widget(HWND h) {
    wchar_t c[128]={}; GetClassNameW(h,c,128);
    return IsWindowVisible(h) && wcsncmp(c,L"Chrome_WidgetWin_",17)==0;
}
inline wstring exeOf(HWND h) {
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid(h));
    if(!p) return {};
    wchar_t path[2048]; DWORD size=2048;
    bool ok=QueryFullProcessImageNameW(p,0,path,&size);
    CloseHandle(p); return ok?wstring(path,size):L"";
}
inline wstring chromePath() {
    for(auto var:{L"ProgramFiles",L"ProgramFiles(x86)",L"LOCALAPPDATA"}) {
        wchar_t base[MAX_PATH]={};
        if(!GetEnvironmentVariableW(var,base,MAX_PATH)) continue;
        auto path=wstring(base)+L"\\Google\\Chrome\\Application\\chrome.exe";
        if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES) return path;
    }
    return {};
}
inline BOOL CALLBACK collect(HWND h,LPARAM data) {
    if(widget(h)) reinterpret_cast<std::set<HWND>*>(data)->insert(h);
    return TRUE;
}
inline std::set<HWND> windows() {
    std::set<HWND> result; EnumWindows(collect,(LPARAM)&result); return result;
}
struct Browser {
    HWND h=nullptr;
    DWORD process=0;
    bool active() const {return h && GetForegroundWindow()==h && pid(h)==process;}
    bool open() {
        auto path=chromePath();
        if(path.empty()) return false;
        auto old=windows();
        if((INT_PTR)ShellExecuteW(nullptr,L"open",path.c_str(),
            L"--new-window --force-renderer-accessibility http://1.1.1.1/",nullptr,SW_SHOWNORMAL)<=32) return false;
        for(int i=0;i<100;i++) {
            Sleep(120);
            HWND w=GetForegroundWindow();
            if(widget(w) && !old.count(w) && !_wcsicmp(exeOf(w).c_str(),path.c_str())) {
                h=w; process=pid(h);return true;
            }
        }
        return false;
    }
    // 地址栏必须位于文档上方，不能把网页里的输入框当作地址栏。
    Element portal() const {
        if(!active()) return {};
        Element top=root(h);
        auto docs=findAll(top,UIA_DocumentControlTypeId);
        if(docs.empty()) return {};
        auto doc=docs.front();
        auto bounds=rect(doc);
        auto url=valueOf(doc);
        if(url.find(L"://")!=wstring::npos && !isPortal(url)) return {};
        for(auto e:findAll(top,UIA_EditControlTypeId)) {
            auto r=rect(e);
            if(r.bottom>bounds.top+2 || r.right<=r.left) continue;
            auto name=nameOf(e);
            if(name.find(L"地址栏")==wstring::npos && name.find(L"Address and search")==wstring::npos
                && name.find(L"地址和搜索")==wstring::npos) continue;
            auto address=valueOf(e);
            if(isPortal(address) && active()) return doc;
        }
        return {};
    }
    bool canRefresh() const {
        if(!active()) return false;
        auto docs=findAll(root(h),UIA_DocumentControlTypeId);
        if(docs.empty()) return false;
        for(auto e:findAll(root(h),UIA_EditControlTypeId)) {
            if(rect(e).bottom>rect(docs[0]).top+2) continue;
            auto s=valueOf(e);
            if(s==L"1.1.1.1" || s==L"1.1.1.1/" || s==L"http://1.1.1.1/" || isPortal(s)) return true;
        }
        return false;
    }
    // 仅关闭新建的、仍只有一个标签且仍在认证站点的窗口。
    void closePortal() const {
        if(!active() || findAll(root(h),UIA_TabItemControlTypeId).size()!=1) return;
        auto docs=findAll(root(h),UIA_DocumentControlTypeId);
        if(docs.empty()) return;
        for(auto e:findAll(root(h),UIA_EditControlTypeId)) {
            if(rect(e).bottom>rect(docs[0]).top+2) continue;
            auto s=valueOf(e);
            if(s.rfind(L"http://10.99.0.16/",0)==0 || s.rfind(L"https://10.99.0.16/",0)==0
               || s.rfind(L"10.99.0.16/",0)==0) {
                if(active()) PostMessageW(h,WM_CLOSE,0,0);
                return;
            }
        }
    }
};
struct Form {Element user,button;};
inline Form getForm(Element doc) {
    auto fields=findAll(doc,UIA_EditControlTypeId);
    if(fields.size()!=2) return {};
    BOOL first=TRUE,second=FALSE;
    fields[0]->get_CurrentIsPassword(&first);
    fields[1]->get_CurrentIsPassword(&second);
    if(first || !second) return {};
    for(auto button:findAll(doc,UIA_ButtonControlTypeId))
        if(compact(nameOf(button))==L"登录") return {fields[0],button};
    return {};
}
// 点击前检查窗口、控件实际位置和遮挡，不对后台窗口发送按键。
inline bool clickRect(const Browser& b,HWND target,RECT r,DWORD hoverMs=65) {
    POINT pt={(r.left+r.right)/2,(r.top+r.bottom)/2};
    if(IsRectEmpty(&r) || !b.active() || GetAncestor(WindowFromPoint(pt),GA_ROOT)!=target) return false;
    if(!SetCursorPos(pt.x,pt.y)) return false;
    Sleep(hoverMs);
    POINT cur={};GetCursorPos(&cur);
    if(cur.x!=pt.x || cur.y!=pt.y || !b.active() || GetAncestor(WindowFromPoint(pt),GA_ROOT)!=target) return false;
    INPUT input[2]={};
    input[0].mi.dwFlags=MOUSEEVENTF_LEFTDOWN;
    input[1].mi.dwFlags=MOUSEEVENTF_LEFTUP;
    return SendInput(2,input,sizeof(INPUT))==2;
}
inline bool click(const Browser& b,HWND target,Element e) {
    return clickRect(b,target,rect(e));
}

// 只处理一个账号的弹层。按窗口实际尺寸定位上方账号行，避开下方“管理密码”。
inline bool accountArea(RECT field,RECT popup,int dpi,RECT& area) {
    auto px=[dpi](int n){return MulDiv(n,dpi,96);};
    int width=popup.right-popup.left,height=popup.bottom-popup.top;
    if(IsRectEmpty(&field) || width<px(110) || width>px(550) ||
       height<px(86) || height>px(178)) return false;
    if(popup.left>=field.right || popup.right<=field.left) return false;
    if(abs(popup.top-field.bottom)>px(38) && abs(popup.bottom-field.top)>px(38)) return false;
    area={popup.left+width/5,popup.top+height/5,popup.right-width/5,popup.top+height*2/5};
    return true;
}
inline bool retryRow(int clicks,bool closed,RECT original,RECT current,RECT field,int dpi,RECT& area){
    return clicks==1 && !closed && EqualRect(&original,&current)
           && accountArea(field,current,dpi,area);
}
inline wstring selectAccount(const Browser& b,Element field) {
    auto before=windows();
    if(!click(b,b.h,field)) return L"A1：登录名输入框被遮挡或鼠标移动。";
    bool seen=false;
    for(int i=0;i<45 && b.active();i++) {
        Sleep(120);
        auto box=rect(field);
        for(HWND w:windows()) {
            if(w==b.h || pid(w)!=b.process) continue;
            seen=true;
            RECT p={},area={};
            if(!GetWindowRect(w,&p) || !accountArea(box,p,GetDpiForWindow(w),area)) continue;
            // 等动画稳定。Chrome 有时不把账号行公开为标准列表控件。
            Sleep(250);
            RECT stable={};
            if(!IsWindowVisible(w) || !GetWindowRect(w,&stable) || !EqualRect(&p,&stable)) continue;
            bool verified=false;
            for(int type:{UIA_ListItemControlTypeId,UIA_MenuItemControlTypeId,UIA_DataItemControlTypeId}) {
                for(auto row:findAll(root(w),type)) {
                    auto r=rect(row);
                    POINT center={(r.left+r.right)/2,(r.top+r.bottom)/2};
                    if(!PtInRect(&p,center) || center.y>p.top+(p.bottom-p.top)/2) continue;
                    area=r; verified=true;break;
                }
                if(verified) break;
            }
            if(!verified && before.count(w)) continue;
            if(!b.portal() || !b.active() || pid(w)!=b.process)
                return L"A2：选择账号前，认证地址或窗口发生变化。";
            // 等 Chrome 完成悬停高亮，再选择候选项。
            if(!clickRect(b,w,area,650)) return L"A3：候选框被遮挡或已移动，未点击。";
            bool closed=false;
            int clicks=1;
            for(int j=0;j<42;j++){
                Sleep(100);
                if(!b.active()) return L"A6：Chrome 不在前台。";
                if(!IsWindowVisible(w)) {
                    closed=true;
                    auto current=getForm(b.portal());
                    if(current.user && !valueOf(current.user).empty()) return {};
                    continue;
                }
                // 只补点账号行一次，不重复提交登录表单。
                if(j==11 && !closed){
                    auto current=getForm(b.portal());
                    RECT now={},retry={};
                    if(!IsWindowVisible(w)){closed=true;continue;}
                    if(!current.user || pid(w)!=b.process || !GetWindowRect(w,&now)
                       || !retryRow(clicks,closed,p,now,rect(current.user),GetDpiForWindow(w),retry))
                        return L"A9：候选框或认证页面发生变化，已取消补点。";
                    POINT cursor={};
                    if(!GetCursorPos(&cursor) || !PtInRect(&area,cursor))
                        return L"A9：鼠标已离开账号行，已取消补点。";
                    if(!clickRect(b,w,retry,160)){
                        if(!IsWindowVisible(w)){closed=true;continue;}
                        return L"A9：账号行被遮挡或移动，已取消补点。";
                    }
                    ++clicks;
                }
            }
            return closed?L"A5：候选框已关闭，但未确认登录名填充成功。":L"A4：已点击账号两次，候选框仍未关闭。";
        }
    }
    if(!b.active()) return L"A6：Chrome 不在前台。";
    return seen?L"A7：发现 Chrome 弹窗，但无法确认账号行。":L"A8：未检测到独立的 Chrome 账号候选窗口。";
}
