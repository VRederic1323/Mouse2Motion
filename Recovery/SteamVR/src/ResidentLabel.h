#pragma once
#include "Ray.h"
#include <windows.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cwctype>
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"user32.lib")
namespace resident {
struct Style {
    int percent=60;
    unsigned rgb=0xffffff;
    bool shadow=true;
    bool operator==(const Style&) const=default;
};
struct Options {
    bool name=true,activity=true,workplace=true,status=true;
    Style style{};
    bool operator==(const Options&) const=default;
};
inline Options settings{};
struct Content {
    std::wstring name;
    std::vector<std::wstring> lines;
    Style style{};
    bool operator==(const Content&) const=default;
    bool empty()const{return name.empty() && lines.empty();}
};
struct Pixels {int width{},height{};std::vector<unsigned char> data;};
inline std::vector<std::wstring> plain(const std::wstring& text){
    std::vector<std::wstring> lines;
    std::wstring line;
    auto flush=[&](){
        const auto first=line.find_first_not_of(L" \t");
        if(first!=std::wstring::npos)lines.push_back(line.substr(first,line.find_last_not_of(L" \t")-first+1));
        line.clear();
    };
    for(size_t i=0;i<text.size();++i){
        if(text[i]==L'<'){
            auto end=text.find(L'>',i);
            if(end!=std::wstring::npos && end-i<256){
                if(text.compare(i,3,L"<br")==0)flush();
                i=end;continue;
            }
        }
        if(text[i]==L'\n' || text[i]==L'\r')flush();
        else if(text[i]>=32)line+=text[i];
    }
    flush();return lines;
}
// Never translate a key ourselves. Only keep strings present in the bound original.
inline Content compose(const std::wstring& name,const std::wstring& original,const std::wstring& task,
                       const std::wstring& work,const std::vector<std::wstring>& states,const Options& opt){
    Content out{opt.name?name:L"",{},opt.style};
    const auto lines=plain(original);
    if(name.empty() || lines.empty() || lines.front()!=name)return out;
    for(size_t i=1;i<lines.size() && out.lines.size()<10;++i){
        const auto& line=lines[i];
        if(line==name)continue;
        const bool activity=line==task,workplace=line==work;
        bool status=std::find(states.begin(),states.end(),line)!=states.end();
        if((activity && !opt.activity) || (workplace && !opt.workplace) || (status && !opt.status))continue;
        if(!activity && !workplace && !status && !(opt.activity && opt.workplace && opt.status))continue;
        out.lines.push_back(line);
    }
    return out;
}
inline bool raster(const Content& content,Pixels& result){
    if(content.empty() || content.name.size()>127 || content.lines.size()>10)return false;
    int px=std::clamp(content.style.percent,30,150)*50/100;
    auto dc=CreateCompatibleDC(nullptr);
    if(!dc)return false;
    auto font=[](int size,int weight){
        return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    };
    auto title=font(px,FW_SEMIBOLD),body=font(px*9/10,FW_NORMAL);
    auto old=title?SelectObject(dc,title):nullptr;
    int width=0,height=0;
    auto layout=[&](bool draw){
        int y=2;
        auto line=[&](const std::wstring& text,HFONT face){
            if(text.empty())return true;
            if(text.size()>512 || !SelectObject(dc,face))return false;
            SIZE size{};
            if(!GetTextExtentPoint32W(dc,text.c_str(),int(text.size()),&size))return false;
            if(draw){
                RECT box{2,y,width-2,y+size.cy};
                if(!DrawTextW(dc,text.c_str(),int(text.size()),&box,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX))return false;
            }else width=(std::max)(width,int(size.cx)+8);
            y+=size.cy;
            return true;
        };
        if(!line(content.name,title))return false;
        for(auto& text:content.lines)if(!line(text,body))return false;
        height=y+3;
        return true;
    };
    HBITMAP image{};HGDIOBJ previous{};
    bool ok=false;
    if(old && body && layout(false) && height<=1200 && width>0){
        width=(std::min)(width,1536);
        BITMAPINFO info{};auto& h=info.bmiHeader;
        h.biSize=sizeof h;h.biWidth=width;h.biHeight=-height;
        h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
        void* bits{};
        image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(image && bits && (previous=SelectObject(dc,image))){
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
            if(PatBlt(dc,0,0,width,height,BLACKNESS) && layout(true) && GdiFlush()){
                result.data.resize(size_t(width)*height*4);
                result.width=width;result.height=height;
                auto mask=static_cast<unsigned char*>(bits);
                for(int y=0;y<height;y++)for(int x=0;x<width;x++){
                    int i=(y*width+x)*4;
                    unsigned ink=mask[i],shadow=content.style.shadow && x && y?mask[i-4*(width+1)]*2/3:0;
                    unsigned alpha=ink+shadow*(255-ink)/255;
                    for(int j=0;j<3;j++)result.data[i+j]=alpha?((content.style.rgb>>(16-8*j))&255)*ink/alpha:0;
                    result.data[i+3]=static_cast<unsigned char>(alpha);
                }
                ok=true;
            }
        }
    }
    if(previous)SelectObject(dc,previous);
    if(old)SelectObject(dc,old);
    DeleteDC(dc);
    if(image)DeleteObject(image);
    if(title)DeleteObject(title);
    if(body)DeleteObject(body);
    return ok;
}
using Point=std::array<double,3>;
using Basis=ray::Basis;
// Inverse of the current ray transform, using its measured controller origin in both spaces.
inline bool relative(Point& local,const Point& actor,const Point& hand,const Basis& axes,double scale,double lift){
    return ray::toLocal(local,actor,hand,axes,scale,lift);
}
}
