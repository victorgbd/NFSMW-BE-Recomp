// included by the copy of ImGui's DX12 backend that uwp/uwp.cmake makes. Its buffers are written whole as soon as they
// are made: the Xbox One's GPU drew nothing from upload memory the CPU had first written less than half a second before
// (the launcher's frames black at its start and each time ImGui's vertices reached further than ever)
static bool ImGui_UwpTouch(ID3D12Resource* r) {
    void* p = nullptr;
    D3D12_RANGE none = {0, 0};
    if (r->Map(0, &none, &p) >= 0) {
        memset(p, 0, (size_t)r->GetDesc().Width);
        r->Unmap(0, nullptr);
    }
    return true;
}

// the launcher's D3D12 tests (LocalState\launcher_d3d12 saying "mapped"): the buffers kept mapped from their first frame,
// as the game's backend keeps its upload ring
bool g_imgui_uwp_keep_mapped = false;

// "sampler": the root signature's sampler from a sampler heap, as the 360 port's drawer and the game's backend take
// theirs, in place of ImGui's static sampler (made with the device objects, so set before the first frame)
bool g_imgui_uwp_heap_sampler = false;

// "sm51": the shaders compiled for shader model 5.1, as the 360 port's drawer has its bytecode; "o3": at optimization
// level 3, as fxc builds that bytecode (ImGui passes 0, level 1)
bool g_imgui_uwp_sm51 = false, g_imgui_uwp_o3 = false;
static ID3D12DescriptorHeap* g_imgui_uwp_smp_heap = nullptr;
static void ImGui_UwpBindSampler(ID3D12GraphicsCommandList* ctx, ID3D12Device* dev, ID3D12DescriptorHeap* srv) {
    if (!g_imgui_uwp_heap_sampler) return;
    if (!g_imgui_uwp_smp_heap) {
        D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
        if (dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_imgui_uwp_smp_heap)) < 0) return;
        D3D12_SAMPLER_DESC sd = {};  // the static sampler's values
        sd.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        sd.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        dev->CreateSampler(&sd, g_imgui_uwp_smp_heap->GetCPUDescriptorHandleForHeapStart());
    }
    ID3D12DescriptorHeap* heaps[] = {srv, g_imgui_uwp_smp_heap};
    ctx->SetDescriptorHeaps(2, heaps);
    ctx->SetGraphicsRootDescriptorTable(2, g_imgui_uwp_smp_heap->GetGPUDescriptorHandleForHeapStart());
}
void ImGui_UwpReleaseSampler() {
    if (g_imgui_uwp_smp_heap) g_imgui_uwp_smp_heap->Release();
    g_imgui_uwp_smp_heap = nullptr;
}
