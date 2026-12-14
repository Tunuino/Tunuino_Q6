#pragma once
#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QTabWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QMap>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cmath>

namespace tunuino {
// Native project controls. Legacy section files remain available for exchanging settings.
class F4Draft final : public QWidget {
    struct Field {
        QString key, label, unit;
        double low, high;
        int decimals;
        double step;
        int rows, cols;
        QStringList options;
    };
    struct Group {QString id,title; QList<Field> fields;};
    static const QList<Group> &catalog(){
        static const QList<Group> groups={
        {"idle","Idle settings|Ralenti|Leerlauf",{
            {"idleMode","Control mode|Modo de controlo|Regelungsart","",0,0,0,0,1,1,{"Open Loop + Closed Loop","Open Loop"}},
            {"manIdlePosition","Manual position|Posição manual|Manuelle Stellung","%",0,100,0,0,1,1,{}},
            {"idle_solenoidFrequency","Solenoid frequency|Frequência da válvula|Ventilfrequenz","Hz",0,3000,0,1,1,1,{}},
            {"maxIdleVss","Maximum speed|Velocidade máxima|Höchstgeschwindigkeit","kph",0,100,0,1,1,1,{}},
            {"idlePidRpmUpperLimit","Upper RPM margin|Margem superior de RPM|Obere Drehzahlmarge","RPM",0,500,0,1,1,1,{}},
            {"idlePidRpmDeadZone","RPM deadband|Zona morta de RPM|Drehzahltotband","RPM",0,800,0,1,1,1,{}},
            {"idlePidDeactivationTpsThreshold","TPS cutoff|Limite TPS|TPS-Grenze","%",0,50,0,1,1,1,{}},
            {"useIdleTimingPidControl","Timing PID|PID da ignição|Zündungs-PID","",0,0,0,0,1,1,{"false","true"}},
        }},
        {"idlePid","PID|PID|PID",{
            {"idleRpmPid_pFactor","P|P|P","",-10000,10000,4,0,1,1,{}},
            {"idleRpmPid_iFactor","I|I|I","",-10000,10000,4,0,1,1,{}},
            {"idleRpmPid_dFactor","D|D|D","",-10000,10000,4,0,1,1,{}},
            {"idleRpmPid_periodMs","Period|Período|Periode","ms",0,3000,0,1,1,1,{}},
            {"idleRpmPid_minValue","Minimum|Mínimo|Minimum","",-30000,30000,0,1,1,1,{}},
            {"idleRpmPid_maxValue","Maximum|Máximo|Maximum","",-30000,30000,0,1,1,1,{}},
            {"idleRpmPid_offset","Offset|Desvio|Offset","",-1000,1000,0,1,1,1,{}},
        }},
        {"idleTarget","Target RPM|RPM alvo|Solldrehzahl",{
            {"cltIdleRpmBins","Coolant temperature|Temperatura do líquido|Kühlmitteltemperatur","C",-40,250,0,2.0,1,16,{}},
            {"cltIdleRpm","Target RPM|RPM alvo|Solldrehzahl","RPM",0,5000,0,20.0,1,16,{}},
        }},
        {"idleTiming","Idle ignition|Ignição ao ralenti|Leerlaufzündung",{
            {"idleTimingPid_pFactor","P|P|P","",-10000,10000,4,0,1,1,{}},
            {"idleTimingPid_iFactor","I|I|I","",-10000,10000,4,0,1,1,{}},
            {"idleTimingPid_dFactor","D|D|D","",-10000,10000,4,0,1,1,{}},
            {"idleTimingPid_periodMs","Period|Período|Periode","ms",0,3000,0,1,1,1,{}},
            {"idleAdvanceBins","Engine speed|Rotação|Drehzahl","RPM",0,12000,0,50.0,1,8,{}},
            {"idleAdvance","Advance|Avanço|Frühzündung","deg",-20,90,1,0,1,8,{}},
        }},
        {"boost","Boost settings|Pressão do turbo|Ladedruck",{
            {"isBoostControlEnabled","Boost control|Controlo do turbo|Ladedruckregelung","",0,0,0,0,1,1,{"false","true"}},
            {"boostType","Control mode|Modo de controlo|Regelungsart","",0,0,0,0,1,1,{"Open Loop","Open + Closed Loop"}},
            {"boostPwmFrequency","PWM frequency|Frequência PWM|PWM-Frequenz","Hz",0,3000,0,1,1,1,{}},
            {"boostControlMinRpm","Minimum RPM|RPM mínima|Mindestdrehzahl","",0,25000,0,1,1,1,{}},
            {"boostControlMinTps","Minimum TPS|TPS mínimo|TPS-Minimum","",0,100,0,1,1,1,{}},
            {"boostControlMinMap","Minimum MAP|MAP mínimo|MAP-Minimum","",0,1000,0,1,1,1,{}},
            {"boostControlSafeDutyCycle","Fallback duty|Ciclo de segurança|Ersatz-Tastgrad","%",0,100,0,1,1,1,{}},
            {"minimumBoostClosedLoopMap","Closed loop minimum MAP|MAP mínimo em malha fechada|Mindest-MAP für Regelung","kPa",0,1000,0,1,1,1,{}},
        }},
        {"boostPid","Closed loop PID|PID em malha fechada|Geschlossener Regelkreis",{
            {"boostPid_pFactor","P|P|P","",-10000,10000,4,0,1,1,{}},
            {"boostPid_iFactor","I|I|I","",-10000,10000,4,0,1,1,{}},
            {"boostPid_dFactor","D|D|D","",-10000,10000,4,0,1,1,{}},
            {"boostPid_periodMs","Period|Período|Periode","ms",0,3000,0,1,1,1,{}},
            {"boostPid_offset","Offset|Desvio|Offset","",-1000,1000,0,1,1,1,{}},
            {"boostPid_minValue","Minimum|Mínimo|Minimum","",-30000,30000,0,1,1,1,{}},
            {"boostPid_maxValue","Maximum|Máximo|Maximum","",-30000,30000,0,1,1,1,{}},
        }},
        {"boostMap","Boost tables|Mapas do turbo|Ladedrucktabellen",{
            {"boostRpmBins","Engine speed|Rotação|Drehzahl","RPM",0,25000,0,100.0,1,8,{}},
            {"boostLoadBins","Load|Carga|Last","",0,1000,0,1,1,8,{}},
            {"boostTableOpenLoop","Open loop duty (%)|Ciclo em malha aberta (%)|Tastgrad (%)","",0,100,1,0.5,8,8,{}},
            {"boostTableClosedLoop","Closed loop target|Alvo em malha fechada|Sollwert","",0,3000,0,2.0,8,8,{}},
        }},
        {"boostTrim","Corrections|Correções|Korrekturen",{
            {"gearBasedOpenLoopBoostAdder","Gear correction|Correção por mudança|Gangkorrektur","%",-63,63,1,0.5,1,10,{}},
            {"cltBoostCorrBins","CLT|CLT|CLT","C",-100,250,2,0,1,5,{}},
            {"cltBoostCorr","CLT multiplier|Fator CLT|CLT-Faktor","ratio",0,5,2,0,1,5,{}},
            {"iatBoostCorrBins","IAT|IAT|IAT","C",-100,250,2,0,1,5,{}},
            {"iatBoostCorr","IAT multiplier|Fator IAT|IAT-Faktor","ratio",0,5,2,0,1,5,{}},
        }},
        {"launch","Launch control|Controlo de arranque|Startregelung",{
            {"launchControlEnabled","Launch control|Controlo de arranque|Startregelung","",0,0,0,0,1,1,{"false","true"}},
            {"launchActivationMode","Activation|Ativação|Aktivierung","",0,0,0,0,1,1,{"Launch Button","Clutch Down Switch","Speed Based","Brake Pedal"}},
            {"launchRpm","Launch RPM|RPM de arranque|Startdrehzahl","rpm",0,20000,0,1,1,1,{}},
            {"launchRpmWindow","RPM window|Janela de RPM|Drehzahlfenster","RPM",0,8000,0,1,1,1,{}},
            {"launchActivateDelay","Activation delay|Atraso de ativação|Aktivierungsverzögerung","",0,20000,0,0,1,1,{}},
            {"launchTpsThreshold","TPS threshold|Limiar TPS|TPS-Schwelle","",0,20000,0,1,1,1,{}},
            {"launchSpeedThreshold","Speed threshold|Limiar de velocidade|Geschwindigkeitsschwelle","Kph",0,300,0,1,1,1,{}},
            {"launchFuelAdderPercent","Extra fuel|Combustível adicional|Zusatzkraftstoff","%",0,100,0,1,1,1,{}},
            {"enableLaunchRetard","Enable retard|Ativar atraso|Spätverstellung aktivieren","",0,0,0,0,1,1,{"false","true"}},
            {"launchTimingRetard","Timing retard|Atraso da ignição|Spätverstellung","deg",-180,180,2,0,1,1,{}},
            {"launchSmoothRetard","Smooth retard|Atraso progressivo|Sanfte Spätverstellung","",0,0,0,0,1,1,{"false","true"}},
            {"launchFuelCutEnable","Fuel cut|Corte de combustível|Kraftstoffabschaltung","",0,0,0,0,1,1,{"false","true"}},
            {"launchSparkCutEnable","Spark cut|Corte de ignição|Zündunterbrechung","",0,0,0,0,1,1,{"false","true"}},
            {"launchCorrectionsEndRpm","End RPM|RPM final|Enddrehzahl","",0,32000,0,1,1,1,{}},
            {"finalIgnitionCutPercentBeforeLaunch","Final ignition cut|Corte final da ignição|Letzte Zündunterbrechung","%",0,100,0,1,1,1,{}},
        }},
        {"als","Anti-lag|Anti-lag|Anti-Lag",{
            {"antiLagEnabled","Anti-lag|Anti-lag|Anti-Lag","",0,0,0,0,1,1,{"false","true"}},
            {"antiLagActivationMode","Activation|Ativação|Aktivierung","",0,0,0,0,1,1,{"Switch Input","Always Active"}},
            {"antiLagRpmTreshold","RPM threshold|Limiar de RPM|Drehzahlschwelle","rpm",0,20000,0,1,1,1,{}},
        }},
        {"shift","Shift cut|Corte na mudança|Schaltunterbrechung",{
            {"torqueReductionEnabled","Torque reduction|Redução de binário|Drehmomentreduzierung","",0,0,0,0,1,1,{"false","true"}},
            {"torqueReductionActivationMode","Activation|Ativação|Aktivierung","",0,0,0,0,1,1,{"Torque Reduction Button","Launch Button","Clutch Down Switch","Clutch Up Switch"}},
            {"torqueReductionArmingRpm","Arming RPM|RPM de ativação|Aktivierungsdrehzahl","rpm",0,20000,0,1,1,1,{}},
            {"torqueReductionArmingApp","Pedal threshold|Limiar do pedal|Pedalschwelle","",0,20000,0,1,1,1,{}},
            {"torqueReductionIgnitionCut","Ignition cut|Corte de ignição|Zündunterbrechung","%",0,100,0,1,1,1,{}},
            {"torqueReductionIgnitionRetard","Ignition retard|Atraso da ignição|Spätverstellung","deg",-180,180,2,0,1,1,{}},
            {"limitTorqueReductionTime","Limit duration|Limitar duração|Dauer begrenzen","",0,0,0,0,1,1,{"false","true"}},
            {"torqueReductionTime","Duration|Duração|Dauer","ms",1,2000,0,0,1,1,{}},
        }},
        {"can","CAN Bus settings|Definições CAN|CAN-Bus-Einstellungen",{
            {"canReadEnabled","Receive|Receção|Empfangen","",0,0,0,0,1,1,{"false","true"}},
            {"canWriteEnabled","Transmit|Transmissão|Senden","",0,0,0,0,1,1,{"false","true"}},
            {"canBaudRate","CAN 1|CAN 1|CAN 1","",0,0,0,0,1,1,{"50kbps","83.33kbps","100kbps","125kbps","250kbps","500kbps","1Mbps"}},
            {"can2BaudRate","CAN 2|CAN 2|CAN 2","",0,0,0,0,1,1,{"50kbps","83.33kbps","100kbps","125kbps","250kbps","500kbps","1Mbps"}},
        }},
        };
        return groups;
    }
    QString section;
    int lang;
    QTabWidget *tabs;
    QLabel *state;
    struct Cell {Field spec; QLineEdit *number; QComboBox *choice;};
    QMap<QString,Cell> cells;
    bool dirty=false;
    QString tr3(const QString &s)const{return s.split('|').value(lang,s);}
    QString option(const QString &s)const{
        static const QMap<QString,QString> words{
            {"false","Disabled|Desativado|Deaktiviert"},{"true","Enabled|Ativado|Aktiviert"},
            {"Open Loop","Open loop|Malha aberta|Steuerung"},
            {"Launch Button","Launch button|Botão de arranque|Starttaste"},
            {"Clutch Down Switch","Clutch down|Embraiagem premida|Kupplung getreten"},
            {"Clutch Up Switch","Clutch up|Embraiagem solta|Kupplung gelöst"},
            {"Speed Based","Speed based|Por velocidade|Geschwindigkeitsabhängig"},
            {"Brake Pedal","Brake pedal|Pedal do travão|Bremspedal"},
            {"Switch Input","Switch input|Interruptor|Schalteingang"},
            {"Always Active","Always active|Sempre ativo|Immer aktiv"},
            {"Torque Reduction Button","Torque reduction button|Botão de redução de binário|Taste zur Drehmomentreduzierung"}
        };
        if(s.contains("Closed Loop"))return tr3("Open + closed loop|Malha aberta e fechada|Steuerung und Regelung");
        return tr3(words.value(s,s));
    }
    void edited(){dirty=true;state->setText(tr3("Save project • Ctrl+S|Guardar projeto • Ctrl+S|Projekt speichern • Strg+S"));}
    QWidget *editor(const Field &f,const QString &key){
        Cell c{f,nullptr,nullptr};
        QWidget *widget;
        if(!f.options.isEmpty()){
            auto *box=c.choice=new QComboBox;
            box->addItem(QString::fromUtf8("—"),QString());
            for(const auto &v:f.options)box->addItem(option(v),v);
            connect(box,&QComboBox::currentIndexChanged,this,[this]{edited();});
            widget=box;
        }else{
            auto *line=c.number=new QLineEdit;
            line->setPlaceholderText(QString::fromUtf8("—"));
            line->setMaxLength(20);
            line->setToolTip(QString("%1   [%2 … %3] %4").arg(key).arg(f.low).arg(f.high).arg(f.unit));
            connect(line,&QLineEdit::textChanged,this,[this]{edited();});
            widget=line;
        }
        widget->setObjectName("f4_"+key);
        cells.insert(key,c);
        return widget;
    }
    void addGroup(const Group &g){
        auto *scroll=new QScrollArea;
        scroll->setWidgetResizable(true);
        auto *body=new QWidget;
        auto *layout=new QVBoxLayout(body);
        layout->setContentsMargins(6,5,6,6);
        auto *panel=new QGroupBox(tr3(g.title));
        auto *form=new QFormLayout(panel);
        form->setLabelAlignment(Qt::AlignLeft);
        form->setVerticalSpacing(4);
        layout->addWidget(panel);
        for(const auto &f:g.fields){
            const auto title=tr3(f.label)+(f.unit.isEmpty()?QString():" ("+f.unit+")");
            if(f.cols==1){
                auto *w=editor(f,f.key);w->setMaximumWidth(215);
                form->addRow(title,w);
            }else{
                auto *table=new QTableWidget(f.rows,f.cols);
                table->setObjectName("grid_"+f.key);
                table->horizontalHeader()->setDefaultSectionSize(72);
                table->verticalHeader()->setDefaultSectionSize(30);
                table->setFixedHeight(60+30*f.rows);
                for(int r=0;r<f.rows;r++)for(int col=0;col<f.cols;col++)
                    table->setCellWidget(r,col,editor(f,QString("%1.%2.%3").arg(f.key).arg(r).arg(col)));
                form->addRow(new QLabel(title));
                form->addRow(table);
            }
        }
        layout->addStretch();
        scroll->setWidget(body);
        tabs->addTab(scroll,tr3(g.title));
    }
    static bool valid(const Field &spec,const QJsonValue &v){
        if(!spec.options.isEmpty())return v.isString() && spec.options.contains(v.toString());
        if(!v.isDouble())return false;
        const double n=v.toDouble();
        if(!std::isfinite(n)||n<spec.low||n>spec.high)return false;
        double scaled=n*std::pow(10.,spec.decimals);
        if(std::abs(scaled-std::round(scaled))>1e-6)return false;
        if(spec.step>0){
            const double steps=n/spec.step;
            if(std::abs(steps-std::round(steps))>1e-6)return false;
        }
        return true;
    }
    QString invalid(const QString &key)const{
        return tr3("Invalid value|Valor inválido|Ungültiger Wert")+" — "+key;
    }
public:
    static bool validProject(const QJsonValue &controls,QString &error){
        if(controls.isUndefined())return true; // Older projects predate these editors.
        const auto reject=[&](QString key){error="Invalid project controls: "+key;return false;};
        if(!controls.isObject())return reject("controls");
        const auto data=controls.toObject();
        static const QStringList sections{"idle","boost","launch","als","shift","can"};
        for(auto part=data.begin();part!=data.end();++part){
            if(!sections.contains(part.key()) || !part.value().isObject())return reject(part.key());
            const auto values=part.value().toObject();
            QMap<QString,Field> schema;
            for(const auto &g:catalog())if(g.id.startsWith(part.key())){
                for(const auto &f:g.fields){
                    if(f.cols==1)schema.insert(f.key,f);
                    else for(int r=0;r<f.rows;r++)for(int col=0;col<f.cols;col++)
                        schema.insert(QString("%1.%2.%3").arg(f.key).arg(r).arg(col),f);
                }
            }
            for(auto it=values.begin();it!=values.end();++it){
                if(!schema.contains(it.key())||!valid(schema.value(it.key()),it.value()))return reject(part.key()+" / "+it.key());
            }
        }
        return true;
    }
    void loadProject(const QJsonObject &controls){
        QString error;
        restore({{"format","Tunuino.F4Draft.1"},{"section",section},{"values",controls.value(section).toObject()}},error);
    }
    F4Draft(QString id,QString language):section(id),lang(language=="pt"?1:language=="de"?2:0){
        setObjectName("f4Draft_"+id);
        auto *layout=new QVBoxLayout(this);
        auto *bar=new QHBoxLayout;
        auto *open=new QPushButton(tr3("Import .f4draft|Importar .f4draft|.f4draft importieren"));
        auto *save=new QPushButton(tr3("Export .f4draft|Exportar .f4draft|.f4draft exportieren"));
        state=new QLabel;
        bar->addWidget(open);bar->addWidget(save);bar->addWidget(state,1);
        auto *note=new QLabel(tr3("Proteus F4 • Saved with the project (.tnproj). No ECU writes.|Proteus F4 • Guardado no projeto (.tnproj). Sem escrita na ECU.|Proteus F4 • Im Projekt (.tnproj) gespeichert. Kein Schreiben auf die ECU."));
        note->setStyleSheet("color:#ffc45b;padding:3px;");
        note->setWordWrap(true);
        layout->addWidget(note);
        tabs=new QTabWidget;
        layout->addWidget(tabs,1);layout->addLayout(bar);
        for(const auto &g:catalog())if(g.id.startsWith(id,Qt::CaseSensitive))addGroup(g);
        connect(save,&QPushButton::clicked,this,[this,save]{
            QString error;const auto doc=snapshot(error);
            if(!error.isEmpty()){state->setText(error);return;}
            auto path=QFileDialog::getSaveFileName(this,tr3("Export .f4draft|Exportar .f4draft|.f4draft exportieren"),section+".f4draft","Tunuino (*.f4draft)");
            if(path.isEmpty())return;
            if(!path.endsWith(".f4draft",Qt::CaseInsensitive)){
                path+=".f4draft";
                if(QFileInfo::exists(path) && QMessageBox::question(this,save->text(),path+"?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            }
            QSaveFile file(path);const auto bytes=QJsonDocument(doc).toJson();
            if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit()){state->setText(file.errorString());return;}
            dirty=false;state->setText(QFileInfo(path).fileName());
        });
        connect(open,&QPushButton::clicked,this,[this]{
            auto path=QFileDialog::getOpenFileName(this,openTitle(),{},"Tunuino (*.f4draft)");
            if(path.isEmpty())return;
            QFile file(path);
            if(!file.open(QIODevice::ReadOnly)||file.size()>262144){state->setText(invalid(section));return;}
            if(dirty && QMessageBox::question(this,openTitle(),tr3("Replace unsaved changes?|Substituir alterações por guardar?|Ungespeicherte Änderungen ersetzen?"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            QString error;
            if(!restore(QJsonDocument::fromJson(file.readAll()).object(),error)){state->setText(error);return;}
            state->setText(QFileInfo(path).fileName());
        });
    }
    QString openTitle()const{return tr3("Import .f4draft|Importar .f4draft|.f4draft importieren");}
    QJsonObject snapshot(QString &error)const{
        error.clear();
        QJsonObject values;
        for(auto it=cells.cbegin();it!=cells.cend();++it){
            const auto &c=it.value();
            QJsonValue value;
            if(c.number){
                auto str=c.number->text().trimmed();
                if(str.isEmpty())continue;
                bool ok=false;double n=str.replace(',','.').toDouble(&ok);
                if(!ok){error=invalid(it.key());return {};}
                value=n;
            }else{
                if(!c.choice->currentIndex())continue;
                value=c.choice->currentData().toString();
            }
            if(!valid(c.spec,value)){error=invalid(it.key());return {};}
            values.insert(it.key(),value);
        }
        return {{"format","Tunuino.F4Draft.1"},{"section",section},{"values",values}};
    }
    bool restore(const QJsonObject &doc,QString &error){
        error.clear();
        if(doc.size()!=3||doc["format"]!="Tunuino.F4Draft.1"||doc["section"]!=section||!doc["values"].isObject()){
            error=invalid(section);return false;
        }
        const auto values=doc["values"].toObject();
        for(auto it=values.begin();it!=values.end();++it)
            if(!cells.contains(it.key())||!valid(cells.value(it.key()).spec,it.value())){error=invalid(it.key());return false;}
        for(auto it=cells.cbegin();it!=cells.cend();++it){
            auto &c=it.value();auto v=values.value(it.key());
            if(c.number)c.number->setText(v.isUndefined()?QString():QString::number(v.toDouble(),'f',c.spec.decimals));
            else c.choice->setCurrentIndex(v.isUndefined()?0:c.choice->findData(v.toString()));
        }
        dirty=false;state->clear();return true;
    }
};
}
