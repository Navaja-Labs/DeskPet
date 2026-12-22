#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressDialog>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DeskPet Uninstaller");

    const QString default_path = QDir::homePath() + "/.local/share/DeskPet";
    const QString install_path = QFileDialog::getExistingDirectory(
        nullptr, "Selecciona la instalación de DeskPet", default_path);
    if (install_path.isEmpty()) return 0;

    const QFileInfo selected(install_path);
    const QString clean_path = QDir::cleanPath(selected.absoluteFilePath());
    const QString home = QDir::cleanPath(QDir::homePath());
    if (clean_path == "/" || clean_path == home ||
        !QFileInfo::exists(QDir(clean_path).filePath("deskpet"))) {
        QMessageBox::critical(nullptr, "Desinstalador de DeskPet",
            "La carpeta seleccionada no parece contener una instalación válida de DeskPet.");
        return 1;
    }

    QDialog options;
    options.setWindowTitle("Desinstalar DeskPet");
    auto* layout = new QVBoxLayout(&options);
    auto* keep_config = new QCheckBox("Conservar mi configuración y preferencias");
    keep_config->setChecked(true);
    layout->addWidget(keep_config);
    options.setLayout(layout);
    options.resize(360, 90);
    options.show();
    if (options.exec() == QDialog::Rejected) return 0;

    const auto answer = QMessageBox::question(
        nullptr, "Confirmar desinstalación",
        "Se eliminará DeskPet de:\n" + clean_path +
        "\n\nLa configuración " +
        (keep_config->isChecked() ? "se conservará." : "también se eliminará.") +
        "\n¿Deseas continuar?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return 0;

    QProgressDialog progress("Eliminando DeskPet…", QString(), 0, 4);
    progress.setWindowTitle("Desinstalador de DeskPet");
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButton(nullptr);
    progress.setMinimumDuration(0);

    progress.setLabelText("Eliminando archivos de la aplicación…");
    progress.setValue(1);
    if (!QDir(clean_path).removeRecursively()) {
        QMessageBox::critical(nullptr, "Desinstalador de DeskPet",
            "No se pudieron eliminar todos los archivos de la instalación.");
        return 1;
    }

    progress.setLabelText("Eliminando accesos directos…");
    progress.setValue(2);
    QFile::remove(QDir::homePath() + "/.local/share/applications/deskpet.desktop");
    QFile::remove(QDir::homePath() + "/.local/share/applications/deskpet-uninstall.desktop");
    QFile::remove(QDir::homePath() + "/.config/autostart/deskpet.desktop");

    progress.setLabelText("Procesando configuración…");
    progress.setValue(3);
    if (!keep_config->isChecked()) {
        const QString config_home = qEnvironmentVariable("XDG_CONFIG_HOME").isEmpty()
            ? QDir::homePath() + "/.config"
            : qEnvironmentVariable("XDG_CONFIG_HOME");
        QDir(config_home + "/deskpet").removeRecursively();
    }

    progress.setValue(4);
    progress.close();
    QMessageBox::information(nullptr, "Desinstalador de DeskPet",
        keep_config->isChecked()
            ? "DeskPet se desinstaló. Tu configuración se conservó."
            : "DeskPet y su configuración se desinstalaron.");
    return 0;
}
