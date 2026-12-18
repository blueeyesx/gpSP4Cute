/*
 * Scalar CPU adaptation of AMD FidelityFX Super Resolution 1.0 EASU + RCAS.
 * Algorithm reference: FidelityFX-FSR 1.0.2, Copyright (c) 2021 AMD.
 * Distributed under the MIT license; see FSR-LICENSE.txt.
 */
#include "fsr1_cpu.h"

#include <QtGlobal>
#include <math.h>
#include <string.h>

namespace {

struct FsrColor {
    float r, g, b;
};

static inline float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }

static inline FsrColor add(FsrColor a, FsrColor b)
{
    FsrColor c = { a.r+b.r, a.g+b.g, a.b+b.b }; return c;
}
static inline FsrColor mul(FsrColor a, float s)
{
    FsrColor c = { a.r*s, a.g*s, a.b*s }; return c;
}
static inline FsrColor clampColor(FsrColor c, FsrColor lo, FsrColor hi)
{
    FsrColor o = { maxf(lo.r,minf(hi.r,c.r)),
                   maxf(lo.g,minf(hi.g,c.g)),
                   maxf(lo.b,minf(hi.b,c.b)) };
    return o;
}

static inline FsrColor sample(const QImage &img, int x, int y)
{
    x = qBound(0, x, img.width()-1);
    y = qBound(0, y, img.height()-1);
    const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
    const QRgb p = line[x];
    FsrColor c = { qRed(p) * (1.0f/255.0f),
                   qGreen(p) * (1.0f/255.0f),
                   qBlue(p) * (1.0f/255.0f) };
    return c;
}

static inline float luma2(FsrColor c)
{
    return c.b*0.5f + (c.r*0.5f + c.g);
}

static inline void easuSet(float &dx, float &dy, float &len,
                           float px, float py, int corner,
                           float a, float b, float c, float d, float e)
{
    float w = 0.0f;
    if (corner == 0) w = (1.0f-px)*(1.0f-py);
    else if (corner == 1) w = px*(1.0f-py);
    else if (corner == 2) w = (1.0f-px)*py;
    else w = px*py;

    float dc = d-c, cb = c-b;
    float lx = maxf((float)fabs(dc),(float)fabs(cb));
    lx = lx > 1.0e-6f ? 1.0f/lx : 0.0f;
    float dirx = d-b;
    dx += dirx*w;
    lx = clamp01((float)fabs(dirx)*lx);
    len += lx*lx*w;

    float ec = e-c, ca = c-a;
    float ly = maxf((float)fabs(ec),(float)fabs(ca));
    ly = ly > 1.0e-6f ? 1.0f/ly : 0.0f;
    float diry = e-a;
    dy += diry*w;
    ly = clamp01((float)fabs(diry)*ly);
    len += ly*ly*w;
}

static inline void easuTap(FsrColor &accum, float &weight,
                           float ox, float oy, float px, float py,
                           float dirx, float diry, float lenx, float leny,
                           float lob, float clip, FsrColor color)
{
    float vx = (ox-px)*dirx + (oy-py)*diry;
    float vy = (ox-px)*(-diry) + (oy-py)*dirx;
    vx *= lenx; vy *= leny;
    float d2 = minf(vx*vx + vy*vy, clip);
    float wb = (0.4f*d2 - 1.0f);
    float wa = (lob*d2 - 1.0f);
    wb = (25.0f/16.0f)*wb*wb - (25.0f/16.0f - 1.0f);
    wa *= wa;
    float w = wb*wa;
    accum = add(accum,mul(color,w));
    weight += w;
}

static FsrColor easuPixel(const QImage &src, int x, int y,
                          int outW, int outH)
{
    // Pixel-center mapping equivalent to the EASU viewport constants.
    const float sx = ((float)x + 0.5f) * (float)src.width() / (float)outW - 0.5f;
    const float sy = ((float)y + 0.5f) * (float)src.height() / (float)outH - 0.5f;
    const int ix = (int)floor(sx), iy = (int)floor(sy);
    const float px = sx-(float)ix, py = sy-(float)iy;

    // AMD's 12-tap EASU footprint:
    //       b c
    //     e f g h
    //     i j k l
    //       n o
    const FsrColor b=sample(src,ix,iy-1), c=sample(src,ix+1,iy-1);
    const FsrColor e=sample(src,ix-1,iy), f=sample(src,ix,iy);
    const FsrColor g=sample(src,ix+1,iy), h=sample(src,ix+2,iy);
    const FsrColor i=sample(src,ix-1,iy+1), j=sample(src,ix,iy+1);
    const FsrColor k=sample(src,ix+1,iy+1), l=sample(src,ix+2,iy+1);
    const FsrColor n=sample(src,ix,iy+2), o=sample(src,ix+1,iy+2);

    const float bl=luma2(b), cl=luma2(c), el=luma2(e), fl=luma2(f);
    const float gl=luma2(g), hl=luma2(h), il=luma2(i), jl=luma2(j);
    const float kl=luma2(k), ll=luma2(l), nl=luma2(n), ol=luma2(o);

    float dx=0.0f, dy=0.0f, len=0.0f;
    easuSet(dx,dy,len,px,py,0,bl,el,fl,gl,jl);
    easuSet(dx,dy,len,px,py,1,cl,fl,gl,hl,kl);
    easuSet(dx,dy,len,px,py,2,fl,il,jl,kl,nl);
    easuSet(dx,dy,len,px,py,3,gl,jl,kl,ll,ol);

    float dirR=dx*dx+dy*dy;
    if (dirR < (1.0f/32768.0f)) { dx=1.0f; dy=0.0f; }
    else { const float inv=1.0f/(float)sqrt(dirR); dx*=inv; dy*=inv; }

    len *= 0.5f;
    len *= len;
    const float maxDir=maxf((float)fabs(dx),(float)fabs(dy));
    const float stretch=(dx*dx+dy*dy)/(maxDir > 1.0e-6f ? maxDir : 1.0f);
    const float lenx=1.0f+(stretch-1.0f)*len;
    const float leny=1.0f-0.5f*len;
    const float lob=0.5f+((0.25f-0.04f)-0.5f)*len;
    const float clip=1.0f/lob;

    FsrColor lo=clampColor(f,f,f), hi=lo;
    const FsrColor nearest[4]={f,g,j,k};
    for(int q=1;q<4;++q) {
        lo.r=minf(lo.r,nearest[q].r); lo.g=minf(lo.g,nearest[q].g); lo.b=minf(lo.b,nearest[q].b);
        hi.r=maxf(hi.r,nearest[q].r); hi.g=maxf(hi.g,nearest[q].g); hi.b=maxf(hi.b,nearest[q].b);
    }

    FsrColor accum={0.0f,0.0f,0.0f}; float total=0.0f;
    easuTap(accum,total,0.0f,-1.0f,px,py,dx,dy,lenx,leny,lob,clip,b);
    easuTap(accum,total,1.0f,-1.0f,px,py,dx,dy,lenx,leny,lob,clip,c);
    easuTap(accum,total,-1.0f,1.0f,px,py,dx,dy,lenx,leny,lob,clip,i);
    easuTap(accum,total,0.0f,1.0f,px,py,dx,dy,lenx,leny,lob,clip,j);
    easuTap(accum,total,0.0f,0.0f,px,py,dx,dy,lenx,leny,lob,clip,f);
    easuTap(accum,total,-1.0f,0.0f,px,py,dx,dy,lenx,leny,lob,clip,e);
    easuTap(accum,total,1.0f,1.0f,px,py,dx,dy,lenx,leny,lob,clip,k);
    easuTap(accum,total,2.0f,1.0f,px,py,dx,dy,lenx,leny,lob,clip,l);
    easuTap(accum,total,2.0f,0.0f,px,py,dx,dy,lenx,leny,lob,clip,h);
    easuTap(accum,total,1.0f,0.0f,px,py,dx,dy,lenx,leny,lob,clip,g);
    easuTap(accum,total,1.0f,2.0f,px,py,dx,dy,lenx,leny,lob,clip,o);
    easuTap(accum,total,0.0f,2.0f,px,py,dx,dy,lenx,leny,lob,clip,n);

    if ((float)fabs(total) < 1.0e-6f) return f;
    return clampColor(mul(accum,1.0f/total),lo,hi);
}

static inline float rcasChannel(float center, float north, float west,
                                float east, float south, float sharpness)
{
    const float mn=minf(minf(north,west),minf(east,south));
    const float mx=maxf(maxf(north,west),maxf(east,south));
    const float hitMin=minf(mn,center)/(4.0f*mx+1.0e-6f);
    const float hitMax=(1.0f-maxf(mx,center))/(4.0f*mn-4.0f-1.0e-6f);
    float lobe=maxf(-hitMin,hitMax);
    lobe=maxf(-0.1875f,minf(lobe,0.0f))*sharpness;
    return clamp01((lobe*(north+west+east+south)+center)/(4.0f*lobe+1.0f));
}

static void rcas(const QImage &input, QImage &output, float sharpness)
{
    if(output.width()!=input.width() || output.height()!=input.height() ||
       output.format()!=QImage::Format_RGB32)
        output=QImage(input.width(),input.height(),QImage::Format_RGB32);
    if(output.isNull()) return;
    for(int y=0;y<input.height();++y) {
        QRgb *dst=reinterpret_cast<QRgb *>(output.scanLine(y));
        for(int x=0;x<input.width();++x) {
            const FsrColor b=sample(input,x,y-1), d=sample(input,x-1,y);
            const FsrColor e=sample(input,x,y), f=sample(input,x+1,y);
            const FsrColor h=sample(input,x,y+1);
            const float r=rcasChannel(e.r,b.r,d.r,f.r,h.r,sharpness);
            const float g=rcasChannel(e.g,b.g,d.g,f.g,h.g,sharpness);
            const float bl=rcasChannel(e.b,b.b,d.b,f.b,h.b,sharpness);
            dst[x]=qRgb((int)(r*255.0f+0.5f),(int)(g*255.0f+0.5f),
                        (int)(bl*255.0f+0.5f));
        }
    }
}

} // namespace

void fsr1CpuUpscaleReusable(const QImage &input, int outputWidth,
                            int outputHeight, float sharpness,
                            QImage &sourceBuffer, QImage &easuBuffer,
                            QImage &outputBuffer)
{
    if(input.isNull() || outputWidth<1 || outputHeight<1 ||
       outputWidth>input.width()*4 || outputHeight>input.height()*4) {
        outputBuffer=QImage();
        return;
    }

    if(sourceBuffer.width()!=input.width() ||
       sourceBuffer.height()!=input.height() ||
       sourceBuffer.format()!=QImage::Format_RGB32)
        sourceBuffer=QImage(input.width(),input.height(),QImage::Format_RGB32);
    if(sourceBuffer.isNull()) { outputBuffer=QImage(); return; }

    // The emulator framebuffer is RGB565; expand directly to the persistent
    // RGB32 input buffer to avoid a temporary QImage conversion each frame.
    if(input.format()==QImage::Format_RGB16) {
        for(int y=0;y<input.height();++y) {
            const quint16 *srcLine=reinterpret_cast<const quint16 *>(input.constScanLine(y));
            QRgb *dstLine=reinterpret_cast<QRgb *>(sourceBuffer.scanLine(y));
            for(int x=0;x<input.width();++x) {
                const quint16 p=srcLine[x];
                const int r=(p>>11)&31, g=(p>>5)&63, b=p&31;
                dstLine[x]=qRgb((r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2));
            }
        }
    } else {
        const QImage converted=input.convertToFormat(QImage::Format_RGB32);
        if(converted.isNull()) { outputBuffer=QImage(); return; }
        for(int y=0;y<input.height();++y)
            memcpy(sourceBuffer.scanLine(y),converted.constScanLine(y),
                   input.width()*4);
    }

    if(easuBuffer.width()!=outputWidth || easuBuffer.height()!=outputHeight ||
       easuBuffer.format()!=QImage::Format_RGB32)
        easuBuffer=QImage(outputWidth,outputHeight,QImage::Format_RGB32);
    if(easuBuffer.isNull()) { outputBuffer=QImage(); return; }

    for(int y=0;y<outputHeight;++y) {
        QRgb *line=reinterpret_cast<QRgb *>(easuBuffer.scanLine(y));
        for(int x=0;x<outputWidth;++x) {
            const FsrColor c=easuPixel(sourceBuffer,x,y,outputWidth,outputHeight);
            line[x]=qRgb((int)(clamp01(c.r)*255.0f+0.5f),
                         (int)(clamp01(c.g)*255.0f+0.5f),
                         (int)(clamp01(c.b)*255.0f+0.5f));
        }
    }

    // RCAS sharpness is expressed in stops in the official FSR interface.
    if(sharpness<0.0f) sharpness=0.0f;
    if(sharpness>2.0f) sharpness=2.0f;
    const float linearSharpness=(float)pow(2.0,-sharpness);
    rcas(easuBuffer,outputBuffer,linearSharpness);
}
