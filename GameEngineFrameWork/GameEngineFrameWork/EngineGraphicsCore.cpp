#include "EngineGraphicsCore.h"
#include "RenderTexture.h"
EngineGraphicsCore::EngineGraphicsCore()
	:m_clientWidth(1270), m_clientHeight(720), m_currentBackBuffer(0),
	m_currentFence(0), m_fenceEvent(nullptr)
{
}

EngineGraphicsCore::~EngineGraphicsCore()
{
	ShutDown();
}

bool EngineGraphicsCore::Initialize(HWND hWnd, int width, int height)
{
	m_clientWidth = width;
	m_clientHeight = height;

	UINT dxgiFactoryFlag = 0;

#if defined(_DEBUG)
	{
		ComPtr<ID3D12Debug> debugController;
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
		{
			debugController->EnableDebugLayer();
			dxgiFactoryFlag |= DXGI_CREATE_FACTORY_DEBUG;
		}
	}
#endif

	//Factory 생성
	if (FAILED(CreateDXGIFactory2(dxgiFactoryFlag, IID_PPV_ARGS(&m_factory)))) return false;
	
	//GPU 어댑터 선택 및 Device 생성
	ComPtr<IDXGIAdapter1> hardwareAdapter;
	for (UINT idx = 0; SUCCEEDED(m_factory->EnumAdapterByGpuPreference(idx, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&hardwareAdapter))); idx++)
	{
		DXGI_ADAPTER_DESC1 desc;
		hardwareAdapter->GetDesc1(&desc);

		if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;

		if (SUCCEEDED(D3D12CreateDevice(hardwareAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)))) break;

	}

	//어댑터 탐색 실패 시 기본 디바이스 생성
	if (m_device == nullptr)
	{
		if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)))) return false;
	}

	//Fence 및 이벤트 동기화 객체 생성
	if (FAILED(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)))) return false;
	
	m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	if (m_fenceEvent == nullptr) return false;

	//서술자 크기 캐싱
	m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	m_dsvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
	m_cbvSrvUavDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	//queue, allocator, list 생성
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	if (FAILED(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_cmdQueue))))
		return false;
	if (FAILED(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_cmdAllocator))))
		return false;
	if (FAILED(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_cmdAllocator.Get(), nullptr, IID_PPV_ARGS(&m_cmdList))))
		return false;

	m_cmdList->Close();

	//SwapChain 생성
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = m_clientWidth;
	swapChainDesc.Height = m_clientHeight;
	swapChainDesc.Format = m_backBufferFormat;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = SwapChainBufferCount;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;

	ComPtr<IDXGISwapChain1> swapChain;

	if (FAILED(m_factory->CreateSwapChainForHwnd(m_cmdQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain)))
		return false;

	if (FAILED(swapChain.As(&m_swapChain))) return false;

	//DescriptorHeap 생성
	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
	rtvHeapDesc.NumDescriptors = SwapChainBufferCount;
	rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	if (FAILED(m_device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_rtvHeap))))
		return false;

	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
	dsvHeapDesc.NumDescriptors = 1;
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	if (FAILED(m_device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&m_dsvHeap))))
		return false;

	D3D12_DESCRIPTOR_HEAP_DESC desc = {};
	desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	desc.NumDescriptors = ImGuiSrvHeapCapacity; 
	desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	if(FAILED(m_device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_imguiSrvHeap)))) return false;

	if (EnsureFrameCBCapacity(InitialCameraCapacity) == false) return false;
	if (BuildRootSignature() == false) return false;
	if (BuildPipelineState() == false) return false;

	OnResize();
	return true;
}

void EngineGraphicsCore::ShutDown()
{
	if (m_device == nullptr) return;
	
	if (m_cmdQueue && m_fence)
	{
		FlushCommandQueue();
	}

	if (m_frameCB && m_frameCBMapped)
	{
		m_frameCB->Unmap(0, nullptr);
		m_frameCBMapped = nullptr;
	}
	m_frameCB.Reset();
	m_frameCBGroupAddress = 0;
	m_frameCBCapacity = 0;

	for (int i = 0; i < SwapChainBufferCount; i++)
	{
		m_swapChainBuffer[i].Reset();
	}
	m_depthStencilBuffer.Reset();
	
	m_rtvHeap.Reset();
	m_dsvHeap.Reset();
	m_swapChain.Reset();

	m_fence.Reset();
	if (m_fenceEvent)
	{
		CloseHandle(m_fenceEvent);
		m_fenceEvent = nullptr;
	}

	m_pso.Reset();
	m_wireframePso.Reset();
	m_psUnlitBlob.Reset();
	m_rootSignature.Reset();
	m_vsBlob.Reset();
	m_psBlob.Reset();

	m_device.Reset();
	m_factory.Reset();
}

void EngineGraphicsCore::OnResize()
{
	if (m_device == nullptr || m_swapChain == nullptr || m_cmdAllocator == nullptr)  return;

	FlushCommandQueue();

	m_cmdList->Reset(m_cmdAllocator.Get(), nullptr);

	for (int i = 0; i < SwapChainBufferCount; i++)
	{
		m_swapChainBuffer[i].Reset();
	}
	m_depthStencilBuffer.Reset();

	m_swapChain->ResizeBuffers(SwapChainBufferCount, m_clientWidth, m_clientHeight, m_backBufferFormat, DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH);

	m_currentBackBuffer = 0;

	// 3. RTV 생성
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHeapHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart());
	for (UINT i = 0; i < SwapChainBufferCount; ++i)
	{
		m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_swapChainBuffer[i]));
		m_device->CreateRenderTargetView(m_swapChainBuffer[i].Get(), nullptr, rtvHeapHandle);
		rtvHeapHandle.ptr += m_rtvDescriptorSize;
	}

	// 4. Depth-Stencil Buffer 및 DSV 생성
	D3D12_RESOURCE_DESC depthStencilDesc = {};
	depthStencilDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	depthStencilDesc.Alignment = 0;
	depthStencilDesc.Width = m_clientWidth;
	depthStencilDesc.Height = m_clientHeight;
	depthStencilDesc.DepthOrArraySize = 1;
	depthStencilDesc.MipLevels = 1;
	depthStencilDesc.Format = m_depthStencilFormat;
	depthStencilDesc.SampleDesc.Count = 1;
	depthStencilDesc.SampleDesc.Quality = 0;
	depthStencilDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	depthStencilDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_CLEAR_VALUE optClear = {};
	optClear.Format = m_depthStencilFormat;
	optClear.DepthStencil.Depth = 1.0f;
	optClear.DepthStencil.Stencil = 0;

	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

	m_device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &depthStencilDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &optClear, IID_PPV_ARGS(&m_depthStencilBuffer));

	m_device->CreateDepthStencilView(m_depthStencilBuffer.Get(), nullptr, 
		m_dsvHeap->GetCPUDescriptorHandleForHeapStart());

	// 5. Command List 닫기 및 실행
	m_cmdList->Close();
	ID3D12CommandList* cmdsWith[] = { m_cmdList.Get() };
	m_cmdQueue->ExecuteCommandLists(_countof(cmdsWith), cmdsWith);

	// 실행 완료 대기
	FlushCommandQueue();

	// 6. Viewport 및 Scissor Rect 업데이트
	m_screenViewport.TopLeftX = 0.0f;
	m_screenViewport.TopLeftY = 0.0f;
	m_screenViewport.Width = static_cast<float>(m_clientWidth);
	m_screenViewport.Height = static_cast<float>(m_clientHeight);
	m_screenViewport.MinDepth = 0.0f;
	m_screenViewport.MaxDepth = 1.0f;

	m_scissorRect = { 0, 0, static_cast<LONG>(m_clientWidth), static_cast<LONG>(m_clientHeight) };
}

void EngineGraphicsCore::Resize(int width, int height)
{
	if (width <= 0 || height <= 0) return;

	m_clientWidth = width;
	m_clientHeight = height;
	OnResize();
}

void EngineGraphicsCore::FlushCommandQueue()
{
	m_currentFence++;

	if(FAILED(m_cmdQueue->Signal(m_fence.Get(), m_currentFence))) return;

	if (m_fence->GetCompletedValue() < m_currentFence)
	{
		m_fence->SetEventOnCompletion(m_currentFence, m_fenceEvent);
		WaitForSingleObject(m_fenceEvent, INFINITE);
		
	}
}

/// <summary>
/// 이전 프레임 GPU 작업을 기다린 뒤 커맨드 리스트를 리셋하고, 백버퍼를 RT 상태로 바꿔 바인딩한다.
/// 어떤 카메라도 덮지 않는 영역에 이전 프레임 잔상이 남지 않도록 화면 전체를 검정 / 깊이 1로 한 번 지운다.
/// 카메라별 설정은 BeginCamera에서 한다
/// </summary>
void EngineGraphicsCore::BeginFrame(UINT cameraCount)
{

	FlushCommandQueue();
	EnsureFrameCBCapacity(cameraCount);

	m_cmdAllocator->Reset();
	m_cmdList->Reset(m_cmdAllocator.Get(), nullptr);

	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = m_swapChainBuffer[m_currentBackBuffer].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	m_cmdList->ResourceBarrier(1, &barrier);


	BindBackBuffer();

	const float black[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	m_cmdList->ClearRenderTargetView(m_currentRtv, black, 0, nullptr);
	m_cmdList->ClearDepthStencilView(m_currentDsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, nullptr);

	m_currentFrameCBAddress = m_frameCBGroupAddress;
	BindDefaultPipeline();
	SetViewport(m_screenViewport);

}

/// <summary>
/// cameraIndex번 프레임 상수버퍼 칸에 이 카메라의 View / Projection을 쓰고 현재 칸으로 바인딩한다
/// 고정된 최대치 대신 현재 확보된 칸 수(m_frameCBCapacity)로 범위를 검사한다
/// 커맨드 리스트는 나중에 실행되므로 카메라마다 다른 칸을 써야 서로 덮어쓰지 않는다
/// 이어서 viewportRect(0~1 비율)로 뷰포트를 계산해 설정하고, 그 영역만 ClearFlags에 따라 지운다
/// </summary>
/// <param name="camera">그릴 카메라</param>
/// <param name="cameraIndex">프레임 상수버퍼 칸 번호 (0부터 시작)</param>
bool EngineGraphicsCore::BeginCamera(const Camera& camera, UINT cameraIndex)
{
	if (cameraIndex >= m_frameCBCapacity || m_frameCBMapped == nullptr) return false;

	FrameConstant fc = {};
	fc.view = XMMatrixTranspose(camera.GetViewMatrix());
	fc.projection = XMMatrixTranspose(camera.GetProjectionMatrix());
	memcpy(m_frameCBMapped + cameraIndex * FrameCBStride, &fc, sizeof(FrameConstant));
	m_currentFrameCBAddress = m_frameCBGroupAddress + cameraIndex * FrameCBStride;

	float targetWidth = static_cast<float>(m_clientWidth);
	float targetHeight = static_cast<float>(m_clientHeight);

	RenderTexture* target = camera.GetTargetTexture();
	if (target != nullptr && target->IsValid())
	{
		target->BeginRender(m_cmdList.Get());
		m_currentRtv = target->GetRtv();
		m_currentDsv = target->GetDsv();
		m_cmdList->OMSetRenderTargets(1, &m_currentRtv, TRUE, &m_currentDsv);
		targetWidth = static_cast<float>(target->GetWidth());
		targetHeight = static_cast<float>(target->GetHeight());
	}
	else
	{
		BindBackBuffer();
	}

	BindDefaultPipeline();

	const XMFLOAT4 rect = camera.GetViewportRect();
	D3D12_VIEWPORT vp = {};
	vp.TopLeftX = rect.x * targetWidth;
	vp.TopLeftY = rect.y * targetHeight;
	vp.Width = rect.z * targetWidth;
	vp.Height = rect.w * targetHeight;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	SetViewport(vp);

	Clear(camera.GetClearFlags(), camera.GetBackgroundColor(), ToRect(vp));

	return true;
}

/// <summary>
/// RenderTexture에 그린 카메라면 텍스처를 SRV 상태로 돌리고 (ImGui가 읽을 수 있게) 백버퍼를 다시 바인딩
/// 백버퍼에 그린 카메라는 할 일이 없음
/// </summary>
void EngineGraphicsCore::EndCamera(const Camera& camera)
{
	RenderTexture* target = camera.GetTargetTexture();
	if (target == nullptr || target->IsValid() == false) return;

	target->EndRender(m_cmdList.Get());
	BindBackBuffer();
}

/// <summary>
/// 루트 시그니처와 PSO를 설정하고 프레임 상수버퍼를 b0 슬롯에 연결한다.
/// </summary>
void EngineGraphicsCore::BindDefaultPipeline()
{
	m_cmdList->SetGraphicsRootSignature(m_rootSignature.Get());
	m_cmdList->SetPipelineState(m_pso.Get());
	m_cmdList->SetGraphicsRootConstantBufferView(RootParam_FrameCB, m_currentFrameCBAddress);
}

/// <summary>
/// 루트 시그니처와 프레임 상수버퍼는 기본과 같고 PSO만 와이어프레임으로 바꾼다.
/// </summary>
void EngineGraphicsCore::BindWireframePipeline()
{
	m_cmdList->SetGraphicsRootSignature(m_rootSignature.Get());
	m_cmdList->SetPipelineState(m_wireframePso.Get());
	m_cmdList->SetGraphicsRootConstantBufferView(RootParam_FrameCB, m_currentFrameCBAddress);
}

/// <summary>
/// ImGui SRV 힙의 다음 빈 칸 핸들(CPU/GPU)을 내준다. 0번 칸은 ImGui 폰트가 쓰므로 1번부터 사용
/// 반납된 칸(free list)을 먼저 재사용하고, 없으면 아직 쓰지 않은 다음 칸을 내준다
/// 힙 전체(ImGuiSrvHeapCapacity)를 다 쓰고 있으면 false
/// </summary>
/// <param name="outCpu">할당된 칸의 CPU 핸들을 받을 변수</param>
/// <param name="outGpu">할당된 칸의 GPU 핸들을 받을 변수</param>
bool EngineGraphicsCore::AllocateImGuiSrv(D3D12_CPU_DESCRIPTOR_HANDLE& outCpu, D3D12_GPU_DESCRIPTOR_HANDLE& outGpu)
{
	if (m_imguiSrvHeap == nullptr) return false;

	UINT index = 0;
	if (m_freeImGuiSrvIndices.empty() == false)
	{
		index = m_freeImGuiSrvIndices.back();
		m_freeImGuiSrvIndices.pop_back();
	}
	else
	{
		if (m_nextImGuiSrvIndex >= ImGuiSrvHeapCapacity) return false;
		index = m_nextImGuiSrvIndex++;
	}
 
	outCpu = m_imguiSrvHeap->GetCPUDescriptorHandleForHeapStart();
	outGpu = m_imguiSrvHeap->GetGPUDescriptorHandleForHeapStart();
	outCpu.ptr += static_cast<SIZE_T>(index) * m_cbvSrvUavDescriptorSize;
	outGpu.ptr += static_cast<UINT64>(index) * m_cbvSrvUavDescriptorSize;

	return true;
}

/// <summary>
/// GPU 핸들과 힙 시작 주소의 차이로 칸 번호를 구해 free list에 넣는다
/// 폰트용 0번 칸이나 아직 내준 적 없는 칸이면 무시한다
/// </summary>
/// <param name="gpu">반납할 칸의 GPU 핸들 (AllocateImGuiSrv의 outGpu로 받은 값)</param>
void EngineGraphicsCore::FreeImGuiSrv(D3D12_GPU_DESCRIPTOR_HANDLE gpu)
{
	if (m_imguiSrvHeap == nullptr) return;

	const UINT64 heapStart = m_imguiSrvHeap->GetGPUDescriptorHandleForHeapStart().ptr;
	if (gpu.ptr <= heapStart) return;

	const UINT64 index = (gpu.ptr - heapStart) / m_cbvSrvUavDescriptorSize;
	if (index == 0 || index >= m_nextImGuiSrvIndex) return;

	m_freeImGuiSrvIndices.push_back(static_cast<UINT>(index));
}



void EngineGraphicsCore::Clear(Camera::ClearFlags flag, const XMFLOAT4& color, const D3D12_RECT& rect, float depth, UINT8 stencil)
{
	auto rtv = m_currentRtv;
	auto dsv = m_currentDsv;
	const float c[] = { color.x, color.y, color.z, color.w };

	if (flag == Camera::ClearFlags::SolidColor)
	{
		m_cmdList->ClearRenderTargetView(rtv, c, 1, &rect);
		m_cmdList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, depth, stencil, 1, &rect);
	}
	else if (flag == Camera::ClearFlags::DepthOnly)
	{
		m_cmdList->ClearDepthStencilView(dsv,
			D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, depth, stencil, 0, nullptr);
	}

}

void EngineGraphicsCore::SetViewport(const D3D12_VIEWPORT& viewport)
{
	m_cmdList->RSSetViewports(1, &viewport);
	D3D12_RECT scissor = {
		(LONG)viewport.TopLeftX,
		(LONG)viewport.TopLeftY,
		(LONG)(viewport.TopLeftX + viewport.Width),
		(LONG)(viewport.TopLeftY + viewport.Height)
	};

	m_cmdList->RSSetScissorRects(1, &scissor);
}

void EngineGraphicsCore::EndFrame()
{
	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = m_swapChainBuffer[m_currentBackBuffer].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	m_cmdList->ResourceBarrier(1, &barrier);

	m_cmdList->Close();
	ID3D12CommandList* lists[] = { m_cmdList.Get() };
	m_cmdQueue->ExecuteCommandLists(1, lists);

	m_swapChain->Present(1, 0);
	m_currentBackBuffer = static_cast<int>(m_swapChain->GetCurrentBackBufferIndex());
}

D3D12_CPU_DESCRIPTOR_HANDLE EngineGraphicsCore::CurrentBackBufferView() const
{
	D3D12_CPU_DESCRIPTOR_HANDLE handle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>(m_currentBackBuffer) * m_rtvDescriptorSize;
	return handle;
}

D3D12_CPU_DESCRIPTOR_HANDLE EngineGraphicsCore::DepthStencilView() const
{
	return m_dsvHeap->GetCPUDescriptorHandleForHeapStart();
}

void EngineGraphicsCore::BindBackBuffer()
{
	m_currentRtv = CurrentBackBufferView();
	m_currentDsv = DepthStencilView();
	m_cmdList->OMSetRenderTargets(1, &m_currentRtv, TRUE, &m_currentDsv);
}

D3D12_RECT EngineGraphicsCore::ToRect(const D3D12_VIEWPORT& viewport)
{
	D3D12_RECT rect = {
		(LONG)viewport.TopLeftX,
		(LONG)viewport.TopLeftY,
		(LONG)(viewport.TopLeftX + viewport.Width),
		(LONG)(viewport.TopLeftY + viewport.Height)
	};
	return rect;
}

bool EngineGraphicsCore::EnsureFrameCBCapacity(UINT count)
{
	if (m_frameCB && count <= m_frameCBCapacity) return true;

	UINT newCapacity = InitialCameraCapacity;
	while (newCapacity < count)
	{
		newCapacity *= 2;
	}

	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = static_cast<UINT64>(newCapacity) * FrameCBStride;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	ComPtr<ID3D12Resource> newBuffer;
	if (FAILED(m_device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&newBuffer)))) return false;

	BYTE* newMapped = nullptr;
	D3D12_RANGE readRange = { 0,0 }; //CPU는 쓰기만 한다
	if (FAILED(newBuffer->Map(0, &readRange, reinterpret_cast<void**>(&newMapped)))) return false;

	if (m_frameCB && m_frameCBMapped)
	{
		m_frameCB->Unmap(0, nullptr);
	}

	m_frameCB = newBuffer;
	m_frameCBMapped = newMapped;
	m_frameCBCapacity = newCapacity;
	m_frameCBGroupAddress = m_frameCB->GetGPUVirtualAddress();
	m_currentFrameCBAddress = m_frameCBGroupAddress;

	return true;
}

/// <summary>
/// b0(프레임 상수, VS 전용)과 b1(오브젝트 상수, VS / PS 공용)을 루트 CBV로 갖는 루트 시그니처를 만든다
/// </summary>
bool EngineGraphicsCore::BuildRootSignature()
{
	D3D12_ROOT_PARAMETER params[2] = {};
	// b0: 프레임 상수 (view / projection) - VS에서만 사용
	params[RootParam_FrameCB].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	params[RootParam_FrameCB].Descriptor.ShaderRegister = 0;
	params[RootParam_FrameCB].Descriptor.RegisterSpace = 0;
	params[RootParam_FrameCB].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	// b1: 오브젝트 상수 (world / color) - VS, PS 모두 사용
	params[RootParam_ObjectCB].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	params[RootParam_ObjectCB].Descriptor.ShaderRegister = 1;
	params[RootParam_ObjectCB].Descriptor.RegisterSpace = 0;
	params[RootParam_ObjectCB].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	D3D12_ROOT_SIGNATURE_DESC desc = {};
	desc.NumParameters = _countof(params);
	desc.pParameters = params;
	desc.NumStaticSamplers = 0;
	desc.pStaticSamplers = nullptr;
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	ComPtr<ID3DBlob> serialized, error;
	HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &error);
	if (FAILED(hr)) return false;

	hr = m_device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature));

	return SUCCEEDED(hr);
}

bool EngineGraphicsCore::CompileShader(const wchar_t* file, const char* entry, const char* target, ComPtr<ID3DBlob>& outBlob)
{
	ComPtr<ID3DBlob> error;

	HRESULT hr = D3DCompileFromFile(file, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, entry, target, 0, 0, &outBlob, &error);

	// 컴파일 에러 메시지를 VS 출력 창에 남긴다. (파일을 못 찾은 경우 error는 비어 있다)
	if (error)
		OutputDebugStringA(static_cast<const char*>(error->GetBufferPointer()));
	else if (FAILED(hr))
		OutputDebugStringW(L"[Shader] Failed to open shader file (check working directory)\n");

	return SUCCEEDED(hr);
}

bool EngineGraphicsCore::BuildPipelineState()
{
	if (CompileShader(L"Shader\\Basic.hlsl", "VSMain", "vs_5_1", m_vsBlob) == false) return false;
	if (CompileShader(L"Shader\\Basic.hlsl", "PSMain", "ps_5_1", m_psBlob) == false) return false;

	D3D12_INPUT_ELEMENT_DESC inputLayout [] =
	{
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},

		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	D3D12_GRAPHICS_PIPELINE_STATE_DESC pso = {};
	pso.pRootSignature = m_rootSignature.Get();
	pso.VS = { m_vsBlob->GetBufferPointer(), m_vsBlob->GetBufferSize() };
	pso.PS = { m_psBlob->GetBufferPointer(), m_psBlob->GetBufferSize() };
	pso.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	pso.SampleMask = UINT_MAX;
	pso.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	pso.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
	pso.RasterizerState.DepthClipEnable = TRUE;
	pso.DepthStencilState.DepthEnable = TRUE;
	pso.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
	pso.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
	pso.InputLayout = { inputLayout, _countof(inputLayout) };
	pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	pso.NumRenderTargets = 1;
	pso.RTVFormats[0] = m_backBufferFormat;
	pso.DSVFormat = m_depthStencilFormat;
	pso.SampleDesc.Count = 1;

	if (FAILED(m_device->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&m_pso)))) return false;

	// 와이어프레임: 같은 입력 / VS에 조명 없는 PS, 면과 겹쳐도 보이도록 깊이를 살짝 당기고 깊이 쓰기는 끈다.
	if (CompileShader(L"Shader\\Basic.hlsl", "PSUnlit", "ps_5_1", m_psUnlitBlob) == false) return false;

	D3D12_GRAPHICS_PIPELINE_STATE_DESC wire = pso;
	wire.PS = { m_psUnlitBlob->GetBufferPointer(), m_psUnlitBlob->GetBufferSize() };
	wire.RasterizerState.FillMode = D3D12_FILL_MODE_WIREFRAME;
	wire.RasterizerState.DepthBias = -1000;
	wire.RasterizerState.SlopeScaledDepthBias = -1.0f;
	wire.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	wire.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;

	return SUCCEEDED(m_device->CreateGraphicsPipelineState(&wire, IID_PPV_ARGS(&m_wireframePso)));
}
