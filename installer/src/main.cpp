#include "deskpet/config/config_manager.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QProgressDialog>
#include <QProcess>
#include <QStorageInfo>
#include <QTemporaryFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <QVersionNumber>
#include <QFileInfo>
#include <QScrollArea>
#include <QWidget>
#include <QVBoxLayout>
#include <QWizard>
#include <QWizardPage>
#include <QDialog>
#include <QDateTime>
#include <QStandardPaths>
#include <QTextStream>
#include <QSaveFile>
#include <QStringList>

#include <string>
#include <utility>

namespace {

QString xdgDataHome() {
    QString path = qEnvironmentVariable("XDG_DATA_HOME");
    if (path.isEmpty() || !QDir::isAbsolutePath(path))
        path = QDir::homePath() + "/.local/share";
    return QDir::cleanPath(path);
}

QString xdgConfigHome() {
    QString path = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (path.isEmpty() || !QDir::isAbsolutePath(path))
        path = QDir::homePath() + "/.config";
    return QDir::cleanPath(path);
}

void writeInstallerLog(const QString& level, const QString& message) {
    QString stateHome = qEnvironmentVariable("XDG_STATE_HOME");
    if (stateHome.isEmpty() || !QDir::isAbsolutePath(stateHome)) {
        stateHome = QDir::homePath() + "/.local/state";
    }
    const QString logDirectory = QDir(stateHome).filePath("deskpet");
    if (!QDir().mkpath(logDirectory)) return;

    const QString logPath = QDir(logDirectory).filePath("installer.log");
    if (QFileInfo(logPath).size() > 1024 * 1024) {
        QFile::remove(logPath + ".1");
        QFile::rename(logPath, logPath + ".1");
    }
    QFile logFile(logPath);
    if (!logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;

    QTextStream stream(&logFile);
    stream << QDateTime::currentDateTimeUtc().toString(Qt::ISODate)
           << " [" << level << "] " << message << Qt::endl;
}

using deskpet::config::AnimationQuality;
using deskpet::config::ConfigManager;
using deskpet::config::Language;
using deskpet::config::GpuMode;
using deskpet::config::MemoryProfile;
using deskpet::config::Renderer;
using deskpet::config::Settings;

enum class InstallerLanguage { Spanish, English };

struct Text final {
    QString title, language_prompt, next, back, cancel, welcome, welcome_body;
    QString destination, browse, options, autostart, gpu, renderer, software, gpu_renderer;
    QString fps, memory, low, balanced, high, animation, normal, random_appearance;
    QString notifications, summary, install, missing_runtime, install_failed, installed;
    QString desktop_name, desktop_comment, invalid_destination, config_failed, gpu_efficiency_note;
};

Text strings(InstallerLanguage language) {
    if (language == InstallerLanguage::English) {
        return {
            "DeskPet Setup", "Choose your language", "Next", "Back", "Cancel",
            "Welcome to DeskPet",
            "This wizard installs DeskPet for the current user. Administrator permissions are not required.",
            "Installation folder", "Browse…", "DeskPet settings",
            "Start DeskPet automatically when I log in",
            "Enable GPU acceleration", "Rendering backend", "Software", "GPU",
            "Target frame rate", "Memory profile", "Low", "Balanced", "High",
            "Animation quality", "Normal", "Show random appearances",
            "Enable notifications", "Ready to install", "Install",
            "The DeskPet runtime, native launcher, or uninstaller was not found next to this installer.",
            "Installation failed", "DeskPet was installed successfully.",
            "DeskPet", "A lightweight desktop companion",
            "Choose a valid installation folder.", "Could not save DeskPet settings.",
            "Automatic mode enables GPU acceleration only above 8 GiB of dedicated VRAM. Every GPU profile has a strict 30 MiB maximum memory budget. The renderer will enforce this ceiling when implemented; installer preferences are saved now."
        };
    }
    return {
        "Instalador de DeskPet", "Selecciona tu idioma", "Siguiente", "Atrás", "Cancelar",
        "Bienvenido a DeskPet",
        "Este asistente instala DeskPet para el usuario actual. No necesita permisos de administrador.",
        "Carpeta de instalación", "Examinar…", "Configuración de DeskPet",
        "Iniciar DeskPet automáticamente al iniciar sesión",
        "Activar aceleración por GPU", "Motor de renderizado", "Software", "GPU",
        "Límite de fotogramas", "Perfil de memoria", "Bajo", "Equilibrado", "Alto",
        "Calidad de animaciones", "Normal", "Mostrar apariciones aleatorias",
        "Activar notificaciones", "Todo está listo para instalar", "Instalar",
        "No se encontró deskpet, deskpet-launcher o deskpet-uninstaller junto al instalador.",
        "Error de instalación", "DeskPet se instaló correctamente.",
        "DeskPet", "Una mascota ligera para tu escritorio",
        "Selecciona una carpeta de instalación válida.", "No se pudo guardar la configuración de DeskPet.",
        "El modo automático activa la aceleración GPU solo por encima de 8 GiB de VRAM dedicada. Todos los perfiles tienen un límite estricto de 30 MiB de memoria gráfica. El futuro renderizador deberá respetar ese límite; por ahora se guardan las preferencias."
    };
}

InstallerLanguage detectedLanguage() {
    return QLocale::system().name().toLower().startsWith("en")
        ? InstallerLanguage::English : InstallerLanguage::Spanish;
}

class Installer final : public QWizard {
public:
    Installer() {
        setWizardStyle(QWizard::ModernStyle);
        setAttribute(Qt::WA_TranslucentBackground);
        setMinimumSize(720, 620);
        setStyleSheet(QStringLiteral(R"(
            QWizard {
                background: transparent;
                color: #edf2ff;
                font-family: "Noto Sans", "Segoe UI", sans-serif;
                font-size: 10pt;
            }
            QWizardPage {
                background: rgba(18, 24, 38, 238);
                color: #edf2ff;
                border: 1px solid rgba(148, 163, 184, 75);
                border-radius: 18px;
            }
            QLabel { color: #e7edf8; background: transparent; padding: 3px; }
            QWizardPage > QLabel { font-size: 11pt; }
            QLineEdit, QComboBox {
                color: #f8fafc;
                background: rgba(255, 255, 255, 15);
                border: 1px solid rgba(148, 163, 184, 105);
                border-radius: 9px;
                padding: 9px 11px;
                selection-background-color: #6478d3;
            }
            QLineEdit:focus, QComboBox:focus {
                border: 1px solid #8ea2ff;
                background: rgba(255, 255, 255, 23);
            }
            QComboBox::drop-down { border: 0; width: 28px; }
            QComboBox QAbstractItemView {
                color: #f8fafc; background: #202a3d;
                selection-background-color: #5268b8;
                border: 1px solid #52617d; outline: 0;
            }
            QCheckBox {
                color: #e7edf8; spacing: 9px; padding: 5px 3px;
                background: transparent;
            }
            QCheckBox::indicator {
                width: 17px; height: 17px; border-radius: 5px;
                border: 1px solid #71809c;
                background: rgba(255, 255, 255, 18);
            }
            QCheckBox::indicator:checked {
                background: #7188e8; border: 1px solid #aab8ff;
            }
            QPushButton {
                color: #f8fafc; background: rgba(99, 120, 210, 205);
                border: 1px solid rgba(173, 188, 255, 100);
                border-radius: 9px; padding: 9px 18px; min-width: 76px;
            }
            QPushButton:hover { background: rgba(119, 140, 232, 235); }
            QPushButton:pressed { background: rgba(74, 91, 166, 240); }
            QPushButton:disabled {
                color: #8791a5; background: rgba(90, 100, 120, 80);
                border-color: rgba(130, 140, 160, 45);
            }
            QScrollArea, QScrollArea > QWidget > QWidget {
                background: transparent; border: 0;
            }
            QScrollBar:vertical {
                background: rgba(255, 255, 255, 12);
                width: 9px; margin: 3px; border-radius: 4px;
            }
            QScrollBar::handle:vertical {
                background: rgba(150, 166, 210, 130);
                min-height: 28px; border-radius: 4px;
            }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )"));
        setOption(QWizard::NoBackButtonOnStartPage, true);
        setOption(QWizard::HaveCustomButton1, true);
        setButtonText(QWizard::CustomButton1, "Buscar actualizaciones");
        connect(button(QWizard::CustomButton1), &QAbstractButton::clicked, this, [this] { checkForUpdates(); });

        language_page_ = new QWizardPage;
        auto* language_layout = new QVBoxLayout(language_page_);
        language_prompt_ = new QLabel;
        language_layout->addWidget(language_prompt_);
        language_combo_ = new QComboBox;
        language_combo_->addItem("Español", static_cast<int>(InstallerLanguage::Spanish));
        language_combo_->addItem("English", static_cast<int>(InstallerLanguage::English));
        language_combo_->setCurrentIndex(detectedLanguage() == InstallerLanguage::English ? 1 : 0);
        language_layout->addWidget(language_combo_);
        language_layout->addStretch();
        addPage(language_page_);

        welcome_page_ = makePage(welcome_label_);
        destination_page_ = makePage(destination_label_);
        options_page_ = new QWizardPage;
        auto* options_outer = new QVBoxLayout(options_page_);
        options_label_ = new QLabel;
        options_label_->setWordWrap(true);
        options_outer->addWidget(options_label_);
        auto* options_scroll = new QScrollArea;
        options_scroll->setWidgetResizable(true);
        options_content_ = new QWidget;
        options_content_->setLayout(new QVBoxLayout);
        options_scroll->setWidget(options_content_);
        options_outer->addWidget(options_scroll);
        addPage(options_page_);
        summary_page_ = makePage(summary_label_);

        auto* destination_layout = qobject_cast<QVBoxLayout*>(destination_page_->layout());
        auto* path_row = new QHBoxLayout;
        path_edit_ = new QLineEdit(QDir::homePath() + "/.local/share/DeskPet");
        browse_button_ = new QPushButton;
        path_row->addWidget(path_edit_);
        path_row->addWidget(browse_button_);
        destination_layout->addLayout(path_row);
        connect(browse_button_, &QPushButton::clicked, this, [this] {
            const QString selected = QFileDialog::getExistingDirectory(
                this, strings(language()).destination, path_edit_->text());
            if (!selected.isEmpty()) path_edit_->setText(QDir(selected).filePath("DeskPet"));
        });
        connect(path_edit_, &QLineEdit::textChanged, this, [this] { updateSummary(); });

        auto* options_layout = qobject_cast<QVBoxLayout*>(options_content_->layout());
        autostart_check_ = new QCheckBox;
        gpu_check_ = new QCheckBox;
        renderer_combo_ = new QComboBox;
        gpu_mode_combo_ = new QComboBox;
        gpu_mode_combo_->addItem("Automatic", static_cast<int>(GpuMode::Automatic));
        gpu_mode_combo_->addItem("Efficient", static_cast<int>(GpuMode::Efficient));
        gpu_mode_combo_->addItem("Balanced", static_cast<int>(GpuMode::Balanced));
        gpu_mode_combo_->addItem("Performance", static_cast<int>(GpuMode::Performance));
        renderer_combo_->addItem("Software", static_cast<int>(Renderer::Software));
        renderer_combo_->addItem("GPU", static_cast<int>(Renderer::Gpu));
        fps_combo_ = new QComboBox;
        for (const int fps : {12, 18, 24, 30, 45, 60, 75}) {
            fps_combo_->addItem(QString::number(fps) + " FPS", fps);
        }
        fps_combo_->setCurrentIndex(fps_combo_->findData(24));

        memory_combo_ = new QComboBox;
        memory_combo_->addItem("Low", static_cast<int>(MemoryProfile::Low));
        memory_combo_->addItem("Balanced", static_cast<int>(MemoryProfile::Balanced));
        memory_combo_->addItem("High", static_cast<int>(MemoryProfile::High));
        memory_combo_->setCurrentIndex(memory_combo_->findData(static_cast<int>(MemoryProfile::Low)));

        animation_combo_ = new QComboBox;
        animation_combo_->addItem("Low", static_cast<int>(AnimationQuality::Low));
        animation_combo_->addItem("Normal", static_cast<int>(AnimationQuality::Normal));
        animation_combo_->addItem("High", static_cast<int>(AnimationQuality::High));
        animation_combo_->setCurrentIndex(animation_combo_->findData(static_cast<int>(AnimationQuality::Normal)));

        random_check_ = new QCheckBox;
        notifications_check_ = new QCheckBox;
        // Behavior, desktop integration and performance preferences.
        frequency_combo_ = new QComboBox;
        movement_combo_ = new QComboBox;
        duration_combo_ = new QComboBox;
        idle_combo_ = new QComboBox;
        edge_combo_ = new QComboBox;
        cpu_combo_ = new QComboBox;
        for (const auto& item : {std::pair<const char*, int>{"Rara", 0}, {"Normal", 1}, {"Frecuente", 2}}) frequency_combo_->addItem(item.first, item.second);
        for (const auto& item : {std::pair<const char*, int>{"Tranquilo", 0}, {"Normal", 1}, {"Activo", 2}}) movement_combo_->addItem(item.first, item.second);
        for (const int seconds : {5, 10, 20, 30}) duration_combo_->addItem(QString::number(seconds) + " s", seconds);
        for (const auto& item : {std::pair<const char*, int>{"Descansar", 0}, {"Explorar", 1}, {"Dormir", 2}}) idle_combo_->addItem(item.first, item.second);
        for (const auto& item : {std::pair<const char*, int>{"Cualquier borde", 0}, {"Izquierdo", 1}, {"Derecho", 2}, {"Arriba", 3}, {"Abajo", 4}}) edge_combo_->addItem(item.first, item.second);
        for (const auto& item : {std::pair<const char*, int>{"Reducido", 0}, {"Normal", 1}}) cpu_combo_->addItem(item.first, item.second);
        frequency_combo_->setCurrentIndex(1);
        movement_combo_->setCurrentIndex(1);
        duration_combo_->setCurrentIndex(1);
        idle_combo_->setCurrentIndex(0);
        edge_combo_->setCurrentIndex(0);
        cpu_combo_->setCurrentIndex(0);
        cursor_check_ = new QCheckBox;
        multiple_pets_check_ = new QCheckBox;
        multi_monitor_check_ = new QCheckBox;
        top_check_ = new QCheckBox;
        hide_fullscreen_check_ = new QCheckBox;
        pause_locked_check_ = new QCheckBox;
        background_check_ = new QCheckBox;
        power_saver_check_ = new QCheckBox;
        cursor_check_->setChecked(true);
        multi_monitor_check_->setChecked(true);
        top_check_->setChecked(true);
        hide_fullscreen_check_->setChecked(true);
        pause_locked_check_->setChecked(true);
        options_layout->addWidget(behavior_heading_ = new QLabel);
        options_layout->addWidget(frequency_label_ = new QLabel);
        options_layout->addWidget(frequency_combo_);
        options_layout->addWidget(movement_label_ = new QLabel);
        options_layout->addWidget(movement_combo_);
        options_layout->addWidget(duration_label_ = new QLabel);
        options_layout->addWidget(duration_combo_);
        options_layout->addWidget(idle_label_ = new QLabel);
        options_layout->addWidget(idle_combo_);
        options_layout->addWidget(cursor_check_);
        options_layout->addWidget(multiple_pets_check_);
        multiple_pets_note_ = new QLabel;
        multiple_pets_note_->setWordWrap(true);
        multiple_pets_note_->setStyleSheet("QLabel { color: #e7c98b; font-size: 9pt; padding: 2px 6px 8px 6px; }");
        multiple_pets_note_->setVisible(false);
        options_layout->addWidget(multiple_pets_note_);
        connect(multiple_pets_check_, &QCheckBox::toggled, multiple_pets_note_, &QWidget::setVisible);
        options_layout->addWidget(desktop_heading_ = new QLabel);
        options_layout->addWidget(edge_label_ = new QLabel);
        options_layout->addWidget(edge_combo_);
        options_layout->addWidget(multi_monitor_check_);
        options_layout->addWidget(top_check_);
        options_layout->addWidget(hide_fullscreen_check_);
        options_layout->addWidget(pause_locked_check_);
        options_layout->addWidget(performance_heading_ = new QLabel);
        options_layout->addWidget(cpu_label_ = new QLabel);
        options_layout->addWidget(cpu_combo_);
        options_layout->addWidget(background_check_);
        options_layout->addWidget(power_saver_check_);

        for (auto* combo : {frequency_combo_, movement_combo_, duration_combo_, idle_combo_, edge_combo_, cpu_combo_}) {
            connect(combo, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        }
        for (auto* check : {cursor_check_, multiple_pets_check_, multi_monitor_check_, top_check_,
                            hide_fullscreen_check_, pause_locked_check_, background_check_, power_saver_check_}) {
            connect(check, &QCheckBox::toggled, this, [this] { updateSummary(); });
        }

        renderer_label_ = new QLabel;
        fps_label_ = new QLabel;
        memory_label_ = new QLabel;
        animation_label_ = new QLabel;

        options_layout->addWidget(autostart_check_);
        options_layout->addWidget(gpu_check_);
        options_layout->addWidget(renderer_label_);
        options_layout->addWidget(renderer_combo_);
        gpu_efficiency_note_ = new QLabel;
        gpu_efficiency_note_->setWordWrap(true);
        gpu_efficiency_note_->setStyleSheet("QLabel { color: #aebbd2; font-size: 9pt; padding: 2px 6px 8px 6px; }");
        options_layout->addWidget(gpu_efficiency_note_);
        options_layout->addWidget(gpu_mode_combo_);
        options_layout->addWidget(fps_label_);
        options_layout->addWidget(fps_combo_);
        options_layout->addWidget(memory_label_);
        options_layout->addWidget(memory_combo_);
        options_layout->addWidget(animation_label_);
        options_layout->addWidget(animation_combo_);
        options_layout->addWidget(random_check_);
        options_layout->addWidget(notifications_check_);

        connect(gpu_check_, &QCheckBox::toggled, renderer_combo_, &QComboBox::setEnabled);
        connect(gpu_check_, &QCheckBox::toggled, gpu_mode_combo_, &QComboBox::setEnabled);
        connect(language_combo_, &QComboBox::currentIndexChanged, this, [this] { retranslate(); });
        connect(gpu_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(renderer_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(gpu_mode_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(fps_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(memory_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(animation_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(autostart_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(random_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(notifications_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });

        autostart_check_->setChecked(true);
        gpu_check_->setChecked(true);
        renderer_combo_->setCurrentIndex(renderer_combo_->findData(static_cast<int>(Renderer::Gpu)));
        random_check_->setChecked(true);
        notifications_check_->setChecked(false);
        retranslate();
    }

protected:
    void accept() override {
        if (!install()) return;
        if (!installed_launcher_path_.isEmpty() &&
            !QProcess::startDetached(installed_launcher_path_)) {
            writeInstallerLog("WARNING", "Installation succeeded, but the launcher could not be started automatically.");
        }
        QWizard::accept();
    }

private:
    QWizardPage* makePage(QLabel*& label) {
        auto* page = new QWizardPage;
        auto* layout = new QVBoxLayout(page);
        label = new QLabel;
        label->setWordWrap(true);
        layout->addWidget(label);
        layout->addStretch();
        addPage(page);
        return page;
    }

    InstallerLanguage language() const {
        return static_cast<InstallerLanguage>(language_combo_->currentData().toInt());
    }

    Settings selectedSettings() const {
        Settings settings = Settings::defaults();
        settings.language = language() == InstallerLanguage::English ? Language::English : Language::Spanish;
        settings.autostart = autostart_check_->isChecked();
        settings.gpu_mode = gpu_check_->isChecked() ? static_cast<GpuMode>(gpu_mode_combo_->currentData().toInt()) : GpuMode::Disabled;
        settings.gpu_acceleration = settings.gpu_mode != GpuMode::Disabled;
        settings.renderer = settings.gpu_acceleration ? static_cast<Renderer>(renderer_combo_->currentData().toInt()) : Renderer::Software;
        settings.fps = fps_combo_->currentData().toInt();
        settings.memory_profile = static_cast<MemoryProfile>(memory_combo_->currentData().toInt());
        settings.animation_quality = static_cast<AnimationQuality>(animation_combo_->currentData().toInt());
        settings.random_appearance = random_check_->isChecked();
        settings.notifications = notifications_check_->isChecked();
        settings.appearance_frequency = static_cast<deskpet::config::AppearanceFrequency>(frequency_combo_->currentData().toInt());
        settings.movement_style = static_cast<deskpet::config::MovementStyle>(movement_combo_->currentData().toInt());
        settings.visible_duration_seconds = duration_combo_->currentData().toInt();
        settings.idle_behavior = static_cast<deskpet::config::IdleBehavior>(idle_combo_->currentData().toInt());
        settings.cursor_interaction = cursor_check_->isChecked();
        settings.multiple_pets = multiple_pets_check_->isChecked();
        settings.screen_edge = static_cast<deskpet::config::ScreenEdge>(edge_combo_->currentData().toInt());
        settings.multi_monitor = multi_monitor_check_->isChecked();
        settings.always_on_top = top_check_->isChecked();
        settings.hide_fullscreen = hide_fullscreen_check_->isChecked();
        settings.pause_when_locked = pause_locked_check_->isChecked();
        settings.cpu_profile = static_cast<deskpet::config::CpuProfile>(cpu_combo_->currentData().toInt());
        settings.background_animations = background_check_->isChecked();
        settings.power_saver = power_saver_check_->isChecked();
        return settings;
    }

    QString settingText(bool enabled, const QString& yes, const QString& no) const {
        return enabled ? yes : no;
    }

    void updateSummary() {
        const Text t = strings(language());
        const Settings s = selectedSettings();
        const QString yes = language() == InstallerLanguage::English ? "Yes" : "Sí";
        const QString no = language() == InstallerLanguage::English ? "No" : "No";
        const auto memory_name = [this](MemoryProfile value) {
            const Text labels = strings(language());
            switch (value) {
            case MemoryProfile::Low: return labels.low;
            case MemoryProfile::Balanced: return labels.balanced;
            case MemoryProfile::High: return labels.high;
            }
            return labels.low;
        };
        const auto animation_name = [this](AnimationQuality value) {
            const Text labels = strings(language());
            switch (value) {
            case AnimationQuality::Low: return labels.low;
            case AnimationQuality::Normal: return labels.normal;
            case AnimationQuality::High: return labels.high;
            }
            return labels.normal;
        };
        QString summary = t.summary + "\n\n" + path_edit_->text() + "\n\n";
        summary += t.autostart + ": " + settingText(s.autostart, yes, no) + "\n";
        summary += t.gpu + ": " + settingText(s.gpu_acceleration, yes, no) + "\n";
        summary += (language() == InstallerLanguage::English ? "GPU profile: " : "Perfil GPU: ") + gpu_mode_combo_->currentText() + "\n";
        summary += (language() == InstallerLanguage::English ? "GPU memory ceiling: 30 MiB\n" : "Límite de memoria GPU: 30 MiB\n");
        summary += t.renderer + ": " + (s.renderer == Renderer::Gpu ? t.gpu_renderer : t.software) + "\n";
        summary += t.fps + ": " + QString::number(s.fps) + " FPS\n";
        summary += t.memory + ": " + memory_name(s.memory_profile) + "\n";
        summary += t.animation + ": " + animation_name(s.animation_quality) + "\n";
        summary += t.random_appearance + ": " + settingText(s.random_appearance, yes, no) + "\n";
        summary += t.notifications + ": " + settingText(s.notifications, yes, no);
        const bool english = language() == InstallerLanguage::English;
        summary += "\n\n";
        summary += english ? "Behavior: " : "Comportamiento: ";
        summary += frequency_combo_->currentText() + ", " + movement_combo_->currentText() + ", " +
                   duration_combo_->currentText() + ", " + idle_combo_->currentText();
        summary += "\n";
        summary += english ? "Cursor interaction: " : "Interacción con cursor: ";
        summary += settingText(cursor_check_->isChecked(), yes, no);
        summary += "\n";
        summary += english ? "Multiple pets: " : "Varias mascotas: ";
        summary += settingText(multiple_pets_check_->isChecked(), yes, no);
        summary += "\n\n";
        summary += english ? "Desktop: " : "Escritorio: ";
        summary += edge_combo_->currentText() + ", ";
        summary += english ? "multiple monitors=" : "varios monitores=";
        summary += settingText(multi_monitor_check_->isChecked(), yes, no);
        summary += "\n";
        summary += english ? "Always on top: " : "Siempre visible: ";
        summary += settingText(top_check_->isChecked(), yes, no);
        summary += "\n";
        summary += english ? "Hide in fullscreen: " : "Ocultar en pantalla completa: ";
        summary += settingText(hide_fullscreen_check_->isChecked(), yes, no);
        summary += "\n";
        summary += english ? "Pause when locked: " : "Pausar al bloquear: ";
        summary += settingText(pause_locked_check_->isChecked(), yes, no);
        summary += "\n\n";
        summary += english ? "Performance: " : "Rendimiento: ";
        summary += "CPU ";
        summary += cpu_combo_->currentText() + ", ";
        summary += english ? "background animations=" : "animaciones en segundo plano=";
        summary += settingText(background_check_->isChecked(), yes, no);
        summary += english ? ", power saving=" : ", ahorro de energía=";
        summary += settingText(power_saver_check_->isChecked(), yes, no);
        summary_label_->setText(summary);
    }

    void retranslate() {
        const Text t = strings(language());
        setWindowTitle(t.title);
        setButtonText(QWizard::CustomButton1, language() == InstallerLanguage::English ? "Check for updates" : "Buscar actualizaciones");
        setButtonText(QWizard::NextButton, t.next);
        setButtonText(QWizard::BackButton, t.back);
        setButtonText(QWizard::CancelButton, t.cancel);
        setButtonText(QWizard::FinishButton, t.install);
        language_page_->setTitle(t.language_prompt);
        language_prompt_->setText(t.language_prompt);
        welcome_page_->setTitle(t.welcome);
        welcome_label_->setText(t.welcome_body);
        destination_page_->setTitle(t.destination);
        destination_label_->setText(t.destination);
        browse_button_->setText(t.browse);
        options_page_->setTitle(t.options);
        options_label_->setText(t.options);
        autostart_check_->setText(t.autostart);
        gpu_check_->setText(t.gpu);
        renderer_label_->setText(t.renderer);
        gpu_efficiency_note_->setText(t.gpu_efficiency_note);
        multiple_pets_note_->setText(language() == InstallerLanguage::English
            ? "Warning: RAM usage may increase to approximately 40 MiB with 2 pets, 60 MiB with 3, and 80 MiB with 4."
            : "Advertencia: el consumo de RAM puede subir aproximadamente a 40 MiB con 2 mascotas, 60 MiB con 3 y 80 MiB con 4.");
        gpu_mode_combo_->setItemText(0, language() == InstallerLanguage::English ? "Automatic (> 8 GiB VRAM)" : "Automático (> 8 GiB de VRAM)");
        gpu_mode_combo_->setItemText(1, language() == InstallerLanguage::English ? "Efficient" : "Eficiente");
        gpu_mode_combo_->setItemText(2, language() == InstallerLanguage::English ? "Balanced" : "Equilibrado");
        gpu_mode_combo_->setItemText(3, language() == InstallerLanguage::English ? "Performance" : "Rendimiento");
        renderer_combo_->setItemText(0, t.software);
        renderer_combo_->setItemText(1, t.gpu_renderer);
        fps_label_->setText(t.fps);
        memory_label_->setText(t.memory);
        memory_combo_->setItemText(0, t.low);
        memory_combo_->setItemText(1, t.balanced);
        memory_combo_->setItemText(2, t.high);
        animation_label_->setText(t.animation);
        animation_combo_->setItemText(0, t.low);
        animation_combo_->setItemText(1, t.normal);
        animation_combo_->setItemText(2, t.high);
        random_check_->setText(t.random_appearance);
        notifications_check_->setText(t.notifications);
        behavior_heading_->setText(language() == InstallerLanguage::English ? "Behavior" : "Comportamiento");
        desktop_heading_->setText(language() == InstallerLanguage::English ? "Desktop integration" : "Integración con el escritorio");
        performance_heading_->setText(language() == InstallerLanguage::English ? "Performance" : "Rendimiento");
        frequency_label_->setText(language() == InstallerLanguage::English ? "Appearance frequency" : "Frecuencia de aparición");
        movement_label_->setText(language() == InstallerLanguage::English ? "Movement" : "Movimiento");
        duration_label_->setText(language() == InstallerLanguage::English ? "Visible duration" : "Tiempo visible");
        idle_label_->setText(language() == InstallerLanguage::English ? "Idle behavior" : "Comportamiento inactivo");
        edge_label_->setText(language() == InstallerLanguage::English ? "Appearance edge" : "Borde de aparición");
        cpu_label_->setText(language() == InstallerLanguage::English ? "CPU usage" : "Uso de CPU");
        cursor_check_->setText(language() == InstallerLanguage::English ? "Interact with cursor" : "Interactuar con el cursor");
        multiple_pets_check_->setText(language() == InstallerLanguage::English ? "Allow multiple pets" : "Permitir varias mascotas");
        multi_monitor_check_->setText(language() == InstallerLanguage::English ? "Support multiple monitors" : "Compatibilidad con varios monitores");
        top_check_->setText(language() == InstallerLanguage::English ? "Keep above other windows" : "Mantener sobre otras ventanas");
        hide_fullscreen_check_->setText(language() == InstallerLanguage::English ? "Hide in fullscreen" : "Ocultar en pantalla completa");
        pause_locked_check_->setText(language() == InstallerLanguage::English ? "Pause when screen is locked" : "Pausar al bloquear la pantalla");
        background_check_->setText(language() == InstallerLanguage::English ? "Allow background animations" : "Permitir animaciones en segundo plano");
        power_saver_check_->setText(language() == InstallerLanguage::English ? "Power saving mode" : "Modo ahorro de energía");
        frequency_combo_->setItemText(0, language() == InstallerLanguage::English ? "Rare" : "Rara");
        frequency_combo_->setItemText(2, language() == InstallerLanguage::English ? "Frequent" : "Frecuente");
        movement_combo_->setItemText(0, language() == InstallerLanguage::English ? "Calm" : "Tranquilo");
        movement_combo_->setItemText(2, language() == InstallerLanguage::English ? "Active" : "Activo");
        idle_combo_->setItemText(0, language() == InstallerLanguage::English ? "Rest" : "Descansar");
        idle_combo_->setItemText(1, language() == InstallerLanguage::English ? "Explore" : "Explorar");
        idle_combo_->setItemText(2, language() == InstallerLanguage::English ? "Sleep" : "Dormir");
        edge_combo_->setItemText(0, language() == InstallerLanguage::English ? "Any edge" : "Cualquier borde");
        edge_combo_->setItemText(1, language() == InstallerLanguage::English ? "Left" : "Izquierdo");
        edge_combo_->setItemText(2, language() == InstallerLanguage::English ? "Right" : "Derecho");
        edge_combo_->setItemText(3, language() == InstallerLanguage::English ? "Top" : "Arriba");
        edge_combo_->setItemText(4, language() == InstallerLanguage::English ? "Bottom" : "Abajo");
        cpu_combo_->setItemText(0, language() == InstallerLanguage::English ? "Reduced" : "Reducido");
        summary_page_->setTitle(t.summary);
        updateSummary();
    }

    void checkForUpdates() {
        writeInstallerLog("INFO", "Update check started.");
        const bool english = language() == InstallerLanguage::English;
        QNetworkAccessManager manager;
        QNetworkRequest request(QUrl("https://api.github.com/repos/Navaja-Labs/DeskPet/releases/latest"));
        request.setHeader(QNetworkRequest::UserAgentHeader, "DeskPet-Installer");
        request.setRawHeader("Accept", "application/vnd.github+json");
        QNetworkReply* reply = manager.get(request);
        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
        connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        timeout.start(12000);
        loop.exec();
        if (!reply->isFinished()) {
            reply->abort();
            reply->deleteLater();
            QMessageBox::warning(this, t_title(), english
                ? "The update check timed out. Please try again later."
                : "La comprobación agotó el tiempo de espera. Inténtalo más tarde.");
            return;
        }
        const auto network_error = reply->error();
        const QByteArray payload = reply->readAll();
        const int http_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (network_error != QNetworkReply::NoError || http_status != 200) {
            QMessageBox::information(this, english ? "DeskPet updates" : "Actualizaciones de DeskPet",
                english
                    ? "No published release was found, or GitHub could not be reached."
                    : "No se encontró una versión publicada o no fue posible conectar con GitHub.");
            return;
        }
        const QJsonDocument document = QJsonDocument::fromJson(payload);
        const QString latest_tag = document.object().value("tag_name").toString();
        const QString latest = latest_tag.startsWith('v') ? latest_tag.mid(1) : latest_tag;
        const QString current = QCoreApplication::applicationVersion();
        const auto latest_version = QVersionNumber::fromString(latest);
        const auto current_version = QVersionNumber::fromString(current);
        if (latest_version.isNull() || current_version.isNull()) {
            QMessageBox::warning(this, english ? "DeskPet updates" : "Actualizaciones de DeskPet",
                english ? "The release version information is invalid."
                        : "La información de versión publicada no es válida.");
            return;
        }
        const bool newer = QVersionNumber::compare(latest_version, current_version) > 0;
        QMessageBox::information(this, english ? "DeskPet updates" : "Actualizaciones de DeskPet",
            newer
                ? (english ? "A newer release is available: " : "Hay una versión más reciente: ") + latest_tag +
                  (english ? "\nDownload it from the official releases page."
                           : "\nDescárgala desde la página oficial de versiones.")
                : (english ? "DeskPet is up to date (" : "DeskPet está actualizado (") + current + ").");
    }

    QString t_title() const {
        return language() == InstallerLanguage::English ? "DeskPet Setup" : "Instalador de DeskPet";
    }

    bool install() {
        writeInstallerLog("INFO", "Installation started.");
        const Text t = strings(language());
        const QString source = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet");
        const QString uninstaller_source = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet-uninstaller");
        const QString launcher_source = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet-launcher");
        const QFileInfo source_info(source);
        const QFileInfo uninstaller_source_info(uninstaller_source);
        const QFileInfo launcher_source_info(launcher_source);
        if (!source_info.isFile() || !source_info.isReadable() || !source_info.isExecutable() ||
            !uninstaller_source_info.isFile() || !uninstaller_source_info.isReadable() ||
            !uninstaller_source_info.isExecutable() ||
            !launcher_source_info.isFile() || !launcher_source_info.isReadable() ||
            !launcher_source_info.isExecutable()) {
            writeInstallerLog("ERROR", "Runtime or uninstaller is missing, unreadable, or not executable.");
            QMessageBox::critical(this, t.title, t.missing_runtime);
            return false;
        }

        const QString destination = QDir::cleanPath(path_edit_->text().trimmed());
        const QString user_home = QDir::cleanPath(QDir::homePath());
        const bool inside_user_home = destination.startsWith(user_home + QDir::separator());
        if (destination.isEmpty() || destination == "/" || destination == user_home ||
            !inside_user_home || QFileInfo(destination).isFile() || QFileInfo(destination).isSymLink()) {
            writeInstallerLog("WARNING", "Rejected invalid or symbolic-link destination: " + destination);
            QMessageBox::warning(this, t.title, t.invalid_destination);
            return false;
        }

        // Preflight: verify the destination parent and available disk space before
        // touching an existing installation.
        QDir parent(QFileInfo(destination).absolutePath());
        if (!parent.exists() && !QDir().mkpath(parent.absolutePath())) {
            writeInstallerLog("ERROR", "Could not create destination parent: " + parent.absolutePath());
            QMessageBox::critical(this, t.install_failed,
                language() == InstallerLanguage::English
                    ? "The parent directory cannot be created."
                    : "No se puede crear el directorio contenedor.");
            return false;
        }
        const QFileInfo parent_info(parent.absolutePath());
        if (!parent_info.isDir() || !parent_info.isWritable()) {
            writeInstallerLog("ERROR", "Destination parent is not writable: " + parent.absolutePath());
            QMessageBox::critical(this, t.install_failed,
                language() == InstallerLanguage::English
                    ? "The destination is not writable."
                    : "No hay permisos de escritura en el destino.");
            return false;
        }
        const QStorageInfo storage(parent.absolutePath());
        if (storage.isValid() && storage.isReady() &&
            storage.bytesAvailable() < source_info.size() + uninstaller_source_info.size() + 2 * 1024 * 1024) {
            writeInstallerLog("ERROR", "Insufficient free disk space at: " + parent.absolutePath());
            QMessageBox::critical(this, t.install_failed,
                language() == InstallerLanguage::English
                    ? "Not enough free disk space."
                    : "No hay suficiente espacio libre en disco.");
            return false;
        }

        const QString target = QDir(destination).filePath("deskpet");
        const QString staged = target + ".new";
        const QString backup = target + ".backup";
        const QString uninstaller_target = QDir(destination).filePath("deskpet-uninstaller");
        const QString uninstaller_staged = uninstaller_target + ".new";
        const QString uninstaller_backup = uninstaller_target + ".backup";
        const QString launcher_target = QDir(destination).filePath("deskpet-launcher");
        const QString launcher_staged = launcher_target + ".new";
        const QString launcher_backup = launcher_target + ".backup";
        const QString applications = QDir(xdgDataHome()).filePath("applications");
        const QString autostart_dir = QDir(xdgConfigHome()).filePath("autostart");
        const QString desktop_file = QDir(applications).filePath("deskpet.desktop");
        const QString autostart_file = QDir(autostart_dir).filePath("deskpet.desktop");
        const QString marker_backup_path =
            QDir(destination).filePath("deskpet-installation.marker.backup");

        // Never discard recovery backups left by an interrupted installation.
        if (QFileInfo::exists(backup) || QFileInfo::exists(uninstaller_backup) ||
            QFileInfo::exists(launcher_backup) || QFileInfo::exists(marker_backup_path) ||
            QFileInfo::exists(staged) || QFileInfo::exists(uninstaller_staged) ||
            QFileInfo::exists(launcher_staged)) {
            writeInstallerLog("ERROR", "Recovery backup detected; refusing to overwrite it: " + destination);
            QMessageBox::critical(this, t.install_failed,
                language() == InstallerLanguage::English
                    ? "A recovery backup from an earlier installation was found. "
                      "No files were changed; inspect the .backup files before retrying."
                    : "Se encontró una copia de recuperación de una instalación anterior. "
                      "No se modificó ningún archivo; revisa los archivos .backup antes de continuar.");
            return false;
        }

        QProgressDialog progress(
            language() == InstallerLanguage::English ? "Preparing installation…" : "Preparando la instalación…",
            language() == InstallerLanguage::English ? "Cancel" : "Cancelar",
            0, 5, this);
        progress.setWindowTitle(t.title);
        progress.setWindowModality(Qt::WindowModal);
        progress.setMinimumDuration(0);
        progress.setValue(0);
        auto step = [&progress](int value, const QString& message) {
            progress.setLabelText(message);
            progress.setValue(value);
            QCoreApplication::processEvents();
            return !progress.wasCanceled();
        };
        auto fail = [this, &t](const QString& message) {
            writeInstallerLog("ERROR", message);
            QMessageBox::critical(this, t.install_failed, message);
            return false;
        };

        if (!step(1, language() == InstallerLanguage::English
                ? "Checking installation files…" : "Comprobando archivos de instalación…")) return false;

        if (!QDir().mkpath(destination)) {
            return fail(language() == InstallerLanguage::English
                ? "Could not create the installation directory."
                : "No se pudo crear el directorio de instalación.");
        }
        if (!step(2, language() == InstallerLanguage::English
                ? "Copying runtime…" : "Copiando el ejecutable…")) return false;
        if (!QFile::copy(source, staged)) {
            QFile::remove(staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not stage the runtime executable."
                : "No se pudo preparar el ejecutable.");
        }
        const QFileDevice::Permissions executable_permissions =
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
            QFileDevice::ReadGroup | QFileDevice::ExeGroup |
            QFileDevice::ReadOther | QFileDevice::ExeOther;
        if (!QFile::copy(uninstaller_source, uninstaller_staged) ||
            !QFile::setPermissions(uninstaller_staged, executable_permissions) ||
            !QFile::copy(launcher_source, launcher_staged) ||
            !QFile::setPermissions(launcher_staged, executable_permissions)) {
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not prepare the uninstaller component."
                : "No se pudo preparar el componente desinstalador.");
        }
        if (!QFile::setPermissions(staged, executable_permissions)) {
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not set runtime permissions."
                : "No se pudieron establecer los permisos del ejecutable.");
        }

        // Keep the previous runtime until the staged copy is ready. On any later
        // failure, restore it instead of leaving a half-updated installation.
        const bool had_previous = QFileInfo::exists(target);
        const bool had_uninstaller = QFileInfo::exists(uninstaller_target);
        const bool had_launcher = QFileInfo::exists(launcher_target);
        if (had_previous && !QFile::rename(target, backup)) {
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not back up the existing installation."
                : "No se pudo respaldar la instalación existente.");
        }
        if (had_uninstaller && !QFile::rename(uninstaller_target, uninstaller_backup)) {
            if (had_previous) QFile::rename(backup, target);
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not back up the previous uninstaller."
                : "No se pudo respaldar el desinstalador anterior.");
        }
        if (had_launcher && !QFile::rename(launcher_target, launcher_backup)) {
            if (had_previous) QFile::rename(backup, target);
            if (had_uninstaller) QFile::rename(uninstaller_backup, uninstaller_target);
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not back up the previous launcher."
                : "No se pudo respaldar el launcher anterior.");
        }
        if (!QFile::rename(staged, target)) {
            if (had_previous) QFile::rename(backup, target);
            if (had_uninstaller) QFile::rename(uninstaller_backup, uninstaller_target);
            if (had_launcher) QFile::rename(launcher_backup, launcher_target);
            QFile::remove(staged);
            QFile::remove(uninstaller_staged);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not activate the new runtime."
                : "No se pudo activar el nuevo ejecutable.");
        }

        if (!QFile::rename(uninstaller_staged, uninstaller_target)) {
            QFile::remove(target);
            if (had_previous) QFile::rename(backup, target);
            if (had_uninstaller) QFile::rename(uninstaller_backup, uninstaller_target);
            if (had_launcher) QFile::rename(launcher_backup, launcher_target);
            QFile::remove(launcher_staged);
            return fail(language() == InstallerLanguage::English
                ? "Could not activate the uninstaller."
                : "No se pudo activar el desinstalador.");
        }
        if (!QFile::rename(launcher_staged, launcher_target)) {
            QFile::remove(target);
            QFile::remove(uninstaller_target);
            if (had_previous) QFile::rename(backup, target);
            if (had_uninstaller) QFile::rename(uninstaller_backup, uninstaller_target);
            if (had_launcher) QFile::rename(launcher_backup, launcher_target);
            return fail(language() == InstallerLanguage::English
                ? "Could not activate the native launcher."
                : "No se pudo activar el launcher nativo.");
        }
        const QString marker_path = QDir(destination).filePath("deskpet-installation.marker");
        const QString marker_backup = marker_path + ".backup";
        const bool had_marker = QFileInfo::exists(marker_path);
        auto rollback_runtime = [&] {
            QFile::remove(target);
            QFile::remove(uninstaller_target);
            QFile::remove(launcher_target);
            QFile::remove(marker_path);
            if (had_previous) QFile::rename(backup, target);
            if (had_uninstaller) QFile::rename(uninstaller_backup, uninstaller_target);
            if (had_launcher) QFile::rename(launcher_backup, launcher_target);
            if (had_marker) QFile::rename(marker_backup, marker_path);
        };

        // A marker lets the uninstaller distinguish a DeskPet installation
        // from an arbitrary folder that happens to contain a file named deskpet.
        if (had_marker && !QFile::rename(marker_path, marker_backup)) {
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not back up the existing installation marker."
                : "No se pudo respaldar el marcador de instalación existente.");
        }
        QSaveFile marker(marker_path);
        const QByteArray marker_contents =
            QByteArray("DeskPet installation\nVersion=0.1.0\n");
        if (!marker.open(QIODevice::WriteOnly) ||
            marker.write(marker_contents) != marker_contents.size() ||
            !marker.commit()) {
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not write the installation verification marker."
                : "No se pudo crear el marcador de verificación de la instalación.");
        }

        if (!step(3, language() == InstallerLanguage::English
                ? "Saving preferences…" : "Guardando preferencias…")) {
            rollback_runtime();
            return false;
        }
        ConfigManager config_manager(ConfigManager::default_file_path());
        std::string config_error;
        if (!config_manager.save(selectedSettings(), &config_error)) {
            rollback_runtime();
            return fail(t.config_failed + "\n" + QString::fromStdString(config_error));
        }

        if (!step(4, language() == InstallerLanguage::English
                ? "Creating application shortcuts…" : "Creando accesos de aplicación…")) {
            rollback_runtime();
            return false;
        }
        if (!QDir().mkpath(applications)) {
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not create the application menu directory."
                : "No se pudo crear el directorio del menú de aplicaciones.");
        }
        const QString desktop_contents =
            "[Desktop Entry]\nType=Application\nName=" + t.desktop_name +
            "\nComment=" + t.desktop_comment + "\nExec=\"" + launcher_target +
            "\"\nTerminal=false\nCategories=Utility;\n";
        QTemporaryFile desktop_temp(QDir(applications).filePath(".deskpet-desktop-XXXXXX"));
        desktop_temp.setAutoRemove(false);
        if (!desktop_temp.open() || desktop_temp.write(desktop_contents.toUtf8()) < 0) {
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not write the application shortcut."
                : "No se pudo escribir el acceso del menú.");
        }
        const QString desktop_temp_name = desktop_temp.fileName();
        desktop_temp.close();
        QFile::remove(desktop_file);
        if (!QFile::rename(desktop_temp_name, desktop_file)) {
            QFile::remove(desktop_temp_name);
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not activate the application shortcut."
                : "No se pudo activar el acceso del menú.");
        }

        const QString uninstall_contents =
            QStringLiteral("[Desktop Entry]\nType=Application\nName=Uninstall DeskPet\n"
                           "Comment=Remove DeskPet from this user account\nExec=\"%1\"\n"
                           "Terminal=false\nCategories=Utility;\n").arg(uninstaller_target);
        QFile uninstall_entry(QDir(applications).filePath("deskpet-uninstall.desktop"));
        if (!uninstall_entry.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
            uninstall_entry.write(uninstall_contents.toUtf8()) < 0) {
            rollback_runtime();
            return fail(language() == InstallerLanguage::English
                ? "Could not create the uninstaller shortcut."
                : "No se pudo crear el acceso del desinstalador.");
        }
        uninstall_entry.close();

        if (autostart_check_->isChecked()) {
            if (!QDir().mkpath(autostart_dir)) {
                rollback_runtime();
                return fail(language() == InstallerLanguage::English
                    ? "Could not create the autostart directory."
                    : "No se pudo crear el directorio de inicio automático.");
            }
            QFile::remove(autostart_file);
            QFile autostart(autostart_file);
            if (!autostart.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
                autostart.write(desktop_contents.toUtf8()) < 0) {
                rollback_runtime();
                return fail(language() == InstallerLanguage::English
                    ? "Could not configure autostart."
                    : "No se pudo configurar el inicio automático.");
            }
        } else {
            QFile::remove(autostart_file);
        }

        if (!step(5, language() == InstallerLanguage::English
                ? "Finishing…" : "Finalizando…")) {
            rollback_runtime();
            return false;
        }
        QFile::remove(backup);
        QFile::remove(uninstaller_backup);
        QFile::remove(launcher_backup);
        QFile::remove(marker_backup);
        progress.close();
        writeInstallerLog("INFO", "Installation completed successfully at: " + destination);
        installed_launcher_path_ = launcher_target;
        return true;
    }

    QWizardPage* language_page_{};
    QWizardPage* welcome_page_{};
    QWizardPage* destination_page_{};
    QWizardPage* options_page_{};
    QWizardPage* summary_page_{};
    QComboBox* language_combo_{};
    QLabel* language_prompt_{};
    QLabel* welcome_label_{};
    QLabel* destination_label_{};
    QLabel* options_label_{};
    QLabel* summary_label_{};
    QLabel* renderer_label_{};
    QLabel* gpu_efficiency_note_{};
    QLabel* multiple_pets_note_{};
    QLabel* fps_label_{};
    QLabel* memory_label_{};
    QLabel* animation_label_{};
    QLineEdit* path_edit_{};
    QWidget* options_content_{};
    QPushButton* browse_button_{};
    QCheckBox* autostart_check_{};
    QCheckBox* gpu_check_{};
    QComboBox* renderer_combo_{};
    QComboBox* gpu_mode_combo_{};
    QComboBox* fps_combo_{};
    QComboBox* memory_combo_{};
    QComboBox* animation_combo_{};
    QCheckBox* random_check_{};
    QCheckBox* notifications_check_{};
    QLabel *behavior_heading_{}, *desktop_heading_{}, *performance_heading_{};
    QLabel *frequency_label_{}, *movement_label_{}, *duration_label_{}, *idle_label_{}, *edge_label_{}, *cpu_label_{};
    QComboBox *frequency_combo_{}, *movement_combo_{}, *duration_combo_{}, *idle_combo_{}, *edge_combo_{}, *cpu_combo_{};
    QCheckBox *cursor_check_{}, *multiple_pets_check_{}, *multi_monitor_check_{}, *top_check_{};
    QCheckBox *hide_fullscreen_check_{}, *pause_locked_check_{}, *background_check_{}, *power_saver_check_{};
    QString installed_launcher_path_;
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DeskPet Installer");
    QCoreApplication::setApplicationVersion("0.1.0");
    Installer installer;
    return installer.exec() == QDialog::Accepted ? 0 : 1;
}
