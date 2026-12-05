
#ifndef LUMINANCE_HISTOGRAM_GLSL
#define LUMINANCE_HISTOGRAM_GLSL

const uint  kHistogramBins = 256u;

uint lumToBin(float lum, float minLog2, float maxLog2) {
    if (lum < exp2(minLog2)) return 0u;                      
    float t = (log2(lum) - minLog2) / (maxLog2 - minLog2);
    return uint(clamp(t, 0.0, 1.0) * 254.0 + 1.0);
}

float binToLog2(uint bin, float minLog2, float maxLog2) {  
    return minLog2 + (float(bin) - 1.0) / 254.0 * (maxLog2 - minLog2);
}

#endif