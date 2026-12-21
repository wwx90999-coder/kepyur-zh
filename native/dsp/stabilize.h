// kepyur: a shaking picture steadied from the picture alone (Settings' Stabilize), for a camera fixed to a wing or
// a ground vehicle. Analog video carries no gyro data, so the motion is measured between one field and the next:
//   measure  phase correlation in eight windows (two rows of four) of the picture shrunk four times, against the
//            field before
//   fit      shift, roll and zoom over the windows that found something and agree: at least three, so that torn
//            lines or an OSD redrawn in one of them is outvoted (zoom: driving forward; fitted, not used)
//   correct  steady travel (a turn) is followed, as is anything slower than about half a second; the rest is
//            cancelled, within what the zoom hides
//   redraw   the field shifted, rolled about its middle and zoomed, so that no edge of it ever shows
// No look-ahead: a field's correction comes from that field and the ones before it.
// Spike 2026-12-20 (docs/DEVELOPMENT.md, "Stabilize"). No hardware, no threads.
#pragma once
#include <cstdint>
#include <vector>

#include "spectrum.h"

namespace kp {

class Stabilizer {
public:
  static constexpr float kZoom = 1.15f;  // how much larger the steadied picture is drawn
  struct Motion {
    float x = 0, y = 0;  // px: to the right, down
    float roll = 0;      // radians, clockwise on the screen, about the picture's middle
  };

  Stabilizer();
  // The picture (RGBX, w x h, all of it new) steadied: in a buffer of the stabilizer's own, of the same size, good
  // until the next step. poor: the decoder calls the picture hard to fly on (radio/picture_grade.h), and the roll
  // correction is let go. field_s: seconds from one field to the next.
  const uint8_t *step(const uint8_t *rgbx, int w, int h, bool poor, float field_s);
  // The field before and the correction are forgotten (another channel, the signal lost and found).
  void reset();

  Motion measured() const { return _m; }    // the last field against the one before it
  bool found() const { return _found; }     // ... which under three of the windows agreed on: then no motion
  Motion correction() const { return _c; }  // how far the last field was moved, in its own pixels

private:
  static constexpr int kShrink = 4, kN = 64;  // the measure's picture: a quarter size, in windows of 64 x 64
  static constexpr int kCols = 4, kRows = 2, kWins = kCols * kRows;
  void spectra(const uint8_t *rgbx);
  bool shift(const cf *prev, const cf *cur, float &dx, float &dy);
  void fft2(cf *a);
  void measure();
  void redraw(const uint8_t *rgbx);

  Fft _fft;
  std::vector<float> _win, _lp;  // the windows' taper; the weight of each frequency in the correlation
  float _lp_sum = 0;
  std::vector<cf> _prev[kWins], _cur[kWins], _work, _col;
  int _x0[kCols] = {}, _y0[kRows] = {};  // the windows' corners in the shrunk picture
  int _w = 0, _h = 0;
  bool _have_prev = false, _found = false;
  Motion _m, _c;
  float _vx = 0, _vy = 0;  // the picture's steady travel, px a field
  std::vector<uint8_t> _out;
};

}  // namespace kp
