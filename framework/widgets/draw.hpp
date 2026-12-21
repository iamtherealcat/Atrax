#pragma once
#include "imgui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>
#include <cstdio>
#include "../data/oni.hpp"

namespace studio {
using V=ImVec2;
using C=ImU32;
using Fonts=std::array<ImFont*,5>;
constexpr C rgb(unsigned hex){return IM_COL32(hex>>16,(hex>>8)&255,hex&255,255);}
constexpr C white=0xffffffff,black=0xff000000,muted=rgb(0x83838d);
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline C fade(C c,float a){return (c&0xffffff)|(C((c>>24)*sat(a)+.5f)<<24);}
inline C mix(C a,C b,float u){
    u=sat(u);
    auto ch=[&](int n){return int(((a>>n)&255)*(1-u)+((b>>n)&255)*u+.5f);};
    return IM_COL32(ch(0),ch(8),ch(16),ch(24));
}
inline float chase(float& f,float goal,float rate=17){
    f+=(goal-f)*(1-expf(-std::min(.12f,ImGui::GetIO().DeltaTime)*rate));
    if(fabsf(f-goal)<.00025f)f=goal;
    return f;
}
inline std::string number(float v,int dec=0){char buf[32];snprintf(buf,sizeof buf,"%.*f",dec,v);return buf;}
struct Surface{
    Fonts fonts;
    ImDrawList* dl=nullptr;
    ImTextureID images[12]{};
    bool close=false,drag=false,mini=false,allow=true;
    int actions=0;
    float now=0;
    float anim[1024]{};
    explicit Surface(Fonts f):fonts(f){}
    bool hot(float x,float y,float w,float h){
        auto m=ImGui::GetMousePos();
        return allow&&m.x>=x&&m.x<x+w&&m.y>=y&&m.y<y+h&&m.y>=dl->GetClipRectMin().y&&m.y<dl->GetClipRectMax().y&&m.x>=dl->GetClipRectMin().x&&m.x<dl->GetClipRectMax().x;
    }
    bool click(float x,float y,float w,float h){
        if(!hot(x,y,w,h))return false;
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if(!ImGui::IsMouseClicked(0))return false;
        ++actions;return true;
    }
    float hover(int i,float x,float y,float w,float h){return chase(anim[i],hot(x,y,w,h)?1.f:0.f,18);}
    void clip(float x,float y,float w,float h){dl->PushClipRect({x,y},{x+w,y+h},true);}
    void pop(){dl->PopClipRect();}
    void box(float x,float y,float w,float h,C c,float r=0){if(w>0&&h>0)dl->AddRectFilled({x,y},{x+w,y+h},c,r);}
    void edge(float x,float y,float w,float h,C c,float r=0,float thick=1){dl->AddRect({x,y},{x+w,y+h},c,r,0,thick);}
    void line(float x,float y,float u,float v,C c,float thick=1){dl->AddLine({x,y},{u,v},c,thick);}
    void dot(float x,float y,float r,C c){if(r>0)dl->AddCircleFilled({x,y},r,c,32);}
    void glow(float x,float y,float r,C c,float amount=.3f){
        // Interpolate alpha between concentric rings on the GPU.
        constexpr int rays=40,bands=8;
        dl->PrimReserve(bands*rays*6,(bands+1)*rays);
        unsigned base=dl->_VtxCurrentIdx;V uv=ImGui::GetFontTexUvWhitePixel();
        for(int j=0;j<=bands;j++){
            float u=float(j)/bands;C tint=fade(c,amount*(1-smooth(u)));
            for(int i=0;i<rays;i++){
                float a=i*6.2831853f/rays;
                dl->PrimWriteVtx({x+cosf(a)*r*u,y+sinf(a)*r*u},uv,tint);
                if(!j)continue;
                int v=base+(j-1)*rays+i,w=base+(j-1)*rays+(i+1)%rays;
                for(int index:{v,w,w+rays,v,w+rays,v+rays})dl->PrimWriteIdx((ImDrawIdx)index);
            }
        }
    }
    void halo(float x,float y,float w,float h,float r,C c,float power=.18f,float radius=14){
        for(int j=12;j>0;--j){float k=j*radius/12;box(x-k,y-k,w+2*k,h+2*k,fade(c,power*(13-j)/78.f),r+k);}
    }
    void grad(float x,float y,float w,float h,C a,C b,bool vertical=false,float r=0){
        if(w<=0||h<=0)return;
        int n=dl->VtxBuffer.Size;box(x,y,w,h,white,r);
        for(;n<dl->VtxBuffer.Size;n++){
            auto& v=dl->VtxBuffer[n];
            v.col=fade(mix(a,b,vertical?(v.pos.y-y)/h:(v.pos.x-x)/w),(v.col>>24)/255.f);
        }
    }
    void tint(int first,float opacity,float dx=0,float dy=0){
        for(int i=first;i<dl->VtxBuffer.Size;i++){
            auto& v=dl->VtxBuffer[i];v.col=fade(v.col,opacity);v.pos.x+=dx;v.pos.y+=dy;
        }
    }
    void txt(float x,float y,std::string_view s,float size=15,C col=white,int face=0,float align=0){
        if(s.empty())return; if(face==0||face==1){float adjusted=size*1.2f;y+=(size-adjusted)*.5f;size=adjusted;}
        auto font=fonts[face];auto end=s.data()+s.size();
        if(align)x-=align*font->CalcTextSizeA(size,9999,0,s.data(),end).x;
        dl->AddText(font,size,{roundf(x),roundf(y)},col,s.data(),end);
    }
    void mid(float x,float y,std::string_view s,float size=15,C col=white,int face=0){txt(x,y-size*.5f,s,size,col,face,.5f);}
    void icon(float x,float y,int code,float size,C col=white,bool brands=false){
        char b[4]={char(224|(code>>12)),char(128|((code>>6)&63)),char(128|(code&63)),0};
        mid(x,y,b,size,col,brands?4:3);
    }
    void art(int i,float x,float y,float w,float h,float radius=0,C c=white,V from={0,0},V to={1,1}){
        if(images[i])dl->AddImageRounded(images[i],{x,y},{x+w,y+h},from,to,c,radius);
    }
    void avatar(float x,float y,float size){oni_profile::draw(dl,{x,y},size,white);}
    void arc(float x,float y,float r,float a,float b,C c,float th=2){
        if(b>a){dl->PathArcTo({x,y},r,a,b,48);dl->PathStroke(c,0,th);}
    }
    void tick(float x,float y,C c,float s=1){
        line(x-4*s,y,x-s,y+3*s,c,1.5f*s);line(x-s,y+3*s,x+4*s,y-3*s,c,1.5f*s);
    }
    void controls(float x,float y,float gap=31,float sz=5){
        C c=mix(fade(white,.38f),white,hover(501,x-13,y-12,26,24));
        line(x-sz,y-sz,x+sz,y+sz,c,1.55f);line(x+sz,y-sz,x-sz,y+sz,c,1.55f);
        if(click(x-13,y-12,26,24))close=true;
        if(gap>0){
            c=mix(fade(white,.35f),white,hover(502,x-gap-13,y-12,26,24));
            line(x-gap-sz,y,x-gap+sz,y,c,1.5f);
            if(click(x-gap-13,y-12,26,24))mini=true;
        }
    }
    bool button(int id,float x,float y,float w,float h,std::string_view s,C base,C over,float r,float size=16,C ink=white,int face=1){
        float t=hover(id,x,y,w,h);
        box(x,y,w,h,mix(base,over,t),r);mid(x+w/2,y+h/2+(t>.3f&&ImGui::IsMouseDown(0)?1:0),s,size,ink,face);
        return click(x,y,w,h);
    }
    bool input(int id,float x,float y,float w,float h,char (&buf)[64],const char* hint,float size,C hintColor,C accent,bool secret=false){
        ImGui::PushID(id);ImGui::SetCursorScreenPos({x,y});ImGui::SetNextItemWidth(w);
        ImGui::PushFont(fonts[0]);
        ImGui::SetWindowFontScale(size/fonts[0]->FontSize);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{1.f,std::max(0.f,(h-size)/2)});
        ImGui::PushStyleColor(ImGuiCol_FrameBg,0u);ImGui::PushStyleColor(ImGuiCol_Text,white);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled,hintColor);ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,fade(accent,.38f));
        if(!allow)ImGui::BeginDisabled();
        bool go=ImGui::InputTextWithHint("##input",hint,buf,sizeof buf,ImGuiInputTextFlags_EnterReturnsTrue|(secret?ImGuiInputTextFlags_Password:0));
        if(!allow)ImGui::EndDisabled();
        chase(anim[id],ImGui::IsItemActive()?1.f:ImGui::IsItemHovered()?.38f:0.f,18);
        ImGui::PopStyleColor(4);ImGui::PopStyleVar();ImGui::SetWindowFontScale(1);ImGui::PopFont();ImGui::PopID();
        return go;
    }
};
}
