#include "deskpet/runtime/pet_window.hpp"

#include "deskpet/system/memory_guard.hpp"

#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QScreen>

#include <algorithm>
#include <cmath>

namespace deskpet::runtime {
namespace {
constexpr int window_width = 240;
constexpr int window_height = 190;
}

PetWindow::PetWindow(config::Settings settings, QWidget* parent)
    : QWidget(parent), settings_(settings) {
    setWindowTitle(QStringLiteral("DeskPet"));

    // Keep the mascot above normal application windows. The input-transparent
    // flag lets mouse/keyboard input pass straight through to the application
    // underneath instead of being intercepted by this overlay.
    setWindowFlags(Qt::Tool
                   | Qt::FramelessWindowHint
                   | Qt::WindowStaysOnTopHint
                   | Qt::WindowDoesNotAcceptFocus
                   | Qt::WindowTransparentForInput);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);
    resize(window_width, window_height);

    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect area = screen->availableGeometry();
        move(area.right() - width() - 24, area.bottom() - height() - 24);
    }

    animation_clock_.start();
    const int fps = std::clamp(settings_.fps, 12, 75);
    frame_timer_.setTimerType(Qt::PreciseTimer);
    frame_timer_.setInterval(std::max(1, 1000 / fps));
    connect(&frame_timer_, &QTimer::timeout, this, qOverload<>(&PetWindow::update));
    frame_timer_.start();

    memory_timer_.setInterval(2000);
    connect(&memory_timer_, &QTimer::timeout, this, [this] { check_memory_pressure(); });
    memory_timer_.start();
}

void PetWindow::check_memory_pressure() {
    const auto snapshot = system::MemoryPressureMonitor::read_system_memory();
    if (!memory_monitor_.observe(snapshot)) {
        return;
    }

    std::string error;
    (void)system::ShutdownNotice::write_low_memory(
        system::ShutdownNotice::default_file_path(), &error);
    QGuiApplication::quit();
}

void PetWindow::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Temporary vector test mascot: this validates the transparent desktop
    // surface and animation loop before the production fox assets arrive.
    const qreal phase = static_cast<qreal>(animation_clock_.elapsed()) / 1000.0;
    const qreal bob = settings_.power_saver
        ? 0.0 : 2.5 * std::sin(phase * 2.2);
    painter.translate(0.0, bob);

    QPainterPath shadow;
    shadow.addEllipse(QRectF(49.0, 157.0, 142.0, 13.0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(8, 12, 18, 65));
    painter.drawPath(shadow);

    QPainterPath tail;
    tail.moveTo(157.0, 121.0);
    tail.cubicTo(199.0, 110.0, 208.0, 145.0, 183.0, 153.0);
    tail.cubicTo(173.0, 156.0, 164.0, 147.0, 157.0, 139.0);
    tail.closeSubpath();
    painter.setBrush(QColor(190, 91, 42));
    painter.drawPath(tail);
    painter.setBrush(QColor(245, 224, 197));
    painter.drawEllipse(QRectF(177.0, 139.0, 19.0, 12.0));

    QPainterPath body;
    body.addRoundedRect(QRectF(57.0, 105.0, 112.0, 49.0), 22.0, 22.0);
    painter.setBrush(QColor(205, 105, 48));
    painter.drawPath(body);

    painter.setBrush(QColor(238, 225, 207));
    painter.drawEllipse(QRectF(91.0, 119.0, 61.0, 31.0));

    painter.setBrush(QColor(184, 82, 36));
    painter.drawRoundedRect(QRectF(72.0, 139.0, 24.0, 22.0), 9.0, 9.0);
    painter.drawRoundedRect(QRectF(139.0, 139.0, 24.0, 22.0), 9.0, 9.0);

    QPainterPath left_ear;
    left_ear.moveTo(79.0, 72.0);
    left_ear.lineTo(83.0, 25.0);
    left_ear.lineTo(111.0, 65.0);
    left_ear.closeSubpath();
    QPainterPath right_ear;
    right_ear.moveTo(126.0, 64.0);
    right_ear.lineTo(157.0, 24.0);
    right_ear.lineTo(159.0, 82.0);
    right_ear.closeSubpath();
    painter.setBrush(QColor(190, 86, 38));
    painter.drawPath(left_ear);
    painter.drawPath(right_ear);
    painter.setBrush(QColor(247, 185, 145));
    painter.drawEllipse(QRectF(88.0, 45.0, 13.0, 22.0));
    painter.drawEllipse(QRectF(143.0, 44.0, 12.0, 23.0));

    painter.setBrush(QColor(216, 119, 55));
    painter.drawEllipse(QRectF(69.0, 54.0, 100.0, 91.0));
    painter.setBrush(QColor(245, 226, 204));
    painter.drawEllipse(QRectF(91.0, 91.0, 61.0, 42.0));

    painter.setBrush(QColor(35, 31, 29));
    painter.drawEllipse(QRectF(94.0, 88.0, 8.0, 10.0));
    painter.drawEllipse(QRectF(143.0, 88.0, 8.0, 10.0));
    painter.setBrush(QColor(42, 35, 32));
    painter.drawEllipse(QRectF(117.0, 111.0, 10.0, 7.0));

    painter.setPen(QPen(QColor(255, 255, 255, 150), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(5.5, 5.5, 229.0, 179.0), 18.0, 18.0);
}

} // namespace deskpet::runtime
