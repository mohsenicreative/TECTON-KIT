// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

// Standalone inventory only. Requires Windows SDK 26100 headers.
#include <cstdio>
#include <d3d12.h>
#include <windows.h>
#include <wrl/client.h>

int main() {
    Microsoft::WRL::ComPtr<ID3D12Device> device;
    const auto hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device));
    if (FAILED(hr)) {
        std::printf("D3D12 default adapter unavailable (0x%08lx)\n",
                    static_cast<unsigned long>(hr));
        return 1;
    }
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1,
                                        D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_11_1,
                                        D3D_FEATURE_LEVEL_11_0};
    D3D12_FEATURE_DATA_FEATURE_LEVELS data{5, levels, D3D_FEATURE_LEVEL_11_0};
    if (FAILED(device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &data, sizeof(data))))
        return 2;
    std::printf("D3D12 default adapter feature level 0x%x\n",
                static_cast<unsigned>(data.MaxSupportedFeatureLevel));
    for (int version = D3D_SHADER_MODEL_6_7; version >= D3D_SHADER_MODEL_6_0; --version) {
        D3D12_FEATURE_DATA_SHADER_MODEL model{static_cast<D3D_SHADER_MODEL>(version)};
        if (SUCCEEDED(
                device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &model, sizeof(model)))) {
            std::printf("Shader model (probe capped at 6.7) 0x%x\n",
                        static_cast<unsigned>(model.HighestShaderModel));
            return 0;
        }
    }
    return 3;
}
