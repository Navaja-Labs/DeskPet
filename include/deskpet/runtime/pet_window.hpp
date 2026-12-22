#pragma once

#include "deskpet/config/config.hpp"
#include "deskpet/system/memory_guard.hpp"

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

namespace deskpet::runtime {

class PetWindow final : public QWidget {
public:
    explicit PetWindow(config::Settings settings, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void check_memory_pressure();

    config::Settings settings_;
    QTimer frame_timer_;
    QTimer memory_timer_;
    QElapsedTimer animation_clock_;
    system::MemoryPressureMonitor memory_monitor_{3U};
};

} // namespace deskpet::runtime
