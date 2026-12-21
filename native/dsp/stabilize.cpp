#include "stabilize.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kp {

namespace {
constexpr float kFollowS = 0.5f;                      // travel slower than this is followed
constexpr float kMaxRoll = 3.f * 3.14159265f / 180;   // more roll than this is not cancelled
// A window's correlation peak under this (1: the same picture moved) found nothing. Set with four windows and no
// agreement asked of them: snow alone then moved the tests' picture with the line at 0.25 and not at 0.35; their
// pictures pass a line of 0.5 under heavy noise.
// shortcut: set on the tests' own pictures and snow, confirm on a real wing or rover
constexpr float kPeakMin = 0.35f;
constexpr float kLowpass = 0.12f;  // cycles a shrunk pixel: the whitened spectrum's top end is mostly noise
// Shake this small in a field is mostly the measure's own error (about 0.3 px and 0.06 degrees on a noisy picture):
// it is let through by s^2 / (s^2 + k^2), so a still picture stays still.
constexpr float kSmallPx = 0.7f, kSmallRoll = 0.2f * 3.14159265f / 180;
// Windows this far (px) from the motion fitted to them all do not belong to it. Near things slide past far ones
// when driving, so not too tight.
// shortcut: a first guess from recordings of a still camera, confirm on a real wing or rover
constexpr double kAgree = 2;
constexpr float kGuard = 3.f;     // px kept between the correction's limit and the picture's edge
}  // namespace

Stabilizer::Stabilizer() : _fft(kN), _win(kN * kN), _lp(kN * kN), _work(kN * kN), _col(kN) {
  const std::vector<float> h = hann(kN);
  for (int r = 0; r < kN; r++)
    for (int c = 0; c < kN; c++) {
      _win[r * kN + c] = h[r] * h[c];
      const float fy = (r < kN / 2 ? r : r - kN) / static_cast<float>(kN), fx = (c < kN / 2 ? c : c - kN) / static_cast<float>(kN);
      _lp_sum += _lp[r * kN + c] = std::exp(-(fx * fx + fy * fy) / (2 * kLowpass * kLowpass));
    }
  for (int i = 0; i < kWins; i++) _prev[i].resize(kN * kN), _cur[i].resize(kN * kN);
}

void Stabilizer::reset() {
  _have_prev = _found = false;
  _m = _c = {};
  _vx = _vy = 0;
}

void Stabilizer::fft2(cf *a) {
  for (int r = 0; r < kN; r++) _fft.run(a + r * kN);
  for (int c = 0; c < kN; c++) {
    for (int r = 0; r < kN; r++) _col[r] = a[r * kN + c];
    _fft.run(_col.data());
    for (int r = 0; r < kN; r++) a[r * kN + c] = _col[r];
  }
}

// The windows of this field: green, each point the sum of kShrink x kShrink pixels, less its mean, tapered.
void Stabilizer::spectra(const uint8_t *rgbx) {
  for (int i = 0; i < kWins; i++) {
    cf *o = _cur[i].data();
    const int x0 = _x0[i % kCols] * kShrink, y0 = _y0[i / kCols] * kShrink;
    float sum = 0;
    for (int r = 0; r < kN; r++)
      for (int c = 0; c < kN; c++) {
        int s = 0;
        for (int y = 0; y < kShrink; y++) {
          const uint8_t *p = rgbx + (static_cast<size_t>(y0 + r * kShrink + y) * _w + x0 + c * kShrink) * 4 + 1;
          for (int x = 0; x < kShrink; x++) s += p[x * 4];
        }
        o[r * kN + c] = cf(static_cast<float>(s), 0);
        sum += static_cast<float>(s);
      }
    const float mean = sum / (kN * kN);
    for (int k = 0; k < kN * kN; k++) o[k] = cf((o[k].real() - mean) * _win[k], 0);
    fft2(o);
  }
}

// How far (shrunk pixels) a window's picture sits from where it was the field before. False: nothing found.
bool Stabilizer::shift(const cf *prev, const cf *cur, float &dx, float &dy) {
  // the inverse transform as a forward one of the conjugate: the same real part, kN * kN times larger
  for (int k = 0; k < kN * kN; k++) {
    const cf r = prev[k] * std::conj(cur[k]);  // = conj(conj(prev) * cur)
    const float mag = std::abs(r);
    _work[k] = mag > 1e-12f ? r * (_lp[k] / mag) : cf{};
  }
  fft2(_work.data());
  int best = 0;
  for (int k = 1; k < kN * kN; k++)
    if (_work[k].real() > _work[best].real()) best = k;
  if (_work[best].real() < kPeakMin * _lp_sum) return false;
  const int py = best / kN, px = best % kN;
  const auto at = [&](int y, int x) { return _work[((y + kN) % kN) * kN + (x + kN) % kN].real(); };
  const auto fine = [](float a, float b, float d, int p) {  // a parabola through the peak and its neighbours
    const float den = a - 2 * b + d, f = static_cast<float>(p) + (den != 0 ? 0.5f * (a - d) / den : 0);
    return f > kN / 2 ? f - kN : f;
  };
  dx = fine(at(py, px - 1), at(py, px), at(py, px + 1), px);
  dy = fine(at(py - 1, px), at(py, px), at(py + 1, px), py);
  return true;
}

// _m: least squares over the windows that found something of  dx = x - cy roll + cx zoom,  dy = y + cx roll + cy zoom
// (cx, cy: the window's middle from the picture's). A window further than kAgree from what the fit says of it is
// left out and the rest fitted again: torn lines, an OSD redrawn or something passing close fool a window or two
// at a time. Under three windows that agree nothing is found: two cannot say which of them is wrong. Windows of one
// row alone (the other in sky, say): without the zoom, which a row cannot tell from a shift.
void Stabilizer::measure() {
  _m = {};
  struct Win {
    double cx, cy, dx, dy;
    bool ok;
  } win[kWins];
  int n = 0;
  for (int i = 0; i < kWins; i++) {
    float dx = 0, dy = 0;
    win[i].ok = shift(_prev[i].data(), _cur[i].data(), dx, dy);
    win[i].cx = (_x0[i % kCols] + kN / 2) * kShrink - _w / 2.0, win[i].cy = (_y0[i / kCols] + kN / 2) * kShrink - _h / 2.0;
    win[i].dx = dx * kShrink, win[i].dy = dy * kShrink;
    n += win[i].ok;
  }
  for (; n >= 3; n--) {
    bool rows[kRows] = {};
    for (int i = 0; i < kWins; i++) rows[i / kCols] |= win[i].ok;
    const bool zoom = rows[0] && rows[1];
    double a[4][5] = {};  // the normal equations, their right side in the last column
    for (const Win &v : win) {
      if (!v.ok) continue;
      const double eq[2][5] = {{1, 0, -v.cy, zoom ? v.cx : 0, v.dx}, {0, 1, v.cx, zoom ? v.cy : 0, v.dy}};
      for (const auto &row : eq)
        for (int j = 0; j < 4; j++)
          for (int k = 0; k < 5; k++) a[j][k] += row[j] * row[k];
    }
    if (!zoom) a[3][3] = 1;  // its equation: 1 zoom = 0
    for (int j = 0; j < 4; j++) {  // Gauss-Jordan; three windows are never in one place, so no pivot is 0
      int p = j;
      for (int r = j + 1; r < 4; r++)
        if (std::fabs(a[r][j]) > std::fabs(a[p][j])) p = r;
      std::swap(a[j], a[p]);
      for (int r = 0; r < 4; r++) {
        if (r == j) continue;
        const double f = a[r][j] / a[j][j];
        for (int k = j; k < 5; k++) a[r][k] -= f * a[j][k];
      }
    }
    const double x = a[0][4] / a[0][0], y = a[1][4] / a[1][1], roll = a[2][4] / a[2][2], z = a[3][4] / a[3][3];
    Win *worst = nullptr;
    double far = kAgree;
    for (Win &v : win) {
      if (!v.ok) continue;
      const double e = std::hypot(v.dx - (x - v.cy * roll + v.cx * z), v.dy - (y + v.cx * roll + v.cy * z));
      if (e > far) far = e, worst = &v;
    }
    if (!worst) {
      _m = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(roll)};
      _found = true;
      return;
    }
    worst->ok = false;
  }
}

namespace {
typedef uint8_t v8b __attribute__((vector_size(8)));
typedef uint8_t v4b __attribute__((vector_size(4)));
typedef uint16_t v8h __attribute__((vector_size(16)));
typedef uint16_t v4h __attribute__((vector_size(8)));

// A pixel from the four around it: top and bot each point at two pixels side by side; tx, ty: how far (of 256)
// towards the right-hand ones and the lower ones. All four bytes of the pixel at once.
inline uint32_t among(const uint8_t *top, const uint8_t *bot, uint16_t tx, uint16_t ty) {
  v8b a, b;
  std::memcpy(&a, top, 8), std::memcpy(&b, bot, 8);
  const v8h v = (__builtin_convertvector(a, v8h) * static_cast<uint16_t>(256 - ty) + __builtin_convertvector(b, v8h) * ty) >> 8;
  const v4h l = __builtin_shufflevector(v, v, 0, 1, 2, 3), r = __builtin_shufflevector(v, v, 4, 5, 6, 7);
  const v4b o = __builtin_convertvector((l * static_cast<uint16_t>(256 - tx) + r * tx) >> 8, v4b);
  uint32_t px;
  std::memcpy(&px, &o, 4);
  return px;
}
}  // namespace

// The field moved by _c, rolled about its middle and zoomed, each pixel from the four around where it comes from.
// out -> in:  q = (out - middle) / zoom - shift;  in = q turned back by the roll + middle
void Stabilizer::redraw(const uint8_t *rgbx) {
  const double c = std::cos(_c.roll), s = std::sin(_c.roll), mx = _w / 2.0, my = _h / 2.0;
  const int32_t ax = static_cast<int32_t>(std::lround(c / kZoom * 65536)), ay = static_cast<int32_t>(std::lround(-s / kZoom * 65536));
  const int32_t x_max = (_w - 1) * 65536 - 1, y_max = (_h - 1) * 65536 - 1;  // the last pixel that has one to its right, below
  uint32_t *o = reinterpret_cast<uint32_t *>(_out.data());
  for (int y = 0; y < _h; y++) {
    const double qx = (0.5 - mx) / kZoom - _c.x, qy = (y + 0.5 - my) / kZoom - _c.y;
    int32_t fx = static_cast<int32_t>(std::lround((c * qx + s * qy + mx - 0.5) * 65536));
    int32_t fy = static_cast<int32_t>(std::lround((-s * qx + c * qy + my - 0.5) * 65536));
    for (int x = 0; x < _w; x++, fx += ax, fy += ay) {
      const int32_t ux = std::clamp(fx, 0, x_max), uy = std::clamp(fy, 0, y_max);
      const uint8_t *p = rgbx + (static_cast<size_t>(uy >> 16) * _w + (ux >> 16)) * 4;
      *o++ = among(p, p + static_cast<size_t>(_w) * 4, (ux >> 8) & 0xff, (uy >> 8) & 0xff);
    }
  }
}

const uint8_t *Stabilizer::step(const uint8_t *rgbx, int w, int h, bool poor, float field_s) {
  if (w != _w || h != _h) {
    _w = w, _h = h;
    reset();
    _out.assign(static_cast<size_t>(w) * h * 4, 0);
    // two rows of windows, each about the middle of its half of the shrunk picture where it fits (NTSC is 121 lines:
    // they overlap), four across from edge to edge
    const int sw = w / kShrink, sh = h / kShrink;
    for (int i = 0; i < kCols; i++) _x0[i] = std::max(sw - kN, 0) * i / (kCols - 1);
    for (int i = 0; i < kRows; i++) _y0[i] = std::clamp(sh / 4 + i * sh / 2 - kN / 2, 0, std::max(sh - kN, 0));
  }
  if (w < kN * kShrink || h < kN * kShrink) return rgbx;  // no room for a window: as it came
  spectra(rgbx);
  _found = false, _m = {};
  if (_have_prev) measure();
  _have_prev = true;
  for (int i = 0; i < kWins; i++) _prev[i].swap(_cur[i]);

  // The shake: what the field moved beyond the picture's steady travel (a turn, driving forward), which is followed
  // at once. Roll has no steady travel. Nothing found: taken as travelling on.
  const float a = std::min(field_s / kFollowS, 1.f);
  float sx = 0, sy = 0, sr = 0;
  if (_found) {
    sx = _m.x - _vx, sy = _m.y - _vy, sr = _m.roll;
    _vx += a * sx, _vy += a * sy;
    const float r2 = sx * sx + sy * sy, g = r2 / (r2 + kSmallPx * kSmallPx);
    sx *= g, sy *= g, sr *= sr * sr / (sr * sr + kSmallRoll * kSmallRoll);
  }
  _c.roll = std::clamp((1 - a) * (_c.roll - (poor ? 0 : sr)), -kMaxRoll, kMaxRoll);
  // what the zoom hides, less what the roll has used of it
  const float hid = 0.5f * (1 - 1 / kZoom), turn = std::fabs(_c.roll) / (2 * kZoom);
  const float lim_x = std::max(w * hid - turn * (h + w * hid) - kGuard, 0.f), lim_y = std::max(h * hid - turn * (w + h * hid) - kGuard, 0.f);
  _c.x = std::clamp((1 - a) * (_c.x - sx), -lim_x, lim_x);
  _c.y = std::clamp((1 - a) * (_c.y - sy), -lim_y, lim_y);
  redraw(rgbx);
  return _out.data();
}

}  // namespace kp
