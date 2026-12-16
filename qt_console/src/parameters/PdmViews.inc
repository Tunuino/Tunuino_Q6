// Offline PDM editors. Keys are independent of tree order and retain the original
// supply, reset and bus rate identifiers for existing projects.
static void appendPdmViews(QList<Group> &result){
    const QStringList toggle{"false","true"};
    QStringList outputs{"Disabled","Always on","Always on (no wakeup pulse in low power mode)",
        "ECU Supply","ECU Supply, power hold","ECU Auxiliary Supply","ECU Auxiliary Supply, power hold",
        "Starter motor solenoid","Turn signal light, Constant flashing","Turn signal light, Left",
        "Turn signal light, Right","Horn","Windshield Washer Pump","Wipers, Low speed","Wipers, High speed",
        "Wipers, PWM","Lights, Low Beam","Lights, High Beam","Lights, Park","Lights, Brake"};
    QStringList inputs{"No direct function","Ignition on","Starter","Reset PDM faults",
        "Turn signal, Left","Turn signal, Right","Turn signal, Hazard","Horn","Wipers, Intermittent",
        "Wipers, Low speed","Wipers, High speed","Wipers, Park","Windshield Washer","Lights, Low Beam",
        "Lights, High Beam","Lights, Park","Lights, Brake","Lights, Flash to pass"};
    for(int n=1;n<=6;++n)outputs<<QString("PDM User Output %1").arg(n);
    for(int n=1;n<=6;++n){
        const auto direct=QString("Direct PDM Output control %1").arg(n);
        outputs<<direct;inputs<<direct;
    }
    for(auto action:QStringList{"Up","Down","Reset"})
        for(int n=1;n<=6;++n)inputs<<QString("PDM Counter %1 %2").arg(n).arg(action);
    inputs<<"Actuator Control 1"<<"Actuator Control 2"<<"Actuator Control 3"<<"Main power safety shutdown";
    outputs<<"Controlled from ECU";
    const QStringList operators{"== (equal to)","!= (not equal to)","> (greater than)","< (less than)",
        ">= (greater than or equal to)","<= (less than or equal to)","> (greater than) with hysteresis",
        "< (less than) with hysteresis","== variable","!= variable","> variable","< variable",">= variable",
        "<= variable","> variable, with hysteresis","< variable, with hysteresis",
        ".mask != 0 (bitmask any set)",".mask == mask (bitmask all set)",".mask == 0 (bitmask none set)"};
    for(int module=1;module<=2;++module){
        const auto root=QString("pdmView%1").arg(module);
        QString prefix,group;
        auto page=[&](QString id,QString title){
            prefix=root+id;
            group=title;
            result.append(Group{prefix,title,{}});
        };
        auto add=[&](QString suffix,QString title,QStringList options,double low=0,double high=0,int decimals=0,QString unit={}){
            result.last().fields.append(Field{prefix+suffix,title,unit,low,high,decimals,0,1,1,options,group});
        };
        auto num=[&](QString k,QString title,double low=-1e6,double high=1e6,int decimals=3){
            add(k,title,{},low,high,decimals);
        };
        auto condition=[&](QString k){
            add(k+"VariableDescription","Variable|Variável|Variable",{});
            add(k+"Operator","Operator|Operador|Operator",operators);
            num(k+"Value","Value|Valor|Wert");
            add(k+"CompareDescription","Variable 2|Variável 2|Variable 2",{});
            num(k+"Hysteresis","Hysteresis|Histerese|Hysterese",0);
            add(k+"Mask","Bit mask|Máscara de bits|Bitmaske",{},0,4294967295.0,0,"ID");
        };
        page("Version","PDM Version|Versão do PDM|PDM-Version");
        page("Functions","Output functions|Funções das saídas|Ausgangsfunktionen");
        for(int i=1;i<=20;++i){
            auto k=QString::number(i);
            add(k+"Function","Function|Função|Funktion",outputs);
            add(k+"Description","Description text|Descrição|Beschreibung",{});
        }
        page("Faults","Output settings|Definições das saídas|Ausgangseinstellungen");
        group="Output fault settings|Falhas das saídas|Ausgangsfehler";
        for(int i=1;i<=20;++i){
            auto k=QString::number(i);
            num(k+"Max","Max A",0,100,2);
            add(k+"Reset","Overcurrent reset|Reposição de sobrecorrente|Überstrom-Reset",
                {"Manual reset","1 retry, 1 second","1 retry, 3 seconds","3 retrys, 1 second","3 retrys, 3 seconds",
                 "5 retrys, 1 second","10 retrys, 3 seconds","10 retrys, 10 seconds","∞ retrys, 10 seconds"});
            add(k+"Under","Undercurrent fault|Subcorrente|Unterstrom",
                {"No undercurrent faults","Enabled, 0.5 sec delay","Enabled, 1 sec delay","Enabled, 5 sec delay","Enabled, 20 sec delay"});
            num(k+"Min","Min current|Corrente mínima|Mindeststrom",0,100,2);
            add(k+"Soft","Soft start|Arranque suave|Sanftanlauf",toggle);
        }
        page("Defaults","Output default states|Estados predefinidos|Ausgangsgrundzustände");
        for(int i=1;i<=20;++i){
            auto k=QString::number(i);
            add(k+"State","State during CAN-errors|Estado em falha CAN|Zustand bei CAN-Fehler",{"Off","--ON--","Keep state"});
            add(k+"Off","Force off when key off|Desligar sem ignição|Bei Zündung aus abschalten",toggle);
        }
        page("Modes","Output 3-8 modes|Modos das saídas 3-8|Ausgänge 3-8");
        for(int i=3;i<=8;++i)add(QString::number(i)+"Mode","Output type|Tipo de saída|Ausgangstyp",
            {"12V driving","H-bridge","12V driving with wiper park grounding"});
        for(int i=1;i<=7;++i){
            page("Input"+QString::number(i),QString("Input %1|Entrada %1|Eingang %1").arg(i));
            group=QString("Input %1 function|Função da entrada %1|Eingang %1 Funktion").arg(i);
            add("Description","Description|Descrição|Beschreibung",{});
            add("Use","Use as|Usar como|Verwendung",{"Digital input","Analog input"});
            add("Pullup","Pullup resistor|Resistência pull-up|Pull-up-Widerstand",toggle);
            group="Digital input settings|Entrada digital|Digitaleingang";
            add("Function","Function|Função|Funktion",inputs);
            add("Function2","Function 2|Função 2|Funktion 2",inputs);
            add("Function3","Function 3|Função 3|Funktion 3",inputs);
            add("Latch","Latch|Retenção|Rastfunktion",{"None (active while the input is active)",
                "1 function - Push: on, push: off","1 function - Push: on, long push: off",
                "2 functions - Push: ON, long push: Function 2 on, push: both off",
                "2 functions - Push: step","2 functions - Push: step, long push: off",
                "3 functions - Push: step","3 functions - Push: step, long push: off"});
            add("Level","Active level|Nível ativo|Aktiver Pegel",{"Active low","Active high"});
            group="Analog input|Entrada analógica|Analogeingang";
            add("Filter","Filter|Filtro|Filter",{"Off","Low","Medium","High"});
            add("ClassDescription","Class|Classe|Klasse",{});
            group="Analog input calibration|Calibração analógica|Analogkalibrierung";
            add("UnitDescription","Unit|Unidade|Einheit",{});
            for(QString edge:QStringList{"low","high"}){
                num(edge+"Voltage","Input voltage "+edge,0,32);
                num(edge+"Value","Output value "+edge);
            }
        }
        for(int i=1;i<=10;++i){
            page("Internal"+QString::number(i),QString("PDM Internal Output %1|Saída interna PDM %1|Interner PDM-Ausgang %1").arg(i));
            group="Function|Função|Funktion";
            add("Description","Description|Descrição|Beschreibung",{});
            for(auto letter:QString("ABCDE")){
                group=QString("Condition %1|Condição %1|Bedingung %1").arg(letter);
                condition(QString(letter));
            }
            group="Output configuration|Configuração da saída|Ausgangskonfiguration";
            add("Logic","Output function|Função da saída|Ausgangsfunktion",{"A","A or B","A and B","A or B or C","A and B and C",
                "(A and B) or C","(A or B) and C","A = set, B = reset","A or B or C or D","A and B and C and D",
                "(A or B) and C and D","(A or B or C) and D","A or B or C or D or E","A and B and C and D and E",
                "(A or B) and C and D and E","(A or B or C) and D and E","(A or B or C or D) and E"});
            num("OnDelay","Turn on delay (s)|Atraso ao ligar (s)|Einschaltverzögerung (s)",0,65535,1);
            num("OffDelay","Turn off delay (s)|Atraso ao desligar (s)|Ausschaltverzögerung (s)",0,65535,1);
            add("Polarity","Output|Saída|Ausgang",{"Normal","Inverted","Latch, Push: on, Push: off","Latch, Push: on, Long push: off"});
            add("Flash","Output flash|Intermitência|Blinken",{"No","Slow flash when output active","Fast flash when output active","Slow flash when output inactive","Fast flash when output inactive"});
            group="Input to control|Entrada a controlar|Eingang steuern";
            add("Action","Input function|Função da entrada|Eingangsfunktion",inputs);
            group="Additional input to control|Entrada adicional|Zusätzlicher Eingang";
            add("Additional","Input function|Função da entrada|Eingangsfunktion",inputs);

        }
        for(int i=1;i<=18;++i){
            const bool rx=i<=12;
            const auto n=QString::number(rx?i:i-12);
            page((rx?"Rx":"Tx")+n,QString("PDM%1 CAN ").arg(module)+(rx?"input value ":"Output ")+n);
            group=(rx?"CAN input value ":"CAN output Value ")+n;
            add("Enable","Enable|Ativar|Aktivieren",toggle);
            if(rx){
                add("Id","CAN Message ID|ID CAN|CAN-ID",{},0,0x1fffffff,0,"ID");
                group="Timeout|Tempo limite|Zeitüberschreitung";
                add("Timeout",group,toggle);
                num("TimeoutSec","Timeout Time (s)|Tempo limite (s)|Zeitlimit (s)",0,65535,2);
                group="Data|Dados|Daten";
                num("Byte","Byte/Bit Offset|Desvio byte/bit|Byte/Bit-Offset",0,163,0);
                add("Endian","Endian",{"Little endian","Big endian"});
                add("V1Type","Type|Tipo|Typ",{"signed 8 bit","unsigned 8 bit","signed 16 bit","unsigned 16 bit",
                    "signed 32 bit","unsigned 32 bit","unsigned 4 bit (low bits)","unsigned 4 bit (high bits)"});
                group="Value conversion (analog)|Conversão analógica|Analogumrechnung";
                num("V1Offset","Offset|Desvio|Versatz");
                num("V1Multiplier","Multiplier|Multiplicador|Multiplikator");
                num("V1Divider","Divider|Divisor|Divisor");
                group="Value usage (analog)|Uso analógico|Analogwert";
                add("Description","Name|Nome|Name",{});
                add("UnitDescription","Unit|Unidade|Einheit",{});
                for(int j=1;j<=2;++j){
                    auto digit=QString::number(j);
                    group=QString("Value usage, Digital input %1|Entrada digital %1|Digitaleingang %1").arg(j);
                    add("Mask"+digit,QString("Bit mask %1|Máscara %1|Bitmaske %1").arg(j),{},0,4294967295.0,0,"ID");
                    add("Mode"+digit,QString("Mode %1|Modo %1|Modus %1").arg(j),
                        {"Momentary","Inverted Momentary","Latching","Latching, keep state at power off"});
                    add("Function"+digit,QString("Input function %1|Função %1|Eingangsfunktion %1").arg(j),inputs);
                }
                continue;
            }
            add("Format","CAN Message ID Type|Tipo de ID CAN|CAN-ID-Typ",{"Standard","Extended"});
            add("Id","CAN Message ID|ID CAN|CAN-ID",{},0,0x1fffffff,0,"ID");
            add("Endian","Endian",{"Little endian","Big endian"});
            add("Count","Values in this package|Valores na mensagem|Werte im Paket",{"1","2","3","4","5","6","7","8"});
            add("Rate","Message rate|Frequência|Senderate",{"1Hz","5Hz","10Hz","20Hz","50Hz","100Hz","200Hz"});
            for(int j=1;j<=8;++j){
                const auto k=QString("V%1").arg(j);
                group=QString("Data value %1|Valor %1|Datenwert %1").arg(j);
                add(k+"Type","Type|Tipo|Typ",{"Variable - signed 8 bit","Variable - unsigned 8 bit",
                    "Variable - signed 16 bit","Variable - unsigned 16 bit","Variable - signed 32 bit","Variable - unsigned 32 bit"});
                add(k+"VariableDescription","Variable|Variável|Variable",{});
                num(k+"Offset","Offset|Desvio|Versatz");
                num(k+"Multiplier","Multiplier|Multiplicador|Multiplikator");
                num(k+"Divider","Divider|Divisor|Divisor");
            }
        }
        for(int i=1;i<=6;++i){
            page("Bits"+QString::number(i),QString("PDM Bit Builder %1").arg(i));
            group=QString("Bit Builder %1").arg(i);
            add("Enable","Enable|Ativar|Aktivieren",toggle);
            for(int j=0;j<8;++j){
                group=QString("Bit %1").arg(j);
                const auto k=QString("Bit%1").arg(j);
                add(k+"State","Bit state|Estado do bit|Bit-Zustand",{"Always 0","Always 1","User condition"});
                condition(k);
            }
        }
        page("Errors",QString("PDM%1 Error codes|Códigos de erro PDM%1|PDM%1 Fehlercodes").arg(module));
    }
}

void addPdmView(const Group &g){
    auto *scroll=new QScrollArea;
    scroll->setObjectName(g.id);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *body=new QWidget;
    auto *stack=new QVBoxLayout(body);
    stack->setContentsMargins(5,1,16,6);
    stack->setSpacing(6);
    body->setObjectName("pdmView");
    body->setStyleSheet("#pdmView{background:black;} QGroupBox{border:0;margin:0;padding:0;background:transparent;}"
        "QLabel{font:9pt 'Segoe UI';color:white;background:transparent;}"
        "QComboBox,QLineEdit{background:#eee;color:#171719;min-height:17px;border:1px solid #87878b;padding:0 3px;}"
        "QComboBox QAbstractItemView{background:#eee;color:#171719;selection-background-color:#1574ba;}");
    auto *title=new QLabel(tr3(g.title));
    title->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;background:black;");
    stack->addWidget(title);
    QList<ModuleFrame*> frames;
    auto frame=[&](QString caption){
        auto *box=new ModuleFrame(tr3(caption));
        stack->addWidget(box);
        frames.append(box);
        auto *grid=new QGridLayout(box);
        grid->setContentsMargins(11,25,11,10);
        grid->setSpacing(5);
        grid->setColumnStretch(12,1);
        return grid;
    };
    auto unavailable=[&](QString text){
        auto *button=new QPushButton(tr3(text));
        button->setEnabled(false);
        button->setToolTip(tr3("Offline • PDM communication unavailable|Offline • Comunicação PDM indisponível|Offline • Keine PDM-Verbindung"));
        return button;
    };
    const auto kind=g.id.mid(8);
    if(kind=="Version"){
        auto *grid=frame("PDM Firmware Info|Informação do firmware PDM|PDM-Firmwareinfo");
        int row=0;
        for(auto name:QStringList{"Firmware version|Versão do firmware|Firmwareversion","Hardware revision|Revisão do hardware|Hardwareversion",
                                  "Hardware serial|Número de série|Seriennummer","Hardware ID|ID do hardware|Hardware-ID"}){
            grid->addWidget(new QLabel(tr3(name)),row,0);
            grid->addWidget(new QLabel("—"),row++,1);
        }
        frame("Manual PDM Firmware update|Atualização manual do PDM|Manuelles PDM-Update")
            ->addWidget(unavailable("Manual PDM firmware update...|Atualizar firmware do PDM...|PDM-Firmware aktualisieren..."),0,0);
    }
    if(kind=="Errors"){
        auto *grid=frame(g.title);
        auto *table=new QTableWidget(0,4);
        table->setHorizontalHeaderLabels({"#",tr3("State|Estado|Status"),tr3("Description|Descrição|Beschreibung"),tr3("Help|Ajuda|Hilfe")});
        table->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setMinimumHeight(250);
        grid->addWidget(table,0,0,1,13);
        grid->addWidget(unavailable("Reset PDM codes|Limpar códigos PDM|PDM-Fehler löschen"),1,0);
    }
    if(kind=="Modes"){
        auto *warning=new QLabel(tr3("Do not connect H-bridge outputs in parallel or use them for electronic loads.|Não ligue saídas em ponte H em paralelo nem a cargas eletrónicas.|H-Brücken nicht parallel schalten oder für elektronische Lasten verwenden."));
        warning->setWordWrap(true);
        frame("Note|Nota|Hinweis")->addWidget(warning,0,0,1,13);
    }
    const int columns=kind=="Functions"?2:kind=="Faults"?5:kind=="Defaults"?2:kind=="Modes"?1:0;
    QGridLayout *grid=nullptr;
    QString last;
    int pos=0;
    QList<QWidget*> controls,labels,helps;
    for(const auto &f:g.fields){
        if(!grid || f.frameTitle!=last){
            last=f.frameTitle;
            grid=frame(last);
            pos=0;
        }
        auto *w=editor(f,f.key);
        controls<<w;
        if(kind.startsWith("Rx")){
            if(pos==0 && f.key.endsWith("Enable"))qobject_cast<QComboBox*>(w)->setItemText(1,tr3("Enable, CAN Message Input|Ativar entrada CAN|CAN-Eingang aktivieren"));
            if(f.key.endsWith("Byte"))grid->addWidget(new QLabel("0–7 byte / 100–163 bit"),pos,3);
            if(f.key.endsWith("UnitDescription")){
                grid->addWidget(new QLabel(tr3("Current value|Valor atual|Aktueller Wert")),pos+1,0);
                auto *status=new QLabel(tr3("Disconnected|Desligado|Getrennt"));
                status->setStyleSheet("color:#ef4545;");
                grid->addWidget(status,pos+1,2);
            }
        }
        auto *label=new QLabel(tr3(f.label));
        label->setBuddy(w);
        if(columns){
            const int row=pos/columns+1,col=pos%columns+1;
            if(row==1)grid->addWidget(label,0,col);
            else {delete label;label=nullptr;}
            if(col==1)grid->addWidget(new QLabel(tr3("Output %1|Saída %1|Ausgang %1").arg(row+(kind=="Modes"?2:0))),row,0);
            w->setFixedWidth(kind=="Functions"?(col==1?300:135):kind=="Faults"?(col==1||col==4?65:165):kind=="Modes"?235:165);
            grid->addWidget(w,row,col);
            if(kind=="Functions" && col==2){
                if(row==1){
                    grid->addWidget(new QLabel(tr3("Test|Teste|Test")),0,3);
                    grid->addWidget(new QLabel(tr3("Status|Estado|Status")),0,4);
                }
                grid->addWidget(unavailable("Test|Teste|Test"),row,3);
                grid->addWidget(new QLabel("—"),row,4);
            }
        }else{
            label->setMinimumWidth(175);
            grid->addWidget(label,pos,0);
            auto *help=new QLabel("?");
            helps<<help;
            help->setStyleSheet("color:#00aeef;");
            help->setToolTip(label->text()+" • "+tr3(g.title));
            grid->addWidget(help,pos,1);
            w->setFixedWidth(f.options.isEmpty()?150:190);
            if(f.key.endsWith("Latch") || f.key.endsWith("LowPower"))w->setFixedWidth(350);
            grid->addWidget(w,pos,2,1,1,Qt::AlignLeft);
        }
        labels<<label;
        if(auto *line=qobject_cast<QLineEdit*>(w)){
            if(!f.key.endsWith("Description"))line->setPlaceholderText(f.unit=="ID"?"0x0":QString::number(0.,'f',f.decimals));
            if(f.key.endsWith("VariableDescription"))line->setPlaceholderText("TPS input voltage");
        }
        ++pos;
    }
    if(kind=="Settings"){
        auto *note=new QLabel(tr3("Changing the bitrate or module ID interrupts communication.|A alteração da velocidade ou do ID interrompe a comunicação.|Eine Änderung von Bitrate oder ID unterbricht die Verbindung."));
        note->setWordWrap(true);
        grid->addWidget(note,pos,0,1,13);
    }
    const auto showRow=[=](int row,bool visible){
        controls[row]->setVisible(visible);
        if(labels[row])labels[row]->setVisible(visible);
        if(!helps.isEmpty())helps[row]->setVisible(visible);
    };
    auto bind=[&](int index,auto update){
        auto *source=qobject_cast<QComboBox*>(controls[index]);
        connect(source,&QComboBox::currentIndexChanged,body,update);
        update(source->currentIndex());
    };
    if(kind=="Settings"){
        bind(4,[=](int idx){for(int j:{5,7,8})showRow(j,idx==1);showRow(6,idx==1 && qobject_cast<QComboBox*>(controls[5])->currentIndex()==4);});
        bind(5,[=](int idx){showRow(6,idx==4 && qobject_cast<QComboBox*>(controls[4])->currentIndex()==1);});
    }
    auto bindCondition=[&](int start,int gate){
        auto refresh=[=](int){
            const int op=qobject_cast<QComboBox*>(controls[start+1])->currentIndex();
            const bool active=gate<0 || qobject_cast<QComboBox*>(controls[gate])->currentIndex()==2;
            showRow(start,active);
            showRow(start+1,active);
            showRow(start+2,active && op<8);
            showRow(start+3,active && op>=8 && op<16);
            showRow(start+4,active && (op==6 || op==7 || op==14 || op==15));
            showRow(start+5,active && op>=16);
        };
        bind(start+1,refresh);
        if(gate>=0)bind(gate,refresh);
    };
    if(kind=="Faults"){
        for(int i=0;i<20;++i)bind(i*5+2,[=](int idx){showRow(i*5+3,idx>0);});
    }else if(kind.startsWith("Input")){
        bind(1,[=](int idx){
            frames[1]->setVisible(idx==0);
            frames[2]->setVisible(idx==1);
            frames[3]->setVisible(idx==1);
        });
        bind(6,[=](int idx){showRow(4,idx>=3);showRow(5,idx>=6);});
    }else if(kind.startsWith("Internal")){
        for(int i=0;i<5;++i)bindCondition(1+6*i,-1);
        bind(31,[=](int idx){
            const auto logic=qobject_cast<QComboBox*>(controls[31])->itemText(idx);
            for(int i=1;i<5;++i)frames[1+i]->setVisible(logic.contains(QString("ABCDE").at(i)));
        });
    }else if(kind.startsWith("Bits")){
        bind(0,[=](int idx){for(int i=1;i<frames.size();++i)frames[i]->setVisible(idx==1);});
        for(int i=1;i<controls.size();i+=7)bindCondition(i+1,i);
    }else if(kind.startsWith("Rx")){
        bind(0,[=](int idx){
            showRow(1,idx>0);
            for(int i=1;i<frames.size();++i)frames[i]->setVisible(idx>0);
        });
        bind(2,[=](int idx){showRow(3,idx>0);});
    }else if(kind.startsWith("Tx")){
        bind(4,[=](int idx){for(int i=1;i<frames.size();++i)frames[i]->setVisible(i<=idx+1);});
    }
    stack->addStretch();
    scroll->setWidget(body);
    tabs->addTab(scroll,tr3(g.title));
}
