// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 EnesCevikdogan
// BudsKeeper. All registry paths refer to the current user.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <winver.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "version.lib")
#pragma comment(lib, "uuid.lib")
// The idle watcher does not need installer and shortcut libraries.
#pragma comment(lib, "delayimp.lib")
#include <commctrl.h>
#include <ktmw32.h>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <cwchar>
#include <utility>
#include <algorithm>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ktmw32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(                                                                                        \
    linker,                                                                                             \
    "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using std::map;
using std::vector;
using std::wstring;
namespace budskeeper {
#ifdef FIXTURE
const wstring root = L"Software\\BudsKeeper_Test_A65BF3\\SamsungSettingsExtension";
const wstring config = L"Software\\BudsKeeper_Test_A65BF3\\Settings";
const wstring login = L"Software\\BudsKeeper_Test_A65BF3\\Run";
const wstring instance = L"Local\\BudsKeeper_Test_A65BF3";
#else
const wstring root = L"Software\\Samsung\\SamsungSettingsExtension";
const wstring config = L"Software\\BudsKeeper";
const wstring login = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wstring instance = L"Local\\BudsKeeper.v1";
#endif
const wstring devices = root + L"\\BudsDeviceInfo", options = root + L"\\AutoSwitchData";
const wstring quitEvent = instance + L".Stop";
wstring exe, installed;
const bool tr = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_TURKISH ||
                PRIMARYLANGID(GetUserDefaultLangID()) == LANG_TURKISH;
const wchar_t *t(const wchar_t *en, const wchar_t *tur) { return tr ? tur : en; }
struct Error {
    long code;
};
void check(long rc) {
    if (rc)
        throw Error{rc};
}
struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value) : h(value) {
        if (!h || h == INVALID_HANDLE_VALUE)
            throw Error{(long)GetLastError()};
    }
    Handle(const Handle &) = delete;
    ~Handle() { CloseHandle(h); }
};
struct Key {
    HKEY k = nullptr;
    Key() = default;
    Key(const Key &) = delete;
    ~Key() {
        if (k)
            RegCloseKey(k);
    }
    long open(const wstring &path, DWORD rights = KEY_QUERY_VALUE, HANDLE tx = nullptr) {
        return tx ? RegOpenKeyTransactedW(HKEY_CURRENT_USER, path.c_str(), 0, rights, &k, tx, nullptr)
                  : RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, rights, &k);
    }
    void create(const wstring &path) {
        check(RegCreateKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, nullptr, 0,
                              KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &k, nullptr));
    }
    bool read(const wstring &id, wstring &s) const {
        DWORD n = 0, type = 0;
        long rc = RegQueryValueExW(k, id.c_str(), nullptr, &type, nullptr, &n);
        if (rc == ERROR_FILE_NOT_FOUND)
            return false;
        check(rc);
        if (type != REG_SZ || n < 2 || n > 65536 || n % 2)
            throw Error{ERROR_INVALID_DATA};
        vector<wchar_t> v(n / 2);
        check(RegQueryValueExW(k, id.c_str(), nullptr, &type, (BYTE *)v.data(), &n));
        if (type != REG_SZ || n != v.size() * 2 || v.back() != 0 || wcslen(v.data()) + 1 != v.size())
            throw Error{ERROR_INVALID_DATA};
        s.assign(v.data());
        return true;
    }
    void put(const wstring &id, const wstring &s) const {
        check(RegSetValueExW(k, id.c_str(), 0, REG_SZ, (const BYTE *)s.c_str(),
                             DWORD((s.size() + 1) * sizeof(wchar_t))));
    }
    void erase(const wstring &id) const {
        long rc = RegDeleteValueW(k, id.c_str());
        if (rc != ERROR_FILE_NOT_FOUND)
            check(rc);
    }
};
bool read(const wstring &path, const wstring &id, wstring &s, HANDLE tx = nullptr) {
    Key k;
    auto rc = k.open(path, KEY_QUERY_VALUE, tx);
    if (rc == ERROR_FILE_NOT_FOUND)
        return false;
    check(rc);
    return k.read(id, s);
}
bool safeToken(const wstring &s) {
    return !s.empty() && s.size() <= 80 &&
           s.find_first_not_of(L"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-.:") ==
               wstring::npos;
}
vector<wstring> names(const wstring &path) {
    vector<wstring> out;
    Key k;
    auto r = k.open(path);
    if (r == ERROR_FILE_NOT_FOUND)
        return out;
    check(r);
    for (DWORD i = 0;; ++i) {
        wchar_t name[128];
        DWORD size = 128;
        r = RegEnumValueW(k.k, i, name, &size, nullptr, nullptr, nullptr, nullptr);
        if (r == ERROR_NO_MORE_ITEMS)
            break;
        if (r == ERROR_MORE_DATA)
            continue;
        check(r);
        if (safeToken(name))
            out.emplace_back(name);
    }
    return out;
}

// Only flat JSON objects are supported. Record token offsets so that writing a
// boolean never reformats other fields, including opaque Samsung metadata.
struct Field {
    wstring raw;
    size_t offset = 0;
};
struct Json {
    const wstring &s;
    size_t pos = 0;
    map<wstring, Field> fields;
    explicit Json(const wstring &src) : s(src) {}
    wchar_t at() const { return pos < s.size() ? s[pos] : 0; }
    bool take(wchar_t c) {
        if (at() != c)
            return false;
        ++pos;
        return true;
    }
    void space() {
        while (at() == ' ' || at() == '\n' || at() == '\r' || at() == '\t')
            ++pos;
    }
    bool digit() { return at() >= '0' && at() <= '9'; }
    bool digits() {
        if (!digit())
            return false;
        while (digit())
            ++pos;
        return true;
    }
    bool number() {
        take('-');
        if (!take('0') && !digits())
            return false;
        if (take('.') && !digits())
            return false;
        if (take('e') || take('E')) {
            if (!take('+'))
                take('-');
            if (!digits())
                return false;
        }
        return true;
    }
    bool quoted(bool key = false) {
        if (!take('"'))
            return false;
        while (at() >= 32) {
            if (take('"'))
                return true;
            if (!take('\\')) {
                ++pos;
                continue;
            }
            if (key || !at())
                return false;
            if (take('u')) {
                for (int i = 0; i < 4; ++i) {
                    if (!at() || !wcschr(L"0123456789abcdefABCDEF", at()))
                        return false;
                    ++pos;
                }
            } else {
                if (!wcschr(L"\"\\/bfnrt", at()))
                    return false;
                ++pos;
            }
        }
        return false;
    }
    bool value() {
        if (at() == '"')
            return quoted();
        for (auto word : {L"false", L"true", L"null"})
            if (!s.compare(pos, wcslen(word), word)) {
                pos += wcslen(word);
                return true;
            }
        return number();
    }
    bool parse() {
        space();
        if (!take('{'))
            return false;
        do {
            space();
            size_t begin = pos;
            if (!quoted(true))
                return false;
            auto key = s.substr(begin + 1, pos - begin - 2);
            space();
            if (!take(':'))
                return false;
            space();
            begin = pos;
            if (!value())
                return false;
            if (!fields.emplace(key, Field{s.substr(begin, pos - begin), begin}).second)
                return false;
            space();
        } while (take(','));
        if (!take('}'))
            return false;
        space();
        return !at();
    }
    wstring str(const wstring &key) {
        auto &v = fields[key].raw;
        return v.size() >= 2 && v.front() == '"' ? v.substr(1, v.size() - 2) : L"";
    }
};
enum class Pref { Missing, Off, On, Invalid };
Pref preference(const wstring &id, HANDLE tx = nullptr) {
    wstring raw;
    if (!read(options, id, raw, tx))
        return Pref::Missing;
    Json j(raw);
    if (!j.parse())
        return Pref::Invalid;
    auto v = j.fields[L"OnOff"].raw;
    return v == L"true" ? Pref::On : v == L"false" ? Pref::Off : Pref::Invalid;
}
struct Device {
    wstring id, code, name, raw;
    bool cloud = false;
    size_t offset = 0;
    bool load(const wstring &value, HANDLE tx = nullptr) {
        id = value;
        if (!safeToken(id) || !read(devices, id, raw, tx))
            return false;
        Json j(raw);
        if (!j.parse() || j.fields[L"IsPaired"].raw != L"true")
            return false;
        code = j.str(L"DeviceCode");
        name = j.str(L"DeviceName");
        const auto &f = j.fields[L"IsCloudData"];
        if (!safeToken(code) || name.empty() || (f.raw != L"true" && f.raw != L"false"))
            return false;
        cloud = f.raw == L"true";
        offset = f.offset;
        return true;
    }
};
// Store only the registry value name, model code and whether we wrote the flag.
// Never store the device name, Bluetooth address, account or full registry JSON.
struct Entry {
    wstring code;
    bool owned = false;
    bool load(const wstring &id, HANDLE tx = nullptr) {
        wstring s;
        if (!read(config, id, s, tx) || s.size() < 3)
            return false;
        code = s.substr(2);
        owned = s[0] == '1';
        return (owned || s[0] == '0') && s[1] == '|' && safeToken(code);
    }
};
enum class Action { Enable, Watch, Restore, Forget };
bool eligible(Pref p, Action a) { return p == Pref::On || (a == Action::Enable && p == Pref::Missing); }

const wstring runName = L"BudsKeeper";
wstring command() { return L"\"" + installed + L"\" /watch"; }
bool ourCommand(const wstring &s) {
    const wstring suffix = L"\" /watch";
    return s.size() > suffix.size() + 1 && s.front() == '"' &&
           s.find(L'"', 1) == s.size() - suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}
// Enroll/forget a device and manage the single login entry in the same
// transaction as the device edit. Never create Samsung keys or preferences.
bool change(const wstring &id, const wstring &code, Action action, bool last = false) {
    if (!safeToken(id) || !safeToken(code))
        throw Error{ERROR_INVALID_DATA};
    bool enrolling = action == Action::Enable,
         removing = action == Action::Forget || action == Action::Restore;
    if (enrolling) {
        if (command().size() > 259)
            throw Error{ERROR_FILENAME_EXCED_RANGE};
        Key a, b;
        a.create(config);
        b.create(login);
    }
    Handle tx(CreateTransaction(nullptr, nullptr, 0, 0, 0, 4000, nullptr));
    Key settings;
    check(settings.open(config, KEY_QUERY_VALUE | KEY_SET_VALUE, tx.h));
    Entry previous;
    bool selected = previous.load(id, tx.h);
    if ((!selected && !enrolling) || (selected && previous.code != code))
        throw Error{ERROR_RETRY};
    if (enrolling || last) {
        Key run;
        check(run.open(login, KEY_QUERY_VALUE | KEY_SET_VALUE, tx.h));
        wstring old;
        if (run.read(runName, old) && !ourCommand(old))
            throw Error{ERROR_ALREADY_EXISTS};
        if (enrolling)
            run.put(runName, command());
        else
            run.erase(runName);
    }
    bool wrote = false;
    if (action != Action::Forget) {
        Device d;
        if (!d.load(id, tx.h) || d.code != code)
            throw Error{ERROR_NOT_FOUND};
        bool undo = action == Action::Restore;
        if (!undo && !eligible(preference(id, tx.h), action))
            throw Error{ERROR_CANCELLED};
        if ((undo && previous.owned && d.cloud) || (!undo && !d.cloud)) {
            Key key;
            check(key.open(devices, KEY_QUERY_VALUE | KEY_SET_VALUE, tx.h));
            wstring fresh;
            if (!key.read(id, fresh) || fresh != d.raw)
                throw Error{ERROR_RETRY};
            d.raw.replace(d.offset, undo ? 4 : 5, undo ? L"false" : L"true");
            key.put(id, d.raw);
            wrote = true;
        }
    }
    if (removing)
        settings.erase(id);
    else if (enrolling || (!previous.owned && wrote))
        settings.put(id, (previous.owned || wrote ? L"1|" : L"0|") + code);
    if (!CommitTransaction(tx.h))
        throw Error{(long)GetLastError()};
    return wrote;
}
bool running() {
    HANDLE h = OpenMutexW(SYNCHRONIZE, FALSE, instance.c_str());
    if (!h)
        return false;
    CloseHandle(h);
    return true;
}
void launch() {
    if (running())
        return;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    auto cmd = command();
    // Release the caller's download/extraction directory when the manager exits.
    const auto cwd = installed.substr(0, installed.find_last_of(L'\\'));
    if (!CreateProcessW(installed.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        cwd.c_str(), &si, &pi))
        throw Error{(long)GetLastError()};
    Handle child(pi.hProcess), thread(pi.hThread);
    if (WaitForSingleObject(child.h, 250) == WAIT_OBJECT_0 && !running())
        throw Error{ERROR_PROCESS_ABORTED};
}
#include "Install.h"
void removeOne(const wstring &id, const wstring &code, bool restore) {
    const bool last = names(config).size() == 1;
    change(id, code, restore ? Action::Restore : Action::Forget, last);
    if (last) {
        for (int i = 0; i < 50 && running(); ++i)
            Sleep(20);
        shortcut(Locations{}, true);
        Key key;
        if (key.open(config) == 0) {
            DWORD count = 0, sub = 0;
            if (!RegQueryInfoKeyW(key.k, nullptr, nullptr, nullptr, &sub, nullptr, nullptr, &count,
                                  nullptr, nullptr, nullptr, nullptr) &&
                !count && !sub)
                RegDeleteKeyW(HKEY_CURRENT_USER, config.c_str());
        }
    }
}
long listen(Key &key, const wstring &path, DWORD mask, HANDLE event) {
    auto rc = key.open(path, KEY_NOTIFY);
    if (rc)
        return rc;
    return RegNotifyChangeKeyValue(key.k, FALSE, mask, event, TRUE);
}
void arm(HANDLE event, Key &parent, Key &data, Key &pref, Key &settings) {
    check(listen(settings, config, REG_NOTIFY_CHANGE_LAST_SET, event));
    wstring path = root;
    long rc;
    while ((rc = listen(parent, path, REG_NOTIFY_CHANGE_NAME, event)) == ERROR_FILE_NOT_FOUND) {
        auto i = path.rfind(L'\\');
        if (i == wstring::npos)
            throw Error{rc};
        path.resize(i);
    }
    check(rc);
    if (path != root)
        return;
    rc = listen(data, devices, REG_NOTIFY_CHANGE_LAST_SET, event);
    if (rc != ERROR_FILE_NOT_FOUND)
        check(rc);
    rc = listen(pref, options, REG_NOTIFY_CHANGE_LAST_SET, event);
    if (rc != ERROR_FILE_NOT_FOUND)
        check(rc);
}
int watch() {
    Handle lock(CreateMutexW(nullptr, FALSE, instance.c_str()));
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        return 13;
    Handle stop(CreateEventW(nullptr, TRUE, FALSE, quitEvent.c_str()));
    struct Rate {
        ULONGLONG start = 0;
        int writes = 0;
    };
    map<wstring, Rate> rates;
    unsigned failures = 0;
    while (WaitForSingleObject(stop.h, 0) == WAIT_TIMEOUT) {
        try {
            if (names(config).empty())
                return 0;
            Handle signal(CreateEventW(nullptr, TRUE, FALSE, nullptr));
            Key parent, data, pref, settings;
            arm(signal.h, parent, data, pref, settings);
            auto ids = names(config);
            if (ids.empty())
                return 0;
            DWORD timeout = INFINITE;
            bool retry = false;
            for (auto &id : ids) {
                try {
                    Entry item;
                    Device d;
                    if (!item.load(id) || !d.load(id) || d.code != item.code || d.cloud ||
                        preference(id) != Pref::On)
                        continue;
                    auto &rate = rates[id];
                    auto now = GetTickCount64();
                    if (now - rate.start >= 60000) {
                        rate.start = now;
                        rate.writes = 0;
                    }
                    if (rate.writes >= 5) {
                        timeout = std::min(timeout, DWORD(60000 - (now - rate.start)));
                        continue;
                    }
                    if (!rate.writes)
                        rate.start = now;
                    if (change(id, item.code, Action::Watch))
                        ++rate.writes;
                } catch (const Error &err) {
                    if (err.code != ERROR_INVALID_DATA && err.code != ERROR_CANCELLED &&
                        err.code != ERROR_NOT_FOUND)
                        retry = true;
                }
            }
            if (!retry)
                failures = 0;
            else
                timeout = std::min(timeout, DWORD(++failures < 4 ? 1000 : 30000));
            HANDLE events[] = {stop.h, signal.h};
            auto result = WaitForMultipleObjects(2, events, FALSE, timeout);
            if (result == WAIT_OBJECT_0)
                return 0;
            if (result == WAIT_FAILED)
                throw Error{(long)GetLastError()};
            if (result == WAIT_OBJECT_0 + 1 && WaitForSingleObject(stop.h, 280) != WAIT_TIMEOUT)
                return 0;
        } catch (const Error &) {
            if (WaitForSingleObject(stop.h, 30000) != WAIT_TIMEOUT)
                break;
        }
    }
    return 0;
}

struct Row {
    wstring id, code, text;
    bool chosen = false, owned = false, available = false;
    Pref pref = Pref::Invalid;
};
vector<Row> scan() {
    vector<Row> rows;
    std::set<wstring> seen;
    auto add = [&](const wstring &id) {
        if (!seen.insert(id).second)
            return;
        Row row;
        row.id = id;
        Entry item;
        Device d;
        try {
            row.chosen = item.load(id);
        } catch (const Error &) {
            return;
        }
        row.owned = item.owned;
        try {
            row.available = d.load(id) && (!row.chosen || d.code == item.code);
        } catch (const Error &) {
        }
        if (!row.available && !row.chosen)
            return;
        row.code = row.chosen ? item.code : d.code;
        row.text = row.chosen ? t(L"Watching  ·  ", L"İzleniyor  ·  ") : L"";
        if (row.available) {
            try {
                row.pref = preference(id);
            } catch (const Error &) {
            }
            auto label = d.name.substr(0, 72);
            for (auto &c : label)
                if (c == '&' || c < 32 || c == 0x202e)
                    c = ' ';
            row.text += label + L"  (" + row.code + L")\n";
            if (row.pref == Pref::Off)
                row.text += t(L"Auto Switch disabled in Galaxy Connect",
                              L"Galaxy Connect’te Auto Switch kapalı");
            else if (row.pref == Pref::Invalid)
                row.text += t(L"Unknown preference format", L"Ayar biçimi tanınmadı");
            else if (row.pref == Pref::Missing)
                row.text +=
                    t(L"Auto Switch setting not created yet", L"Auto Switch ayarı henüz oluşmadı");
            else
                row.text += d.cloud ? t(L"Local flag on", L"Yerel işaret açık")
                                    : t(L"Local flag off", L"Yerel işaret kapalı");
        } else
            row.text +=
                wstring(t(L"Unavailable or unpaired", L"Erişilemiyor veya eşleşme kaldırılmış")) +
                L"  (" + row.code + L")";
        rows.push_back(row);
    };
    for (auto &id : names(devices))
        add(id);
    for (auto &id : names(config))
        add(id);
    return rows;
}
int box(const wchar_t *msg, UINT flags = MB_OK | MB_ICONINFORMATION) {
    return MessageBoxW(nullptr, msg, L"BudsKeeper", flags | MB_SETFOREGROUND);
}
void report(long code) {
    auto msg = wstring(t(L"Check the Galaxy Connect settings, the folder location and the startup "
                         L"entry. Windows error ",
                         L"Galaxy Connect ayarlarını, programın konumunu ve başlangıç kaydını kontrol "
                         L"edin. Windows hata kodu ")) +
               std::to_wstring(code);
    box(msg.c_str(), MB_OK | MB_ICONERROR);
}
#ifdef FIXTURE
bool dialogTest = false;
HRESULT CALLBACK testDialog(HWND window, UINT msg, WPARAM, LPARAM, LONG_PTR) {
    if (msg == TDN_CREATED)
        PostMessageW(window, TDM_CLICK_BUTTON, IDCLOSE, 0);
    return S_OK;
}
#endif
INT_PTR CALLBACK licenseDialog(HWND dialog, UINT message, WPARAM param, LPARAM test) {
    if (message == WM_INITDIALOG) {
        auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(102), RT_RCDATA);
        auto data = LoadResource(nullptr, resource);
        auto bytes = static_cast<const char *>(LockResource(data));
        auto count = SizeofResource(nullptr, resource);
        if (!bytes || !count) {
            EndDialog(dialog, -2);
            return TRUE;
        }
        wstring body;
        for (DWORD i = 0; i < count; ++i) {
            if (bytes[i] == '\n' && (i == 0 || bytes[i - 1] != '\r'))
                body += L'\r';
            body += wchar_t(bytes[i]);
        }
        SendDlgItemMessageW(dialog, 104, EM_SETLIMITTEXT, 100000, 0);
        SetDlgItemTextW(dialog, 104, body.c_str());
        if (test)
            EndDialog(dialog, GetWindowTextLengthW(GetDlgItem(dialog, 104)) >= 35000 ? IDOK : -2);
        return TRUE;
    }
    if (message == WM_COMMAND && (LOWORD(param) == IDOK || LOWORD(param) == IDCANCEL)) {
        EndDialog(dialog, IDOK);
        return TRUE;
    }
    return FALSE;
}
void showLicense(bool test = false) {
    if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(103), nullptr, licenseDialog,
                        test) != IDOK)
        throw Error{ERROR_RESOURCE_DATA_NOT_FOUND};
}
int manage() {
    auto lockName = instance + L".Manager";
    Handle lock(CreateMutexW(nullptr, FALSE, lockName.c_str()));
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        return 13;
    for (;;) {
        auto rows = scan();

        vector<TASKDIALOG_BUTTON> buttons, choices;
        for (size_t i = 0; i < rows.size(); ++i)
            choices.push_back({int(100 + i), rows[i].text.c_str()});
        bool selected = !names(config).empty();
        if (!rows.empty())
            buttons.push_back({10, t(L"Enable", L"Etkinleştir")});
        if (selected)
            buttons.push_back({11, t(L"Disable", L"Devre dışı bırak")});
        buttons.push_back({12, t(L"Refresh", L"Yenile")});
        buttons.push_back({15, t(L"License", L"Lisans")});
        buttons.push_back({IDCLOSE, t(L"Close", L"Kapat")});
        TASKDIALOGCONFIG ui{};
        ui.cbSize = sizeof(ui);
        ui.hInstance = GetModuleHandleW(nullptr);
        ui.pszMainIcon = MAKEINTRESOURCEW(101);
        ui.pszWindowTitle = L"BudsKeeper 0.1.1";
#ifdef FIXTURE
        if (dialogTest)
            ui.pfCallback = testDialog;
#endif
        ui.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
        ui.pszMainInstruction =
            rows.empty() ? t(L"No paired Buds found", L"Eşleştirilmiş Buds bulunamadı")
                         : t(L"Choose a Galaxy Connect device", L"Galaxy Connect’teki cihazı seçin");
        ui.pszContent = rows.empty()
                            ? t(L"Pair your earbuds in Windows, open Galaxy Connect → Auto Switch and "
                                L"refresh this list.",
                                L"Kulaklığı Windows ile eşleştirin. Galaxy Connect → Otomatik Geçiş "
                                L"sayfasını açıp listeyi yenileyin.")
                            : t(L"Enable one device at a time. Samsung handles audio switching. Closing "
                                L"this window leaves the watcher running for enabled devices.",
                                L"Cihazları tek tek etkinleştirin. Ses geçişini Samsung yönetir. "
                                L"Pencereyi kapattığınızda seçtiğiniz cihazlar izlenmeye devam eder.");
        ui.pszFooter =
            running()  ? t(L"Watcher running  ·  Unofficial local workaround",
                           L"İzleyici çalışıyor  ·  Resmî olmayan yerel çözüm")
            : selected ? t(L"Watcher stopped. Enable again to restart.",
                           L"İzleyici durmuş. Başlatmak için yeniden etkinleştirin.")
                       : t(L"Inactive  ·  No device is being watched", L"Pasif  ·  İzlenen cihaz yok");
        ui.pButtons = buttons.data();
        ui.cButtons = UINT(buttons.size());
        ui.nDefaultButton = IDCLOSE;
        ui.pRadioButtons = choices.data();
        ui.cRadioButtons = UINT(choices.size());
        if (!choices.empty())
            ui.nDefaultRadioButton = 100;
        int action = 0, radio = 0;
        auto hr = TaskDialogIndirect(&ui, &action, &radio, nullptr);
        if (FAILED(hr))
            throw Error{hr};
        if (action == IDCANCEL || action == IDCLOSE)
            return 0;
        if (action == 15) { showLicense(); continue; }
        if (action == 12 || radio < 100 || size_t(radio - 100) >= rows.size())
            continue;
        auto &r = rows[radio - 100];
        try {
            if (action == 10) {
                if (!r.available || r.pref == Pref::Off || r.pref == Pref::Invalid) {
                    box(t(L"Check pairing and turn on Auto Switch in Galaxy Connect first.",
                          L"Önce eşleşmeyi kontrol edin ve Galaxy Connect’te Auto Switch’i açın."));
                    continue;
                }
                const Locations dest;
                auto msg = wstring(t(
                    L"Install or update BudsKeeper for your account?\n\n"
                    L"This adds a Start menu shortcut, starts the installed copy at sign-in and keeps "
                    L"the selected device’s local IsCloudData flag on. Samsung Cloud sync is unchanged.\n\n",
                    L"BudsKeeper bu Windows hesabı için kurulsun veya güncellensin mi?\n\n"
                    L"Başlat menüsüne kısayol eklenir. Oturum açtığında kurulu kopya çalışır ve seçilen "
                    L"cihazın yerel IsCloudData değerini açık tutar. Samsung Cloud eşitlemesi değişmez.\n\n"));
                if (r.pref == Pref::Missing)
                    msg += t(L"No Auto Switch preference yet. This allows a one-time first attempt. "
                             L"Open Galaxy Connect afterwards.\n\n",
                             L"Auto Switch ayarı henüz yok. Bu durumda yalnızca tek seferlik ilk "
                             L"denemeye izin verilir. Sonra Galaxy Connect’i açın.\n\n");
                msg += dest.target;
                if (box(msg.c_str(), MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
                    enable(r.id, r.code);
                    if (_wcsicmp(exe.c_str(), dest.target.c_str()))
                        box(t(L"BudsKeeper is ready. Open it from Start next time. You can delete the downloaded copy.",
                              L"BudsKeeper hazır. Artık Başlat menüsünden açabilirsin. İndirdiğin kopyayı silebilirsin."));
                }
            } else if (action == 11) {
                if (!r.chosen) {
                    box(t(L"Choose a watched device.", L"İzlenen bir cihaz seçin."));
                    continue;
                }
                int answer = IDNO;
                if (r.available && r.owned) {
                    answer = box(t(L"Also reset this device’s flag to false? Choose No to keep its "
                                   L"current value, especially if Samsung Cloud has synced since.",
                                   L"Bu cihazın işareti de False değerine döndürülsün mü? Mevcut değeri "
                                   L"korumak için Hayır’ı seçin. Özellikle Samsung Cloud sonradan "
                                   L"eşitlendiyse değeri koruyun."),
                                 MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2);
                }
                if (answer != IDCANCEL)
                    removeOne(r.id, r.code, answer == IDYES);
            }
        } catch (const Error &e) {
            report(e.code);
        }
    }
}
} // namespace budskeeper

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    using namespace budskeeper;
    bool interactive = !*args;
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    try {
        wchar_t path[32768];
        auto len = GetModuleFileNameW(nullptr, path, 32768);
        if (!len || len >= 32768)
            return 10;
        exe.assign(path, len);
        if (!_wcsicmp(args, L"/watch"))
            return watch();
        if (!_wcsicmp(args, L"/stop")) {
            HANDLE h = OpenEventW(EVENT_MODIFY_STATE, FALSE, quitEvent.c_str());
            if (h) {
                Handle close(h);
                if (!SetEvent(h))
                    return 11;
            }
            return 0;
        }
        if (!_wcsicmp(args, L"/check"))
            return scan().empty() ? 2 : 0;
#ifdef FIXTURE
        if (!_wcsicmp(args, L"/license-test")) { showLicense(true); return 0; }
        if (!_wcsicmp(args, L"/dialog")) {
            dialogTest = true;
            return manage();
        }
        wstring cmd = args;
        for (auto op : {L"enable", L"forget", L"restore"}) {
            auto prefix = L"/" + wstring(op) + L" ";
            if (cmd.find(prefix) != 0)
                continue;
            auto id = cmd.substr(prefix.size());
            for (auto &r : scan())
                if (r.id == id) {
                    if (prefix == L"/enable ")
                        enable(r.id, r.code);
                    else
                        removeOne(r.id, r.code, prefix == L"/restore ");
                    return 0;
                }
            return 20;
        }
#endif
        if (!interactive)
            return 14;
        return manage();
    } catch (const Error &e) {
        if (interactive)
            report(e.code);
        return e.code;
    } catch (...) {
        if (interactive)
            report(ERROR_UNHANDLED_EXCEPTION);
        return 15;
    }
}
