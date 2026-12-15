#include "imagefilters.h"
#include "filter.h"
#include "types.h"
#include "xbrz.h"

extern void hq2x32(const u8 *, const u32, const u8 *, const u32, const int, const int);
extern int Init_2xSaI(u32, u32);
extern void Super2xSaI32(u8 *, u32, u8 *, u8 *, u32, int, int);
extern void Render2xBRZ(SSurface, SSurface);
extern void Render3xBRZ(SSurface, SSurface);

static QImage rgb32Source(const QImage &source)
{
    return source.isNull() ? QImage() : source.convertToFormat(QImage::Format_RGB32);
}

QImage scale3xPixelArt(const QImage &input)
{
    const QImage source = rgb32Source(input);
    if (source.isNull()) return QImage();
    const int w = source.width(), h = source.height();
    QImage output(w * 3, h * 3, QImage::Format_RGB32);
    if (output.isNull()) return QImage();
    for (int y = 0; y < h; ++y) {
        const quint32 *r0 = reinterpret_cast<const quint32 *>(source.constScanLine(y > 0 ? y - 1 : y));
        const quint32 *r1 = reinterpret_cast<const quint32 *>(source.constScanLine(y));
        const quint32 *r2 = reinterpret_cast<const quint32 *>(source.constScanLine(y + 1 < h ? y + 1 : y));
        quint32 *o0 = reinterpret_cast<quint32 *>(output.scanLine(y * 3));
        quint32 *o1 = reinterpret_cast<quint32 *>(output.scanLine(y * 3 + 1));
        quint32 *o2 = reinterpret_cast<quint32 *>(output.scanLine(y * 3 + 2));
        for (int x = 0; x < w; ++x) {
            const quint32 A=r0[x>0?x-1:x], B=r0[x], C=r0[x+1<w?x+1:x];
            const quint32 D=r1[x>0?x-1:x], E=r1[x], F=r1[x+1<w?x+1:x];
            const quint32 G=r2[x>0?x-1:x], H=r2[x], I=r2[x+1<w?x+1:x];
            quint32 p[9]={E,E,E,E,E,E,E,E,E};
            if (B != H && D != F) {
                p[0]=(D==B)?D:E;
                p[1]=((D==B && E!=C)||(B==F && E!=A))?B:E;
                p[2]=(B==F)?F:E;
                p[3]=((D==B && E!=G)||(D==H && E!=A))?D:E;
                p[5]=((B==F && E!=I)||(H==F && E!=C))?F:E;
                p[6]=(D==H)?D:E;
                p[7]=((D==H && E!=I)||(H==F && E!=G))?H:E;
                p[8]=(H==F)?F:E;
            }
            quint32 *rows[3]={o0,o1,o2};
            for(int yy=0;yy<3;++yy) for(int xx=0;xx<3;++xx) rows[yy][x*3+xx]=p[yy*3+xx];
        }
    }
    return output;
}

QImage hq2xOriginal(const QImage &input)
{
    const QImage source=rgb32Source(input);
    if(source.isNull() || source.width()<2 || source.height()<2) return QImage();
    const int w=source.width(), h=source.height();
    QImage output(w*2,h*2,QImage::Format_RGB32);
    if(output.isNull()) return QImage();
    hq2x32(reinterpret_cast<const u8 *>(source.constBits()),(u32)w,
           reinterpret_cast<const u8 *>(output.bits()),(u32)(w*4),w,h);
    return output;
}

QImage xbrzPixelArt(const QImage &input, int factor)
{
    const QImage source=rgb32Source(input);
    if(source.isNull() || (factor!=2 && factor!=3)) return QImage();
    const int w=source.width(), h=source.height();
    QImage output(w*factor,h*factor,QImage::Format_RGB32);
    if(output.isNull()) return QImage();
    SSurface src; src.Surface=const_cast<unsigned char *>(source.constBits()); src.Pitch=w*4; src.Width=w; src.Height=h;
    SSurface dst; dst.Surface=output.bits(); dst.Pitch=w*factor*4; dst.Width=w*factor; dst.Height=h*factor;
    if(factor==2) Render2xBRZ(src,dst); else Render3xBRZ(src,dst);
    return output;
}

QImage super2xSaI(const QImage &input)
{
    const QImage source=rgb32Source(input);
    if(source.isNull()) return QImage();
    const int w=source.width(), h=source.height();
    QImage output(w*2,h*2,QImage::Format_RGB32);
    if(output.isNull() || !Init_2xSaI(0,32)) return QImage();

    // Super 2xSaI samples one pixel above/left and up to two pixels
    // below/right. Build a replicated border so those reads stay in-bounds
    // even at the outermost source pixels.
    QImage padded(w+3,h+3,QImage::Format_RGB32);
    if(padded.isNull()) return QImage();
    for(int y=0;y<h+3;++y) {
        const int sy=qBound(0,y-1,h-1);
        const quint32 *srcLine=reinterpret_cast<const quint32 *>(source.constScanLine(sy));
        quint32 *padLine=reinterpret_cast<quint32 *>(padded.scanLine(y));
        for(int x=0;x<w+3;++x) {
            const int sx=qBound(0,x-1,w-1);
            padLine[x]=srcLine[sx];
        }
    }
    u8 *src=padded.bits()+padded.bytesPerLine()+sizeof(quint32);
    Super2xSaI32(src,(u32)padded.bytesPerLine(),src,
                 output.bits(),(u32)(w*8),w,h);
    return output;
}
