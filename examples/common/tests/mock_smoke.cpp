// 设备层冒烟测试, 不依赖 Qt。跑 Mock 看数据落在契约区间, 顺手查工厂和参数解析。
//   cmake -S examples/common -B build && ctest --test-dir build
// 或者在接了 common 的项目里直接跑 build/common/imx_forge_devices_smoke

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <optional>

#include "device/backend.h"
#include "device/factory.h"
#include "device/mock/mock_beeper.h"
#include "device/mock/mock_imu.h"
#include "device/mock/mock_light_sensor.h"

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

double pitch_of(const imxforge::ImuSample &s) { return imxforge::tilt_from(s).pitch_deg; }
double roll_of(const imxforge::ImuSample &s) { return imxforge::tilt_from(s).roll_deg; }

// 让 backend_from_args 能直接接 {"app", "--mock"} 这种写法
std::optional<imxforge::Backend> args(std::initializer_list<const char *> a) {
    return imxforge::backend_from_args(int(a.size()), a.begin());
}

void test_backend_args() {
    using enum imxforge::Backend;
    CHECK(args({"app"}) == Auto);
    CHECK(args({"app", "--mock"}) == Mock);
    CHECK(args({"app", "--real"}) == Real);
    CHECK(args({"app", "--real", "--real"}) == Real);
    CHECK(!args({"app", "--mock", "--real"}).has_value());
    CHECK(args({"app", "-platform", "offscreen"}) == Auto);
}

void test_mock_light() {
    using imxforge::DeviceError;
    imxforge::MockLightSensor s;
    CHECK(s.read().error() == DeviceError::NotOpen);
    CHECK(s.open().has_value());

    // 手离开: ps 低。扫一整圈相位, lux 全程落在 [50, 800]
    s.set_near(false);
    double lo = 1e9, hi = -1e9;
    for (int i = 0; i < 400; ++i) {
        s.set_phase(i * 0.05);
        auto r = s.read();
        CHECK(r.has_value());
        CHECK(r->ps >= 0 && r->ps <= 40);
        lo = std::min(lo, r->lux);
        hi = std::max(hi, r->lux);
    }
    CHECK(lo >= 50.0 && lo <= 120.0);    // 正弦谷底附近
    CHECK(hi >= 680.0 && hi <= 800.0);   // 正弦峰顶附近

    // 手靠近: ps 过 500 的唤醒线
    s.set_near(true);
    for (int i = 0; i < 20; ++i) {
        auto r = s.read();
        CHECK(r->ps >= 800 && r->ps <= 840);
    }
}

void test_mock_imu() {
    using imxforge::DeviceError;
    imxforge::MockImu imu;
    CHECK(imu.read().error() == DeviceError::NotOpen);
    CHECK(imu.open().has_value());

    // 平放: 重力全在 z 轴, 倾角接近 0
    imu.set_tilt(0, 0);
    auto flat = *imu.read();
    CHECK(std::fabs(flat.az - 1.0f) < 0.05f);
    CHECK(std::fabs(pitch_of(flat)) < 1.5);
    CHECK(std::fabs(roll_of(flat)) < 1.5);

    // 设 30° 俯仰、0 横滚, 算回来要接近 30°
    imu.set_tilt(30, 0);
    auto p30 = *imu.read();
    CHECK(std::fabs(pitch_of(p30) - 30.0) < 2.0);
    CHECK(std::fabs(roll_of(p30)) < 2.0);

    // 设 0 俯仰、-20° 横滚
    imu.set_tilt(0, -20);
    auto r20 = *imu.read();
    CHECK(std::fabs(pitch_of(r20)) < 2.0);
    CHECK(std::fabs(roll_of(r20) + 20.0) < 2.0);

    // 开抖动: 读数和设定值的偏差明显变大
    imu.set_shake(true);
    imu.set_tilt(0, 0);
    double max_dev = 0;
    for (int i = 0; i < 50; ++i) max_dev = std::max(max_dev, std::fabs(pitch_of(*imu.read())));
    CHECK(max_dev > 1.0);
}

void test_mock_imu_demo_motion() {
    // Mock 静止噪声 ±0.02g, 折成角度约 ±1.15°, 单次采样带噪声。要看脚本本身的走向,
    // 取十次平均, 噪声压到 ±0.4° 以内。
    const auto avg_tilt = [](imxforge::MockImu &imu, int n = 10) {
        double p = 0, r = 0;
        for (int i = 0; i < n; ++i) {
            const auto t = imxforge::tilt_from(*imu.read());
            p += t.pitch_deg;
            r += t.roll_deg;
        }
        return imxforge::Tilt{.pitch_deg = p / n, .roll_deg = r / n};
    };

    // 自动晃动: 开了之后倾角由脚本给, 会动、会出圈、但不会离谱
    imxforge::MockImu imu;
    CHECK(imu.open().has_value());
    imu.set_demo_dt(0.05);
    imu.set_demo_motion(true);

    double max_abs_p = 0, max_abs_r = 0;
    double prev_p = 1e9, max_step = 0;
    bool crossed_5 = false;
    for (int i = 0; i < 40; ++i) {  // 每次 10 个样本, 共 20 秒
        const auto t = avg_tilt(imu);
        max_abs_p = std::max(max_abs_p, std::fabs(t.pitch_deg));
        max_abs_r = std::max(max_abs_r, std::fabs(t.roll_deg));
        if (std::fabs(t.pitch_deg) > 5.0 || std::fabs(t.roll_deg) > 5.0) crossed_5 = true;
        if (prev_p < 1e8) max_step = std::max(max_step, std::fabs(t.pitch_deg - prev_p));
        prev_p = t.pitch_deg;
    }
    CHECK(crossed_5);                 // 20 秒内至少出圈一次, 蜂鸣器才有的响
    CHECK(max_abs_p > 5.0 && max_abs_p < 11.0);
    CHECK(max_abs_r < 9.0);
    CHECK(max_step < 5.5);            // 每 500ms 一步, 脚本按正弦求导最快约 10°/s 即一步 5°, 阈值 5.5 留了余量, 超了就是有跳变

    // 关掉自动晃动, 倾角停在脚本最后的位置, set_tilt 接管
    imu.set_demo_motion(false);
    const auto last = avg_tilt(imu);
    const auto stay = avg_tilt(imu);
    CHECK(std::fabs(stay.pitch_deg - last.pitch_deg) < 0.5);
    CHECK(std::fabs(stay.roll_deg - last.roll_deg) < 0.5);

    imu.set_tilt(3, -4);
    const auto manual = avg_tilt(imu);
    CHECK(std::fabs(manual.pitch_deg - 3.0) < 0.5 && std::fabs(manual.roll_deg + 4.0) < 0.5);
}

void test_mock_beeper() {
    using imxforge::DeviceError;
    imxforge::MockBeeper b;
    CHECK(b.set_on(true).error() == DeviceError::NotOpen);
    CHECK(b.open().has_value());
    CHECK(!b.is_on());
    CHECK(b.set_on(true).has_value());
    CHECK(b.is_on());
    CHECK(b.set_on(false).has_value());
    CHECK(!b.is_on());
}

void test_factory() {
    using enum imxforge::Backend;
    CHECK(imxforge::make_light_sensor(Mock).resolved == Mock);
    CHECK(imxforge::make_imu(Mock).resolved == Mock);
    CHECK(imxforge::make_beeper(Mock).resolved == Mock);

#ifdef IMXFORGE_HAS_REAL
    // 这台电脑上没有 /dev/ap3216c: Auto 应该退回 Mock
    if (std::system("test -e /dev/ap3216c") != 0) {
        auto auto_h = imxforge::make_light_sensor(Auto);
        CHECK(auto_h.resolved == Mock);
        // 显式 --real 不探测, 如实给 Real, open 时报 Unavailable
        auto real_h = imxforge::make_light_sensor(Real);
        CHECK(real_h.resolved == Real);
        CHECK(real_h.device->open().error() == imxforge::DeviceError::Unavailable);
        CHECK(real_h.device->read().error() == imxforge::DeviceError::NotOpen);
        // 选项结构能透传: 自定义节点路径和标定系数
        auto opt_h = imxforge::make_light_sensor(Real, {.dev = "/dev/no-such-node", .lux_coeff = 0.37});
        CHECK(opt_h.resolved == Real);
        CHECK(opt_h.device->open().error() == imxforge::DeviceError::Unavailable);
    }
#endif
}

} // namespace

int main() {
    test_backend_args();
    test_mock_light();
    test_mock_imu();
    test_mock_imu_demo_motion();
    test_mock_beeper();
    test_factory();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
