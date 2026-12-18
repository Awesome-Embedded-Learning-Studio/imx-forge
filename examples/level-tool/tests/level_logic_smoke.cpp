// LevelLogic 的冒烟测试, 不依赖 Qt。查四件事: 倾角反推、平滑起步、校准归零、回差不抖。
#include <cstdio>
#include <cstdlib>

#include "level_logic.h"

namespace {

int g_checks = 0;
int g_failed = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(cond)) {                                                         \
            ++g_failed;                                                        \
            std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        }                                                                      \
    } while (0)

// 给定倾角造一帧没有噪声的加速度, 和 tilt_from 互逆
imxforge::ImuSample frame(double pitch_deg, double roll_deg) {
    constexpr double rad = 3.14159265358979323846 / 180.0;
    const double p = pitch_deg * rad, r = roll_deg * rad;
    return {
        .ax = float(-std::sin(p)),
        .ay = float(std::sin(r) * std::cos(p)),
        .az = float(std::cos(r) * std::cos(p)),
        .gx = 0, .gy = 0, .gz = 0, .temp = 25.0f,
    };
}

bool near(double a, double b, double eps = 0.05) { return std::fabs(a - b) < eps; }

void test_push_reads_tilt() {
    level::LevelLogic lg;
    lg.push(frame(4, -3));
    CHECK(near(lg.tilt().pitch, 4.0));
    CHECK(near(lg.tilt().roll, -3.0));
    CHECK(!lg.alarming());
}

void test_first_push_does_not_ramp() {
    // 第一帧就到位, 不从 0 慢慢爬上去
    level::LevelLogic lg;
    lg.push(frame(10, 0));
    CHECK(near(lg.tilt().pitch, 10.0));
}

void test_smoothing() {
    level::LevelLogic lg;
    lg.set_smoothing(0.5);
    lg.push(frame(0, 0));
    lg.push(frame(10, 0));
    CHECK(near(lg.tilt().pitch, 5.0));         // 0.5·10 + 0.5·0
    lg.push(frame(10, 0));
    CHECK(near(lg.tilt().pitch, 7.5));
}

void test_calibrate_zeros_current_pose() {
    level::LevelLogic lg;
    lg.push(frame(3.2, -1.7));
    lg.push(frame(3.2, -1.7));
    CHECK(near(lg.raw().pitch, 3.2) && near(lg.raw().roll, -1.7));
    lg.calibrate();
    CHECK(near(lg.tilt().pitch, 0.0) && near(lg.tilt().roll, 0.0));
    CHECK(near(lg.zero().pitch, 3.2));
    // 校准后再歪 2°, 收敛到 2°。α=0.3 每步留 70%, 8 步剩 5.7%, 在 0.3 以内
    lg.push(frame(5.2, -1.7));
    CHECK(lg.tilt().pitch > 0.5);                    // 方向对
    for (int i = 0; i < 7; ++i) lg.push(frame(5.2, -1.7));
    CHECK(near(lg.tilt().pitch, 2.0, 0.3));
    lg.clear_calibration();
    CHECK(near(lg.zero().pitch, 0.0));
}

void test_hysteresis() {
    level::LevelLogic lg;
    lg.set_smoothing(1.0);              // 关掉平滑, 看纯回差
    lg.set_threshold_deg(5.0);
    lg.set_hysteresis_deg(0.5);

    lg.push(frame(4.9, 0));
    CHECK(!lg.alarming());
    lg.push(frame(5.1, 0));             // 过线, 响
    CHECK(lg.alarming());
    lg.push(frame(4.8, 0));             // 掉回线下但还在回差里, 继续响
    CHECK(lg.alarming());
    lg.push(frame(4.4, 0));             // 低于 5 − 0.5, 停
    CHECK(!lg.alarming());
    lg.push(frame(4.8, 0));             // 再回 4.8 不会重新响
    CHECK(!lg.alarming());
}

void test_alarm_on_either_axis() {
    level::LevelLogic lg;
    lg.set_smoothing(1.0);
    lg.push(frame(0, 6));
    CHECK(lg.alarming());
    lg.reset();
    lg.push(frame(-6, 0));
    CHECK(lg.alarming());
    lg.reset();
    lg.push(frame(-4, -4));             // 两轴都没过, 合矢量也不管
    CHECK(!lg.alarming());
}

void test_reset_keeps_zero() {
    level::LevelLogic lg;
    lg.push(frame(2, 2));
    lg.calibrate();
    lg.reset();
    CHECK(near(lg.zero().pitch, 2.0));
    lg.push(frame(2, 2));
    CHECK(near(lg.tilt().pitch, 0.0));
}

} // namespace

int main() {
    test_push_reads_tilt();
    test_first_push_does_not_ramp();
    test_smoothing();
    test_calibrate_zeros_current_pose();
    test_hysteresis();
    test_alarm_on_either_axis();
    test_reset_keeps_zero();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
