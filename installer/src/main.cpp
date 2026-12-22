#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QWizard>
#include <QWizardPage>

#include <optional>

namespace {

enum class Language { Spanish, English };

struct Text final {
    QString title;
    QString subtitle;
    QString next;
    QString back;
    QString cancel;
    QString language;
    QString spanish;
    QString english;
    QString welcome;
    QString welcome_body;
    QString destination;
    QString browse;
    QString options;
    QString autostart;
    QString summary;
    QString install;
    QString finish;
    QString missing_runtime;
    QString install_failed;
    QString installed;
    QString desktop_name;
    QString desktop_comment;
};

Text strings(Language language) {
    if (language == Language::English) {
        return {
            "DeskPet Setup", "Choose your language", "Next", "Back", "Cancel",
            "Language", "Spanish", "English", "Welcome to DeskPet",
            "This wizard installs DeskPet for the current user. No administrator permissions are required.",
            "Installation folder", "Browse…", "Installation options",
            "Start DeskPet automatically when I log in", "Ready to install",
            "Install", "Finish", "The DeskPet runtime (deskpet) was not found next to this installer.",
            "Installation failed", "DeskPet was installed successfully.",
            "DeskPet", "A lightweight desktop companion"
        };
    }
    return {
        "Instalador de DeskPet", "Selecciona tu idioma", "Siguiente", "Atrás", "Cancelar",
        "Idioma", "Español", "Inglés", "Bienvenido a DeskPet",
        "Este asistente instala DeskPet para el usuario actual. No necesita permisos de administrador.",
        "Carpeta de instalación", "Examinar…", "Opciones de instalación",
        "Iniciar DeskPet automáticamente al iniciar sesión", "Todo está listo para instalar",
        "Instalar", "Finalizar", "No se encontró el ejecutable deskpet junto al instalador.",
        "Error de instalación", "DeskPet se instaló correctamente.",
        "DeskPet", "Una mascota ligera para tu escritorio"
    };
}

Language detectedLanguage() {
    const QString locale = QLocale::system().name().toLower();
    return locale.startsWith("en") ? Language::English : Language::Spanish;
}

class Installer final : public QWizard {
public:
    Installer() {
        setWizardStyle(QWizard::ModernStyle);
        setMinimumSize(600, 430);
        setOption(QWizard::NoBackButtonOnStartPage, true);

        language_page_ = new QWizardPage;
        language_page_->setTitle("Idioma / Language");
        auto* language_layout = new QVBoxLayout(language_page_);
        language_layout->addWidget(new QLabel("Selecciona el idioma del instalador / Choose the installer language:"));
        language_combo_ = new QComboBox;
        language_combo_->addItem("Español", static_cast<int>(Language::Spanish));
        language_combo_->addItem("English", static_cast<int>(Language::English));
        language_combo_->setCurrentIndex(detectedLanguage() == Language::English ? 1 : 0);
        language_layout->addWidget(language_combo_);
        language_layout->addStretch();
        addPage(language_page_);

        welcome_page_ = makePage(welcome_label_);
        destination_page_ = makePage(destination_label_);
        options_page_ = makePage(options_label_);
        summary_page_ = makePage(summary_label_);

        auto* destination_layout = qobject_cast<QVBoxLayout*>(destination_page_->layout());
        auto* path_row = new QHBoxLayout;
        path_edit_ = new QLineEdit(QDir::homePath() + "/.local/share/DeskPet");
        auto* browse_button = new QPushButton;
        path_row->addWidget(path_edit_);
        path_row->addWidget(browse_button);
        destination_layout->addLayout(path_row);
        connect(browse_button, &QPushButton::clicked, this, [this] {
            const QString selected = QFileDialog::getExistingDirectory(
                this, tr("Select installation parent directory"), path_edit_->text());
            if (!selected.isEmpty()) path_edit_->setText(QDir(selected).filePath("DeskPet"));
        });
        browse_button_ = browse_button;

        auto* options_layout = qobject_cast<QVBoxLayout*>(options_page_->layout());
        autostart_check_ = new QCheckBox;
        autostart_check_->setChecked(true);
        options_layout->addWidget(autostart_check_);

        connect(language_combo_, &QComboBox::currentIndexChanged, this, [this] { retranslate(); });
        retranslate();
    }

protected:
    void accept() override {
        if (!install()) return;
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

    Language language() const {
        return static_cast<Language>(language_combo_->currentData().toInt());
    }

    void retranslate() {
        const Text t = strings(language());
        setWindowTitle(t.title);
        setButtonText(QWizard::NextButton, t.next);
        setButtonText(QWizard::BackButton, t.back);
        setButtonText(QWizard::CancelButton, t.cancel);
        setButtonText(QWizard::FinishButton, t.finish);
        language_page_->setTitle(t.subtitle);
        welcome_page_->setTitle(t.welcome);
        welcome_label_->setText(t.welcome_body);
        destination_page_->setTitle(t.destination);
        destination_label_->setText(t.destination);
        browse_button_->setText(t.browse);
        options_page_->setTitle(t.options);
        options_label_->setText(t.options);
        autostart_check_->setText(t.autostart);
        summary_page_->setTitle(t.summary);
        summary_label_->setText(t.summary + "\n\n" + path_edit_->text());
        setButtonText(QWizard::CommitButton, t.install);
    }

    bool install() {
        const Text t = strings(language());
        const QString source = QDir(QCoreApplication::applicationDirPath()).filePath("deskpet");
        if (!QFileInfo(source).isFile()) {
            QMessageBox::critical(this, t.title, t.missing_runtime);
            return false;
        }

        const QString destination = QDir::cleanPath(path_edit_->text());
        if (destination.isEmpty()) {
            QMessageBox::warning(this, t.title, t.destination);
            return false;
        }

        QDir install_dir;
        if (!install_dir.mkpath(destination)) {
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

        const QString applications = QDir::home().filePath(".local/share/applications");
        if (!QDir().mkpath(applications)) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }
        const QString desktop_file = QDir(applications).filePath("deskpet.desktop");
        const QString desktop_contents =
            "[Desktop Entry]\nType=Application\nName=" + t.desktop_name +
            "\nComment=" + t.desktop_comment + "\nExec=" + target +
            "\nTerminal=false\nCategories=Utility;\n";
        QFile desktop(desktop_file);
        if (!desktop.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
            desktop.write(desktop_contents.toUtf8()) < 0) {
            QMessageBox::critical(this, t.install_failed, t.install_failed);
            return false;
        }
        desktop.close();

        const QString autostart_dir = QDir::home().filePath(".config/autostart");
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
    QLabel* welcome_label_{};
    QLabel* destination_label_{};
    QLabel* options_label_{};
    QLabel* summary_label_{};
    QLineEdit* path_edit_{};
    QPushButton* browse_button_{};
    QCheckBox* autostart_check_{};
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DeskPet Installer");
    Installer installer;
    return installer.exec() == QDialog::Accepted ? 0 : 1;
}
