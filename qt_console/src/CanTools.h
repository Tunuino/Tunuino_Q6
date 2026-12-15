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
#include <QAction>
#include <QClipboard>
#include <QApplication>
#include <QFileDialog>
#include <QSaveFile>
#include <QMenu>
#include <QMessageBox>
#include <QShortcut>
#include <QMap>
#include <QSet>
#include <QLineEdit>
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
    struct Frame {
        int bus=1;
        bool out=false, extended=false;
        uint id=0;
        QByteArray data;
        double time=-1, period=-1;
        int count=0;
        quint64 key() const {
            return (quint64(bus)<<32)|(quint64(out)<<31)|(quint64(extended)<<30)|id;
        }
    };
    struct Cell : QTableWidgetItem {
        using QTableWidgetItem::QTableWidgetItem;
        bool operator<(const QTableWidgetItem &other)const override{
            if(data(Qt::UserRole).isValid())return data(Qt::UserRole).toDouble()<other.data(Qt::UserRole).toDouble();
            return QTableWidgetItem::operator<(other);
        }
    };
    QString language;
    QString word(QString en,QString pt,QString de) const {
        return language=="pt"?pt:language=="de"?de:en;
    }
    QTableWidget *table;
    QComboBox *mode,*ids,*bytes;
    QLabel *status;
    QList<Frame> history;
    QMap<quint64,Frame> latest;
    QSet<uint> excluded;
    const QStringList columns{"Bus","Dir","ID","Count","Time","Len","D0","D1","D2","D3","D4","D5","D6","D7","Period"};
    QStringList fields(const Frame &f)const{
        auto seconds=[](double n){return n<0?QString():QString::number(n,'f',4);};
        QStringList row{QString("CAN %1").arg(f.bus),f.out?"Out":"In",
            ids->currentIndex()?QString::number(f.id):"0x"+QString::number(f.id,16).toUpper().rightJustified(f.extended?8:3,'0'),
            QString::number(f.count),seconds(f.time),QString::number(f.data.size())};
        for(int i=0;i<8;++i){
            if(i>=f.data.size()){row<<QString();continue;}
            const int v=quint8(f.data.at(i));
            row<<(bytes->currentIndex()==1?QString::number(v):bytes->currentIndex()==2?
                QString::number(v,2).rightJustified(8,'0'):QString::number(v,16).toUpper().rightJustified(2,'0'));
        }
        row<<seconds(f.period);
        return row;
    }
    bool externalMode()const{return mode->currentData().toString()=="bsdLin";}
    void redraw(){
        table->setSortingEnabled(false);
        table->setRowCount(0);
        for(const auto &f:latest){
            if(externalMode())break;
            if(excluded.contains(f.id))continue;
            const int r=table->rowCount();
            table->insertRow(r);
            const auto row=fields(f);
            for(int col=0;col<row.size();++col){
                auto *cell=new Cell(row[col]);
                if(col==2)cell->setData(Qt::UserRole,f.id);
                else if(col>=6 && col<14)cell->setData(Qt::UserRole,col-6<f.data.size()?int(quint8(f.data.at(col-6))):-1);
                else if(col>=3)cell->setData(Qt::UserRole,row[col].isEmpty()?-1.:row[col].toDouble());
                table->setItem(r,col,cell);
            }
        }
        table->setSortingEnabled(true);
    }
    void excludeSelection(){
        auto next=excluded;
        for(auto index:table->selectionModel()->selectedRows(2))
            next.insert(index.data(Qt::UserRole).toUInt());
        if(next.size()>128){status->setText(word("Maximum 128 IDs","Máximo de 128 IDs","Maximal 128 IDs"));return;}
        excluded=next;
        redraw();
    }
public:
    bool importFrames(const QString &text){
        if(externalMode())return false;
        static const QRegularExpression pattern(R"(^(?:\(([0-9]+(?:\.[0-9]+)?)\)\s+)?(?:(RX|TX)\s+)?can([01])\s+([0-9A-Fa-f]{3}|[0-9A-Fa-f]{8})#((?:[0-9A-Fa-f]{2}){0,8})$)");
        QList<Frame> pending;
        int line=0;
        for(const auto &raw:text.split('\n')){
            ++line;
            if(raw.trimmed().isEmpty())continue;
            const auto m=pattern.match(raw.trimmed());
            Frame f;
            f.extended=m.captured(4).size()==8;
            f.id=m.captured(4).toUInt(nullptr,16);
            bool ok=true;
            if(!m.captured(1).isEmpty())f.time=m.captured(1).toDouble(&ok);
            if(!m.hasMatch() || !ok || f.id>(f.extended?0x1fffffffu:0x7ffu)){
                status->setText(word("Invalid line ","Linha inválida ","Ungültige Zeile ")+QString::number(line));
                return false;
            }
            f.out=m.captured(2)=="TX";
            if(excluded.contains(f.id) || (mode->currentIndex()==1 && f.out) || (mode->currentIndex()==2 && !f.out))continue;
            f.bus=m.captured(3).toInt()+1;
            f.data=QByteArray::fromHex(m.captured(5).toLatin1());
            pending.append(f);
        }
        for(auto f:pending){
            auto &previous=latest[f.key()];
            f.count=previous.count+1;
            if(f.time>=0 && (!previous.count || previous.time>=0))
                f.period=!previous.count?0:(f.time>=previous.time?f.time-previous.time:-1);
            previous=f;
            history.append(f);
        }
        redraw();
        status->setText(word("Offline • Imported ","Offline • Importadas ","Offline • Importiert ")+QString::number(pending.size()));
        return true;
    }
    bool saveFrames(const QString &path)const{
        if(externalMode())return false;
        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly))return false;
        auto write=[&](const QStringList &row){
            const auto data=(row.join(';')+"\r\n").toUtf8();
            return file.write(data)==data.size();
        };
        if(!write(columns))return false;
        for(const auto &f:history)if(!write(fields(f)))return false;
        return file.commit();
    }
    explicit CanTools(QString code):language(code){
        setObjectName("offlineCanTools");
        auto *view=new QWidget;
        auto *layout=new QVBoxLayout(view);
        layout->setContentsMargins(5,2,6,6);layout->setSpacing(4);
        const auto title=word("CAN Analyzer","Analisador CAN","CAN-Analyse");
        addTab(view,title);
        auto *heading=new QLabel(title);
        heading->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;");
        layout->addWidget(heading);
        auto *box=new CanPackageGroup(title);
        layout->addWidget(box,5);layout->addStretch(1);
        auto *inside=new QVBoxLayout(box);
        inside->setContentsMargins(10,26,10,9);inside->setSpacing(5);
        box->setStyleSheet("QLabel{background:transparent;color:#eee;} QComboBox{background:#eee;color:#171719;border:1px solid #87878b;padding:1px 4px;min-height:18px;}"
            "QComboBox QAbstractItemView{background:#eee;color:#151515;selection-background-color:#1677bd;}"
            "QPushButton{padding:3px 8px;min-height:15px;background:#37373a;color:white;border:1px solid #626266;border-radius:3px;} QPushButton:hover{background:#555559;}"
            "QToolButton{color:#18bafa;background:transparent;border:0;font-weight:bold;}");
        auto *top=new QHBoxLayout;
        inside->addLayout(top);
        top->addWidget(new QLabel(word("CAN Analyzer Enable","Ativar analisador CAN","CAN-Analyse aktivieren")));
        auto *help=new QToolButton;help->setText("?");
        help->setToolTip(word("Offline: paste candump with Ctrl+V. Prefix can0 or can1 with RX or TX. Disabled stops capture, not file import.",
            "Offline: cole candump com Ctrl+V. Use RX ou TX antes de can0 ou can1. Desativar a captura permite importar ficheiros.",
            "Offline: candump mit Strg+V einfügen. RX oder TX vor can0 oder can1. Import auch bei deaktivierter Aufnahme."));
        connect(help,&QToolButton::clicked,this,[help]{QToolTip::showText(help->mapToGlobal(QPoint(0,20)),help->toolTip(),help);});
        top->addWidget(help);
        mode=new QComboBox;mode->setObjectName("canCaptureMode");
        mode->addItems({word("Disabled","Desativado","Deaktiviert"),
            word("Enabled, CAN incoming data only","Ativado, só receção CAN","Aktiviert, nur CAN-Empfang"),
            word("Enabled, CAN outgoing data only","Ativado, só transmissão CAN","Aktiviert, nur CAN-Versand"),
            word("Enabled, CAN incoming+outgoing data","Ativado, receção e transmissão CAN","Aktiviert, CAN-Empfang und -Versand")});
        mode->addItem(word("Enabled, BSD/LIN","Ativado, BSD/LIN","Aktiviert, BSD/LIN"),"bsdLin");
        mode->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        top->addWidget(mode);
        status=new QLabel;status->setWordWrap(true);
        const auto offline=word("Offline • No live capture. Ctrl+V to paste CAN data.","Offline • Sem captura em direto. Cole dados CAN com Ctrl+V.","Offline • Keine Live-Aufnahme. CAN-Daten mit Strg+V einfügen.");
        status->setText(offline);top->addWidget(status,1);
        auto *bar=new QHBoxLayout;inside->addLayout(bar);
        auto button=[bar](QString label,QString name){
            auto *b=new QPushButton(label);b->setObjectName(name);bar->addWidget(b);return b;
        };
        auto *reset=button(word("Reset data","Repor dados","Zurücksetzen"),"canReset");
        auto *save=button(word("Save data","Guardar dados","Speichern"),"canSave");
        auto *clear=button(word("Clear filter","Limpar filtro","Filter löschen"),"canClearFilter");
        auto display=[&](QString label,QString name){
            bar->addWidget(new QLabel(label));
            auto *combo=new QComboBox;combo->setObjectName(name);
            combo->addItems({word("Hexadecimal","Hexadecimal","Hexadezimal"),word("Decimal","Decimal","Dezimal")});
            bar->addWidget(combo);
            connect(combo,&QComboBox::currentIndexChanged,this,[this]{redraw();});
            return combo;
        };
        ids=display("ID:","canIdDisplay");
        bytes=display(word("Message:","Mensagem:","Nachricht:"),"canByteDisplay");
        bytes->addItem(word("Binary","Binário","Binär"));
        auto *hint=new QLabel(word("Saved list of CAN messages","Lista de mensagens CAN","Liste der CAN-Nachrichten"));
        hint->setWordWrap(true);bar->addWidget(hint,1);
        table=new QTableWidget(0,columns.size());
        table->setObjectName("canFrames");
        table->setHorizontalHeaderLabels(columns);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        table->verticalHeader()->hide();
        table->verticalHeader()->setDefaultSectionSize(21);
        table->setStyleSheet("QTableWidget{background:#202022;border:0;gridline-color:#48484c;color:white;selection-background-color:#963122;}"
            "QHeaderView::section{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #ededed,stop:1 #aaa);color:#171717;font:bold 8pt 'Segoe UI';border:0;padding:3px;}");
        auto *header=table->horizontalHeader();
        header->setMinimumSectionSize(36);
        header->setSectionResizeMode(QHeaderView::Stretch);
        header->setSortIndicator(2,Qt::AscendingOrder);
        table->setSortingEnabled(true);
        inside->addWidget(table,1);
        connect(bytes,&QComboBox::currentIndexChanged,this,[header,this]{
            header->setMinimumSectionSize(bytes->currentIndex()==2?78:36);
        });

        connect(reset,&QPushButton::clicked,this,[=]{history.clear();latest.clear();redraw();status->setText(offline);});
        connect(clear,&QPushButton::clicked,this,[this]{excluded.clear();redraw();});
        connect(save,&QPushButton::clicked,this,[=]{
            const auto path=QFileDialog::getSaveFileName(this,save->text(),"CAN.skv","SKV (*.skv)");
            if(!path.isEmpty() && !saveFrames(path))QMessageBox::warning(this,title,word("Save failed","Erro ao guardar","Speichern fehlgeschlagen"));
        });
        const auto external=word("Offline • Proteus F4 requires an external BSD/LIN module and compatible firmware.",
            "Offline • A Proteus F4 requer um módulo BSD/LIN externo e firmware compatível.",
            "Offline • Proteus F4 benötigt ein externes BSD/LIN-Modul und passende Firmware.");
        status->setObjectName("canModeStatus");
        const auto canHint=hint->text(),canHelp=help->toolTip();
        connect(mode,&QComboBox::currentIndexChanged,this,[=]{
            const bool can=!externalMode();
            status->setText(can?offline:external);
            help->setToolTip(can?canHelp:external);
            hint->setText(can?canHint:QString("BSD/LIN"));
            reset->setEnabled(can);save->setEnabled(can);clear->setEnabled(can);
            table->setContextMenuPolicy(can?Qt::CustomContextMenu:Qt::NoContextMenu);
            redraw();
        });
        auto paste=[this]{importFrames(QApplication::clipboard()->text());};
        auto *shortcut=new QShortcut(QKeySequence::Paste,view);
        shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(shortcut,&QShortcut::activated,this,paste);
        auto *hideIds=new QAction(word("Filter selected IDs","Filtrar IDs selecionados","Ausgewählte IDs filtern"),table);
        hideIds->setObjectName("canFilterSelected");
        connect(hideIds,&QAction::triggered,this,[this]{excludeSelection();});
        table->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(table,&QWidget::customContextMenuRequested,this,[=](QPoint point){
            QMenu menu(table);
            menu.addAction(word("Clear all filters","Limpar todos os filtros","Alle Filter löschen")+QString(" (%1 IDs)").arg(excluded.size()),this,[clear]{clear->click();});
            hideIds->setEnabled(!table->selectionModel()->selectedRows().isEmpty());
            menu.addAction(hideIds);
            auto *list=menu.addMenu(word("Filtered IDs","IDs filtrados","Gefilterte IDs"));
            list->setEnabled(!excluded.isEmpty());
            for(uint id:excluded)list->addAction("0x"+QString::number(id,16).toUpper(),this,[this,id]{excluded.remove(id);redraw();});
            menu.addSeparator();
            menu.addAction(word("Paste candump","Colar candump","candump einfügen"),this,paste);
            menu.exec(table->viewport()->mapToGlobal(point));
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
