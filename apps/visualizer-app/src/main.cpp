#include <windows.h>
#include <wrl/client.h>

#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <commctrl.h>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

#if VISUALIZER_HAS_JUCE
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#endif

using Microsoft::WRL::ComPtr;

namespace
{
constexpr UINT kFrameCount = 2;

struct Vertex
{
  float position[3];
  float color[3];
};

constexpr int kMaxTextVoxels = 160;

struct alignas(256) SceneConstants
{
  float time;
  float zoom;
  float warp;
  float intensity;
  float bass;
  float mid;
  float treble;
  float rotation;
  float colorSpeed;
  float rotationSpeed;
  float zoomAmount;
  float audioInfluence;
  float animationType;
  float objectCount;
  float hairAmount;
  float textVoxelCount;
  std::array<float, kMaxTextVoxels * 4> textVoxels{};
};


struct RuntimeControls
{
  float colorSpeed = 1.0F;
  float rotationSpeed = 1.0F;
  float zoomAmount = 1.0F;
  float audioInfluence = 1.0F;
  float rmsSensitivity = 1.0F;
  float bassSensitivity = 1.0F;
  float midSensitivity = 1.0F;
  float trebleSensitivity = 1.0F;
  float warpAmount = 1.0F;
  float hairAmount = 0.0F;
  int objectCount = 8;
  std::wstring textInput = L"CODEX";
};

struct ControlPanelState
{
  HWND window = nullptr;
  HWND textEdit = nullptr;
  RuntimeControls controls{};
};

constexpr int kSliderMin = 0;
constexpr int kSliderMax = 200;
constexpr int kControlLabelWidth = 210;
constexpr int kControlSliderWidth = 220;
constexpr int kControlRowHeight = 34;
constexpr int kControlBaseX = 14;
constexpr int kControlBaseY = 14;

constexpr int kSliderColorSpeed = 5001;
constexpr int kSliderRotationSpeed = 5002;
constexpr int kSliderZoomAmount = 5003;
constexpr int kSliderAudioInfluence = 5004;
constexpr int kSliderRmsSensitivity = 5005;
constexpr int kSliderBassSensitivity = 5006;
constexpr int kSliderMidSensitivity = 5007;
constexpr int kSliderTrebleSensitivity = 5008;
constexpr int kSliderWarpAmount = 5009;
constexpr int kSliderObjectCount = 5010;
constexpr int kSliderHairAmount = 5011;
constexpr int kEditTextInput = 5101;
constexpr int kObjectCountMin = 1;
constexpr int kObjectCountMax = 24;

float SliderToHair(const int pos);
int HairToSlider(const float value);

float SliderToValue(const int pos)
{
  return 0.1F + (2.9F * static_cast<float>(pos - kSliderMin) / static_cast<float>(kSliderMax - kSliderMin));
}

int ValueToSlider(const float value)
{
  const float clamped = (value < 0.1F) ? 0.1F : ((value > 3.0F) ? 3.0F : value);
  const float normalized = (clamped - 0.1F) / 2.9F;
  return kSliderMin + static_cast<int>(normalized * static_cast<float>(kSliderMax - kSliderMin));
}

void AddControlSlider(HWND hwnd, const wchar_t* label, int id, int row, float initial)
{
  const int y = kControlBaseY + row * kControlRowHeight;

  CreateWindowExW(
    0,
    L"STATIC",
    label,
    WS_CHILD | WS_VISIBLE,
    kControlBaseX,
    y,
    kControlLabelWidth,
    20,
    hwnd,
    nullptr,
    nullptr,
    nullptr);

  HWND slider = CreateWindowExW(
    0,
    TRACKBAR_CLASSW,
    L"",
    WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
    kControlBaseX + kControlLabelWidth,
    y,
    kControlSliderWidth,
    24,
    hwnd,
    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
    nullptr,
    nullptr);

  SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(kSliderMin, kSliderMax));
  SendMessageW(slider, TBM_SETPAGESIZE, 0, 10);
  SendMessageW(slider, TBM_SETPOS, TRUE, ValueToSlider(initial));
}
void AddControlSliderInt(HWND hwnd, const wchar_t* label, int id, int row, int minValue, int maxValue, int initial)
{
  const int y = kControlBaseY + row * kControlRowHeight;

  CreateWindowExW(
    0,
    L"STATIC",
    label,
    WS_CHILD | WS_VISIBLE,
    kControlBaseX,
    y,
    kControlLabelWidth,
    20,
    hwnd,
    nullptr,
    nullptr,
    nullptr);

  HWND slider = CreateWindowExW(
    0,
    TRACKBAR_CLASSW,
    L"",
    WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
    kControlBaseX + kControlLabelWidth,
    y,
    kControlSliderWidth,
    24,
    hwnd,
    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
    nullptr,
    nullptr);

  SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(minValue, maxValue));
  SendMessageW(slider, TBM_SETPAGESIZE, 0, 1);
  SendMessageW(slider, TBM_SETPOS, TRUE, initial);
}

LRESULT CALLBACK ControlPanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  if (msg == WM_NCCREATE)
  {
    const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    return TRUE;
  }

  auto* state = reinterpret_cast<ControlPanelState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

  switch (msg)
  {
  case WM_CREATE:
    AddControlSlider(hwnd, L"Color Cycle Speed", kSliderColorSpeed, 0, 1.0F);
    AddControlSlider(hwnd, L"Rotation Speed", kSliderRotationSpeed, 1, 1.0F);
    AddControlSlider(hwnd, L"Zoom Speed", kSliderZoomAmount, 2, 1.0F);
    AddControlSlider(hwnd, L"Audio Influence", kSliderAudioInfluence, 3, 1.0F);
    AddControlSlider(hwnd, L"RMS Sensitivity", kSliderRmsSensitivity, 4, 1.0F);
    AddControlSlider(hwnd, L"Bass Sensitivity", kSliderBassSensitivity, 5, 1.0F);
    AddControlSlider(hwnd, L"Mid Sensitivity", kSliderMidSensitivity, 6, 1.0F);
    AddControlSlider(hwnd, L"Treble Sensitivity", kSliderTrebleSensitivity, 7, 1.0F);
    AddControlSlider(hwnd, L"Warp Amount", kSliderWarpAmount, 8, 1.0F);
    AddControlSliderInt(hwnd, L"Hair", kSliderHairAmount, 9, kSliderMin, kSliderMax, HairToSlider(0.0F));
    AddControlSliderInt(hwnd, L"Object Count", kSliderObjectCount, 10, kObjectCountMin, kObjectCountMax, 8);

    CreateWindowExW(0, L"STATIC", L"3D Text", WS_CHILD | WS_VISIBLE, kControlBaseX, kControlBaseY + 11 * kControlRowHeight, kControlLabelWidth, 20, hwnd, nullptr, nullptr, nullptr);
    state->textEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", state->controls.textInput.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, kControlBaseX + kControlLabelWidth, kControlBaseY + 11 * kControlRowHeight, kControlSliderWidth, 22, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditTextInput)), nullptr, nullptr);
    return 0;

  case WM_HSCROLL:
    if (state != nullptr)
    {
      const HWND slider = reinterpret_cast<HWND>(lParam);
      const int id = GetDlgCtrlID(slider);
      const float value = SliderToValue(static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0)));

      switch (id)
      {
      case kSliderColorSpeed: state->controls.colorSpeed = value; break;
      case kSliderRotationSpeed: state->controls.rotationSpeed = value; break;
      case kSliderZoomAmount: state->controls.zoomAmount = value; break;
      case kSliderAudioInfluence: state->controls.audioInfluence = value; break;
      case kSliderRmsSensitivity: state->controls.rmsSensitivity = value; break;
      case kSliderBassSensitivity: state->controls.bassSensitivity = value; break;
      case kSliderMidSensitivity: state->controls.midSensitivity = value; break;
      case kSliderTrebleSensitivity: state->controls.trebleSensitivity = value; break;
      case kSliderWarpAmount: state->controls.warpAmount = value; break;
      case kSliderHairAmount: state->controls.hairAmount = SliderToHair(static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0))); break;
      case kSliderObjectCount: state->controls.objectCount = static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0)); break;
      default: break;
      }
    }
    return 0;

  case WM_COMMAND:
    if (state != nullptr && LOWORD(wParam) == kEditTextInput && HIWORD(wParam) == EN_CHANGE)
    {
      wchar_t buffer[128] = {};
      GetWindowTextW(state->textEdit, buffer, static_cast<int>(std::size(buffer)));
      state->controls.textInput = buffer;
      return 0;
    }
    break;

  case WM_CLOSE:
    ShowWindow(hwnd, SW_HIDE);
    return 0;

  default:
    return DefWindowProcW(hwnd, msg, wParam, lParam);
  }
}

void CreateControlPanelWindow(HINSTANCE instance, ControlPanelState& state)
{
  constexpr wchar_t kControlClass[] = L"VisualizerControlPanelClass";

  WNDCLASSW wc{};
  wc.lpfnWndProc = ControlPanelProc;
  wc.hInstance = instance;
  wc.lpszClassName = kControlClass;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  RegisterClassW(&wc);

  state.window = CreateWindowExW(
    WS_EX_TOOLWINDOW,
    kControlClass,
    L"Visualizer Controls",
    WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
    80,
    80,
    470,
    470,
    nullptr,
    nullptr,
    instance,
    &state);

  if (state.window != nullptr)
  {
    ShowWindow(state.window, SW_SHOW);
  }
}
float SliderToHair(const int pos)
{
  return 3.0F * static_cast<float>(pos - kSliderMin) / static_cast<float>(kSliderMax - kSliderMin);
}

int HairToSlider(const float value)
{
  const float clamped = (value < 0.0F) ? 0.0F : ((value > 3.0F) ? 3.0F : value);
  return kSliderMin + static_cast<int>((clamped / 3.0F) * static_cast<float>(kSliderMax - kSliderMin));
}
struct DxState
{
  ComPtr<IDXGIFactory6> factory;
  ComPtr<ID3D12Device> device;
  ComPtr<ID3D12CommandQueue> queue;
  ComPtr<IDXGISwapChain3> swapChain;
  ComPtr<ID3D12DescriptorHeap> rtvHeap;
  std::array<ComPtr<ID3D12Resource>, kFrameCount> renderTargets;
  std::array<ComPtr<ID3D12CommandAllocator>, kFrameCount> allocators;
  ComPtr<ID3D12GraphicsCommandList> commandList;
  ComPtr<ID3D12Fence> fence;
  ComPtr<ID3D12RootSignature> rootSignature;
  ComPtr<ID3D12PipelineState> pipelineState;
  ComPtr<ID3D12Resource> vertexBuffer;
  D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
  ComPtr<ID3D12Resource> constantBuffer;
  SceneConstants* mappedConstants = nullptr;
  D3D12_VIEWPORT viewport{};
  D3D12_RECT scissorRect{};
  HANDLE fenceEvent = nullptr;
  std::array<UINT64, kFrameCount> fenceValues{0, 0};
  UINT rtvDescriptorSize = 0;
  UINT frameIndex = 0;
};

void ThrowIfFailed(const HRESULT hr)
{
  if (FAILED(hr))
  {
    throw std::runtime_error("HRESULT failed");
  }
}

ComPtr<ID3DBlob> CompileShader(const char* source, const char* entryPoint, const char* target)
{
  UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
  flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

  ComPtr<ID3DBlob> bytecode;
  ComPtr<ID3DBlob> errors;
  const HRESULT hr = D3DCompile(
    source,
    std::strlen(source),
    nullptr,
    nullptr,
    nullptr,
    entryPoint,
    target,
    flags,
    0,
    &bytecode,
    &errors);

  if (FAILED(hr))
  {
    if (errors != nullptr)
    {
      OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
    }
    ThrowIfFailed(hr);
  }

  return bytecode;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  if (msg == WM_DESTROY)
  {
    PostQuitMessage(0);
    return 0;
  }

  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void WaitForFrame(DxState& dx)
{
  const UINT64 currentFence = ++dx.fenceValues[dx.frameIndex];
  ThrowIfFailed(dx.queue->Signal(dx.fence.Get(), currentFence));

  dx.frameIndex = dx.swapChain->GetCurrentBackBufferIndex();

  if (dx.fence->GetCompletedValue() < dx.fenceValues[dx.frameIndex])
  {
    ThrowIfFailed(dx.fence->SetEventOnCompletion(dx.fenceValues[dx.frameIndex], dx.fenceEvent));
    WaitForSingleObject(dx.fenceEvent, INFINITE);
  }
}

void CreatePipeline(DxState& dx)
{
  D3D12_ROOT_PARAMETER rootParam{};
  rootParam.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
  rootParam.Descriptor.ShaderRegister = 0;
  rootParam.Descriptor.RegisterSpace = 0;
  rootParam.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

  D3D12_ROOT_SIGNATURE_DESC rootDesc{};
  rootDesc.NumParameters = 1;
  rootDesc.pParameters = &rootParam;
  rootDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

  ComPtr<ID3DBlob> serializedRoot;
  ComPtr<ID3DBlob> rootErrors;
  ThrowIfFailed(D3D12SerializeRootSignature(
    &rootDesc,
    D3D_ROOT_SIGNATURE_VERSION_1,
    &serializedRoot,
    &rootErrors));
  ThrowIfFailed(dx.device->CreateRootSignature(
    0,
    serializedRoot->GetBufferPointer(),
    serializedRoot->GetBufferSize(),
    IID_PPV_ARGS(&dx.rootSignature)));

  constexpr const char* kVs = R"(
    struct VSIn {
      float3 pos : POSITION;
      float3 col : COLOR;
    };

    struct PSIn {
      float4 pos : SV_POSITION;
      float2 uv : TEXCOORD0;
    };

    PSIn main(VSIn i) {
      PSIn o;
      o.pos = float4(i.pos.xy, 0.0, 1.0);
      o.uv = i.pos.xy;
      return o;
    }
  )";  constexpr const char* kPs = R"(
    cbuffer SceneConstants : register(b0)
    {
      float time;
      float zoom;
      float warp;
      float intensity;
      float bass;
      float mid;
      float treble;
      float rotation;
      float colorSpeed;
      float rotationSpeed;
      float zoomAmount;
      float audioInfluence;
      float animationType;
      float objectCount;
      float hairAmount;
      float textVoxelCount;
      float4 textVoxels[160];
    };

    struct PSIn {
      float4 pos : SV_POSITION;
      float2 uv : TEXCOORD0;
    };

    float3 palette(float t, float b, float m, float h)
    {
      float3 a = float3(0.20 + 0.50 * b, 0.10 + 0.40 * m, 0.22 + 0.50 * h);
      float3 d = float3(0.70 + 0.25 * h, 0.62 + 0.25 * b, 0.80 + 0.20 * m);
      return a + d * cos(6.28318 * (float3(0.0, 0.12, 0.24) + t));
    }

    float hash11(float n)
    {
      return frac(sin(n * 127.1) * 43758.5453123);
    }

    float3 hash31(float n)
    {
      return frac(sin(float3(n, n + 1.33, n + 2.77) * float3(127.1, 311.7, 269.5)) * 43758.5453);
    }

    float sdTorus(float3 p, float2 t)
    {
      float2 q = float2(length(p.xz) - t.x, p.y);
      return length(q) - t.y;
    }

    float sdBox(float3 p, float3 b)
    {
      float3 q = abs(p) - b;
      return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
    }
    float noise3(float3 p)
    {
      float3 i = floor(p);
      float3 f = frac(p);
      f = f * f * (3.0 - 2.0 * f);

      float n = i.x + i.y * 57.0 + i.z * 113.0;
      float n000 = hash11(n + 0.0);
      float n100 = hash11(n + 1.0);
      float n010 = hash11(n + 57.0);
      float n110 = hash11(n + 58.0);
      float n001 = hash11(n + 113.0);
      float n101 = hash11(n + 114.0);
      float n011 = hash11(n + 170.0);
      float n111 = hash11(n + 171.0);

      float nx00 = lerp(n000, n100, f.x);
      float nx10 = lerp(n010, n110, f.x);
      float nx01 = lerp(n001, n101, f.x);
      float nx11 = lerp(n011, n111, f.x);
      float nxy0 = lerp(nx00, nx10, f.y);
      float nxy1 = lerp(nx01, nx11, f.y);
      return lerp(nxy0, nxy1, f.z);
    }

    float fbm3(float3 p)
    {
      float v = 0.0;
      float a = 0.5;
      float3 shift = float3(17.13, 3.11, 29.37);
      [unroll]
      for (int i = 0; i < 4; ++i)
      {
        v += a * noise3(p);
        p = p * 2.03 + shift;
        a *= 0.5;
      }
      return v;
    }

    float3 objectCenter(int idx, float t, float forceRespawn)
    {
      float fi = (float) idx;
      float life = floor(t * 0.26 + fi * 0.37 + forceRespawn);
      float seed = life * 17.123 + fi * 11.771;
      float3 base = (hash31(seed) - 0.5) * float3(8.0, 4.2, 9.0) + float3(0.0, 0.0, 3.0);
      float speed = 0.25 + hash11(seed + 7.1) * 1.2;
      float amp = 0.35 + hash11(seed + 9.9) * 1.8;
      float3 motion = float3(
        sin(t * speed + seed),
        cos(t * speed * 0.9 + seed * 1.3),
        sin(t * speed * 1.2 + seed * 0.7));
      return base + motion * amp;
    }

    float sceneDistance(float3 p, float3 ro, float t, float bass, float mid, float treble, float hair, int count)
    {
      float minD = 1e9;
      [loop]
      for (int i = 0; i < 24; ++i)
      {
        if (i >= count)
          break;

        float3 center = objectCenter(i, t, 0.0);
        if (distance(ro, center) < 0.65)
          center = objectCenter(i, t, 1.0);

        float3 q = p - center;
        float ang = t * (0.8 + 0.3 * hash11((float) i + 0.17)) + (float) i * 0.41;
        float cs = cos(ang);
        float sn = sin(ang);
        q.xz = float2(cs * q.x - sn * q.z, sn * q.x + cs * q.z);

        float r = 0.22 + 0.20 * bass + 0.08 * hash11((float) i + 2.5);

        float n1 = fbm3(q * (2.4 + treble * 2.0) + float3(0.0, 0.0, t * (0.8 + mid)));
        float n2 = fbm3(q.yzx * (3.1 + bass * 1.7) + float3(t * 0.45, t * 0.31, 0.0));
        float deform = (n1 * 0.65 + n2 * 0.35 - 0.5) * (0.10 + 0.26 * (0.4 * bass + 0.35 * mid + 0.45 * treble));

        float dSphere = length(q) - (r + deform);
        float dBox = sdBox(q, float3(r * (0.7 + mid), r * 0.5, r * (0.7 + treble))) - deform * 0.8;
        float dTorus = sdTorus(q, float2(r * 1.3, 0.07 + 0.08 * treble)) - deform * 0.9;

        float shape = frac(hash11((float) i + 5.1) + 0.5 * sin(t * 0.7 + (float) i));
        float dBlend = lerp(dSphere, dBox, smoothstep(0.2, 0.8, shape));
        dBlend = min(dBlend, dTorus);

        if (hair > 0.001)
        {
          float hairField = fbm3(q * (9.0 + 5.0 * hair) + float3((float) i, t * 1.7, t * 0.9));
          float spikes = max(0.0, hairField - 0.58) * (0.04 + 0.16 * hair);
          dBlend -= spikes;
        }
        minD = min(minD, dBlend);
      }

      return minD;
    }

    float3 estimateNormal(float3 p, float3 ro, float t, float bass, float mid, float treble, float hair, int count)
    {
      float e = 0.002;
      float3 ex = float3(e, 0, 0);
      float3 ey = float3(0, e, 0);
      float3 ez = float3(0, 0, e);
      return normalize(float3(
        sceneDistance(p + ex, ro, t, bass, mid, treble, hair, count) - sceneDistance(p - ex, ro, t, bass, mid, treble, hair, count),
        sceneDistance(p + ey, ro, t, bass, mid, treble, hair, count) - sceneDistance(p - ey, ro, t, bass, mid, treble, hair, count),
        sceneDistance(p + ez, ro, t, bass, mid, treble, hair, count) - sceneDistance(p - ez, ro, t, bass, mid, treble, hair, count)));
    }

    float4 renderFractal(float2 uv)
    {
      float angle = time * (0.10 + 0.55 * rotation * rotationSpeed) + bass * 0.9 * audioInfluence;
      float s = sin(angle);
      float cA = cos(angle);
      float2 ruv = float2(cA * uv.x - s * uv.y, s * uv.x + cA * uv.y);

      float zoomScale = lerp(2.6, 0.35, saturate(zoom));
      float zoomSpeed = 0.03 + 0.10 * saturate(zoomAmount / 3.0);
      float animatedZoom = exp2(-time * zoomSpeed);
      float pulseZoom = 1.0 - 0.10 * saturate(intensity * audioInfluence);
      float2 p = ruv * zoomScale * max(0.000001, animatedZoom) * pulseZoom;

      float2 c = float2(-0.745, 0.186);
      c += 0.08 * float2(sin(time * 0.22 + mid * 4.0), cos(time * 0.19 + bass * 5.0));

      float2 z = p;
      float iter = 0.0;
      const float maxIter = 128.0;

      [loop]
      for (int k = 0; k < 128; ++k)
      {
        float x = z.x * z.x - z.y * z.y + c.x;
        float y = 2.0 * z.x * z.y + c.y;
        float2 swirl = float2(sin(time * 0.9 + z.y * 2.2), cos(time * 1.1 + z.x * 2.0));
        z = float2(x, y) + swirl * (0.01 + 0.13 * warp);

        if (dot(z, z) > 24.0)
          break;

        iter += 1.0;
      }

      float n = iter / maxIter;
      float smoothN = n;
      if (iter < maxIter)
      {
        smoothN = (iter - log2(max(1.0, log2(dot(z, z))))) / maxIter;
      }

      float edge = pow(saturate(smoothN), 0.55);
      float pulse = 0.6 + 0.4 * sin(time * (1.8 * colorSpeed) + smoothN * 14.0 + treble * 8.0);
      float3 col = palette(smoothN + 0.2 * pulse + time * 0.03 * colorSpeed, bass, mid, treble);

      col *= (0.35 + 2.6 * edge) * (0.55 + 1.8 * intensity);
      col += 0.08 * float3(bass, mid, treble);
      return float4(saturate(col), 1.0);
    }

    float4 renderShadedObject(float2 uv)
    {
      float angle = time * (0.25 + 0.7 * rotation * rotationSpeed);
      float s = sin(angle);
      float cA = cos(angle);
      float2 ruv = float2(cA * uv.x - s * uv.y, s * uv.x + cA * uv.y);

      float zoomSpeed = 0.02 + 0.07 * saturate(zoomAmount / 3.0);
      float dolly = 2.9 - frac(time * zoomSpeed) * 1.7;
      float3 ro = float3(0.0, 0.0, -dolly);
      float3 rd = normalize(float3(ruv.x * 1.1, ruv.y * 1.1, 1.7));

      int count = clamp((int) round(objectCount), 1, 24);

      float tRay = 0.0;
      float d = 0.0;
      bool hit = false;
      [loop]
      for (int i = 0; i < 120; ++i)
      {
        float3 p = ro + rd * tRay;
        d = sceneDistance(p, ro, time, bass, mid, treble, hairAmount, count);
        if (d < 0.001)
        {
          hit = true;
          break;
        }
        tRay += d * 0.82;
        if (tRay > 24.0)
          break;
      }

      float3 bg = palette(time * 0.05 * colorSpeed + uv.y * 0.1, bass * 0.6, mid * 0.6, treble * 0.6) * 0.16;
      if (!hit)
      {
        return float4(saturate(bg), 1.0);
      }

      float3 pHit = ro + rd * tRay;
      float3 n = estimateNormal(pHit, ro, time, bass, mid, treble, hairAmount, count);
      float3 lightPos = float3(2.2 * sin(time * 0.8), 1.8, -2.5 * cos(time * 0.7));
      float3 l = normalize(lightPos - pHit);
      float3 v = normalize(ro - pHit);
      float3 h = normalize(l + v);

      float diff = max(0.0, dot(n, l));
      float spec = pow(max(0.0, dot(n, h)), 26.0 + 42.0 * treble);
      float fres = pow(1.0 - max(0.0, dot(n, v)), 3.0);

      float3 base = palette(time * 0.07 * colorSpeed + tRay * 0.035, bass, mid, treble);
      float3 col = base * (0.28 + diff * (1.15 + audioInfluence * 0.6));
      col += spec * float3(1.0, 0.96, 0.92) * (0.28 + intensity);
      col += fres * float3(0.2 + treble * 0.6, 0.2 + mid * 0.5, 0.35 + bass * 0.5);
      col = lerp(bg, col, exp(-0.02 * tRay * tRay));

      return float4(saturate(col), 1.0);
    }
    
    float sceneDistanceText(float3 p, float t, float hair, int voxelCount)
    {
      float minD = 1e9;
      [loop]
      for (int i = 0; i < 160; ++i)
      {
        if (i >= voxelCount)
          break;

        float3 center = textVoxels[i].xyz;
        float s = textVoxels[i].w;

        float wobble = 0.05 * sin(t * 1.2 + i * 0.37);
        float3 q = p - center;
        q.z += wobble;

        float d = sdBox(q, float3(s, s, 0.16 + 0.20 * hair));
        if (hair > 0.001)
        {
          float hf = fbm3(q * (10.0 + 6.0 * hair) + float3(i * 0.27, t * 1.8, t * 0.6));
          d -= max(0.0, hf - 0.55) * (0.03 + 0.14 * hair);
        }

        minD = min(minD, d);
      }

      return minD;
    }

    float3 estimateNormalText(float3 p, float t, float hair, int voxelCount)
    {
      float e = 0.0018;
      float3 ex = float3(e, 0, 0);
      float3 ey = float3(0, e, 0);
      float3 ez = float3(0, 0, e);
      return normalize(float3(
        sceneDistanceText(p + ex, t, hair, voxelCount) - sceneDistanceText(p - ex, t, hair, voxelCount),
        sceneDistanceText(p + ey, t, hair, voxelCount) - sceneDistanceText(p - ey, t, hair, voxelCount),
        sceneDistanceText(p + ez, t, hair, voxelCount) - sceneDistanceText(p - ez, t, hair, voxelCount)));
    }

    float4 renderTextObject(float2 uv)
    {
      float angle = time * (0.18 + 0.6 * rotation * rotationSpeed);
      float s = sin(angle);
      float cA = cos(angle);
      float2 ruv = float2(cA * uv.x - s * uv.y, s * uv.x + cA * uv.y);

      float zoomSpeed = 0.02 + 0.06 * saturate(zoomAmount / 3.0);
      float dolly = 3.1 - frac(time * zoomSpeed) * 1.5;
      float3 ro = float3(0.0, 0.0, -dolly);
      float3 rd = normalize(float3(ruv.x * 1.05, ruv.y * 1.1, 1.7));

      int voxelCount = clamp((int) round(textVoxelCount), 1, 160);

      float tRay = 0.0;
      bool hit = false;
      [loop]
      for (int i = 0; i < 128; ++i)
      {
        float3 p = ro + rd * tRay;
        float d = sceneDistanceText(p, time, hairAmount, voxelCount);
        if (d < 0.001)
        {
          hit = true;
          break;
        }
        tRay += d * 0.82;
        if (tRay > 22.0)
          break;
      }

      float3 bg = palette(time * 0.06 * colorSpeed + uv.y * 0.2, bass * 0.7, mid * 0.7, treble * 0.7) * 0.14;
      if (!hit)
      {
        return float4(saturate(bg), 1.0);
      }

      float3 pHit = ro + rd * tRay;
      float3 n = estimateNormalText(pHit, time, hairAmount, voxelCount);
      float3 l = normalize(float3(1.8 * sin(time * 0.9), 1.6, -2.2 * cos(time * 0.8)) - pHit);
      float3 v = normalize(ro - pHit);
      float3 h = normalize(l + v);

      float diff = max(0.0, dot(n, l));
      float spec = pow(max(0.0, dot(n, h)), 24.0 + 40.0 * treble);
      float fres = pow(1.0 - max(0.0, dot(n, v)), 3.0);

      float3 base = palette(time * 0.08 * colorSpeed + pHit.x * 0.15, bass, mid, treble);
      float3 col = base * (0.32 + diff * (1.2 + audioInfluence * 0.6));
      col += spec * float3(1.0, 0.96, 0.9) * (0.24 + intensity);
      col += fres * float3(0.2 + treble * 0.6, 0.2 + mid * 0.55, 0.3 + bass * 0.55);
      col = lerp(bg, col, exp(-0.02 * tRay * tRay));

      return float4(saturate(col), 1.0);
    }

    float4 main(PSIn i) : SV_TARGET {
      float2 uv = i.uv;
      uv.x *= 1.7777;

      if (animationType < 0.5)
      {
        return renderFractal(uv);
      }
      if (animationType < 1.5)
      {
        return renderShadedObject(uv);
      }
      return renderTextObject(uv);
    }
  )";

  const ComPtr<ID3DBlob> vs = CompileShader(kVs, "main", "vs_5_0");
  const ComPtr<ID3DBlob> ps = CompileShader(kPs, "main", "ps_5_0");

  const D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
    {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
  };

  D3D12_RASTERIZER_DESC rasterizer{};
  rasterizer.FillMode = D3D12_FILL_MODE_SOLID;
  rasterizer.CullMode = D3D12_CULL_MODE_NONE;
  rasterizer.FrontCounterClockwise = FALSE;
  rasterizer.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
  rasterizer.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
  rasterizer.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
  rasterizer.DepthClipEnable = TRUE;
  rasterizer.MultisampleEnable = FALSE;
  rasterizer.AntialiasedLineEnable = FALSE;
  rasterizer.ForcedSampleCount = 0;
  rasterizer.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

  D3D12_BLEND_DESC blend{};
  blend.AlphaToCoverageEnable = FALSE;
  blend.IndependentBlendEnable = FALSE;
  const D3D12_RENDER_TARGET_BLEND_DESC defaultRtBlend = {
    FALSE,
    FALSE,
    D3D12_BLEND_ONE,
    D3D12_BLEND_ZERO,
    D3D12_BLEND_OP_ADD,
    D3D12_BLEND_ONE,
    D3D12_BLEND_ZERO,
    D3D12_BLEND_OP_ADD,
    D3D12_LOGIC_OP_NOOP,
    D3D12_COLOR_WRITE_ENABLE_ALL};
  blend.RenderTarget[0] = defaultRtBlend;

  D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
  psoDesc.InputLayout = {inputLayout, _countof(inputLayout)};
  psoDesc.pRootSignature = dx.rootSignature.Get();
  psoDesc.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
  psoDesc.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
  psoDesc.RasterizerState = rasterizer;
  psoDesc.BlendState = blend;
  psoDesc.DepthStencilState.DepthEnable = FALSE;
  psoDesc.DepthStencilState.StencilEnable = FALSE;
  psoDesc.SampleMask = UINT_MAX;
  psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  psoDesc.NumRenderTargets = 1;
  psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
  psoDesc.SampleDesc.Count = 1;

  ThrowIfFailed(dx.device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&dx.pipelineState)));
}

void CreateTriangle(DxState& dx)
{
  constexpr Vertex vertices[] = {
    {{-1.0F, -1.0F, 0.0F}, {1.0F, 0.0F, 0.0F}},
    {{-1.0F, 3.0F, 0.0F}, {0.0F, 1.0F, 0.0F}},
    {{3.0F, -1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
  };

  const UINT bufferSize = sizeof(vertices);

  D3D12_HEAP_PROPERTIES heapProps{};
  heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

  D3D12_RESOURCE_DESC resourceDesc{};
  resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  resourceDesc.Width = bufferSize;
  resourceDesc.Height = 1;
  resourceDesc.DepthOrArraySize = 1;
  resourceDesc.MipLevels = 1;
  resourceDesc.SampleDesc.Count = 1;
  resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

  ThrowIfFailed(dx.device->CreateCommittedResource(
    &heapProps,
    D3D12_HEAP_FLAG_NONE,
    &resourceDesc,
    D3D12_RESOURCE_STATE_GENERIC_READ,
    nullptr,
    IID_PPV_ARGS(&dx.vertexBuffer)));

  void* mapped = nullptr;
  ThrowIfFailed(dx.vertexBuffer->Map(0, nullptr, &mapped));
  std::memcpy(mapped, vertices, bufferSize);
  dx.vertexBuffer->Unmap(0, nullptr);

  dx.vertexBufferView.BufferLocation = dx.vertexBuffer->GetGPUVirtualAddress();
  dx.vertexBufferView.StrideInBytes = sizeof(Vertex);
  dx.vertexBufferView.SizeInBytes = bufferSize;
}

void CreateConstantBuffer(DxState& dx)
{
  D3D12_HEAP_PROPERTIES heapProps{};
  heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

  D3D12_RESOURCE_DESC resourceDesc{};
  resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  resourceDesc.Width = ((sizeof(SceneConstants) + 255ULL) / 256ULL) * 256ULL;
  resourceDesc.Height = 1;
  resourceDesc.DepthOrArraySize = 1;
  resourceDesc.MipLevels = 1;
  resourceDesc.SampleDesc.Count = 1;
  resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

  ThrowIfFailed(dx.device->CreateCommittedResource(
    &heapProps,
    D3D12_HEAP_FLAG_NONE,
    &resourceDesc,
    D3D12_RESOURCE_STATE_GENERIC_READ,
    nullptr,
    IID_PPV_ARGS(&dx.constantBuffer)));

  ThrowIfFailed(dx.constantBuffer->Map(0, nullptr, reinterpret_cast<void**>(&dx.mappedConstants)));
  std::memset(dx.mappedConstants, 0, sizeof(SceneConstants));
}

DxState CreateDx12(HWND hwnd)
{
  DxState dx{};

  ThrowIfFailed(CreateDXGIFactory2(0U, IID_PPV_ARGS(&dx.factory)));
  ThrowIfFailed(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dx.device)));

  D3D12_COMMAND_QUEUE_DESC queueDesc{};
  queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
  ThrowIfFailed(dx.device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&dx.queue)));

  DXGI_SWAP_CHAIN_DESC1 swapDesc{};
  swapDesc.BufferCount = kFrameCount;
  swapDesc.Width = 0;
  swapDesc.Height = 0;
  swapDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  swapDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  swapDesc.SampleDesc.Count = 1;

  ComPtr<IDXGISwapChain1> swapChain1;
  ThrowIfFailed(dx.factory->CreateSwapChainForHwnd(dx.queue.Get(), hwnd, &swapDesc, nullptr, nullptr, &swapChain1));
  ThrowIfFailed(swapChain1.As(&dx.swapChain));

  dx.frameIndex = dx.swapChain->GetCurrentBackBufferIndex();

  D3D12_DESCRIPTOR_HEAP_DESC rtvDesc{};
  rtvDesc.NumDescriptors = kFrameCount;
  rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  ThrowIfFailed(dx.device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&dx.rtvHeap)));

  dx.rtvDescriptorSize = dx.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  auto handle = dx.rtvHeap->GetCPUDescriptorHandleForHeapStart();

  for (UINT i = 0; i < kFrameCount; ++i)
  {
    ThrowIfFailed(dx.swapChain->GetBuffer(i, IID_PPV_ARGS(&dx.renderTargets[i])));
    dx.device->CreateRenderTargetView(dx.renderTargets[i].Get(), nullptr, handle);
    handle.ptr += dx.rtvDescriptorSize;
    ThrowIfFailed(dx.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&dx.allocators[i])));
  }

  DXGI_SWAP_CHAIN_DESC chainDesc{};
  ThrowIfFailed(dx.swapChain->GetDesc(&chainDesc));
  dx.viewport.TopLeftX = 0.0F;
  dx.viewport.TopLeftY = 0.0F;
  dx.viewport.Width = static_cast<float>(chainDesc.BufferDesc.Width);
  dx.viewport.Height = static_cast<float>(chainDesc.BufferDesc.Height);
  dx.viewport.MinDepth = 0.0F;
  dx.viewport.MaxDepth = 1.0F;
  dx.scissorRect.left = 0;
  dx.scissorRect.top = 0;
  dx.scissorRect.right = static_cast<LONG>(chainDesc.BufferDesc.Width);
  dx.scissorRect.bottom = static_cast<LONG>(chainDesc.BufferDesc.Height);

  ThrowIfFailed(dx.device->CreateCommandList(
    0,
    D3D12_COMMAND_LIST_TYPE_DIRECT,
    dx.allocators[dx.frameIndex].Get(),
    nullptr,
    IID_PPV_ARGS(&dx.commandList)));
  ThrowIfFailed(dx.commandList->Close());

  ThrowIfFailed(dx.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&dx.fence)));
  dx.fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  if (dx.fenceEvent == nullptr)
  {
    throw std::runtime_error("Unable to create fence event");
  }

  CreatePipeline(dx);
  CreateTriangle(dx);
  CreateConstantBuffer(dx);

  return dx;
}

void RenderFrame(DxState& dx, float red, float green, float blue, const SceneConstants& constants)
{
  if (dx.mappedConstants != nullptr)
  {
    *dx.mappedConstants = constants;
  }

  ThrowIfFailed(dx.allocators[dx.frameIndex]->Reset());
  ThrowIfFailed(dx.commandList->Reset(dx.allocators[dx.frameIndex].Get(), dx.pipelineState.Get()));

  D3D12_RESOURCE_BARRIER toRtv{};
  toRtv.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  toRtv.Transition.pResource = dx.renderTargets[dx.frameIndex].Get();
  toRtv.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
  toRtv.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
  toRtv.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  dx.commandList->ResourceBarrier(1, &toRtv);

  D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = dx.rtvHeap->GetCPUDescriptorHandleForHeapStart();
  rtvHandle.ptr += static_cast<SIZE_T>(dx.frameIndex) * dx.rtvDescriptorSize;

  dx.commandList->SetGraphicsRootSignature(dx.rootSignature.Get());
  dx.commandList->SetGraphicsRootConstantBufferView(0, dx.constantBuffer->GetGPUVirtualAddress());
  dx.commandList->RSSetViewports(1, &dx.viewport);
  dx.commandList->RSSetScissorRects(1, &dx.scissorRect);
  dx.commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

  const float clearColor[4] = {red, green, blue, 1.0F};
  dx.commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

  dx.commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  dx.commandList->IASetVertexBuffers(0, 1, &dx.vertexBufferView);
  dx.commandList->DrawInstanced(3, 1, 0, 0);

  D3D12_RESOURCE_BARRIER toPresent = toRtv;
  toPresent.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
  toPresent.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
  dx.commandList->ResourceBarrier(1, &toPresent);

  ThrowIfFailed(dx.commandList->Close());

  ID3D12CommandList* lists[] = {dx.commandList.Get()};
  dx.queue->ExecuteCommandLists(1, lists);
  ThrowIfFailed(dx.swapChain->Present(1, 0));

  WaitForFrame(dx);
}

#if VISUALIZER_HAS_JUCE
class AudioLevelMeter final : public juce::AudioIODeviceCallback
{
public:
  struct InputDeviceEntry
  {
    juce::String typeName;
    juce::String deviceName;
    std::wstring displayName;
    std::wstring key;
  };

  bool start()
  {
    const juce::String error = m_deviceManager.initialise(2, 0, nullptr, true);
    if (error.isNotEmpty())
    {
      return false;
    }

    if (auto* device = m_deviceManager.getCurrentAudioDevice(); device != nullptr)
    {
      updateDeviceInfo(device);
    }

    m_deviceManager.addAudioCallback(this);
    return true;
  }

  ~AudioLevelMeter() override
  {
    m_deviceManager.removeAudioCallback(this);
  }

  [[nodiscard]] float rms() const noexcept { return m_rms.load(); }
  [[nodiscard]] float peak() const noexcept { return m_peak.load(); }
  [[nodiscard]] float lowBand() const noexcept { return m_low.load(); }
  [[nodiscard]] float midBand() const noexcept { return m_mid.load(); }
  [[nodiscard]] float highBand() const noexcept { return m_high.load(); }

  [[nodiscard]] std::wstring deviceName() const
  {
    std::lock_guard<std::mutex> lock(m_deviceMutex);
    return m_deviceName;
  }

  [[nodiscard]] bool hasActiveDevice() const
  {
    return m_deviceManager.getCurrentAudioDevice() != nullptr;
  }

  [[nodiscard]] std::vector<InputDeviceEntry> listInputDevices()
  {
    std::vector<InputDeviceEntry> devices;
    juce::OwnedArray<juce::AudioIODeviceType> types;
    m_deviceManager.createAudioDeviceTypes(types);

    for (auto* type : types)
    {
      if (type == nullptr)
      {
        continue;
      }

      type->scanForDevices();
      const juce::StringArray names = type->getDeviceNames(true);
      for (const auto& deviceName : names)
      {
        InputDeviceEntry entry;
        entry.typeName = type->getTypeName();
        entry.deviceName = deviceName;
        entry.displayName = toWide(entry.typeName) + L" - " + toWide(entry.deviceName);
        entry.key = makeDeviceKey(entry.typeName, entry.deviceName);
        devices.push_back(std::move(entry));
      }
    }

    return devices;
  }

  [[nodiscard]] int activeDeviceIndex(const std::vector<InputDeviceEntry>& devices) const
  {
    const std::wstring active = activeDeviceKey();
    for (std::size_t i = 0; i < devices.size(); ++i)
    {
      if (devices[i].key == active)
      {
        return static_cast<int>(i);
      }
    }

    return -1;
  }

  bool selectInputDevice(const InputDeviceEntry& entry)
  {
    if (m_deviceManager.getCurrentAudioDeviceType() != entry.typeName)
    {
      m_deviceManager.setCurrentAudioDeviceType(entry.typeName, true);
    }

    juce::AudioDeviceManager::AudioDeviceSetup setup{};
    m_deviceManager.getAudioDeviceSetup(setup);
    setup.inputDeviceName = entry.deviceName;
    setup.useDefaultInputChannels = false;
    if (setup.inputChannels.countNumberOfSetBits() == 0)
    {
      setup.inputChannels.setBit(0);
    }

    const juce::String err = m_deviceManager.setAudioDeviceSetup(setup, true);
    if (err.isNotEmpty())
    {
      return false;
    }

    if (auto* device = m_deviceManager.getCurrentAudioDevice(); device != nullptr)
    {
      updateDeviceInfo(device);
    }

    return true;
  }

  void audioDeviceAboutToStart(juce::AudioIODevice* device) override
  {
    if (device != nullptr)
    {
      updateDeviceInfo(device);
    }
  }

  void audioDeviceStopped() override {}

  void audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    const int numInputChannels,
    float* const* outputChannelData,
    const int numOutputChannels,
    const int numSamples,
    const juce::AudioIODeviceCallbackContext&) override
  {
    for (int ch = 0; ch < numOutputChannels; ++ch)
    {
      if (outputChannelData[ch] != nullptr)
      {
        juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);
      }
    }

    if (numInputChannels <= 0 || numSamples <= 0)
    {
      m_rms.store(0.0F);
      m_peak.store(0.0F);
      m_low.store(0.0F);
      m_mid.store(0.0F);
      m_high.store(0.0F);
      return;
    }

    double sumSquares = 0.0;
    float peak = 0.0F;

    for (int i = 0; i < numSamples; ++i)
    {
      float mono = 0.0F;
      int presentChannels = 0;

      for (int ch = 0; ch < numInputChannels; ++ch)
      {
        const float* channel = inputChannelData[ch];
        if (channel == nullptr)
        {
          continue;
        }

        const float sample = channel[i];
        mono += sample;
        ++presentChannels;

        const float mag = std::abs(sample);
        peak = (mag > peak) ? mag : peak;
        sumSquares += static_cast<double>(sample) * static_cast<double>(sample);
      }

      if (presentChannels > 0)
      {
        mono /= static_cast<float>(presentChannels);
        pushSampleForSpectrum(mono);
      }
    }

    const double denom = static_cast<double>(numSamples) * static_cast<double>(numInputChannels);
    const float rms = denom > 0.0 ? static_cast<float>(std::sqrt(sumSquares / denom)) : 0.0F;

    m_rms.store(rms);
    m_peak.store(peak);
  }

private:
  static constexpr int kFftOrder = 10;
  static constexpr int kFftSize = 1 << kFftOrder;

  static float normalizeBand(const float avg)
  {
    return juce::jlimit(0.0F, 1.0F, std::log1p(avg * 8.0F));
  }

  static std::wstring toWide(const juce::String& value)
  {
    return std::wstring(value.toWideCharPointer());
  }

  static std::wstring makeDeviceKey(const juce::String& typeName, const juce::String& deviceName)
  {
    return toWide(typeName) + L"|" + toWide(deviceName);
  }

  [[nodiscard]] std::wstring activeDeviceKey() const
  {
    std::lock_guard<std::mutex> lock(m_deviceMutex);
    return m_activeDeviceKey;
  }

  void updateDeviceInfo(juce::AudioIODevice* device)
  {
    if (device == nullptr)
    {
      return;
    }

    m_sampleRate.store(static_cast<float>(device->getCurrentSampleRate()));

    const juce::String typeName = m_deviceManager.getCurrentAudioDeviceType();
    const juce::String deviceName = device->getName();

    std::lock_guard<std::mutex> lock(m_deviceMutex);
    m_deviceName = toWide(deviceName);
    m_activeDeviceKey = makeDeviceKey(typeName, deviceName);
  }

  void pushSampleForSpectrum(float sample)
  {
    m_fifo[static_cast<std::size_t>(m_fifoIndex)] = sample;
    ++m_fifoIndex;

    if (m_fifoIndex < kFftSize)
    {
      return;
    }

    std::fill(m_fftData.begin(), m_fftData.end(), 0.0F);
    std::copy(m_fifo.begin(), m_fifo.end(), m_fftData.begin());
    m_window.multiplyWithWindowingTable(m_fftData.data(), kFftSize);
    m_fft.performFrequencyOnlyForwardTransform(m_fftData.data());
    m_fifoIndex = 0;

    const float sampleRate = m_sampleRate.load();
    if (sampleRate <= 0.0F)
    {
      return;
    }

    const float hzPerBin = sampleRate / static_cast<float>(kFftSize);
    float lowSum = 0.0F;
    float midSum = 0.0F;
    float highSum = 0.0F;
    int lowCount = 0;
    int midCount = 0;
    int highCount = 0;

    for (int bin = 1; bin < kFftSize / 2; ++bin)
    {
      const float hz = hzPerBin * static_cast<float>(bin);
      const float mag = m_fftData[static_cast<std::size_t>(bin)];

      if (hz < 200.0F)
      {
        lowSum += mag;
        ++lowCount;
      }
      else if (hz < 2000.0F)
      {
        midSum += mag;
        ++midCount;
      }
      else
      {
        highSum += mag;
        ++highCount;
      }
    }

    m_low.store(normalizeBand(lowCount > 0 ? lowSum / static_cast<float>(lowCount) : 0.0F));
    m_mid.store(normalizeBand(midCount > 0 ? midSum / static_cast<float>(midCount) : 0.0F));
    m_high.store(normalizeBand(highCount > 0 ? highSum / static_cast<float>(highCount) : 0.0F));
  }

  juce::AudioDeviceManager m_deviceManager;
  std::atomic<float> m_rms{0.0F};
  std::atomic<float> m_peak{0.0F};
  std::atomic<float> m_low{0.0F};
  std::atomic<float> m_mid{0.0F};
  std::atomic<float> m_high{0.0F};
  std::atomic<float> m_sampleRate{48000.0F};

  mutable std::mutex m_deviceMutex;
  std::wstring m_deviceName = L"Unknown";
  std::wstring m_activeDeviceKey;

  juce::dsp::FFT m_fft{kFftOrder};
  juce::dsp::WindowingFunction<float> m_window{kFftSize, juce::dsp::WindowingFunction<float>::hann};
  std::array<float, kFftSize> m_fifo{};
  std::array<float, static_cast<std::size_t>(kFftSize) * 2> m_fftData{};
  int m_fifoIndex = 0;
};

constexpr UINT kShowControlsMenuId = 41999;
constexpr UINT kAnimationFractalMenuId = 43000;
constexpr UINT kAnimationShaded3DMenuId = 43001;
constexpr UINT kAnimationText3DMenuId = 43002;
constexpr UINT kInputDeviceMenuBase = 42000;
constexpr UINT kInputDeviceMenuLimit = 512;

struct DeviceMenuState
{
  HMENU menuBar = nullptr;
  HMENU settingsMenu = nullptr;
  HMENU inputDeviceMenu = nullptr;
  HMENU animationTypeMenu = nullptr;
  int animationType = 0;
  std::vector<AudioLevelMeter::InputDeviceEntry> entries;
};

DeviceMenuState CreateDeviceMenu(HWND hwnd)
{
  DeviceMenuState state{};
  state.menuBar = CreateMenu();
  state.settingsMenu = CreatePopupMenu();
  state.inputDeviceMenu = CreatePopupMenu();
  state.animationTypeMenu = CreatePopupMenu();

  AppendMenuW(state.animationTypeMenu, MF_STRING | MF_CHECKED, kAnimationFractalMenuId, L"Fractal");
  AppendMenuW(state.animationTypeMenu, MF_STRING, kAnimationShaded3DMenuId, L"Shaded 3D Object");
  AppendMenuW(state.animationTypeMenu, MF_STRING, kAnimationText3DMenuId, L"3D Text");

  AppendMenuW(state.settingsMenu, MF_STRING, kShowControlsMenuId, L"Show Controls");
  AppendMenuW(state.settingsMenu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(state.settingsMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(state.animationTypeMenu), L"Animation Type");
  AppendMenuW(state.settingsMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(state.inputDeviceMenu), L"Input Device");
  AppendMenuW(state.menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(state.settingsMenu), L"Settings");
  SetMenu(hwnd, state.menuBar);

  return state;
}

void RefreshInputDeviceMenu(HWND hwnd, DeviceMenuState& menuState, AudioLevelMeter& meter)
{
  while (GetMenuItemCount(menuState.inputDeviceMenu) > 0)
  {
    DeleteMenu(menuState.inputDeviceMenu, 0, MF_BYPOSITION);
  }

  menuState.entries = meter.listInputDevices();

  if (menuState.entries.empty())
  {
    AppendMenuW(menuState.inputDeviceMenu, MF_STRING | MF_GRAYED, kInputDeviceMenuBase, L"No input devices found");
    DrawMenuBar(hwnd);
    return;
  }

  const int selectedIndex = meter.activeDeviceIndex(menuState.entries);
  const std::size_t count = (menuState.entries.size() > kInputDeviceMenuLimit)
                              ? static_cast<std::size_t>(kInputDeviceMenuLimit)
                              : menuState.entries.size();

  for (std::size_t i = 0; i < count; ++i)
  {
    UINT flags = MF_STRING;
    if (static_cast<int>(i) == selectedIndex)
    {
      flags |= MF_CHECKED;
    }

    AppendMenuW(
      menuState.inputDeviceMenu,
      flags,
      kInputDeviceMenuBase + static_cast<UINT>(i),
      menuState.entries[i].displayName.c_str());
  }

  DrawMenuBar(hwnd);
}

void UpdateAnimationTypeMenu(HWND hwnd, DeviceMenuState& menuState)
{
  CheckMenuItem(menuState.animationTypeMenu, kAnimationFractalMenuId, MF_BYCOMMAND | (menuState.animationType == 0 ? MF_CHECKED : MF_UNCHECKED));
  CheckMenuItem(menuState.animationTypeMenu, kAnimationShaded3DMenuId, MF_BYCOMMAND | (menuState.animationType == 1 ? MF_CHECKED : MF_UNCHECKED));
  CheckMenuItem(menuState.animationTypeMenu, kAnimationText3DMenuId, MF_BYCOMMAND | (menuState.animationType == 2 ? MF_CHECKED : MF_UNCHECKED));
  DrawMenuBar(hwnd);
}
bool HandleInputDeviceCommand(HWND hwnd, DeviceMenuState& menuState, AudioLevelMeter& meter, ControlPanelState& controlPanel, UINT commandId)
{
  if (commandId == kShowControlsMenuId)
  {
    ShowWindow(controlPanel.window, SW_SHOW);
    SetForegroundWindow(controlPanel.window);
    return true;
  }

  if (commandId == kAnimationFractalMenuId || commandId == kAnimationShaded3DMenuId || commandId == kAnimationText3DMenuId)
  {
    menuState.animationType = (commandId == kAnimationFractalMenuId) ? 0 : ((commandId == kAnimationShaded3DMenuId) ? 1 : 2);
    UpdateAnimationTypeMenu(hwnd, menuState);
    return true;
  }

  if (commandId < kInputDeviceMenuBase)
  {
    return false;
  }

  const UINT relative = commandId - kInputDeviceMenuBase;
  if (relative >= menuState.entries.size())
  {
    return false;
  }

  const bool changed = meter.selectInputDevice(menuState.entries[relative]);
  RefreshInputDeviceMenu(hwnd, menuState, meter);

  if (!changed)
  {
    MessageBoxW(hwnd, L"Failed to switch input device.", L"Visualizer", MB_OK | MB_ICONWARNING);
  }

  return true;
}
#endif

float SmoothLevel(const float current, const float target, const float dt)
{
  constexpr float attackSeconds = 0.025F;
  constexpr float releaseSeconds = 0.18F;

  const float tau = (target > current) ? attackSeconds : releaseSeconds;
  const float alpha = 1.0F - std::exp(-dt / tau);
  return current + (target - current) * alpha;
}


std::array<unsigned char, 7> GlyphRows(const wchar_t ch)
{
  switch (::towupper(ch))
  {
  case L'A': return {14,17,17,31,17,17,17};
  case L'B': return {30,17,17,30,17,17,30};
  case L'C': return {14,17,16,16,16,17,14};
  case L'D': return {30,17,17,17,17,17,30};
  case L'E': return {31,16,16,30,16,16,31};
  case L'F': return {31,16,16,30,16,16,16};
  case L'G': return {14,17,16,23,17,17,14};
  case L'H': return {17,17,17,31,17,17,17};
  case L'I': return {14,4,4,4,4,4,14};
  case L'J': return {7,2,2,2,18,18,12};
  case L'K': return {17,18,20,24,20,18,17};
  case L'L': return {16,16,16,16,16,16,31};
  case L'M': return {17,27,21,21,17,17,17};
  case L'N': return {17,25,21,19,17,17,17};
  case L'O': return {14,17,17,17,17,17,14};
  case L'P': return {30,17,17,30,16,16,16};
  case L'Q': return {14,17,17,17,21,18,13};
  case L'R': return {30,17,17,30,20,18,17};
  case L'S': return {15,16,16,14,1,1,30};
  case L'T': return {31,4,4,4,4,4,4};
  case L'U': return {17,17,17,17,17,17,14};
  case L'V': return {17,17,17,17,17,10,4};
  case L'W': return {17,17,17,21,21,21,10};
  case L'X': return {17,17,10,4,10,17,17};
  case L'Y': return {17,17,10,4,4,4,4};
  case L'Z': return {31,1,2,4,8,16,31};
  case L'0': return {14,17,19,21,25,17,14};
  case L'1': return {4,12,4,4,4,4,14};
  case L'2': return {14,17,1,2,4,8,31};
  case L'3': return {30,1,1,14,1,1,30};
  case L'4': return {2,6,10,18,31,2,2};
  case L'5': return {31,16,16,30,1,1,30};
  case L'6': return {14,16,16,30,17,17,14};
  case L'7': return {31,1,2,4,8,8,8};
  case L'8': return {14,17,17,14,17,17,14};
  case L'9': return {14,17,17,15,1,1,14};
  case L' ': return {0,0,0,0,0,0,0};
  default: return {31,17,21,21,21,17,31};
  }
}

void BuildTextVoxels(SceneConstants& scene, const std::wstring& input)
{
  std::fill(scene.textVoxels.begin(), scene.textVoxels.end(), 0.0F);

  std::wstring text = input;
  if (text.empty())
  {
    text = L"TEXT";
  }
  if (text.size() > 16)
  {
    text.resize(16);
  }

  const float glyphScale = 0.13F;
  const float charAdvance = 6.0F * glyphScale;
  const float totalWidth = static_cast<float>(text.size()) * charAdvance;

  int outIndex = 0;
  for (std::size_t ci = 0; ci < text.size() && outIndex < kMaxTextVoxels; ++ci)
  {
    const auto rows = GlyphRows(text[ci]);
    for (int y = 0; y < 7 && outIndex < kMaxTextVoxels; ++y)
    {
      const unsigned char row = rows[static_cast<std::size_t>(y)];
      for (int x = 0; x < 5 && outIndex < kMaxTextVoxels; ++x)
      {
        if (((row >> (4 - x)) & 1U) == 0U)
        {
          continue;
        }

        const float px = -0.5F * totalWidth + static_cast<float>(ci) * charAdvance + static_cast<float>(x) * glyphScale;
        const float py = (3.0F - static_cast<float>(y)) * glyphScale;
        const float pz = 0.0F;

        const std::size_t base = static_cast<std::size_t>(outIndex) * 4U;
        scene.textVoxels[base + 0] = px;
        scene.textVoxels[base + 1] = py;
        scene.textVoxels[base + 2] = pz;
        scene.textVoxels[base + 3] = glyphScale * 0.42F;
        ++outIndex;
      }
    }
  }

  scene.textVoxelCount = static_cast<float>(outIndex > 0 ? outIndex : 1);
}

float Clamp01(float v)
{
  return (v < 0.0F) ? 0.0F : ((v > 1.0F) ? 1.0F : v);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
  constexpr wchar_t kWindowClass[] = L"VisualizerWindowClass";

  WNDCLASSW wc{};
  wc.lpfnWndProc = WindowProc;
  wc.hInstance = instance;
  wc.lpszClassName = kWindowClass;
  RegisterClassW(&wc);

  HWND hwnd = CreateWindowExW(
    0,
    kWindowClass,
    L"Visualizer App",
    WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT,
    CW_USEDEFAULT,
    1600,
    900,
    nullptr,
    nullptr,
    instance,
    nullptr);

  if (hwnd == nullptr)
  {
    return 1;
  }

  ShowWindow(hwnd, SW_SHOW);

  INITCOMMONCONTROLSEX icc{};
  icc.dwSize = sizeof(icc);
  icc.dwICC = ICC_BAR_CLASSES | ICC_WIN95_CLASSES;
  InitCommonControlsEx(&icc);

  ControlPanelState controlPanel{};
  CreateControlPanelWindow(instance, controlPanel);

#if VISUALIZER_HAS_JUCE
  juce::ScopedJuceInitialiser_GUI juceInit;
  AudioLevelMeter meter;
  meter.start();

  DeviceMenuState menuState = CreateDeviceMenu(hwnd);
  RefreshInputDeviceMenu(hwnd, menuState, meter);
  UpdateAnimationTypeMenu(hwnd, menuState);
#endif

  DxState dx = CreateDx12(hwnd);

  auto previous = std::chrono::steady_clock::now();
  const auto appStart = previous;
  auto fpsStart = previous;
  int frames = 0;

  float smoothedRms = 0.0F;
  float smoothedLow = 0.0F;
  float smoothedMid = 0.0F;
  float smoothedHigh = 0.0F;

  MSG msg{};
  while (msg.message != WM_QUIT)
  {
    if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
#if VISUALIZER_HAS_JUCE
      if (msg.message == WM_COMMAND)
      {
        const UINT commandId = LOWORD(msg.wParam);
        if (HandleInputDeviceCommand(hwnd, menuState, meter, controlPanel, commandId))
        {
          continue;
        }
      }
#endif
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
      continue;
    }

    const auto now = std::chrono::steady_clock::now();
    const float dt = std::chrono::duration<float>(now - previous).count();
    previous = now;

#if VISUALIZER_HAS_JUCE
    const bool audioReady = meter.hasActiveDevice();
    const float seconds = std::chrono::duration<float>(now - appStart).count();
    const float fallback = 0.25F + 0.2F * std::sin(seconds * 1.4F);

    const float targetRms = audioReady ? meter.rms() : fallback;
    const float targetLow = audioReady ? meter.lowBand() : fallback;
    const float targetMid = audioReady ? meter.midBand() : fallback;
    const float targetHigh = audioReady ? meter.highBand() : fallback;
#else
    const float seconds = std::chrono::duration<float>(now - appStart).count();
    const float targetRms = 0.25F + 0.2F * std::sin(seconds * 1.4F);
    const float targetLow = 0.3F + 0.2F * std::sin(seconds * 1.1F);
    const float targetMid = 0.3F + 0.2F * std::sin(seconds * 1.8F);
    const float targetHigh = 0.3F + 0.2F * std::sin(seconds * 2.6F);
#endif

    smoothedRms = SmoothLevel(smoothedRms, targetRms, dt);
    smoothedLow = SmoothLevel(smoothedLow, targetLow, dt);
    smoothedMid = SmoothLevel(smoothedMid, targetMid, dt);
    smoothedHigh = SmoothLevel(smoothedHigh, targetHigh, dt);

    const float red = 0.03F + 0.18F * Clamp01(smoothedLow * 2.5F);
    const float green = 0.03F + 0.18F * Clamp01(smoothedMid * 2.5F);
    const float blue = 0.05F + 0.22F * Clamp01(smoothedHigh * 2.5F);

    SceneConstants scene{};
    scene.time = seconds;
    scene.zoom = Clamp01(0.30F + smoothedRms * 1.8F * controlPanel.controls.rmsSensitivity);
    scene.warp = Clamp01((0.25F + smoothedHigh * 2.2F * controlPanel.controls.trebleSensitivity) * controlPanel.controls.warpAmount);
    scene.intensity = Clamp01((0.45F + (smoothedLow + smoothedMid + smoothedHigh) * 0.85F) * controlPanel.controls.audioInfluence);
    scene.bass = Clamp01(smoothedLow * 1.4F * controlPanel.controls.bassSensitivity);
    scene.mid = Clamp01(smoothedMid * 1.4F * controlPanel.controls.midSensitivity);
    scene.treble = Clamp01(smoothedHigh * 1.4F * controlPanel.controls.trebleSensitivity);
    scene.rotation = Clamp01((0.10F + smoothedMid * 1.2F * controlPanel.controls.midSensitivity + smoothedHigh * 0.6F * controlPanel.controls.trebleSensitivity) * controlPanel.controls.rotationSpeed);
    scene.colorSpeed = controlPanel.controls.colorSpeed;
    scene.rotationSpeed = controlPanel.controls.rotationSpeed;
    scene.zoomAmount = controlPanel.controls.zoomAmount;
    scene.audioInfluence = controlPanel.controls.audioInfluence;
    scene.objectCount = static_cast<float>(controlPanel.controls.objectCount);
    scene.hairAmount = controlPanel.controls.hairAmount;
    BuildTextVoxels(scene, controlPanel.controls.textInput);
#if VISUALIZER_HAS_JUCE
    scene.animationType = static_cast<float>(menuState.animationType);
#else
    scene.animationType = 0.0F;
#endif

    RenderFrame(dx, red, green, blue, scene);

    ++frames;
    const float fpsElapsed = std::chrono::duration<float>(now - fpsStart).count();
    if (fpsElapsed >= 0.5F)
    {
      const float fps = static_cast<float>(frames) / fpsElapsed;
      wchar_t title[256] = {};
#if VISUALIZER_HAS_JUCE
      std::swprintf(
        title,
        std::size(title),
        L"Visualizer | FPS %.1f | RMS %.3f Peak %.3f | L %.2f M %.2f H %.2f | %s",
        fps,
        meter.rms(),
        meter.peak(),
        meter.lowBand(),
        meter.midBand(),
        meter.highBand(),
        meter.hasActiveDevice() ? meter.deviceName().c_str() : L"No active input (use Settings > Input Device)");
#else
      std::swprintf(title, std::size(title), L"Visualizer | FPS %.1f | Audio fallback", fps);
#endif
      SetWindowTextW(hwnd, title);
      fpsStart = now;
      frames = 0;
    }
  }

  if (dx.constantBuffer != nullptr)
  {
    dx.constantBuffer->Unmap(0, nullptr);
  }

  if (dx.fenceEvent != nullptr)
  {
    CloseHandle(dx.fenceEvent);
  }

  return 0;
}

































































