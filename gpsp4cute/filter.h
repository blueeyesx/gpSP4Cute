#ifndef GPSP_FILTER_H
#define GPSP_FILTER_H
typedef struct SSurface { unsigned char *Surface; int Pitch; int Width; int Height; unsigned char *workingSurface[8]; void *userData; } SSurface;
#endif
