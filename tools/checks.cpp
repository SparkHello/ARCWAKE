// Logic checks only. No window, graphics submission, sound device or video encoder is started.
#include "../src/game.hpp"
#include <cstdlib>
static int n=0;
void check(bool condition,const char* title) {
    ++n;
    std::cout<<(condition?"PASS  ":"FAIL  ")<<title<<"\n";
    if(!condition)std::exit(1);
}
int main(){
    Audio audio;Recorder recorder;Game g(audio,recorder);
    g.begin();g.inv=0;
    const V walls[]={{X0,378},{X1,378},{550,Y0},{709,Y1}};
    const V normals[]={{-1,0},{1,0},{0,-1},{0,1}};
    for(int i=0;i<4;i++){
        g.player=walls[i];g.dashCd=g.dashTime=g.inv=0;
        size_t count=audio.queue.size();
        check(!g.tryDash(normals[i])&&!g.dashCd&&!g.inv&&!g.dashTime&&audio.queue.size()==count,
              "Outward dash preserves cooldown, invulnerability and audio queue");
        check(g.tryDash(-normals[i])&&g.dashTime>0&&g.dashCd>0,"Instant inward retry accepted");
        check(!g.wallNotice&&g.toastTimer==0,"Successful retry dismisses the boundary notice");
        auto initial=g.player;
        for(int j=0;j<19;++j)g.pilot(1/120.f);
        check(dot(g.player-initial,normals[i])<-150,"Dash moves inward by more than 150 units");
    }
    g.player={X0,Y0};g.dashCd=g.dashTime=0;
    check(!g.tryDash(V{-1,-1}.unit()),"Outward corner is blocked");
    check(g.tryDash(V{-1,1}.unit())&&g.dashDir.x==0&&g.dashDir.y>0,"Oblique direction slides along wall");
    g.begin();g.inv=0;
    auto makeBullet=[&](float distance){
        V p=g.player+V{-50,distance};g.bullets.push_back({p,p,{240,0},5,3,false});};
    makeBullet(0);
    for(int i=0;i<45;i++)g.collide(1.f/120);
    check(g.grazes==0&&g.hp==maxHp-1&&g.score==0,"Direct hit cannot earn near-miss points");
    g.inv=0;makeBullet(16);
    for(int i=0;i<60;i++)g.collide(1.f/120);
    check(g.grazes==1&&g.hp==maxHp-1&&g.score==15,"Clean near miss scores exactly once on exit");
    g.inv=1;makeBullet(0);
    for(int i=0;i<60;i++)g.collide(1.f/120);
    check(g.grazes==1&&g.hp==maxHp-1,"Invulnerable crossing cannot score or damage");
    g.charge=100;g.nova();
    check(g.charge==0&&g.inv>=.7f&&std::all_of(g.bullets.begin(),g.bullets.end(),[](auto& b){return b.ttl<0;}),"Pulse spends charge and clears enemy projectiles");
    g.charge=100;g.toastTimer=0;g.loot.push_back({g.player,Loot::Flux});g.pickups(.002f);
    check(g.charge==100&&g.toastTimer==0,"Capped flux does not show a false +18");
    g.say(L"pickup");g.pause();auto paused=g.elapsed;auto pos=g.player;
    for(int i=0;i<360;++i)g.tick(1/120.f);
    check(g.scene==Scene::Pause&&g.toastTimer==0&&paused==g.elapsed&&(pos-g.player).len2()==0,"Pause freezes gameplay and clears combat notices");
    g.resume();g.press('F');g.press('C');g.press('A');g.tick(.00833f);
    check(g.autoFire&&g.cruise&&g.velocity.x<0,"Keyboard switches and movement");
    g.begin();
    check(!g.cruise&&!g.autoFire&&g.bullets.empty()&&g.hp==maxHp&&g.score==0,"Restart clears run state");
    check(g.introVisibility==1,"Sector name visible at the normal spawn point");
    g.player={682,391};g.tick(1.f/120);
    check(g.introVisibility>0 && g.introVisibility<1,"Sector name dims on approach");
    g.player={682,364};g.tick(1.f/120);
    check(g.introVisibility==0,"R08 upward path clears the sector name");
    g.player={640,114};g.tick(1.f/120);
    check(g.introVisibility==0,"No title flash after exit");
    g.startWave();check(g.introVisibility==1,"Next sector gets a fresh title");
    g.player={640,308};g.startWave();
    check(g.introVisibility==0,"New sector protects a player already in the label area");
    g.begin();
    check(distSegment2({10,50},{110,50},{60,50})==0&&distSegment2({10,50},{110,50},{112,50})==4,"Swept contact includes segment interior and endpoints");
    g.wave=5;g.startWave();g.spawn();
    check(g.quota==1&&g.foes.front().k==Kind::Crown,"Sector five spawns one boss");
    g.foes.front().warm=0;g.foes.front().hp=75;g.enemies(.008f);
    check(g.overdrive&&audio.queue.back().id==Sfx::Phase,"Boss phase has its own cue and HUD state");
    const auto cues=audio.queue.size();g.enemies(.008f);
    check(cues==audio.queue.size(),"Boss phase cue fires once");
    g.wave=6;g.startWave();check(!g.overdrive&&g.quota>11,"Endless sector resets boss phase and raises difficulty");
    std::cout<<n<<" checks passed\n";
}
