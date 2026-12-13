#pragma once
#include "../ui/PanelTheme.h"
#include "../ui/CalibrationAppearance.h"
#include <QAction>
#include <QComboBox>
#include <QListView>
#include <QStyledItemDelegate>
#include <QToolBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
namespace tunuino::SensorUi {
inline void choices(QComboBox *combo){auto *view=new QListView(combo);view->setObjectName("sensorChoices");combo->setView(view);view->setItemDelegate(new QStyledItemDelegate(view));view->setStyleSheet("QListView{background:#f1f1f1;color:#222;font:10pt 'Segoe UI';selection-background-color:#a51d18;selection-color:white;}QListView::item{background:#f1f1f1;color:#222;min-height:24px;padding:2px 5px;}QListView::item:selected{background:#a51d18;color:white;}");combo->setMaxVisibleItems(11);combo->setStyleSheet("QComboBox{combobox-popup:0;}");}
inline QToolBar *toolbar(QWidget *parent){auto *bar=new QToolBar(parent);bar->setIconSize(QSize(24,24));bar->setStyleSheet("QToolBar{background:#101010;border:0;padding:1px;spacing:2px;}QToolButton{padding:1px;border:0;min-width:26px;min-height:26px;}QToolButton:hover{background:#68231f;}");return bar;}
inline QLabel *section(QWidget *parent,const QString &title){auto *label=new QLabel(title,parent);PanelTheme::heading(label);return label;}
inline void grid(QTableWidget *table){table->horizontalHeader()->hide();table->verticalHeader()->hide();table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);table->verticalHeader()->setDefaultSectionSize(30);table->setEditTriggers(QAbstractItemView::NoEditTriggers);PanelTheme::form(table);}
}
