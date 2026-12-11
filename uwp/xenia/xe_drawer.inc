// the 360 port's ImGui drawer (rex's ImGuiDrawer over D3D12ImmediateDrawer, from Xenia; BSD license, see LICENSE beside
// this file), ported to the launcher's D3D12 renderer for its "xenia" test, in place of ImGui's DX12 backend: Xenia's
// precompiled shaders (5.1), its root signature (texture table, sampler table, 2 constants), its four samplers in a
// heap, vertices and indices per draw list in upload pages mapped once and never unmapped, a fresh descriptor for each
// texture bind, and textures uploaded inside the frame's own command list. Included by uwp/launcher_uwp.cpp.

namespace xe_shaders {
#include "xenia/immediate_ps.h"
#include "xenia/immediate_vs.h"
}  // namespace xe_shaders

class XeDrawer {
public:
    static constexpr int kMaxFrames = 4;
    static constexpr uint64_t kPageSize = 2 << 20;  // the upload pool's pages, as rex's
    static constexpr UINT kDescriptorsPerFrame = 2048;

    enum Sampler { kNearestClamp, kLinearClamp, kNearestRepeat, kLinearRepeat, kSamplers };

    bool Init(ID3D12Device* dev, int frames, D3D12_HEAP_FLAGS no_zero) {
        dev_ = dev;
        frames_ = std::min(frames, kMaxFrames);
        no_zero_ = no_zero;

        D3D12_DESCRIPTOR_RANGE tex_range{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0};
        D3D12_DESCRIPTOR_RANGE smp_range{D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0, 0, 0};
        D3D12_ROOT_PARAMETER params[3] = {};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[0].DescriptorTable = {1, &tex_range};
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[1].DescriptorTable = {1, &smp_range};
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        params[2].Constants = {0, 0, 2};
        params[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
        D3D12_ROOT_SIGNATURE_DESC rs{3, params, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
        ComPtr<ID3DBlob> blob, err;
        if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) ||
            FAILED(dev_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&root_)))) {
            LOGE("launcher: xenia drawer: no root signature");
            return false;
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
        pd.pRootSignature = root_.Get();
        pd.VS = {xe_shaders::immediate_vs, sizeof(xe_shaders::immediate_vs)};
        pd.PS = {xe_shaders::immediate_ps, sizeof(xe_shaders::immediate_ps)};
        D3D12_RENDER_TARGET_BLEND_DESC& b = pd.BlendState.RenderTarget[0];
        b.BlendEnable = TRUE;
        b.SrcBlend = D3D12_BLEND_SRC_ALPHA;
        b.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
        b.BlendOp = D3D12_BLEND_OP_ADD;
        b.SrcBlendAlpha = D3D12_BLEND_ONE;
        b.DestBlendAlpha = D3D12_BLEND_ONE;
        b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        b.LogicOp = D3D12_LOGIC_OP_NOOP;
        b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        pd.SampleMask = UINT_MAX;
        pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        pd.RasterizerState.DepthClipEnable = TRUE;
        // ImDrawVert is rex's ImmediateVertex: position, uv, colour
        static_assert(sizeof(ImDrawVert) == 20 && offsetof(ImDrawVert, uv) == 8 && offsetof(ImDrawVert, col) == 16);
        D3D12_INPUT_ELEMENT_DESC in[3] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        };
        pd.InputLayout = {in, 3};
        pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        pd.NumRenderTargets = 1;
        pd.RTVFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
        pd.SampleDesc.Count = 1;
        if (FAILED(dev_->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso_triangle_)))) {
            LOGE("launcher: xenia drawer: no triangle pipeline");
            return false;
        }
        pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
        if (FAILED(dev_->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso_line_)))) {
            LOGE("launcher: xenia drawer: no line pipeline");
            return false;
        }

        D3D12_DESCRIPTOR_HEAP_DESC sh{D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, kSamplers, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
        if (FAILED(dev_->CreateDescriptorHeap(&sh, IID_PPV_ARGS(&samplers_)))) return false;
        UINT smp_inc = dev_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
        smp_inc_ = smp_inc;
        D3D12_SAMPLER_DESC sd{};
        sd.MaxAnisotropy = 1;
        auto make = [&](Sampler s, D3D12_FILTER f, D3D12_TEXTURE_ADDRESS_MODE a) {
            sd.Filter = f;
            sd.AddressU = sd.AddressV = sd.AddressW = a;
            D3D12_CPU_DESCRIPTOR_HANDLE h = samplers_->GetCPUDescriptorHandleForHeapStart();
            h.ptr += size_t(s) * smp_inc;
            dev_->CreateSampler(&sd, h);
        };
        make(kNearestClamp, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);
        make(kLinearClamp, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);
        make(kLinearRepeat, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
        make(kNearestRepeat, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP);

        D3D12_DESCRIPTOR_HEAP_DESC vh{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kDescriptorsPerFrame * UINT(frames_),
                                      D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
        if (FAILED(dev_->CreateDescriptorHeap(&vh, IID_PPV_ARGS(&views_)))) return false;
        view_inc_ = dev_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        LOGR("launcher: xenia drawer ready (shaders %zu + %zu bytes)", sizeof(xe_shaders::immediate_vs),
             sizeof(xe_shaders::immediate_ps));
        return true;
    }

    // an RGBA image into texture slot `slot` (made again over an older one), its upload recorded into the next frame;
    // its id is the slot + 1
    ImTextureID SetTexture(int slot, uint32_t w, uint32_t h, const uint8_t* rgba, Sampler sampler) {
        if (slot < 0 || slot >= kTextures || !w || !h) return ImTextureID(0);
        D3D12_HEAP_PROPERTIES dp{D3D12_HEAP_TYPE_DEFAULT};
        D3D12_RESOURCE_DESC td{};
        td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        td.Width = w;
        td.Height = h;
        td.DepthOrArraySize = 1;
        td.MipLevels = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        ComPtr<ID3D12Resource> tex, up;
        if (FAILED(dev_->CreateCommittedResource(&dp, no_zero_, &td, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                 IID_PPV_ARGS(&tex)))) {
            LOGE("launcher: xenia drawer: no %ux%u texture", w, h);
            return ImTextureID(0);
        }
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};
        UINT64 size = 0;
        dev_->GetCopyableFootprints(&td, 0, 1, 0, &fp, nullptr, nullptr, &size);
        void* p = nullptr;
        D3D12_RANGE none{0, 0};
        if (!UploadBuffer(size, up) || FAILED(up->Map(0, &none, &p))) {
            LOGE("launcher: xenia drawer: no upload buffer for a %ux%u texture", w, h);
            return ImTextureID(0);
        }
        uint8_t* dst = static_cast<uint8_t*>(p) + fp.Offset;
        for (uint32_t y = 0; y < h; y++) memcpy(dst + size_t(y) * fp.Footprint.RowPitch, rgba + size_t(y) * w * 4, size_t(w) * 4);
        up->Unmap(0, nullptr);
        // a texture bound in a frame still on the GPU is kept until that frame is done
        if (tex_[slot].res) retired_.push_back({tex_[slot].res, frame_serial_});
        tex_[slot] = {tex, sampler};
        pending_.push_back({tex, up});
        return ImTextureID(uintptr_t(slot + 1));
    }
    void DropTexture(int slot) {
        if (slot < 0 || slot >= kTextures || !tex_[slot].res) return;
        retired_.push_back({tex_[slot].res, frame_serial_});
        tex_[slot] = {};
    }
    bool HasTexture(int slot) const { return slot >= 0 && slot < kTextures && tex_[slot].res; }

    // frame `frame`'s draws into the bound render target, w x h; the caller has waited for that frame's last use
    void Render(ImDrawData* dd, ID3D12GraphicsCommandList* cl, uint32_t frame, uint32_t w, uint32_t h) {
        frame %= uint32_t(frames_);
        frame_serial_++;
        Begin(frame);
        if (!dd || dd->DisplaySize.x <= 0 || dd->DisplaySize.y <= 0) {
            UploadTextures(cl, frame);
            return;
        }
        UploadTextures(cl, frame);
        D3D12_VIEWPORT vp{0, 0, float(w), float(h), 0, 1};
        cl->RSSetViewports(1, &vp);
        cl->SetGraphicsRootSignature(root_.Get());
        float inv[2] = {1.0f / dd->DisplaySize.x, 1.0f / dd->DisplaySize.y};
        cl->SetGraphicsRoot32BitConstants(2, 2, inv, 0);
        D3D12_RECT cur_scissor{0, 0, 0, 0};
        D3D_PRIMITIVE_TOPOLOGY cur_topology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
        ID3D12Resource* cur_tex = nullptr;
        bool heaps_set = false;
        int cur_sampler = -1;
        float sx = float(w) / dd->DisplaySize.x, sy = float(h) / dd->DisplaySize.y;

        for (int n = 0; n < dd->CmdListsCount; n++) {
            const ImDrawList* list = dd->CmdLists[n];
            // the batch: this list's vertices and indices, each from the upload pages
            UINT vsize = UINT(list->VtxBuffer.Size * sizeof(ImDrawVert));
            UINT isize = UINT(list->IdxBuffer.Size * sizeof(ImDrawIdx));
            D3D12_GPU_VIRTUAL_ADDRESS va = 0, ia = 0;
            void* vp_ = Request(frame, vsize, sizeof(float), va);
            void* ip = vp_ ? Request(frame, isize, sizeof(uint16_t), ia) : nullptr;
            if (!vp_ || !ip) {
                if (fail_logs_++ < 8) LOGE("launcher: xenia drawer: no buffer for %d vertices", list->VtxBuffer.Size);
                continue;
            }
            memcpy(vp_, list->VtxBuffer.Data, vsize);
            memcpy(ip, list->IdxBuffer.Data, isize);
            D3D12_VERTEX_BUFFER_VIEW vbv{va, vsize, UINT(sizeof(ImDrawVert))};
            D3D12_INDEX_BUFFER_VIEW ibv{ia, isize, sizeof(ImDrawIdx) == 2 ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT};
            cl->IASetVertexBuffers(0, 1, &vbv);
            cl->IASetIndexBuffer(&ibv);

            for (const ImDrawCmd& c : list->CmdBuffer) {
                if (c.UserCallback) {
                    if (c.UserCallback != ImDrawCallback_ResetRenderState) c.UserCallback(list, &c);
                    continue;
                }
                // the scissor, in render target pixels as D3D11's 16.8 fixed point rounds them
                auto fix = [](float v) { return (int32_t(v * 256.0f + 0.5f) + 127) >> 8; };
                float x0 = std::clamp(c.ClipRect.x * sx, 0.0f, float(w)), y0 = std::clamp(c.ClipRect.y * sy, 0.0f, float(h));
                float x1 = std::clamp(c.ClipRect.z * sx, x0, float(w)), y1 = std::clamp(c.ClipRect.w * sy, y0, float(h));
                D3D12_RECT sc{fix(x0), fix(y0), fix(x1), fix(y1)};
                if (sc.right <= sc.left || sc.bottom <= sc.top) continue;
                if (memcmp(&sc, &cur_scissor, sizeof(sc))) {
                    cur_scissor = sc;
                    cl->RSSetScissorRects(1, &sc);
                }
                UploadTextures(cl, frame);
                int slot = int(uintptr_t(c.GetTexID())) - 1;
                ID3D12Resource* res = slot >= 0 && slot < kTextures ? tex_[slot].res.Get() : nullptr;
                if (!heaps_set) {
                    ID3D12DescriptorHeap* heaps[] = {views_.Get(), samplers_.Get()};
                    cl->SetDescriptorHeaps(2, heaps);
                    heaps_set = true;
                    cur_tex = reinterpret_cast<ID3D12Resource*>(~uintptr_t(0));
                }
                if (res != cur_tex) {
                    if (used_[frame] >= kDescriptorsPerFrame) {
                        if (fail_logs_++ < 8) LOGE("launcher: xenia drawer: out of descriptors");
                        continue;
                    }
                    cur_tex = res;
                    UINT idx = UINT(frame) * kDescriptorsPerFrame + used_[frame]++;
                    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
                    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
                    // no texture: a solid colour, every channel forced to 1
                    sv.Shader4ComponentMapping =
                        res ? D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING
                            : D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(
                                  D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1, D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1,
                                  D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1, D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1);
                    sv.Texture2D.MipLevels = 1;
                    D3D12_CPU_DESCRIPTOR_HANDLE ch = views_->GetCPUDescriptorHandleForHeapStart();
                    ch.ptr += size_t(idx) * view_inc_;
                    dev_->CreateShaderResourceView(res, &sv, ch);
                    D3D12_GPU_DESCRIPTOR_HANDLE gh = views_->GetGPUDescriptorHandleForHeapStart();
                    gh.ptr += uint64_t(idx) * view_inc_;
                    cl->SetGraphicsRootDescriptorTable(0, gh);
                }
                int sampler = res ? tex_[slot].sampler : kNearestClamp;
                if (sampler != cur_sampler) {
                    cur_sampler = sampler;
                    D3D12_GPU_DESCRIPTOR_HANDLE gh = samplers_->GetGPUDescriptorHandleForHeapStart();
                    gh.ptr += uint64_t(sampler) * smp_inc_;
                    cl->SetGraphicsRootDescriptorTable(1, gh);
                }
                if (cur_topology != D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST) {
                    cur_topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
                    cl->IASetPrimitiveTopology(cur_topology);
                    cl->SetPipelineState(pso_triangle_.Get());
                }
                cl->DrawIndexedInstanced(c.ElemCount, 1, c.IdxOffset, INT(c.VtxOffset), 0);
            }
        }
    }

    void Shutdown() {
        for (auto& t : tex_) t = {};
        retired_.clear();
        pending_.clear();
        for (auto& f : submitted_) f.clear();
        for (auto& f : pages_) f.clear();
        pso_triangle_.Reset();
        pso_line_.Reset();
        root_.Reset();
        samplers_.Reset();
        views_.Reset();
        dev_ = nullptr;
    }

private:
    static constexpr int kTextures = 3;  // the font atlas, the backdrop, the icon
    struct Tex {
        ComPtr<ID3D12Resource> res;
        int sampler = kLinearClamp;
    };
    struct Upload {
        ComPtr<ID3D12Resource> tex, buffer;
    };
    struct Page {
        ComPtr<ID3D12Resource> buffer;
        uint8_t* cpu = nullptr;
        D3D12_GPU_VIRTUAL_ADDRESS gpu = 0;
        uint64_t size = 0;
    };

    bool UploadBuffer(uint64_t size, ComPtr<ID3D12Resource>& out) {
        D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_UPLOAD};
        D3D12_RESOURCE_DESC bd{};
        bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bd.Width = size;
        bd.Height = bd.DepthOrArraySize = bd.MipLevels = 1;
        bd.SampleDesc.Count = 1;
        bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        return SUCCEEDED(dev_->CreateCommittedResource(&hp, no_zero_, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                       IID_PPV_ARGS(&out)));
    }

    // the frame's own resources free again: its descriptors, its pages, its finished uploads; retired textures once
    // every frame in flight has gone round
    void Begin(uint32_t frame) {
        used_[frame] = 0;
        page_[frame] = 0;
        offset_[frame] = 0;
        submitted_[frame].clear();
        retired_.erase(std::remove_if(retired_.begin(), retired_.end(),
                                      [&](const auto& r) { return r.second + uint64_t(frames_) < frame_serial_; }),
                       retired_.end());
    }

    // `size` bytes of frame `frame`'s upload pages, mapped once and never unmapped, as rex's D3D12UploadBufferPool
    void* Request(uint32_t frame, uint64_t size, uint64_t align, D3D12_GPU_VIRTUAL_ADDRESS& gpu) {
        if (!size) size = align;
        auto& pages = pages_[frame];
        for (;;) {
            if (page_[frame] < pages.size()) {
                Page& pg = pages[page_[frame]];
                uint64_t at = (offset_[frame] + align - 1) & ~(align - 1);
                if (at + size <= pg.size) {
                    offset_[frame] = at + size;
                    gpu = pg.gpu + at;
                    return pg.cpu + at;
                }
                page_[frame]++;
                offset_[frame] = 0;
                continue;
            }
            Page pg;
            pg.size = std::max(kPageSize, size);
            void* p = nullptr;
            D3D12_RANGE none{0, 0};
            if (!UploadBuffer(pg.size, pg.buffer) || FAILED(pg.buffer->Map(0, &none, &p))) return nullptr;
            pg.cpu = static_cast<uint8_t*>(p);
            pg.gpu = pg.buffer->GetGPUVirtualAddress();
            pages.push_back(std::move(pg));
        }
    }

    // every pending upload copied, then every texture turned readable at once, in the frame's own command list
    void UploadTextures(ID3D12GraphicsCommandList* cl, uint32_t frame) {
        if (pending_.empty()) return;
        std::vector<D3D12_RESOURCE_BARRIER> barriers;
        for (const Upload& u : pending_) {
            D3D12_RESOURCE_DESC td = u.tex->GetDesc();
            D3D12_TEXTURE_COPY_LOCATION src{u.buffer.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT};
            dev_->GetCopyableFootprints(&td, 0, 1, 0, &src.PlacedFootprint, nullptr, nullptr, nullptr);
            D3D12_TEXTURE_COPY_LOCATION dst{u.tex.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};
            dst.SubresourceIndex = 0;
            cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
            D3D12_RESOURCE_BARRIER b{};
            b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            b.Transition.pResource = u.tex.Get();
            b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            b.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            b.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
            barriers.push_back(b);
            submitted_[frame].push_back(u);
        }
        pending_.clear();
        cl->ResourceBarrier(UINT(barriers.size()), barriers.data());
    }

    ID3D12Device* dev_ = nullptr;
    int frames_ = 3;
    D3D12_HEAP_FLAGS no_zero_ = D3D12_HEAP_FLAG_NONE;
    ComPtr<ID3D12RootSignature> root_;
    ComPtr<ID3D12PipelineState> pso_triangle_, pso_line_;
    ComPtr<ID3D12DescriptorHeap> samplers_, views_;
    UINT smp_inc_ = 0, view_inc_ = 0;
    Tex tex_[kTextures];
    std::vector<std::pair<ComPtr<ID3D12Resource>, uint64_t>> retired_;
    std::vector<Upload> pending_;
    std::vector<Upload> submitted_[kMaxFrames];
    std::vector<Page> pages_[kMaxFrames];
    size_t page_[kMaxFrames] = {};
    uint64_t offset_[kMaxFrames] = {};
    UINT used_[kMaxFrames] = {};
    uint64_t frame_serial_ = 0;
    int fail_logs_ = 0;
};
