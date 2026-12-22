#include "deskpet/config/config_manager.hpp"
#include "deskpet/system/memory_guard.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QWidget>

#include <memory>

namespace {

class Launcher final : public QWidget {
public:
    Launcher()
        : config_manager_(deskpet::config::ConfigManager::default_file_path()),
          settings_(config_manager_.load()), process_(this) {
        const bool english = settings_.language == deskpet::config::Language::English;
        setWindowTitle("DeskPet Launcher");
        setMinimumSize(560, 510);
        resize(620, 560);
        setObjectName("launcher");
        build_ui(english);
        apply_style();
        connect(&process_, &QProcess::started, this, [this, english] {
            status_->setText(english ? "DeskPet process is running" : "El proceso de DeskPet está iniciado");
            launch_->setEnabled(false);
            stop_->setEnabled(true);
        });
        connect(&process_, &QProcess::finished, this, [this, english](int code, QProcess::ExitStatus) {
            status_->setText((english ? "DeskPet stopped (code " : "DeskPet detenido (código ") +
                             QString::number(code) + ")");
            launch_->setEnabled(true);
            stop_->setEnabled(false);
        });
        connect(&process_, &QProcess::errorOccurred, this, [this, english](QProcess::ProcessError) {
            status_->setText(english ? "Could not start DeskPet" : "No se pudo iniciar DeskPet");
            launch_->setEnabled(true);
            stop_->setEnabled(false);
        });
        show_previous_exit_notice(english);
        refresh_runtime_availability(english);
    }

private:
    deskpet::config::ConfigManager config_manager_;
    deskpet::config::Settings settings_;
    QProcess process_;
    QLabel* status_{};
    QLabel* runtime_hint_{};
    QPushButton* launch_{};
    QPushButton* stop_{};
    QComboBox* fps_{};
    QComboBox* gpu_{};
    QCheckBox* steam_hide_{};
    QPushButton* save_{};
    QString runtime_path_;

    void build_ui(bool english) {
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(30, 26, 30, 26);
        root->setSpacing(16);

        auto* header = new QHBoxLayout;
        auto* brand = new QLabel("DeskPet");
        brand->setObjectName("brand");
        auto* version = new QLabel("NATIVE DESKTOP COMPANION");
        version->setObjectName("eyebrow");
        auto* title_stack = new QVBoxLayout;
        title_stack->addWidget(brand);
        title_stack->addWidget(version);
        header->addLayout(title_stack);
        header->addStretch();
        auto* badge = new QLabel("LINUX • NATIVE");
        badge->setObjectName("badge");
        header->addWidget(badge);
        root->addLayout(header);

        auto* hero = new QFrame;
        hero->setObjectName("hero");
        auto* hero_layout = new QVBoxLayout(hero);
        hero_layout->setContentsMargins(22, 20, 22, 20);
        auto* welcome = new QLabel(english ? "Your desktop, with a little company." : "Tu escritorio, con un poco de compañía.");
        welcome->setObjectName("heroTitle");
        auto* description = new QLabel(english
            ? "Manage DeskPet from this native Linux application."
            : "Administra DeskPet desde esta aplicación nativa de Linux.");
        description->setObjectName("muted");
        description->setWordWrap(true);
        hero_layout->addWidget(welcome);
        hero_layout->addWidget(description);
        root->addWidget(hero);

        auto* runtime_card = new QFrame;
        runtime_card->setObjectName("card");
        auto* runtime_layout = new QVBoxLayout(runtime_card);
        runtime_layout->setContentsMargins(18, 16, 18, 16);
        auto* section = new QLabel(english ? "RUNTIME" : "ESTADO");
        section->setObjectName("section");
        status_ = new QLabel(english ? "Checking runtime…" : "Comprobando el runtime…");
        status_->setObjectName("status");
        runtime_hint_ = new QLabel;
        runtime_hint_->setObjectName("muted");
        runtime_hint_->setWordWrap(true);
        auto* actions = new QHBoxLayout;
        launch_ = new QPushButton(english ? "Start DeskPet" : "Iniciar DeskPet");
        launch_->setObjectName("primary");
        stop_ = new QPushButton(english ? "Stop" : "Detener");
        stop_->setObjectName("secondary");
        stop_->setEnabled(false);
        actions->addWidget(launch_);
        actions->addWidget(stop_);
        runtime_layout->addWidget(section);
        runtime_layout->addWidget(status_);
        runtime_layout->addWidget(runtime_hint_);
        runtime_layout->addSpacing(6);
        runtime_layout->addLayout(actions);
        root->addWidget(runtime_card);

        auto* settings_card = new QFrame;
        settings_card->setObjectName("card");
        auto* settings_layout = new QVBoxLayout(settings_card);
        settings_layout->setContentsMargins(18, 16, 18, 16);
        auto* settings_title = new QLabel(english ? "QUICK SETTINGS" : "AJUSTES RÁPIDOS");
        settings_title->setObjectName("section");
        settings_layout->addWidget(settings_title);

        auto* fps_row = new QHBoxLayout;
        auto* fps_label = new QLabel(english ? "Frame rate limit" : "Límite de FPS");
        fps_ = new QComboBox;
        for (const int value : {12, 18, 24, 30, 45, 60, 75}) fps_->addItem(QString::number(value), value);
        fps_->setCurrentIndex(qMax(0, fps_->findData(settings_.fps)));
        fps_row->addWidget(fps_label);
        fps_row->addStretch();
        fps_row->addWidget(fps_);
        settings_layout->addLayout(fps_row);

        auto* gpu_row = new QHBoxLayout;
        auto* gpu_label = new QLabel(english ? "GPU profile" : "Perfil de GPU");
        gpu_ = new QComboBox;
        gpu_->addItem(english ? "Automatic" : "Automático", "automatic");
        gpu_->addItem(english ? "Efficient" : "Eficiente", "efficient");
        gpu_->addItem(english ? "Balanced" : "Equilibrado", "balanced");
        gpu_->addItem(english ? "Performance" : "Rendimiento", "performance");
        gpu_->addItem(english ? "Disabled" : "Desactivado", "disabled");
        gpu_->setCurrentIndex(qMax(0, gpu_->findData(QString::fromStdString(deskpet::config::to_string(settings_.gpu_mode)))));
        gpu_row->addWidget(gpu_label);
        gpu_row->addStretch();
        gpu_row->addWidget(gpu_);
        settings_layout->addLayout(gpu_row);

        steam_hide_ = new QCheckBox(english ? "Hide the pet while a Steam game is running" : "Ocultar la mascota mientras se ejecuta un juego de Steam");
        steam_hide_->setChecked(settings_.hide_when_steam_game_running);
        settings_layout->addWidget(steam_hide_);

        auto* footer = new QHBoxLayout;
        auto* note = new QLabel(english ? "Changes are saved to your user configuration." : "Los cambios se guardan en tu configuración de usuario.");
        note->setObjectName("muted");
        save_ = new QPushButton(english ? "Save settings" : "Guardar ajustes");
        save_->setObjectName("secondary");
        footer->addWidget(note);
        footer->addStretch();
        footer->addWidget(save_);
        settings_layout->addLayout(footer);
        root->addWidget(settings_card);
        root->addStretch();

        connect(launch_, &QPushButton::clicked, this, [this, english] { start_runtime(english); });
        connect(stop_, &QPushButton::clicked, this, [this] { process_.terminate(); });
        connect(save_, &QPushButton::clicked, this, [this, english] { save_settings(english); });
    }

    void apply_style() {
        setStyleSheet(R"(
            QWidget#launcher { background: #10131b; color: #edf0f7; font-family: "Noto Sans"; }
            QLabel#brand { font-size: 29px; font-weight: 800; letter-spacing: 1px; color: #f4f6fb; }
            QLabel#eyebrow, QLabel#section { color: #8f9bb2; font-size: 10px; font-weight: 800; letter-spacing: 2px; }
            QLabel#badge { color: #9de4c2; background: #18382f; border: 1px solid #285c49; border-radius: 9px; padding: 7px 10px; font-size: 10px; font-weight: 800; }
            QFrame#hero { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #26364d,stop:1 #202638); border: 1px solid #35445c; border-radius: 16px; }
            QLabel#heroTitle { font-size: 21px; font-weight: 700; color: #ffffff; }
            QFrame#card { background: #191e2a; border: 1px solid #2b3343; border-radius: 14px; }
            QLabel#status { font-size: 17px; font-weight: 700; color: #e9f4ef; padding-top: 4px; }
            QLabel#muted { color: #9aa5b8; font-size: 11px; }
            QPushButton { min-height: 34px; padding: 0 16px; border-radius: 8px; font-weight: 700; }
            QPushButton#primary { background: #8bd8b4; color: #10251d; border: none; }
            QPushButton#primary:hover { background: #a4e8c8; }
            QPushButton#primary:disabled { background: #43564f; color: #aab8b1; }
            QPushButton#secondary { background: #293244; color: #e7edf8; border: 1px solid #3a465d; }
            QPushButton#secondary:hover { background: #354158; }
            QComboBox { background: #222a39; border: 1px solid #3a465d; border-radius: 7px; padding: 6px 10px; min-width: 125px; }
            QComboBox QAbstractItemView { background: #222a39; selection-background-color: #40516b; }
            QCheckBox { spacing: 9px; color: #dce2ec; }
            QCheckBox::indicator { width: 16px; height: 16px; }
        )");
    }

    void refresh_runtime_availability(bool english) {
        const QString sibling = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet");
        if (QFileInfo::isExecutable(sibling)) runtime_path_ = sibling;
        if (runtime_path_.isEmpty()) {
            const QString installed = QDir::home().filePath(".local/bin/deskpet");
            if (QFileInfo::isExecutable(installed)) runtime_path_ = installed;
        }
        if (runtime_path_.isEmpty()) runtime_path_ = QStandardPaths::findExecutable("deskpet");
        if (runtime_path_.isEmpty()) {
            status_->setText(english ? "Runtime executable not found" : "No se encontró el ejecutable del runtime");
            runtime_hint_->setText(english
                ? "Install DeskPet first, or place the deskpet executable beside this launcher."
                : "Instala DeskPet primero o coloca el ejecutable deskpet junto a este launcher.");
            launch_->setEnabled(false);
        } else {
            status_->setText(english ? "Runtime ready to start" : "Runtime listo para iniciar");
            runtime_hint_->setText(english
                ? "The current runtime is still the command-line foundation; the pet window is under development."
                : "El runtime actual todavía es la base de línea de comandos; la ventana de la mascota está en desarrollo.");
        }
    }

    void show_previous_exit_notice(bool english) {
        const auto reason = deskpet::system::ShutdownNotice::consume(
            deskpet::system::ShutdownNotice::default_file_path());
        if (reason && *reason == "low_memory") {
            QMessageBox::warning(this,
                english ? "DeskPet closed safely" : "DeskPet se cerró de forma segura",
                english
                    ? "DeskPet was closed because available system memory became critically low. Other applications were not stopped."
                    : "DeskPet se cerró porque la memoria disponible del sistema era demasiado baja. No se cerraron otras aplicaciones.");
        }
    }

    void start_runtime(bool english) {
        if (runtime_path_.isEmpty() || process_.state() != QProcess::NotRunning) return;
        process_.setProgram(runtime_path_);
        process_.setArguments({});
        process_.start();
        if (!process_.waitForStarted(2500)) {
            status_->setText(english ? "Could not start DeskPet" : "No se pudo iniciar DeskPet");
            runtime_hint_->setText(process_.errorString());
        }
    }

    void save_settings(bool english) {
        settings_.fps = fps_->currentData().toInt();
        const QString gpu_mode = gpu_->currentData().toString();
        if (gpu_mode == "efficient") settings_.gpu_mode = deskpet::config::GpuMode::Efficient;
        else if (gpu_mode == "balanced") settings_.gpu_mode = deskpet::config::GpuMode::Balanced;
        else if (gpu_mode == "performance") settings_.gpu_mode = deskpet::config::GpuMode::Performance;
        else if (gpu_mode == "disabled") settings_.gpu_mode = deskpet::config::GpuMode::Disabled;
        else settings_.gpu_mode = deskpet::config::GpuMode::Automatic;
        settings_.gpu_acceleration = settings_.gpu_mode != deskpet::config::GpuMode::Disabled;
        if (!settings_.gpu_acceleration) settings_.renderer = deskpet::config::Renderer::Software;
        settings_.hide_when_steam_game_running = steam_hide_->isChecked();
        QString message;
        std::string error;
        if (config_manager_.save(settings_, &error)) {
            message = english ? "Settings saved." : "Ajustes guardados.";
            QMessageBox::information(this, "DeskPet", message);
        } else {
            QMessageBox::critical(this, "DeskPet", QString::fromStdString(error));
        }
    }
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName("DeskPet Launcher");
    application.setOrganizationName("Navaja Labs");
    Launcher launcher;
    launcher.show();
    return application.exec();
}
