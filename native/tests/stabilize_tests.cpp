// kp_stabilize_tests: the stabilizer (dsp/stabilize.h) on pictures the tests make themselves: a textured scene
// larger than the picture, seen from a pose (shift and roll) the test knows, with fresh noise on every field.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

#include "cases.h"
#include "stabilize.h"

using namespace kp;

static int g_checks = 0, g_failed = 0;
#define CHECK(c)                                                                  \
  do {                                                                            \
    g_checks++;                                                                   \
    if (!(c)) {                                                                   \
      g_failed++;                                                                 \
      std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c);  \
    }                                                                             \
  } while (0)

namespace {

constexpr int kW = 720, kH = 484;
constexpr float kField = 1 / 59.94f;
constexpr double kDeg = M_PI / 180;

// Grey waves of many sizes and directions (periods 6 to 160 px), brightness 20..235.
struct Scene {
  static constexpr int w = 1560, h = 900;  // room for the picture to travel 360 px either way
  std::vector<float> v;
  Scene() : v(static_cast<size_t>(w) * h) {
    std::mt19937 rng(3);
    std::uniform_real_distribution<double> u(0, 1);
    constexpr int kWaves = 40;
    double fx[kWaves], fy[kWaves], ph[kWaves], amp[kWaves], sum = 0;
    for (int i = 0; i < kWaves; i++) {
      const double period = 6 * std::pow(160.0 / 6, u(rng)), dir = 2 * M_PI * u(rng);
      fx[i] = 2 * M_PI / period * std::cos(dir), fy[i] = 2 * M_PI / period * std::sin(dir);
      ph[i] = 2 * M_PI * u(rng), amp[i] = std::sqrt(period);
      sum += amp[i] * amp[i] / 2;
    }
    const double k = 45 / std::sqrt(sum);
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        double s = 0;
        for (int i = 0; i < kWaves; i++) s += amp[i] * std::cos(fx[i] * x + fy[i] * y + ph[i]);
        v[static_cast<size_t>(y) * w + x] = static_cast<float>(std::clamp(128 + k * s, 20.0, 235.0));
      }
  }
  float at(double x, double y) const {  // between its four points
    x = std::clamp(x, 0.0, w - 1.001), y = std::clamp(y, 0.0, h - 1.001);
    const int xi = static_cast<int>(x), yi = static_cast<int>(y);
    const float ax = static_cast<float>(x - xi), ay = static_cast<float>(y - yi);
    const float *p = &v[static_cast<size_t>(yi) * w + xi];
    return (p[0] * (1 - ax) + p[1] * ax) * (1 - ay) + (p[w] * (1 - ax) + p[w + 1] * ax) * ay;
  }
};
const Scene &scene() {
  static const Scene s;
  return s;
}

struct Pose {
  double x = 0, y = 0, roll = 0;  // the scene moved right, down (px) and turned clockwise (radians) about the middle
};

// The scene as the camera has it at a pose, with noise of its own (sd in grey levels). zoom: the scene that much larger.
void draw(std::vector<uint8_t> &px, const Pose &p, float noise_sd, std::mt19937 &rng, double zoom = 1) {
  px.resize(static_cast<size_t>(kW) * kH * 4);
  std::normal_distribution<float> nd(0.f, 1.f);
  const double c = std::cos(p.roll), s = std::sin(p.roll);
  for (int y = 0; y < kH; y++)
    for (int x = 0; x < kW; x++) {
      const double qx = (x + 0.5 - kW / 2.0) / zoom - p.x, qy = (y + 0.5 - kH / 2.0) / zoom - p.y;
      float g = scene().at(c * qx + s * qy + Scene::w / 2.0, -s * qx + c * qy + Scene::h / 2.0);
      if (noise_sd > 0) g += noise_sd * nd(rng);
      const uint8_t b = static_cast<uint8_t>(std::clamp(g, 0.f, 255.f));
      uint8_t *o = &px[(static_cast<size_t>(y) * kW + x) * 4];
      o[0] = o[1] = o[2] = b, o[3] = 0xff;
    }
}

// A ground vehicle for n fields: steering (slow, meant), bumps (a kick about three times a second that rings at
// 8 Hz) and a roll wobble at 2.5 Hz.
std::vector<Pose> rover(int n, std::mt19937 &rng) {
  std::normal_distribution<double> nd(0, 1);
  std::uniform_real_distribution<double> u(0, 1);
  std::vector<double> kick(n);
  for (double &k : kick) k = u(rng) < 3 * kField ? 10 * nd(rng) : 0;
  std::vector<Pose> p(n);
  for (int i = 0; i < n; i++) {
    const double t = i * kField;
    double bump = 0;
    for (int j = 0; j < 30 && j <= i; j++) bump += kick[i - j] * std::exp(-j * kField / 0.12) * std::cos(2 * M_PI * 8 * j * kField);
    p[i] = {60 * std::sin(2 * M_PI * t / 4) + nd(rng), bump + nd(rng), (1.5 * std::sin(2 * M_PI * 2.5 * t) + 0.15 * nd(rng)) * kDeg};
  }
  return p;
}

// How shaky a path is: the rms of the change in its motion from field to field (steady travel counts as none).
struct Shake {
  double px, deg;
};
Shake shake(const std::vector<Pose> &p) {
  double a = 0, r = 0;
  for (size_t i = 2; i < p.size(); i++) {
    const double jx = p[i].x - 2 * p[i - 1].x + p[i - 2].x, jy = p[i].y - 2 * p[i - 1].y + p[i - 2].y;
    const double jr = p[i].roll - 2 * p[i - 1].roll + p[i - 2].roll;
    a += jx * jx + jy * jy, r += jr * jr;
  }
  const double n = static_cast<double>(p.size() - 2);
  return {std::sqrt(a / n), std::sqrt(r / n) / kDeg};
}

void the_motion_between_two_fields_is_measured() {
  for (const float sd : {0.f, 20.f}) {
    std::mt19937 rng(1);
    std::normal_distribution<double> nd(0, 1);
    Stabilizer st;
    std::vector<uint8_t> px;
    Pose pose;
    double ex = 0, ey = 0, er = 0;
    const int n = 60;
    for (int i = 0; i <= n; i++) {
      const Pose step{6 * nd(rng), 4 * nd(rng), 0.5 * kDeg * nd(rng)};
      if (i) pose = {pose.x + step.x, pose.y + step.y, pose.roll + step.roll};
      draw(px, pose, sd, rng);
      st.step(px.data(), kW, kH, false, kField);
      if (!i) continue;
      const Stabilizer::Motion m = st.measured();
      ex += (m.x - step.x) * (m.x - step.x), ey += (m.y - step.y) * (m.y - step.y), er += (m.roll - step.roll) * (m.roll - step.roll);
    }
    ex = std::sqrt(ex / n), ey = std::sqrt(ey / n), er = std::sqrt(er / n) / kDeg;
    std::printf("measure, noise %.0f: rms error x %.2f px, y %.2f px, roll %.3f deg\n", sd, ex, ey, er);
    CHECK(ex < 0.5 && ey < 0.5);
    CHECK(er < 0.1);
  }
}

void most_of_a_rover_s_shake_is_taken_out() {
  std::mt19937 rng(7);
  const std::vector<Pose> path = rover(240, rng);
  Stabilizer st, after;  // `after` measures the motion left in the steadied pictures
  std::vector<uint8_t> px;
  std::vector<Pose> seen, in_px, out_px;
  int at_limit = 0;
  Pose a, b;
  for (const Pose &p : path) {
    draw(px, p, 10, rng);
    const uint8_t *out = st.step(px.data(), kW, kH, false, kField);
    const Stabilizer::Motion c = st.correction(), m = st.measured();
    seen.push_back({p.x + c.x, p.y + c.y, p.roll + c.roll});
    after.step(out, kW, kH, false, kField);
    const Stabilizer::Motion r = after.measured();
    a = {a.x + m.x, a.y + m.y, a.roll + m.roll}, in_px.push_back(a);
    b = {b.x + r.x / Stabilizer::kZoom, b.y + r.y / Stabilizer::kZoom, b.roll + r.roll}, out_px.push_back(b);
    at_limit += std::fabs(c.x) > 38 || std::fabs(c.y) > 24;  // the zoom hides 47 and 32 px
  }
  const Shake before = shake(path), left = shake(seen), pin = shake(in_px), pout = shake(out_px);
  std::printf("rover: shake %.2f px %.3f deg -> %.2f px %.3f deg; in the pictures %.2f -> %.2f px; at the limit %d of %zu\n",
              before.px, before.deg, left.px, left.deg, pin.px, pout.px, at_limit, path.size());
  CHECK(left.px < 0.3 * before.px);    // by the corrections it made
  CHECK(left.deg < 0.7 * before.deg);  // roll: a smaller motion nearer the measure's own error
  CHECK(pout.px < 0.3 * pin.px);       // and by what its pictures show
  CHECK(at_limit < 24);                // the steering is followed, not fought
  st.reset();
  CHECK(st.correction().x == 0 && st.correction().y == 0 && st.correction().roll == 0);
}

// A wing circling or a vehicle in a long bend: the picture travels 3 px a field for seconds. The correction must not
// lag behind it into its limit, where there is nothing left to cancel a bump with.
void a_steady_turn_is_followed() {
  std::mt19937 rng(9);
  std::vector<Pose> path = rover(240, rng);
  for (size_t i = 0; i < path.size(); i++) path[i].x += 3.0 * i - 360 - 60 * std::sin(2 * M_PI * i * kField / 4);  // the turn in place of the steering
  Stabilizer st;
  std::vector<uint8_t> px;
  std::vector<Pose> seen, late;
  float off = 0;
  for (size_t i = 0; i < path.size(); i++) {
    draw(px, path[i], 10, rng);
    st.step(px.data(), kW, kH, false, kField);
    const Stabilizer::Motion c = st.correction();
    seen.push_back({path[i].x + c.x, path[i].y + c.y, 0});
    if (i >= 90) off = std::max(off, std::fabs(c.x)), late.push_back(path[i]);
  }
  const Shake before = shake(path), left = shake(seen);
  std::printf("turn: correction across at most %.1f px after 1.5 s; shake %.2f -> %.2f px\n", off, before.px, left.px);
  CHECK(off < 15);
  CHECK(left.px < 0.3 * before.px);
}

// A wing's view: the upper half of the picture is sky, with nothing in it to measure.
void a_picture_that_is_half_sky_is_steadied() {
  std::mt19937 rng(10);
  std::normal_distribution<float> nd(0.f, 10.f);
  const std::vector<Pose> path = rover(240, rng);
  Stabilizer st;
  std::vector<uint8_t> px;
  std::vector<Pose> seen;
  for (const Pose &p : path) {
    draw(px, p, 10, rng);
    for (size_t k = 0; k < static_cast<size_t>(kW) * (kH / 2) * 4; k += 4) px[k] = px[k + 1] = px[k + 2] = static_cast<uint8_t>(200 + nd(rng));
    st.step(px.data(), kW, kH, false, kField);
    const Stabilizer::Motion c = st.correction();
    seen.push_back({p.x + c.x, p.y + c.y, p.roll + c.roll});
  }
  const Shake before = shake(path), left = shake(seen);
  std::printf("sky: shake %.2f px %.3f deg -> %.2f px %.3f deg\n", before.px, before.deg, left.px, left.deg);
  CHECK(left.px < 0.4 * before.px);
  CHECK(left.deg < before.deg);  // the roll, from two windows side by side, is at least not made worse
}

// One corner of the picture changes on its own from field to field (torn lines, an OSD redrawn, something passing
// close by): it says the picture moved, the other corners say it did not, and they are believed.
void one_corner_alone_does_not_move_the_picture() {
  std::mt19937 rng(11);
  std::uniform_real_distribution<double> u(-40, 40);
  Stabilizer st;
  std::vector<uint8_t> px, other;
  float worst = 0, worst_roll = 0;
  for (int i = 0; i < 120; i++) {
    draw(px, {}, 10, rng);
    draw(other, {u(rng), u(rng), 0}, 10, rng);  // the same scene from somewhere else every field
    for (int y = 0; y < kH / 2; y++) std::copy_n(&other[(static_cast<size_t>(y) * kW + kW / 2) * 4], kW / 2 * 4, &px[(static_cast<size_t>(y) * kW + kW / 2) * 4]);
    st.step(px.data(), kW, kH, false, kField);
    worst = std::max({worst, std::fabs(st.correction().x), std::fabs(st.correction().y)});
    worst_roll = std::max(worst_roll, std::fabs(st.correction().roll));
  }
  std::printf("corner: correction at most %.2f px, %.3f deg\n", worst, worst_roll / kDeg);
  CHECK(worst + worst_roll * kW / 2 < 1.5);
}

// The same under a sky, where only the lower row of windows has anything in it: its right-hand end changes on its
// own, and is not taken for a roll of the picture. (Half of what can be seen moving one way and half another is
// not asked for: nothing can say which half is the picture.)
void under_a_sky_one_corner_alone_does_not_move_the_picture() {
  std::mt19937 rng(12);
  std::uniform_real_distribution<double> u(-40, 40);
  std::normal_distribution<float> nd(0.f, 10.f);
  Stabilizer st;
  std::vector<uint8_t> px, other;
  float worst = 0, worst_roll = 0;
  for (int i = 0; i < 240; i++) {
    draw(px, {}, 10, rng);
    draw(other, {u(rng), u(rng), 0}, 10, rng);
    for (int y = kH / 2; y < kH; y++) std::copy_n(&other[(static_cast<size_t>(y) * kW + kW * 3 / 4) * 4], kW / 4 * 4, &px[(static_cast<size_t>(y) * kW + kW * 3 / 4) * 4]);
    for (size_t k = 0; k < static_cast<size_t>(kW) * (kH / 2) * 4; k += 4) px[k] = px[k + 1] = px[k + 2] = static_cast<uint8_t>(200 + nd(rng));
    st.step(px.data(), kW, kH, false, kField);
    worst = std::max({worst, std::fabs(st.correction().x), std::fabs(st.correction().y)});
    worst_roll = std::max(worst_roll, std::fabs(st.correction().roll));
  }
  std::printf("corner under a sky: correction at most %.2f px, %.3f deg\n", worst, worst_roll / kDeg);
  // Unguarded this reached the limits (30 px, 3 degrees). What is left is the change that by chance sits within
  // the windows' agreement of the truth, and here the corner changes in every field: in recordings it was a field
  // or two in a hundred.
  CHECK(worst + worst_roll * kW / 2 < 4);
}

void a_still_picture_stays_still() {
  std::mt19937 rng(2);
  Stabilizer st;
  std::vector<uint8_t> px;
  float worst = 0, worst_roll = 0;
  for (int i = 0; i < 120; i++) {
    draw(px, {}, 20, rng);
    st.step(px.data(), kW, kH, false, kField);
    worst = std::max({worst, std::fabs(st.correction().x), std::fabs(st.correction().y)});
    worst_roll = std::max(worst_roll, std::fabs(st.correction().roll));
  }
  std::printf("still: correction at most %.2f px, %.3f deg\n", worst, worst_roll / kDeg);
  CHECK(worst + worst_roll * kW / 2 < 1);  // under a pixel anywhere in the picture, its edges included
}

void noise_alone_moves_nothing() {
  std::mt19937 rng(4);
  std::normal_distribution<float> nd(128.f, 50.f);
  Stabilizer st;
  std::vector<uint8_t> px(static_cast<size_t>(kW) * kH * 4, 0xff);
  float worst = 0, worst_roll = 0;
  for (int i = 0; i < 120; i++) {
    for (size_t k = 0; k < px.size(); k += 4) px[k] = px[k + 1] = px[k + 2] = static_cast<uint8_t>(std::clamp(nd(rng), 0.f, 255.f));
    st.step(px.data(), kW, kH, false, kField);
    worst = std::max({worst, std::fabs(st.correction().x), std::fabs(st.correction().y)});
    worst_roll = std::max(worst_roll, std::fabs(st.correction().roll));
  }
  std::printf("snow: correction at most %.2f px, %.3f deg\n", worst, worst_roll / kDeg);
  CHECK(worst < 1.f);
  CHECK(worst_roll < 0.1 * kDeg);
}

void the_steadied_picture_is_the_picture_zoomed() {
  std::mt19937 rng(5);
  Stabilizer st;
  std::vector<uint8_t> px, want;
  draw(px, {}, 0, rng);
  draw(want, {}, 0, rng, Stabilizer::kZoom);
  const uint8_t *out = st.step(px.data(), kW, kH, false, kField);
  double diff = 0;
  for (size_t k = 1; k < want.size(); k += 4) diff += std::abs(out[k] - want[k]);
  diff /= static_cast<double>(kW) * kH;
  std::printf("zoom: mean difference %.2f grey levels\n", diff);
  CHECK(out != px.data());
  CHECK(diff < 2.5);
  CHECK(out[3] == 0xff);
}

// The picture's outermost lines red, the rest grey: nothing red may reach the steadied picture, however hard the
// shake. (A sample taken from outside the picture repeats its edge.)
void no_edge_of_the_picture_ever_shows() {
  std::mt19937 rng(6);
  std::normal_distribution<double> nd(0, 1);
  Stabilizer st;
  std::vector<uint8_t> px;
  Pose pose;
  int red = 0;
  float most = 0, most_roll = 0;
  for (int i = 0; i < 150; i++) {
    pose = {pose.x + 12 * nd(rng), pose.y + 9 * nd(rng), pose.roll + 0.8 * kDeg * nd(rng)};
    draw(px, pose, 5, rng);
    for (int y = 0; y < kH; y++)
      for (int x = 0; x < kW; x++)
        if (x < 2 || y < 2 || x >= kW - 2 || y >= kH - 2) {
          uint8_t *o = &px[(static_cast<size_t>(y) * kW + x) * 4];
          o[0] = 255, o[1] = 0, o[2] = 0;
        }
    const uint8_t *out = st.step(px.data(), kW, kH, false, kField);
    for (size_t k = 0; k < px.size(); k += 4) red += out[k] > out[k + 1] + 12;
    most = std::max({most, std::fabs(st.correction().x), std::fabs(st.correction().y)});
    most_roll = std::max(most_roll, std::fabs(st.correction().roll));
  }
  std::printf("edge: %d red pixels; corrections reached %.1f px, %.2f deg\n", red, most, most_roll / kDeg);
  CHECK(red == 0);
  CHECK(most > 10 && most_roll > 1 * kDeg);  // the shake did push it to its limits
}

void a_poor_picture_s_roll_is_let_go() {
  std::mt19937 rng(8);
  const std::vector<Pose> path = rover(180, rng);
  Stabilizer st;
  std::vector<uint8_t> px;
  std::vector<Pose> seen;
  float roll_late = 0;
  for (size_t i = 0; i < path.size(); i++) {
    draw(px, path[i], 10, rng);
    st.step(px.data(), kW, kH, i >= 60, kField);  // poor from the second second on
    const Stabilizer::Motion c = st.correction();
    if (i >= 150) roll_late = std::max(roll_late, std::fabs(c.roll));
    seen.push_back({path[i].x + c.x, path[i].y + c.y, 0});
  }
  const Shake before = shake(path), left = shake(seen);
  std::printf("poor: roll correction %.3f deg by the end; shift shake %.2f -> %.2f px\n", roll_late / kDeg, before.px, left.px);
  CHECK(roll_late < 0.1 * kDeg);
  CHECK(left.px < 0.4 * before.px);  // the shift is still steadied
}

const TestCase kCases[] = {
    KP_CASE(the_motion_between_two_fields_is_measured),
    KP_CASE(most_of_a_rover_s_shake_is_taken_out),
    KP_CASE(a_steady_turn_is_followed),
    KP_CASE(a_picture_that_is_half_sky_is_steadied),
    KP_CASE(one_corner_alone_does_not_move_the_picture),
    KP_CASE(under_a_sky_one_corner_alone_does_not_move_the_picture),
    KP_CASE(a_still_picture_stays_still),
    KP_CASE(noise_alone_moves_nothing),
    KP_CASE(the_steadied_picture_is_the_picture_zoomed),
    KP_CASE(no_edge_of_the_picture_ever_shows),
    KP_CASE(a_poor_picture_s_roll_is_let_go),
};

}  // namespace

int main(int argc, char **argv) {
  run_cases(kCases, argc, argv);
  std::printf("%d checks, %d failed\n", g_checks, g_failed);
  return g_failed ? 1 : 0;
}
