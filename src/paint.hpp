#pragma once
#include "game.hpp"

struct Art{
    Draw& d;
    Game& a;
    float t,world;
    Art(Draw& draw,Game& game):d(draw),a(game),t(game.clock),world(game.skyTime){}
    void diamond(V p,float r,C c,float w=0){d.poly(p,4,r,0,c,w);}
    void chevrons(V p,int count,float size,C c){
        for(int i=0;i<count;i++){
            V b=p+V{i*size*1.3f,0};d.line(b+V{0,-size},b+V{size*.71f,0},2.1f,c);
            d.line(b+V{size*.71f,0},b+V{0,size},2.1f,c);}
    }
    void mark(V p,float scale,C c){
        auto v=[&](float x,float y){return p+V{x,y}*scale;};
        d.solid(v(-18,12),v(0,-16),v(5,-16),v(-9,12),c);
        d.solid(v(7,-11),v(17,12),v(10,12),v(3,-2),c);
        d.tri(v(-5,12),v(1,1),v(6,12),c);
    }
    void key(float x,float y,float w,const wstring& text,C c=steel,float height=25){
        d.rect(x,y-height*.5f,w,height,dark.alpha(.66f),5);
        d.rect(x,y-height*.5f,w,height,c.alpha(.54f),5,1);
        d.text(x+w*.5f,y,text,15,c,.5f,.35f,1);
    }
    void corners(Box b,float l,C c,float weight=1.5f){
        for(int i:{-1,1})for(int j:{-1,1}){
            V p{b.x+(i<0?b.w:0),b.y+(j<0?b.h:0)};
            d.line(p,p+V{l*i,0},weight,c);d.line(p,p+V{0,l*j},weight,c);}
    }
    void panel(Box b,float opacity=.95f){
        d.rect(b.x,b.y,b.w,b.h,rgb(0x061127,opacity),12);
        d.rect(b.x,b.y,b.w,b.h,steel.alpha(.23f),12,1.2f);
        d.line({b.x+45,b.y},{b.x+b.w-45,b.y},1.5f,cyan.alpha(.46f));
        d.beam({b.x+35,b.y},{b.x+b.w-35,b.y},16,cyan.alpha(.17f));
    }
    void button(Box b,const wstring& label,const wstring& shortcut,bool strong,bool hover){
        float x=b.x,y=b.y,w=b.w,h=b.h;
        float mid=y+h*.5f;
        C c=strong?cyan:(hover?cyan:steel);
        C ink=strong?dark:(hover?cyan:ice);
        if(strong){
            d.glow({x+w*.5f,mid},w*.79f,cyan.alpha(hover?.34f:.17f),h*1.35f);
            d.rect(x+2,y+4,w,h,aqua.alpha(.4f),9);
        }
        d.rect(x,y,w,h,strong?(hover?ice:c):c.alpha(hover?.115f:.049f),8);
        d.rect(x,y,w,h,c.alpha(hover?.95f:.37f),8,1.2f);
        if(strong){
            float k=hover?sinf(t*7)*2.5f:0;
            d.tri({x+23+k,mid-8},{x+23+k,mid+8},{x+36+k,mid},ink);
        }
        d.text(x+(strong?56:24),mid,label,strong?23:20,ink,0,strong?3.f:2.f);
        float kw=shortcut.size()>2?67.f:31.f;
        if(strong){
            d.rect(x+w-kw-19,mid-13,kw,26,ink.alpha(.43f),5,1.2f);
            d.text(x+w-kw*.5f-19,mid,shortcut,16,ink,.5f,.45f,1);
        }else key(x+w-kw-19,mid,kw,shortcut,c);
    }
    void logo(float x,float y,float size){
        // Seven original slanted stencil glyphs built on a 64 x 84 design grid.
        float offset=0;
        auto p=[&](float u,float v){return V{x+size*(offset+u+(84-v)*.188f),y+v*size};};
        auto quad=[&](C col,float a1,float a2,float b1,float b2,float c1,float c2,float d1,float d2){
            d.solid(p(a1,a2),p(b1,b2),p(c1,c2),p(d1,d2),col);};
        auto drawLogo=[&](C left,C right){
            offset=0;
            for(auto ch:wstring(L"ARCWAKE")){
                C c=offset<205?left:right;
                auto bar=[&](float x0,float y0,float x1,float y1){quad(c,x0,y0,x1,y0,x1,y1,x0,y1);};
                if(ch=='A'){
                    quad(c,0,84,23,0,39,0,18,84);quad(c,24,0,42,0,65,84,47,84);
                    quad(c,19,50,46,50,51,65,16,65);
                }else if(ch=='R'){
                    bar(0,0,17,84);bar(12,0,49,15);
                    quad(c,43,0,49,0,63,14,45,17);bar(46,14,63,40);
                    quad(c,46,34,63,39,49,54,42,40);bar(12,39,49,54);
                    quad(c,25,51,45,51,65,84,44,84);
                }else if(ch=='C'){
                    quad(c,0,16,15,0,21,15,17,20);bar(0,16,17,69);
                    quad(c,0,68,17,65,23,70,15,84);
                    quad(c,15,0,63,0,59,16,15,16);quad(c,15,68,61,68,57,84,15,84);
                }else if(ch=='W'){
                    quad(c,0,0,17,0,24,84,7,84);quad(c,7,84,28,23,44,23,24,84);
                    quad(c,30,23,46,23,60,84,44,84);quad(c,44,84,58,0,75,0,60,84);
                }else if(ch=='K'){
                    bar(0,0,17,84);quad(c,12,43,44,0,65,0,22,57);
                    quad(c,24,44,38,32,66,84,45,84);
                }else if(ch=='E'){
                    bar(0,0,17,84);bar(15,0,61,16);bar(15,34,53,49);bar(15,68,61,84);
                }
                offset+=ch=='W'?82:(ch=='C'?70:72);
            }
        };
        d.glow({x+380,y+51},284,cyan.alpha(.15f),117);
        y+=4;drawLogo(rgb(0x335898),rgb(0x086f93));y-=4;
        drawLogo(ice,cyan);
    }
    void ship(V p,V u,float s,float time,bool hero=false,float boost=0){
        V side=u.side();
        auto at=[&](float x,float y){return p+(u*x+side*y)*s;};
        d.glow(p,s*47,blue.alpha(.20f),s*38,u);
        d.glow(at(-11,0),s*34,aqua.alpha(.25f),s*17,u);
        for(int k:{-1,1}){
            float j=float(k);
            float flame=12+3*sinf(39*time+j)+boost*13;
            V tail=at(-15,7*j);
            d.beam(tail,at(-21-flame,7*j),7*s,cyan.alpha(.65f));
            d.tri(at(-15,5.4f*j),at(-18-flame,7*j),at(-15,8.6f*j),aqua.alpha(.82f));
            d.tri(at(-15,5.9f*j),at(-14-flame*.77f,7*j),at(-15,8.1f*j),ice);
            d.tri(at(17,0),at(-16,16*j),at(-10,2*j),rgb(0x193769));
            d.solid(at(10,j*2),at(-14,16*j),at(-12,9*j),at(-3,5*j),k<0?rgb(0xccfafa):rgb(0x64bcd8));
            d.tri(at(-4,7*j),at(-14,16*j),at(-17,16*j),ice);
            d.tri(at(-13,11*j),at(-13,14*j),at(4,5*j),rgb(0x3870ac));
            d.solid(at(-2,4*j),at(-12,4*j),at(-17,9*j),at(-8,9*j),rgb(0x0c224c));
            d.line(at(-15,9*j),at(-8,9*j),.7f*s,cyan);
            d.solid(at(-10,4*j),at(-17,6*j),at(-17,8*j),at(-6,7*j),rgb(0x387cbc));
            d.line(at(-17,6*j),at(-17,8*j),1.15f*s,ice);
            d.solid(at(21,0),at(-7,6*j),at(-12,3*j),at(-8,0),k<0?ice:rgb(0x9bcce8));
            d.tri(at(16,0),at(-6,4*j),at(-12,0),rgb(0x132d55));
            d.tri(at(10,0),at(-3,2.7f*j),at(-6,0),k<0?cyan:rgb(0x0798c9));
            if(hero){
                d.line(at(-12,13*j),at(5,4.35f*j),.25f*s,cyan);
                d.line(at(-15.6f,15.4f*j),at(-6.3f,10.36f*j),.36f*s,pink);
                d.line(at(-9,10*j),at(-7.5f,8.8f*j),.31f*s,dark);
                d.line(at(-8,9.5f*j),at(-6.5f,8.3f*j),.31f*s,dark);
                d.line(at(-7,9*j),at(-5.5f,7.8f*j),.31f*s,dark);
                d.line(at(19,0),at(3,3*j),.29f*s,ice);
                d.line(at(-6,3.5f*j),at(-12,1*j),.36f*s,ice);
                d.disk(at(-12,12*j),.52f*s,pink);d.glow(at(-12,12*j),s*3,pink);
                d.line(at(7,1.3f*j),at(-1,2.4f*j),.13f*s,ice);
            }
        }
        d.glow(at(4,0),11*s,cyan.alpha(.51f),4*s,u);
        d.line(at(7,0),at(1,0),.65f*s,ice);
        if(!hero){
            d.disk(p,6.9f,dark);d.disk(p,5.5f,cyan);d.disk(p,3.5f,ice);
        }else{
            d.solid(at(-10,-1),at(-6,0),at(-10,1),at(-13,0),cyan);
            d.line(at(-3,-1.9f),at(4,-.4f),s*.35f,ice);
            d.glow(at(20,0),6*s,ice.alpha(.44f));
        }
    }
    void title(){
        V p{931+6*sinf(t*.62f),350+8*sinf(t*1.22f)};
        V u=dir(-.48f+.029f*sinf(t*.67f));
        d.sky(world,true,{sinf(t*.27f)*4,0});
        for(int j=0;j<3;j++){
            V o{932,301};float r=204+j*11.f;
            d.arc(o,r,3.6f+j*1.1f+t*.12f,1.18f,.95f,(j==1?cyan:ice).alpha(.26f));
            d.arc(o,r,5.45f+j*.14f-t*.12f,1.59f,1.15f,ice.alpha(.32f));
        }
        for(int k:{-1,1}){
            V tail=p-u*(17*8)+u.side()*(7*k*8.f);
            d.beam(tail,tail-u*298,20,cyan.alpha(.31f));d.line(tail,tail-u*(k<0?193.f:336.f),1.4f,cyan.alpha(.62f));
            d.line(tail+V{0,18},tail-u*190+V{0,18},.8f,blue.alpha(.48f));
        }
        Rng stars{791};
        for(int n=0;n<47;n++){
            float a1=fmodf(t*stars.f(.1f,.36f)+stars.f(),1);
            V m=p+u*(290-a1*715)+u.side()*stars.f(-215,239);
            if(m.x<605)continue;
            d.line(m,m+u*stars.f(3,32),stars.f(.8f,1.9f),ice.alpha(sinf(a1*PI)*.46f));
        }
        ship(p,u,8.05f,world,true,.61f);
        d.rect(0,0,1280,92,dark.alpha(.12f));
        mark({109,61},.93f,cyan);d.text(139,62,L"ARC   /   07",19,ice,0,2);
        d.line({279,61},{355,61},1,steel.alpha(.45f));d.text(374,62,L"NEON   ARCADE",14,steel,0,2.35f);
        d.text(1105,61,L"最佳战绩",16,steel,1,1);
        d.text(1014,61,num(a.best,7),23,ice,1,1.3f,1);
        d.rect(1169,40,64,42,(a.hov==3?cyan:steel).alpha(.07f),8);
        d.rect(1169,40,64,42,(a.hov==3?cyan:steel).alpha(.39f),8,1);
        d.text(1185,61,L"M",14,ice,.5f,0,1);
        for(int i=0;i<4;++i){
            float h=a.snd.muted?1.f:6+10*sq(sinf(t*4+i));
            d.line({1201+i*5.f,61-h/2},{1201+i*5.f,61+h/2},2.2f,a.snd.muted?pink:cyan);}
        d.rect(96,173,32,3,cyan);
        d.text(144,175,L"弧 光 潮 汐",25,ice,0,4.5f);
        logo(93,217,1.045f);
        d.text(97,351,L"突破五个海区，击穿日冕核心。",21,rgb(0xb5cce3),0,1.6f);
        button(startBox,L"开始航行",L"ENTER",true,a.hov==1);
        key(97,536,31,L"H",a.hov==2?cyan:steel);
        d.text(146,535,L"操作与图鉴",19,a.hov==2?cyan:ice,0,1.6f);chevrons({276,536},1,5,a.hov==2?cyan:steel);
        d.line({96,621},{1184,621},1,steel.alpha(.29f));
        key(96,660,69,L"WASD");d.text(181,660,L"移动",17,ice,0,1);
        key(269,660,57,L"LMB");d.text(341,660,L"瞄准射击",17,ice,0,1);
        key(476,660,68,L"SPACE");d.text(559,660,L"闪避",17,ice,0,1);
        key(650,660,31,L"E");d.text(697,660,L"脉冲",17,ice,0,1);
        key(788,660,31,L"F");d.text(835,660,L"自动射击",17,ice,0,1);
        d.text(1183,661,L"01   /   静海",17,cyan,1,2);
        for(int i=0;i<5;++i)d.rect(1032+i*7.f,654,3,12,i?steel.alpha(.53f):cyan);
    }
    void enemy(const Foe& e){
        V p=e.p;float r=e.rad(),a0=e.angle;
        C c=kindColor(e.k);
        if(e.warm>0){
            float u=sat(e.warm/(e.k==Kind::Crown?1.3f:.72f));
            d.glow(p,r*2.65f,c.alpha((1-u)*.49f));
            d.disk(p,r+26*u,c.alpha(.59f),1.4f);
            for(int n=0;n<4;n++){
                float b=TAU*n/4+u;V v=dir(b);
                d.line(p+v*(r+26*u-6),p+v*(r+26*u+5),2,c);
            }
            d.disk(p,3+3*sinf(u*PI),c);return;
        }
        if(e.k==Kind::Spear&&e.warning>0){
            V end=p+e.lockDir*470;
            d.beam(p,end,16,gold.alpha(.19f));
            for(int j=0;j<18;j++){
                V b=p+e.lockDir*(j*26+fmodf(world*159,26.f));
                d.line(b,b+e.lockDir*13,1.65f,gold.alpha(.73f));}
            d.line(p,p+e.lockDir*(470*(1-e.warning/.84f)),2,ice);
        }
        if(e.k==Kind::Crown)c=e.enraged?peach:pink;
        float scale=e.hit>0?1.12f:1.f;
        d.glow(p,r*3.35f,c.alpha(.32f+(e.flash/.14f)*.3f));
        auto point=[&](float x,float y){return p+(dir(a0)*x+dir(a0).side()*y)*(r*scale);};
        switch(e.k){
            case Kind::Hunter:{
                for(int k:{-1,1}){
                    float j=float(k);
                    d.tri(point(1.2f,0),point(-1.1f,.94f*j),point(-.47f,0),c);
                    d.tri(point(.75f,0),point(-.92f,.54f*j),point(-.29f,0),rgb(0x500f43));
                    d.line(point(1.2f,0),point(-.54f,.72f*j),1.5f,rgb(0xffc4d7));
                }
                d.disk(p,3.5f,ice);break;}
            case Kind::Flare:{
                d.poly(p,6,r,a0,dark,0);d.poly(p,6,r,a0,c,2);
                for(int k=0;k<3;k++){
                    V v=dir(a0+TAU*k/3);
                    d.solid(p+v*12+v.side()*4,p+v*21+v.side()*2.6f,p+v*21-v.side()*2.6f,p+v*12-v.side()*4,c);
                    d.line(p+v*18,p+v*20,1.6f,ice);}
                d.disk(p,9,c,.99f);d.disk(p,5.3f,gold);d.disk(p,2.7f,ice);break;}
            case Kind::Prism:{
                for(int j=0;j<4;j++){
                    V u=dir(a0+PI*.5f*j),v=u.side();
                    d.tri(p+u*8-v*6,p+u*24-v*3,p+u*9+v*10,violet);
                    d.line(p+u*24-v*3,p+u*9+v*10,2,c);
                    d.line(p+u*24-v*3,p+u*10-v*6,1.4f,ice);
                }
                d.poly(p,4,13,-a0,dark,0);d.poly(p,4,13,-a0,c,2);d.poly(p,4,7,a0,ice,0);break;}
            case Kind::Spear:{
                for(int k:{-1,1}){
                    float j=float(k);
                    d.tri(point(1.54f,0),point(-.8f,.68f*j),point(-1.14f,0),rgb(0x712443));
                    d.line(point(1.54f,0),point(-.8f,.68f*j),2.3f,gold);
                    d.line(point(-.4f,.78f*j),point(-1.39f,.49f*j),2.8f,gold);
                    d.line(point(.67f,0),point(-.89f,.25f*j),1.9f,ice);
                }break;}
            case Kind::Crown:{
                d.glow(p,188,pink.alpha(.23f));d.disk(p,46,dark);
                d.disk(p,40,c,3);d.disk(p,30,lilac,1.3f);
                for(int j=0;j<8;j++){
                    V u=dir(a0+j*TAU/8),v=u.side();
                    d.solid(p+u*47-v*13,p+u*74,p+u*47+v*13,p+u*36,c.tint(.5f));
                    d.line(p+u*47-v*13,p+u*74,2.1f,c);d.line(p+u*74,p+u*47+v*13,2.2f,ice);
                    d.line(p+u*43,p+u*60,3.5f,c);d.disk(p+u*51,2.7f,ice);
                    d.arc(p,57,-a0+j*TAU/8,.26f,2,peach);
                }
                d.poly(p,6,22,-a0,c,3.5f);d.glow(p,48,c.alpha(.84f));
                d.disk(p,12+2*sinf(world*8),ice);break;}
        }
        if(e.hit>0){
            if(e.k==Kind::Crown){
                d.glow(p,r*1.4f,c.alpha(e.hit*3.6f));d.disk(p,r*.73f,ice.alpha(e.hit*9),2.5f);
            }else{
                d.glow(p,r*2.1f,ice.alpha(e.hit*8));d.disk(p,r*.74f,ice.alpha(e.hit*7.4f));}}
        if(e.locked&&a.autoFire){
            float radius=r+(e.k==Kind::Crown?30.f:11.f);
            for(int j=0;j<4;++j)
                d.arc(p,radius,world*1.3f+j*PI*.5f,.42f,1.8f,cyan.alpha(.89f),5);
        }
        if(e.flash>0)d.disk(p,r*(2-e.flash/.14f),c.alpha(e.flash/.17f),2.3f);
        if(e.hp<e.initial&&e.initial>2&&e.k!=Kind::Crown){
            d.rect(p.x-r,p.y-r-12,2*r,3,dark);d.rect(p.x-r,p.y-r-12,2*r*e.hp/e.initial,3,c);}
    }
    void guide(){
        d.sky(world,false,{});d.glow({1010,180},500,blue.alpha(.13f));
        d.text(85,65,L"操作与图鉴",38,ice,0,4);
        d.text(1189,65,L"FIELD   MANUAL     /     07",15,cyan,1,2.1f);
        d.line({86,107},{1194,107},1.3f,steel.alpha(.34f));
        d.text(87,148,L"航行控制",21,cyan,0,3);
        d.text(686,148,L"目标识别",21,cyan,0,3);
        const wchar_t *keys[]={L"WASD",L"LMB",L"SPACE",L"E / RMB",L"F",L"C",L"SHIFT",L"ESC / P",L"M / J"};
        const wchar_t *functions[]={L"移动飞船，中心白点为受击判定",L"鼠标瞄准并按住射击，方向键也可开火",
            L"沿移动方向闪避，短暂免疫伤害",L"满充能时清除弹幕并打击全场",
            L"开关辅助瞄准与自动射击",L"开关定速移动，再按同向键停下",L"按住精细移动，适合穿越弹幕",
            L"暂停或继续，暂停时按 R 重开",L"分别开关声音与屏幕震动"};
        for(int i=0;i<9;i++){
            float y=196+i*43.f;
            key(86,y,101,keys[i],ice,28);d.text(212,y,functions[i],18,steel,0,.45f);
        }
        d.line({620,137},{620,563},1,steel.alpha(.25f));
        const wchar_t *names[]={L"追猎",L"焰环",L"棱镜",L"长梭",L"日冕"};
        const wchar_t *descriptions[]={L"曲线追踪，近身撞击",L"侧移，朝机体扇形齐射",L"旋转释放双重环状弹幕",L"虚线预警后直线突进",L"第五海区首领，半血后加速"};
        for(int i=0;i<5;i++){
            float y=207+68.f*i;
            if(i!=4)enemy(Foe{Kind(i),{718,y},0,t*.73f,1,1});
            else{
                d.glow({718,y},52,pink.alpha(.51f));
                for(int k=0;k<8;k++){
                    auto u=dir(t+k*PI/4);
                    d.tri(V{718,y}+u*27,V{718,y}+u*15+u.side()*6,V{718,y}+u*15-u.side()*6,pink);}
                d.disk({718,y},13,pink,2);d.disk({718,y},6,ice);}
            d.text(767,y,names[i],20,kindColor(Kind(i)),0,2);
            d.text(863,y,descriptions[i],18,ice);
        }
        d.text(685,551,L"贴近敌弹擦过可充能。每过一区回复一格护盾。",17,steel);
        button(backBox,L"返回首页",L"ESC",true,a.hov==1);
    }
    void bullet(const Bolt& b){
        V u=b.v.unit(),p=b.p;
        if(b.friendly){
            C c=b.style==0?cyan:blue;
            d.glow(p-u*7,28,c.alpha(.53f),9,u);
            d.line(p-u*18,p,4.6f,c.alpha(.79f));d.line(p-u*10,p,2.5f,ice);
        }else{
            C c=b.style==0?pink:(b.style==1?peach:rgb(0xff539f));
            float r=b.r;
            d.glow(p,22,c.alpha(.62f));d.line(p-u*11,p,3,c.alpha(.55f));
            d.disk(p,r+1.4f,rgb(0x651344));d.disk(p,r+.3f,c);d.disk(p,r*.53f,rgb(0xfff2bb));
        }
    }
    void pickup(const Drop& z){
        V p=z.p+V{0,3*sinf(z.age*4)};
        C c=z.k==Loot::Flux?cyan:(z.k==Loot::Patch?rgb(0x80ffac):gold);
        d.glow(p,40,c.alpha(.41f));diamond(p,15,dark);diamond(p,15,c,1.45f);
        if(z.k==Loot::Patch){
            d.line(p-V{5,0},p+V{5,0},3,c);d.line(p-V{0,5},p+V{0,5},3,c);
        }else if(z.k==Loot::Split){
            for(int i=-1;i<=1;i++)d.line(p+V{i*2.f,5},p+V{i*5.f,-4},1.8f,c);
        }else{
            d.tri(p+V{1,-8},p+V{-5,1},p+V{2,1},c);d.tri(p-V{1,-8},p-V{-5,1},p-V{2,1},c);}
    }
    void field(){
        d.sky(world,false,(a.player-center)*.057f);
        d.glow({940,511},410,pink.alpha(.036f));
        d.disk({640,375},237,steel.alpha(.068f),1);
        d.disk({640,375},255,steel.alpha(.063f),1);
        for(int j=0;j<12;j++){
            float angle=j*PI/6+world*.048f;
            V u=dir(angle);
            d.line(V{640,375}+u*237,V{640,375}+u*249,1.6f,steel.alpha(.15f));
            d.arc({640,375},255,angle,.073f,2.6f,steel.alpha(.12f),4);
        }
        d.rect(18,76,1244,599,cyan.alpha(.14f),7,1);
        corners({18,76,1244,599},24,cyan.alpha(.67f),1.8f);
        // Draw the sector name on the chart, underneath the ship and projectiles.
        if(a.waveTime<2.52f&&a.scene==Scene::Play&&a.introVisibility>0){
            float k=smooth(a.waveTime*4)*smooth((2.52f-a.waveTime)*1.72f);
            d.opacity=k*a.introVisibility;
            d.text(640,279-7*k,L"S E C T O R     /     "+num(a.wave,2),16,a.wave%5?cyan:pink,.5f,2);
            d.text(640,337-7*k,zoneName(a.wave),44,ice,.5f,9);
            d.opacity=1;
        }
        if(a.shakeOn&&a.shake>0&&a.scene!=Scene::Pause)
            d.offset=V{sinf(world*177),cosf(world*130)}*a.shake*.68f;
        for(auto& m:a.motes){
            float k=m.ttl/m.life;
            if(m.type==1){
                d.line(m.p,m.p-m.v*min(.063f,m.ttl*.47f),m.size*(.3f+.7f*k),m.color.alpha(k));
                if(m.size>2.8f)d.glow(m.p,14*k,m.color.alpha(.49f*k));}
            else{d.disk(m.p,m.size*k,m.color.alpha(k));d.glow(m.p,m.size*5,m.color.alpha(.33f*k));}
        }
        for(auto& q:a.rings){
            float f=q.age/q.life,k=1-f;
            d.disk(q.p,mix(q.from,q.to,1-k*k),q.color.alpha(k),q.width*(.4f+.6f*k));}
        for(auto& z:a.loot)pickup(z);
        for(auto& e:a.foes)enemy(e);
        for(auto& b:a.bullets)if(b.friendly)bullet(b);
        if(a.hp>0){
            auto p=a.player;
            d.glow(p,84+20*a.burst,cyan.alpha(.137f+.07f*sinf(world*9)));
            if(a.inv>0){
                d.glow(p,66,cyan.alpha(.26f));
                d.disk(p,28+2*sinf(world*9),cyan.alpha(.61f),1.65f);
                if(a.dashCd<=0)d.arc(p,31,-PI*.5f,TAU*sat(a.inv/1.68f),2.4f,a.inv<.38f?gold:ice);
            }
            if(a.dashTime>0){
                V trail=p-a.dashOrigin;
                d.beam(p,p-trail.unit()*min(133.f,trail.len()),min(48.f,trail.len()*.46f),cyan.alpha(.74f));
            }
            if(a.dashCd>0){d.arc(p,31,-PI/2,TAU*(1-a.dashCd/1.38f),2,blue.alpha(.79f));}
            ship(p,a.aim,1.14f,world,false,a.velocity.len()/300);
            if(a.burst>0){
                V b=p+a.aim*25;
                d.glow(b,31,cyan.alpha(a.burst*12));d.disk(b,a.burst*68,ice.alpha(.91f));}
            if(a.input.held[VK_SHIFT])d.disk(p,8.7f,ice,1);
            if(a.hurt>0)d.arc(p,39,a.hitDir.angle()-.63f,1.26f,4.5f,pink.alpha(a.hurt*2));
        }
        for(auto& b:a.bullets)if(!b.friendly)bullet(b);
        if(a.hp>0&&a.inv>0){
            d.disk(a.player,6.4f,dark);d.disk(a.player,5.3f,a.inv<.38f?gold:cyan);d.disk(a.player,3.5f,ice);}
        if(a.pulse>0)d.glow(a.player,1240,cyan.alpha(a.pulse*.35f));
        for(auto& v:a.popups){
            if((v.p-a.player).len2()<sq(54))continue;
            float x=clamp(v.p.x,70.f,1210.f),y=clamp(v.p.y,92.f,654.f);
            float alpha=sat((.78f-v.age)*4);
            d.text(x+1,y+1,v.s,17,dark.alpha(alpha),.5f);
            d.text(x,y,v.s,17,v.color.alpha(alpha),.5f);}
        d.offset={};
        if(a.hurt>0){
            float k=sat(a.hurt*2.1f);
            d.rect(0,0,W,H,pink.alpha(a.damageGlow*.52f));
            d.rect(4,4,W-8,H-8,pink.alpha(k),18,6);
            for(int i=0;i<2;i++){
                d.glow({i*W,360},220,pink.alpha(k*.53f),916);
                d.glow({640,i*H},1120,pink.alpha(k*.5f),165);}
        }
    }
    void hud(){
        C hpcolor=a.hp<=2?pink:cyan;
        d.rect(0,0,W,74,dark.alpha(.83f));
        mark({42,40},.8f,hpcolor);
        d.text(72,29,L"护盾",16,ice,0,1.6f);
        d.text(125,29,num(a.hp)+L" / 6",16,hpcolor,0,1,1);
        for(int i=0;i<maxHp;++i){
            float x=72+i*33.f;
            d.solid({x,54},{x+4,42},{x+32,42},{x+28,54},i<a.hp?hpcolor:steel.alpha(.18f));}
        d.beam({71,51},{69+33.f*a.hp,51},17,hpcolor.alpha(.24f));
        if(a.combo>1){
            d.text(312,30,num(a.combo)+L"  连击",18,gold);
            d.rect(312,48,100,4,gold.alpha(.19f),2);
            d.rect(312,48,100*sat(a.comboTimer/3.25f),4,gold,2);}
        auto sector=L"海区 "+num(a.wave,2)+L"    /    "+zoneName(a.wave);
        if(a.wave%5==0)sector+=a.overdrive?L"   II  超载":L"   I";
        d.text(640,27,sector,20,a.overdrive?gold:ice,.5f,2);
        if(a.wave%5!=0){
            float width=min(13.f,244.f/a.quota);
            for(int j=0;j<a.quota;j++)d.rect(640-a.quota*width*.5f+j*width,47,width-3,5,j<a.cleared?cyan:steel.alpha(.28f),1);
        }else{
            auto accent=a.overdrive?gold:pink;
            d.rect(465,46,350,7,accent.alpha(.19f),2);
            d.rect(465,46,350*a.bossFraction,7,accent,2);
            d.rect(635,44,2,11,ice.alpha(.8f));}
        d.text(952,39,timerStr(int(a.elapsed)),19,steel,1,.6f,1);
        d.line({982,25},{982,54},1,steel.alpha(.35f));
        d.text(1171,39,num(a.score,7),32,ice,1,1.3f,1);
        d.rect(1211,20,45,42,steel.alpha(a.hov==1?.22f:.073f),6);
        d.rect(1211,20,45,42,steel.alpha(.37f),6,1);
        d.rect(1227,33,4,16,ice,1);d.rect(1236,33,4,16,ice,1);
        d.rect(0,677,1280,43,dark.alpha(.88f));
        bool ready=a.charge>=100;
        key(25,699,27,L"E",ready?cyan:steel,22);
        d.text(64,699,ready?L"脉冲就绪":L"脉冲",17,ready?cyan:ice);
        float x=ready?149:115;
        d.rect(x,695,150,8,steel.alpha(.16f),4);
        d.rect(x,695,150*a.charge*.01f,8,ready?cyan:blue,4);
        if(ready)d.glow({x+75,699},129,cyan.alpha(.21f+.07f*sinf(world*6)),24);
        else d.text(276,700,num(int(a.charge))+L"%",17,steel,0,.3f,1);
        key(371,699,63,L"SPACE",a.dashCd>0?steel:cyan,22);
        d.text(445,699,L"闪避",17,ice);
        d.rect(491,695,74,8,steel.alpha(.16f),4);d.rect(491,695,74*(1-sat(a.dashCd/1.38f)),8,cyan,4);
        if(a.toastTimer>0&&a.scene==Scene::Play)
            d.text(717,699,a.toast,16,cyan.alpha(sat(a.toastTimer*4)),.5f);
        else if(a.weapon>0)d.text(617,699,L"散射  "+num(int(ceil(a.weapon)))+L"s",17,gold);
        if(a.cruise)d.text(913,699,L"定速",16,cyan,1);
        key(949,699,26,L"F",a.autoFire?cyan:steel,22);
        d.text(986,699,a.autoFire?L"自动射击":L"手动射击",17,a.autoFire?cyan:steel);
        key(1119,699,45,L"ESC",steel,22);d.text(1175,699,L"暂停",17,steel);
        if(a.transition>0){
            d.opacity=sat(a.transition*2)*sat((2.25f-a.transition)*4);
            d.text(640,284,L"海区突破",31,cyan,.5f,4);
            d.text(640,323,L"奖励   +"+num(a.wave*500),18,ice,.5f,1);
            d.opacity=1;}
        if(a.scene==Scene::Play&&a.aimMouse&&a.focus&&!a.hov&&(!a.autoFire||a.input.mouseHeld)){
            V m=a.input.mouse;
            d.disk(m,9.2f+a.aimPulse*17,ice.alpha(.83f),1.25f);
            for(int j=0;j<4;++j){V v=dir(j*PI/2);d.line(m+v*7,m+v*13,1.95f,cyan);}
            d.disk(m,1.6f,ice);}
    }
    void pause(){
        d.rect(0,0,W,H,dark.alpha(.74f));
        panel({388,123,504,477});
        d.text(640,179,L"S Y S T E M   /   H O L D",14,cyan,.5f,1.4f);
        d.text(640,232,L"航行暂停",41,ice,.5f,6);
        d.text(640,294,L"海区 "+num(a.wave,2)+L"   ·   "+timerStr(int(a.elapsed))+L"   ·   "+num(a.score,7),18,steel,.5f,1.2f);
        button(resumeBox,L"继续航行",L"ESC",true,a.hov==1);
        button(retryBox,L"重新开始",L"R",false,a.hov==2);
        button(homeBox,L"返回首页",L"H",false,a.hov==3);
        d.text(640,564,L"M  声音 "+wstring(a.snd.muted?L"关":L"开")+L"         J  震动 "+wstring(a.shakeOn?L"开":L"关"),16,steel,.5f,1);
    }
    void result(){
        bool won=a.scene==Scene::Won;C c=won?cyan:pink;
        d.rect(0,0,W,H,dark.alpha(.82f));
        d.glow({640,231},556,c.alpha(.13f),358);
        panel({349,66,582,593});
        d.glow({640,141},242,c.alpha(.13f),127);
        d.text(640,122,won?L"H O R I Z O N   /   C L E A R":L"S I G N A L   /   L O S T",15,c,.5f,1.8f);
        d.text(640,175,won?L"穿越日冕":L"航行终止",41,ice,.5f,6);
        d.line({404,221},{876,221},1.2f,steel.alpha(.22f));
        d.text(640,260,a.newBest?L"个人新纪录":L"本次得分",18,a.newBest?gold:steel,.5f,2.1f);
        d.text(640,316,num(a.score,7),62,ice,.5f,3,1);
        d.text(640,366,L"最佳   "+num(a.best,7)+L"    /    海区  "+num(a.wave,2)+L"   "+zoneName(a.wave),17,steel,.5f,1);
        d.line({404,397},{876,397},1.2f,steel.alpha(.22f));
        const wchar_t *labels[]={L"航时",L"击破",L"最高连击",L"擦弹"};
        wstring values[]={timerStr(int(a.elapsed)),num(a.kills),num(a.peak),num(a.grazes)};
        for(int i=0;i<4;i++){
            float x=466+116.f*i;
            d.text(x,429,labels[i],16,steel,.5f,1);d.text(x,460,values[i],23,ice,.5f,1,1);}
        button(againBox,won?L"无尽航行":L"再来一次",L"ENTER",true,a.hov==1);
        key(578,599,46,L"ESC",a.hov==2?cyan:steel);d.text(642,599,L"返回首页",18,a.hov==2?cyan:ice,0,1.5f);
    }
    void render(){
        d.opacity=1;d.offset={};
        switch(a.scene){
            case Scene::Title:title();break;
            case Scene::Guide:guide();break;
            default:
                field();hud();
                if(a.scene==Scene::Pause)pause();
                if(a.scene==Scene::Dying)d.rect(0,0,W,H,dark.alpha(smooth((a.sceneTime-.51f)*1.55f)*.68f));
                if(a.scene==Scene::Lost||a.scene==Scene::Won)result();
                break;
        }
        if(a.toastTimer>0&&a.scene==Scene::Title){
            d.opacity=sat(a.toastTimer*4);
            float y=587.f;
            d.rect(462,y-20,356,40,dark.alpha(.94f),9);
            d.rect(462,y-20,356,40,cyan.alpha(.41f),9,1);
            d.text(640,y,a.toast,17,ice,.5f,.64f);d.opacity=1;
        }
        d.flush();
    }
};
