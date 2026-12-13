#pragma once
// One batched pass. All distances are measured in the 1280 x 720 play space.
static const char* shaderText=R"HLSL(
struct VSIn {
    float2 p:POSITION;
    float2 uv:TEXCOORD0;
    float4 color:COLOR;
    float4 shape:TEXCOORD1;
    float2 effect:TEXCOORD2;
};
struct Fragment {
    float4 pos:SV_POSITION;
    float2 uv:TEXCOORD0;
    float4 color:COLOR;
    nointerpolation float4 shape:TEXCOORD1;
    nointerpolation float2 effect:TEXCOORD2;
};
Fragment vs(VSIn v){
    Fragment o;
    o.pos=float4(v.p.x/640-1,1-v.p.y/360,0,1);
    o.uv=v.uv; o.color=v.color; o.shape=v.shape; o.effect=v.effect;
    return o;
}
Texture2D atlas:register(t0);
SamplerState linearClamp:register(s0);
float hash(float2 p){
    float3 p3=frac(p.xyx*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return frac((p3.x+p3.y)*p3.z);
}
float noise(float2 p){
    float2 f=frac(p);float2 k=f*f*(3-2*f);p=floor(p);
    return lerp(lerp(hash(p),hash(p+float2(1,0)),k.x),
                lerp(hash(p+float2(0,1)),hash(p+1),k.x),k.y);
}
float stars(float2 p,float sz,float t){
    float2 cell=floor(p/sz);
    float n=hash(cell);
    float2 dv=(frac(p/sz)-.12-.76*float2(frac(n*113),frac(n*43)))*sz;
    float q=dot(dv,dv);
    return (.58+.32*sin(t*1.9+n*187))*smoothstep(.38,1,n)*exp(-q/(.2+n*n*1.5));
}
float mountain(float x){
    return .56*noise(float2(x,1.2))+.30*noise(float2(3*x,4))+.14*noise(float2(7*x,1));
}
float3 sky(float2 p, float4 cfg) {
    float t=cfg.x;
    float2 uv=p/float2(1280,720);
    bool menu=cfg.y>.5;
    float2 q=p+cfg.zw;
    float k=uv.y+.00032*q.x;
    float2 f=q*float2(.003,.005)+float2(.014*t,.011*t);
    float fog=noise(f)*.55+noise(f*2.23)*.27+noise(f*4.31)*.13+noise(f*8.12)*.05;
    float w=abs(k-.69+(fog-.5)*.68);
    float3 c=float3(.013,.027,.078)+float3(.015,.040,.083)*fog;
    c+=float3(.07,.032,.185)*exp(-w*6)*fog*(menu?1.45:.88);
    c+=float3(.012,.12,.184)*exp(-abs(w-.12)*10)*fog*max(0,1-uv.x*1.12);
    float s=stars(q+float2(t*3,0),37,t)+.36*stars(q+float2(t*1.28,0),20,t*.7);
    c+=s*float3(.69,.79,1)*(menu?.9:.49);
    if(menu){
        float2 d=q-float2(932,301);
        float r=length(d);
        c+=float3(.40,.061,.34)*exp(-r*.005)+float3(.48,.068,.128)*exp(-abs(r-184)*.028);
        float h=saturate((d.y+175)/348);
        float m=1-smoothstep(183,184,r);
        float gap=smoothstep(.22,.98,h);
        float stripe=abs(frac((d.y+5)*.066)-.5);
        float cover=1-smoothstep(.50-.41*gap,.55-.41*gap,stripe);
        float3 sun=lerp(float3(1,.76,.40),float3(1,.20,.45),saturate(h*1.8));
        sun=lerp(sun,float3(.55,.09,.85),smoothstep(.52,1,h));
        c=lerp(c,sun,m*cover);
        c+=float3(1,.19,.13)*.11*exp(-abs(d.y-15)*.062);
        float coast=473;
        float farY=coast-(.32+abs(d.x)*.0022)*(28+150*mountain(.008*q.x+7));
        float nearY=coast-abs(d.x)*.36*mountain(.011*q.x+46);
        c=lerp(c,float3(.136,.061,.255)+float3(.34,.038,.20)*exp(-abs(d.x)*.005),smoothstep(farY-1,farY+1,q.y));
        c+=float3(.48,.08,.28)*exp(-abs(q.y-farY)*.60);
        c=lerp(c,float3(.043,.034,.126)+float3(.12,.027,.14)*exp(-abs(d.x)*.005),smoothstep(nearY-1,nearY+1,q.y));
        float dy=q.y-coast;
        if(dy>=0){
            float z=1/(dy+30);
            float water=noise(float2(q.x*.028,dy*.9+t*1.55));
            float ref=exp(-abs(d.x+water*90-45)*.007);
            c=lerp(float3(.105,.041,.216),float3(.014,.023,.081),saturate(dy/170));
            c+=float3(.84,.052,.25)*ref*(.35+.9*water*water)*exp(-dy*.013);
            float vy=abs(frac(z*1333+t*.52)-.5)/(z*z*1333);
            float vx=abs(frac(d.x*z*1.82)-.5)/(z*1.82);
            c+=float3(.27,.108,.5)*(exp(-vy*1.4)+exp(-vx*1.1))*saturate(dy*.022);
        }
        c+=float3(.75,.14,.37)*exp(-abs(dy)*.15);
        c=lerp(c,float3(.012,.024,.068)+.17*c,1-smoothstep(.17,.65,uv.x));
        c*=.84+.16*smoothstep(.0,.36,uv.y);
    } else {
        float2 gp=q+float2(0,-t*4);
        float2 grid=abs(frac(gp/64+.5)-.5)*64;
        float gridLine=1-smoothstep(.15,1.05,min(grid.x,grid.y));
        float mark=(1-smoothstep(.25,.96,min(grid.x,grid.y)))*(1-smoothstep(2,4,max(grid.x,grid.y)));
        c+=float3(.074,.26,.36)*(.112*gridLine+.34*mark);
        c+=float3(.007,.05,.07)*exp(-length(q-float2(1020,605))*.004);
    }
    float2 v=uv-.5;
    c*=1.0-.83*dot(v,v);
    c+=.008*(hash(floor(p))-.5);
    return c;
}
float4 ps(Fragment i):SV_Target{
    float2 p=i.uv;
    float4 h=i.shape;
    float k=i.effect.x;
    float a=i.color.a;
    if(k>3.5)return float4(sky(p,h),1);
    if(k>2.5) a*=atlas.Sample(linearClamp,p).r;
    else if(k>1.5) {
        float d=dot(p,p);
        a*=max(0,exp(-4.7*d)-.0091);
    } else if(k>.5) {
        float2 gap=abs(p)-h.xy+h.z;
        float d=min(max(gap.x,gap.y),0)+length(max(gap,0))-h.z;
        if(h.w>0)d=abs(d+h.w*.5)-h.w*.5;
        a*=saturate(.5-d/max(fwidth(d),.58));
    }
    return float4(i.color.rgb*a,a*(1-i.effect.y));
}
)HLSL";
