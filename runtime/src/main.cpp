#include "deskpet/config/config_manager.hpp"
#include "deskpet/runtime/pet_window.hpp"
#include "deskpet/system/memory_guard.hpp"

#include <QApplication>
#include <QMessageBox>

#include <exception>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("DeskPet"));
    application.setOrganizationName(QStringLiteral("Navaja Labs"));
    application.setQuitOnLastWindowClosed(true);

    const deskpet::config::ConfigManager config_manager{
        deskpet::config::ConfigManager::default_file_path()};
    const auto settings = config_manager.load();

    if (const auto previous = deskpet::system::ShutdownNotice::consume(
            deskpet::system::ShutdownNotice::default_file_path());
        previous && *previous == "low_memory" && settings.notifications) {
        QMessageBox::warning(nullptr, QStringLiteral("DeskPet"),
            QStringLiteral("DeskPet se cerró de forma segura porque la memoria disponible del sistema era críticamente baja."));
    }

    try {
        deskpet::runtime::PetWindow pet{settings};
        pet.show();
        return application.exec();
    } catch (const std::exception&) {
        return 1;
    }
}
