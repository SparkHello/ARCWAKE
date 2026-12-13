#pragma once
#include "base.hpp"
enum class Sfx { Shoot, Enemy, Break, Hurt, Death, Dash, Pulse, Ready, Launch, Pause, Select, Pickup, Graze, Clear, Warn, Rush, Phase, Count };
const char* soundName(Sfx id){
    static const char *s[]={"shot","salvo","destroy","hurt","death","dash","nova","charged","launch",
        "pause","select","pickup","graze","clear","warning","rush","phase"};
    return s[int(id)];
}
struct Audio {
    static constexpr int hz=48000,step=6400;
    struct Voice {Sfx id;int pos;float vol,pan;};
    struct Cue {Sfx id;int64_t sample;double qpc;};
    std::array<vector<float>,int(Sfx::Count)> sounds;
    std::mutex eventMutex,tapMutex;
    vector<Voice> queue,active;
    std::atomic<bool> running{false},audible{false},muted{false};
    std::atomic<int> scene{0}; // 0 title, 1 live, 2 paused, 3 result, 4 boss
    std::thread mixer;
    std::atomic<unsigned> deviceFrames{0},underruns{0};
    bool tapping=false;
    vector<int16_t> capture;
    vector<Cue> cues;
    double firstBlock=0,lastBlock=0;
    unsigned startUnder=0;
    int64_t cursor=0;
    float phaseB=0,phaseA=0,phaseK=0,phasePad[6]{},padHz[3]{},bassHz=0,arpHz=0;
    float mixMusic=.65f,battle=0,level=1,previousNoise=0,alarmMix=1,bossMix=0;
    int phaseHold=0;
    std::array<float,step*3> echo{};
    Rng noiseGen{19275};
    ~Audio(){shutdown();}
    void makeSounds(){
        for(int id=0;id<int(Sfx::Count);id++){
            auto& s=sounds[id];Sfx k=Sfx(id);
            static const float lengths[]={.14f,.29f,.42f,.48f,1.72f,.34f,.94f,.54f,.87f,.32f,.12f,.48f,.09f,1.20f,.52f,.39f,.82f};
            static_assert(std::size(lengths)==int(Sfx::Count));
            auto length=lengths[id];int N=int(length*hz);s.resize(N);
            float phase=0,phase2=0,filter=0;Rng rng{uint32_t(111+id)};
            for(int j=0;j<N;j++){
                float t=float(j)/hz,u=t/length,d=1-u,n=rng.f(-1,1);
                filter+=(n-filter)*(.13f*d+.027f);
                auto osc=[&](float freq){phase+=freq*TAU/hz;return sinf(phase);};
                auto over=[&](float freq){phase2+=freq*TAU/hz;return sinf(phase2);};
                float v=0;
                switch(k){
                    case Sfx::Shoot:
                        v=(.25f*osc(260+990*expf(-t*37))+.11f*over(125+260*d*d)+n*.12f*expf(-t*170))*d*d;break;
                    case Sfx::Enemy:v=(osc(134+220*u)+over(143+227*u))*.087f*d*d;break;
                    case Sfx::Break:v=(filter*.94f+.25f*osc(45+120*expf(-32*t))+n*.077f*expf(-22*t))*d*d;break;
                    case Sfx::Hurt:v=(.28f*osc(65+470*expf(-20*t))+.25f*over(58+170*expf(-30*t))+filter*.98f+n*.043f)*d*d;break;
                    case Sfx::Death:v=(.42f*osc(31+194*expf(-6*t))+.21f*over(48+500*expf(-4*t))+filter*(1.22f+.21f*sinf(t*21))+n*.12f*expf(-20*t))*d*d;break;
                    case Sfx::Dash:v=(filter*.74f+osc(740*d*d+145)*.19f)*d*sat(u*13);break;
                    case Sfx::Rush:v=(osc(125+490*u)*.18f+over(136+529*u)*.14f)*sat(u*25)*sqrtf(d);break;
                    case Sfx::Phase:{
                        float pitch=t<.21f?494.f:(t<.42f?659.f:988.f);
                        float beat=t<.42f?fmodf(t,.21f):t-.42f;
                        v=(osc(pitch)*.27f+over(pitch*1.501f)*.12f)*sat(beat*170)*expf(-beat*8)*sat(d*10);
                        break;}
                    case Sfx::Pulse:v=(.31f*osc(42+680*expf(-16*t))+.15f*over(138+u*1390)+filter*.72f)*d;break;
                    case Sfx::Ready:v=(.15f*osc(u<.25f?659:988)+.09f*over(u<.25f?988:1318))*d*d;break;
                    case Sfx::Launch:v=(.19f*osc(142+840*u*u)+.14f*over(71+420*u*u)+filter*.53f)*d*sat(.18f+u*5);break;
                    case Sfx::Pause:v=.25f*osc(u<.28f?554:415)*d*d;break;
                    case Sfx::Select:v=(.19f*osc(880)+.08f*over(1318))*d*d;break;
                    case Sfx::Pickup:v=(.21f*osc(u<.25f?784:1175)+.12f*over(1568))*d*d;break;
                    case Sfx::Graze:v=(.095f*osc(1260+800*u)+.025f*n)*d*d;break;
                    case Sfx::Clear:{
                        const int a[]={330,494,659,740,988};
                        v=(.20f*osc(float(a[min(4,int(t*10))]))+.13f*over(659))*d;break;}
                    case Sfx::Warn:v=.22f*osc(220+60*sinf(25*t))*d*(.6f+.4f*cosf(36*t));break;
                    default:break;
                }
                s[j]=v*sat(t*650);
            }
        }
    }
    void play(Sfx id,float x=640,float gain=1){
        std::lock_guard lk(eventMutex);
        if(queue.size()<96)queue.push_back({id,0,gain,clamp((x-640)/820.f,-.75f,.75f)});
    }
    static float freq(int midi){return 440*exp2f((midi-69)/12.f);}
    void stereoMusic(float& left,float& right,int state){
        // 112.5 bpm, E minor. Pitched oscillators and percussion are synthesized during playback.
        int j=int(cursor%step),i=int((cursor/step)%128),bar=i/16,k=i%16;
        static const int roots[8]={40,36,43,38,40,36,33,38};
        static const int thirds[8]={3,4,4,4,3,4,3,4};
        static const int indices[16]={0,2,1,3,2,1,4,2,0,2,3,1,2,4,3,1};
        if(j==0){
            int r=roots[bar],third=thirds[bar];int notes[5]={0,third,7,12,14};
            bassHz=freq(r+(k==6||k==14?12:0));
            arpHz=freq(r+24+notes[indices[(k+(bar%2)*4)%16]]);
            for(int l=0;l<3;l++)padHz[l]=freq(r+12+notes[l]);
            if(k%4==0)phaseK=0;
        }
        auto tone=[](float& phase,float f){
            phase+=TAU/hz*f;if(phase>TAU)phase-=TAU;return sinf(phase);};
        float u=float(j)/step,beat=(k%4+u)*.25f;
        float kick=tone(phaseK,47+122*expf(-beat*48))*expf(-beat*7);
        float bass=tone(phaseB,bassHz)+.28f*sinf(2*phaseB)+.09f*sinf(3*phaseB);
        float arp=tone(phaseA,arpHz)+.24f*sinf(2*phaseA);
        float padL=0,padR=0;
        for(int l=0;l<3;l++){padL+=tone(phasePad[l],padHz[l]*.9979f);padR+=tone(phasePad[l+3],padHz[l]*1.0021f);}
        float nn=noiseGen.f(-1,1),hat=(nn-previousNoise)*expf(-u*(k%4==2?7.f:20.f));previousNoise=nn;
        float snare=(k==4||k==12)?nn*expf(-u*5.4f):0;
        bool fight=state==1||state==4;
        mixMusic+=((state==2?.19f:(state==3?.37f:(fight?.84f:.72f)))-mixMusic)*.00048f;
        battle+=((float(fight))-battle)*.00025f;
        bossMix+=(float(state==4)-bossMix)*.00014f;
        float pluck=arp*expf(-u*3.89f)*min(1.f,u*33)*((k%2==0)?.115f:(.019f+.048f*battle));
        auto& tap=echo[cursor%echo.size()];float delayed=tap;tap=pluck+tap*.38f;
        float pump=.45f+.55f*sat(beat*3.3f);
        float rhythm=(.17f+.13f*battle)*kick+.16f*bass*pump+.105f*snare*battle+(.014f+.043f*battle)*hat;
        rhythm+=bossMix*pump*(.081f*sinf(phaseB*2)+.054f*sinf(phaseB*3)+.042f*sinf(phasePad[2]*2)*sat(beat*3));
        float bed=(rhythm+pluck)*mixMusic;
        left=bed+mixMusic*(.044f*padL*pump+.32f*delayed);
        right=bed+mixMusic*(.044f*padR*pump+.64f*delayed);
        cursor++;
    }
    void fill(int16_t* pcm,unsigned frames){
        int state=scene.load();float goal=muted?0.f:.84f;
        double stamp=clockSec();
        size_t old=active.size();
        {std::lock_guard lk(eventMutex);active.insert(active.end(),queue.begin(),queue.end());queue.clear();}
        for(size_t i=old;i<active.size();i++)if(active[i].id==Sfx::Phase)phaseHold=hz*3/5;
        std::unique_lock lock(tapMutex);
        if(tapping){
            if(capture.empty())firstBlock=stamp;
            lastBlock=stamp;
            for(size_t i=old;i<active.size();++i)cues.push_back({active[i].id,int64_t(capture.size()/2),stamp});
        }
        for(unsigned j=0;j<frames;++j){
            float l,r;stereoMusic(l,r,state);
            alarmMix+=((phaseHold>0?.28f:1.f)-alarmMix)*(phaseHold>0?.005f:.00026f);
            if(phaseHold>0)--phaseHold;
            for(auto& v:active){
                auto& s=sounds[int(v.id)];
                if(v.pos>=int(s.size()))continue;
                bool priority=v.id==Sfx::Phase||v.id==Sfx::Hurt||v.id==Sfx::Death;
                float f=v.vol*s[v.pos++]*(priority?1.f:alarmMix);
                l+=f*(1-v.pan*.67f);r+=f*(1+v.pan*.67f);
            }
            level+=(goal-level)*.003f;
            pcm[j*2]=int16_t(32100*tanhf(l*level));pcm[j*2+1]=int16_t(32100*tanhf(r*level));
        }
        if(tapping)capture.insert(capture.end(),pcm,pcm+2*frames);
        lock.unlock();
        std::erase_if(active,[&](Voice v){return v.pos>=int(sounds[int(v.id)].size());});
    }
    void output(){
        ComPtr<IMMDeviceEnumerator> devices;ComPtr<IMMDevice> endpoint;
        ComPtr<IAudioClient> client;ComPtr<IAudioRenderClient> stream;
        ensure(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(devices.GetAddressOf())),"Enumerator");
        ensure(devices->GetDefaultAudioEndpoint(eRender,eConsole,&endpoint),"Default endpoint");
        ensure(endpoint->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)client.GetAddressOf()),"Audio client");
        WAVEFORMATEX format{WAVE_FORMAT_PCM,2,hz,hz*4,4,16,0};
        constexpr DWORD convert=0x80000000u|0x08000000u;
        // Use the endpoint event, independent of the scheduler's coarse sleep quantum.
        struct Signal{
            HANDLE h=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            ~Signal(){if(h)CloseHandle(h);}
        } signal;
        ensure(client->Initialize(AUDCLNT_SHAREMODE_SHARED,convert|AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
            500000,0,&format,nullptr),"WASAPI mix");
        ensure(client->SetEventHandle(signal.h),"Audio event");
        UINT n=0;ensure(client->GetBufferSize(&n),"Buffer size");
        ensure(client->GetService(IID_PPV_ARGS(stream.GetAddressOf())),"Render service");
        deviceFrames=n;
        auto write=[&](unsigned size){
            BYTE* ptr=nullptr;ensure(stream->GetBuffer(size,&ptr),"Audio map");
            fill(reinterpret_cast<int16_t*>(ptr),size);
            ensure(stream->ReleaseBuffer(size,0),"Audio submit");};
        unsigned target=min(1440u,n);
        write(target);ensure(client->Start(),"WASAPI start");
        audible=true;note("WASAPI shared started, 48000 x 2 s16; capacity="+std::to_string(n));
        while(running){
            WaitForSingleObject(signal.h,35);
            UINT padding=0;ensure(client->GetCurrentPadding(&padding),"Padding");
            if(!padding)++underruns;
            if(padding+96<=target)write(target-padding);
        }
        client->Stop();audible=false;
    }
    void init(){
        makeSounds();running=true;
        mixer=std::thread([this]{
            HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            try{output();}
            catch(const std::exception& er){
                audible=false;note(string("Live silent output (no endpoint): ")+er.what());
                int16_t buffer[960];auto deadline=std::chrono::steady_clock::now();
                while(running){fill(buffer,480);deadline+=std::chrono::milliseconds(10);std::this_thread::sleep_until(deadline);}
            }
            if(SUCCEEDED(hr))CoUninitialize();
        });
    }
    void beginTap(){
        std::lock_guard lk(tapMutex);
        capture.clear();capture.reserve(hz*2*120);cues.clear();firstBlock=lastBlock=0;startUnder=underruns;tapping=true;
    }
    void endTap(){std::lock_guard lk(tapMutex);tapping=false;}
    void shutdown(){running=false;if(mixer.joinable())mixer.join();}
};
