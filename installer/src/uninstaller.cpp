#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressDialog>
#include <QTextStream>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

namespace {

void writeLog(const QString& level, const QString& message) {
    QString stateHome = qEnvironmentVariable("XDG_STATE_HOME");
    if (stateHome.isEmpty() || !QDir::isAbsolutePath(stateHome))
        stateHome = QDir::homePath() + "/.local/state";

    const QString directory = QDir(stateHome).filePath("deskpet");
    if (!QDir().mkpath(directory)) return;

    const QString logPath = QDir(directory).filePath("uninstaller.log");
    if (QFileInfo(logPath).size() > 1024 * 1024) {
        QFile::remove(logPath + ".1");
        QFile::rename(logPath, logPath + ".1");
    }
    QFile file(logPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;

    QTextStream stream(&file);
    stream << QDateTime::currentDateTimeUtc().toString(Qt::ISODate)
           << " [" << level << "] " << message << Qt::endl;
}

QString configHome() {
    QString path = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (path.isEmpty() || !QDir::isAbsolutePath(path))
        path = QDir::homePath() + "/.config";
    return QDir::cleanPath(path);
}

QString dataHome() {
    QString path = qEnvironmentVariable("XDG_DATA_HOME");
    if (path.isEmpty() || !QDir::isAbsolutePath(path))
        path = QDir::homePath() + "/.local/share";
    return QDir::cleanPath(path);
}

bool removeShortcutIfOwned(const QString& shortcutPath, const QString& executablePath) {
    QFile shortcut(shortcutPath);
    if (!shortcut.exists()) return true;
    if (!shortcut.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
    const QByteArray contents = shortcut.readAll();
    shortcut.close();
    if (!contents.contains(executablePath.toUtf8())) return true;
    return QFile::remove(shortcutPath);
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DeskPet Uninstaller");

    const QString default_path = QDir::homePath() + "/.local/share/DeskPet";
    const QString install_path = QFileDialog::getExistingDirectory(
        nullptr, "Selecciona la instalación de DeskPet", default_path);
    if (install_path.isEmpty()) return 0;

    const QFileInfo selected(install_path);
    if (selected.isSymLink() || !selected.isDir()) {
        QMessageBox::critical(nullptr, "Desinstalador de DeskPet",
            "La ruta seleccionada no es un directorio de instalación válido.");
        writeLog("WARNING", "Rejected a non-directory or symbolic-link installation path.");
        return 1;
    }

    const QString clean_path = QDir::cleanPath(selected.canonicalFilePath());
    const QString home = QDir::cleanPath(QDir::homePath());
    const QString marker_path = QDir(clean_path).filePath("deskpet-installation.marker");
    const QString runtime_path = QDir(clean_path).filePath("deskpet");
    const QString launcher_path = QDir(clean_path).filePath("deskpet-launcher");

    if (clean_path.isEmpty() || clean_path == "/" || clean_path == home ||
        !clean_path.startsWith(home + QDir::separator()) ||
        !QFileInfo(marker_path).isFile() || QFileInfo(marker_path).isSymLink() ||
        !QFileInfo(runtime_path).isFile() || QFileInfo(runtime_path).isSymLink()) {
        QMessageBox::critical(nullptr, "Desinstalador de DeskPet",
            "La carpeta no contiene una instalación verificada de DeskPet. "
            "No se ha eliminado ningún archivo.");
        writeLog("WARNING", "Rejected an unverified installation path: " + install_path);
        return 1;
    }

    QFile marker(marker_path);
    if (!marker.open(QIODevice::ReadOnly) ||
        !marker.readLine().startsWith("DeskPet installation")) {
        QMessageBox::critical(nullptr, "Desinstalador de DeskPet",
            "El marcador de instalación no es válido. No se ha eliminado ningún archivo.");
        writeLog("WARNING", "Invalid installation marker: " + marker_path);
        return 1;
    }

    QDialog options;
    options.setWindowTitle("Desinstalar DeskPet");
    auto* layout = new QVBoxLayout(&options);
    auto* keep_config = new QCheckBox("Conservar mi configuración y preferencias");
    keep_config->setChecked(true);
    layout->addWidget(keep_config);
    options.resize(390, 100);
    if (options.exec() == QDialog::Rejected) return 0;

    const auto answer = QMessageBox::question(
        nullptr, "Confirmar desinstalación",
        "Se eliminará DeskPet de:\n" + clean_path +
        "\n\nLa configuración " +
        (keep_config->isChecked() ? "se conservará." : "también se eliminará.") +
        "\n¿Deseas continuar?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return 0;

    writeLog("INFO", "Uninstallation started for: " + clean_path);

    QProgressDialog progress("Eliminando DeskPet…", QString(), 0, 4);
    progress.setWindowTitle("Desinstalador de DeskPet");
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButton(nullptr);
    progress.setMinimumDuration(0);

    progress.setLabelText("Eliminando archivos de DeskPet…");
    progress.setValue(1);
    // Remove only files owned by DeskPet. Never recursively erase user-created
    // files that may have been placed in the selected installation directory.
    const QStringList owned_files{runtime_path, launcher_path,
                                  QDir(clean_path).filePath("deskpet-uninstaller"), marker_path};
    for (const QString& path : owned_files) {
        if (QFileInfo::exists(path) && !QFile::remove(path)) {
            const QString error = "No se pudo eliminar el archivo: " + path;
            writeLog("ERROR", error);
            QMessageBox::critical(nullptr, "Desinstalador de DeskPet", error);
            return 1;
        }
    }
    const bool directory_removed = QDir().rmdir(clean_path);
    if (!directory_removed)
        writeLog("WARNING", "The installation folder contains remaining user files: " + clean_path);

    progress.setLabelText("Eliminando accesos directos…");
    progress.setValue(2);
    const QString applications = QDir(dataHome()).filePath("applications");
    const QString autostart = QDir(configHome()).filePath("autostart");
    const bool application_entry_removed = removeShortcutIfOwned(
        QDir(applications).filePath("deskpet.desktop"), launcher_path);
    const bool uninstaller_entry_removed = removeShortcutIfOwned(
        QDir(applications).filePath("deskpet-uninstall.desktop"),
        QDir(clean_path).filePath("deskpet-uninstaller"));
    const bool autostart_entry_removed = removeShortcutIfOwned(
        QDir(autostart).filePath("deskpet.desktop"), runtime_path);
    if (!application_entry_removed || !uninstaller_entry_removed || !autostart_entry_removed)
        writeLog("WARNING", "One or more DeskPet shortcuts could not be removed.");

    progress.setLabelText("Procesando configuración…");
    progress.setValue(3);
    if (!keep_config->isChecked()) {
        const QString config_path = QDir(configHome()).filePath("deskpet");
        const QFileInfo config_info(config_path);
        const bool config_removed = !config_info.exists() ||
            (config_info.isSymLink() ? QFile::remove(config_path) : QDir(config_path).removeRecursively());
        if (!config_removed) {
            writeLog("WARNING", "Could not completely remove configuration: " + config_path);
            QMessageBox::warning(nullptr, "Desinstalador de DeskPet",
                "La aplicación se eliminó, pero no se pudo borrar toda la configuración.");
        }
    }

    progress.setValue(4);
    progress.close();
    writeLog("INFO", "Uninstallation completed.");
    QMessageBox::information(nullptr, "Desinstalador de DeskPet",
        (keep_config->isChecked()
            ? "DeskPet se desinstaló. Tu configuración se conservó."
            : "DeskPet y su configuración se desinstalaron.") +
        (directory_removed ? QString{} :
            QString("\nLa carpeta de instalación se conservó porque contiene otros archivos.")));
    return 0;
}
