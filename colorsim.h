#include "colorsim.h"
#include <cmath>
#include <algorithm>

static const double RGB2LMS[3][3] = {
    {0.1992, 0.4112, 0.0742},
    {0.0353, 0.2226, 0.0574},
    {0.0185, 0.1231, 1.3550}
};

static const double LMS2RGB[3][3] = {
    { 7.4645, -3.3908, -0.2641},
    {-2.1880,  3.3391,  0.1112},
    { 0.1130, -0.2839,  0.7337}
};

static inline double gammaDecode(double c) { return std::pow(c, 2.2); }
static inline double gammaEncode(double c) { return std::pow(c, 1.0 / 2.2); }

void simulatePixel(double& r, double& g, double& b, VisionType type) {
    if (type == VisionType::Normal) return;

    r = gammaDecode(r);
    g = gammaDecode(g);
    b = gammaDecode(b);

    double L = RGB2LMS[0][0]*r + RGB2LMS[0][1]*g + RGB2LMS[0][2]*b;
    double M = RGB2LMS[1][0]*r + RGB2LMS[1][1]*g + RGB2LMS[1][2]*b;
    double S = RGB2LMS[2][0]*r + RGB2LMS[2][1]*g + RGB2LMS[2][2]*b;

    switch (type) {
        case VisionType::Protanopia:
            L = 0.0;
            break;
        case VisionType::Deuteranopia:
            M = 0.0;
            break;
        case VisionType::Tritanopia:
            S = 0.0;
            break;
        default: break;
    }

    r = LMS2RGB[0][0]*L + LMS2RGB[0][1]*M + LMS2RGB[0][2]*S;
    g = LMS2RGB[1][0]*L + LMS2RGB[1][1]*M + LMS2RGB[1][2]*S;
    b = LMS2RGB[2][0]*L + LMS2RGB[2][1]*M + LMS2RGB[2][2]*S;

    r = gammaEncode(std::clamp(r, 0.0, 1.0));
    g = gammaEncode(std::clamp(g, 0.0, 1.0));
    b = gammaEncode(std::clamp(b, 0.0, 1.0));
}

void simulateColorBlindness(uint8_t* rgb, int width, int height, VisionType type) {
    if (!rgb || width <= 0 || height <= 0 || type == VisionType::Normal) return;

    const int totalPixels = width * height;
    for (int i = 0; i < totalPixels; ++i) {
        double r = rgb[i*3 + 0] / 255.0;
        double g = rgb[i*3 + 1] / 255.0;
        double b = rgb[i*3 + 2] / 255.0;

        simulatePixel(r, g, b, type);

        rgb[i*3 + 0] = static_cast<uint8_t>(std::round(r * 255.0));
        rgb[i*3 + 1] = static_cast<uint8_t>(std::round(g * 255.0));
        rgb[i*3 + 2] = static_cast<uint8_t>(std::round(b * 255.0));
    }
}