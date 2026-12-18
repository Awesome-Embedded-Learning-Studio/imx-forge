#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include <memory>

#include "device/backend.h"
#include "device/beeper.h"
#include "device/imu.h"
#include "level_logic.h"
#include "ui/bubble_view.h"

QT_BEGIN_NAMESPACE
class QCheckBox;
class QKeyEvent;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;
QT_END_NAMESPACE

namespace imxforge {
class MockBeeper;
class MockImu;
}

/// 电子水平仪: 左边气泡圆盘, 右边俯仰 / 横滚读数 + 阈值 + 校准 + 蜂鸣器灯。
///
/// 数据源走 examples/common 的设备层。backend 是 Mock 时启动就开自动晃动, 像有人拿着
/// 板子慢慢摇, 一开屏就能看到气泡游、蜂鸣器响。拖气泡或按方向键就切到手动。
/// 校准零点用 QSettings 记住, 开机不用重新校。
class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(imxforge::Backend backend, QWidget *parent = nullptr);
    ~MainWindow() override;

  protected:
    void keyPressEvent(QKeyEvent *event) override;

  private slots:
    void onSampleTick();
    void onThresholdChanged(int value);
    void onCalibrate();
    void onDemoToggled(bool checked);
    void onBubbleDragged(double pitch_deg, double roll_deg);

  private:
    void buildUi();
    void applyStyles();
    void setStatus(const QString &text, const QString &color = {});
    void updateBeepLamp();
    void takeOverMock();           // 从自动晃动切到手动, 倾角不跳
    level::Tilt loadCalibration();
    void saveCalibration();

    static constexpr int kSampleMs = 50;          // 采样周期, 气泡要跟手
    static constexpr double kFullScaleDeg = 15.0; // 圆盘外圈
    static constexpr double kArrowStepDeg = 0.5;  // 方向键一步
    static constexpr double kDefaultThreshold = 5.0;

    std::unique_ptr<imxforge::IImu> m_imu;
    std::unique_ptr<imxforge::IBeeper> m_beeper;
    imxforge::MockImu *m_imuMock = nullptr;          // backend 是 Mock 时非空
    imxforge::MockBeeper *m_beeperMock = nullptr;    // 蜂鸣器是 Mock 时非空
    bool m_beeperAvailable = false;                  // 真机 open 成功且写进去过, 或者是 Mock
    QString m_beeperError;                           // 蜂鸣器不可用的原因, 界面上要写出来
    QString m_backendTag;                            // Mock 时 " [MOCK]"
    QString m_openError;                             // IMU open 失败的原因
    bool m_demoOn = false;
    bool m_beepOn = false;
    level::Tilt m_mockTilt{0.0, 0.0};                // 手动时我们最后告诉 Mock 的倾角
    level::LevelLogic m_logic;

    BubbleView *m_bubble = nullptr;
    QTimer *m_timer = nullptr;
    QLabel *m_statusLine = nullptr;
    QLabel *m_pitchValue = nullptr;
    QLabel *m_rollValue = nullptr;
    QLabel *m_thresholdValue = nullptr;
    QLabel *m_beepLamp = nullptr;
    QLabel *m_beepText = nullptr;
    QSlider *m_thresholdSlider = nullptr;
    QPushButton *m_calibrateBtn = nullptr;
    QCheckBox *m_demoCheck = nullptr;
};

#endif // MAINWINDOW_H
