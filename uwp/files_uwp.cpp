// Files outside the app's own folders. On a console a USB drive is only reachable through WinRT (its StorageFolder
// from KnownFolders::RemovableDevices, with the removableStorage capability and the file type declared in the
// manifest); the launcher remembers each disc image it lists there, and the disc reader (sdk/runtime/kernel/disc.cpp)
// asks for a handle by path, which comes from the StorageFile's IStorageItemHandleAccess. Anything else is opened with
// CreateFileFromAppW, which also takes paths a PC's user has given the app.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <fileapifromapp.h>
#include <WindowsStorageCOM.h>

#include <winrt/Windows.Storage.h>

#include <map>
#include <mutex>

#include "core/log.h"
#include "uwp.h"

namespace ws = winrt::Windows::Storage;

namespace uwp {

namespace {

std::mutex g_lock;
std::map<std::wstring, ws::StorageFile> g_files;

std::wstring Key(const std::filesystem::path& p) {
    std::wstring k = p.lexically_normal().wstring();
    for (auto& c : k) c = wchar_t(towlower(c));
    return k;
}

}  // namespace

void RememberStorageFile(const std::filesystem::path& path, void* abi) {
    ws::StorageFile file{nullptr};
    winrt::copy_from_abi(file, abi);
    std::lock_guard lock(g_lock);
    g_files.insert_or_assign(Key(path), file);
}

void* OpenForRead(const std::filesystem::path& path, bool overlapped) {
    ws::StorageFile file{nullptr};
    {
        std::lock_guard lock(g_lock);
        auto it = g_files.find(Key(path));
        if (it != g_files.end()) file = it->second;
    }
    if (file) {
        try {
            auto access = file.as<IStorageItemHandleAccess>();
            HANDLE h = INVALID_HANDLE_VALUE;
            HRESULT hr = access->Create(HAO_READ, HANDLE_SHARING_OPTIONS(HSO_SHARE_READ),
                                        overlapped ? HO_OVERLAPPED : HO_NONE, nullptr, &h);
            if (SUCCEEDED(hr) && h != INVALID_HANDLE_VALUE) return h;
            LOGW("files: %s: no handle from its StorageFile (%08lX)", path.string().c_str(), (unsigned long)hr);
        } catch (const winrt::hresult_error& e) {
            LOGW("files: %s: %08X", path.string().c_str(), uint32_t(e.code()));
        }
    }
    HANDLE h = CreateFileFromAppW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                  overlapped ? FILE_FLAG_OVERLAPPED : FILE_ATTRIBUTE_NORMAL, nullptr);
    // access denied on a file of the app's own folders: its ACL is not the folder's (a hard link keeps the original's)
    if (h == INVALID_HANDLE_VALUE) LOGW("files: %s: cannot open (%lu)", path.string().c_str(), GetLastError());
    return h;
}

}  // namespace uwp
