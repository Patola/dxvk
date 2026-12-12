#include <atomic>

#include "d3d11_include.h"

/*
 * Windows.Graphics.DirectX.Direct3D11 interop (windows.graphics.directx.direct3d11.interop.h):
 * CreateDirect3D11SurfaceFromDXGISurface and CreateDirect3D11DeviceFromDXGIDevice wrap a DXGI
 * object for WinRT APIs, which get it back through IDirect3DDxgiInterfaceAccess. Media players
 * in frame server mode, for example, take their destination textures that way.
 */

/* The WinRT interfaces, declared here to keep the d3d11 headers free of WinRT. */
MIDL_INTERFACE("af86e2e0-b12d-4c6a-9c5a-d7aa65101e90")
IDxvkInspectable : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetIids(ULONG* pIidCount, IID** ppIids) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetRuntimeClassName(void** pClassName) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetTrustLevel(int* pTrustLevel) = 0;
};

struct DxvkDirect3DSurfaceDescription {
  INT32 Width;
  INT32 Height;
  INT32 Format;           /* DirectXPixelFormat, numerically a DXGI_FORMAT */
  INT32 SampleCount;      /* Direct3DMultisampleDescription */
  INT32 SampleQuality;
};

MIDL_INTERFACE("0bf4a146-13c1-4694-bee3-7abf15eaf586")
IDxvkDirect3DSurface : public IDxvkInspectable {
  virtual HRESULT STDMETHODCALLTYPE get_Description(DxvkDirect3DSurfaceDescription* pValue) = 0;
};

MIDL_INTERFACE("a37624ab-8d5f-4650-9d3e-9eae3d9bc670")
IDxvkDirect3DDevice : public IDxvkInspectable {
  virtual HRESULT STDMETHODCALLTYPE Trim() = 0;
};

MIDL_INTERFACE("30d5a829-7fa4-4026-83bb-d75bae4ea99e")
IDxvkClosable : public IDxvkInspectable {
  virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};

MIDL_INTERFACE("a9b3d012-3df2-4ee3-b8d1-8695f457d3c1")
IDxvkDirect3DDxgiInterfaceAccess : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetInterface(REFIID riid, void** ppv) = 0;
};

MIDL_INTERFACE("94ea2b94-e9cc-49e0-c0ff-ee64ca8f5b90")
IDxvkAgileObject : public IUnknown { };

#ifndef _MSC_VER
__CRT_UUID_DECL(IDxvkInspectable,                 0xaf86e2e0,0xb12d,0x4c6a,0x9c,0x5a,0xd7,0xaa,0x65,0x10,0x1e,0x90);
__CRT_UUID_DECL(IDxvkDirect3DSurface,             0x0bf4a146,0x13c1,0x4694,0xbe,0xe3,0x7a,0xbf,0x15,0xea,0xf5,0x86);
__CRT_UUID_DECL(IDxvkDirect3DDevice,              0xa37624ab,0x8d5f,0x4650,0x9d,0x3e,0x9e,0xae,0x3d,0x9b,0xc6,0x70);
__CRT_UUID_DECL(IDxvkClosable,                    0x30d5a829,0x7fa4,0x4026,0x83,0xbb,0xd7,0x5b,0xae,0x4e,0xa9,0x9e);
__CRT_UUID_DECL(IDxvkDirect3DDxgiInterfaceAccess, 0xa9b3d012,0x3df2,0x4ee3,0xb8,0xd1,0x86,0x95,0xf4,0x57,0xd3,0xc1);
__CRT_UUID_DECL(IDxvkAgileObject,                 0x94ea2b94,0xe9cc,0x49e0,0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90);
#endif

#define RO_E_CLOSED_DXVK ((HRESULT)0x80000013)

namespace dxvk {

  /**
   * \brief WinRT wrapper of a DXGI object
   *
   * \tparam Base The WinRT interface: IDirect3DSurface or IDirect3DDevice
   * \tparam Dxgi The wrapped DXGI interface
   */
  template<typename Base, typename Dxgi>
  class D3D11WinRTObject : public Base, public IDxvkDirect3DDxgiInterfaceAccess, public IDxvkClosable {

  public:

    D3D11WinRTObject(Dxgi* pObject)
    : m_object(pObject) {
      m_object->AddRef();
    }

    virtual ~D3D11WinRTObject() {
      if (m_object)
        m_object->Release();
    }

    ULONG STDMETHODCALLTYPE AddRef() {
      return ++m_refCount;
    }

    ULONG STDMETHODCALLTYPE Release() {
      ULONG refCount = --m_refCount;
      if (!refCount)
        delete this;
      return refCount;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) {
      if (!ppvObject)
        return E_POINTER;

      *ppvObject = nullptr;

      if (riid == __uuidof(IUnknown)
       || riid == __uuidof(IDxvkInspectable)
       || riid == __uuidof(IDxvkAgileObject)
       || riid == __uuidof(Base))
        *ppvObject = static_cast<Base*>(this);
      else if (riid == __uuidof(IDxvkDirect3DDxgiInterfaceAccess))
        *ppvObject = static_cast<IDxvkDirect3DDxgiInterfaceAccess*>(this);
      else if (riid == __uuidof(IDxvkClosable))
        *ppvObject = static_cast<IDxvkClosable*>(this);
      else
        return E_NOINTERFACE;

      AddRef();
      return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetIids(ULONG* pIidCount, IID** ppIids) {
      return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetRuntimeClassName(void** pClassName) {
      return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetTrustLevel(int* pTrustLevel) {
      if (!pTrustLevel)
        return E_POINTER;
      *pTrustLevel = 0; /* BaseTrust */
      return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetInterface(REFIID riid, void** ppv) {
      if (!ppv)
        return E_POINTER;
      *ppv = nullptr;
      if (!m_object)
        return RO_E_CLOSED_DXVK;
      return m_object->QueryInterface(riid, ppv);
    }

    HRESULT STDMETHODCALLTYPE Close() {
      if (m_object) {
        m_object->Release();
        m_object = nullptr;
      }
      return S_OK;
    }

  protected:

    std::atomic<ULONG> m_refCount = { 1u };
    Dxgi*              m_object;

  };


  class D3D11WinRTSurface : public D3D11WinRTObject<IDxvkDirect3DSurface, IDXGISurface> {

  public:

    D3D11WinRTSurface(IDXGISurface* pSurface)
    : D3D11WinRTObject(pSurface) { }

    HRESULT STDMETHODCALLTYPE get_Description(DxvkDirect3DSurfaceDescription* pValue) {
      DXGI_SURFACE_DESC desc;

      if (!pValue)
        return E_POINTER;
      if (!m_object)
        return RO_E_CLOSED_DXVK;

      HRESULT hr = m_object->GetDesc(&desc);
      if (FAILED(hr))
        return hr;

      pValue->Width = desc.Width;
      pValue->Height = desc.Height;
      pValue->Format = desc.Format;
      pValue->SampleCount = desc.SampleDesc.Count;
      pValue->SampleQuality = desc.SampleDesc.Quality;
      return S_OK;
    }

  };


  class D3D11WinRTDevice : public D3D11WinRTObject<IDxvkDirect3DDevice, IDXGIDevice> {

  public:

    D3D11WinRTDevice(IDXGIDevice* pDevice)
    : D3D11WinRTObject(pDevice) { }

    HRESULT STDMETHODCALLTYPE Trim() {
      if (!m_object)
        return RO_E_CLOSED_DXVK;

      IDXGIDevice3* device3 = nullptr;
      if (SUCCEEDED(m_object->QueryInterface(__uuidof(IDXGIDevice3), reinterpret_cast<void**>(&device3)))) {
        device3->Trim();
        device3->Release();
      }
      return S_OK;
    }

  };

}


extern "C" {
  using namespace dxvk;

  DLLEXPORT HRESULT __stdcall CreateDirect3D11SurfaceFromDXGISurface(
          IDXGISurface*       pDxgiSurface,
          IUnknown**          ppGraphicsSurface) {
    if (!ppGraphicsSurface)
      return E_POINTER;

    *ppGraphicsSurface = nullptr;

    if (!pDxgiSurface)
      return E_INVALIDARG;

    *ppGraphicsSurface = static_cast<IDxvkDirect3DSurface*>(new D3D11WinRTSurface(pDxgiSurface));
    return S_OK;
  }


  DLLEXPORT HRESULT __stdcall CreateDirect3D11DeviceFromDXGIDevice(
          IDXGIDevice*        pDxgiDevice,
          IUnknown**          ppGraphicsDevice) {
    if (!ppGraphicsDevice)
      return E_POINTER;

    *ppGraphicsDevice = nullptr;

    if (!pDxgiDevice)
      return E_INVALIDARG;

    *ppGraphicsDevice = static_cast<IDxvkDirect3DDevice*>(new D3D11WinRTDevice(pDxgiDevice));
    return S_OK;
  }

}
