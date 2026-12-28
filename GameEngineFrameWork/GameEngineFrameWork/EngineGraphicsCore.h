#pragma once
#include"Common.h"
#include"Singleton.h"
#include"ISubsystem.h"
#include"Camera.h"

using namespace DirectX;



struct FrameConstant
{
	XMMATRIX view;
	XMMATRIX projection;
};

class EngineGraphicsCore : public Singleton<EngineGraphicsCore>, public ISubsystem
{
public:
	/// <summary>
	/// 프레임 상수버퍼를 처음 만들 때의 칸 수(카메라 한 대당 한 칸)
	/// 최대치가 아니며, 카메라가 더 많으면 BeginFrame에서 2배씩 늘린다
	/// </summary>
	static const UINT InitialCameraCapacity = 4;

	/// <summary>
	/// InGui SRV 힙의 전체 칸 수 (0번 칸은 ImGui 폰트용, 나머지는 RenderTexture용)
	/// 힙을 교체하면 이미 내준 핸들이 모두 무효가 되므로 늘리지 않고 처음부터 넉넉하게 만든다
	/// </summary>
	static const UINT ImGuiSrvHeapCapacity = 1024;

private:

	/// <summary>
	/// 프레임 상수버퍼 한 칸의 크기(CBV 256바이트 정렬)
	/// </summary>
	static const UINT FrameCBStride = (sizeof(FrameConstant) + 255) & ~255;

	/// <summary>
	/// 디바이스, 팩토리
	/// </summary>
	ComPtr<ID3D12Device> m_device;
	ComPtr<IDXGIFactory6> m_factory;

	/// <summary>
	/// 명령 제출 관련
	/// </summary>
	ComPtr<ID3D12CommandAllocator> m_cmdAllocator;
	ComPtr<ID3D12GraphicsCommandList> m_cmdList;
	ComPtr<ID3D12CommandQueue> m_cmdQueue;

	/// <summary>
	/// 서술자 힙
	/// </summary>
	ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
	ComPtr<ID3D12DescriptorHeap> m_dsvHeap;

	/// <summary>
	/// 서술자 크기
	/// </summary>
	UINT m_rtvDescriptorSize = 0;
	UINT m_dsvDescriptorSize = 0;
	UINT m_cbvSrvUavDescriptorSize = 0;

	/// <summary>
	/// 스왑 체인 및 버퍼
	/// </summary>
	static const int SwapChainBufferCount = 2;
	int m_currentBackBuffer;
	ComPtr<IDXGISwapChain4> m_swapChain;
	ComPtr<ID3D12Resource> m_swapChainBuffer[SwapChainBufferCount];
	ComPtr<ID3D12Resource> m_depthStencilBuffer;

	/// <summary>
	/// 동기화 객체
	/// </summary>
	ComPtr<ID3D12Fence> m_fence;
	UINT64 m_currentFence;
	HANDLE m_fenceEvent;

	/// <summary>
	/// Frame CB(Upload Heap)
	/// m_frameCBGroupAddress: 0번 칸 주소, m_currentFrameCBAddress: 지금 그리는 카메라의 칸 주소
	/// </summary>
	ComPtr<ID3D12Resource> m_frameCB;
	BYTE* m_frameCBMapped = nullptr;
	D3D12_GPU_VIRTUAL_ADDRESS m_frameCBGroupAddress = 0;
	D3D12_GPU_VIRTUAL_ADDRESS m_currentFrameCBAddress = 0;

	/// <summary>
	/// 지금 그리고 있는 렌더 타겟 (백버퍼 또는 카메라의 RenderTexture) Clear가 이 대상을 지운다
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE m_currentRtv = {};
	D3D12_CPU_DESCRIPTOR_HANDLE m_currentDsv = {};

	ComPtr<ID3D12RootSignature> m_rootSignature;
	ComPtr<ID3D12PipelineState> m_pso;
	ComPtr<ID3D12PipelineState> m_wireframePso;
	ComPtr<ID3DBlob> m_psUnlitBlob;
	ComPtr<ID3DBlob> m_vsBlob;
	ComPtr<ID3DBlob> m_psBlob;

	int m_clientWidth = 0;
	int m_clientHeight = 0;
	D3D12_VIEWPORT m_screenViewport = {};
	D3D12_RECT m_scissorRect = {};

	DXGI_FORMAT m_backBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	DXGI_FORMAT m_depthStencilFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	ComPtr<ID3D12DescriptorHeap> m_imguiSrvHeap; // ImGui 폰트 SRV용

	UINT m_nextImGuiSrvIndex = 1;

	std::vector<UINT> m_freeImGuiSrvIndices;

	UINT m_frameCBCapacity = 0;

public:
	/// <summary>
	/// 루트 시그니처 슬롯 번호 (Basic.hlsl의 b0, b1과 대응)
	/// </summary>
	enum RootParameter : UINT
	{
		RootParam_FrameCB = 0,  // b0: view / projection
		RootParam_ObjectCB = 1, // b1: world / color
	};

	/// <summary>
	/// 멤버를 기본값으로 초기화한다 (디바이스 생성은 Initialize에서 한다)
	/// </summary>
	EngineGraphicsCore();

	/// <summary>
	/// ShutDown을 호출해 남은 리소스를 정리한다
	/// </summary>
	~EngineGraphicsCore();

	/// <summary>
	/// 디바이스 / 커맨드 객체 / 스왑체인 / 힙 / 파이프라인을 만든다. 살패하면 false
	/// </summary>
	/// <param name="hWnd">스왑체인을 연결할 창 핸들</param>
	/// <param name="width">백버퍼 너비(픽셀)</param>
	/// <param name="height">백버퍼 높이(픽셀)</param>
	/// <returns></returns>
	bool Initialize(HWND hWnd, int width, int height);

	/// <summary>
	/// GPU 작업을 기다린 뒤 그래픽스 리소스를 해제한다
	/// </summary>
	void ShutDown();

	/// <summary>
	/// 현재 m_clientWidth / m_clientHeight 크기로 백버퍼, 깊이 버퍼, 화면 뷰포트를 다시 만든다
	/// </summary>
	void OnResize();

	/// <summary>
	/// 화면 크기를 갱신하고 OnResize로 버퍼를 다시 만든다. 0 이하의 크기는 무시한다
	/// 커맨드 리스트를 다시 쓰므로 BeginFrame ~ EndFrame 사이에서 호출하면 안 된다
	/// </summary>
	/// <param name="width">새 클라이언트 너비(픽셀)</param>
	/// <param name="height">새 클라이언트 높이(픽셀)</param>
	void Resize(int width, int height);


	/// <summary>
	/// 지금까지 제출한 GPU 작업이 모두 끝날 때까지 기다린다
	/// </summary>
	void FlushCommandQueue();

	/// <summary>
	/// 프레임당 한 번: 이전 프레임 대기, 커맨드 리스트 리셋, 백버퍼를 RT 상태로 바꾸고 화면 전체를 지운다
	/// </summary>
	/// <param name="cameraCount">이번 프레임에 그릴 카메라 수 (이만큼 상수버퍼 칸을 미리 확보한다)</param>
	void BeginFrame(UINT cameraCount);

	/// <summary>
	/// 카메라마다 한 번: cameraIndex번 프레임 상수버퍼 칸에 View / Projection을 쓰고 바인딩 한 뒤,
	/// 카메라 뷰포트를 설정하고 그 영역만 ClearFlags에 따라 지운다. 확보된 칸 수를 넘으면 false를 반환
	/// </summary>
	/// <param name="camera">그릴 카메라</param>
	/// <param name="cameraIndex">프레임 상수버퍼 칸 번호 (0부터 MaxCameraCount - 1까지)</param>
	bool BeginCamera(const Camera& camera, UINT cameraIndex);

	/// <summary>
	/// 카메라 그리기 끝: RenderTexture에 그렸으면 SRV 상태로 되돌리고 백버퍼를 다시 바인딩 한다
	/// </summary>
	/// <param name="camera">BeginCamera에 넘겼던 카메라</param>
	void EndCamera(const Camera& camera);

	/// <summary>
	/// 현재 렌더 타겟의 색 / 깊이를 플래그에 따라 지운다
	/// </summary>
	/// <param name="flag">지울 대상 (색 + 깊이 또는 깊이만)</param>
	/// <param name="color">배경색 (RGBA)</param>
	/// <param name="rect">지울 영역(픽셀)</param>
	/// <param name="depth">깊이 초기값</param>
	/// <param name="stencil">스텐실 초기값</param>
	void Clear(Camera::ClearFlags flag, const XMFLOAT4& color, const D3D12_RECT& rect, float depth = 1.0f, UINT8 stencil = 0);

	/// <summary>
	/// 뷰포트와 같은 영역의 Scissor를 함께 설정한다
	/// </summary>
	/// <param name="viewport">설정할 뷰포트(픽셀)</param>
	void SetViewport(const D3D12_VIEWPORT& viewport);

	/// <summary>
	/// 백버퍼를 PRESENT 상태로 바꾸고 커맨드 리스트를 실행한 뒤 화면에 표시한다
	/// </summary>
	void EndFrame();

	/// <summary>
	/// 기본 루트 시그니처 / PSO / 프레임 상수버퍼(b0)를 커맨드 리스트에 바인딩한다.
	/// 다른 파이프라인(ImGui 등)이 상태를 바꾼 뒤 메시를 그릴 때도 이 함수로 되돌린다.
	/// </summary>
	void BindDefaultPipeline();

	/// <summary>
	/// 와이어프레임(조명 없음, 깊이 바이어스) PSO로 바꾼다. 선택 표시처럼 메시 위에 선을 겹쳐 그릴 때 쓴다.
	/// </summary>
	void BindWireframePipeline();

	/// <summary>
	/// ImGui SRV 힙의 다음 빈 칸을 내준다. 반납된 칸을 먼저 재사용하고, ImGuiSrvHeapCapacity까지 모두 쓰고 있으면 false
	/// </summary>
	/// <param name="outCpu">할당된 칸의 CPU 핸들을 받을 변수</param>
	/// <param name="outGpu">할당된 칸의 GPU 핸들을 받을 변수</param>
	/// <returns></returns>
	bool AllocateImGuiSrv(D3D12_CPU_DESCRIPTOR_HANDLE& outCpu, D3D12_GPU_DESCRIPTOR_HANDLE& outGpu);

	/// <summary>
	/// AllocateImGuiSrv로 받은 칸을 반납한다. GPU가 그 칸을 다 쓴 뒤에, 할당 한 번당 한 번만 호출해야한다
	/// </summary>
	/// <param name="gpu"></param>
	void FreeImGuiSrv(D3D12_GPU_DESCRIPTOR_HANDLE gpu);

	/// <summary>
	/// ISubsystem: 윈도우 핸들과 화면 크기로 디바이스 / 스왑체인 초기화
	/// </summary>
	bool OnInitialize(const EngineContext& context) override { return Initialize(context.hWnd, context.width, context.height); }

	/// <summary>
	/// ISubsystem: 그래픽스 리소스 정리
	/// </summary>
	void OnShutdown() override { ShutDown(); }

	/// <summary>
	/// 현재 화면(백버퍼) 너비를 반환한다
	/// </summary>
	int GetClientWidth() const { return m_clientWidth; }

	/// <summary>
	/// 현재 화면(백버퍼) 높이를 반환한다
	/// </summary>
	int GetClientHeight() const { return m_clientHeight; }

	/// <summary>
	/// 화면 전체 뷰포트. 카메라를 다 그린 뒤 오버레이(UI)를 그리기 전에 되돌릴 때 쓴다
	/// </summary>
	/// <returns></returns>
	const D3D12_VIEWPORT& GetScreenViewport()const { return m_screenViewport; }

	/// <summary>
	/// 색 렌더 타겟 포맷 (PSO와 같아야 하므로 RenderTexture도 이 포맷을 쓴다)
	/// </summary>
	DXGI_FORMAT GetBackBufferFormat() const { return m_backBufferFormat; }

	/// <summary>
	/// 깊이 버퍼 포맷(PSO와 같아야 하므로 RenderTexture도 이 포맷을 씀)
	/// </summary>
	DXGI_FORMAT GetDepthStencilFormat() const { return m_depthStencilFormat; }


public:
	/// <summary>
	/// D3D12 Device 반환
	/// </summary>
	ID3D12Device* GetDevice() const { return m_device.Get(); }

	/// <summary>
	/// 커맨드 큐를 반환한다
	/// </summary>
	ID3D12CommandQueue* GetCommandQueue() const { return m_cmdQueue.Get(); }

	/// <summary>
	/// 프레임 기록에 쓰는 커맨드 리스트를 반환한다
	/// </summary>
	ID3D12GraphicsCommandList* GetCommandList() const { return m_cmdList.Get(); }

	/// <summary>
	/// ImGui 폰트와 RenderTexture가 쓰는 SRV 힙을 반환한다
	/// </summary>
	ID3D12DescriptorHeap* GetImGuiSrvHeap() const { return m_imguiSrvHeap.Get(); }

private:
	/// <summary>
	/// 현재 백버퍼의 RTV 핸들을 반환한다
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE CurrentBackBufferView() const;

	/// <summary>
	/// 기본 깊이 버퍼의 DSV 핸들을 반환한다
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView() const;

	/// <summary>
	/// 백버퍼와 기본 깊이 버퍼를 현재 렌더 타겟으로 바인딩한다
	/// </summary>
	void BindBackBuffer();

	/// <summary>
	/// 뷰포트 영역을 정수 사각형(Scissor / Clear 영역)으로 바꾼다
	/// </summary>
	/// <param name="viewport">변환할 뷰포트(픽셀)</param>
	static D3D12_RECT ToRect(const D3D12_VIEWPORT& viewport);

	/// <summary>
	/// 프레임 상수버퍼가 count칸 이상이 되도록 보장한다. 부족하면 2배씩 늘린 새 버퍼로 교체한다
	/// GPU가 기존 버퍼를 다 쓴 뒤, 이번 프레임 명령을 기록하기 전에만 호출해야 한다
	/// </summary>
	/// <param name="count">필요한 칸 수 (카메라 수)</param>
	/// <returns>칸을 확보했으면 true, 버퍼 생성에 실패하면 false (기존 버퍼는 유지)</returns>
	bool EnsureFrameCBCapacity(UINT count);

	/// <summary>
	/// b0(프레임), b1(오브젝트) 상수버퍼를 쓰는 루트 시그니처를 만든다
	/// </summary>
	bool BuildRootSignature();

	/// <summary>
	/// HLSL 셰이더 파일을 런타임에서 DXIL(DirectX intermediate Language) 바이너리로 컴파일하는 함수
	/// </summary>
	/// <param name="file"> hlsl 경로</param>
	/// <param name="entry"> 진입점 함수 이름(VSMain, PSMain)...</param>
	/// <param name="target"> 셰이더 프로필 및 버전</param>
	/// <param name="outBlob">최종 컴파일된 바이너리가 자장될 ID3DBlob 스마트 포인터</param>
	/// <returns></returns>
	bool CompileShader(const wchar_t* file, const char* entry, const char* target, ComPtr<ID3DBlob>& outBlob);

	/// <summary>
	/// 셰이더를 컴파일하고 기본 / 와이어프레임 PSO를 만든다
	/// </summary>
	/// <returns></returns>
	bool BuildPipelineState();
	
	
};

