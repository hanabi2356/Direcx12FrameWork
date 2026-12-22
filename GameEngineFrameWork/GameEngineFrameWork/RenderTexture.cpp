#include "RenderTexture.h"
#include "EngineGraphicsCore.h"

/// <summary>
/// 남아 있는 리소스 해제
/// </summary>
RenderTexture::~RenderTexture()
{
    Release();
}

/// <summary>
/// 힙과 SRV 칸은 처음 한 번만 확보하고(크기가 바뀌어도 그대로 재사용), 텍스처는 매번 새로 만든다
/// 힙이나 SRV 칸 확보에 실패하면 Release로 되돌려, 나중에 다시 Create할 수 있게 한다
/// </summary>
/// <param name="width">텍스처 가로 크기(픽셀)</param>
/// <param name="height">텍스처 세로 크기(픽셀)</param> 
bool RenderTexture::Create(UINT width, UINT height)
{
    EngineGraphicsCore* graphics = EngineGraphicsCore::GetInstance();
    ID3D12Device* device = graphics->GetDevice();
    if (device == nullptr || width == 0 || height == 0)return false;

    if (m_rtvHeap == nullptr)
    {
        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.NumDescriptors = 1;
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        if(FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_rtvHeap)))) return false;

        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_dsvHeap))) ||
            graphics->AllocateImGuiSrv(m_srvCpu, m_srvGpu) == false)
        {
            Release();
            return false;
        }
        
    }

    m_width = width;
    m_height = height;
    return CreateResources();
}

/// <summary>
/// 같은 크기면 아무것도 하지 않는다. 다르면 이전 프레임 명령이 옛 텍스처를 다 쓸 때까지 기다린 뒤 교체한다
/// </summary>
bool RenderTexture::Resize(UINT width, UINT height)
{
    if (width == 0 || height == 0) return false;
    if (m_rtvHeap == nullptr) return Create(width, height);
    if (IsValid() && width == m_width && height == m_height) return false;

    EngineGraphicsCore::GetInstance()->FlushCommandQueue();
    ReleaseResources();

    m_width = width;
    m_height = height;

    return CreateResources();
}

/// <summary>
/// 텍스처와 힙을 해제, 가지고 있던 ImGui SRV 칸을 반납한다
/// 핸들을 0으로 비워 두 번 반납하지 않게 하고, 칸이 없으면 싱글톤에 접근하지 않는다
/// (DestroyManager 이후 소멸자에서 불려도 EngineGraphicsCore가 다시 만들어지지 않는다)
/// </summary>
void RenderTexture::Release()
{
    ReleaseResources();
    m_rtvHeap.Reset();
    m_dsvHeap.Reset();

    if (m_srvGpu.ptr != 0)
    {
        EngineGraphicsCore::GetInstance()->FreeImGuiSrv(m_srvGpu);
        m_srvCpu = {};
        m_srvGpu = {};
    }
}


/// <summary>
/// SRV 상태 -> RT 상태로 변경
/// </summary>
void RenderTexture::BeginRender(ID3D12GraphicsCommandList* cmdList)
{
    Transition(cmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
}

/// <summary>
/// RT 상태 -> SRV 상태로 변경
/// </summary>
void RenderTexture::EndRender(ID3D12GraphicsCommandList* cmdList)
{
    Transition(cmdList, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

/// <summary>
/// 백버퍼 / 깊이 버퍼와 같은 포맷으로 색(SRV 상태로 시작)과 깊이(DEPTH_WRITE) 텍스처를 만들고
/// RTV / DSV / ImGui용 SRV를 기록한다. 포맷을 맞춰야 기존 PSO로 그대로 그릴 수 있다
/// </summary>
bool RenderTexture::CreateResources()
{
    EngineGraphicsCore* graphics = EngineGraphicsCore::GetInstance();
    ID3D12Device* device = graphics->GetDevice();
    const DXGI_FORMAT colorFormat = graphics->GetBackBufferFormat();
    const DXGI_FORMAT depthFormat = graphics->GetDepthStencilFormat();

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = m_width;
    desc.Height = m_height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = colorFormat;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    if(FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&m_color)))) return false;

    desc.Format = depthFormat;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    D3D12_CLEAR_VALUE depthClear = {};
    depthClear.Format = depthFormat;
    depthClear.DepthStencil.Depth = 1.0f;
    depthClear.DepthStencil.Stencil = 0;

    if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClear, IID_PPV_ARGS(&m_depth))))
    {
        m_color.Reset();
        return false;
    }

    device->CreateRenderTargetView(m_color.Get(), nullptr, m_rtvHeap->GetCPUDescriptorHandleForHeapStart());
    device->CreateDepthStencilView(m_depth.Get(), nullptr, m_dsvHeap->GetCPUDescriptorHandleForHeapStart());

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = colorFormat;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(m_color.Get(), &srvDesc, m_srvCpu);

    return true;
}

/// <summary>
/// 색 / 깊이 텍스쳐만 놓는다 (힙과 SRV 칸은 유지)
/// </summary>
void RenderTexture::ReleaseResources()
{
    m_color.Reset();
    m_depth.Reset();
}

/// <summary>
/// 색 텍스처 전체에 상태 전환 barrier를 건다
/// </summary>
/// <param name="cmdList"></param>
/// <param name="before"></param>
/// <param name="after"></param>
void RenderTexture::Transition(ID3D12GraphicsCommandList* cmdList, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = m_color.Get();
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    cmdList->ResourceBarrier(1, &barrier);
}
