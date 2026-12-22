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
#include <QScrollArea>
#include <QWidget>
#include <QVBoxLayout>
#include <QWizard>
#include <QWizardPage>
#include <QDialog>

#include <string>
#include <utility>

namespace {

using deskpet::config::AnimationQuality;
using deskpet::config::ConfigManager;
using deskpet::config::Language;
using deskpet::config::MemoryProfile;
using deskpet::config::Renderer;
using deskpet::config::Settings;

enum class InstallerLanguage { Spanish, English };

struct Text final {
    QString title, language_prompt, next, back, cancel, welcome, welcome_body;
    QString destination, browse, options, autostart, gpu, renderer, software, gpu_renderer;
    QString fps, memory, low, balanced, high, animation, normal, random_appearance;
    QString notifications, summary, install, missing_runtime, install_failed, installed;
    QString desktop_name, desktop_comment, invalid_destination, config_failed;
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
            "The DeskPet runtime (deskpet) was not found next to this installer.",
            "Installation failed", "DeskPet was installed successfully.",
            "DeskPet", "A lightweight desktop companion",
            "Choose a valid installation folder.", "Could not save DeskPet settings."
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
        "No se encontró el ejecutable deskpet junto al instalador.",
        "Error de instalación", "DeskPet se instaló correctamente.",
        "DeskPet", "Una mascota ligera para tu escritorio",
        "Selecciona una carpeta de instalación válida.", "No se pudo guardar la configuración de DeskPet."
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
        setMinimumSize(650, 560);
        setOption(QWizard::NoBackButtonOnStartPage, true);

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
        options_layout->addWidget(new QLabel("Comportamiento / Behavior"));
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
        options_layout->addWidget(new QLabel("Escritorio / Desktop"));
        options_layout->addWidget(edge_label_ = new QLabel);
        options_layout->addWidget(edge_combo_);
        options_layout->addWidget(multi_monitor_check_);
        options_layout->addWidget(top_check_);
        options_layout->addWidget(hide_fullscreen_check_);
        options_layout->addWidget(pause_locked_check_);
        options_layout->addWidget(new QLabel("Rendimiento / Performance"));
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
        options_layout->addWidget(fps_label_);
        options_layout->addWidget(fps_combo_);
        options_layout->addWidget(memory_label_);
        options_layout->addWidget(memory_combo_);
        options_layout->addWidget(animation_label_);
        options_layout->addWidget(animation_combo_);
        options_layout->addWidget(random_check_);
        options_layout->addWidget(notifications_check_);

        connect(gpu_check_, &QCheckBox::toggled, renderer_combo_, &QComboBox::setEnabled);
        connect(language_combo_, &QComboBox::currentIndexChanged, this, [this] { retranslate(); });
        connect(gpu_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(renderer_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(fps_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(memory_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(animation_combo_, &QComboBox::currentIndexChanged, this, [this] { updateSummary(); });
        connect(autostart_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(random_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });
        connect(notifications_check_, &QCheckBox::toggled, this, [this] { updateSummary(); });

        autostart_check_->setChecked(true);
        gpu_check_->setChecked(false);
        renderer_combo_->setCurrentIndex(renderer_combo_->findData(static_cast<int>(Renderer::Software)));
        random_check_->setChecked(true);
        notifications_check_->setChecked(false);
        retranslate();
    }

protected:
    void accept() override {
        if (install()) QWizard::accept();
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
        settings.gpu_acceleration = gpu_check_->isChecked();
        settings.renderer = settings.gpu_acceleration
            ? static_cast<Renderer>(renderer_combo_->currentData().toInt()) : Renderer::Software;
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

    bool install() {
        const Text t = strings(language());
        const QString source = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet");
        if (!QFileInfo(source).isFile()) {
            QMessageBox::critical(this, t.title, t.missing_runtime);
            return false;
        }

        const QString destination = QDir::cleanPath(path_edit_->text().trimmed());
        if (destination.isEmpty() || QFileInfo(destination).isFile()) {
            QMessageBox::warning(this, t.title, t.invalid_destination);
            return false;
        }

        if (!QDir().mkpath(destination)) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }

        const QString target = QDir(destination).filePath("deskpet");
        if (QFile::exists(target) && !QFile::remove(target)) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }
        if (!QFile::copy(source, target)) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }
        QFile::setPermissions(target, QFile::permissions(source));

        ConfigManager config_manager(ConfigManager::default_file_path());
        std::string config_error;
        if (!config_manager.save(selectedSettings(), &config_error)) {
            QMessageBox::critical(this, t.install_failed,
                t.config_failed + "\n" + QString::fromStdString(config_error));
            return false;
        }

        const QString applications = QDir::homePath() + "/.local/share/applications";
        const QString autostart_dir = QDir::homePath() + "/.config/autostart";
        if (!QDir().mkpath(applications)) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }

        const QString desktop_contents =
            "[Desktop Entry]\nType=Application\nName=" + t.desktop_name +
            "\nComment=" + t.desktop_comment + "\nExec=\"" + target +
            "\"\nTerminal=false\nCategories=Utility;\n";
        const QString desktop_file = QDir(applications).filePath("deskpet.desktop");
        QFile desktop(desktop_file);
        if (!desktop.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
            desktop.write(desktop_contents.toUtf8()) < 0) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }
        desktop.close();

        const QString autostart_file = QDir(autostart_dir).filePath("deskpet.desktop");
        if (autostart_check_->isChecked()) {
            if (!QDir().mkpath(autostart_dir)) {
                QMessageBox::critical(this, t.install_failed, t.install_failed);
                return false;
            }
            QFile autostart(autostart_file);
            if (!autostart.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
                autostart.write(desktop_contents.toUtf8()) < 0) {
                QMessageBox::critical(this, t.install_failed, t.install_failed);
                return false;
            }
        } else {
            QFile::remove(autostart_file);
        }

        QMessageBox::information(this, t.title, t.installed);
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
    QLabel* fps_label_{};
    QLabel* memory_label_{};
    QLabel* animation_label_{};
    QLineEdit* path_edit_{};
    QWidget* options_content_{};
    QPushButton* browse_button_{};
    QCheckBox* autostart_check_{};
    QCheckBox* gpu_check_{};
    QComboBox* renderer_combo_{};
    QComboBox* fps_combo_{};
    QComboBox* memory_combo_{};
    QComboBox* animation_combo_{};
    QCheckBox* random_check_{};
    QCheckBox* notifications_check_{};
    QLabel *frequency_label_{}, *movement_label_{}, *duration_label_{}, *idle_label_{}, *edge_label_{}, *cpu_label_{};
    QComboBox *frequency_combo_{}, *movement_combo_{}, *duration_combo_{}, *idle_combo_{}, *edge_combo_{}, *cpu_combo_{};
    QCheckBox *cursor_check_{}, *multiple_pets_check_{}, *multi_monitor_check_{}, *top_check_{};
    QCheckBox *hide_fullscreen_check_{}, *pause_locked_check_{}, *background_check_{}, *power_saver_check_{};
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DeskPet Installer");
    Installer installer;
    return installer.exec() == QDialog::Accepted ? 0 : 1;
}
