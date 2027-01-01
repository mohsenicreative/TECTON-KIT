// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <charconv>
#include <dwmapi.h>
#include <fstream>
#include <string_view>
#include <windows.h>

#include <evntcons.h>
#include <evntrace.h>
#include <string>
#include <thread>

namespace {
constexpr GUID dxgi{0xca11c036, 0x0102, 0x4a2d, {0xa6, 0xad, 0xf0, 0x3c, 0xfe, 0xd5, 0xd3, 0xc9}};
struct PresentTrace {
    struct Storage {
        EVENT_TRACE_PROPERTIES props{};
        wchar_t name[128]{};
    } storage;
    TRACEHANDLE session{}, reader = INVALID_PROCESSTRACE_HANDLE;
    std::thread worker;
    std::ofstream events{"presents.csv"};
    DWORD pid = 0;
    static void WINAPI event(EVENT_RECORD* record) noexcept {
        auto& self = *static_cast<PresentTrace*>(record->UserContext);
        auto& h = record->EventHeader;
        if (h.ProcessId != self.pid || !IsEqualGUID(h.ProviderId, dxgi))
            return;
        auto id = h.EventDescriptor.Id;
        if (id == 42 || id == 43 || id == 178 || id == 179)
            self.events << h.TimeStamp.QuadPart << ',' << h.ThreadId << ',' << id << '\n';
    }
    ULONG start(DWORD id) {
        pid = id;
        events << "ticks,thread,event\n";
        auto name = std::wstring(L"TectonKitPresent-") + std::to_wstring(GetCurrentProcessId());
        auto& p = storage.props;
        p.Wnode.BufferSize = sizeof(storage);
        p.Wnode.Flags = WNODE_FLAG_TRACED_GUID;
        p.Wnode.ClientContext = 1;
        p.LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
        p.LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
        p.FlushTimer = 1;
        TRACEHANDLE owned{};
        auto error = StartTraceW(&owned, name.c_str(), &p);
        if (error != ERROR_SUCCESS)
            return error;
        session = owned;
        EVENT_FILTER_DESCRIPTOR filter{};
        filter.Type = EVENT_FILTER_TYPE_PID;
        filter.Ptr = reinterpret_cast<ULONGLONG>(&pid);
        filter.Size = sizeof(pid);
        ENABLE_TRACE_PARAMETERS settings{};
        settings.Version = ENABLE_TRACE_PARAMETERS_VERSION_2;
        settings.EnableFilterDesc = &filter;
        settings.FilterDescCount = 1;
        error = EnableTraceEx2(session, &dxgi, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                               TRACE_LEVEL_VERBOSE, 0, 0, 0, &settings);
        if (error != ERROR_SUCCESS)
            return error;
        EVENT_TRACE_LOGFILEW log{};
        log.LoggerName = name.data();
        log.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD |
                               PROCESS_TRACE_MODE_RAW_TIMESTAMP;
        log.EventRecordCallback = event;
        log.Context = this;
        reader = OpenTraceW(&log);
        if (reader == INVALID_PROCESSTRACE_HANDLE)
            return GetLastError();
        try {
            worker = std::thread([this] { ProcessTrace(&reader, 1, nullptr, nullptr); });
        } catch (...) {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        return ERROR_SUCCESS;
    }
    ~PresentTrace() {
        if (session)
            ControlTraceW(session, nullptr, &storage.props, EVENT_TRACE_CONTROL_STOP);
        if (reader != INVALID_PROCESSTRACE_HANDLE)
            CloseTrace(reader);
        if (worker.joinable())
            worker.join();
    }
};
unsigned long long ticks(FILETIME time) {
    return (static_cast<unsigned long long>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}
} // namespace
// The optional real-time trace is scoped to the disposable Max process.
// Save only DXGI Present timestamps, thread numbers and event IDs.
int main(int argc, char** argv) {
    const bool present = argc == 3 && std::string_view(argv[2]) == "--present";
    if (argc != 2 && !present)
        return 2;
    DWORD pid = 0;
    std::string_view arg(argv[1]);
    auto parsed = std::from_chars(arg.data(), arg.data() + arg.size(), pid);
    if (parsed.ec != std::errc{} || parsed.ptr != arg.data() + arg.size() || !pid)
        return 2;
    auto process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return 3;
    PresentTrace trace;
    if (present)
        std::ofstream("present-status.txt") << trace.start(pid);
    std::ofstream out("composition.csv");
    LARGE_INTEGER frequency{}, now{};
    QueryPerformanceFrequency(&frequency);
    out << "ticks,frequency,refreshTicks,refresh,compositionFrame,cpu100ns\n";
    auto start = GetTickCount64();
    size_t samples = 0;
    while (out && GetTickCount64() - start < 180000 &&
           WaitForSingleObject(process, 8) == WAIT_TIMEOUT) {
        DWM_TIMING_INFO timing{};
        timing.cbSize = sizeof(timing);
        if (FAILED(DwmGetCompositionTimingInfo(nullptr, &timing)))
            break;
        FILETIME created{}, ended{}, kernel{}, user{};
        if (!GetProcessTimes(process, &created, &ended, &kernel, &user))
            break;
        QueryPerformanceCounter(&now);
        out << now.QuadPart << ',' << frequency.QuadPart << ',' << timing.qpcRefreshPeriod << ','
            << timing.cRefresh << ',' << timing.cFrame << ',' << ticks(kernel) + ticks(user)
            << '\n';
        ++samples;
    }
    CloseHandle(process);
    return samples && out ? 0 : 4;
}
