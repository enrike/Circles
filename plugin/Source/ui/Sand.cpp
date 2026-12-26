// Clinamen — sand on the plate. SPDX-License-Identifier: GPL-3.0-or-later
#include "Sand.h"

namespace clinamen
{
using namespace juce;

static constexpr uint32 COLOURS[] = { 0xdc2626, 0xea580c, 0xd97706, 0x65a30d, 0x059669, 0x0891b2, 0x2563eb, 0x7c3aed };
static constexpr uint8 ALPHA = 70;                             // faint: it is the background

bool Sand::hear (const std::array<float, PLATE_MODES>& level, double dt)
{
    // sand jumps with the acceleration: the high modes draw more than they sound
    std::array<double, PLATE_MODES> w {};
    double sum = 0;
    for (size_t j = 0; j < w.size(); ++j)
    {
        const double a = level[j] * plateModes()[j].pitch;
        sum += w[j] = a * a;
    }
    if (sum < 1e-9) return false;
    const auto k = (float) (1 - std::pow (0.92, dt * 60));     // ~200 ms
    for (size_t j = 0; j < w.size(); ++j) energy[j] += ((float) (w[j] / sum) - energy[j]) * k;
    return changed = true;
}

void Sand::prepare()
{
    shape.resize ((size_t) (N * PLATE_MODES));
    field.resize ((size_t) N);
    tone.resize ((size_t) N);
    std::vector<double> pitch ((size_t) N);                    // the mean pitch of what each place wakes
    for (int i = 0; i < N; ++i)
    {
        const auto at = plateShapes ((i % W + 0.5) / W, (i / W + 0.5) / H);
        double sum = 0, p = 0;
        for (size_t j = 0; j < at.size(); ++j)
        {
            const double v = at[j] * at[j];
            shape[j * (size_t) N + (size_t) i] = (float) v;
            sum += v;
            p += v * std::log2 (plateModes()[j].pitch);
        }
        pitch[(size_t) i] = p / sum;
    }
    std::vector<int> order ((size_t) N);
    for (int i = 0; i < N; ++i) order[(size_t) i] = i;
    std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { return pitch[(size_t) a] < pitch[(size_t) b]; });
    for (int k = 0; k < N; ++k) tone[(size_t) order[(size_t) k]] = (uint8_t) (k * (int) std::size (COLOURS) / N);      // every colour, the same area
}

const Image& Sand::over (const Image& back, const Image& front, int size)
{
    if (shape.empty()) prepare();
    const int width = back.getWidth(), height = back.getHeight(), w = (width + size - 1) / size, h = (height + size - 1) / size;
    if (picture.getWidth() != width || picture.getHeight() != height) { picture = Image (Image::RGB, width, height, false); changed = true; }
    if (columns != w || rows != h)
    {
        columns = w;
        rows = h;
        changed = true;
        juce::Random random (1);                               // the grains stay where they are: only the figure moves over them
        grain.resize ((size_t) (w * h));
        cell.resize ((size_t) (w * h));
        for (auto& v : grain) v = random.nextFloat();
        for (int y = 0, i = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                cell[(size_t) i++] = (uint16_t) ((2 * y + 1) * H / (2 * h) * W + (2 * x + 1) * W / (2 * w));
    }
    if (! changed && back == shownBack) return picture;
    changed = false;
    shownBack = back;

    std::fill (field.begin(), field.end(), 0.0f);
    for (size_t j = 0; j < energy.size(); ++j)
        if (energy[j] > 0.004f)
            FloatVectorOperations::addWithMultiply (field.data(), shape.data() + j * (size_t) N, energy[j], N);
    double mean = 0;
    for (const float v : field) mean += v / N;
    const float k = mean > 0 ? (float) (1 / (0.13 * mean)) : 0.0f;
    for (auto& v : field) v = k > 0 ? 0.42f * std::exp (-v * k) : 0.0f;

    const Image::BitmapData from (back, Image::BitmapData::readOnly);
    Image::BitmapData to (picture, Image::BitmapData::writeOnly);
    std::optional<Image::BitmapData> cover;
    if (front.isValid()) cover.emplace (front, Image::BitmapData::readOnly);
    const auto lineSize = (size_t) (width * to.pixelStride);
    jassert (from.pixelStride == to.pixelStride);
    PixelARGB colours[std::size (COLOURS)];
    for (size_t c = 0; c < std::size (COLOURS); ++c) colours[c] = Colour ((COLOURS[c] & 0xffffff) | ((uint32) ALPHA << 24)).getPixelARGB();
    for (int y = 0; y < height; ++y) std::memcpy (to.getLinePointer (y), from.getLinePointer (y), lineSize);
    for (int y = 0, i = 0; y < h; ++y)
        for (int x = 0; x < w; ++x, ++i)
        {
            const size_t c = cell[(size_t) i];
            if (grain[(size_t) i] >= field[c]) continue;       // one grain or none
            const auto colour = colours[tone[c]];
            for (int py = y * size; py < std::min (height, (y + 1) * size); ++py)
                for (int px = x * size; px < std::min (width, (x + 1) * size); ++px)
                {
                    const uint32 hidden = cover ? reinterpret_cast<const PixelARGB*> (cover->getPixelPointer (px, py))->getAlpha() : 0;
                    reinterpret_cast<PixelRGB*> (to.getPixelPointer (px, py))->blend (colour, 256 - hidden);
                }
        }
    return picture;
}

} // namespace clinamen
