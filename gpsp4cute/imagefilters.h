#ifndef IMAGEFILTERS_H
#define IMAGEFILTERS_H
#include <QImage>
QImage scale3xPixelArt(const QImage &source);
QImage hq2xOriginal(const QImage &source);
QImage xbrzPixelArt(const QImage &source, int factor);
void xbrzPixelArtReusable(const QImage &source, int factor,
                          QImage &sourceBuffer, QImage &outputBuffer);
QImage super2xSaI(const QImage &source);
#endif
