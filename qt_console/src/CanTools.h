#pragma once
#include <QTabWidget>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace tunuino {
class CanTools final : public QTabWidget {
    struct Frame { int bus; bool extended; uint id; QByteArray payload; };
    QTableWidget *table;
    QComboBox *direction;
    QLineEdit *search;
    QString language;
    QString word(QString en,QString pt,QString de) const {
        return language=="pt"?pt:language=="de"?de:en;
    }
    void filter(){
        for(int r=0;r<table->rowCount();++r){
            const auto dir=table->item(r,1)->text();
            table->setRowHidden(r,(direction->currentIndex() && dir!=direction->currentText()) ||
                !table->item(r,3)->text().contains(search->text().trimmed(),Qt::CaseInsensitive));
        }
    }
    void record(const Frame &f,const QString &dir,int count){
        const auto id=QString("0x")+QString::number(f.id,16).toUpper().rightJustified(f.extended?8:3,'0');
        const QStringList data{QString("CAN %1").arg(f.bus),dir,f.extended?"29 bit":"11 bit",id,
            QString::number(f.payload.size()),QString::fromLatin1(f.payload.toHex(' ').toUpper())};
        int r=0;
        for(;r<table->rowCount();++r){
            bool same=true;
            for(int c=0;c<4;++c)if(table->item(r,c)->text()!=data[c])same=false;
            if(same)break;
        }
        if(r==table->rowCount()){
            table->insertRow(r);
            for(int c=0;c<7;++c)table->setItem(r,c,new QTableWidgetItem);
        }
        for(int c=0;c<6;++c)table->item(r,c)->setText(data[c]);
        auto *total=table->item(r,6);
        total->setText(QString::number(total->text().toLongLong()+count));
    }
public:
    explicit CanTools(QString code):language(code){
        setObjectName("offlineCanTools");
        auto *view=new QWidget;
        auto *layout=new QVBoxLayout(view);
        addTab(view,word("CAN Analyzer","Analisador CAN","CAN-Analyse"));
        layout->addWidget(new QLabel(word("Offline • RX = pasted frames, TX = simulation",
            "Offline • RX = mensagens coladas, TX = simulação","Offline • RX = eingefügte Daten, TX = Simulation")));
        auto *input=new QPlainTextEdit;
        input->setObjectName("canDumpText");
        input->setPlaceholderText("candump   (123.456) can0 123#01A0FF\ncan1 18FF0001#1122");
        input->setMaximumHeight(80);
        layout->addWidget(input);
        auto *line=new QHBoxLayout;
        layout->addLayout(line);
        auto *read=new QPushButton(word("Analyze","Analisar","Analysieren"));
        read->setObjectName("canAnalyze");
        direction=new QComboBox;
        direction->addItems({"RX + TX","RX","TX"});
        search=new QLineEdit;
        search->setObjectName("canSearchId");
        search->setPlaceholderText("CAN ID");
        auto *clear=new QPushButton(word("Clear","Limpar","Leeren"));
        line->addWidget(read);line->addWidget(direction);line->addWidget(search);line->addWidget(clear);
        auto *status=new QLabel;
        status->setObjectName("canImportStatus");
        layout->addWidget(status);
        table=new QTableWidget(0,7);
        table->setObjectName("canFrames");
        table->setHorizontalHeaderLabels({"CAN","RX/TX","Format","ID","DLC","D0 – D7",word("Count","Total","Anzahl")});
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(5,QHeaderView::Stretch);
        layout->addWidget(table);
        connect(search,&QLineEdit::textChanged,this,[this]{filter();});
        connect(direction,&QComboBox::currentIndexChanged,this,[this]{filter();});
        connect(clear,&QPushButton::clicked,this,[=]{table->setRowCount(0);status->clear();});
        connect(read,&QPushButton::clicked,this,[=]{
            static const QRegularExpression pattern(R"(^(?:\([0-9]+(?:\.[0-9]+)?\)\s+)?can([01])\s+([0-9A-Fa-f]{3}|[0-9A-Fa-f]{8})#((?:[0-9A-Fa-f]{2}){0,8})$)");
            const auto lines=input->toPlainText().split('\n',Qt::SkipEmptyParts);
            QList<Frame> frames;
            for(const auto &row:lines){
                const auto match=pattern.match(row.trimmed());
                const auto id=match.captured(2).toUInt(nullptr,16);
                const bool ext=match.captured(2).size()==8;
                if(!match.hasMatch() || id>(ext?0x1fffffffu:0x7ffu)){
                    status->setText(word("Invalid line ","Linha inválida ","Ungültige Zeile ")+QString::number(frames.size()+1));
                    return;
                }
                frames.append(Frame{match.captured(1).toInt()+1,ext,id,QByteArray::fromHex(match.captured(3).toLatin1())});
            }
            for(const auto &f:frames)record(f,"RX",1);
            status->setText(QString("RX: %1").arg(frames.size()));
            filter();
        });
        auto *test=new QWidget;
        addTab(test,word("CAN Test Output","Teste de saída CAN","CAN-Testausgabe"));
        auto *column=new QVBoxLayout(test);
        auto *group=new QGroupBox(word("Offline simulation • No CAN transmission","Simulação offline • Sem transmissão CAN","Offline-Simulation • Kein CAN-Versand"));
        column->addWidget(group);column->addStretch();
        auto *form=new QFormLayout(group);
        auto *bus=new QComboBox;bus->addItems({"CAN 1","CAN 2"});
        auto *format=new QComboBox;format->addItems({"11 bit","29 bit"});
        auto *id=new QLineEdit;id->setObjectName("canTestId");id->setPlaceholderText("123 / 0x7B");
        auto *rate=new QComboBox;rate->addItem(word("Manual","Manual","Manuell"),1);
        for(int n:{1,5,10,20,50,100,200})rate->addItem(QString::number(n)+" Hz",n);
        auto *length=new QSpinBox;length->setRange(1,8);length->setValue(8);
        form->addRow("CAN",bus);form->addRow("Format",format);form->addRow("CAN ID",id);
        form->addRow(word("Rate (1 s)","Frequência (1 s)","Rate (1 s)"),rate);form->addRow("DLC",length);
        QList<QSpinBox*> bytes;
        for(int i=0;i<8;++i){
            auto *byte=new QSpinBox;byte->setRange(0,255);bytes.append(byte);
            form->addRow("D"+QString::number(i),byte);
            connect(length,&QSpinBox::valueChanged,this,[=](int n){form->setRowVisible(byte,i<n);});
        }
        auto *run=new QPushButton(word("Simulate and inspect","Simular e analisar","Simulieren und prüfen"));
        run->setObjectName("canSimulate");
        auto *error=new QLabel;
        form->addRow(run);form->addRow(error);
        connect(run,&QPushButton::clicked,this,[=]{
            const auto raw=id->text().trimmed();
            bool ok=false;
            const auto number=raw.toUInt(&ok,raw.startsWith("0x",Qt::CaseInsensitive)?16:10);
            const bool ext=format->currentIndex()==1;
            if(!ok || number>(ext?0x1fffffffu:0x7ffu)){
                error->setText(word("Invalid CAN ID","ID CAN inválido","Ungültige CAN-ID"));return;
            }
            error->clear();
            QByteArray data;
            for(int i=0;i<length->value();++i)data.append(char(bytes[i]->value()));
            record({bus->currentIndex()+1,ext,number,data},"TX",rate->currentData().toInt());
            direction->setCurrentIndex(0);search->clear();filter();setCurrentIndex(0);
        });
    }
};
}
