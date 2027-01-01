// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <charconv>
#include <dwmapi.h>
#include <fstream>
#include <string_view>
#include <windows.h>

// Observe desktop-wide counters only. Never inject into or modify the Max process.
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    DWORD pid = 0;
    std::string_view arg(argv[1]);
    auto parsed = std::from_chars(arg.data(), arg.data() + arg.size(), pid);
    if (parsed.ec != std::errc{} || parsed.ptr != arg.data() + arg.size() || !pid)
        return 2;
    auto process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!process)
        return 3;
    std::ofstream out("composition.csv");
    LARGE_INTEGER frequency{}, now{};
    QueryPerformanceFrequency(&frequency);
    out << "ticks,frequency,refreshTicks,refresh,compositionFrame\n";
    auto start = GetTickCount64();
    size_t samples = 0;
    while (out && GetTickCount64() - start < 180000 &&
           WaitForSingleObject(process, 8) == WAIT_TIMEOUT) {
        DWM_TIMING_INFO timing{};
        timing.cbSize = sizeof(timing);
        if (FAILED(DwmGetCompositionTimingInfo(nullptr, &timing)))
            break;
        QueryPerformanceCounter(&now);
        out << now.QuadPart << ',' << frequency.QuadPart << ',' << timing.qpcRefreshPeriod << ','
            << timing.cRefresh << ',' << timing.cFrame << '\n';
        ++samples;
    }
    CloseHandle(process);
    return samples && out ? 0 : 4;
}
