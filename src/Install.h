// SPDX-License-Identifier: GPL-3.0-only
// Included in namespace budskeeper. Only enable() calls install after consent.
struct Locations {
    wstring programs, dir, target, link;
    Locations() {
#ifdef FIXTURE
        wchar_t rootPath[MAX_PATH]{};
        DWORD n = GetEnvironmentVariableW(L"BK_TEST_ROOT", rootPath, MAX_PATH);
        if (!n || n >= MAX_PATH || wstring(rootPath).find(L"BudsKeeper_Test_A65BF3") == wstring::npos)
            throw Error{ERROR_INVALID_PARAMETER};
        programs = wstring(rootPath) + L"\\Programs";
        link = wstring(rootPath) + L"\\BudsKeeper.lnk";
#else
        auto known = [](REFKNOWNFOLDERID folder) {
            PWSTR path = nullptr;
            check(SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &path));
            wstring result(path);
            CoTaskMemFree(path);
            return result;
        };
        programs = known(FOLDERID_LocalAppData) + L"\\Programs";
        link = known(FOLDERID_Programs) + L"\\BudsKeeper.lnk";
#endif
        dir = programs + L"\\BudsKeeper";
        target = dir + L"\\BudsKeeper.exe";
        if (target.size() + 9 > 259 || link.size() >= MAX_PATH)
            throw Error{ERROR_FILENAME_EXCED_RANGE};
    }
};

void ensureDirectory(const wstring &path) {
    if (!CreateDirectoryW(path.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        throw Error{(long)GetLastError()};
    DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) ||
        (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        throw Error{ERROR_BAD_PATHNAME};
}
bool normalFile(const wstring &path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        auto err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND)
            return false;
        throw Error{(long)err};
    }
    if (attr & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))
        throw Error{ERROR_BAD_PATHNAME};
    return true;
}
bool identical(const wstring &a, const wstring &b) {
    if (!_wcsicmp(a.c_str(), b.c_str()))
        return true;
    auto open = [](const wstring &p) {
        return CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    };
    Handle left(open(a)), right(open(b));
    BYTE x[8192], y[8192];
    for (;;) {
        DWORD l = 0, r = 0;
        if (!ReadFile(left.h, x, sizeof(x), &l, nullptr) ||
            !ReadFile(right.h, y, sizeof(y), &r, nullptr))
            throw Error{(long)GetLastError()};
        if (l != r || memcmp(x, y, l))
            return false;
        if (!l)
            return true;
    }
}
// Avoid replacing unrelated files or newer versions in the installation folder.
bool canUpgrade(const wstring &path) {
    DWORD unused = 0;
    auto bytes = GetFileVersionInfoSizeW(path.c_str(), &unused);
    if (!bytes || bytes > 1024 * 1024)
        return false;
    vector<BYTE> data(bytes);
    LPVOID value = nullptr;
    UINT size = 0;
    if (!GetFileVersionInfoW(path.c_str(), 0, bytes, data.data()) ||
        !VerQueryValueW(data.data(), L"\\StringFileInfo\\040904b0\\ProductName", &value, &size) ||
        !size || wcscmp((LPCWSTR)value, L"BudsKeeper") ||
        !VerQueryValueW(data.data(), L"\\", &value, &size) || size < sizeof(VS_FIXEDFILEINFO))
        return false;
    auto v = static_cast<VS_FIXEDFILEINFO *>(value);
    return v->dwFileVersionMS == 1 && v->dwFileVersionLS <= MAKELONG(0, 1);
}

struct ComInit {
    ComInit() {
        auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(hr))
            throw Error{hr};
    }
    ~ComInit() { CoUninitialize(); }
};
template <class T> struct ComPtr {
    T *ptr = nullptr;
    ~ComPtr() {
        if (ptr)
            ptr->Release();
    }
};
// Create a shortcut only in a vacant slot. Never replace a user's own link.
bool shortcut(const Locations &loc, bool remove) {
    bool present = normalFile(loc.link);
    if (!present && remove)
        return false;
    ComInit init;
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> file;
    check(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link.ptr)));
    check(link.ptr->QueryInterface(IID_PPV_ARGS(&file.ptr)));
    if (present) {
        check(file.ptr->Load(loc.link.c_str(), STGM_READ));
        wchar_t dest[MAX_PATH]{}, args[MAX_PATH]{};
        check(link.ptr->GetPath(dest, MAX_PATH, nullptr, SLGP_RAWPATH));
        check(link.ptr->GetArguments(args, MAX_PATH));
        if (_wcsicmp(dest, loc.target.c_str()) || args[0]) {
            if (!remove)
                throw Error{ERROR_ALREADY_EXISTS};
            return false;
        }
        if (remove && !DeleteFileW(loc.link.c_str()))
            throw Error{(long)GetLastError()};
        return false;
    }
    check(link.ptr->SetPath(loc.target.c_str()));
    check(link.ptr->SetWorkingDirectory(loc.dir.c_str()));
    check(file.ptr->Save(loc.link.c_str(), TRUE));
    return true;
}
void stopForUpdate() {
    if (!running())
        return;
    Handle event(OpenEventW(EVENT_MODIFY_STATE, FALSE, quitEvent.c_str()));
    if (!SetEvent(event.h))
        throw Error{(long)GetLastError()};
    for (int i = 0; i < 100 && running(); ++i)
        Sleep(30);
    if (running())
        throw Error{ERROR_TIMEOUT};
}

void enable(const wstring &id, const wstring &code) {
    const Locations loc;
    ensureDirectory(loc.programs);
    ensureDirectory(loc.dir);
    bool exists = normalFile(loc.target);
    bool replace = !exists || !identical(exe, loc.target);
    if (replace && exists && !canUpgrade(loc.target))
        throw Error{ERROR_FILE_EXISTS};
    wstring previous;
    bool managed = read(login, runName, previous);
    if (managed && !ourCommand(previous))
        throw Error{ERROR_ALREADY_EXISTS};
    installed = loc.target;
    const auto token = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    auto staged = loc.dir + L"\\stage-" + token;
    auto backup = loc.dir + L"\\prior-" + token;
    bool createdLink = false, movedOld = false, stagedCopy = false, placed = false;
    bool restart = running() && (replace || !managed || _wcsicmp(previous.c_str(), command().c_str()));
    try {
        if (replace) {
            if (!CopyFileW(exe.c_str(), staged.c_str(), TRUE))
                throw Error{(long)GetLastError()};
            stagedCopy = true;
            if (!identical(exe, staged))
                throw Error{ERROR_INVALID_DATA};
        }
        if (restart)
            stopForUpdate();
        if (replace && exists) {
            if (!MoveFileExW(loc.target.c_str(), backup.c_str(), MOVEFILE_WRITE_THROUGH))
                throw Error{(long)GetLastError()};
            movedOld = true;
        }
        if (replace) {
            if (!MoveFileExW(staged.c_str(), loc.target.c_str(), MOVEFILE_WRITE_THROUGH))
                throw Error{(long)GetLastError()};
            stagedCopy = false;
            placed = true;
        }
        createdLink = shortcut(loc, false);
        change(id, code, Action::Enable);
    } catch (...) {
        if (createdLink)
            DeleteFileW(loc.link.c_str());
        if (stagedCopy)
            DeleteFileW(staged.c_str());
        if (placed)
            DeleteFileW(loc.target.c_str());
        if (movedOld && !MoveFileW(backup.c_str(), loc.target.c_str()))
            throw Error{(long)GetLastError()};
        // Only resume a previous installation from our validated fixed path.
        if (restart && exists && !running() && managed && !_wcsicmp(previous.c_str(), command().c_str()))
            launch();
        throw;
    }
    if (movedOld)
        DeleteFileW(backup.c_str());
    launch();
}
