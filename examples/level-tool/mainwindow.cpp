#include "mainwindow.h"
#include "device/factory.h"
#include "device/mock/mock_beeper.h"
#include "device/mock/mock_imu.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {
constexpr auto kCssWindow =
    "QMainWindow, QSplitter { background:#1e1e2e; }"
    "QSplitter::handle { background:#11111b; }";

constexpr auto kCssRightPanel =
    "QWidget#right_panel { background:#1e1e2e; }"
    "QLabel { color:#cdd6f4; }"
    "QLabel[role=\"caption\"] { color:#7f8c8d; font-size:12px; }"
    "QLabel[role=\"big\"] { font-size:36px; font-weight:bold; }"
    "QPushButton { background:#313244; color:#cdd6f4; border:1px solid #45475a;"
    "  border-radius:6px; padding:10px; font-size:14px; }"
    "QPushButton:hover { background:#45475a; }"
    "QPushButton:pressed { background:#181825; }"
    "QSlider::groove:horizontal { height:6px; background:#313244; border-radius:3px; }"
    "QSlider::handle:horizontal { width:16px; margin:-6px 0; background:#cdd6f4; border-radius:8px; }"
    "QCheckBox { color:#cdd6f4; spacing:6px; }";

QString fmt_deg(double v) {
    const QString sign = v < 0 ? QStringLiteral("-") : QStringLiteral("+");
    return sign + QString::number(std::fabs(v), 'f', 1) + QStringLiteral("°");
}
} // namespace

MainWindow::MainWindow(imxforge::Backend backend, QWidget *parent)
    : QMainWindow(parent) {
    // 数据源: IMU 是主传感器, open 失败要在界面上说出来。蜂鸣器是配角, 打不开不致命。
    auto imu = imxforge::make_imu(backend);
    m_imu = std::move(imu.device);
    if (imu.resolved == imxforge::Backend::Mock) {
        m_imuMock = static_cast<imxforge::MockImu *>(m_imu.get());
        m_backendTag = QStringLiteral(" [MOCK]");
    }
    if (auto r = m_imu->open(); !r)
        m_openError = QString::fromLatin1(imxforge::to_string(r.error()));

    auto bee = imxforge::make_beeper(backend);
    m_beeper = std::move(bee.device);
    if (bee.resolved == imxforge::Backend::Mock)
        m_beeperMock = static_cast<imxforge::MockBeeper *>(m_beeper.get());
    if (auto r = m_beeper->open(); !r)
        m_beeperError = QString::fromLatin1(imxforge::to_string(r.error()));
    m_beeperAvailable = m_beeperError.isEmpty();

    // Mock 下一开屏就自动晃, 像有人拿着板子慢慢摇
    if (m_imuMock) {
        m_imuMock->set_demo_dt(kSampleMs / 1000.0);
        m_imuMock->set_demo_motion(true);
        m_demoOn = true;
    }

    m_logic.set_threshold_deg(kDefaultThreshold);
    m_logic.set_zero(loadCalibration());

    setWindowTitle(QStringLiteral("电子水平仪 · level-tool") + m_backendTag);
    resize(1024, 600);

    buildUi();
    applyStyles();
    if (!m_openError.isEmpty())
        setStatus(QStringLiteral("● 设备打不开: %1").arg(m_openError), QStringLiteral("#e74c3c"));
    updateBeepLamp();

    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::onSampleTick);
    m_timer->start(kSampleMs);
}

MainWindow::~MainWindow() {
    if (m_beepOn && m_beeperAvailable) m_beeper->set_on(false);
}

// ── UI 搭建 ──────────────────────────────────────────────────────────────────
void MainWindow::buildUi() {
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    // 左: 气泡圆盘
    auto *leftPanel = new QWidget(splitter);
    auto *left = new QVBoxLayout(leftPanel);
    left->setContentsMargins(8, 8, 8, 8);
    m_bubble = new BubbleView(leftPanel);
    m_bubble->set_full_scale_deg(kFullScaleDeg);
    m_bubble->set_threshold_deg(kDefaultThreshold);
    m_bubble->set_draggable(m_imuMock != nullptr);
    left->addWidget(m_bubble, 1);
    connect(m_bubble, &BubbleView::tiltDragged, this, &MainWindow::onBubbleDragged);

    // 右: 读数 + 控件
    auto *rightPanel = new QWidget(splitter);
    rightPanel->setObjectName("right_panel");
    rightPanel->setFixedWidth(300);
    auto *right = new QVBoxLayout(rightPanel);
    right->setContentsMargins(16, 16, 16, 16);
    right->setSpacing(6);

    auto caption = [&](const QString &text) {
        auto *l = new QLabel(text, rightPanel);
        l->setProperty("role", "caption");
        return l;
    };
    auto big = [&]() {
        auto *l = new QLabel(QStringLiteral("+0.0°"), rightPanel);
        l->setProperty("role", "big");
        l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        return l;
    };

    right->addWidget(caption(QStringLiteral("俯仰")));
    m_pitchValue = big();
    right->addWidget(m_pitchValue);
    right->addSpacing(6);
    right->addWidget(caption(QStringLiteral("横滚")));
    m_rollValue = big();
    right->addWidget(m_rollValue);

    auto *line = new QFrame(rightPanel);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color:#313244;");
    right->addWidget(line);
    right->addSpacing(6);

    // 阈值滑杆
    auto *thrRow = new QHBoxLayout;
    thrRow->setSpacing(8);
    thrRow->addWidget(caption(QStringLiteral("阈值")));
    m_thresholdSlider = new QSlider(Qt::Horizontal, rightPanel);
    m_thresholdSlider->setFocusPolicy(Qt::NoFocus);
    m_thresholdSlider->setRange(1, int(kFullScaleDeg));
    m_thresholdSlider->setValue(int(kDefaultThreshold));
    m_thresholdValue = new QLabel(QString::number(int(kDefaultThreshold)) + QStringLiteral("°"), rightPanel);
    m_thresholdValue->setMinimumWidth(32);
    thrRow->addWidget(m_thresholdSlider, 1);
    thrRow->addWidget(m_thresholdValue);
    right->addLayout(thrRow);
    connect(m_thresholdSlider, &QSlider::valueChanged, this, &MainWindow::onThresholdChanged);

    m_calibrateBtn = new QPushButton(QStringLiteral("校准置零"), rightPanel);
    m_calibrateBtn->setFocusPolicy(Qt::NoFocus);
    m_calibrateBtn->setToolTip(QStringLiteral("把板子放到认为水平的位置, 按一下, 当前姿态记为零点"));
    right->addWidget(m_calibrateBtn);
    connect(m_calibrateBtn, &QPushButton::clicked, this, &MainWindow::onCalibrate);

    // 蜂鸣器灯
    auto *beepRow = new QHBoxLayout;
    beepRow->setSpacing(8);
    m_beepLamp = new QLabel(rightPanel);
    m_beepLamp->setFixedSize(16, 16);
    m_beepText = new QLabel(QStringLiteral("蜂鸣器"), rightPanel);
    beepRow->addWidget(m_beepLamp);
    beepRow->addWidget(m_beepText, 1);
    right->addLayout(beepRow);

    // Mock 专属: 自动晃动开关 + 操作提示
    if (m_imuMock) {
        right->addSpacing(6);
        m_demoCheck = new QCheckBox(QStringLiteral("自动晃动 (像有人拿着板子摇)"), rightPanel);
        m_demoCheck->setChecked(true);
        m_demoCheck->setFocusPolicy(Qt::NoFocus);
        right->addWidget(m_demoCheck);
        connect(m_demoCheck, &QCheckBox::toggled, this, &MainWindow::onDemoToggled);
    }

    right->addStretch(1);

    auto *hint = new QLabel(rightPanel);
    hint->setProperty("role", "caption");
    hint->setWordWrap(true);
    if (m_imuMock)
        hint->setText(QStringLiteral("拖气泡 = 倾斜板子, 拖了就停自动晃\n方向键微调, 一步 0.5°"));
    else
        hint->setText(QStringLiteral("数据源: 板上 ICM-20608 + 蜂鸣器\n轴向或正负号反了, 上板后在 bubble_view 翻符号"));
    right->addWidget(hint);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    setCentralWidget(splitter);

    // 状态栏
    m_statusLine = new QLabel(this);
    statusBar()->addWidget(m_statusLine);
}

void MainWindow::applyStyles() {
    setStyleSheet(QString(kCssWindow) + kCssRightPanel);
}

void MainWindow::setStatus(const QString &text, const QString &color) {
    m_statusLine->setText(text + m_backendTag);
    if (!color.isEmpty()) m_statusLine->setStyleSheet(QStringLiteral("color:%1;").arg(color));
}

void MainWindow::updateBeepLamp() {
    QString color;
    if (!m_beeperAvailable) {
        color = QStringLiteral("#585b70");
        m_beepText->setText(m_beeperError.isEmpty()
                                ? QStringLiteral("蜂鸣器不可用")
                                : QStringLiteral("蜂鸣器不可用: %1").arg(m_beeperError));
    } else if (m_beepOn) {
        color = QStringLiteral("#e74c3c");
        m_beepText->setText(m_beeperMock ? QStringLiteral("蜂鸣器 (Mock) 响") : QStringLiteral("蜂鸣器 响"));
    } else {
        color = QStringLiteral("#585b70");
        m_beepText->setText(m_beeperMock ? QStringLiteral("蜂鸣器 (Mock)") : QStringLiteral("蜂鸣器"));
    }
    m_beepLamp->setStyleSheet(QStringLiteral("background:%1; border-radius:8px;").arg(color));
}

// ── 采样 ─────────────────────────────────────────────────────────────────────
void MainWindow::onSampleTick() {
    auto res = m_imu->read();
    if (!res) {
        // 板上驱动掉线时重开一次再读
        m_imu->open();
        res = m_imu->read();
        if (!res) return;
    }

    m_logic.push(*res);
    const level::Tilt t = m_logic.tilt();
    m_bubble->set_tilt(t.pitch, t.roll);
    m_pitchValue->setText(fmt_deg(t.pitch));
    m_rollValue->setText(fmt_deg(t.roll));

    const bool alarm = m_logic.alarming();
    m_bubble->set_alarming(alarm);
    if (alarm != m_beepOn) {
        m_beepOn = alarm;
        if (m_beeperAvailable) {
            // 写不进去就把蜂鸣器标成不可用, 原因亮在界面上, 别让灯白白变红
            if (auto r = m_beeper->set_on(alarm); !r) {
                m_beeperAvailable = false;
                m_beeperError = QString::fromLatin1(imxforge::to_string(r.error()));
            }
        }
        updateBeepLamp();
        if (m_openError.isEmpty())
            setStatus(alarm ? QStringLiteral("● 报警") : QStringLiteral("● 运行"),
                      alarm ? QStringLiteral("#e74c3c") : QStringLiteral("#a6e3a1"));
    }
}

// ── 控件 ─────────────────────────────────────────────────────────────────────
void MainWindow::onThresholdChanged(int value) {
    m_logic.set_threshold_deg(value);
    m_thresholdValue->setText(QString::number(value) + QStringLiteral("°"));
    m_bubble->set_threshold_deg(value);
}

void MainWindow::onCalibrate() {
    m_logic.calibrate();
    saveCalibration();
    statusBar()->showMessage(QStringLiteral("已把当前姿态记为零点"), 3000);
}

void MainWindow::onDemoToggled(bool checked) {
    if (!m_imuMock) return;
    if (checked) {
        m_imuMock->set_demo_motion(true);
        m_demoOn = true;
    } else {
        takeOverMock();
    }
}

void MainWindow::onBubbleDragged(double pitch_deg, double roll_deg) {
    if (!m_imuMock) return;
    takeOverMock();
    m_mockTilt = {pitch_deg, roll_deg};
    m_imuMock->set_tilt(pitch_deg, roll_deg);
}

// 从自动晃动切到手动: 停脚本, 倾角停在脚本最后的位置, 不会跳
void MainWindow::takeOverMock() {
    if (!m_imuMock || !m_demoOn) return;
    m_imuMock->set_demo_motion(false);
    m_demoOn = false;
    if (m_demoCheck) m_demoCheck->setChecked(false);
    m_mockTilt = {m_logic.raw().pitch, m_logic.raw().roll};
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (!m_imuMock) {
        QMainWindow::keyPressEvent(event);
        return;
    }
    double dp = 0, dr = 0;
    switch (event->key()) {
    case Qt::Key_Up: dp = +kArrowStepDeg; break;
    case Qt::Key_Down: dp = -kArrowStepDeg; break;
    case Qt::Key_Right: dr = +kArrowStepDeg; break;
    case Qt::Key_Left: dr = -kArrowStepDeg; break;
    default: QMainWindow::keyPressEvent(event); return;
    }
    takeOverMock();
    m_mockTilt.pitch = std::clamp(m_mockTilt.pitch + dp, -kFullScaleDeg, kFullScaleDeg);
    m_mockTilt.roll = std::clamp(m_mockTilt.roll + dr, -kFullScaleDeg, kFullScaleDeg);
    m_imuMock->set_tilt(m_mockTilt.pitch, m_mockTilt.roll);
    event->accept();
}

// ── 校准持久化 ───────────────────────────────────────────────────────────────
level::Tilt MainWindow::loadCalibration() {
    QSettings s;
    return {s.value(QStringLiteral("calibration/pitch"), 0.0).toDouble(),
            s.value(QStringLiteral("calibration/roll"), 0.0).toDouble()};
}

void MainWindow::saveCalibration() {
    QSettings s;
    s.setValue(QStringLiteral("calibration/pitch"), m_logic.zero().pitch);
    s.setValue(QStringLiteral("calibration/roll"), m_logic.zero().roll);
}
