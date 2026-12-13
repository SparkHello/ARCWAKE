#pragma once
#include "capture.hpp"
enum class Scene{Title,Guide,Play,Pause,Dying,Lost,Won};
enum class Kind{Hunter,Flare,Prism,Spear,Crown};
enum class Loot{Patch,Flux,Split};
constexpr float X0=38,X1=1242,Y0=96,Y1=657;
constexpr int maxHp=6;
constexpr Box startBox{96,432,324,63},guideBox{96,516,216,40},muteBox{1169,40,64,42},
    pauseBox{1211,20,45,42},resumeBox{445,342,390,57},retryBox{445,411,390,52},
    homeBox{445,477,390,52},backBox{461,607,358,56},againBox{430,508,420,55},
    resultHome{510,577,260,40};
const wchar_t* zoneName(int n){
    static const wchar_t* s[]={L"静海",L"逆流",L"镜礁",L"风暴眼",L"日冕"};
    return s[(n-1)%5];
}
float kindRadius(Kind k){static const float s[]={14,18,22,17,51};return s[int(k)];}
C kindColor(Kind k){static const C s[]={pink,peach,lilac,gold,pink};return s[int(k)];}
int kindHP(Kind k){static const int s[]={2,4,7,5,155};return s[int(k)];}
int worth(Kind k){static const int s[]={100,180,300,240,3000};return s[int(k)];}
struct Foe{
    Kind k;V p;float warm,angle;int hp,initial;
    float age=0,cool=0,hit=0,flash=0,warning=0,rush=0,phase=0;V v{},lockDir{};
    int counter=0;bool enraged=false,locked=false;
    float rad()const{return kindRadius(k);}
};
struct Bolt{V p,prev,v;float r,ttl;bool friendly;int style=0;bool grazed=false;};
struct Particle{V p,v;C color;float life,ttl,size;int type;};
struct Ripple{V p;float from,to,age,life,width;C color;};
struct Drop{V p;Loot k;float age=0;};
struct Popup{V p;wstring s;C color;float age=0;};
struct Input{
    bool held[256]{},fresh[256]{};float keep[256]{};
    V mouse{902,308},lastDir{0,-1};bool mouseHeld=false,click=false,right=false;
    float fireTime=0;
    void clear(){
        std::fill_n(held,256,false);std::fill_n(fresh,256,false);std::fill_n(keep,256,0.f);
        mouseHeld=click=right=false;fireTime=0;
    }
    void down(int k){if(k<0||k>=256)return;
        held[k]=fresh[k]=true;
        if(k=='A'||k=='S'||k=='W'||k=='D')keep[k]=.14f;
        if(k>=VK_LEFT&&k<=VK_DOWN)keep[k]=.17f;}
    bool active(int k)const{return held[k]||keep[k]>0;}
    void clearTaps(){std::fill_n(fresh,256,false);click=right=false;}
    void advance(float dt){for(auto& t:keep)t=max(0.f,t-dt);clearTaps();}
};
struct Game{
    Audio& snd;Recorder& rec;
    Scene scene=Scene::Title;
    Input input;
    Rng rng{48271},fx{7321};
    uint32_t seed=0;
    V player{640,407},velocity{},aim{0,-1},dashDir{0,-1},dashOrigin{},drift{},hitDir{};
    float clock=0,elapsed=0,sceneTime=0,waveTime=0,spawnTimer=0,transition=0;
    float dashTime=0,dashCd=0,inv=0,hurt=0,pulse=0,charge=32,weapon=0,shootCd=0,burst=0;
    float comboTimer=0,shake=0,slow=0,skyTime=0,critical=0,introVisibility=1;
    float damageGlow=0,aimPulse=0,traceTimer=0,toastTimer=0;
    float bossFraction=0;
    int hp=maxHp,score=0,best=0,combo=0,peak=0,wave=1,kills=0,grazes=0;
    int sent=0,quota=0,cleared=0,hov=0;
    int shots=0,hits=0,deathBest=0,cycle=0;
    bool autoFire=false,cruise=false,shakeOn=true,focus=true,aimMouse=false;
    bool newBest=false,overdrive=false,wallNotice=false;
    wstring toast;
    vector<Foe> foes;vector<Bolt> bullets;vector<Particle> motes;vector<Ripple> rings;
    vector<Drop> loot;vector<Popup> popups;
    explicit Game(Audio& a,Recorder& r):snd(a),rec(r){
        std::ifstream f("pilot.dat");int n;if(f>>n)best=clamp(n,0,99999999);
        bullets.reserve(1800);motes.reserve(2400);foes.reserve(100);rings.reserve(90);
    }
    void save(){
        if(score>best){best=score;newBest=true;std::ofstream("pilot.dat")<<best<<"\n";}
    }
    void say(const wstring& t){toast=t;toastTimer=1.65f;wallNotice=false;}
    void enter(Scene n){
        scene=n;sceneTime=0;hov=0;toastTimer=0;wallNotice=false;input.clear();
        snd.scene=n==Scene::Play?(wave%5==0?4:1):(n==Scene::Pause?2:((n==Scene::Title||n==Scene::Guide)?0:3));
        rec.log("scene",int(n),wave,hp,score);
    }
    void protectFlightPath(){
        // Keep a clear margin around the ship as it enters the title's two lines.
        // A title that has faded out must not flash back on after a fast dash.
        V clearance{max(0.f,fabsf(player.x-640)-109.f),max(0.f,fabsf(player.y-307)-48.f)};
        introVisibility=min(introVisibility,smooth((clearance.len()-23.f)/27.f));
    }
    void startWave(){
        cycle=(wave-1)/5;int tier=(wave-1)%5;
        static const int count[]={11,15,18,22,1};
        quota=count[tier]+(tier==4?0:min(5,cycle)*2);
        waveTime=0;spawnTimer=tier==4?.72f:.56f;sent=cleared=0;
        bossFraction=tier==4?1:0;transition=0;overdrive=false;
        introVisibility=1;protectFlightPath();
        rec.log("sector",wave,quota,hp,score);
    }
    void begin(){
        seed=uint32_t(std::chrono::steady_clock::now().time_since_epoch().count())|1u;
        rng.s=seed;fx.s=seed^0x88347ab1u;
        foes.clear();bullets.clear();motes.clear();rings.clear();loot.clear();popups.clear();
        elapsed=0;player={640,407};aim=dashDir=input.lastDir={0,-1};velocity=drift=hitDir={};
        dashTime=dashCd=hurt=pulse=weapon=shootCd=burst=comboTimer=shake=slow=critical=damageGlow=aimPulse=traceTimer=toastTimer=0;
        inv=1.5f;charge=32;hp=maxHp;score=combo=peak=kills=grazes=shots=hits=0;wave=1;deathBest=best;
        newBest=autoFire=cruise=overdrive=aimMouse=false;
        startWave();enter(Scene::Play);snd.play(Sfx::Launch);rec.log("run",int(seed));
        ring(player,8,130,.72f,cyan,3);spray(player,cyan,28,175,1);
    }
    void resume(){enter(Scene::Play);snd.play(Sfx::Select);}
    void pause(){if(scene==Scene::Play){enter(Scene::Pause);snd.play(Sfx::Pause);}}
    void back(){save();enter(Scene::Title);snd.play(Sfx::Select);}
    void more(){
        ++wave;hp=maxHp;charge=100;inv=2;foes.clear();bullets.clear();loot.clear();
        startWave();resume();
    }
    void toggleMute(){
        snd.muted=!snd.muted;snd.play(Sfx::Select);say(snd.muted?L"声音已关闭":L"声音已开启");}
    void press(int k){
        rec.log("key",k,int(scene),int(player.x),int(player.y));
        if(k=='M'){toggleMute();return;}
        if(k=='J'){shakeOn=!shakeOn;say(shakeOn?L"震动已开启":L"震动已关闭");return;}
        if(scene==Scene::Title){
            if(k==VK_RETURN||k==VK_SPACE)begin();
            else if(k=='H'||k==VK_F1){enter(Scene::Guide);snd.play(Sfx::Select);}
            return;
        }
        if(scene==Scene::Guide){if(k==VK_ESCAPE||k==VK_RETURN||k=='H'||k==VK_F1)back();return;}
        if(scene==Scene::Pause){
            if(k=='P'||k==VK_ESCAPE||k==VK_RETURN)resume();
            else if(k=='R'){save();begin();}
            else if(k=='H')back();
            return;}
        if(scene==Scene::Lost||scene==Scene::Won){
            if(sceneTime<.28f)return;
            if(k=='R'||k==VK_RETURN){if(scene==Scene::Won&&k==VK_RETURN)more();else begin();}
            else if(k==VK_ESCAPE||k=='H')back();
            return;}
        if(scene!=Scene::Play)return;
        if(k==VK_ESCAPE||k=='P'){pause();return;}
        if(k=='F'){autoFire=!autoFire;snd.play(Sfx::Select);say(autoFire?L"辅助瞄准  /  自动射击":L"手动瞄准  /  按住开火");return;}
        if(k=='C'){cruise=!cruise;drift={};snd.play(Sfx::Select);say(cruise?L"定速移动  /  再按同向停止":L"常规移动");return;}
        if(cruise&&(k=='W'||k=='S'||k=='A'||k=='D')){
            V d={float((k=='D')-(k=='A')),float((k=='S')-(k=='W'))};
            drift=(drift-d).len2()<.01f?V{}:d;
        }
        input.down(k);
    }
    int hover()const{
        V p=input.mouse;
        if(scene==Scene::Title)return startBox.has(p)?1:guideBox.has(p)?2:muteBox.has(p)?3:0;
        if(scene==Scene::Guide)return backBox.has(p)?1:0;
        if(scene==Scene::Play)return pauseBox.has(p)?1:0;
        if(scene==Scene::Pause)return resumeBox.has(p)?1:retryBox.has(p)?2:homeBox.has(p)?3:0;
        if(scene==Scene::Lost||scene==Scene::Won)return againBox.has(p)?1:resultHome.has(p)?2:0;
        return 0;
    }
    void click(bool right){
        rec.log("mouse",int(input.mouse.x),int(input.mouse.y),int(right),int(scene));
        int h=hover();
        if(scene==Scene::Play){
            if(right)input.right=true;
            else if(h==1)pause();
            else{input.mouseHeld=true;input.click=true;input.fireTime=.105f;aimMouse=true;}
            return;
        }
        if(right||!h)return;
        if(scene==Scene::Title){if(h==1)begin();else if(h==2)press('H');else toggleMute();}
        else if(scene==Scene::Guide)back();
        else if(scene==Scene::Pause)press(h==1?VK_RETURN:h==2?'R':'H');
        else if(scene==Scene::Lost||scene==Scene::Won)press(h==1?VK_RETURN:'H');
    }
    void ring(V p,float a,float b,float life,C c,float width){
        rings.push_back({p,a,b,0,life,width,c});
    }
    void spray(V p,C c,int count,float speed,int type=0,V bias={}){
        for(int i=0;i<count&&motes.size()<2300;++i){
            V d=dir(fx.f(0,TAU));
            float life=fx.f(.17f,.54f)*(type==2?1.5f:1);
            motes.push_back({p+d*fx.f(1,7),d*fx.f(speed*.16f,speed)+bias,i%5?c:ice,life,life,fx.f(1.1f,3.8f),type});
        }
    }
    void feedback(float dt){
        for(auto& m:motes){m.p+=m.v*dt;m.v*=expf(-dt*2.8f);m.ttl-=dt;}
        std::erase_if(motes,[](const Particle& m){return m.ttl<=0;});
        for(auto& r:rings)r.age+=dt;
        std::erase_if(rings,[](const Ripple& r){return r.age>=r.life;});
        for(auto& p:popups){p.age+=dt;p.p.y-=dt*36;}
        std::erase_if(popups,[](const Popup& p){return p.age>.78f;});
        shake=max(0.f,shake-dt*21);hurt=max(0.f,hurt-dt);pulse=max(0.f,pulse-dt);
        damageGlow=max(0.f,damageGlow-dt);burst=max(0.f,burst-dt);aimPulse=max(0.f,aimPulse-dt);
    }
    void addCharge(float amount){
        bool ready=charge>=100;
        charge=min(100.f,charge+amount);
        if(!ready&&charge>=100){
            snd.play(Sfx::Ready);ring(player,13,77,.48f,cyan,1.8f);
            say(L"脉冲就绪  /  E");}
    }
    void damage(V from){
        if(inv>0||hp<=0||dashTime>0)return;
        hp--;inv=1.68f;hurt=.48f;damageGlow=.18f;shake=8;slow=.075f;hitDir=(from-player).unit();
        combo=0;comboTimer=0;addCharge(12);
        rec.log("hurt",hp,int(player.x),int(player.y),int(bullets.size()));
        spray(player,pink,30,255,1);ring(player,16,116,.42f,pink,4);
        if(hp>0){snd.play(Sfx::Hurt,player.x);return;}
        save();popups.clear();toastTimer=0;enter(Scene::Dying);snd.play(Sfx::Death);shake=15;slow=0;hurt=.6f;
        spray(player,cyan,69,455,1);spray(player,ice,48,310,2);
        ring(player,0,220,.89f,cyan,4.6f);ring(player,30,350,1.02f,pink,2);
        rec.log("death",wave,score,kills,grazes);
    }
    void hit(Foe& f,int count,bool pulseHit=false){
        if(f.hp<=0||f.warm>0)return;
        f.hp=max(0,f.hp-count);f.hit=.085f;
        if(f.k==Kind::Crown)bossFraction=float(f.hp)/f.initial;
        if(f.hp>0)return;
        ++kills;++cleared;++combo;peak=max(peak,combo);comboTimer=3.25f;
        int pts=worth(f.k)*(10+min(30,combo-1))/10;score=min(99999999,score+pts);
        if(!pulseHit)addCharge(4.4f);
        bool boss=f.k==Kind::Crown;
        auto c=kindColor(f.k);
        snd.play(Sfx::Break,f.p.x,boss?1.36f:.78f);
        rec.log("kill",int(f.k),kills,score,combo);
        popups.push_back({f.p+V{0,-22},L"+"+num(pts),ice});
        spray(f.p,c,boss?96:19,boss?425:230,1);
        ring(f.p,5,boss?248:65,boss?.91f:.32f,c,boss?5:2.3f);
        shake=max(shake,boss?10.f:1.9f);
        if(!boss){
            if(hp<maxHp&&kills%11==0)loot.push_back({f.p,Loot::Patch});
            else if(kills%7==0)loot.push_back({f.p,Loot::Split});
            else if(kills%3==0)loot.push_back({f.p,Loot::Flux});
        }
    }
    void nova(){
        if(charge<100){say(L"脉冲充能中     "+num(int(charge))+L"%");return;}
        rec.log("nova",int(bullets.size()),int(foes.size()),int(player.x),int(player.y));
        charge=0;pulse=.68f;shake=7;inv=max(inv,.7f);
        snd.play(Sfx::Pulse);
        ring(player,20,1140,.63f,cyan,8);ring(player,0,820,.64f,blue,4);
        spray(player,cyan,61,450,1);
        for(auto& b:bullets)if(!b.friendly){spray(b.p,cyan,3,72);b.ttl=-1;}
        for(auto& e:foes)hit(e,e.k==Kind::Crown?20:5,true);
    }
    bool tryDash(V desired){
        // Project the direction onto the part of the arena that actually has room.
        // Keep the tangent at a wall. An outward-only request must not spend the cooldown.
        if((desired.x<0&&player.x-X0<38)||(desired.x>0&&X1-player.x<38))desired.x=0;
        if((desired.y<0&&player.y-Y0<38)||(desired.y>0&&Y1-player.y<38))desired.y=0;
        if(desired.len2()<.01f){
            rec.log("blocked_dash",int(player.x),int(player.y),int(dashCd*1000));
            say(L"已到边界，请换向闪避");
            toastTimer=.93f;wallNotice=true;
            return false;
        }
        if(wallNotice){toastTimer=0;wallNotice=false;}
        dashTime=.17f;dashCd=1.38f;inv=max(inv,.30f);
        dashDir=desired.unit();dashOrigin=player;
        snd.play(Sfx::Dash,player.x);ring(player,4,62,.27f,cyan,2);shake=max(shake,1.7f);
        rec.log("dash",int(player.x),int(player.y),int(dashDir.x*100),int(dashDir.y*100));
        return true;
    }
    void pilot(float dt){
        auto tick=[&](float& f){f=max(0.f,f-dt);};
        tick(inv);tick(dashCd);tick(dashTime);tick(weapon);tick(shootCd);tick(comboTimer);tick(input.fireTime);
        if(comboTimer<=0)combo=0;
        addCharge(dt*.78f);
        V move={float(input.active('D')-input.active('A')),float(input.active('S')-input.active('W'))};
        if(cruise)move=drift;
        if(move.len2()>0){move=move.unit();input.lastDir=move;}
        if(input.fresh[VK_SPACE]&&dashCd<=0)tryDash(move.len2()>.1f?move:input.lastDir);
        if(input.fresh['E']||input.right)nova();
        bool precise=input.held[VK_SHIFT];
        velocity+=(move*(precise?134.f:302.f)-velocity)*(1-expf(-dt*24));
        auto before=player;
        player+=(dashTime>0?dashDir*988:velocity)*dt;
        if(player.x<X0||player.x>X1){
            if(drift.x*velocity.x>0)drift.x=0;
            velocity.x=0;player.x=clamp(player.x,X0,X1);}
        if(player.y<Y0||player.y>Y1){
            if(drift.y*velocity.y>0)drift.y=0;
            velocity.y=0;player.y=clamp(player.y,Y0,Y1);}
        if(wallNotice&&(player-before).len2()>1){toastTimer=0;wallNotice=false;}
        if(dashTime>0&&(player-before).len2()<.01f)dashTime=0;
        if(dashTime>0)spray(player,cyan,4,63,1,-dashDir*410);
        V arrows={float(input.active(VK_RIGHT)-input.active(VK_LEFT)),float(input.active(VK_DOWN)-input.active(VK_UP))};
        bool manual=input.mouseHeld||input.click||input.fireTime>0;
        bool fire=manual||arrows.len2()>.1f;
        for(auto& e:foes)e.locked=false;
        if(arrows.len2()>.1f){aim=arrows.unit();aimMouse=false;}
        else if(autoFire&&!manual){
            float nearest=1e9f;Foe* target=nullptr;
            for(auto& f:foes){
                if(f.warm>0||f.hp<=0)continue;
                float d=(f.p-player).len2();
                if(d<nearest){
                    target=&f;nearest=d;V delta=f.p-player+f.v*min(.38f,sqrtf(d)/945);
                    if(delta.len2()>1)aim=delta.unit();
                    fire=true;
                }
            }
            if(target)target->locked=true;
        }else if(aimMouse||manual){
            if((input.mouse-player).len2()>1)aim=(input.mouse-player).unit();
        }
        if(fire&&shootCd<=0&&dashTime<=0){
            shootCd=.109f;burst=.071f;aimPulse=.13f;
            snd.play(Sfx::Shoot,player.x,shots%3==0?.72f:.58f);++shots;
            auto bolt=[&](V d,float shift,int style){
                V p=player+d*17+d.side()*shift;
                bullets.push_back({p,p,d*945,style==0?4.2f:3.2f,1.51f,true,style});};
            bolt(aim,(shots%2?1:-1)*2.4f,0);
            if(weapon>0){bolt(dir(aim.angle()-.13f),-6,1);bolt(dir(aim.angle()+.13f),6,1);}
            rec.log("shot",int(player.x),int(player.y),int(aim.x*100),int(aim.y*100));
            spray(player+aim*22,cyan,2,62,0,aim*69);
        }
        if(velocity.len()>20||dashTime>0){
            V p=player-aim*15+aim.side()*fx.f(-4,4);
            motes.push_back({p,-aim*fx.f(78,146)-velocity*.22f,blue,.22f,.22f,fx.f(1,3),0});
        }
        input.advance(dt);
    }
    void spawn(){
        int tier=(wave-1)%5;
        Kind k=Kind::Hunter;
        if(tier==4)k=Kind::Crown;
        else if(sent==0)k=tier==0?Kind::Flare:(tier==1?Kind::Prism:Kind::Spear);
        else if(tier>=2&&sent%5==2)k=Kind::Spear;
        else if(tier>=1&&sent%4==1)k=Kind::Prism;
        else if(sent%3==0||sent==2||(tier==3&&sent%2==0))k=Kind::Flare;
        V p;
        for(int attempt=0;attempt<30;++attempt){
            int side=rng.i(4);
            p=side<2?V{rng.f(110,1170),side==0?128.f:616.f}:V{side==2?80.f:1200.f,rng.f(153,579)};
            if(sent==0&&tier==0)p={729,152};
            bool clear=(p-player).len()>315;
            for(auto& other:foes)if((p-other.p).len()<99)clear=false;
            if(clear)break;
        }
        if(k==Kind::Crown){p={640,206};snd.play(Sfx::Warn);}
        int total=kindHP(k)+(cycle>0?(k==Kind::Crown?45*cycle:cycle):0);
        Foe enemy{k,p,k==Kind::Crown?1.3f:.72f,(player-p).angle(),total,total};
        enemy.cool=k==Kind::Hunter?1.45f:(k==Kind::Spear?.88f:.61f);
        enemy.phase=rng.f(0,TAU);
        foes.push_back(enemy);
        ++sent;
        static const float intervals[]={1.47f,1.19f,.98f,.84f,1.f};
        spawnTimer=intervals[tier]*max(.67f,1.f-cycle*.09f)*rng.f(.88f,1.12f);
        rec.log("spawn",int(k),int(p.x),int(p.y),sent);
    }
    void enemyShot(Foe& f,float angle,float speed,int style,float radius){
        if(bullets.size()>1400)return;
        auto d=dir(angle);auto p=f.p+d*f.rad();
        bullets.push_back({p,p,d*speed,radius,10.f,false,style});
    }
    void volley(Foe& e){
        float scale=1+.045f*min(12,wave-1);
        float a=(player-e.p).angle();int n=0;
        auto fan=[&](int count,float v,float spread,int style,float basis){
            for(int j=0;j<count;++j)enemyShot(e,basis+(j-(count-1)*.5f)*spread,v*scale,style,style==1?5.8f:5.1f);
            n+=count;};
        auto wheel=[&](int count,float v,float offset,int style){
            for(int j=0;j<count;++j)enemyShot(e,TAU*j/count+offset,v*scale,style,5.4f);
            n+=count;};
        switch(e.k){
            case Kind::Hunter:fan(1,154,.1f,1,a);e.cool=2.36f;break;
            case Kind::Flare:fan(wave==1?5:7,181,.213f,0,a);e.cool=1.83f;break;
            case Kind::Prism:wheel(13,125,e.angle+e.counter*.155f,2);e.cool=e.counter%2==0?.44f:2.24f;break;
            case Kind::Spear:
                e.lockDir=(player-e.p).unit();e.warning=.84f;e.v={};e.cool=3.39f;
                rec.log("lock",int(e.p.x),int(e.p.y));return;
            case Kind::Crown:{
                int seq=e.counter%10;
                bool low=e.hp<e.initial*.49f;
                if(seq<5){
                    wheel(low?17:13,142,e.angle+e.counter*.25f,2);
                    if(seq%2==0)fan(3,205,.18f,0,a);
                    e.cool=low?.38f:.52f;
                }else if(seq<9){
                    fan(low?9:7,194,.149f,1,a);e.cool=.36f;
                }else{
                    wheel(24,118,e.angle,0);wheel(24,155,e.angle+.12f,2);e.cool=low?.91f:1.32f;
                }
                break;}
        }
        ++e.counter;
        e.cool*=max(.74f,1-cycle*.07f);
        if(n){
            e.flash=.14f;
            snd.play(Sfx::Enemy,e.p.x,e.k==Kind::Crown?1.3f:.94f);
            rec.log("salvo",int(e.k),n,int(e.p.x),int(e.p.y));}
    }
    void enemies(float dt){
        for(auto& e:foes){
            if(e.hp<=0)continue;
            e.hit=max(0.f,e.hit-dt);e.flash=max(0.f,e.flash-dt);
            if(e.warm>0){
                e.warm-=dt;
                if(e.warm<=0){spray(e.p,kindColor(e.k),14,141,1);ring(e.p,6,e.rad()*2.2f,.4f,kindColor(e.k),1.4f);}
                continue;}
            e.age+=dt;e.cool-=dt;
            V delta=player-e.p;float range=delta.len();V d=delta.unit();
            float sign=sinf(e.phase)>0?1.f:-1.f;
            V goal{};float mult=1.f+.053f*min(12,wave-1);
            switch(e.k){
                case Kind::Hunter:
                    e.angle=d.angle();
                    goal=(d*111+d.side()*(sinf(e.age*3.9f+e.phase)*47))*mult;break;
                case Kind::Flare:
                    e.angle=d.angle();goal=d*clamp((range-315)*.56f,-44.f,67.f)+d.side()*(sign*54);break;
                case Kind::Prism:
                    e.angle+=dt*1.26f;goal=(center-e.p).unit()*36+d.side()*32*sign;break;
                case Kind::Spear:{
                    if(e.warning>0){
                        e.warning=max(0.f,e.warning-dt);e.angle=e.lockDir.angle();
                        if(e.warning<=0){e.rush=.54f;snd.play(Sfx::Rush,e.p.x,.93f);rec.log("rush",int(e.p.x),int(e.p.y));}
                    }else if(e.rush>0){
                        e.rush-=dt;e.v=e.lockDir*852;
                        spray(e.p,gold,1,113,1,-e.v*.31f);
                        if(e.rush<=0){
                            e.v={};for(int j=0;j<9;++j)enemyShot(e,TAU*j/9,149*mult,1,5);
                            e.flash=.16f;snd.play(Sfx::Enemy,e.p.x);}
                    }else{
                        e.angle=d.angle();goal=d*clamp((range-398)*.78f,-112.f,86.f)+d.side()*(sign*87);}
                    break;}
                case Kind::Crown:{
                    e.angle+=dt*(e.enraged?1.05f:.63f);
                    V target{640+334*sinf(e.age*.64f),213+69*sinf(e.age*1.41f)};
                    goal=(target-e.p)*2.4f;
                    if(e.hp<e.initial*.49f&&!e.enraged){
                        e.enraged=overdrive=true;ring(e.p,26,257,.66f,peach,4.2f);
                        snd.play(Sfx::Phase);rec.log("boss_phase",2,e.hp);}
                    break;}
            }
            if(e.rush<=0&&e.warning<=0){
                if(e.k!=Kind::Crown)for(auto& other:foes){
                    if(&e==&other||other.warm>0)continue;
                    V p=e.p-other.p;
                    if(p.len2()<74*74)goal+=p.unit()*(74-p.len())*2.15f;
                }
                e.v+=(goal-e.v)*(1-expf(-dt*6.1f));
            }
            e.p+=e.v*dt;
            float margin=e.rad()*.72f;
            e.p.x=clamp(e.p.x,X0+margin,X1-margin);e.p.y=clamp(e.p.y,Y0+margin,Y1-margin);
            if(e.cool<=0)volley(e);
            if((player-e.p).len2()<sq(e.rad()+6)){
                damage(e.p);
                if(e.k==Kind::Hunter)hit(e,999);
                if(!hp)return;
            }
        }
    }
    void collide(float dt){
        for(auto& b:bullets){
            if(b.ttl<=0)continue;
            b.prev=b.p;b.p+=b.v*dt;b.ttl-=dt;
            if(b.p.x<8||b.p.x>W-8||b.p.y<73||b.p.y>678){b.ttl=0;continue;}
            if(b.friendly){
                for(auto& e:foes){
                    if(e.hp<=0||e.warm>0)continue;
                    if(distSegment2(b.prev,b.p,e.p)<sq(e.rad()+b.r)){
                        b.ttl=0;hits++;hit(e,1);
                        spray(b.p,kindColor(e.k),5,105,1,b.v*.06f);break;}
                }
            }else{
                float r2=distSegment2(b.prev,b.p,player);
                if(r2<sq(b.r+5.3f)&&inv<=0){
                    damage(b.p);b.ttl=0;if(!hp)break;
                }else if(inv>0&&r2<sq(b.r+5.3f)){
                    b.grazed=true;
                }else if(r2<sq(b.r+23)&&!b.grazed&&inv<=0&&(b.p-player).len2()>=sq(b.r+23)){
                    // Award a near miss on the way out, never just before a direct hit.
                    b.grazed=true;addCharge(1.85f);score+=15;++grazes;
                    snd.play(Sfx::Graze,b.p.x);spray(player,cyan,3,76);
                    rec.log("graze",grazes,int(player.x),int(player.y));
                }
            }
        }
        std::erase_if(bullets,[](const Bolt& b){return b.ttl<=0;});
        std::erase_if(foes,[](const Foe& e){return e.hp<=0;});
    }
    void pickups(float dt){
        for(auto& a:loot){
            a.age+=dt;V d=player-a.p;
            if(d.len()<162||transition>0||a.age>4.5f)a.p+=d.unit()*min(d.len(),dt*488);
            if((a.p-player).len()<26){
                auto c=cyan;wstring s;
                if(a.k==Loot::Flux){
                    int gain=int(min(100.f,charge+18))-int(charge);
                    addCharge(18);
                    if(gain&&charge<100)s=L"脉冲 +"+num(gain);
                }
                if(a.k==Loot::Patch){if(hp<maxHp){++hp;s=L"护盾 +1";}c=rgb(0x80ffac);}
                if(a.k==Loot::Split){weapon=max(weapon,7.5f);s=L"三向散射";c=gold;}
                if(!s.empty()){say(s);ring(player,8,52,.29f,c,2);snd.play(Sfx::Pickup,player.x);}
                rec.log("pickup",int(a.k),hp,int(charge));a.age=10;
            }
        }
        std::erase_if(loot,[](const Drop& a){return a.age>9;});
    }
    void tick(float dt){
        clock+=dt;sceneTime+=dt;
        toastTimer=max(0.f,toastTimer-dt);
        if(scene!=Scene::Pause)skyTime+=dt;
        int h=hover();
        if(h!=hov&&h&&scene!=Scene::Play)snd.play(Sfx::Select,640,.56f);
        hov=h;
        if(scene==Scene::Dying){
            feedback(dt);
            for(auto& b:bullets)b.p+=b.v*(dt*.17f);
            if(sceneTime>1.24f)enter(Scene::Lost);
            return;
        }
        if(scene!=Scene::Play)return;
        feedback(dt);elapsed+=dt;
        slow=max(0.f,slow-dt);
        if(slow>0)dt*=.28f;
        waveTime+=dt;
        pilot(dt);pickups(dt);
        if(waveTime<2.52f&&introVisibility>0)protectFlightPath();
        if(transition<=0&&sent<quota){
            spawnTimer-=dt;if(spawnTimer<=0)spawn();
        }
        enemies(dt);if(hp<=0)return;
        collide(dt);if(hp<=0)return;
        if(foes.empty()&&sent>=quota&&transition<=0){
            transition=2.25f;score+=500*wave;
            for(auto& b:bullets)if(!b.friendly){spray(b.p,cyan,2,55);b.ttl=0;}
            if(hp<maxHp)++hp;
            snd.play(Sfx::Clear);
            rec.log("clear",wave,hp,kills,score);
        }
        if(transition>0){
            transition-=dt;
            if(transition<=0){
                if(wave%5==0){save();enter(Scene::Won);return;}
                ++wave;startWave();snd.scene=wave%5==0?4:1;}
        }
        traceTimer-=dt;
        if(traceTimer<=0){
            traceTimer=.1f;
            rec.log("pilot",int(player.x),int(player.y),hp,int(charge));
            rec.log("arena",int(foes.size()),int(bullets.size()),int(motes.size()),int(wave));}
    }
    wstring status()const{
        static const wchar_t* names[]={L"TITLE",L"GUIDE",L"PLAY",L"PAUSED",L"DOWN",L"RESULT",L"CLEAR"};
        wstring s=L"ARCWAKE  |  弧光潮汐  -  ";s+=names[int(scene)];
        if(scene!=Scene::Title&&scene!=Scene::Guide){
            s+=L"  W"+num(wave,2)+L"  HP"+num(hp)+L"  ["+num(int(player.x))+L","+num(int(player.y))+L"]  "+num(score);
            if(autoFire)s+=L"  LOCK";
            if(cruise)s+=L"  CRUISE";
            if(charge>=100)s+=L"  NOVA";
        }
        if(rec.on)s+=L"  / REC "+timerStr(int(rec.now()));
        if(snd.muted)s+=L"  / MUTE";
        return s;
    }
};
