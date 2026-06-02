#include <QApplication>
#include "mainwindow.h"

static const char *g_styleSheet = R"(
/* ── Global ── */
QWidget {
    font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
    font-size: 13px;
    color: #2c3e50;
}

QMainWindow {
    background-color: #f0f2f5;
}

/* ── GroupBox → Card ── */
QGroupBox {
    background-color: #ffffff;
    border: 1px solid #e8ecf1;
    border-radius: 10px;
    margin-top: 20px;
    padding: 18px 16px 14px 16px;
    font-weight: bold;
    font-size: 13px;
}

QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    padding: 0 10px;
    spacing: 6px;
    color: #5a6a7e;
    background-color: #f0f2f5;
    border-radius: 4px;
}

/* ── Balance Cards (inner QGroupBox) ── */
QGroupBox#totalCard, QGroupBox#grantedCard, QGroupBox#toppedCard, QGroupBox#statusCard {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #fbfcfe, stop:1 #f4f6f9);
    border: 1px solid #e0e5eb;
    border-radius: 12px;
    margin-top: 16px;
    padding: 14px 12px 10px 12px;
}

QGroupBox#totalCard::title { color: #1a73e8; font-size: 12px; font-weight: 600; }
QGroupBox#grantedCard::title { color: #e67e22; font-size: 12px; font-weight: 600; }
QGroupBox#toppedCard::title { color: #27ae60; font-size: 12px; font-weight: 600; }
QGroupBox#statusCard::title { color: #8e44ad; font-size: 12px; font-weight: 600; }

/* ── Buttons ── */
QPushButton {
    background-color: #ffffff;
    border: 1px solid #d0d5dd;
    border-radius: 6px;
    padding: 6px 14px;
    font-size: 12px;
    color: #34495e;
}

QPushButton:hover {
    background-color: #f5f7fa;
    border-color: #a0a8b4;
}

QPushButton:pressed {
    background-color: #e8ecf1;
}

QPushButton:checked {
    background-color: #4CAF50;
    color: white;
    border-color: #388E3C;
    font-weight: bold;
}

QPushButton:checked:hover {
    background-color: #f44336;
    border-color: #d32f2f;
}

QPushButton#primaryBtn {
    background-color: #1a73e8;
    color: white;
    border: none;
    font-weight: bold;
    border-radius: 8px;
    padding: 8px 20px;
}

QPushButton#primaryBtn:hover { background-color: #1557b0; }
QPushButton#primaryBtn:checked { background-color: #f44336; }
QPushButton#primaryBtn:checked:hover { background-color: #d32f2f; }

QPushButton#refreshBtn {
    background-color: #ffffff;
    border: 1px solid #d0d5dd;
    border-radius: 8px;
    padding: 8px 16px;
    color: #1a73e8;
    font-weight: 600;
}

QPushButton#refreshBtn:hover { background-color: #e8f0fe; border-color: #1a73e8; }
QPushButton#refreshBtn:disabled { color: #bdc3c7; border-color: #e0e5eb; }

QPushButton#dangerBtn {
    background-color: transparent;
    color: #e74c3c;
    border: 1px solid #e74c3c;
    border-radius: 6px;
    padding: 5px 12px;
}

QPushButton#dangerBtn:hover {
    background-color: #fdecea;
}

/* ── Range Buttons ── */
QPushButton.rangeBtn {
    border: none;
    border-radius: 6px;
    padding: 5px 12px;
    font-size: 12px;
    background-color: transparent;
    color: #7f8c8d;
    font-weight: 500;
}

QPushButton.rangeBtn:hover { background-color: #e8ecf1; color: #2c3e50; }
QPushButton.rangeBtn:checked {
    background-color: #1a73e8;
    color: white;
    font-weight: 600;
}

/* ── Inputs ── */
QLineEdit {
    border: 1px solid #d0d5dd;
    border-radius: 8px;
    padding: 8px 12px;
    font-size: 12px;
    background-color: #ffffff;
    color: #2c3e50;
}

QLineEdit:focus {
    border-color: #1a73e8;
    background-color: #fefefe;
}

QSpinBox {
    border: 1px solid #d0d5dd;
    border-radius: 8px;
    padding: 6px 10px;
    font-size: 12px;
    background-color: #ffffff;
}

QSpinBox:focus { border-color: #1a73e8; }

/* ── CheckBox ── */
QCheckBox {
    spacing: 8px;
    font-size: 12px;
}

QCheckBox::indicator {
    width: 18px;
    height: 18px;
    border: 1.5px solid #bdc3c7;
    border-radius: 4px;
    background: white;
}

QCheckBox::indicator:hover { border-color: #1a73e8; }
QCheckBox::indicator:checked { background-color: #1a73e8; border-color: #1a73e8; }

/* ── Table ── */
QTableWidget {
    border: 1px solid #e0e5eb;
    border-radius: 6px;
    gridline-color: #f0f2f5;
    background-color: #ffffff;
    alternate-background-color: #f8f9fb;
    selection-background-color: #e8f0fe;
    selection-color: #2c3e50;
}

QTableWidget::item {
    padding: 6px 10px;
    border-bottom: 1px solid #f0f2f5;
}

QHeaderView::section {
    background-color: #f8f9fb;
    color: #5a6a7e;
    font-weight: 600;
    font-size: 12px;
    padding: 8px 10px;
    border: none;
    border-bottom: 2px solid #e0e5eb;
}

/* ── Scrollbar ── */
QScrollBar:vertical {
    border: none;
    background: #f0f2f5;
    width: 8px;
    border-radius: 4px;
}

QScrollBar::handle:vertical {
    background: #c0c7cf;
    border-radius: 4px;
    min-height: 30px;
}

QScrollBar::handle:vertical:hover { background: #a0a8b4; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

/* ── Tooltip ── */
QToolTip {
    background-color: #2c3e50;
    color: white;
    border: none;
    border-radius: 4px;
    padding: 6px 10px;
    font-size: 12px;
}

/* ── Splitter line (label) ── */
QLabel#sectionLabel {
    color: #5a6a7e;
    font-size: 11px;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 1px;
}
)";

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("DeepSeek Monitor");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("DeepSeekMonitor");
    app.setStyleSheet(QLatin1String(g_styleSheet));

    MainWindow window;
    window.setWindowTitle("DeepSeek API Monitor");
    window.resize(960, 700);
    window.show();

    return app.exec();
}
