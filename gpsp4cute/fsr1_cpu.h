#ifndef FSR1_CPU_H
#define FSR1_CPU_H

#include <QImage>

// Scalar CPU implementation of the FSR 1 EASU + RCAS image pipeline.
// Output is RGB32; source images may use RGB16 or any Qt-supported format.
void fsr1CpuUpscaleReusable(const QImage &source, int outputWidth,
                            int outputHeight, float sharpness,
                            QImage &sourceBuffer, QImage &easuBuffer,
                            QImage &outputBuffer);

#endif
