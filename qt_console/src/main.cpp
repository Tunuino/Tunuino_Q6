#include <QApplication>
#include <QIcon>
#include <QStyleFactory>
#include "MainWindow.h"
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Tunuino Console");
    QApplication::setApplicationVersion(QStringLiteral(TUNUINO_CONSOLE_VERSION));
    QApplication::setWindowIcon(QIcon(":/branding/tunuino.png"));
    QApplication::setOrganizationName("Tunuino");
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setStyleSheet(R"QSS(
        /* Tunuino tuning workspace */
        QMainWindow, QWidget { background: #101010; color: #e1e1e1; font-family: "Segoe UI"; font-size: 9pt; }
        QMenuBar { background: #030303; color: #efefea; font-size: 10pt; padding: 1px; border-bottom: 1px solid #81191c; }
        QMenuBar::item { padding: 3px 7px; }
        QMenuBar::item:selected, QMenu::item:selected { background: #9c1318; color: #ffffff; }
        QMenu { background: #171717; color: #efefea; font-size: 10pt; border: 1px solid #b1b5ad; padding: 3px; }
        QMenu::item { padding: 5px 24px 5px 32px; }
        QMenu::separator { height: 1px; background: #92968f; margin: 4px 5px 4px 31px; }
        QTabWidget::pane { border: 1px solid #45474a; background: #191919; }
        QTabBar::tab { background: #202020; border: 1px solid #4a2828; border-bottom: 0; padding: 4px 9px; margin-right: 1px; color: #d2d2d2; }
        QTabBar::tab:selected { background: #4a2828; color: #ffffff; border-top: 2px solid #cf252a; }
        QDockWidget { color: #e5e5e5; font-weight: 600; }
        QDockWidget::title { background: #202020; padding: 4px; border-bottom: 1px solid #a12020; }
        QTreeWidget, QListWidget, QTableWidget { background: #191919; alternate-background-color: #202020; color: #e5e5e5; border: 1px solid #4a2828; gridline-color: #4c4e52; selection-background-color: #a31216; selection-color: white; }
        QTreeWidget::item, QListWidget::item { padding: 6px; }
        QTreeWidget::item:disabled { color: #777b80; }
        QMenuBar::item:disabled { color: #92948e; }
        QTreeWidget::item:selected, QListWidget::item:selected { background: #9c1318; color: white; }
        QHeaderView::section { background: #3b3d40; color: #e7e7e7; padding: 5px; border: 1px solid #525458; }
        QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox { background: #202020; color: #f0f0f0; border: 1px solid #65676a; border-radius: 2px; padding: 5px; }
        QLineEdit:focus, QDoubleSpinBox:focus, QComboBox:focus { border: 1px solid #cf252a; }
        QComboBox QAbstractItemView { background: #202020; color: white; selection-background-color: #9c1318; }
        QPushButton { background: #292929; color: #f0f0f0; border: 1px solid #696b6e; border-radius: 2px; padding: 7px 12px; }
        QPushButton:hover { background: #626469; border-color: #da3232; }
        QPushButton:disabled { background: #202020; color: #8c8d90; border-color: #45474a; }
        QGroupBox { border: 1px solid #525458; border-radius: 2px; margin-top: 13px; padding: 10px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }
        QStatusBar { background: #080808; color: #d9d9d9; border-top: 1px solid #494b4e; }
        QSplitter::handle { background: #515357; }
        QScrollBar { background: #191919; }
        QScrollBar::handle { background: #606267; min-height: 18px; min-width: 18px; }
    )QSS");
    MainWindow window;
    window.show();
    return app.exec();
}
