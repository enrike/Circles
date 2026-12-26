// Clinamen — the field as a plate. SPDX-License-Identifier: GPL-3.0-or-later
// JavaScript counts in double, except what it keeps in a Float32Array: here, double and float in the same places.
#include "Plate.h"

namespace clinamen
{

static constexpr double PI = 3.14159265358979323846;
static constexpr double LEVEL = 1.4;                        // the plate as loud as the sound without it, before the gain that keeps the volume
static constexpr double RUB = 0.1;                          // the rub against the sound of the pad: more, and the note (and the Grid) is lost in noise
static constexpr double EVEN_HELD = 0.15, EVEN_STRUCK = 0.35, EVEN_UP = 0.06;      // seconds over which the two volumes are compared (a held note that meets a resonance: sooner)
static constexpr double EVEN_MAX = 4.0;                     // at most +12 dB
static constexpr double EAR_LEVEL = 0.6;                    // mean weight of a mode in what a circle hears
static constexpr double TINY = 1e-20;
static bool same (double a, double b) { return ! (a < b || a > b); }

Plate::Plate()
{
    plateModes();
    for (int k = 0; k < PADS; ++k) own[(size_t) k].seed = 0x2545f491u + (uint32_t) k * 7919u;
}

void Plate::prepare (double sampleRate) noexcept
{
    sr = sampleRate;
    clear();
    size = ring = damp = -1;
    from = mix = 0;
}

void Plate::Own::stop() noexcept
{
    rings = false;
    squareX = circleX = -1;
    a.fill (0);
    b.fill (0);
}

void Plate::clear() noexcept
{
    for (auto& o : own)
    {
        o.stop();
        o.gain = 1;
        o.dry = o.wet = o.power = o.envelope = o.rough = 0;
    }
    level.fill (0);
    alive = false;
}

/** Size mixes two plates, a small one (the odd modes) and a large one (the even ones), and never retunes them: the resonances are narrow, and
    moving them half a semitone took the notes in and out of them, far more than any other control does. */
void Plate::begin (const Settings& s) noexcept
{
    from = mix;
    mix = std::abs (s.amount - mix) < 1e-3 ? s.amount : mix + (s.amount - mix) * (1 - std::exp (-BLOCK / (0.02 * sr)));
    for (auto& o : own) o.done = false;
    level.fill (0);
    const double to = std::max (0.0, std::min (1.0, (s.size - PLATE_SIZE_MIN) / (PLATE_SIZE_MAX - PLATE_SIZE_MIN)));      // 0, the small one .. 1, the large one
    if (std::abs (to - size) < 1e-4 && same (s.ring, ring) && same (s.damp, damp)) return;
    size = size < 0 ? to : size + (to - size) * (1 - std::exp (-BLOCK / (0.05 * sr)));
    ring = s.ring;
    damp = s.damp;
    static const double lowest[] = { 220 * std::pow (2.0, -3.2 * PLATE_SIZE_MAX), 220 * std::pow (2.0, -3.2 * PLATE_SIZE_MIN) };       // Hz: 33, the large one, and 101
    const double root2 = std::sqrt (2.0);
    const double share[] = { root2 * std::max (0.03, std::sin (size * PI / 2)), root2 * std::max (0.03, std::cos (size * PI / 2)) };
    const double seconds = 0.08 * std::pow (100.0, ring);                  // to fall 60 dB: 0.08 .. 8; the high modes, sooner
    // Damp, as powers of the pitch of each mode: the high ones ring longer and louder (metal) .. shorter and softer (wood); the lowest one stays
    const double D = 2 * damp - 1, dies = D * (D < 0 ? 0.4 : 1), dark = D * (D < 0 ? 0.7 : 0.9);
    const auto& modes = plateModes();
    for (size_t j = 0; j < (size_t) PLATE_MODES; ++j)
    {
        const double q = modes[j].pitch, f = lowest[j % 2] * q, w = 2 * PI * f / sr;
        const double k = f < sr * 0.42 ? std::pow (0.001, 1 / (seconds / ((1 + 0.12 * std::sqrt (q)) * std::pow (q, dies)) * sr)) : 0;
        cosine[j] = (float) (k * std::cos (w));
        sine[j] = (float) (k * std::sin (w));
        // between even tones (1) and even strikes (0) whatever the ring
        drive[j] = k > 0 ? (float) (LEVEL * std::pow (1 - k, 0.6) * std::pow (q, -dark) * share[j % 2]) : 0.0f;
        rubDrive[j] = (float) (drive[j] * std::pow (q, -0.35));            // darker than plain noise
        rubPower[j] = k > 0 ? (float) ((double) rubDrive[j] * rubDrive[j] / (6 * (1 - k * k))) : 0.0f;
    }
}

/** Cubed: few modes and clear ones, or many pads together sound alike anywhere. The total weight is the same everywhere. */
void Plate::Own::placeSquare (double x, double y) noexcept
{
    if (same (x, squareX) && same (y, squareY)) return;
    squareX = x;
    squareY = y;
    const auto here = plateShapes (x, y);
    double e = 0;
    for (size_t j = 0; j < here.size(); ++j)
    {
        const double q = here[j] * here[j] * here[j];
        inTo[j] = (float) q;
        e += q * q;
    }
    e = 0.5 / std::sqrt (e / PLATE_MODES);
    for (auto& v : inTo) v = (float) (v * e);
}

/** What a circle hears where it is: the same total weight everywhere. One ear: with two, the pan did not follow the circle. */
void Plate::Own::placeCircle (double x, double y) noexcept
{
    if (same (x, circleX) && same (y, circleY)) return;
    const bool fresh = circleX < 0;
    circleX = x;
    circleY = y;
    const auto here = plateShapes (x, y);
    double e = 0;
    for (size_t j = 0; j < here.size(); ++j) { outTo[j] = (float) here[j]; e += (double) outTo[j] * outTo[j]; }
    e = EAR_LEVEL / std::sqrt (e / PLATE_MODES);
    for (auto& v : outTo) v = (float) (v * e);
    if (fresh) out = outTo;
}

/** The 40 resonators of a pad, for a block. Returns the power of the one that rings most. */
double Plate::resonate (Own& o, bool sounding, const float* mono, const float* noise, Block& outBlock) noexcept
{
    constexpr size_t W = 4;                                                // modes at a time; written so that GCC and Clang both keep them in registers
    const double glide = sounding ? (1 - std::exp (-BLOCK / (0.02 * sr))) / BLOCK : 0;
    double top = 0;
    for (size_t j = 0; j < (size_t) PLATE_MODES; j += W)
    {
        double c[W], s[W], g[W], h[W], a[W], b[W], l[W], dl[W];
        for (size_t m = 0; m < W; ++m)
        {
            const double w = o.in[j + m];
            c[m] = cosine[j + m];
            s[m] = sine[j + m];
            g[m] = drive[j + m] * w;
            h[m] = rubDrive[j + m] * w * std::abs (w) * 2;
            a[m] = o.a[j + m];
            b[m] = o.b[j + m];
            l[m] = o.out[j + m];
            dl[m] = ((double) o.outTo[j + m] - o.out[j + m]) * glide;
        }
        for (size_t i = 0; i < (size_t) BLOCK; ++i)
        {
            const double x = mono[i], z = noise[i];
            const auto step = [&] (size_t m)
            {
                const double next = c[m] * a[m] - s[m] * b[m] + x * g[m] + z * h[m];
                b[m] = s[m] * a[m] + c[m] * b[m];
                a[m] = next;
                l[m] += dl[m];
                return b[m] * l[m];
            };
            const double h0 = step (0), h1 = step (1), h2 = step (2), h3 = step (3);
            outBlock[i] = (float) (outBlock[i] + (h0 + h1 + h2 + h3));
        }
        for (size_t m = 0; m < W; ++m)
        {
            o.a[j + m] = (float) a[m];
            o.b[j + m] = (float) b[m];
            o.out[j + m] = (float) l[m];
            const double e = a[m] * a[m] + b[m] * b[m];
            level[j + m] = (float) (level[j + m] + e);
            top = std::max (top, e);
        }
    }
    return top;
}

/** in null: the pad is silent and only what was ringing goes on. */
void Plate::run (int slot, const Input* in, float* L, float* R) noexcept
{
    auto& o = own[(size_t) slot];
    static constexpr Block NONE {};
    Block wetL {}, wetR {}, noise {};
    o.done = true;
    double dry = 0, gl = o.panL, gr = o.panR;
    const double soft = 1 - std::exp (-BLOCK / (0.02 * sr));
    if (in != nullptr)
    {
        const bool fresh = o.squareX < 0;
        const double u = fresh ? 1 : soft;
        o.placeSquare (in->squareX, in->squareY);
        for (size_t j = 0; j < (size_t) PLATE_MODES; ++j) o.in[j] = (float) (o.in[j] + ((double) o.inTo[j] - o.in[j]) * u);
        o.placeCircle (in->circleX, in->circleY);
        const double h = std::sqrt (2 / std::max (1e-12, in->gainL * in->gainL + in->gainR * in->gainR));      // 1, 1 in the middle
        gl = in->gainL * h;
        gr = in->gainR * h;
        if (fresh) { o.panL = (float) gl; o.panR = (float) gr; }
        for (size_t i = 0; i < (size_t) BLOCK; ++i) dry += (double) in->left[i] * in->left[i] + (double) in->right[i] * in->right[i];
        if (dry > 0) o.rings = true;
        const double follow = 1 - std::exp (-1 / (0.01 * sr));
        double envelope = o.envelope;
        for (size_t i = 0; i < (size_t) BLOCK; ++i)
        {
            envelope += ((double) in->mono[i] * in->mono[i] - envelope) * follow;
            o.seed ^= o.seed << 13;
            o.seed ^= o.seed >> 17;
            o.seed ^= o.seed << 5;
            noise[i] = (float) ((int32_t) o.seed / 2147483648.0 * std::sqrt (envelope) * o.rough);
        }
        o.envelope = envelope < TINY ? 0.0f : (float) envelope;
    }
    if (o.rings)
    {
        const double top = resonate (o, in != nullptr, in != nullptr ? in->mono : NONE.data(), noise.data(), wetL);
        if (top < 1e-12 && ! (dry > 0))
        {
            o.stop();
            if (in == nullptr) return;
        }
        else alive = true;
    }

    // Amount: from the sound as it is to only the plate, with the same power
    const double m0 = from * PI / 2, m1 = mix * PI / 2, d0 = std::cos (m0), w0 = std::sin (m0);
    const double dd = (std::cos (m1) - d0) / BLOCK, dw = (std::sin (m1) - w0) / BLOCK;
    const double pl = o.panL, pr = o.panR, dl = (gl - pl) / BLOCK, dr = (gr - pr) / BLOCK;
    double wet = 0;
    for (size_t i = 0; i < (size_t) BLOCK; ++i)
    {
        const double at = (double) (i + 1), d = d0 + dd * at, z = wetL[i] * (w0 + dw * at);
        const double a = (in != nullptr ? in->left[i] * d : 0) + z * (pl + dl * at), b = (in != nullptr ? in->right[i] * d : 0) + z * (pr + dr * at);
        wetL[i] = (float) a;
        wetR[i] = (float) b;
        wet += a * a + b * b;
    }
    o.panL = (float) gl;
    o.panR = (float) gr;

    // the gain that keeps the volume, while it sounds; what rings afterwards keeps the gain it had
    const double g0 = o.gain;
    double g = g0;
    if (in != nullptr && dry > 1e-3 * o.dry && dry > BLOCK * 1e-12)
    {
        const double u = 1 - std::exp (-BLOCK / ((in->struck ? EVEN_STRUCK : EVEN_HELD) * sr));
        double power = 0, one = 1e-12;                                     // one: what a rub of level 1 would give here
        for (size_t i = 0; i < (size_t) BLOCK; ++i) power += (double) in->mono[i] * in->mono[i];
        for (size_t j = 0; j < (size_t) PLATE_MODES; ++j)
        {
            const double p = (double) o.in[j] * o.in[j] * 2;
            one += p * p * rubPower[j] * 2 * ((double) o.out[j] * o.out[j]);
        }
        o.power = (float) (o.power + (power - o.power) * u);
        o.rough = (float) std::min (60.0, std::sqrt (RUB * o.dry / std::max (TINY, o.power * one)));
        o.dry = (float) (o.dry + (dry - o.dry) * u);
        o.wet = (float) (o.wet + (wet - o.wet) * (wet > o.wet && ! in->struck ? 1 - std::exp (-BLOCK / (EVEN_UP * sr)) : u));
        const double to = std::min (EVEN_MAX, std::sqrt (o.dry / std::max (TINY, (double) o.wet)));
        g = g0 + (to - g0) * soft;
    }
    o.gain = (float) g;
    const double dg = (g - g0) / BLOCK;
    for (size_t i = 0; i < (size_t) BLOCK; ++i)
    {
        const double q = g0 + dg * (double) (i + 1);
        L[i] = (float) (L[i] + wetL[i] * q);
        R[i] = (float) (R[i] + wetR[i] * q);
    }
}

void Plate::end (float* L, float* R) noexcept
{
    alive = false;
    for (int k = 0; k < PADS; ++k)
    {
        const auto& o = own[(size_t) k];
        if (o.rings && ! o.done) run (k, nullptr, L, R);
        alive = alive || o.rings;
    }
    for (auto& v : level) v = (float) std::sqrt ((double) v);
}

} // namespace clinamen
