#pragma once
#include "draw.hpp"
#include "audio.hpp"

// Feed the actual backbuffer from Present to an encoder on a different thread.
// Holes in the wall-clock timeline retain the last image. No interpolation, replay or second scene render.
struct Recorder{
    static constexpr int fps=60,bpp=4,bytes=1280*720*bpp;
    struct Frame{int id; double at;vector<uint8_t> data;};
    struct Stage{ComPtr<ID3D11Texture2D> tex;int id=-1;double time=0;};
    Stage slots[3];int tail=0,submitted=0,drained=0,lastId=-1,overflows=0;
    std::thread worker;
    std::mutex m;
    std::condition_variable available;
    std::deque<Frame> frames;
    std::atomic<bool> broken{false};
    bool finishing=false,on=false,success=false;
    int totalFrames=0,uniqueFrames=0,finalFrameCount=0;
    HANDLE writePipe=nullptr,child=nullptr;
    double started=0;
    wstring tag,stem,encoder;
    std::ofstream events,presents,timeline;
    double now()const{return clockSec()-started;}
    void log(const string& event,int a=0,int b=0,int c=0,int d=0){
        if(on)events<<now()<<","<<event<<","<<a<<","<<b<<","<<c<<","<<d<<"\n";
    }
    bool openEncoder(wstring args,bool pipe){
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};HANDLE in=nullptr;
        if(pipe){
            if(!CreatePipe(&in,&writePipe,&sa,1024*1024))return false;
            SetHandleInformation(writePipe,HANDLE_FLAG_INHERIT,0);
        }else in=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
        HANDLE log=CreateFileW((stem+L".ffmpeg.log").c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_ALWAYS,0,nullptr);
        STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
        si.wShowWindow=SW_HIDE;si.hStdInput=in;si.hStdOutput=si.hStdError=log;
        PROCESS_INFORMATION pi{};
        wstring command=L"\""+encoder+L"\" -hide_banner -loglevel warning -nostats -nostdin -n "+args;
        BOOL ok=CreateProcessW(encoder.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
        CloseHandle(in);CloseHandle(log);
        if(!ok){if(pipe){CloseHandle(writePipe);writePipe=nullptr;}return false;}
        CloseHandle(pi.hThread);child=pi.hProcess;return true;
    }
    bool finishProcess(){
        if(!child)return false;
        WaitForSingleObject(child,INFINITE);DWORD ret=1;
        GetExitCodeProcess(child,&ret);CloseHandle(child);child=nullptr;return ret==0;
    }
    void encode(){
        Frame previous{-1,0,{}};
        auto send=[&](const Frame& f){
            if(broken||f.data.size()!=bytes){broken=true;return;}
            DWORD nwritten=0;
            if(!WriteFile(writePipe,f.data.data(),bytes,&nwritten,nullptr)||nwritten!=bytes){broken=true;return;}
            timeline<<totalFrames<<","<<double(totalFrames)/fps<<","<<f.id<<","<<f.at<<"\n";
            totalFrames++;
        };
        for(;;){
            std::unique_lock lock(m);
            available.wait(lock,[this]{return finishing||!frames.empty();});
            if(frames.empty()&&finishing)break;
            Frame f=std::move(frames.front());frames.pop_front();lock.unlock();
            if(broken)continue;
            while(totalFrames<f.id&&!broken)send(previous.id<0?f:previous);
            if(!broken){send(f);++uniqueFrames;previous=std::move(f);}
        }
        while(totalFrames<finalFrameCount&&!broken&&previous.id>=0)send(previous);
        CloseHandle(writePipe);writePipe=nullptr;
        if(!finishProcess())broken=true;
    }
    bool start(Draw& g,Audio& audio){
        if(on)return false;
        wchar_t path[32768]{};
        if(!SearchPathW(nullptr,L"ffmpeg.exe",nullptr,DWORD(std::size(path)),path,nullptr)){
            note("F9 unavailable: ffmpeg.exe not in PATH");return false;}
        encoder=path;
        SYSTEMTIME t;GetLocalTime(&t);
        wstring label=tag;
        if(label.empty())label=L"take_"+num(t.wYear)+num(t.wMonth,2)+num(t.wDay,2)+L"_"+num(t.wHour,2)+num(t.wMinute,2)+num(t.wSecond,2);
        fs::create_directories("recordings");
        wstring base=L"recordings/"+label;stem=base;
        int index=1;
        while(fs::exists(stem+L".mp4")||fs::exists(stem+L".video.mp4")||fs::exists(stem+L".events.csv"))
            stem=base+L"_"+num(++index,2);
        D3D11_TEXTURE2D_DESC desc;g.buffer->GetDesc(&desc);
        desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=desc.MiscFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        for(auto& slot:slots){
            slot.id=-1;
            if(!slot.tex)ensure(g.device->CreateTexture2D(&desc,nullptr,&slot.tex),"Staging buffer");}
        if(!openEncoder(L"-f rawvideo -pix_fmt bgra -s:v 1280x720 -r 60 -i pipe:0 -an -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p "
            L"-c:v libx264 -threads 6 -preset veryfast -crf 17 -g 120 -colorspace bt709 -color_primaries bt709 -color_trc bt709 \""+stem+L".video.mp4\"",true))return false;
        events.open(fs::path(stem+L".events.csv"));presents.open(fs::path(stem+L".presents.csv"));timeline.open(fs::path(stem+L".frames.csv"));
        events<<"seconds,event,a,b,c,d\n"<<std::fixed<<std::setprecision(6);
        presents<<"seconds,slot,step_ms,scene\n"<<std::fixed<<std::setprecision(6);
        timeline<<"frame,pts,sample_slot,present_seconds\n"<<std::fixed<<std::setprecision(6);
        tail=submitted=drained=overflows=uniqueFrames=totalFrames=finalFrameCount=0;lastId=-1;
        finishing=broken=success=false;
        worker=std::thread([this]{encode();});
        audio.beginTap();started=clockSec();on=true;log("begin",fps,g.width,g.height,audio.audible?1:0);
        note("Recording "+fs::path(stem).string());return true;
    }
    void drain(Draw& g){
        if(drained>=submitted)return;
        auto& st=slots[drained++%3];
        if(st.id<0)return;
        {std::lock_guard lock(m);if(frames.size()>=14){++overflows;st.id=-1;return;}}
        D3D11_MAPPED_SUBRESOURCE mapped{};
        ensure(g.ctx->Map(st.tex.Get(),0,D3D11_MAP_READ,0,&mapped),"Read submitted frame");
        Frame f{st.id,st.time,vector<uint8_t>(bytes)};
        if(mapped.RowPitch==1280*bpp)memcpy(f.data.data(),mapped.pData,bytes);
        else for(int i=0;i<720;++i)memcpy(f.data.data()+i*1280*bpp,(uint8_t*)mapped.pData+i*mapped.RowPitch,1280*bpp);
        g.ctx->Unmap(st.tex.Get(),0);st.id=-1;
        {std::lock_guard lock(m);frames.push_back(std::move(f));}
        available.notify_one();
    }
    void present(Draw& g,float dt,int scene){
        if(!on){ensure(g.swap->Present(0,0),"Present");return;}
        double at=now();int id=int(std::lround(at*fps));
        bool copied=id>lastId;
        if(copied){
            if(submitted-drained>=3)drain(g);
            auto& st=slots[submitted++%3];st.id=id;st.time=at;lastId=id;
            g.ctx->CopyResource(st.tex.Get(),g.buffer.Get());
        }
        ensure(g.swap->Present(0,0),"Present");
        presents<<at<<","<<(copied?id:-1)<<","<<dt*1000<<","<<scene<<"\n";
        if(submitted-drained>=3)drain(g);
    }
    bool stop(Draw& g,Audio& audio){
        if(!on)return false;
        double elapsed=now();
        log("end");on=false;audio.endTap();
        while(drained<submitted)drain(g);
        {std::lock_guard lock(m);finishing=true;finalFrameCount=int(ceil(elapsed*fps));}
        available.notify_one();worker.join();
        timeline.close();events.close();presents.close();
        std::ofstream pcm(fs::path(stem+L".pcm"),std::ios::binary);
        auto sampleCount=audio.capture.size()/2;
        pcm.write((char*)audio.capture.data(),audio.capture.size()*2);pcm.close();
        std::ofstream cues(fs::path(stem+L".audio.csv"));cues<<"sample,seconds,mix_wall_seconds,sound\n"<<std::fixed<<std::setprecision(6);
        for(const auto& cue:audio.cues)cues<<cue.sample<<","<<double(cue.sample)/Audio::hz<<","<<(cue.qpc-started)<<","<<soundName(cue.id)<<"\n";
        cues.close();
        if(!broken&&totalFrames&&sampleCount&&pcm.good()){
            auto cmd=L"-i \""+stem+L".video.mp4\" -f s16le -ar 48000 -ac 2 -i \""+stem+
                L".pcm\" -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k -movflags +faststart \""+stem+L".mp4\"";
            success=openEncoder(cmd,false)&&finishProcess();
        }
        std::ofstream report(fs::path(stem+L".capture.json"));
        report<<std::fixed<<std::setprecision(6)<<"{\n"
            <<"  \"wall_time_s\": "<<elapsed<<", \"video_frames\": "<<totalFrames<<", \"captured_frames\": "<<uniqueFrames<<",\n"
            <<"  \"queue_drops\": "<<overflows<<", \"fps\": "<<fps<<", \"audio_samples_per_channel\": "<<sampleCount<<",\n"
            <<"  \"pcm_s\": "<<double(sampleCount)/Audio::hz<<", \"first_mix_s\": "<<(audio.firstBlock-started)<<", \"last_mix_s\": "<<(audio.lastBlock-started)<<",\n"
            <<"  \"wasapi\": "<<(audio.audible?"true":"false")<<", \"underrun_observations\": "<<(audio.underruns-audio.startUnder)
            <<", \"muxed\": "<<(success?"true":"false")<<"\n}\n";
        if(success){
            std::error_code ec;
            fs::remove(stem+L".pcm",ec);fs::remove(stem+L".video.mp4",ec);
        }
        note("Mux "+fs::path(stem).string()+(success?" OK":" FAILED"));return success;
    }
};
