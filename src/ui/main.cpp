#include "mainwindow.h"
#include "auth.h"
#include "database_lock.h"

#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <sys/stat.h>

using namespace std;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("HanoiTowers");
    app.setStyle("Fusion");
    try {
        umask(0077);
        DatabaseLock lock;
        initAuth();
        MainWindow window;
        window.show();
        return app.exec();
    } catch (const exception& error) {
        QMessageBox dialog(QMessageBox::Critical, QObject::tr("Ошибка запуска"),
                           QString::fromUtf8(error.what()), QMessageBox::Ok);
        dialog.button(QMessageBox::Ok)->setText(QObject::tr("Закрыть"));
        dialog.exec();
        return 1;
    }
}
