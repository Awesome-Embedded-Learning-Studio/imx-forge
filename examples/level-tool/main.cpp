#include "mainwindow.h"

#include <QApplication>
#include <cstdio>

int main(int argc, char *argv[]) {
    // --mock / --real 在建 QApplication 之前就解析, 不动 argv, Qt 自己的参数照传
    const auto backend = imxforge::backend_from_args(argc, argv);
    if (!backend) {
        std::fprintf(stderr, "usage: level-tool [--mock | --real]\n");
        return 1;
    }

    QApplication a(argc, argv);
    // 校准零点存在 QSettings 里, 组织名和应用名决定它落在哪个文件
    QCoreApplication::setOrganizationName(QStringLiteral("AELS"));
    QCoreApplication::setApplicationName(QStringLiteral("level-tool"));

    MainWindow w(*backend);
    w.show();
    return QApplication::exec();
}
