#pragma once
#include <QTableWidget>
#include <QLabel>

namespace tunuino::PanelTheme {
inline QString controls(){
    return QStringLiteral(R"QSS(
        QLineEdit, QAbstractSpinBox, QComboBox {
            background:#f1f1f1; color:#171717; border:1px solid #878787;
            border-radius:2px; padding:2px 4px; selection-background-color:#a51d18; selection-color:white;
        }
        QAbstractSpinBox QLineEdit {background:transparent; color:#171717; border:0; padding:0;}
        QComboBox {combobox-popup:0;}
        QComboBox QAbstractItemView {background:#f1f1f1;color:#171717;selection-background-color:#a51d18;selection-color:white;}
        QLineEdit:focus,QAbstractSpinBox:focus,QComboBox:focus {border-color:#d62c20;}
        QLineEdit:disabled,QAbstractSpinBox:disabled,QComboBox:disabled {background:#bcbcbc;color:#484848;}
        QCheckBox {background:transparent;color:#f0f0f0;}
        QCheckBox::indicator {width:14px;height:14px;background:#ededed;border:1px solid #858585;border-radius:2px;}
        QCheckBox::indicator:checked {background:#ca261c;border:2px solid #fff;}
        QCheckBox::indicator:disabled {background:#555;border-color:#777;}
        QCheckBox::indicator:checked:disabled {background:#982820;border-color:#aaa;}
    )QSS");
}
inline void form(QTableWidget *table,bool framed=true){
    table->setShowGrid(false);
    table->setAlternatingRowColors(false);
    table->setStyleSheet(QStringLiteral(
        "QTableWidget{background:#1b1b1b;color:#f0f0f0;selection-background-color:#402020;"
        "selection-color:white;font:10pt 'Segoe UI';border-radius:5px;border:")+
        (framed?QStringLiteral("1px solid #ce291e"):QStringLiteral("0"))+
        QStringLiteral(";} QTableWidget::item{padding:2px;} QTableWidget QComboBox,QTableWidget QAbstractSpinBox{margin:2px 1px;}")+
        controls());
}
inline void heading(QLabel *title){
    title->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    title->setStyleSheet("background:#101010;color:#f5f5f5;font:600 10pt 'Segoe UI';padding:4px;border:0;");
}
}
