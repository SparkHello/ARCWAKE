#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <imm.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#include <shellapi.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
using std::string, std::wstring, std::vector, std::max, std::min, std::clamp;
constexpr float W=1280,H=720,PI=3.141592654f,TAU=2*PI;
double clockSec(){
    static const auto start=std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
}
float sat(float a){return clamp(a,0.f,1.f);}
float smooth(float a){a=sat(a);return a*a*(3-2*a);}
float sq(float a){return a*a;}
float mix(float a,float b,float t){return a+(b-a)*t;}
struct V {
    float x=0,y=0;
    V operator+(V b)const{return {x+b.x,y+b.y};}
    V operator-(V b)const{return {x-b.x,y-b.y};}
    V operator-()const{return {-x,-y};}
    V operator*(float t)const{return {x*t,y*t};}
    V operator/(float t)const{return {x/t,y/t};}
    V& operator+=(V v){x+=v.x;y+=v.y;return *this;}
    V& operator*=(float t){x*=t;y*=t;return *this;}
    V side()const{return {-y,x};}
    float len2()const{return x*x+y*y;}
    float len()const{return sqrtf(len2());}
    V unit()const{float l=len();return l<.00001f?V{}:*this/l;}
    float angle()const{return atan2f(y,x);}
};
constexpr V center{640,360};
V dir(float a){return {cosf(a),sinf(a)};}
float dot(V a,V b){return a.x*b.x+a.y*b.y;}
float distSegment2(V a,V b,V p){
    V d=b-a; float t=sat(dot(p-a,d)/max(.0001f,d.len2()));return (a+d*t-p).len2();
}
struct Rng{
    uint32_t s;
    uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
    float f(float a=0,float b=1){return mix(a,b,(next()>>8)*(1.f/16777216));}
    int i(int n){return int(next()%n);}
};
struct C {
    float r,g,b,a;
    C alpha(float t)const{return {r,g,b,a*t};}
    C tint(float t)const{return {r*t,g*t,b*t,a};}
};
constexpr C rgb(int hex,float a=1){return {float(hex>>16&255)/255.f,float(hex>>8&255)/255.f,float(hex&255)/255.f,a};}
constexpr C ice=rgb(0xefffff), cyan=rgb(0x42fff3), blue=rgb(0x43aaff), aqua=rgb(0x00bcde),
    pink=rgb(0xff477e), gold=rgb(0xffc361), peach=rgb(0xff795e), lilac=rgb(0xb397ff),
    violet=rgb(0x824fff), dark=rgb(0x050c1e), plate=rgb(0x0c1b32), steel=rgb(0x99b6d4);
wstring num(int n,int width=0){wstring s=std::to_wstring(n);return wstring(max(0,width-int(s.size())),L'0')+s;}
wstring timerStr(int t){return num(t/60,2)+L":"+num(t%60,2);}
void ensure(HRESULT hr,const char* where){
    if(FAILED(hr)){std::ostringstream s;s<<where<<" (HRESULT 0x"<<std::hex<<uint32_t(hr)<<")";throw std::runtime_error(s.str());}
}
void note(const string& s){
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    std::ofstream out("build/runtime.log",std::ios::app);
    out<<std::fixed<<std::setprecision(4)<<clockSec()<<"  "<<s<<"\n";
}
struct Box{
    float x,y,w,h;
    bool has(V p)const{return p.x>=x&&p.y>=y&&p.x<=x+w&&p.y<=y+h;}
};
