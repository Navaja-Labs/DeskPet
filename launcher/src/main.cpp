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
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QEasingCurve>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {

class Launcher final : public QWidget {
public:
    Launcher()
        : config_manager_(deskpet::config::ConfigManager::default_file_path()),
          settings_(config_manager_.load()), process_(this) {
        english_ = settings_.language == deskpet::config::Language::English;
        setWindowTitle("DeskPet");
        setMinimumSize(560, 510);
        resize(620, 560);
        setObjectName("launcher");
        build_ui();
        apply_style();

        connect(&process_, &QProcess::started, this, [this] {
            status_->setText(tr_text("DeskPet process is running", "El proceso de DeskPet está iniciado"));
            launch_->setEnabled(false);
            stop_->setEnabled(true);
        });
        connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
            status_->setText((english_ ? "DeskPet stopped (code " : "DeskPet detenido (código ") +
                             QString::number(code) + ")");
            launch_->setEnabled(true);
            stop_->setEnabled(false);
        });
        connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
            status_->setText(tr_text("Could not start DeskPet", "No se pudo iniciar DeskPet"));
            launch_->setEnabled(true);
            stop_->setEnabled(false);
        });

        show_previous_exit_notice();
        refresh_runtime_availability();
    }

private:
    deskpet::config::ConfigManager config_manager_;
    deskpet::config::Settings settings_;
    QProcess process_;
    bool english_{false};
    bool settings_open_{false};
    QLabel* status_{};
    QLabel* runtime_hint_{};
    QPushButton* launch_{};
    QPushButton* stop_{};
    QComboBox* fps_{};
    QComboBox* gpu_{};
    QCheckBox* steam_hide_{};
    QPushButton* save_{};
    QFrame* drawer_{};
    QToolButton* extras_{};
    QParallelAnimationGroup* drawer_animation_{};
    QString runtime_path_;

    QString tr_text(const char* en, const char* es) const {
        return english_ ? QString::fromUtf8(en) : QString::fromUtf8(es);
    }

    void build_ui() {
        auto* outer = new QHBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);

        auto* main = new QWidget;
        auto* root = new QVBoxLayout(main);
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

        extras_ = new QToolButton;
        extras_->setObjectName("extras");
        extras_->setText(tr_text("☰  Extras", "☰  Extras"));
        extras_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        extras_->setCursor(Qt::PointingHandCursor);
        header->addWidget(extras_);
        root->addLayout(header);

        auto* hero = new QFrame;
        hero->setObjectName("hero");
        auto* hero_layout = new QVBoxLayout(hero);
        hero_layout->setContentsMargins(22, 20, 22, 20);
        auto* welcome = new QLabel(tr_text("Your desktop, with a little company.",
                                            "Tu escritorio, con un poco de compañía."));
        welcome->setObjectName("heroTitle");
        auto* description = new QLabel(tr_text("Manage DeskPet from this native Linux application.",
                                                "Administra DeskPet desde esta aplicación nativa de Linux."));
        description->setObjectName("muted");
        description->setWordWrap(true);
        hero_layout->addWidget(welcome);
        hero_layout->addWidget(description);
        root->addWidget(hero);

        auto* runtime_card = new QFrame;
        runtime_card->setObjectName("card");
        auto* runtime_layout = new QVBoxLayout(runtime_card);
        runtime_layout->setContentsMargins(18, 16, 18, 16);
        auto* section = new QLabel(tr_text("RUNTIME", "ESTADO"));
        section->setObjectName("section");
        status_ = new QLabel(tr_text("Checking runtime…", "Comprobando el runtime…"));
        status_->setObjectName("status");
        runtime_hint_ = new QLabel;
        runtime_hint_->setObjectName("muted");
        runtime_hint_->setWordWrap(true);

        auto* actions = new QHBoxLayout;
        launch_ = new QPushButton(tr_text("Start DeskPet", "Iniciar DeskPet"));
        launch_->setObjectName("primary");
        stop_ = new QPushButton(tr_text("Stop", "Detener"));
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
        root->addStretch();
        outer->addWidget(main, 1);

        build_settings_drawer();
        outer->addWidget(drawer_);

        connect(extras_, &QToolButton::clicked, this, [this] { toggle_settings(); });
        connect(launch_, &QPushButton::clicked, this, [this] { start_runtime(); });
        connect(stop_, &QPushButton::clicked, this, [this] { process_.terminate(); });
        connect(save_, &QPushButton::clicked, this, [this] { save_settings(); });
    }

    void build_settings_drawer() {
        drawer_ = new QFrame;
        drawer_->setObjectName("drawer");
        drawer_->setMinimumWidth(0);
        drawer_->setMaximumWidth(0);
        auto* layout = new QVBoxLayout(drawer_);
        layout->setContentsMargins(20, 25, 20, 25);
        layout->setSpacing(16);

        auto* top = new QHBoxLayout;
        auto* title = new QLabel(tr_text("SETTINGS", "CONFIGURACIÓN"));
        title->setObjectName("drawerTitle");
        top->addWidget(title);
        top->addStretch();
        layout->addLayout(top);

        auto* intro = new QLabel(tr_text("Customize how DeskPet behaves on your desktop.",
                                         "Personaliza el comportamiento de DeskPet en tu escritorio."));
        intro->setObjectName("muted");
        intro->setWordWrap(true);
        layout->addWidget(intro);

        auto* performance = new QLabel(tr_text("PERFORMANCE", "RENDIMIENTO"));
        performance->setObjectName("section");
        layout->addWidget(performance);

        auto* fps_label = new QLabel(tr_text("Frame rate limit", "Límite de FPS"));
        fps_ = new QComboBox;
        for (const int value : {12, 18, 24, 30, 45, 60, 75})
            fps_->addItem(QString::number(value) + " FPS", value);
        fps_->setCurrentIndex(qMax(0, fps_->findData(settings_.fps)));
        layout->addWidget(fps_label);
        layout->addWidget(fps_);

        auto* gpu_label = new QLabel(tr_text("GPU resource profile", "Perfil de recursos de GPU"));
        gpu_ = new QComboBox;
        gpu_->addItem(tr_text("Automatic", "Automático"), "automatic");
        gpu_->addItem(tr_text("Efficient", "Eficiente"), "efficient");
        gpu_->addItem(tr_text("Balanced", "Equilibrado"), "balanced");
        gpu_->addItem(tr_text("Performance", "Rendimiento"), "performance");
        gpu_->addItem(tr_text("Disabled", "Desactivado"), "disabled");
        gpu_->setCurrentIndex(qMax(0, gpu_->findData(
            QString::fromStdString(deskpet::config::to_string(settings_.gpu_mode)))));
        layout->addWidget(gpu_label);
        layout->addWidget(gpu_);

        auto* behavior = new QLabel(tr_text("BEHAVIOR", "COMPORTAMIENTO"));
        behavior->setObjectName("section");
        layout->addWidget(behavior);
        steam_hide_ = new QCheckBox(tr_text("Hide the pet while a Steam game is running",
                                            "Ocultar la mascota mientras se ejecuta un juego de Steam"));
        steam_hide_->setChecked(settings_.hide_when_steam_game_running);
        layout->addWidget(steam_hide_);

        layout->addStretch();
        auto* note = new QLabel(tr_text("Changes are stored in your user configuration.",
                                        "Los cambios se guardan en tu configuración de usuario."));
        note->setObjectName("muted");
        note->setWordWrap(true);
        layout->addWidget(note);
        save_ = new QPushButton(tr_text("Save settings", "Guardar ajustes"));
        save_->setObjectName("primary");
        layout->addWidget(save_);

    }

    void toggle_settings() {
        settings_open_ = !settings_open_;
        if (drawer_animation_) {
            drawer_animation_->stop();
            drawer_animation_->deleteLater();
        }

        extras_->setText(settings_open_ ? tr_text("☰  Close extras", "☰  Cerrar extras")
                                        : tr_text("☰  Extras", "☰  Extras"));

        drawer_animation_ = new QParallelAnimationGroup(this);

        auto* panel_animation = new QPropertyAnimation(drawer_, "maximumWidth");
        panel_animation->setDuration(280);
        panel_animation->setStartValue(drawer_->maximumWidth());
        panel_animation->setEndValue(settings_open_ ? 320 : 0);
        panel_animation->setEasingCurve(QEasingCurve::InOutCubic);

        auto* window_animation = new QPropertyAnimation(this, "size");
        window_animation->setDuration(280);
        window_animation->setStartValue(size());
        window_animation->setEndValue(QSize(settings_open_ ? 940 : 620, height()));
        window_animation->setEasingCurve(QEasingCurve::InOutCubic);

        drawer_animation_->addAnimation(panel_animation);
        drawer_animation_->addAnimation(window_animation);
        drawer_animation_->start();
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
            QFrame#drawer { background: #171d29; border-left: 1px solid #303b50; }
            QLabel#drawerTitle { color: #f1f4fa; font-size: 13px; font-weight: 900; letter-spacing: 2px; }
            QLabel#status { font-size: 17px; font-weight: 700; color: #e9f4ef; padding-top: 4px; }
            QLabel#muted { color: #9aa5b8; font-size: 11px; }
            QPushButton { min-height: 36px; padding: 0 16px; border-radius: 8px; font-weight: 700; }
            QPushButton#primary { background: #8bd8b4; color: #10251d; border: none; }
            QPushButton#primary:hover { background: #a4e8c8; }
            QPushButton#primary:disabled { background: #43564f; color: #aab8b1; }
            QPushButton#secondary { background: #293244; color: #e7edf8; border: 1px solid #3a465d; }
            QPushButton#secondary:hover { background: #354158; }
            QToolButton#extras { background: #293244; color: #e7edf8; border: 1px solid #3a465d; border-radius: 8px; padding: 8px 12px; font-weight: 800; }
            QToolButton#extras:hover { background: #354158; }
            QComboBox { background: #222a39; border: 1px solid #3a465d; border-radius: 7px; padding: 8px 10px; min-width: 125px; color: #edf0f7; }
            QComboBox QAbstractItemView { background: #222a39; selection-background-color: #40516b; }
            QCheckBox { spacing: 9px; color: #dce2ec; }
            QCheckBox::indicator { width: 16px; height: 16px; }
        )");
    }

    void refresh_runtime_availability() {
        const QString sibling = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet");
        if (QFileInfo(sibling).isExecutable()) runtime_path_ = sibling;
        if (runtime_path_.isEmpty()) {
            const QString installed = QDir::home().filePath(".local/bin/deskpet");
            if (QFileInfo(installed).isExecutable()) runtime_path_ = installed;
        }
        if (runtime_path_.isEmpty()) runtime_path_ = QStandardPaths::findExecutable("deskpet");
        if (runtime_path_.isEmpty()) {
            status_->setText(tr_text("Runtime executable not found", "No se encontró el ejecutable del runtime"));
            runtime_hint_->setText(tr_text(
                "Install DeskPet first, or place the deskpet executable beside this launcher.",
                "Instala DeskPet primero o coloca el ejecutable deskpet junto a este launcher."));
            launch_->setEnabled(false);
        } else {
            status_->setText(tr_text("Runtime ready to start", "Runtime listo para iniciar"));
            runtime_hint_->setText(tr_text(
                "The pet window is still under development.",
                "La ventana de la mascota todavía está en desarrollo."));
        }
    }

    void show_previous_exit_notice() {
        const auto reason = deskpet::system::ShutdownNotice::consume(
            deskpet::system::ShutdownNotice::default_file_path());
        if (reason && *reason == "low_memory") {
            QMessageBox::warning(this,
                tr_text("DeskPet closed safely", "DeskPet se cerró de forma segura"),
                tr_text(
                    "DeskPet was closed because available system memory became critically low. Other applications were not stopped.",
                    "DeskPet se cerró porque la memoria disponible del sistema era demasiado baja. No se cerraron otras aplicaciones."));
        }
    }

    void start_runtime() {
        if (runtime_path_.isEmpty() || process_.state() != QProcess::NotRunning) return;
        process_.setProgram(runtime_path_);
        process_.setArguments({});
        process_.start();
    }

    void save_settings() {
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

        std::string error;
        if (config_manager_.save(settings_, &error)) {
            QMessageBox::information(this, "DeskPet",
                tr_text("Settings saved.", "Ajustes guardados."));
        } else {
            QMessageBox::critical(this, "DeskPet", QString::fromStdString(error));
        }
    }
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName("DeskPet");
    application.setOrganizationName("Navaja Labs");
    Launcher launcher;
    launcher.show();
    return application.exec();
}
