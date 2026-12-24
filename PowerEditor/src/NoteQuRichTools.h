// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuCommands.h"
#include "menuCmdID.h"
#include "resource.h"
#include <cmath>
#include <filesystem>

// Native menu, shortcut, toolbar and popup routes share one dispatcher.
class NoteQuRichTools {
    using Action=NoteQu::Action;
    using Fields=NoteQu::Fields;
    using Mode=NoteQu::PasteMode;
    HWND owner=nullptr, editor=nullptr, options=nullptr;
    HMENU mainEdit=nullptr;
    std::filesystem::path path;
    NoteQu::PastePreferences preferences;
    unsigned locale=0, displayed=0;
    bool choosing=false;
    static constexpr unsigned base=IDM_NOTEQU_RICH;
    static constexpr unsigned modes=49880;
    static constexpr unsigned firstField=static_cast<unsigned>(Action::ResetBold);
    static constexpr unsigned lastField=static_cast<unsigned>(Action::ResetList);
    static_assert(base+std::size(NoteQu::commands)<IDM_NOTEQU_PASTE_OPTIONS);

    LRESULT sci(UINT m,WPARAM w=0,LPARAM l=0) const {
        return SendMessageW(editor,m,w,l);
    }
    const wchar_t *label(const wchar_t *en,const wchar_t *tr,const wchar_t *es) const {
        return locale==1 ? tr : locale==2 ? es : en;
    }
    std::wstring name(const NoteQu::Command &cmd) const {
        const char *raw=locale==1 ? cmd.tr : locale==2 ? cmd.es : cmd.en;
        wchar_t buffer[192]{};
        MultiByteToWideChar(CP_UTF8,0,raw,-1,buffer,192);
        return buffer;
    }
    const wchar_t *modeName(unsigned i) const {
        static constexpr const wchar_t *titles[5][3]={
            {L"Keep Source Formatting",L"Kaynak Biçimlendirmesini Koru",L"Mantener formato de origen"},
            {L"Match Destination",L"Hedefe Uyarla",L"Adaptar al destino"},
            {L"Text Only",L"Yalnızca Metin",L"Solo texto"},
            {L"Paste Without Colors",L"Renkler Olmadan Yapıştır",L"Pegar sin colores"},
            {L"Paste Special…",L"Özel Yapıştır…",L"Pegado especial…"}
        };
        return titles[i][locale];
    }
    const wchar_t *title() const {return label(L"Formatting",L"Biçimlendirme",L"Formato");}
    const wchar_t *pasteTitle() const {return label(L"Paste Options",L"Yapıştırma Seçenekleri",L"Opciones de pegado");}
    const wchar_t *settingsTitle() const {return label(L"Paste…",L"Yapıştırma…",L"Pegado…");}
    static void add(HMENU m,UINT_PTR id,const wchar_t *text,UINT flags=0) {
        AppendMenuW(m,MF_STRING|flags,id,text);
    }
    HMENU actions(bool resetOnly=false) const {
        HMENU root=CreatePopupMenu(),sub=nullptr;
        for (unsigned i=0; i<std::size(NoteQu::commands); ++i) {
            const auto &cmd=NoteQu::commands[i];
            if (resetOnly && i<firstField) continue;
            const wchar_t *group=nullptr;
            if (cmd.action==Action::Superscript) group=label(L"Character",L"Karakter",L"Carácter");
            if (cmd.action==Action::AlignLeft) group=label(L"Paragraph",L"Paragraf",L"Párrafo");
            if (cmd.action==Action::Bullet) group=label(L"Lists",L"Listeler",L"Listas");
            if (cmd.action==Action::ResetBold) group=label(L"Reset Formatting",L"Biçimlendirmeyi Sıfırla",L"Restablecer formato");
            if (group) {
                sub=CreatePopupMenu();
                add(root,reinterpret_cast<UINT_PTR>(sub),group,MF_POPUP);
            }
            if (cmd.action==Action::ResetColors || cmd.action==Action::ResetAlign)
                AppendMenuW(sub,MF_SEPARATOR,0,nullptr);
            add(sub,base+i,name(cmd).c_str());
        }
        if (!resetOnly) add(root,IDM_NOTEQU_PASTE_OPTIONS,pasteTitle());
        return root;
    }
    void applyPreferences() {
        NoteQu::PastePolicy policy{preferences.defaultMode,preferences.customFields};
        sci(NoteQu::SetPastePolicy,0,reinterpret_cast<LPARAM>(&policy));
    }
    void storePreferences() {
        auto write=[&](const wchar_t *key,unsigned value) {
            return WritePrivateProfileStringW(L"Paste",key,std::to_wstring(value).c_str(),path.c_str())!=0;
        };
        const auto f=preferences.rememberCustom ? preferences.customFields : Fields{};
        if (!(write(L"Mode",static_cast<unsigned>(preferences.defaultMode)) &&
              write(L"RememberCustom",preferences.rememberCustom) &&
              write(L"Characters",f.characters) && write(L"Paragraphs",f.paragraphs) && write(L"Links",f.links)))
            MessageBoxW(owner,label(L"Could not save paste settings.",L"Yapıştırma ayarları kaydedilemedi.",L"No se pudo guardar la configuración de pegado."),L"NoteQu",MB_ICONWARNING);
        applyPreferences();
    }
    struct Dialog {
        NoteQuRichTools *tools;
        const wchar_t *caption;
        bool settings=false, links=false, number=false;
        Fields fields{};
        Mode mode=Mode::Source;
        bool remember=false;
        Action action=Action::ResetCustom;
        int value=0;
    };
    static INT_PTR CALLBACK dialogProc(HWND h,UINT message,WPARAM w,LPARAM l) {
        auto data=reinterpret_cast<Dialog *>(GetWindowLongPtrW(h,DWLP_USER));
        if (message==WM_INITDIALOG) {
            data=reinterpret_cast<Dialog *>(l);
            SetWindowLongPtrW(h,DWLP_USER,l);
        }
        if (!data) return FALSE;
        auto &t=*data->tools;
        const auto list=GetDlgItem(h,IDC_NOTEQU_FIELDS);
        const auto combo=GetDlgItem(h,IDC_NOTEQU_MODE);
        const auto remember=GetDlgItem(h,IDC_NOTEQU_REMEMBER);
        if (message==WM_INITDIALOG) {
            SetWindowTextW(h,data->caption);
            SetDlgItemTextW(h,IDCANCEL,t.label(L"Cancel",L"İptal",L"Cancelar"));
            SetDlgItemTextW(h,IDOK,t.label(L"OK",L"Tamam",L"Aceptar"));
            NppDarkMode::setDarkTitleBar(h);
            NppDarkMode::autoSubclassAndThemeChildControls(h);
            if (data->number) {
                const auto units=data->action==Action::Spacing ? t.label(L"Percent (25–1000)",L"Yüzde (25–1000)",L"Porcentaje (25–1000)") :
                    data->action==Action::Restart ? t.label(L"Starting number (1–1000000)",L"Başlangıç numarası (1–1000000)",L"Número inicial (1–1000000)") :
                    data->action==Action::First ? t.label(L"Points (negative for a hanging indent)",L"Punto (asılı girinti için negatif)",L"Puntos (negativo para francesa)") :
                    t.label(L"Points",L"Punto",L"Puntos");
                SetDlgItemTextW(h,IDC_NOTEQU_UNITS,units);
                SetDlgItemInt(h,IDC_NOTEQU_NUMBER,data->value,TRUE);
                return TRUE;
            }
            if (data->settings) {
                for (unsigned i=0;i<5;++i) SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t.modeName(i)));
                SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(data->mode),0);
                SetWindowTextW(remember,t.label(L"Remember custom fields",L"Özel alanları hatırla",L"Recordar campos personalizados"));
                Button_SetCheck(remember,data->remember ? BST_CHECKED : BST_UNCHECKED);
            } else {
                ShowWindow(combo,SW_HIDE); ShowWindow(remember,SW_HIDE);
                RECT area{}; GetWindowRect(list,&area);
                MapWindowPoints(nullptr,h,reinterpret_cast<POINT *>(&area),2);
                MoveWindow(list,area.left,area.left,area.right-area.left,area.bottom-area.left,TRUE);
            }
            ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
            LVCOLUMNW col{};col.mask=LVCF_WIDTH;
            RECT area{}; GetClientRect(list,&area); col.cx=area.right-GetSystemMetrics(SM_CXVSCROLL);
            ListView_InsertColumn(list,0,&col);
            for (unsigned i=firstField;i<=lastField+static_cast<unsigned>(data->links);++i) {
                const auto &cmd=NoteQu::commands[i];
                auto text=i>lastField ? std::wstring(t.label(L"Links",L"Bağlantılar",L"Enlaces")) : t.name(cmd);
                LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=static_cast<int>(i-firstField);item.pszText=text.data();
                ListView_InsertItem(list,&item);
                const bool checked=i>lastField ? data->fields.links :
                    (data->fields.characters&cmd.characters) || (data->fields.paragraphs&cmd.paragraphs);
                ListView_SetCheckState(list,item.iItem,checked);
            }
            if (data->settings) EnableWindow(list,data->remember);
            return TRUE;
        }
        if (message!=WM_COMMAND) return FALSE;
        if (LOWORD(w)==IDC_NOTEQU_REMEMBER) {
            EnableWindow(list,Button_GetCheck(remember)==BST_CHECKED);
            return TRUE;
        }
        if (LOWORD(w)==IDCANCEL) {EndDialog(h,IDCANCEL);return TRUE;}
        if (LOWORD(w)!=IDOK) return FALSE;
        if (data->number) {
            wchar_t text[64]{};
            GetDlgItemTextW(h,IDC_NOTEQU_NUMBER,text,64);
            std::replace(std::begin(text),std::end(text),L',',L'.');
            wchar_t *end=nullptr;
            const double n=std::wcstod(text,&end);
            const bool points=data->action!=Action::Spacing && data->action!=Action::Restart;
            const int low=data->action==Action::Tracking ? -9600 : data->action==Action::First ? -144000 :
                data->action==Action::Spacing ? 25 : data->action==Action::Restart ? 1 : 0;
            const int high=data->action==Action::Tracking ? 9600 : data->action==Action::Spacing ? 1000 :
                data->action==Action::Restart ? 1000000 : 144000;
            const double scaled=points ? std::round(n*100) : n;
            if (!std::isfinite(scaled) || end==text || *end || scaled<low || scaled>high || std::floor(scaled)!=scaled) {
                MessageBeep(MB_ICONWARNING);
                SetFocus(GetDlgItem(h,IDC_NOTEQU_NUMBER));
                SendDlgItemMessageW(h,IDC_NOTEQU_NUMBER,EM_SETSEL,0,-1);
                return TRUE;
            }
            data->value=static_cast<int>(scaled);
        } else {
            if (data->settings) {
                data->mode=static_cast<Mode>(SendMessageW(combo,CB_GETCURSEL,0,0));
                data->remember=Button_GetCheck(remember)==BST_CHECKED;
            }
            data->fields={0,0,false};
            for (unsigned i=firstField;i<=lastField;++i)
                if (ListView_GetCheckState(list,i-firstField)) {
                    data->fields.characters|=NoteQu::commands[i].characters;
                    data->fields.paragraphs|=NoteQu::commands[i].paragraphs;
                }
            data->fields.links=data->links && ListView_GetCheckState(list,lastField+1-firstField);
        }
        EndDialog(h,IDOK);
        return TRUE;
    }
    bool show(Dialog &data) const {
        const auto instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
        return DialogBoxParamW(instance,MAKEINTRESOURCEW(data.number ? IDD_NOTEQU_NUMBER : IDD_NOTEQU_FIELDS),owner,dialogProc,reinterpret_cast<LPARAM>(&data))==IDOK;
    }
    void openOptions() {
        const auto token=sci(NoteQu::GetLastPaste);
        const auto popup=actions(true);
        InsertMenuW(popup,0,MF_BYPOSITION|MF_SEPARATOR,0,nullptr);
        for (int i=4;i>=0;--i)
            InsertMenuW(popup,0,MF_BYPOSITION|MF_STRING,modes+i,modeName(i));
        if (!token) { // An explicit one-time paste is also available before pasting.
            DeleteMenu(popup,6,MF_BYPOSITION);
            DeleteMenu(popup,5,MF_BYPOSITION);
        }
        RECT pos{};
        if (token) GetWindowRect(options,&pos);
        else {
            const auto caret=sci(SCI_GETCURRENTPOS);
            POINT point{static_cast<LONG>(sci(SCI_POINTXFROMPOSITION,0,caret)),static_cast<LONG>(sci(SCI_POINTYFROMPOSITION,0,caret))};
            ClientToScreen(editor,&point); pos.left=point.x;pos.bottom=point.y;
        }
        choosing=true;
        const auto choice=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_NONOTIFY,pos.left,pos.bottom,0,owner,nullptr);
        DestroyMenu(popup);
        if (choice>=static_cast<int>(modes) && choice<static_cast<int>(modes)+5) {
            NoteQu::PastePolicy policy{static_cast<Mode>(choice-modes),preferences.customFields};
            Dialog data{this,modeName(4),false,true,false,policy.customFields};
            if (policy.mode!=Mode::Special || show(data)) {
                policy.customFields=data.fields;
                if (token && sci(NoteQu::GetLastPaste)==token)
                    sci(NoteQu::ReapplyPaste,0,reinterpret_cast<LPARAM>(&policy));
                else if (!token) {
                    sci(NoteQu::SetPastePolicy,0,reinterpret_cast<LPARAM>(&policy));
                    sci(SCI_PASTE);
                    applyPreferences();
                }
            }
        } else if (choice>=static_cast<int>(base) && token && sci(NoteQu::GetLastPaste)==token)
            dispatch(choice,true);
        else sci(NoteQu::DismissPaste);
        choosing=false;
        SetFocus(editor);
        sync(editor);
    }
    static LRESULT CALLBACK watch(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
        auto *tools=reinterpret_cast<NoteQuRichTools *>(ref);
        if (m==WM_NCDESTROY) RemoveWindowSubclass(h,watch,id);
        if (m==WM_KEYDOWN && w==VK_ESCAPE && tools->editor==h && tools->displayed) {
            tools->sci(NoteQu::DismissPaste);
            tools->sync(h);
            return 0;
        }
        if (m==WM_MOUSEACTIVATE && h==tools->options) return MA_NOACTIVATE;
        return DefSubclassProc(h,m,w,l);
    }
public:
    const wchar_t *resetLabel() const {return label(L"Reset",L"Sıfırla",L"Restablecer");}
    const wchar_t *accessibleTitle() const { return title(); }
    void init(HWND parent,const std::filesystem::path &profile) {
        owner=parent;
        path=profile/L"notequ-paste.ini";
        const auto read=[&](const wchar_t *key,unsigned fallback) {
            return GetPrivateProfileIntW(L"Paste",key,static_cast<int>(fallback),path.c_str());
        };
        const auto mode=read(L"Mode",0);
        preferences.defaultMode=mode<5 ? static_cast<Mode>(mode) : Mode::Source;
        preferences.rememberCustom=read(L"RememberCustom",0)==1;
        if (preferences.rememberCustom) {
            preferences.customFields={read(L"Characters",NoteQu::All)&NoteQu::All,
                read(L"Paragraphs",NoteQu::BlockFields)&NoteQu::BlockFields, read(L"Links",1)==1};
        }
        options=CreateWindowExW(WS_EX_NOACTIVATE,L"BUTTON",pasteTitle(),WS_CHILD|BS_PUSHBUTTON,0,0,1,1,owner,
            reinterpret_cast<HMENU>(IDM_NOTEQU_PASTE_OPTIONS),GetModuleHandleW(nullptr),nullptr);
        SetWindowSubclass(options,watch,1,reinterpret_cast<DWORD_PTR>(this));
    }
    void install(HMENU menu,const NativeLangSpeaker &language) {
        const auto file=language.getFileName();
        locale=file && !_stricmp(file,"turkish.xml") ? 1 : file && !_stricmp(file,"spanish.xml") ? 2 : 0;
        auto edit=GetSubMenu(menu,MENUINDEX_EDIT);
        if (mainEdit) {
            for (int i=0;i<GetMenuItemCount(edit);++i)
                if (GetSubMenu(edit,i)==mainEdit) { DeleteMenu(edit,i,MF_BYPOSITION); break; }
        }
        mainEdit=actions();
        AppendMenuW(edit,MF_POPUP,reinterpret_cast<UINT_PTR>(mainEdit),title());
        auto settings=GetSubMenu(menu,MENUINDEX_SETTINGS);
        DeleteMenu(settings,IDM_NOTEQU_PASTE_SETTINGS,MF_BYCOMMAND);
        InsertMenuW(settings,IDM_SETTING_PREFERENCE,MF_BYCOMMAND|MF_STRING,IDM_NOTEQU_PASTE_SETTINGS,settingsTitle());
        if (options) SetWindowTextW(options,pasteTitle());
    }
    void context(HMENU menu) const {
        add(menu,reinterpret_cast<UINT_PTR>(actions()),title(),MF_POPUP);
    }
    void popup(HWND anchor, int color=-1) {
        auto menu=actions();
        if (color>=0) {
            const auto reset=static_cast<unsigned>(Action::ResetFore)+color;
            InsertMenuW(menu,0,MF_BYPOSITION,base+reset,color ? label(L"No color",L"Renk yok",L"Sin color") : label(L"Automatic",L"Otomatik",L"Automático"));
        }
        RECT pos{};GetWindowRect(anchor,&pos);
        TrackPopupMenu(menu,TPM_LEFTALIGN,pos.left,pos.bottom,0,owner,nullptr);
        DestroyMenu(menu);
    }
    void sync(HWND active) {
        if (choosing || !active || !options) return;
        if (editor!=active) {
            if (editor && IsWindow(editor)) {
                sci(NoteQu::DismissPaste);
                RemoveWindowSubclass(editor,watch,1);
            }
            editor=active;displayed=0;
            SetWindowSubclass(editor,watch,1,reinterpret_cast<DWORD_PTR>(this));
            applyPreferences();
        }
        const unsigned receipt=static_cast<unsigned>(sci(NoteQu::GetLastPaste));
        if (!receipt) {
            if (displayed || IsWindowVisible(options)) ShowWindow(options,SW_HIDE);
            displayed=0;
            return;
        }
        displayed=receipt;
        const auto caret=sci(SCI_GETCURRENTPOS);
        const int dpi=static_cast<int>(DPIManagerV2::getDpiForWindow(editor));
        const int width=MulDiv(164,dpi,96), height=MulDiv(27,dpi,96);
        POINT pt{static_cast<LONG>(sci(SCI_POINTXFROMPOSITION,0,caret)),static_cast<LONG>(sci(SCI_POINTYFROMPOSITION,0,caret))};
        RECT bounds{};GetClientRect(editor,&bounds);
        if (!PtInRect(&bounds,pt)) {ShowWindow(options,SW_HIDE);return;}
        const int line=static_cast<int>(sci(SCI_TEXTHEIGHT,sci(SCI_LINEFROMPOSITION,caret)));
        pt.x=std::max(0L,std::min(pt.x,bounds.right-width));
        pt.y=pt.y+line+height>bounds.bottom ? std::max(0L,pt.y-height) : pt.y+line;
        MapWindowPoints(editor,owner,&pt,1);
        SetWindowPos(options,HWND_TOP,pt.x,pt.y,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    }
    bool chooseDefaultSpecial(HWND active) {
        sync(active);
        if (preferences.defaultMode!=Mode::Special || preferences.rememberCustom ||
            sci(SCI_GETREADONLY) || sci(SCI_GETSELECTIONS)!=1 || sci(SCI_SELECTIONISRECTANGLE)) return false;
        Dialog data{this,modeName(4),false,true,false,preferences.customFields};
        if (show(data)) {
            NoteQu::PastePolicy policy{Mode::Special,data.fields};
            sci(NoteQu::SetPastePolicy,0,reinterpret_cast<LPARAM>(&policy));
            sci(SCI_PASTE);
            applyPreferences();
        }
        return true;
    }
    bool dispatch(int id, bool receipt=false) {
        if (id==IDM_NOTEQU_PASTE_SETTINGS) {
            Dialog data{this,settingsTitle(),true,true,false,preferences.customFields,preferences.defaultMode,preferences.rememberCustom};
            if (show(data)) {
                preferences={data.mode,data.remember,data.remember ? data.fields : Fields{}};
                storePreferences();
            }
            return true;
        }
        if (id==IDM_NOTEQU_PASTE_OPTIONS) {openOptions();return true;}
        if (id<static_cast<int>(base) || static_cast<unsigned>(id)-base>=std::size(NoteQu::commands)) return false;
        if (!editor || sci(SCI_GETREADONLY)) return true;
        const auto &cmd=NoteQu::commands[id-base];
        const auto caption=name(cmd);
        Dialog data{this,caption.c_str(),false,false,NoteQu::takesNumber(cmd.action),{cmd.characters,cmd.paragraphs,false}};
        data.action=cmd.action;
        data.value=cmd.action==Action::Restart ? 1 : cmd.action==Action::Spacing ? 100 : 0;
        if ((data.number || cmd.action==Action::ResetCustom) && !show(data)) return true;
        if (receipt) sci(NoteQu::ResetPaste,0,reinterpret_cast<LPARAM>(&data.fields));
        else NoteQu::execute([&](UINT m,WPARAM w,LPARAM l){return sci(m,w,l);},cmd.action,data.value,data.fields);
        SetFocus(editor);
        return true;
    }
    void destroy() {
        if (editor && IsWindow(editor)) RemoveWindowSubclass(editor,watch,1);
        if (options) DestroyWindow(options);
        options=nullptr;editor=nullptr;
    }
};
