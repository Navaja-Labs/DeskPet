#include "deskpet/config/config_manager.hpp"
#include "deskpet/system/memory_guard.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QEasingCurve>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QStandardPaths>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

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
    QPushButton* save_{};
    QFrame* drawer_{};
    QToolButton* extras_{};
    QParallelAnimationGroup* drawer_animation_{};
    QHash<QString, QComboBox*> combos_;
    QHash<QString, QCheckBox*> checks_;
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

    void add_section(QVBoxLayout* layout, const char* en, const char* es) {
        auto* label = new QLabel(tr_text(en, es));
        label->setObjectName("section");
        layout->addWidget(label);
    }

    QComboBox* add_combo(QVBoxLayout* layout, const QString& key, const char* en, const char* es,
                         const QList<QPair<QString, int>>& items, int selected) {
        auto* label = new QLabel(tr_text(en, es));
        label->setObjectName("settingLabel");
        auto* combo = new QComboBox;
        for (const auto& item : items) combo->addItem(item.first, item.second);
        const int index = combo->findData(selected);
        combo->setCurrentIndex(index >= 0 ? index : 0);
        layout->addWidget(label);
        layout->addWidget(combo);
        combos_.insert(key, combo);
        return combo;
    }

    QCheckBox* add_check(QVBoxLayout* layout, const QString& key, const char* en, const char* es,
                         bool checked) {
        auto* check = new QCheckBox(tr_text(en, es));
        check->setChecked(checked);
        layout->addWidget(check);
        checks_.insert(key, check);
        return check;
    }

    void build_settings_drawer() {
        drawer_ = new QFrame;
        drawer_->setObjectName("drawer");
        drawer_->setMinimumWidth(0);
        drawer_->setMaximumWidth(0);
        auto* panel_layout = new QVBoxLayout(drawer_);
        panel_layout->setContentsMargins(18, 20, 18, 18);
        panel_layout->setSpacing(12);

        auto* title = new QLabel(tr_text("CONFIGURATION", "CONFIGURACIÓN"));
        title->setObjectName("drawerTitle");
        panel_layout->addWidget(title);

        auto* intro = new QLabel(tr_text("These are the same preferences selected in the installer. Changes are saved to the shared DeskPet configuration.",
                                         "Aquí aparecen las mismas preferencias del instalador. Los cambios se guardan en la configuración compartida de DeskPet."));
        intro->setObjectName("muted");
        intro->setWordWrap(true);
        panel_layout->addWidget(intro);

        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        auto* content = new QWidget;
        content->setMinimumWidth(0);
        content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto* layout = new QVBoxLayout(content);
        layout->setContentsMargins(2, 4, 8, 8);
        layout->setSpacing(9);

        using Pair = QPair<QString, int>;
        add_section(layout, "GENERAL", "GENERAL");
        add_combo(layout, "language", "Application language", "Idioma de la aplicación",
                  {{ "Español", static_cast<int>(deskpet::config::Language::Spanish) },
                   { "English", static_cast<int>(deskpet::config::Language::English) }},
                  static_cast<int>(settings_.language));
        add_check(layout, "autostart", "Start DeskPet automatically when I log in",
                  "Iniciar DeskPet automáticamente al iniciar sesión", settings_.autostart);
        add_check(layout, "random_appearance", "Show random appearances",
                  "Mostrar apariciones aleatorias", settings_.random_appearance);
        add_check(layout, "notifications", "Enable notifications",
                  "Activar notificaciones", settings_.notifications);

        add_section(layout, "GRAPHICS AND PERFORMANCE", "GRÁFICOS Y RENDIMIENTO");
        auto* gpu_enabled = add_check(layout, "gpu_acceleration", "Enable GPU acceleration",
                                      "Activar aceleración por GPU", settings_.gpu_acceleration);
        add_combo(layout, "gpu_mode", "GPU resource profile", "Perfil de recursos GPU",
                  {{tr_text("Automatic (> 8 GiB dedicated VRAM)", "Automático (> 8 GiB de VRAM dedicada)"), static_cast<int>(deskpet::config::GpuMode::Automatic)},
                   {tr_text("Efficient", "Eficiente"), static_cast<int>(deskpet::config::GpuMode::Efficient)},
                   {tr_text("Balanced", "Equilibrado"), static_cast<int>(deskpet::config::GpuMode::Balanced)},
                   {tr_text("Performance", "Rendimiento"), static_cast<int>(deskpet::config::GpuMode::Performance)},
                   {tr_text("Disabled", "Desactivado"), static_cast<int>(deskpet::config::GpuMode::Disabled)}},
                  static_cast<int>(settings_.gpu_mode));
        auto* renderer = add_combo(layout, "renderer", "Rendering backend", "Motor de renderizado",
                  {{tr_text("Software", "Software"), static_cast<int>(deskpet::config::Renderer::Software)},
                   {tr_text("GPU", "GPU"), static_cast<int>(deskpet::config::Renderer::Gpu)}},
                  static_cast<int>(settings_.renderer));
        auto* gpu_mode = combos_.value("gpu_mode");
        renderer->setEnabled(settings_.gpu_acceleration);
        gpu_mode->setEnabled(settings_.gpu_acceleration);
        connect(gpu_enabled, &QCheckBox::toggled, renderer, &QWidget::setEnabled);
        connect(gpu_enabled, &QCheckBox::toggled, gpu_mode, &QWidget::setEnabled);

        auto* gpu_note = new QLabel(tr_text("GPU memory ceiling: 30 MiB maximum. Automatic acceleration is eligible only when dedicated VRAM exceeds 8 GiB. Shared system memory is not counted as dedicated VRAM.",
                                             "Límite máximo de memoria GPU: 30 MiB. La aceleración automática solo se habilita con más de 8 GiB de VRAM dedicada. La memoria compartida no cuenta como VRAM dedicada."));
        gpu_note->setObjectName("muted");
        gpu_note->setWordWrap(true);
        layout->addWidget(gpu_note);

        add_combo(layout, "fps", "Target frame rate", "Límite de fotogramas",
                  {{ "12 FPS", 12 }, {"18 FPS", 18}, {"24 FPS", 24}, {"30 FPS", 30},
                   {"45 FPS", 45}, {"60 FPS", 60}, {"75 FPS", 75}}, settings_.fps);
        add_combo(layout, "memory_profile", "Memory profile", "Perfil de memoria",
                  {{tr_text("Low", "Bajo"), static_cast<int>(deskpet::config::MemoryProfile::Low)},
                   {tr_text("Balanced", "Equilibrado"), static_cast<int>(deskpet::config::MemoryProfile::Balanced)},
                   {tr_text("High", "Alto"), static_cast<int>(deskpet::config::MemoryProfile::High)}},
                  static_cast<int>(settings_.memory_profile));
        add_combo(layout, "animation_quality", "Animation quality", "Calidad de animaciones",
                  {{tr_text("Low", "Baja"), static_cast<int>(deskpet::config::AnimationQuality::Low)},
                   {tr_text("Normal", "Normal"), static_cast<int>(deskpet::config::AnimationQuality::Normal)},
                   {tr_text("High", "Alta"), static_cast<int>(deskpet::config::AnimationQuality::High)}},
                  static_cast<int>(settings_.animation_quality));
        add_combo(layout, "cpu_profile", "CPU usage", "Uso de CPU",
                  {{tr_text("Reduced", "Reducido"), static_cast<int>(deskpet::config::CpuProfile::Reduced)},
                   {tr_text("Normal", "Normal"), static_cast<int>(deskpet::config::CpuProfile::Normal)}},
                  static_cast<int>(settings_.cpu_profile));
        add_check(layout, "background_animations", "Allow background animations",
                  "Permitir animaciones en segundo plano", settings_.background_animations);
        add_check(layout, "power_saver", "Power saving mode",
                  "Modo ahorro de energía", settings_.power_saver);

        add_section(layout, "BEHAVIOR", "COMPORTAMIENTO");
        add_combo(layout, "appearance_frequency", "Appearance frequency", "Frecuencia de aparición",
                  {{tr_text("Rare", "Rara"), static_cast<int>(deskpet::config::AppearanceFrequency::Rare)},
                   {tr_text("Normal", "Normal"), static_cast<int>(deskpet::config::AppearanceFrequency::Normal)},
                   {tr_text("Frequent", "Frecuente"), static_cast<int>(deskpet::config::AppearanceFrequency::Frequent)}},
                  static_cast<int>(settings_.appearance_frequency));
        add_combo(layout, "movement_style", "Movement", "Movimiento",
                  {{tr_text("Calm", "Tranquilo"), static_cast<int>(deskpet::config::MovementStyle::Calm)},
                   {tr_text("Normal", "Normal"), static_cast<int>(deskpet::config::MovementStyle::Normal)},
                   {tr_text("Active", "Activo"), static_cast<int>(deskpet::config::MovementStyle::Active)}},
                  static_cast<int>(settings_.movement_style));
        add_combo(layout, "visible_duration_seconds", "Visible duration", "Tiempo visible",
                  {{"5 s", 5}, {"10 s", 10}, {"20 s", 20}, {"30 s", 30}},
                  settings_.visible_duration_seconds);
        add_combo(layout, "idle_behavior", "Idle behavior", "Comportamiento inactivo",
                  {{tr_text("Rest", "Descansar"), static_cast<int>(deskpet::config::IdleBehavior::Rest)},
                   {tr_text("Explore", "Explorar"), static_cast<int>(deskpet::config::IdleBehavior::Explore)},
                   {tr_text("Sleep", "Dormir"), static_cast<int>(deskpet::config::IdleBehavior::Sleep)}},
                  static_cast<int>(settings_.idle_behavior));
        add_check(layout, "cursor_interaction", "Interact with cursor",
                  "Interactuar con el cursor", settings_.cursor_interaction);
        add_check(layout, "multiple_pets", "Allow multiple pets",
                  "Permitir varias mascotas", settings_.multiple_pets);

        add_section(layout, "DESKTOP INTEGRATION", "INTEGRACIÓN CON EL ESCRITORIO");
        add_combo(layout, "screen_edge", "Appearance edge", "Borde de aparición",
                  {{tr_text("Any edge", "Cualquier borde"), static_cast<int>(deskpet::config::ScreenEdge::Any)},
                   {tr_text("Left", "Izquierdo"), static_cast<int>(deskpet::config::ScreenEdge::Left)},
                   {tr_text("Right", "Derecho"), static_cast<int>(deskpet::config::ScreenEdge::Right)},
                   {tr_text("Top", "Arriba"), static_cast<int>(deskpet::config::ScreenEdge::Top)},
                   {tr_text("Bottom", "Abajo"), static_cast<int>(deskpet::config::ScreenEdge::Bottom)}},
                  static_cast<int>(settings_.screen_edge));
        add_check(layout, "multi_monitor", "Support multiple monitors",
                  "Compatibilidad con varios monitores", settings_.multi_monitor);
        add_check(layout, "always_on_top", "Keep above other windows",
                  "Mantener sobre otras ventanas", settings_.always_on_top);
        add_check(layout, "hide_fullscreen", "Hide in fullscreen",
                  "Ocultar en pantalla completa", settings_.hide_fullscreen);
        add_check(layout, "pause_when_locked", "Pause when screen is locked",
                  "Pausar al bloquear la pantalla", settings_.pause_when_locked);
        add_check(layout, "hide_when_steam_game_running", "Hide the pet while a Steam game is running",
                  "Ocultar la mascota mientras se ejecuta un juego de Steam",
                  settings_.hide_when_steam_game_running);

        layout->addStretch();
        scroll->setWidget(content);
        panel_layout->addWidget(scroll, 1);
        save_ = new QPushButton(tr_text("Save all settings", "Guardar toda la configuración"));
        save_->setObjectName("primary");
        panel_layout->addWidget(save_);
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
        panel_animation->setEndValue(settings_open_ ? 390 : 0);
        panel_animation->setEasingCurve(QEasingCurve::InOutCubic);
        auto* window_animation = new QPropertyAnimation(this, "size");
        window_animation->setDuration(280);
        window_animation->setStartValue(size());
        window_animation->setEndValue(QSize(settings_open_ ? 1010 : 620, height()));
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
            QLabel#settingLabel { color: #c7d0df; font-size: 11px; font-weight: 600; padding-top: 4px; }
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
            QCheckBox { spacing: 9px; color: #dce2ec; padding: 4px 0; }
            QCheckBox::indicator { width: 16px; height: 16px; }
            QScrollArea, QScrollArea QWidget { background: transparent; }
            QScrollBar:vertical { background: #202838; width: 8px; margin: 2px; }
            QScrollBar::handle:vertical { background: #52617b; min-height: 24px; border-radius: 4px; }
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

    void sync_autostart() {
        const QString config_home = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
        const QString autostart_dir = QDir(config_home).filePath("autostart");
        const QString entry = QDir(autostart_dir).filePath("deskpet.desktop");
        if (!settings_.autostart) {
            QFile::remove(entry);
            return;
        }
        if (!QDir().mkpath(autostart_dir)) return;
        const QString launcher_path = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet-launcher");
        const QString contents = "[Desktop Entry]\nType=Application\nName=DeskPet\n"
                                 "Comment=A lightweight desktop companion\nExec=\"" + launcher_path +
                                 "\"\nTerminal=false\nCategories=Utility;\n";
        QSaveFile file(entry);
        if (file.open(QIODevice::WriteOnly) && file.write(contents.toUtf8()) >= 0) file.commit();
    }

    void save_settings() {
        auto combo_value = [this](const char* key) { return combos_.value(QString::fromLatin1(key))->currentData().toInt(); };
        auto checked = [this](const char* key) { return checks_.value(QString::fromLatin1(key))->isChecked(); };

        settings_.language = static_cast<deskpet::config::Language>(combo_value("language"));
        settings_.autostart = checked("autostart");
        settings_.gpu_acceleration = checked("gpu_acceleration");
        settings_.gpu_mode = settings_.gpu_acceleration
            ? static_cast<deskpet::config::GpuMode>(combo_value("gpu_mode"))
            : deskpet::config::GpuMode::Disabled;
        settings_.gpu_acceleration = settings_.gpu_mode != deskpet::config::GpuMode::Disabled;
        settings_.renderer = settings_.gpu_acceleration
            ? static_cast<deskpet::config::Renderer>(combo_value("renderer"))
            : deskpet::config::Renderer::Software;
        settings_.fps = combo_value("fps");
        settings_.memory_profile = static_cast<deskpet::config::MemoryProfile>(combo_value("memory_profile"));
        settings_.animation_quality = static_cast<deskpet::config::AnimationQuality>(combo_value("animation_quality"));
        settings_.random_appearance = checked("random_appearance");
        settings_.notifications = checked("notifications");
        settings_.appearance_frequency = static_cast<deskpet::config::AppearanceFrequency>(combo_value("appearance_frequency"));
        settings_.movement_style = static_cast<deskpet::config::MovementStyle>(combo_value("movement_style"));
        settings_.visible_duration_seconds = combo_value("visible_duration_seconds");
        settings_.idle_behavior = static_cast<deskpet::config::IdleBehavior>(combo_value("idle_behavior"));
        settings_.cursor_interaction = checked("cursor_interaction");
        settings_.multiple_pets = checked("multiple_pets");
        settings_.screen_edge = static_cast<deskpet::config::ScreenEdge>(combo_value("screen_edge"));
        settings_.multi_monitor = checked("multi_monitor");
        settings_.always_on_top = checked("always_on_top");
        settings_.hide_fullscreen = checked("hide_fullscreen");
        settings_.pause_when_locked = checked("pause_when_locked");
        settings_.hide_when_steam_game_running = checked("hide_when_steam_game_running");
        settings_.cpu_profile = static_cast<deskpet::config::CpuProfile>(combo_value("cpu_profile"));
        settings_.background_animations = checked("background_animations");
        settings_.power_saver = checked("power_saver");

        std::string error;
        if (!config_manager_.save(settings_, &error)) {
            QMessageBox::critical(this, "DeskPet", QString::fromStdString(error));
            return;
        }
        english_ = settings_.language == deskpet::config::Language::English;
        sync_autostart();
        QMessageBox::information(this, "DeskPet",
            tr_text("All settings saved. The installer and launcher use this same configuration.",
                    "Toda la configuración se guardó. El instalador y el launcher utilizan esta misma configuración."));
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
