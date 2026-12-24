#include "Theme.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

namespace Theme {

QString styleSheet() {
    return QStringLiteral(R"QSS(
* {
    font-family: "Segoe UI", "Inter", "Noto Sans", "Ubuntu", "Cantarell", sans-serif;
    font-size: 13px;
}
QWidget { color: #ece6ff; }
QLabel { background: transparent; }

QToolTip {
    background: #241a3f; color: #ece6ff;
    border: 1px solid #4b3a80; border-radius: 6px; padding: 4px 8px;
}
QDialog, QMessageBox { background: #1b1230; }

QWidget#view {
    background: qlineargradient(x1:0, y1:0, x2:0.7, y2:1,
        stop:0 #1a0f33, stop:0.55 #110a1f, stop:1 #0a0612);
}

QLabel#title    { font-size: 15px; font-weight: 600; }
QLabel#bigTitle { font-size: 22px; font-weight: 700; }
QLabel#hero     { font-size: 40px; font-weight: 800; color: #f3ecff; }
QLabel#subtle   { color: #9a8cc2; }
QLabel#time {
    color: #b9aee0; font-size: 12px;
    font-family: "Consolas", "DejaVu Sans Mono", "Noto Sans Mono", monospace;
}
QLabel#rowTitle { color: #d9d0f2; }
QLabel#rowTitle[current="true"] { color: #e9d5ff; font-weight: 600; }
QLabel#rowDuration { color: #7d6fa8; font-size: 12px; }
QLabel#rowIndex { color: #7d6fa8; font-size: 12px; }

QWidget#bar {
    background: rgba(32, 21, 60, 235);
    border: 1px solid #3a2a63; border-radius: 20px;
}
QWidget#emptyCard {
    background: rgba(30, 20, 56, 140);
    border: 1px dashed #4b3a80; border-radius: 20px;
}
QFrame#videoFrame { background: #000000; border: 1px solid #2d2152; }
QFrame#playlistPanel {
    background: rgba(26, 17, 49, 235);
    border: 1px solid #3a2a63; border-radius: 20px;
}

QPushButton {
    background: transparent; border: none; border-radius: 12px; padding: 4px;
}
QPushButton:hover   { background: rgba(139, 92, 246, 56); }
QPushButton:pressed { background: rgba(139, 92, 246, 96); }
QPushButton:checked { background: rgba(139, 92, 246, 80); }
QPushButton[active="true"] { background: rgba(139, 92, 246, 70); }

QPushButton#play {
    border-radius: 27px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #b197fc, stop:1 #7c3aed);
}
QPushButton#play:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #c4b0ff, stop:1 #8b4df5);
}
QPushButton#play:pressed {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #9a7df0, stop:1 #6d28d9);
}

QPushButton#pill {
    background: rgba(139, 92, 246, 40); border: 1px solid #44337a;
    border-radius: 16px; padding: 7px 16px; font-weight: 600;
}
QPushButton#pill:hover   { background: rgba(139, 92, 246, 84); border-color: #7a5fd0; }
QPushButton#pill:pressed { background: rgba(139, 92, 246, 120); }

QPushButton#accent {
    color: white; font-weight: 700; border-radius: 14px; padding: 11px 26px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7c3aed, stop:1 #c026d3);
}
QPushButton#accent:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #8b4df5, stop:1 #d946ef);
}

QPushButton#rowRemove { border-radius: 13px; padding: 0px; }
QPushButton#rowRemove:hover { background: rgba(244, 63, 94, 90); }

QSlider::groove:horizontal { height: 6px; background: #2c2152; border-radius: 3px; }
QSlider::sub-page:horizontal {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7c3aed, stop:1 #c084fc);
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: #f5f0ff; border: 2px solid #8b5cf6;
    width: 10px; height: 10px; margin: -5px 0; border-radius: 7px;
}
QSlider::handle:horizontal:hover { background: #ffffff; border-color: #c084fc; }

QListWidget { background: transparent; border: none; outline: 0; }
QListWidget::item { border-radius: 12px; margin: 2px 4px; }
QListWidget::item:hover    { background: rgba(139, 92, 246, 34); }
QListWidget::item:selected { background: rgba(139, 92, 246, 72); }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #3d2d6b; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #5b44a0; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }

QMenu {
    background: #1b1230; border: 1px solid #44337a; border-radius: 12px; padding: 6px;
}
QMenu::item { padding: 7px 28px 7px 14px; border-radius: 8px; margin: 1px 2px; }
QMenu::item:selected { background: rgba(139, 92, 246, 90); }
QMenu::item:disabled { color: #6f629a; }
QMenu::separator { height: 1px; background: #33265a; margin: 5px 8px; }
QMenu::indicator { width: 14px; height: 14px; margin-left: 6px; border-radius: 7px; }
QMenu::indicator:checked { background: #a78bfa; border: 3px solid #1b1230; outline: 1px solid #a78bfa; }

QDialog { background: #170f2b; }
QDialogButtonBox QPushButton, QDialog QPushButton#dlgButton {
    background: rgba(139, 92, 246, 40); border: 1px solid #44337a;
    border-radius: 12px; padding: 7px 20px; font-weight: 600; min-width: 70px;
}
QDialogButtonBox QPushButton:hover { background: rgba(139, 92, 246, 84); }
QDialogButtonBox QPushButton:default { background: #7c3aed; border-color: #8b5cf6; color: white; }
QSpinBox, QLineEdit {
    background: #241a3f; border: 1px solid #44337a; border-radius: 8px; padding: 5px 8px;
    selection-background-color: #7c3aed;
}
QSpinBox:focus, QLineEdit:focus { border-color: #a78bfa; }
QCheckBox { spacing: 10px; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 1px solid #5b44a0; background: #241a3f; }
QCheckBox::indicator:checked { background: #8b5cf6; border-color: #a78bfa; }
QTableWidget, QTableView {
    background: #1b1230; border: 1px solid #33265a; border-radius: 10px;
    gridline-color: #2c2152; alternate-background-color: #20173a;
}
QHeaderView::section { background: #251a40; color: #b9aee0; border: none; padding: 6px 10px; font-weight: 600; }

QLabel#toast {
    background: rgba(124, 58, 237, 240); color: white; font-weight: 600;
    border-radius: 15px; padding: 8px 20px;
}
)QSS");
}

void apply(QApplication &app) {
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette p;
    p.setColor(QPalette::Window, QColor(0x12, 0x0a, 0x20));
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, surface);
    p.setColor(QPalette::AlternateBase, QColor(0x25, 0x1a, 0x40));
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(0x25, 0x1a, 0x40));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, violet);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, QColor(0x24, 0x1a, 0x3f));
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, dim);
    p.setColor(QPalette::Disabled, QPalette::Text, dim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, dim);
    app.setPalette(p);

    app.setStyleSheet(styleSheet());
}

} // namespace Theme
