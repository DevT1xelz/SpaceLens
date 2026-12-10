#include "MainWindow.h"

#include <QApplication>
#include <QColor>
#include <QPalette>

int main(int argc, char *argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName("SpaceLens");
    application.setOrganizationName("SpaceLens OSS");
    application.setApplicationVersion("0.1.0");
    application.setStyle("Fusion");

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#0D0F15"));
    palette.setColor(QPalette::WindowText, QColor("#EEF0F7"));
    palette.setColor(QPalette::Base, QColor("#11141D"));
    palette.setColor(QPalette::AlternateBase, QColor("#171B26"));
    palette.setColor(QPalette::Text, QColor("#EEF0F7"));
    palette.setColor(QPalette::Button, QColor("#202535"));
    palette.setColor(QPalette::ButtonText, QColor("#EEF0F7"));
    palette.setColor(QPalette::Highlight, QColor("#7058E8"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    application.setPalette(palette);

    application.setStyleSheet(R"(
        QWidget#windowRoot { background: #0D0F15; color: #EEF0F7; }
        QLabel { color: #EEF0F7; }
        QLabel#brandTitle { font-size: 28px; font-weight: 750; letter-spacing: -1px; }
        QLabel#sectionTitle { color: #DDE0EB; font-size: 11px; font-weight: 750; letter-spacing: 1.1px; }
        QLabel#mutedLabel { color: #828A9D; font-size: 11px; }
        QLabel#engineTag { color: #A99AF8; background: #1E1A32; border: 1px solid #37305A; border-radius: 8px; padding: 9px 12px; font-size: 10px; font-weight: 700; letter-spacing: 0.6px; }
        QWidget#surfaceCard, QWidget#statCard { background: #141823; border: 1px solid #252B3A; border-radius: 13px; }
        QLabel#statValue { color: #F3F2FA; font-size: 22px; font-weight: 700; }
        QLineEdit, QComboBox { background: #10141E; border: 1px solid #2A3142; border-radius: 8px; color: #E8EAF2; padding: 10px 12px; selection-background-color: #7058E8; min-height: 20px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #7865E8; }
        QComboBox::drop-down { border: 0; width: 26px; }
        QPushButton { border-radius: 8px; padding: 10px 15px; font-size: 11px; font-weight: 700; }
        QPushButton#primaryButton { background: #7058E8; color: white; border: 1px solid #806CF0; }
        QPushButton#primaryButton:hover { background: #806CF0; }
        QPushButton#secondaryButton { background: #202535; color: #DDE0EB; border: 1px solid #30384B; }
        QPushButton#secondaryButton:hover { background: #293047; border-color: #5C5791; }
        QPushButton:disabled { color: #6F7688; background: #202330; border-color: #292D3B; }
        QTabWidget::pane { background: #141823; border: 1px solid #252B3A; border-radius: 10px; top: -1px; }
        QTabBar::tab { background: #10141E; color: #858DA0; padding: 11px 16px; margin-right: 5px; border-top-left-radius: 7px; border-top-right-radius: 7px; }
        QTabBar::tab:selected { background: #242039; color: #C8BEFF; }
        QTableWidget { background: #141823; alternate-background-color: #181D2A; border: 0; color: #DDE0EB; selection-background-color: #292344; selection-color: white; outline: 0; }
        QTableWidget::item { padding: 7px 8px; border-bottom: 1px solid #222838; }
        QHeaderView::section { background: #141823; color: #747D91; border: 0; border-bottom: 1px solid #2A3142; padding: 10px 8px; font-size: 9px; font-weight: 750; letter-spacing: 0.8px; }
        QProgressBar { background: #1E2230; border: 0; border-radius: 3px; min-width: 120px; }
        QProgressBar::chunk { background: #806CF0; border-radius: 3px; }
        QScrollBar:vertical { background: #141823; width: 9px; margin: 0; }
        QScrollBar::handle:vertical { background: #363D50; border-radius: 4px; min-height: 30px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QSplitter::handle { background: transparent; width: 12px; }
    )");

    MainWindow window;
    window.show();
    return application.exec();
}
