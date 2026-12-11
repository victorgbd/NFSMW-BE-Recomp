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
