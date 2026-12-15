#pragma once
#include <QTabWidget>
#include <QTabBar>
#include <QStyle>
#include <QScrollArea>
#include <QToolButton>
#include <QToolTip>
#include <QPainter>
#include <QPainterPath>
#include <QGridLayout>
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
class CanPackageGroup final : public QWidget {
    QString caption;
public:
    explicit CanPackageGroup(QString title):caption(title){}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int edge=fontMetrics().horizontalAdvance(caption)+26;
        const int w=width()-1,h=height()-1;
        QPainterPath outline;
        outline.moveTo(1,8);outline.quadTo(1,1,8,1);outline.lineTo(edge-6,1);
        outline.quadTo(edge,1,edge,8);outline.quadTo(edge,15,edge+7,15);
        outline.lineTo(w-6,15);outline.quadTo(w,15,w,21);
        outline.lineTo(w,h-6);outline.quadTo(w,h,w-6,h);
        outline.lineTo(7,h);outline.quadTo(1,h,1,h-6);outline.closeSubpath();
        p.setPen(QPen(QColor("#d32b23"),1.5));p.setBrush(QColor("#202022"));p.drawPath(outline);
        p.setPen(Qt::white);p.drawText(QRect(11,1,edge-12,20),Qt::AlignVCenter|Qt::AlignLeft,caption);
    }
};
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
        layout->addWidget(new QLabel(word("Offline • RX = pasted frames",
            "Offline • RX = mensagens coladas","Offline • RX = eingefügte Daten")));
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
        direction->addItem("RX");direction->hide();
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
        for(int i=1;i<=4;++i)addPackage(i);
        tabBar()->hide();
        setStyleSheet("QTabWidget::pane{border:0;}");
    }
private:
    void addPackage(int n){
        const auto title=word("CAN Test Output ","Teste de saída CAN ","CAN-Testausgang ")+QString::number(n);
        auto *scroll=new QScrollArea;
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        addTab(scroll,title);
        auto *page=new QWidget;
        page->setObjectName("package"+QString::number(n));
        scroll->setWidget(page);
        page->setStyleSheet("CanPackageGroup QLabel,QLabel{background:transparent;color:white;font:9pt 'Segoe UI';}"
            "QComboBox,QLineEdit,QSpinBox{background:#eee;color:#171719;border:1px solid #87878b;padding:1px 4px;min-height:18px;}"
            "QComboBox QAbstractItemView{background:#eee;color:#151515;selection-background-color:#1677bd;}"
            "QToolButton{color:#16b5fa;background:transparent;border:0;font-weight:bold;}"
            "QLineEdit[invalid=true]{background:#ffd3ce;}");
        auto *column=new QVBoxLayout(page);
        column->setContentsMargins(5,2,6,6);column->setSpacing(6);
        auto *heading=new QLabel(title);
        heading->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;");
        column->addWidget(heading);
        auto group=[column](QString label){
            auto *box=new CanPackageGroup(label);
            column->addWidget(box);
            auto *grid=new QGridLayout(box);
            grid->setContentsMargins(12,26,10,9);grid->setVerticalSpacing(4);
            grid->setHorizontalSpacing(5);grid->setColumnMinimumWidth(0,164);grid->setColumnStretch(3,1);
            return grid;
        };
        auto row=[](QGridLayout *grid,int i,QString label,QWidget *field,QString hint){
            auto *help=new QToolButton;
            help->setText("?");help->setFixedSize(20,21);help->setToolTip(hint);
            help->setAccessibleName(label+" ?");
            QObject::connect(help,&QToolButton::clicked,help,[help,hint]{
                QToolTip::showText(help->mapToGlobal(QPoint(0,21)),hint,help);
            });
            field->setAccessibleName(label);
            field->setFixedWidth(qobject_cast<QComboBox*>(field)?165:126);
            grid->addWidget(new QLabel(label),i,0);grid->addWidget(help,i,1);
            grid->addWidget(field,i,2,Qt::AlignLeft);
        };
        auto *config=group(word("CAN Test Output package ","Pacote de teste CAN ","CAN-Testpaket ")+QString::number(n));
        auto *rate=new QComboBox;
        rate->setObjectName("canRate");
        rate->addItem(word("Manual","Manual","Manuell"));
        for(int hz:{1,5,10,20,50,100,200})rate->addItem(QString::number(hz)+"Hz");
        row(config,0,word("Auto send","Envio automático","Automatisch senden"),rate,
            word("Manual or periodic transmission","Envio manual ou periódico","Manuell oder periodisch"));
        auto *bus=new QComboBox;bus->addItems({"CAN 1","CAN 2"});
        row(config,1,"CAN Bus",bus,word("Select the CAN channel","Selecionar canal CAN","CAN-Kanal wählen"));
        auto *format=new QComboBox;format->setObjectName("canIdType");
        format->addItems({word("Standard","Normal","Standard"),word("Extended","Estendido","Erweitert")});
        row(config,2,word("CAN Message ID Type","Tipo de ID CAN","CAN-ID-Typ"),format,"Standard: 11 bit / Extended: 29 bit");
        auto hexField=[format](bool identifier){
            auto *edit=new QLineEdit(identifier?"0x1":"0x0");
            auto validate=[edit,format,identifier](bool normalize){
                const auto raw=edit->text().trimmed();
                bool ok=false;
                const uint value=raw.toUInt(&ok,raw.startsWith("0x",Qt::CaseInsensitive)?16:10);
                ok=ok && value<=(identifier?(format->currentIndex()?0x1fffffffu:0x7ffu):255u);
                edit->setProperty("invalid",!ok);
                edit->style()->unpolish(edit);edit->style()->polish(edit);edit->update();
                if(ok && normalize)edit->setText("0x"+QString::number(value,16).toUpper());
            };
            QObject::connect(edit,&QLineEdit::editingFinished,edit,[validate]{validate(true);});
            QObject::connect(edit,&QLineEdit::textChanged,edit,[validate]{validate(false);});
            if(identifier)QObject::connect(format,&QComboBox::currentIndexChanged,edit,[validate]{validate(true);});
            return edit;
        };
        auto *id=hexField(true);id->setObjectName("canTestId");
        row(config,3,word("CAN Message ID","ID da mensagem CAN","CAN-Nachrichten-ID"),id,"0 – 0x7FF / 0 – 0x1FFFFFFF");
        auto *data=group(word("Data","Dados","Daten"));
        auto *length=new QSpinBox;length->setObjectName("canLength");length->setRange(1,8);length->setValue(8);
        length->setButtonSymbols(QAbstractSpinBox::NoButtons);
        row(data,0,word("Length","Comprimento","Länge"),length,"1 – 8 bytes");
        for(int i=0;i<8;++i){
            auto *byte=hexField(false);byte->setObjectName("canD"+QString::number(i));
            row(data,i+1,"D"+QString::number(i),byte,"0 – 255 / 0x00 – 0xFF");
            connect(length,&QSpinBox::valueChanged,byte,[byte,i](int size){byte->setEnabled(i<size);});
        }
        auto *send=group(word("Send","Enviar","Senden"));
        auto *button=new QPushButton(word("Send package","Enviar pacote","Paket senden"));
        button->setObjectName("canSend");button->setEnabled(false);button->setFixedSize(150,27);
        button->setToolTip(word("Offline • No CAN transmission","Offline • Sem transmissão CAN","Offline • Kein CAN-Versand"));
        send->addWidget(button,0,0,Qt::AlignLeft);
        column->addStretch();
    }
};
}
