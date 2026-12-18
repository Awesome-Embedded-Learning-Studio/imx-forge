// 气泡圆盘: 一个圆加十字线, 内圈是报警阈值, 外圈是满量程, 气泡往高处跑。
// 纯自绘, 不依赖 Qt Charts。Mock 下可拖, 鼠标位置反算成倾角发出去。
#pragma once

#include <QPointF>
#include <QWidget>

class QMouseEvent;
class QPaintEvent;

class BubbleView : public QWidget {
    Q_OBJECT

  public:
    explicit BubbleView(QWidget *parent = nullptr);

    void set_full_scale_deg(double deg);      // 外圈对应多少度
    void set_threshold_deg(double deg);       // 内圈对应多少度
    void set_tilt(double pitch_deg, double roll_deg);
    void set_alarming(bool on);
    void set_draggable(bool on);              // Mock 下 true

  signals:
    void tiltDragged(double pitch_deg, double roll_deg);

  protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

  private:
    double disc_radius() const;
    double bubble_radius() const;
    QPointF bubble_center() const;
    void emit_drag_at(const QPointF &pos);

    double m_full_scale = 15.0;
    double m_threshold = 5.0;
    double m_pitch = 0.0;
    double m_roll = 0.0;
    bool m_alarming = false;
    bool m_draggable = false;
};
