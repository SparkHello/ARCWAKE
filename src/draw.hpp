#pragma once
#include "base.hpp"
#include "shaders.hpp"

struct Draw {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> buffer,atlas;
    ComPtr<ID3D11RenderTargetView> output;
    ComPtr<ID3D11ShaderResourceView> glyphView;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> vbuffer;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11RasterizerState> raster;
    struct Shape{float x=0,y=0,r=0,t=0;};
    struct Vert{V p,uv;C c;Shape h;V fx;};
    static constexpr int cap=196608, atlasDim=2048, cell=160;
    vector<Vert> vertices;
    V offset{};
    float opacity=1;
    int width=1280,height=720;
    HDC dc=nullptr;
    uint32_t* dib=nullptr;
    HBITMAP bmp=nullptr;
    HGDIOBJ oldbmp=nullptr,oldfont=nullptr;
    HFONT fonts[3][3]{};
    struct Glyph{float u,v,w,h,advance,dy;};
    std::map<int,Glyph> glyphs;
    int penX=1,penY=1,row=0;
    bool software=false;
    ~Draw(){
        if(dc){SelectObject(dc,oldbmp);SelectObject(dc,oldfont);DeleteDC(dc);}
        if(bmp)DeleteObject(bmp);
        for(auto& a:fonts)for(auto f:a)if(f)DeleteObject(f);
    }
    void init(HWND win){
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferDesc.Width=width;sd.BufferDesc.Height=height;sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.SampleDesc.Count=1;
        sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=2;
        sd.OutputWindow=win;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
                &sd,swap.GetAddressOf(),device.GetAddressOf(),nullptr,ctx.GetAddressOf());};
        if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){
            software=true;ensure(create(D3D_DRIVER_TYPE_WARP),"D3D11 WARP");}
        note(software?"D3D11 WARP":"D3D11 hardware");
        ensure(swap->GetBuffer(0,IID_PPV_ARGS(buffer.GetAddressOf())),"Back buffer");
        ensure(device->CreateRenderTargetView(buffer.Get(),nullptr,&output),"RTV");
        ComPtr<IDXGIFactory> factory;
        if(SUCCEEDED(swap->GetParent(IID_PPV_ARGS(factory.GetAddressOf()))))factory->MakeWindowAssociation(win,DXGI_MWA_NO_ALT_ENTER);
        auto compile=[&](const char* fn,const char* ver){
            ComPtr<ID3DBlob> code,msg;
            auto hr=D3DCompile(shaderText,strlen(shaderText),"arc",nullptr,nullptr,fn,ver,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&msg);
            if(FAILED(hr)&&msg)throw std::runtime_error(static_cast<const char*>(msg->GetBufferPointer()));
            ensure(hr,"Shader");return code;};
        auto a=compile("vs","vs_4_0"),b=compile("ps","ps_4_0");
        ensure(device->CreateVertexShader(a->GetBufferPointer(),a->GetBufferSize(),nullptr,&vs),"VS");
        ensure(device->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&ps),"PS");
        D3D11_INPUT_ELEMENT_DESC desc[]={
          {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
          {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0},
          {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
          {"TEXCOORD",1,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
          {"TEXCOORD",2,DXGI_FORMAT_R32G32_FLOAT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ensure(device->CreateInputLayout(desc,5,a->GetBufferPointer(),a->GetBufferSize(),&layout),"Layout");
        D3D11_BUFFER_DESC vd{};vd.ByteWidth=cap*sizeof(Vert);vd.Usage=D3D11_USAGE_DYNAMIC;
        vd.BindFlags=D3D11_BIND_VERTEX_BUFFER;vd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        ensure(device->CreateBuffer(&vd,nullptr,&vbuffer),"Batch");
        D3D11_TEXTURE2D_DESC tex{};tex.Width=tex.Height=atlasDim;tex.MipLevels=tex.ArraySize=tex.SampleDesc.Count=1;
        tex.Format=DXGI_FORMAT_R8_UNORM;tex.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        ensure(device->CreateTexture2D(&tex,nullptr,&atlas),"Font");
        ensure(device->CreateShaderResourceView(atlas.Get(),nullptr,&glyphView),"Font SRV");
        D3D11_SAMPLER_DESC sp{};sp.AddressU=sp.AddressV=sp.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        sp.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;sp.ComparisonFunc=D3D11_COMPARISON_ALWAYS;
        ensure(device->CreateSamplerState(&sp,&sampler),"Sampler");
        D3D11_BLEND_DESC blendDesc{};auto& r=blendDesc.RenderTarget[0];
        r.BlendEnable=TRUE;r.SrcBlend=r.SrcBlendAlpha=D3D11_BLEND_ONE;
        r.DestBlend=r.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        r.BlendOp=r.BlendOpAlpha=D3D11_BLEND_OP_ADD;r.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        ensure(device->CreateBlendState(&blendDesc,&blend),"Blend");
        D3D11_RASTERIZER_DESC rs{};rs.CullMode=D3D11_CULL_NONE;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=TRUE;
        ensure(device->CreateRasterizerState(&rs,&raster),"Raster");
        vertices.reserve(cap);
        dc=CreateCompatibleDC(nullptr);BITMAPINFO bi{};auto& h=bi.bmiHeader;
        h.biSize=sizeof(h);h.biWidth=cell;h.biHeight=-cell;h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&dib,nullptr,0);
        if(!dc||!bmp)throw std::runtime_error("GDI text initialization");
        oldbmp=SelectObject(dc,bmp);oldfont=GetCurrentObject(dc,OBJ_FONT);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
    }
    void flush(){
        if(vertices.empty())return;
        D3D11_MAPPED_SUBRESOURCE m{};ensure(ctx->Map(vbuffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Map batch");
        memcpy(m.pData,vertices.data(),vertices.size()*sizeof(Vert));ctx->Unmap(vbuffer.Get(),0);
        D3D11_VIEWPORT vp{0,0,W,H,0,1};ctx->RSSetViewports(1,&vp);ctx->RSSetState(raster.Get());
        ctx->OMSetRenderTargets(1,output.GetAddressOf(),nullptr);ctx->OMSetBlendState(blend.Get(),nullptr,~0u);
        UINT stride=sizeof(Vert),zero=0;
        ctx->IASetVertexBuffers(0,1,vbuffer.GetAddressOf(),&stride,&zero);
        ctx->IASetInputLayout(layout.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->PSSetShaderResources(0,1,glyphView.GetAddressOf());ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
        ctx->Draw(UINT(vertices.size()),0);vertices.clear();
    }
    void quad(V a,V b,V c,V d,V uv1,V uv2,C col,Shape h,V fx){
        if(col.a<=.001f)return;
        if(vertices.size()+6>cap)flush();
        col.a*=opacity;
        Vert A{a+offset,uv1,col,h,fx},B{b+offset,{uv2.x,uv1.y},col,h,fx},
             D{d+offset,{uv1.x,uv2.y},col,h,fx},E{c+offset,uv2,col,h,fx};
        vertices.insert(vertices.end(),{A,B,E,A,E,D});
    }
    void sky(float t,bool menu,V parallax){
        quad({0,0},{W,0},{W,H},{0,H},{0,0},{W,H},ice,{t,menu?1.f:0.f,parallax.x,parallax.y},{4,0});
    }
    void tri(V a,V b,V c,C col){
        if(vertices.size()+3>cap)flush();
        col.a*=opacity;
        vertices.insert(vertices.end(),{{a+offset,{},col,{},{}},{b+offset,{},col,{},{}},{c+offset,{},col,{},{}}});
    }
    void solid(V a,V b,V c,V d,C col){quad(a,b,c,d,{},{},col,{},{0,0});}
    void shape(V p,V u,V r,C c,float radius=0,float th=0,float add=0){
        V e=r+V{1.4f,1.4f},a=u*e.x,b=u.side()*e.y;
        quad(p-a-b,p+a-b,p+a+b,p-a+b,-e,e,c,{r.x,r.y,radius,th},{1,add});
    }
    void rect(float x,float y,float w,float h,C c,float r=0,float th=0){
        if(w<=0||h<=0)return;
        shape({x+w/2,y+h/2},{1,0},{w/2,h/2},c,min(r,min(w,h)/2),th);
    }
    void disk(V p,float r,C c,float th=0){if(r>0)shape(p,{1,0},{r,r},c,r,th);}
    void line(V a,V b,float t,C c){
        V delta=b-a;float l=delta.len();
        if(l<.01f)return;
        shape((a+b)*.5f,delta/l,{(l+t)*.5f,t*.5f},c,t*.5f);
    }
    void glow(V p,float r,C c,float ry=0,V u={1,0}){
        V a=u*r,b=u.side()*(ry>0?ry:r);
        quad(p-a-b,p+a-b,p+a+b,p-a+b,{-1,-1},{1,1},c,{},{2,1});
    }
    void beam(V a,V b,float size,C c){
        V d=b-a;
        glow((a+b)*.5f,d.len()*.8f+size,c,size,d.unit());
    }
    void arc(V p,float r,float a,float angle,float t,C c,int n=0){
        if(n==0)n=clamp(int(fabsf(angle)*sqrtf(r)*.78f),3,144);
        V prev=p+dir(a)*r;
        for(int i=1;i<=n;++i){V next=p+dir(a+angle*i/n)*r;line(prev,next,t,c);prev=next;}
    }
    void poly(V p,int n,float r,float a,C c,float th){
        if(th>0){arc(p,r,a,TAU,th,c,n);return;}
        for(int i=0;i<n;++i)tri(p,p+dir(a+TAU*i/n)*r,p+dir(a+TAU*(i+1)/n)*r,c);
    }
    // Typeface 0 for display, 1 for numeric readouts. CJK uses the system UI font.
    Glyph get(wchar_t ch,int bucket,int face){
        if(ch>=0x2e80||ch==L'·'||ch==L'—')face=2;
        int key=int(ch)+65536*(face+3*bucket);
        auto hit=glyphs.find(key);if(hit!=glyphs.end())return hit->second;
        int sizes[]={32,56,104};int size=sizes[bucket];
        auto& f=fonts[bucket][face];
        if(!f)f=CreateFontW(-size,0,0,0,face==2?FW_SEMIBOLD:FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
            face==2?L"Microsoft YaHei UI":(face==1?L"Consolas":L"Bahnschrift"));
        SelectObject(dc,f);SIZE sz{};
        GetTextExtentPoint32W(dc,&ch,1,&sz);
        int w=min(int(sz.cx)+10,cell),h=min(int(sz.cy)+6,cell);
        memset(dib,0,sizeof(uint32_t)*cell*cell);
        TextOutW(dc,5,3,&ch,1);GdiFlush();
        std::array<uint8_t,cell*cell> data;
        for(int j=0;j<h;j++)for(int i=0;i<w;i++)data[j*w+i]=uint8_t(dib[j*cell+i]&255);
        if(penX+w>atlasDim){penX=1;penY+=row+1;row=0;}
        if(penY+h>atlasDim){flush();glyphs.clear();penY=penX=1;row=0;}
        D3D11_BOX dest{UINT(penX),UINT(penY),0,UINT(penX+w),UINT(penY+h),1};
        ctx->UpdateSubresource(atlas.Get(),0,&dest,data.data(),w,0);
        Glyph g{float(penX),float(penY),float(w),float(h),float(sz.cx),float(h)/2};
        penX+=w+1;row=max(row,h);
        return glyphs[key]=g;
    }
    float text(float x,float y,const wstring& s,float size,C c,float anchor=0,float tracking=0,int face=0,float slant=0){
        int tier=size>46?2:(size>24?1:0);
        float scale=size/(tier==0?32.f:(tier==1?56.f:104.f));
        float width=0;
        for(auto ch:s)width+=get(ch,tier,face).advance*scale+tracking;
        if(!s.empty())width-=tracking;
        x-=width*anchor;
        for(auto ch:s){
            auto g=get(ch,tier,face);float top=y-g.dy*scale,bottom=top+g.h*scale;
            float l=x-5*scale,r=l+g.w*scale,k=g.h*scale*slant*.5f;
            if(ch!=L' ')quad({l+k,top},{r+k,top},{r-k,bottom},{l-k,bottom},
                V{g.u,g.v}/atlasDim,V{g.u+g.w,g.v+g.h}/atlasDim,c,{},{3,0});
            x+=g.advance*scale+tracking;
        }
        return width;
    }
};
