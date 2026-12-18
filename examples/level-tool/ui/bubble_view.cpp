#include "ui/bubble_view.h"

#include <QColor>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kMargin = 8.0;  // 圆盘到控件边的留白
} // namespace

BubbleView::BubbleView(QWidget *parent) : QWidget(parent) {
    setMinimumSize(320, 320);
    setMouseTracking(true);
    setCursor(Qt::ArrowCursor);
}

void BubbleView::set_full_scale_deg(double deg) {
    m_full_scale = std::max(deg, 1.0);
    update();
}

void BubbleView::set_threshold_deg(double deg) {
    m_threshold = std::clamp(deg, 0.0, m_full_scale);
    update();
}

void BubbleView::set_tilt(double pitch_deg, double roll_deg) {
    m_pitch = pitch_deg;
    m_roll = roll_deg;
    update();
}

void BubbleView::set_alarming(bool on) {
    m_alarming = on;
    update();
}

void BubbleView::set_draggable(bool on) {
    m_draggable = on;
    setCursor(on ? Qt::SizeAllCursor : Qt::ArrowCursor);
}

double BubbleView::disc_radius() const {
    return std::min(width(), height()) / 2.0 - kMargin;
}

double BubbleView::bubble_radius() const {
    return std::max(12.0, disc_radius() * 0.09);
}

// 气泡往高处跑, 和真水平仪一致: 俯仰正 = 上沿翘 = 气泡往上 (y 减小),
// 横滚正 = 右边翘 = 气泡往右 (x 加大)。出圈就贴在圈边上。
QPointF BubbleView::bubble_center() const {
    const double r = disc_radius();
    const QPointF c = rect().center();
    double dx = (m_roll / m_full_scale) * r;
    double dy = -(m_pitch / m_full_scale) * r;
    const double d = std::hypot(dx, dy);
    const double max_d = r - bubble_radius();
    if (d > max_d && d > 0) {
        dx *= max_d / d;
        dy *= max_d / d;
    }
    return c + QPointF(dx, dy);
}

void BubbleView::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double r = disc_radius();
    const QPointF c = rect().center();
    const QColor alarming("#e74c3c");
    const QColor calm("#a6e3a1");

    // 底盘 + 外圈 (满量程)
    p.setPen(QPen(QColor("#313244"), 1));
    p.setBrush(QColor("#181825"));
    p.drawEllipse(c, r, r);

    // 十字线
    p.setPen(QPen(QColor("#45475a"), 1));
    p.setBrush(Qt::NoBrush);
    p.drawLine(QPointF(c.x() - r, c.y()), QPointF(c.x() + r, c.y()));
    p.drawLine(QPointF(c.x(), c.y() - r), QPointF(c.x(), c.y() + r));

    // 内圈 = 报警线
    const double thr_r = r * (m_threshold / m_full_scale);
    p.setPen(QPen(m_alarming ? alarming : calm, 2));
    p.drawEllipse(c, thr_r, thr_r);

    // 中心点
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#7f8c8d"));
    p.drawEllipse(c, 3.0, 3.0);

    // 气泡: 平时暖黄, 报警变红, 左上一个高光
    const QPointF bp = bubble_center();
    const double br = bubble_radius();
    const QColor fill = m_alarming ? alarming : QColor("#f9e2af");
    p.setBrush(fill);
    p.setPen(QPen(fill.darker(140), 1));
    p.drawEllipse(bp, br, br);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 110));
    p.drawEllipse(bp + QPointF(-br * 0.32, -br * 0.32), br * 0.3, br * 0.3);
}

void BubbleView::mousePressEvent(QMouseEvent *event) {
    if (m_draggable && event->button() == Qt::LeftButton) {
        emit_drag_at(event->position());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void BubbleView::mouseMoveEvent(QMouseEvent *event) {
    if (m_draggable && event->buttons() & Qt::LeftButton) {
        emit_drag_at(event->position());
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

// 鼠标位置反算倾角, 和 bubble_center 的正方向对齐
void BubbleView::emit_drag_at(const QPointF &pos) {
    const double r = disc_radius();
    if (r <= 0) return;
    const QPointF d = pos - rect().center();
    const double roll = std::clamp(d.x() / r, -1.0, 1.0) * m_full_scale;
    const double pitch = std::clamp(-d.y() / r, -1.0, 1.0) * m_full_scale;
    emit tiltDragged(pitch, roll);
}
