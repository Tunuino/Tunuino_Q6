#pragma once
#include "../logging/LogData.h"
#include <QInputDialog>
#include <QToolButton>
#include <QCompleter>
#include <QListView>
#include <QGridLayout>
#include <QIntValidator>
#include <QToolTip>
#include <QWidget>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QTabWidget>
#include <QTabBar>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QGroupBox>
#include <QPainter>
#include <QPainterPath>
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
// Native project controls. Section files exchange settings independently of the board.
class ModuleFrame final : public QGroupBox {
public:
    using QGroupBox::QGroupBox;
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const int edge=fontMetrics().horizontalAdvance(title())+26;
        const int w=width()-1,h=height()-1;
        QPainterPath border;
        border.moveTo(1,8);border.quadTo(1,1,8,1);border.lineTo(edge-6,1);
        border.quadTo(edge,1,edge,9);border.quadTo(edge,17,edge+7,17);
        border.lineTo(w-6,17);border.quadTo(w,17,w,23);
        border.lineTo(w,h-6);border.quadTo(w,h,w-6,h);
        border.lineTo(7,h);border.quadTo(1,h,1,h-6);border.closeSubpath();
        p.setPen(QPen(QColor("#c5231c"),1));p.setBrush(QColor("#1a1a1a"));p.drawPath(border);
        p.setPen(Qt::white);p.drawText(QRect(11,0,edge-12,18),Qt::AlignVCenter|Qt::AlignLeft,title());
    }
};
class TnDraft final : public QWidget {
    struct Field {
        QString key, label, unit;
        double low, high;
        int decimals;
        double step;
        int rows, cols;
        QStringList options;
        QString frameTitle{};
    };
    struct Group {QString id,title; QList<Field> fields;};
    static const QList<Group> &catalog(){
        static const QList<Group> groups=[] {
        QList<Group> result={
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
        {"gear","Gear setup|Relações da caixa|Getriebe",{
            {"finalGearRatio","Final drive|Relação final|Achsübersetzung","",0,10,2,0.01,1,1,{}},
            {"gearRatio1","Gear 1|1.ª mudança|Gang 1","",0,30,2,0.01,1,1,{}},
            {"gearRatio2","Gear 2|2.ª mudança|Gang 2","",0,30,2,0.01,1,1,{}},
            {"gearRatio3","Gear 3|3.ª mudança|Gang 3","",0,30,2,0.01,1,1,{}},
            {"gearRatio4","Gear 4|4.ª mudança|Gang 4","",0,30,2,0.01,1,1,{}},
            {"gearRatio5","Gear 5|5.ª mudança|Gang 5","",0,30,2,0.01,1,1,{}},
            {"gearRatio6","Gear 6|6.ª mudança|Gang 6","",0,30,2,0.01,1,1,{}},
            {"gearRatio7","Gear 7|7.ª mudança|Gang 7","",0,30,2,0.01,1,1,{}},
            {"gearRatio8","Gear 8|8.ª mudança|Gang 8","",0,30,2,0.01,1,1,{}},
            {"gearRatio9","Gear 9|9.ª mudança|Gang 9","",0,30,2,0.01,1,1,{}},
            {"gearRatio10","Gear 10|10.ª mudança|Gang 10","",0,30,2,0.01,1,1,{}},
        }},
        {"wheel","Wheel setup|Configuração das rodas|Radeinstellungen",{
            {"wheelSetup","Active setup|Configuração ativa|Aktiver Satz","",0,0,0,0,1,1,{"1","2","Selected by digital input"}},
            {"front1","1 • Front circumference|1 • Perímetro dianteiro|1 • Abrollumfang vorne","mm",1,10000,1,0,1,1,{}},
            {"rear1","1 • Rear circumference|1 • Perímetro traseiro|1 • Abrollumfang hinten","mm",1,10000,1,0,1,1,{}},
            {"front2","2 • Front circumference|2 • Perímetro dianteiro|2 • Abrollumfang vorne","mm",1,10000,1,0,1,1,{}},
            {"rear2","2 • Rear circumference|2 • Perímetro traseiro|2 • Abrollumfang hinten","mm",1,10000,1,0,1,1,{}},
        }},
        {"wheelSensors","Sensor setup|Configuração dos sensores|Sensoreinstellungen",{
            {"drivenAxle","Driven wheels|Rodas motrizes|Antriebsräder","",0,0,0,0,1,1,{"Rear","Front"}},
            {"sgDriven","Driven wheel sensors|Sensores das rodas motrizes|Sensoren Antriebsräder","",0,0,0,0,1,1,{"Single","Dual","Driveshaft/transmission"}},
            {"sgUndriven","Undriven wheel sensors|Sensores das rodas livres|Sensoren Freilaufräder","",0,0,0,0,1,1,{"Single","Dual average","Dual fastest"}},
            {"sgShaft","Input shaft RPM source|Origem das RPM de entrada|Eingangsdrehzahl","",0,0,0,0,1,1,{"Sensor","Calculated from shaft RPM","Calculated from VSS and gear"}},
            {"vssGearRatio","VSS ratio|Relação VSS|VSS-Übersetzung","",0,60,3,0.001,1,1,{}},
            {"vssToothCount","Teeth per revolution|Dentes por volta|Zähne pro Umdrehung","",1,100,0,1,1,1,{}},
            {"useVssAsSecondWheelSpeed","VSS as second speed|VSS como segunda velocidade|VSS als zweite Geschwindigkeit","",0,0,0,0,1,1,{"false","true"}},
        }},
        {"canSpeed","CAN • VSS|CAN • VSS|CAN • VSS",{
            {"enableCanVss","Speed via CAN|Velocidade por CAN|Geschwindigkeit über CAN","",0,0,0,0,1,1,{"false","true"}},
            {"canVssNbcType","Vehicle protocol|Protocolo do veículo|Fahrzeugprotokoll","",0,0,0,0,1,1,{"BMW_e46","W202","BMW E8x/E9x MK60e5","Nissan 350","Hyundai PB","Honda Civic9"}},
            {"canVssScaling","Scale factor|Fator de escala|Skalierung","",0.5,1.5,4,0.0001,1,1,{}},
        }},
        {"limiter","Speed limiter|Limitador de velocidade|Geschwindigkeitsbegrenzer",{
            {"speedLimitEnabled","Enable|Ativar|Aktivieren","",0,1000000,2,0,1,1,{"false","true"}},
            {"limitSource","Speed source|Origem da velocidade|Geschwindigkeitsquelle","",0,1000000,2,0,1,1,{"Driven","Undriven","VSS"}},
            {"limitMethod","Power reduction|Redução de potência|Leistungsreduzierung","",0,1000000,2,0,1,1,{"Fuel","Spark"}},
            {"limitP","P","",0,10000,4,0,1,1,{}},
            {"limitI","I","",0,10000,4,0,1,1,{}},
            {"limitMinRpm","Minimum engine speed|Rotação mínima|Mindestdrehzahl","RPM",0,100000,0,0,1,1,{}},
            {"topMode","Top speed limit|Velocidade máxima|Höchstgeschwindigkeit","",0,1000000,2,0,1,1,{"Fixed","Table"}},
            {"topSpeed","Fixed limit|Limite fixo|Festwert","km/h",0,3000,2,0,1,1,{}},
        }},
        {"limiterMap","Speed limit table|Tabela de limites|Grenzwerttabelle",{
            {"limitAxis","Source|Origem|Quelle","",0,1000000,2,0,1,1,{"Speed","RPM","Gear","Pedal","TPS (%)"}},
            {"limitBins","Axis|Eixo|Achse","",0,100000,2,0,1,8,{}},
            {"limitTable","Speed limit|Limite de velocidade|Tempolimit","km/h",0,3000,2,0,1,8,{}},
        }},
        {"limiterSwitch","Switched limits|Limites comutados|Schaltbare Grenzen",{
            {"switchMode","Activation|Ativação|Aktivierung","",0,1000000,2,0,1,1,{"Held","Latched"}},
            {"switchedLimit1","Speed limit 1|Limite 1|Tempolimit 1","km/h",0,3000,2,0,1,1,{}},
            {"switchedLimit2","Speed limit 2|Limite 2|Tempolimit 2","km/h",0,3000,2,0,1,1,{}},
            {"switchedLimit3","Speed limit 3|Limite 3|Tempolimit 3","km/h",0,3000,2,0,1,1,{}},
            {"switchedLimit4","Speed limit 4|Limite 4|Tempolimit 4","km/h",0,3000,2,0,1,1,{}},
        }},
        {"limiterThrottle","Throttle control|Borboleta|Drosselklappe",{
            {"throttleLimitEnabled","Open loop|Malha aberta|Steuerung","",0,1000000,2,0,1,1,{"false","true"}},
            {"throttleLimitBins","Speed|Velocidade|Geschwindigkeit","km/h",0,3000,2,0,1,8,{}},
            {"throttleLimit","Throttle limit|Limite de abertura|Öffnungsgrenze","%",0,100,2,0,1,8,{}},
        }},
        {"distance","Distance counters|Contadores de distância|Streckenzähler",{
            {"distanceSource","Speed source|Origem da velocidade|Geschwindigkeitsquelle","",0,1000000,2,0,1,1,{"Driven","Undriven","VSS"}},
            {"distanceReset","Reset condition|Condição de reposição|Rücksetzbedingung","",0,1000000,2,0,1,1,{"Never","Stopped","Launch","Clutch"}},
            {"tripReset","Trip reset input|Reposição de percurso|Tageskilometer zurücksetzen","",0,1000000,2,0,1,1,{"Current","Both"}},
            {"odometerOffset","Odometer offset|Correção do conta-quilómetros|Kilometerstand-Offset","km",0,300000,3,0,1,1,{}},
        }},
        {"slip","Target slip|Deslizamento alvo|Sollschlupf",{
            {"slipX","Columns|Colunas|Spalten","",0,1000000,2,0,1,1,{"Speed","RPM","Gear","Pedal","TPS (%)"}},
            {"slipY","Rows|Linhas|Zeilen","",0,1000000,2,0,1,1,{"Speed","RPM","Gear","Pedal","TPS (%)"}},
            {"slipXBins","X","",0,100000,2,0,1,8,{}},
            {"slipYBins","Y","",0,100000,2,0,1,8,{}},
            {"targetSlip","Target slip|Deslizamento alvo|Sollschlupf","%",0,1000,2,0,8,8,{}},
        }},
        {"tractionSetup","Control|Controlo|Regelung",{
            {"tractionEnabled","Enable|Ativar|Aktivieren","",0,1000000,2,0,1,1,{"false","true"}},
            {"tractionMinSpeed","Minimum speed|Velocidade mínima|Mindestgeschwindigkeit","km/h",0,3000,2,0,1,1,{}},
            {"tractionPower","Power reduction|Redução de potência|Leistungsreduzierung","",0,1000000,2,0,1,1,{"Spark","Fuel","RetardSpark","RetardFuel"}},
            {"maxRetard","Maximum retard|Atraso máximo|Maximale Spätverstellung","°",0,180,2,0,1,1,{}},
            {"retardRange","Retard range|Intervalo de atraso|Verstellbereich","%",0,100,2,0,1,1,{}},
            {"cutLimit","Limit cut|Limitar corte|Begrenzung","",0,1000000,2,0,1,1,{"false","true"}},
            {"cutBins","Undriven wheel speed|Velocidade das rodas não motrizes|Geschwindigkeit der freien Räder","km/h",0,3000,2,0,1,8,{}},
            {"cutMax","Maximum cut|Corte máximo|Maximale Unterbrechung","%",0,100,2,0,1,8,{}},
        }},
        {"tractionPid","PID|PID|PID",{
            {"tcHz","Frequency|Frequência|Frequenz","Hz",50,1000,0,0,1,1,{}},
            {"tcP","P","",0,10000,4,0,1,1,{}},
            {"tcI","I","",0,10000,4,0,1,1,{}},
            {"tcD","D","",0,10000,4,0,1,1,{}},
            {"tcDecay","Limiter decay|Redução do corte|Abklingrate","",0,10000,4,0,1,1,{}},
            {"dualPid","Dual PID|PID duplo|Dual-PID","",0,1000000,2,0,1,1,{"false","true"}},
            {"tcHighP","P • High speed|P • Alta velocidade|P • Hohe Geschwindigkeit","",0,10000,4,0,1,1,{}},
            {"tcHighI","I • High speed|I • Alta velocidade|I • Hohe Geschwindigkeit","",0,10000,4,0,1,1,{}},
            {"tcHighD","D • High speed|D • Alta velocidade|D • Hohe Geschwindigkeit","",0,10000,4,0,1,1,{}},
            {"pidLow","Low speed|Velocidade inferior|Untere Geschwindigkeit","km/h",0,3000,2,0,1,1,{}},
            {"pidHigh","High speed|Velocidade superior|Obere Geschwindigkeit","km/h",0,3000,2,0,1,1,{}},
        }},
        {"traction","Traction control|Controlo de tração|Traktionskontrolle",{
            {"useHardSkipInTraction","Hard ignition cut|Corte de ignição direto|Harte Zündunterbrechung","",0,0,0,0,1,1,{"false","true"}},
            {"tractionControlSlipBins","Slip axis|Eixo de deslizamento|Schlupfachse","ratio",0,999,2,0.01,1,6,{}},
            {"tractionControlSpeedBins","Speed axis|Eixo de velocidade|Geschwindigkeitsachse","km/h",0,250,0,1,1,6,{}},
        }},
        {"tractionEtb","ETB|Borboleta|Drosselklappe",{
            {"tractionControlEtbDrop","Throttle adjustment|Ajuste da borboleta|Drosselklappenkorrektur","%",-100,0,0,1,6,6,{}},
        }},
        {"tractionTiming","Timing|Avanço|Zündwinkel",{
            {"tractionControlTimingDrop","Timing adjustment|Correção do avanço|Zündwinkelkorrektur","°",-100,100,0,1,6,6,{}},
        }},
        {"tractionCut","Ignition cut|Corte de ignição|Zündunterbrechung",{
            {"tractionControlIgnitionSkip","Ignition cut|Corte de ignição|Zündunterbrechung","%",0,100,0,1,6,6,{}},
        }},
        {"rolling","Rolling launch|Arranque em movimento|Rollender Start",{
            {"rollingMode","Mode|Modo|Modus","",0,10000,2,0,1,1,{"false","rpmLock","speedLock"}},
            {"rollingInput","Activation|Ativação|Aktivierung","",0,10000,2,0,1,1,{"digitalSwitch","internalSwitch"}},
            {"rollingMinRpm","Minimum engine speed|Rotação mínima|Mindestdrehzahl","RPM",0,100000,0,0,1,1,{}},
            {"rollingMinSpeed","Minimum speed|Velocidade mínima|Mindestgeschwindigkeit","km/h",0,3000,2,0,1,1,{}},
            {"rollingRetard","Maximum ignition retard|Atraso máximo da ignição|Maximale Spätverstellung","°",0,180,2,0,1,1,{}},
            {"rollingCut","Maximum ignition cut|Corte máximo de ignição|Maximale Zündunterbrechung","%",0,100,2,0,1,1,{}},
            {"rollingFuel","Added fuel|Combustível adicional|Zusatzkraftstoff","%",0,1000,2,0,1,1,{}},
            {"rollingP","P","",0,10000,4,0,1,1,{}},
            {"rollingI","I","",0,10000,4,0,1,1,{}},
        }},
        {"power","Power management|Gestão de potência|Leistungsregelung",{
            {"powerEnable","Enable|Ativar|Aktivieren","",0,10000,2,0,1,1,{"false","Always Active","digitalSwitch"}},
            {"timerSource","Timer start|Início da contagem|Timerstart","",0,10000,2,0,1,1,{"launchSwitchOff","launchOff","clutchOff","brakeOff","moving"}},
            {"timerPause","Pause below TPS|Pausar abaixo de TPS|Pause unter TPS","%",0,100,2,0,1,1,{}},
            {"timedLimit","Limit after launch|Limite após arranque|Begrenzung nach Start","",0,10000,2,0,1,1,{"false","true"}},
            {"speedPower","Speed control|Controlo por velocidade|Geschwindigkeitsregelung","",0,10000,2,0,1,1,{"false","true"}},
            {"powerMethod","Cut method|Método de corte|Unterbrechungsart","",0,10000,2,0,1,1,{"Spark","Fuel"}},
            {"powerGear","Disable above gear|Desativar acima da mudança|Deaktivieren oberhalb Gang","",0,10,0,0,1,1,{}},
            {"powerSpeed","Disable above speed|Desativar acima de|Deaktivieren über","km/h",0,3000,2,0,1,1,{}},
            {"advanceAllowed","Allow ignition advance|Permitir avanço da ignição|Frühzündung zulassen","",0,10000,2,0,1,1,{"false","true"}},
            {"powerActivation","Activation|Ativação|Aktivierung","",0,10000,2,0,1,1,{"onTimer","Always Active"}},
        }},
        {"powerTimed","After launch|Após arranque|Nach Start",{
            {"launchTimeBins","Time after launch|Tempo após arranque|Zeit nach Start","s",0,10000,3,0,1,8,{}},
            {"launchCutCurve","Cut|Corte|Unterbrechung","%",0,100,2,0,1,8,{}},
            {"launchRetardCurve","Ignition retard|Atraso da ignição|Spätverstellung","°",0,180,2,0,1,8,{}},
        }},
        {"powerTarget","Target|Alvo|Sollwert",{
            {"powerSource","Target source|Origem do alvo|Sollwertquelle","",0,10000,2,0,1,1,{"Driven","shaft"}},
            {"powerTimeBins","Time after launch|Tempo após arranque|Zeit nach Start","s",0,10000,3,0,1,8,{}},
            {"powerTargetSpeed","Driven wheel speed|Velocidade das rodas motrizes|Radgeschwindigkeit","km/h",0,3000,2,0,1,8,{}},
            {"powerTargetRpm","Driveshaft speed|Rotação do veio|Kardanwellendrehzahl","RPM",0,100000,0,0,1,8,{}},
            {"powerCorrection","Target correction|Correção do alvo|Sollwertkorrektur","",-100000,100000,2,0,1,8,{}},
        }},
        {"powerDeviation","Deviation|Desvio|Abweichung",{
            {"powerErrorBins","Deviation|Desvio|Abweichung","",-100000,100000,2,0,1,8,{}},
            {"powerCutCurve","Cut|Corte|Unterbrechung","%",0,100,2,0,1,8,{}},
            {"powerRetardCurve","Timing correction|Correção da ignição|Zündwinkelkorrektur","°",-180,180,2,0,1,8,{}},
        }},
        {"powerAdder","Power adder|Potência adicional|Zusatzleistung",{
            {"adderEnabled","Enable|Ativar|Aktivieren","",0,10000,2,0,1,1,{"false","true"}},
            {"adderMin","Minimum|Mínimo|Minimum","",-100000,100000,2,0,1,8,{}},
            {"adderMax","Maximum|Máximo|Maximum","",-100000,100000,2,0,1,8,{}},
            {"adderUp","Ramp up|Subida|Anstieg","",0,100000,2,0,1,8,{}},
            {"adderDown","Ramp down|Descida|Abfall","",0,100000,2,0,1,8,{}},
        }},
        };
        auto choice=[](QString key,QString label,QStringList options){
            return Field{key,label,"",0,0,0,0,1,1,options};
        };
        auto number=[](QString key,QString label,double high,QString unit="",double low=0,int decimals=0){
            return Field{key,label,unit,low,high,decimals,0,1,1,{}};
        };
        result.append(Group{"dsg","DSG Settings",{
            choice("dsgTransmissiontype","Transmission type",{"DQ250","DQ500"}),
            choice("dsgShiftertype","Shifter type",{"OEM DSG shifter","Shifter emulation"}),
            choice("dsgPaddletype","Paddle type",{"OEM DSG paddles","Digital inputs"}),
            choice("dsgCANemulation","CAN emulation",{"No emulation","Full emulation","Custom emulation"}),
        }});
        result.append(Group{"dsgControl","DSG Control",{
            Field{"dsgControlTorquecontrol","Torque control","Nm",0,10000,1,0,8,8,{}},
        }});
        result.append(Group{"dct","DCT Settings",{
            choice("dctTransmissiontype","Transmission type",{"GEN1 BMW 335","GEN1 BMW M3 GTS","GEN2 BMW M4 custom"}),
            choice("dctShiftertype","Shifter type",{"OEM BMW shifter","Shifter emulation"}),
            choice("dctTCUspeedsource","TCU speed source",{"Vehicle speed","Undriven wheel speed","Driven wheel speed","Undriven & driven wheel speeds","Dyno mode"}),
            number("dctSpeedgearratiocorrection","Speed gear ratio correction",100,"%",-100,1),
            number("dctClutchkicktime","Clutch kick time",60000,"ms",0,0),
            number("dctMaximumreportedtorque","Maximum reported torque",10000,"Nm",0,0),
            choice("dctShiftcutsource","Shiftcut source",{"Torque request from TCU","Shift signal from TCU"}),
            number("dctBlipdelay","Blip delay",60000,"ms",0,0),
            choice("dctClutchslipenginecut","Clutch slip engine cut",{"Disabled","Enabled"}),
            number("dctMaxclutchsliponload","Max clutch slip on load",50000,"rpm",0,0),
            number("dctMaxclutchslipduringshifting","Max clutch slip during shifting",50000,"rpm",0,0),
            number("dctMaxupshifttimelowload","Max upshift time (low load)",60000,"ms",0,0),
            number("dctMaxupshifttimenormalload","Max upshift time (normal load)",60000,"ms",0,0),
            number("dctMaxupshifttimehighload","Max upshift time (high load)",60000,"ms",0,0),
            number("dctMaxdownshifttime","Max downshift time",60000,"ms",0,0),
            choice("dctTCUdiagnosticrequests","TCU diagnostic requests",{"Disabled","Enabled"}),
        }});
        result.append(Group{"dctControl","DCT Control",{
            Field{"dctControlTorqueduringlaunch","Torque during launch","Nm",0,10000,1,0,8,8,{}},
            Field{"dctControlBurnoutRPM","Burnout RPM","rpm",0,50000,1,0,8,8,{}},
            number("dctControlTorquebeforeburnoutRPM","Torque before burnout RPM",10000,"Nm",0,0),
            choice("dctControlAfterburnoutRPM","After burnout RPM",{"Maximum torque","Regular torque table"}),
            Field{"dctControlDCTtorque","DCT torque","Nm",0,10000,1,0,8,8,{}},
            Field{"dctControlDCTreportedthrottleangle","DCT reported throttle angle","%",0,100,1,0,8,8,{}},
            Field{"dctControlDCTtorquecorrection","DCT torque correction","%",-100,100,1,0,8,8,{}},
        }});
        result.append(Group{"hp8","Dodge 8HP Settings",{
            choice("hp8TransmissionTCU","Transmission TCU",{"8HP70 / 8HP90","8HP45"}),
            choice("hp8Transmissionmode","Transmission mode",{"STREET","SPORT","TRACK","DRAG","Analog input / user table"}),
            choice("hp8Shiftertype","Shifter type",{"OE Dodge shifter","Shifter emulation","BMW Fxx 8HP shifter","SEQ shifter"}),
            choice("hp8Shiftstrategy","Shift strategy",{"TCU maps","Shift point table"}),
            number("hp8Blipdelay","Blip delay",60000,"ms",0,0),
            number("hp8Manualmodeupshiftoffset","Manual mode upshift offset",50000,"rpm",-50000,0),
            choice("hp8Manualmodedownshiftprevention","Manual mode downshift prevention",{"Disabled","Enabled"}),
            choice("hp8LimitmaxgearinDrive","Limit max gear in Drive",{"Disabled","1","2","3","4","5","6","7","8"}),
            number("hp8EnablekickdownaboveTPS","Enable kickdown above TPS",100,"%",0,1),
            choice("hp8Kickdownlowerlimitgear","Kickdown lower limit gear",{"1","2","3","4","5","6","7","8"}),
            number("hp8Transbrakebumptime","Transbrake bump time",60000,"ms",0,0),
            number("hp8Transbrakebumppressurecorrection","Transbrake bump pressure correction",100,"%",-100,1),
            number("hp8Clutchclampstart","Clutch clamp start",100,"%",0,1),
            number("hp8Clutchclampend","Clutch clamp end",100,"%",0,1),
            number("hp8Vehicletakeoffclutchpressureramptime","Vehicle takeoff clutch pressure ramp time",60000,"ms",0,0),
            number("hp8Launchcontrolclutchpressurecorrection","Launch control clutch pressure correction",100,"%",-100,1),
            number("hp8Launchcontrolclutchpressureramptime","Launch control clutch pressure ramp time",60000,"ms",0,0),
            number("hp8Clutchkickenablespeed","Clutchkick enable speed",1000,"km/h",0,0),
            number("hp8Clutchkickpressurerampbacktime","Clutchkick pressure rampback time",60000,"ms",0,0),
            choice("hp8AutoeraseTCUDTC","Auto erase TCU DTC",{"Disabled","Enabled"}),
        }});
        result.append(Group{"hp8Control","Dodge 8HP Control",{
            Field{"hp8Control8HPtorque","8HP torque","Nm",0,10000,1,0,8,8,{}},
            Field{"hp8Control8HPtorquecorrection","8HP torque correction","%",-100,100,1,0,8,8,{}},
            Field{"hp8Control8HPautoshifttargets","8HP auto shift targets","rpm",0,50000,1,0,8,8,{}},
        }});
        result.append(Group{"blip","Throttle Blip",{
            choice("blipEnable","Enable",{"Disabled","Enabled always","Enabled by digital input"}),
            choice("blipAnaloggearsensorfeedback","Analog gear sensor feedback",{"Disabled","Enabled"}),
            number("blipEnablebelowTPS","Enable below TPS",100,"%",0,1),
            number("blipMinimumtimebeforereactivation","Minimum time before reactivation",60000,"ms",0,0),
            choice("blipRevmatchlimiter","Rev match limiter",{"Disabled","Enabled"}),
            number("blipRevmatchoffset","Rev match offset",50000,"rpm",-50000,0),
            choice("blipLimitertype","Limiter type",{"Ignition cut","Fuel cut"}),
            choice("blipGearcount","Gear count",{"1","2","3","4","5","6","7","8","9","10"}),
            number("blipGear1ratio","Gear 1 ratio",100,"ratio",0,3),
            number("blipGear2ratio","Gear 2 ratio",100,"ratio",0,3),
            number("blipGear3ratio","Gear 3 ratio",100,"ratio",0,3),
            number("blipGear4ratio","Gear 4 ratio",100,"ratio",0,3),
            number("blipGear5ratio","Gear 5 ratio",100,"ratio",0,3),
            number("blipGear6ratio","Gear 6 ratio",100,"ratio",0,3),
            number("blipGear7ratio","Gear 7 ratio",100,"ratio",0,3),
            number("blipGear8ratio","Gear 8 ratio",100,"ratio",0,3),
            number("blipGear9ratio","Gear 9 ratio",100,"ratio",0,3),
            number("blipGear10ratio","Gear 10 ratio",100,"ratio",0,3),
            choice("blipAddedair","Added air",{"Solenoid","E-Throttle"}),
            Field{"blipBliptime","Blip time","ms",0,60000,1,0,8,8,{}},
            Field{"blipThrottletarget","Throttle target","%",0,100,1,0,8,8,{}},
        }});
        result.append(Group{"gearSpeed","Speed sensor|Sensor de velocidade|Geschwindigkeitssensor",{
            choice("sgSource","Speed source|Fonte de velocidade|Geschwindigkeitsquelle",{"CAN-bus (OEM protocol)","CAN-bus (powertrain control)","Driven wheel speed","GPS Speed","MDash (use with caution)","Undriven wheel speed","VSS (single speed sensor, old system)"})
        }});
        Group gears{"gearCalculation","Gear calculation|Cálculo da mudança|Gangberechnung",{
            choice("sgMode","Gear calculation|Cálculo da mudança|Gangberechnung",{"Manual transmission","Automatic transmission (ECU controlled)","Shiftcounter/clutch","RPM Drop","Analog gear position sensor","CAN protocol OEM"}),
            choice("sgRPM","Transmission RPM source|Origem das RPM da caixa|Getriebedrehzahlquelle",{"Engine RPM","Transmission input RPM sensor"}),
            choice("sgReset","Counter reset source|Reposição do contador|Zähler zurücksetzen",{"Clutch","Digital input"}),
            number("sgClutch","Clutch time|Tempo de embraiagem|Kupplungszeit",60000,"ms"),
            number("sgRelease","Clutch release to first delay|Atraso até à primeira|Verzögerung erster Gang",60000,"ms"),
            choice("sgPattern","Gear positions|Posições|Gangpositionen",{"R+N+4","R+N+5","R+N+6"}),
            choice("sgBetween","Between gears|Entre mudanças|Zwischen Gängen",{"Indicate neutral","Keep previous gear"}),
            number("sgCount","Gear count|N.º de mudanças|Ganganzahl",10,"",1)
        }};
        for(int i=1;i<=10;++i)gears.fields.append(number("sgKph"+QString::number(i),QString("Gear %1 ratio|Relação %1|Gang %1 Übersetzung").arg(i),999.9,"",0,1));
        result.append(gears);
        result.append(Group{"gearDelay","Delayed gear counter|Contador com atraso|Verzögerter Gangzähler",{
            choice("sgDelay","Delayed Gear Counter Value|Contador com atraso|Verzögerter Gangwert",{"false","true"}),
            number("sgUp","Upshift delay|Atraso ao subir|Hochschaltverzögerung",60000,"ms"),
            number("sgDown","Downshift delay|Atraso ao reduzir|Rückschaltverzögerung",60000,"ms")
        }});
        result.append(Group{"gearProp","Propeller Calculations|Cálculos da hélice|Propellerberechnung",{
            choice("sgProp","Propeller Calculations|Cálculos da hélice|Propellerberechnung",{"false","true"}),
            number("sgReduction","Gear ratio|Relação|Übersetzung",100,"",0.001,3),
            number("sgPitch","Propeller pitch|Passo da hélice|Propellersteigung",200,"in",0.1,1)
        }});
        result.append(Group{"protocols","Generic CAN|CAN genérico|Allgemeines CAN",{
            choice("protoOutput","Output Protocol|Protocolo de saída CAN|CAN-Ausgabeprotokoll",{"offProtocol","Default 1.2","Default 1.3","KMS CAN display"}),
            choice("protoBus","CAN Bus (Output Protocol)|CAN de saída|CAN-Ausgang",{"CAN 1","CAN 2"}),
            number("protoOffset","CAN ID Offset|Desvio do ID CAN|CAN-ID-Offset",536870911,"",-536870911),
            choice("protoRate","Message rate|Frequência das mensagens|Nachrichtenrate",{"10/50 Hz","customRate"}),
            number("protoSlow","Slow package rate|Pacotes lentos|Langsame Pakete",1000,"Hz",1),
            number("protoFast","Fast package rate|Pacotes rápidos|Schnelle Pakete",1000,"Hz",1)
        }});
        result.append(Group{"protocolsOBD","OBD-II",{
            choice("protoObd","OBD-II over CAN|OBD-II por CAN|OBD-II über CAN",{"false","true"}),
            choice("protoObdBus","CAN bus (OBD-II)|Barramento CAN (OBD-II)|CAN-Bus (OBD-II)",{"CAN 1","CAN 2"}),
            choice("protoCompliance","OBD Compliance|Norma OBD|OBD-Standard",{"OBD-II (CARB)","OBD (EPA)","OBD + OBD-II","OBD-I","Not OBD compliant","EOBD","EOBD + OBD-II","EOBD + OBD","EOBD + OBD + OBD-II"}),
            number("protoVin","OBD-II VIN",0)
        }});
        result.append(Group{"protocolsVehicle","Vehicle CAN integration|Integração CAN do veículo|Fahrzeug-CAN-Integration",{
            choice("protoBrake","Use brake switch|Usar interruptor de travão|Bremsschalter verwenden",{"false","true"}),
            choice("protoClutch","Use clutch switch|Usar interruptor de embraiagem|Kupplungsschalter verwenden",{"false","true"}),
            choice("protoSpeed","Use vehicle/wheel speed|Usar velocidade do veículo/rodas|Fahrzeug- oder Raddrehzahl verwenden",{"false","true"}),
            choice("protoEsp","Use ESP/DSC button|Usar botão ESP/DSC|ESP/DSC-Taste verwenden",{"false","true"}),
            choice("protoAc","Use AC switch|Usar interruptor de A/C|Klimaschalter verwenden",{"false","true"}),
            choice("protoCruise","Use Cruise Buttons|Usar botões do regulador de velocidade|Tempomattasten verwenden",{"false","true"}),
            choice("protoModel","Vehicle Model Integration|Modelo do veículo|Fahrzeugmodell",{"offProtocol","Audi A4 B7 VAG PL47 2006 (MED 9.1)","Audi RS6 C5 VAG PL45 (ME 7.1.1)","Audi S3 1.8T 2003 VAG PQ34 (ME 7.5)","Audi S3 8P VAG PQ35/36 2010 (MED 9.1)","Audi S4 B6 VAG PL46 (ME 7.1.1)","BMW E39 M5 (MSS52)","BMW E46 328i (MS42)","BMW E46 330i (MS43)","BMW E9x (MSS60)","CAN-AM Maverick X3 XRS Turbo RR 2020","Corvette C6 (GM E38 ECM)","Fiat 500 / Abarth","Ford Falcon FG /FG X","Ford Fiesta / Fusion (B256/B226, 2002-2008)","Ford Focus RS/ST 2005 - 2012 (ME 9.0)","Ford Mustang S197 (2005-2009)","Ford Mustang S197 (2011-2014)","Ford Mustang S197 GT500 (2010)","Ford Mustang S550 (2015-2017)","GM Epsilon (Opel Vectra C / Signum, Saab 9-3 SS (2003-))","GM PPEI Opel/Vauxhall Corsa D OPC/VXR (ME 7.6.3)","Honda S2000 AP2 2006-2009 (DBW / VSA)","KTM quickshift","Land Rover Defender (L316) Puma","Lotus Elise/Exige 2007/2009","Lotus Elise/Exige 2010","Lotus Elise/Exige 2017","Mazda BT-50 / Ford Ranger (2006–2011)","Mazda RX8","Mercedes-Benz W203/W209/W211","Nissan 350Z (ECCS 2)","Nissan Patrol TB48 Y61 (ME C23)","Porsche 996 2001 (ME 7.8)","Porsche Boxster 2003 with PSM (ME 7.8)","PSA Peugeot / Citroën (206, 207, 307, C2, C3, C4)","Renault Clio II (X65) phase 2/3, 2001-2012","Skidoo 900R 2022 (Bosch MG1C)","Skidoo 900R 2024 (Bosch MG1C)","Skidoo 900T 2019-2022 (Bosch ME17.8.5)","Suzuki Jimny 2018","Suzuki Swift (ZC32)","Toyota Auris/Corolla E150 (ZR)","Toyota GT86","Volvo C30 (ME9.0)","Volvo ME 7.0.1 (250kbit)","Volvo ME 7.0.1 2005+","VW Golf MK5 R32 MT VAG PL46","VW Passat 3C (R36) VAG PQ36 2008 (MED 9.1)","VW Polo IV (9N3) GTI CUP PQ34 (ME 7.5)"}),
            choice("protoModelBus","CAN Bus (Vehicle Model)|CAN do veículo|Fahrzeug-CAN",{"CAN 1","CAN 2"}),
            choice("protoDrive","Powertrain Integration|Grupo motopropulsor|Antriebsstrang",{"offProtocol","BMW DCT (GS7D36SG) transmission control","CANTCU","Dodge 8HP","External TCU control","External TCU control V2","Turbolamik control","VAG Automatic pre 2012 (DQ250/DQ500/ZF 5HP) TCU control","VW Haldex GEN1","Mercedes 722.6 / NAG1 (EGS52)"}),
            choice("protoDriveBus","CAN Bus (Powertrain Integration)|CAN da transmissão|Antriebs-CAN",{"CAN 1","CAN 2"})
        }});
        result.append(Group{"protocolsPeripheral","Peripheral Integration|Periféricos|Peripherie",{
            choice("protoPeripheral","Peripheral Integration Protocol|Protocolo de periféricos|Peripherieprotokoll",{"offProtocol","BMW E8/E9x Electric Power Steering","BMW E9x EKPM (Fuel Pump Control Module)","BMW E85 EKPM (Fuel Pump Control Module)","Ecutek RaceRom9 Port Injection","Toyota Prius NHW20 Electric Power Steering","Volvo Power steering"}),
            choice("protoPeripheralBus","CAN Bus (Peripheral)|CAN dos periféricos|Peripherie-CAN",{"CAN 1","CAN 2"})
        }});
        result.append(Group{"protocolsShifter","Shifter Integration|Seletor de mudanças|Wählhebel",{
            choice("protoShifter","Shifter Integration Protocol|Protocolo do seletor|Wählhebelprotokoll",{"offProtocol","BMW Fxx DCT"}),
            choice("protoShifterBus","CAN Bus (Shifter)|CAN do seletor|Wählhebel-CAN",{"CAN 1","CAN 2"})
        }});
        result.append(Group{"pdmModules","CAN Modules|Módulos CAN|CAN-Module",{
            choice("pdmBus","Module CAN Bus|Barramento dos módulos|Modulbus",{"CAN 1","CAN 2"}),
            choice("pdmInstalled","PDM20|PDM20|PDM20",{"false","true","twoPdm"}),
            choice("moduleKeypad","Keypad|Teclado|Tastenfeld",{"notInstalled","installed","twoKeypads"}),
            choice("moduleWbo","WBO Modules|Módulos WBO|WBO-Module",{"notInstalled","installed"})
        }});
        for(int i=1;i<=4;++i)
            result.last().fields<<choice("modulePwm"+QString::number(i),i==1?QString("PWM module|Módulo PWM|PWM-Modul"):QString("PWM module id=%1|Módulo PWM id=%1|PWM-Modul id=%1").arg(i),{"notInstalled","installed"});
        for(int i=1;i<=4;++i)
            result.last().fields<<choice("moduleExpansion"+QString::number(i),QString("Expansion module %1|Módulo de expansão %1|Erweiterungsmodul %1").arg(i),{"notInstalled","installed"});
        result.last().fields
            <<choice("legacyInput","Input module|Módulo de entradas|Eingangsmodul",{"notInstalled","installed"})
            <<choice("legacy8Output","8 Output Module|Módulo de 8 saídas|8-Kanal-Ausgangsmodul",{"notInstalled","installed"})
            <<choice("legacyE-Throttle","E-Throttle module|Módulo E-Throttle|E-Throttle-Modul",{"notInstalled","installed","alternateAddress"});
        Group settings{"pdmView1Settings","PDM Settings|Definições PDM|PDM-Einstellungen",{
            choice("pdmSupply","5V Output Activation|Ativação da saída 5 V|5-V-Ausgang",{"alwaysOnPdm","ecuOnPdm"}),
            choice("pdmReset","Automatic Fault Reset|Reposição automática de falhas|Automatischer Fehlerreset",{"false","true"}),
            choice("pdmForce","Force one output to ECU Supply|Forçar uma saída para alimentar a ECU|ECU-Versorgung erzwingen",{"true","false"}),
            choice("pdmConstant","Constant on mode|Sempre ligado|Dauerbetrieb",{"false","true"}),
            choice("pdmLowPower","Low Power Mode|Modo de baixo consumo|Energiesparmodus",{"false","wakeInputs"}),
            choice("pdmSleepPreset","Enter low power mode after|Entrar após|Energiesparmodus nach",
                {"1 hour","12 hours","1 day","2 days","Custom time","10 seconds (testing only)"}),
            number("pdmSleep","Low power mode delay (s)|Atraso (s)|Verzögerung (s)",65535),
            choice("pdmSleep5V","Turn on 5V in LPM|Ativar 5 V em baixo consumo|5 V im Energiesparmodus",{"false","true"}),
            choice("pdmSleepAlways","Turn on always on outputs in LPM|Ativar saídas permanentes|Dauerausgänge im Energiesparmodus",{"false","true"}),
            choice("pdmRate","PDM CAN Bitrate|Velocidade CAN do PDM|PDM-CAN-Bitrate",{"500kbps","1Mbps"}),
            choice("pdmId","PDM ID|ID do PDM|PDM-ID",{"PDM 1 (default)","PDM 2"})
        }};
        for(int i=0;i<settings.fields.size();++i)
            settings.fields[i].frameTitle=i<4?"PDM General Settings|Definições gerais PDM|Allgemeine PDM-Einstellungen":
                i<9?"PDM Low Power Mode|Baixo consumo PDM|PDM-Energiesparmodus":"CAN Settings|Definições CAN|CAN-Einstellungen";
        result.append(settings);
        result.append(Group{"pdmKeys","Keypad settings|Definições do teclado|Tastenfeld-Einstellungen",{
            choice("pdmKeypad","PDM keypad|Teclado do PDM|PDM-Tastenfeld",{"false","Grayhill 15 • CANopen"}),
            choice("pdmLight","Backlight|Retroiluminação|Beleuchtung",{"alwaysOnPdm","ignPdm","ign60","ign300"}),
            number("pdmDark","Lights off|Luzes apagadas|Licht aus",63),
            number("pdmLit","Lights on|Luzes acesas|Licht an",63)
        }});
        Group buttons{"pdmButtons","Button settings|Definições das teclas|Tasteneinstellungen",{}};
        for(int i=1;i<=15;++i){
            const auto key="pdmButton"+QString::number(i);
            const auto label=[i](QString s){return s.replace("%1",QString::number(i));};
            buttons.fields<<choice(key+"Mode",label("Button %1 • Steps|Tecla %1 • Posições|Taste %1 • Stufen"),
                {"false","momentaryPdm","2","3","4","5","6"})
                <<choice(key+"Keep",label("%1 • Keep state|%1 • Manter estado|%1 • Zustand speichern"),{"false","true"})
                <<choice(key+"Led",label("%1 • LED"),{"false","greenPdm","orangePdm","redPdm"});
        }
        result.append(buttons);
        Group routes{"pdmRoutes","Internal outputs|Saídas internas|Interne Ausgänge",{}};
        QStringList sources{"false"};
        for(int i=1;i<=15;++i)sources<<"PDM Button "+QString::number(i)+" State";
        for(int i=1;i<=15;++i){
            const auto key="pdmRoute"+QString::number(i);
            routes.fields<<choice(key+"Source",QString("Internal output %1|Saída interna %1|Interner Ausgang %1").arg(i),sources)
                <<number(key+"State",QString("%1 • State|%1 • Estado|%1 • Zustand").arg(i),5);
        }
        result.append(routes);
        // Keep the original module keys for projects with one PDM.
        const int endPdm=result.size();
        for(int i=endPdm-4;i<endPdm;++i){
            Group second=result.at(i);
            if(second.id=="pdmView1Settings")second.id="pdmView2Settings";
            else second.id.insert(3,"2");
            for(auto &f:second.fields)f.key.insert(3,"2");
            result.append(second);
        }
        for(int i=1;i<=2;++i){
            const auto prefix=QString("canKeypad%1").arg(i);
            Group keypad{"pdmCanKeys"+QString::number(i),QString("Keypad %1 settings|Teclado %1|Tastenfeld %1").arg(i),{
                choice(prefix+"Type","Keypad|Teclado|Tastenfeld",{"false","Blink Marine 4","Blink Marine 6","Blink Marine 8","Blink Marine 12","Blink Marine 15","Blink Marine Racepad","Blink Marine PKP-3500-SI-MT"})
            }};
            result.append(keypad);
        }
        result.append(Group{"pdmCanSetup","Keypad Setup|Configuração do teclado|Tastenfeld einrichten",{
            choice("canKeysTarget","Target ID|ID de destino|Ziel-ID",{"Keypad 1 (0x21)","Keypad 2 (0x22)"}),
            choice("canKeysBaud","Bus Baudrate|Velocidade do barramento|Busgeschwindigkeit",{"250kbit","500kbit"}),
            choice("canKeysSet","Set ID|Definir ID|ID festlegen",{"Keypad 1 (0x21)","Keypad 2 (0x22)"}),
            choice("canKeysModel","Keypad Model|Modelo do teclado|Tastenfeldmodell",{"PKP-SI Series","Racepad PKP-3500-SI-MT"}),
            choice("canKeysColor","Backlight color|Cor da iluminação|Beleuchtungsfarbe",{"OFF","White","Amber","Yellow/Green"}),
            number("canKeysBrightness","Default Brightness|Brilho predefinido|Standardhelligkeit",63),
            number("canKeysEncoder","Encoder Brightness|Brilho do encoder|Encoder-Helligkeit",255),
            choice("canKeysShow","Startup Led Show|LEDs no arranque|LED-Startsequenz",{"OFF","LED show","FLASH"}),
            choice("canKeysProtocol","Keypad Protocol|Protocolo do teclado|Tastenfeldprotokoll",{"J1939","CANOpen"}),
            number("canKeysId","Current CANOpen ID|ID CANopen atual|Aktuelle CANopen-ID",127,"ID",1)
        }});
        const QStringList buttonFunctions{
            "No direct function",
            "AC clutch disable",
            "AC request/idle up",
            "Actuator 1 target state",
            "Advanced Warning System, Enable",
            "Advanced Warning System, Enable Cut",
            "After launch power limit disable",
            "Anti-lag enable",
            "Auto transmission gear selector A",
            "Auto transmission gear selector B",
            "Auto transmission gear selector C",
            "Auto transmission gear selector D",
            "Auto transmission lockup enable",
            "Auto transmission manual mode switch",
            "Auto transmission, enable WOT RPM shift",
            "Auto transmission, switch to 2nd shift table",
            "Avg fuel consumption reset",
            "Boost Control Enable",
            "Boost target switch (use table 2)",
            "Boost target switch (use table 3)",
            "Brake pedal/stop light active",
            "CAN, Disable TX",
            "Chassis SPORT MODE",
            "Clutch switch",
            "Counter 1 down",
            "Counter 1 reset",
            "Counter 1 up",
            "Counter 2 down",
            "Counter 2 reset",
            "Counter 2 up",
            "Counter 3 down",
            "Counter 3 reset",
            "Counter 3 up",
            "Counter 4 down",
            "Counter 4 reset",
            "Counter 4 up",
            "Counter 5 down",
            "Counter 5 reset",
            "Counter 5 up",
            "Counter 6 down",
            "Counter 6 reset",
            "Counter 6 up",
            "Cruise control, Abort",
            "Cruise control, Accelerate",
            "Cruise control, Decelerate",
            "Cruise control, Enable Switch",
            "Cruise control, Resume",
            "Cruise control, Set",
            "DCT Drivelogic DOWN",
            "DCT Drivelogic UP",
            "Direct ECU Output control 1",
            "Direct ECU Output control 2",
            "Direct ECU Output control 3",
            "Direct ECU Output control 4",
            "Edge-Triggered Pulse output 1 trigger input",
            "Edge-Triggered Pulse output 2 trigger input",
            "Edge-Triggered Pulse output 3 trigger input",
            "Edge-Triggered Pulse output 4 trigger input",
            "EGT Power Cut, Enable",
            "Electric Waterpump Override",
            "Engine runtime+max reset",
            "Error codes, Clear all codes",
            "External Lambda 1, Error",
            "External Lambda 1, Valid",
            "External Lambda 2, Error",
            "External Lambda 2, Valid",
            "Extra fuel 1 table activation switch",
            "Extra fuel 2 table activation switch",
            "Extra fuel 3 table activation switch",
            "Extra fuel/ign table activation switch (all selected tables)",
            "Extra ignition 1 table activation switch",
            "Extra ignition 2 table activation switch",
            "Extra ignition 3 table activation switch",
            "Fan + Electric Waterpump Override",
            "Fan Override",
            "Fuel Adaptation, Enable Adaptation",
            "Fuel Pump Override",
            "Idle control disable",
            "Ignition key",
            "Ignition Trim Table, Reset",
            "Launch control switch, enable stage 1",
            "Launch control switch, enable stage 2",
            "Launch control switch, enable stage 3",
            "Lean Power Cut, Enable",
            "Logging, reset and start new file",
            "Logging, run",
            "MDash page/reset CEL (hold)",
            "Nitrous enable switch",
            "Nitrous purge input",
            "Nitrous stage 1 activate",
            "Nitrous stage 2 activate",
            "Nitrous stage 3 activate",
            "Nitrous stage 4 activate",
            "Nitrous stage 5 activate",
            "Nitrous stage 6 activate",
            "Nitrous timer run",
            "Overrun fuel cut disable",
            "Power management system disable",
            "Power management system enable",
            "Rolling launch control switch",
            "RPM limit, enable GP limiter 1",
            "RPM limit, enable GP limiter 2",
            "RPM limit, enable GP limiter 3",
            "RPM limit, use secondary limit RPM",
            "RPM limit, use secondary mode",
            "SENT Protocol Input 1",
            "SENT Protocol Input 2",
            "Shiftcut",
            "Shiftcut Enable",
            "Speed limit 1 enable/set",
            "Speed limit 2 enable/set",
            "Speed limit 3 enable/set",
            "Speed limit reset",
            "Starter motor input",
            "Stop engine/prevent start",
            "Tachometer/Speedometer, show monitor value 1",
            "Tachometer/Speedometer, show monitor value 2",
            "Tachometer/Speedometer, show monitor value 3",
            "Throttle Blip Enable",
            "Throttle Blip Trigger",
            "Time After Launch/N2O Timer Hold",
            "Timer 1 hold",
            "Timer 1 start",
            "Timer 1 stop/reset",
            "Timer 2 hold",
            "Timer 2 start",
            "Timer 2 stop/reset",
            "Timer 3 hold",
            "Timer 3 start",
            "Timer 3 stop/reset",
            "Timer 4 start",
            "Timer 4 stop/reset",
            "Timer 5 start",
            "Timer 5 stop/reset",
            "Timer 6 start",
            "Timer 6 stop/reset",
            "Traction control, Disable",
            "Transbrake bump/creep button (Auto/8HP/Liberty)",
            "Transbrake hold button (Auto/8HP/Liberty)",
            "Transmission Clutchkick/burnout mode (8HP)",
            "Transmission Converter Slip Request (8HP)",
            "Transmission DOWN shift (Auto/Seq/8HP/DCT/DSG/TCU/Liberty ctrl)",
            "Transmission DRIVE switch (8HP)",
            "Transmission Gear 1 lockout (8HP)",
            "Transmission MANUAL switch (8HP/Liberty)",
            "Transmission Mode Switch M/D (DCT/DSG)",
            "Transmission Neutral switch (8HP/DCT/DSG/Liberty)",
            "Transmission PARK switch (8HP)",
            "Transmission Reverse switch (8HP/DCT/DSG)",
            "Transmission UP shift (Auto/Seq/8HP/DCT/DSG/TCU/Liberty ctrl)",
            "Tripmeter, reset",
            "Tripmeter, use Tripmeter 2/Fuel used 2",
            "User Cut Table 1, enable",
            "User Cut Table 2, enable",
            "User PID 1 enable control",
            "User PID 2 enable control",
            "User PID 3 enable control",
            "User PID 4 enable control",
            "Virtual fuel tank Decrease",
            "Virtual fuel tank Increaase",
            "Virtual fuel tank reset level/Reset fuel used",
            "Water/Methanol Injection, enable",
            "Water/Methanol Injection, low level sensor",
            "Wheel setup, use setup 2 when active",
            "Wheel setup, use setup 3 when active",
            "Wheel setup, use setup 4 when active",
            "WIFI, enable"
        };
        const QStringList userColors{"false","Off","redPdm","greenPdm","Blue","Yellow","Cyan","Purple"};
        // Keep the existing button keys for both keypads.
        for(int pad=1;pad<=2;++pad){
            const auto prefix=QString("canKeypad%1").arg(pad);
            for(int i=1;i<=15;++i){
                const auto k=prefix+"Button"+QString::number(i);
                Group page{"pdmPad"+k,QString("Button %1|Botão %1|Taste %1").arg(i),{
                    number(k+"Description","Description|Descrição|Beschreibung",0),
                    choice(k+"Mode","Steps|Posições|Stufen",{"false","momentaryPdm","2","3","4","5","6","dual3","dualHold","dual4"}),
                    choice(k+"Keep","Keep state|Manter estado|Zustand speichern",{"false","true"}),
                    choice(k+"Function","Function|Função|Funktion",buttonFunctions),
                    choice(k+"Function2","Function 2|Função 2|Funktion 2",buttonFunctions),
                    choice(k+"Colors","Button State Colors|Cores por estado|Zustandsfarben",{"redFirst","offFirst","false"}),
                    choice(k+"Led","User Color 1|Cor personalizada 1|Benutzerfarbe 1",userColors+QStringList{"orangePdm"}),
                    choice(k+"Led2","User Color 2|Cor personalizada 2|Benutzerfarbe 2",userColors)
                }};
                result.append(page);
            }
            for(int i=1;i<=4;++i){
                const auto k=prefix+"Encoder"+QString::number(i);
                result.append(Group{"pdmPad"+k,QString("Encoder %1|Encoder %1|Drehgeber %1").arg(i),{
                    number(k+"Description","Description|Descrição|Beschreibung",0),
                    choice(k+"Type","Encoder Type|Tipo de encoder|Drehgebertyp",{"Not used by this ECU","Rotary Encoder"}),
                    number(k+"Steps","Steps|Posições|Stufen",65535),
                    choice(k+"Pattern","LED Pattern|Padrão LED|LED-Muster",{"Single LED","Bar graph","One+First/Last"}),
                    number(k+"Offset","LED Offset|Desvio LED|LED-Versatz",65535,"",-65535)
                }});
            }
        }
        appendPdmViews(result);
        for(const QString &kind:QStringList{"obd","rx","tx"}){
            const int count=kind=="obd"?1:kind=="rx"?36:10;
            for(int i=1;i<=count;++i){
                const QString p=kind+QString::number(i);
                Group g{p,kind=="obd"?QString("OBD2"):QString("CAN %1 %2").arg(kind.toUpper()).arg(i),{}};
                auto &fields=g.fields;
                if(kind=="rx")
                    fields<<choice(p+"Mode","Input mode|Modo de entrada|Eingangsmodus",{"false","CAN","OBD2 01","OBD2 22"});
                else fields<<choice(p+"Enabled","Enabled|Ativo|Aktiv",{"false","true"});
                fields<<choice(p+"Bus","Bus|Barramento|Bus",{"CAN 1","CAN 2"})
                      <<choice(p+"Format","Identifier format|Formato do identificador|Kennungsformat",{"11 bit","29 bit"})
                      <<number(p+"Id",kind=="obd"?"Request ID|ID do pedido|Anfrage-ID":"CAN ID",0x1fffffff,"ID");
                if(kind=="obd"){
                    fields<<number(p+"Response","Response ID|ID da resposta|Antwort-ID",0x1fffffff,"ID");
                }else{
                    fields<<choice(p+"Endian","Byte order|Ordem dos bytes|Byte-Reihenfolge",{"Little endian","Big endian"});
                    if(kind=="rx"){
                        fields<<number(p+"Pid","PID",65535,"ID")
                              <<choice(p+"UseTimeout","Use timeout|Usar tempo limite|Zeitüberwachung",{"false","true"})
                              <<number(p+"Timeout","Timeout|Tempo limite|Zeitüberschreitung",65535,"ms")
                              <<number(p+"Interval","Request interval|Intervalo entre pedidos|Abfrageintervall",65535,"ms",1)
                              <<choice(p+"Filter","Match|Filtro|Filter",{"false","equal","different"})
                              <<choice(p+"Width","Match width|Largura do filtro|Filterbreite",{"8 bit","16 bit"})
                              <<choice(p+"PositionUnit","Position unit|Unidade de posição|Positionseinheit",{"byteOffset","bitOffset"})
                              <<number(p+"MatchBit","Start bit (0 = LSB)|Bit inicial (0 = LSB)|Startbit (0 = LSB)",63)
                              <<number(p+"MatchByte","Match byte|Byte de comparação|Vergleichsbyte",7)
                              <<number(p+"Mask","Mask|Máscara|Maske",65535,"ID")
                              <<number(p+"Match","Match value|Valor de comparação|Vergleichswert",65535,"ID");
                    }else fields<<choice(p+"Rate","Send rate|Frequência de envio|Senderate",{"1 Hz","5 Hz","10 Hz","20 Hz","50 Hz","100 Hz","200 Hz","onChange"});
                    if(kind=="tx")fields<<choice(p+"Count","Values per message|Valores por mensagem|Werte pro Nachricht",{"1","2","3","4","5","6","7","8"});
                    for(int j=1;j<=(kind=="rx"?1:8);++j){
                        const QString k=p+"V"+QString::number(j);
                        const QString prefix=kind=="rx"?"":QString::number(j)+" · ";
                        auto label=[&](QString title){return prefix+title.replace("|","|"+prefix);};
                        if(kind=="tx")fields<<choice(k+"Source",label("Source|Origem|Quelle"),{"RPM","TPS","MAP","Lambda","CLT","IAT","Battery"});
                        fields<<number(k+"Byte",label("Start byte|Byte inicial|Startbyte"),7)
                              <<choice(k+"Type",label("Data type|Tipo de dados|Datentyp"),{"U8","S8","U16","S16","U32","S32"})
                              <<number(k+"Mul",label("Multiplier|Multiplicador|Multiplikator"),1e6,"",-1e6,6)
                              <<number(k+"Div",label("Divisor|Divisor|Divisor"),1e6,"",-1e6,6)
                              <<number(k+"Offset",label("Offset|Desvio|Versatz"),1e6,"",-1e6,6);
                    }
                }
                result.append(g);
            }
        }
        return result;
        }();
        return groups;
    }
    QString section;
    int lang;
    QTabWidget *tabs;

    struct Cell {Field spec; QLineEdit *number; QComboBox *choice;};
    QMap<QString,Cell> cells;

    QString tr3(const QString &s)const{return s.split('|').value(lang,s);}
    QString option(const QString &s)const{
        static const QMap<QString,QString> words{
            {"alwaysOnPdm","Always on|Sempre ligado|Immer an"},
            {"ecuOnPdm","With ECU|Com a ECU|Mit ECU"},
            {"ignPdm","Ignition|Ignição|Zündung"},
            {"ign60","Ignition + 1 min|Ignição + 1 min|Zündung + 1 min"},
            {"ign300","Ignition + 5 min|Ignição + 5 min|Zündung + 5 min"},
            {"momentaryPdm","Momentary|Momentâneo|Taster"},
            {"greenPdm","Green|Verde|Grün"},{"orangePdm","Orange|Laranja|Orange"},{"redPdm","Red|Vermelho|Rot"},
            {"notInstalled","Not installed|Não instalado|Nicht installiert"},
            {"installed","Installed|Instalado|Installiert"},
            {"offProtocol","Disabled|Desativado|Deaktiviert"},
            {"customRate","User settings|Personalizado|Benutzerdefiniert"},
            {"byteOffset","Bytes|Bytes|Bytes"},
            {"bitOffset","Bits|Bits|Bits"},
            {"equal","Must match|Tem de coincidir|Muss übereinstimmen"},
            {"different","Must not match|Não pode coincidir|Darf nicht übereinstimmen"},
            {"onChange","On change|Ao mudar|Bei Änderung"},
            {"rpmLock","RPM lock|Manter rotação|Drehzahl halten"},
            {"speedLock","Speed lock|Manter velocidade|Geschwindigkeit halten"},
            {"digitalSwitch","Digital input|Entrada digital|Digitaleingang"},
            {"internalSwitch","Internal output|Saída interna|Interner Ausgang"},
            {"launchSwitchOff","Launch switch released|Botão de arranque solto|Starttaste losgelassen"},
            {"launchOff","Launch control released|Controlo de arranque desativado|Startregelung beendet"},
            {"clutchOff","Clutch released|Embraiagem solta|Kupplung gelöst"},
            {"brakeOff","Transbrake released|Transbrake solto|Transbrake gelöst"},
            {"moving","Speed detected|Velocidade detetada|Geschwindigkeit erkannt"},
            {"onTimer","Timer start|Início da contagem|Timerstart"},
            {"shaft","Driveshaft RPM|Rotação do veio|Kardanwellendrehzahl"},
            {"Driven","Driven wheels|Rodas motrizes|Antriebsräder"},
            {"Undriven","Undriven wheels|Rodas não motrizes|Nicht angetriebene Räder"},
            {"Fuel","Fuel cut|Corte de combustível|Kraftstoffabschaltung"},
            {"Spark","Ignition cut|Corte de ignição|Zündunterbrechung"},
            {"Fixed","Fixed value|Valor fixo|Festwert"},
            {"Table","Table|Tabela|Tabelle"},
            {"Held","While input is active|Enquanto a entrada estiver ativa|Solange Eingang aktiv"},
            {"Latched","Latched until reset|Memorizado até repor|Bis zum Zurücksetzen"},
            {"Never","Never (50 km rollover)|Nunca (reinicia aos 50 km)|Nie (Umlauf bei 50 km)"},
            {"Stopped","Stationary > 2 s|Parado > 2 s|Stillstand > 2 s"},
            {"Launch","Launch control input|Entrada de arranque|Launch-Control-Eingang"},
            {"Clutch","Clutch input|Entrada da embraiagem|Kupplungseingang"},
            {"Current","Current trip|Percurso ativo|Aktuelle Strecke"},
            {"Both","Both trips|Ambos os percursos|Beide Strecken"},
            {"Speed","Vehicle speed (km/h)|Velocidade (km/h)|Geschwindigkeit (km/h)"},
            {"Pedal","Pedal (%)|Pedal (%)|Pedal (%)"},
            {"Gear","Gear|Mudança|Gang"},
            {"RetardFuel","Retard + fuel cut|Atraso + corte de combustível|Spätverstellung + Kraftstoffabschaltung"},
            {"RetardSpark","Retard + ignition cut|Atraso + corte de ignição|Spätverstellung + Zündunterbrechung"},
            {"Front","Front|Dianteiras|Vorne"},{"Rear","Rear|Traseiras|Hinten"},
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

    QWidget *editor(const Field &f,const QString &key){
        Cell c{f,nullptr,nullptr};
        QWidget *widget;
        if(!f.options.isEmpty()){
            auto *box=c.choice=new QComboBox;
            const bool module=key.startsWith("module") || key.startsWith("legacy") || key=="pdmInstalled" || key=="pdmBus";
            const bool proto=key.startsWith("proto");
            if(f.frameTitle.isEmpty() && !key.startsWith("canKeypad") && !module && !proto && !key.startsWith("sg") && !key.startsWith("canKeys"))box->addItem(QString::fromUtf8("—"),QString());
            auto choices=f.options;
            if(QStringList{"protoBrake","protoClutch","protoSpeed","protoEsp","protoAc","protoCruise"}.contains(key))choices.move(1,0);
            for(const auto &v:choices){
                auto label=option(v);
                if(!f.frameTitle.isEmpty()){
                    if(v=="500kbps")label=tr3("500 kbit (default)|500 kbit (predefinido)|500 kbit (Standard)");
                    if(v=="1Mbps")label="1 MBit";
                    if(v=="ecuOnPdm")label=tr3("ECU turn on|Ao ligar a ECU|Beim ECU-Start");
                    if(v=="wakeInputs")label=tr3("Enabled, wake up from change on PDM input 1-7|Acordar ao mudar uma entrada PDM 1-7|Aufwecken bei Änderung am PDM-Eingang 1-7");
                    if(key.endsWith("Reset") && v=="true")label=tr3("Clear faults when ECU is turned on|Limpar falhas ao ligar a ECU|Fehler bei ECU-Start löschen");
                }
                if(key=="moduleKeypad" && v=="installed")label=tr3("Installed (1 keypad)|Instalado (1 teclado)|Installiert (1 Tastenfeld)");
                if(v=="twoKeypads")label=tr3("Installed (2 keypads)|Instalados (2 teclados)|Installiert (2 Tastenfelder)");
                if(v=="alternateAddress")label=tr3("Installed (alternative address)|Instalado (endereço alternativo)|Installiert (alternative Adresse)");
                if(key=="pdmInstalled")label=v=="twoPdm"?tr3("Installed (2 PDMs)|Instalados (2 PDMs)|Installiert (2 PDMs)"):
                    v=="true"?tr3("Installed (1 PDM)|Instalado (1 PDM)|Installiert (1 PDM)"):option("notInstalled");
                if((proto || key.startsWith("sg")) && v=="true")label=tr3("Enabled|Ativado|Aktiviert");
                if((proto || key.startsWith("sg")) && v=="false")label=option("offProtocol");
                if(key.startsWith("sg") && v!="false" && v!="true")label=v;
                if(key=="protoDrive"){
                    static const QMap<QString,QString> labels{
                        {"BMW DCT (GS7D36SG) transmission control","BMW DCT (GEN1/GEN2)(500kbit)"},
                        {"CANTCU","CANTCU V1.1 TCU control(base id 0x450)"},
                        {"Dodge 8HP","Dodge 8HP TCU control (500kbit)"},
                        {"External TCU control","External TCU control V1"},
                        {"External TCU control V2","External TCU control V2"},
                        {"Turbolamik control","Turbolamik ZF 6HP/8HP TCU control (base id 0x450)"},
                        {"VAG Automatic pre 2012 (DQ250/DQ500/ZF 5HP) TCU control","VAG Automatic pre 2012 (DQ250/DQ500/ZF 5HP) TCU control, (500kbit)"},
                        {"VW Haldex GEN1","VW Haldex GEN1 TCU control, (500kbit)"},
                        {"Mercedes 722.6 / NAG1 (EGS52)","BETA: Mercedes 722.6 / NAG1 (EGS52) (use only if instructed)"},
                    };
                    label=labels.value(v,label);
                }
                if(key=="canKeysBaud" && v=="500kbit")label=tr3("500kbit (Tunuino Default)|500kbit (Padrão Tunuino)|500kbit (Tunuino-Standard)");
                if(key=="canKeysModel" && v=="Racepad PKP-3500-SI-MT")
                    label=tr3("Racepad (don't write to other keypads!)|Racepad (não gravar noutros teclados!)|Racepad (nicht auf andere Tastenfelder schreiben!)");
                if((key=="canKeysColor" || key=="canKeysShow") && v=="OFF")label=tr3("Off|Desligado|Aus");
                if(key=="canKeysShow" && v=="LED show")label=tr3("Led show|Sequência de LEDs|LED-Sequenz");
                if(key=="canKeysShow" && v=="FLASH")label="Flash";
                if(key.startsWith("canKeypad")){
                    if(key.endsWith("Keep"))label=v=="true"?
                        tr3("Keep last state when power is lost|Manter o último estado ao desligar|Letzten Zustand beim Ausschalten behalten"):
                        tr3("Reset to off when power is lost|Repor em desligado ao cortar a alimentação|Beim Ausschalten zurücksetzen");
                    if(v=="No direct function")label=tr3("No direct function|Sem função direta|Keine direkte Funktion");
                    if(v=="redFirst")label=tr3("Blink Marine: Red, Green, Blue, Yellow, Cyan, Purple|Blink Marine: Vermelho, Verde, Azul, Amarelo, Ciano, Roxo|Blink Marine: Rot, Grün, Blau, Gelb, Cyan, Lila");
                    if(v=="offFirst")label=tr3("Blink Marine: Off, Green, Blue, Yellow, Cyan, Purple|Blink Marine: Desligado, Verde, Azul, Amarelo, Ciano, Roxo|Blink Marine: Aus, Grün, Blau, Gelb, Cyan, Lila");
                    if(v=="false" && (key.endsWith("Led") || key.endsWith("Led2") || key.endsWith("Colors")))label=tr3("Not used|Não utilizado|Nicht verwendet");
                    if(v.startsWith("Blink Marine ")){
                        const auto model=v.mid(13);
                        label="Blink Marine, "+model+(model.toInt()?tr3("-buttons| botões| Tasten"):QString());
                    }
                    if(v=="false" && key.endsWith("Type"))label=tr3("Not used|Não utilizado|Nicht verwendet");
                    if(key.endsWith("Mode")){
                        if(v=="false")label=tr3("Not used / Used by other ECU/PDM|Não usado / Usado por outra ECU ou PDM|Nicht verwendet / Andere ECU oder PDM");
                        if(v.toInt())label=v+tr3(" positions| posições| Positionen");
                        if(v=="dual3")label=tr3("3 positions, 2 functions (off-func1-func2)|3 posições, 2 funções (desligado-F1-F2)|3 Positionen, 2 Funktionen (aus-F1-F2)");
                        if(v=="dualHold")label=tr3("3 positions, 2 functions (hold for second function)|3 posições, 2 funções (manter premido para a segunda)|3 Positionen, 2 Funktionen (halten für zweite Funktion)");
                        if(v=="dual4")label=tr3("4 positions, 2 functions (off-func1-func2-both)|4 posições, 2 funções (desligado-F1-F2-ambas)|4 Positionen, 2 Funktionen (aus-F1-F2-beide)");
                    }
                }
                box->addItem(label,v);
            }
            if(key.startsWith("canKeypad") && key.endsWith("Led")){
                // A former orange selection can still be displayed and saved.
                if(auto *list=qobject_cast<QListView*>(box->view()))list->setRowHidden(box->findData("orangePdm"),true);
            }
            if(keypadFunction(key)){
                box->setEditable(true);
                box->setInsertPolicy(QComboBox::NoInsert);
                auto *search=box->completer();
                search->setCompletionMode(QCompleter::PopupCompletion);
                search->setFilterMode(Qt::MatchContains);
                search->setCaseSensitivity(Qt::CaseInsensitive);
                connect(box->lineEdit(),&QLineEdit::editingFinished,box,[box]{
                    box->setEditText(box->itemText(box->currentIndex()));
                });
            }
            if(key.startsWith("canKeys")){
                int initial=key=="canKeysShow"?2:(key=="canKeysBaud" || key=="canKeysColor")?1:0;
                box->setProperty("initialIndex",initial);
                box->setCurrentIndex(initial);
            }
            if(key.startsWith("sg")){
                box->setCurrentIndex(key=="sgSource"?2:0);
                box->setProperty("initialIndex",box->currentIndex());
            }

            if(!f.frameTitle.isEmpty() && key.startsWith("pdmView") && key.endsWith("Rate")){
                box->setCurrentIndex(box->findData("10Hz"));
                box->setProperty("initialIndex",box->currentIndex());
            }
            widget=box;
        }else{
            auto *line=c.number=new QLineEdit;
            line->setPlaceholderText(QString::fromUtf8("—"));
            if(key=="sgCount")line->setPlaceholderText("6");
            if(key.startsWith("sgKph"))line->setPlaceholderText("0.0");
            if(key.startsWith("canKeys")){
                QString initial=key=="canKeysId"?"0x15":key=="canKeysBrightness"?"63":"0";
                line->setProperty("keypadDefault",initial);
                line->setText(initial);
                if(key!="canKeysId")line->setValidator(new QIntValidator(0,int(f.high),line));
                connect(line,&QLineEdit::editingFinished,line,[line,initial,key]{
                    const auto text=line->text().trimmed();
                    if(text.isEmpty()){line->setText(initial);return;}
                    if(key=="canKeysId"){
                        bool ok=false;int n=text.toInt(&ok,text.startsWith("0x",Qt::CaseInsensitive)?16:10);
                        if(ok && n>=1 && n<=127)line->setText("0x"+QString::number(n,16).toUpper());
                    }
                });
            }
            line->setMaxLength(20);
            line->setToolTip(QString("%1   [%2 … %3] %4").arg(key).arg(f.low).arg(f.high).arg(f.unit));
            if(key.endsWith("Description")){line->setMaxLength(128);line->setPlaceholderText("");line->setToolTip(tr3(f.label));}
            if(key.startsWith("canKeypad") && key.contains("Encoder") && !key.endsWith("Description"))line->setPlaceholderText("0");
            if(key=="protoVin"){line->setMaxLength(17);line->setToolTip("VIN • 17 • A-Z / 0-9");}
            if(key.startsWith("rx") && key.endsWith("Timeout"))line->setToolTip("0 – 65.535 s");

            widget=line;
        }
        widget->setObjectName("f4_"+key);
        cells.insert(key,c);
        return widget;
    }
    void calculateWheel(QLineEdit *target){
        QDialog dlg(this);
        dlg.setWindowTitle(tr3("Tyre dimensions|Dimensões do pneu|Reifengröße"));
        auto *form=new QFormLayout(&dlg);
        auto input=[&](QString label,double maximum){
            auto *box=new QDoubleSpinBox(&dlg);
            box->setRange(0,maximum);box->setDecimals(1);
            box->setSpecialValueText("—");
            form->addRow(tr3(label),box);
            return box;
        };
        auto *width=input("Width (mm)|Largura (mm)|Breite (mm)",1000);
        auto *profile=input("Aspect ratio (%)|Perfil (%)|Querschnitt (%)",150);
        auto *rim=input("Rim (in)|Jante (pol.)|Felge (Zoll)",80);
        auto *result=new QLabel;
        form->addRow(tr3("Nominal circumference|Perímetro nominal|Nennumfang"),result);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        form->addRow(buttons);
        auto update=[=]{
            const double mm=nominalMm(width->value(),profile->value(),rim->value());
            const bool ok=mm>=1 && mm<=10000;
            buttons->button(QDialogButtonBox::Ok)->setEnabled(ok);
            result->setText(ok?QString::number(mm,'f',1)+" mm":"—");
        };
        for(auto *box:{width,profile,rim})connect(box,&QDoubleSpinBox::valueChanged,&dlg,update);
        connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        update();
        if(dlg.exec()==QDialog::Accepted)
            target->setText(QString::number(nominalMm(width->value(),profile->value(),rim->value()),'f',1));
    }
    void keypadSetup(const Group &g){
        auto *scroll=new QScrollArea;
        scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
        auto *body=new QWidget;body->setObjectName("keypadSetup");
        body->setStyleSheet("#keypadSetup{background:black;} QGroupBox{border:0;margin:0;padding:0;background:transparent;}"
            "QLabel{background:transparent;color:white;font:9pt 'Segoe UI';}"
            "QComboBox,QLineEdit{background:#eee;color:#171719;min-height:19px;border:1px solid #87878b;border-radius:2px;padding:0 3px;}"
            "QComboBox QAbstractItemView{background:#eee;color:#161616;selection-background-color:#1574ba;}"
            "QPushButton:disabled{background:#303033;color:#bbb;border:1px solid #646464;border-radius:3px;padding:4px 15px;}");
        auto *stack=new QVBoxLayout(body);stack->setContentsMargins(5,1,16,6);stack->setSpacing(6);
        auto *title=new QLabel(tr3(g.title));title->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;");
        stack->addWidget(title);
        auto group=[&](QString name){
            auto *frame=new ModuleFrame(name);stack->addWidget(frame);
            auto *grid=new QGridLayout(frame);
            grid->setContentsMargins(12,26,12,10);grid->setSpacing(5);
            grid->setColumnMinimumWidth(0,148);grid->setColumnMinimumWidth(1,18);
            grid->setColumnStretch(2,1);return grid;
        };
        auto paragraph=[](QGridLayout *grid,QString text){
            auto *label=new QLabel(text);label->setWordWrap(true);label->setIndent(10);
            grid->addWidget(label,grid->count()?grid->rowCount():0,0,1,3);
        };
        paragraph(group(tr3("Info|Informação|Info")),tr3("These settings are stored in the keypad.\nProgram connected keypads one at a time.|Estas definições ficam guardadas no teclado.\nPrograme um teclado de cada vez.|Diese Einstellungen werden im Tastenfeld gespeichert.\nProgrammieren Sie jeweils nur ein Tastenfeld."));
        auto *setup=group(tr3(g.title));
        auto *protocol=group(tr3("Keypad Protocol setup|Configuração do protocolo do teclado|Tastenfeldprotokoll einrichten"));
        for(const auto &f:g.fields){
            auto *grid=(f.key=="canKeysProtocol" || f.key=="canKeysId")?protocol:setup;
            int row=grid->count()?grid->rowCount():0;
            auto *w=editor(f,f.key);
            auto *label=new QLabel(tr3(f.label));label->setBuddy(w);grid->addWidget(label,row,0);
            auto *line=new QHBoxLayout;line->setSpacing(8);grid->addLayout(line,row,2);
            w->setFixedWidth(f.key=="canKeysModel"?qMax(258,w->sizeHint().width()):f.key=="canKeysBaud"?qMax(196,w->sizeHint().width()):f.options.isEmpty()?112:148);
            line->addWidget(w);
            QString hint;
            if(f.key=="canKeysBrightness")hint="(0-63)";
            if(f.key=="canKeysEncoder")hint=tr3("(0-255, only Racepad)|(0-255, apenas Racepad)|(0-255, nur Racepad)");
            if(f.key=="canKeysId")hint=tr3("(0x15 default)|(0x15 predefinido)|(0x15 Standard)");
            if(!hint.isEmpty())line->addWidget(new QLabel(hint));
            line->addStretch();
            if(f.key=="canKeysBaud")hint=tr3("Match the keypad CAN bitrate.|Use a velocidade CAN do teclado.|CAN-Bitrate des Tastenfelds verwenden.");
            if(f.key=="canKeysColor")hint=tr3("Keypad backlight color|Cor da iluminação do teclado|Farbe der Tastenbeleuchtung");
            if(f.key=="canKeysShow")hint=tr3("LED sequence at power-up|Sequência de LEDs ao ligar|LED-Sequenz beim Einschalten");
            if(f.key=="canKeysProtocol")hint=tr3("Select the protocol to use after programming.|Selecione o protocolo após a programação.|Protokoll nach der Programmierung auswählen.");
            if(!hint.isEmpty()){
                auto *help=new QToolButton;help->setText("?");help->setToolTip(hint);help->setFixedSize(18,19);
                help->setStyleSheet("color:#17aeef;background:transparent;border:0;");
                connect(help,&QToolButton::clicked,help,[help,hint]{QToolTip::showText(help->mapToGlobal(QPoint(0,18)),hint,help);});
                grid->addWidget(help,row,1);
            }
        }
        paragraph(protocol,tr3("This changes the protocol used by the keypad.\nSelect J1939 to convert a CANopen keypad to J1939.|Esta função altera o protocolo do teclado.\nSelecione J1939 para converter um teclado CANopen para J1939.|Hier ändern Sie das Tastenfeldprotokoll.\nWählen Sie J1939, um ein CANopen-Tastenfeld auf J1939 umzustellen."));
        for(auto *grid:{setup,protocol}){
            auto *write=new QPushButton(tr3("Write to Keypad|Gravar no teclado|Auf Tastenfeld schreiben"));
            write->setObjectName(grid==setup?"writeKeypadSettings":"writeKeypadProtocol");
            write->setEnabled(false);write->setToolTip(tr3("Offline project only|Apenas projeto offline|Nur Offline-Projekt"));
            grid->addWidget(write,grid->rowCount(),0,1,3,Qt::AlignLeft);
        }
        stack->addStretch();scroll->setWidget(body);tabs->addTab(scroll,tr3(g.title));
    }
    QMap<QString,const Group*> pendingPdm;
    QMap<QString,QString> pdmOwners;
    #include "PdmViews.inc"
    void ensurePdmPage(const QString &id){
        const auto *group=pendingPdm.take(id);
        if(group)addPdmView(*group);
    }
    void addGroup(const Group &g,QVBoxLayout *combined=nullptr){
        if(g.id.startsWith("pdmView")){
            // The catalog has static lifetime. Only create the controls for pages
            // that are opened or contain saved values. Keep both settings slots.
            if(g.id.endsWith("Settings"))addPdmView(g);
            else{
                pendingPdm.insert(g.id,&g);
                for(const auto &field:g.fields)pdmOwners.insert(field.key,g.id);
            }
            return;
        }
        if(g.id=="pdmCanSetup"){keypadSetup(g);return;}
        auto *scroll=new QScrollArea;
        scroll->setWidgetResizable(true);
        auto *body=new QWidget;
        auto *layout=new QVBoxLayout(body);
        layout->setContentsMargins(6,5,6,6);
        const bool pad=g.id.startsWith("pdmPad") || g.id.startsWith("pdmCanKeys");
        const bool modules=g.id=="pdmModules" || pad;
        const bool speed=g.id.startsWith("gear");
        QGroupBox *panel=(modules || speed)?new ModuleFrame(tr3(g.title)):new QGroupBox(tr3(g.title));
        auto *form=new QFormLayout(panel);
        form->setLabelAlignment(Qt::AlignLeft);
        form->setVerticalSpacing(4);
        layout->addWidget(panel);
        if(speed){
            panel->setStyleSheet("QGroupBox{border:0;margin:0;padding:0;background:transparent;}");
            form->setContentsMargins(11,24,11,9);form->setHorizontalSpacing(5);
        }
        if(modules){
            scroll->setFrameShape(QFrame::NoFrame);
            layout->setContentsMargins(5,1,20,6);layout->setSpacing(6);
            form->setContentsMargins(11,25,11,10);form->setHorizontalSpacing(4);
            auto *heading=new QLabel(tr3(g.title));heading->setObjectName(pad?"keyHeading":"modulesHeading");
            heading->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;background:black;");
            layout->insertWidget(0,heading);
            body->setObjectName("moduleBody");
            if(pad)panel->setTitle(tr3(g.title)+(g.id.startsWith("pdmPad")?tr3(" settings| • Definições| Einstellungen"):QString()));
            else panel->setTitle(tr3("Bus Settings|Barramento|Bus-Einstellungen"));
            body->setStyleSheet("#moduleBody{background:black;} QGroupBox{border:0;margin:0;padding:0;background:transparent;}"
                "QWidget{font:9pt 'Segoe UI';background:transparent;color:white;}"
                "QComboBox,QLineEdit{background:#eee;color:#171719;min-height:17px;border:1px solid #87878b;border-radius:2px;padding:0 3px;}"
                "QComboBox QAbstractItemView{background:#eee;color:#161616;selection-background-color:#1574ba;}");
        }
        const bool buttonPage=g.id.startsWith("pdmPad") && g.id.contains("Button");
        auto *settingsForm=form;
        QFormLayout *functionForm=nullptr;
        QGroupBox *functionBox=nullptr,*ledBox=nullptr;
        for(const auto &f:g.fields){
            if(buttonPage && (f.key.endsWith("Function") || f.key.endsWith("Colors"))){
                const bool functions=f.key.endsWith("Function");
                auto *box=new ModuleFrame(tr3(g.title)+(functions?tr3(" functions| • Funções| Funktionen"):" LED"));
                form=new QFormLayout(box);
                form->setContentsMargins(11,25,11,10);form->setHorizontalSpacing(4);form->setVerticalSpacing(4);
                form->setLabelAlignment(Qt::AlignLeft);layout->addWidget(box);
                if(functions){functionBox=box;functionForm=form;}
                else ledBox=box;
            }
            if(modules && (f.key=="pdmInstalled" || f.key=="legacyInput")){
                auto *box=new ModuleFrame(f.key=="pdmInstalled"?tr3("Tunuino modules|Módulos Tunuino|Tunuino-Module"):tr3("Discontinued Module|Módulos descontinuados|Ausgelaufene Module"));
                form=new QFormLayout(box);
                form->setContentsMargins(11,25,11,10);form->setHorizontalSpacing(4);form->setVerticalSpacing(5);layout->addWidget(box);
            }
            const auto title=tr3(f.label)+(f.unit.isEmpty() || f.unit=="ID"?QString():
                g.id.startsWith("rx") && f.key.endsWith("Timeout")?" (s)":" ("+f.unit+")");
            if(f.cols==1){
                auto *w=editor(f,f.key);w->setMaximumWidth(215);
                if(g.id=="wheel" && f.unit=="mm"){
                    auto *row=new QHBoxLayout;
                    auto *calc=new QPushButton(tr3("Calculate|Calcular|Berechnen"));
                    row->addWidget(w);row->addWidget(calc);row->addStretch();
                    connect(calc,&QPushButton::clicked,this,[this,w]{calculateWheel(static_cast<QLineEdit*>(w));});
                    form->addRow(title,row);
                }else if(combined || modules){
                    auto *label=new QWidget;
                    label->setFixedWidth(buttonPage?150:pad?115:modules || speed?169:205);
                    auto *row=new QHBoxLayout(label);row->setContentsMargins(0,0,0,0);
                    row->addWidget(new QLabel(title),1);
                    auto *help=new QToolButton;help->setText("?");help->setFixedSize(18,19);
                    help->setStyleSheet("color:#17aeef;background:transparent;border:0;");
                    QString hint=title+" • "+tr3("Offline project setting|Definição offline do projeto|Offline-Projekteinstellung");
                    if(f.key=="protoOffset")hint=tr3("Added to every CAN ID. Example: 0x028 + 2 = 0x02A.|Soma-se a cada ID CAN. Exemplo: 0x028 + 2 = 0x02A.|Wird zu jeder CAN-ID addiert. Beispiel: 0x028 + 2 = 0x02A.");
                    else if(f.key=="protoVin")hint="VIN • 17 • A-Z / 0-9";
                    else if(f.options.contains("CAN 1"))hint=tr3("Select the CAN channel used by this device or protocol.|Escolha o canal CAN do dispositivo ou protocolo.|CAN-Kanal für Gerät oder Protokoll wählen.");
                    else if(pad)hint=title+" • "+tr3(g.title);
                    else if(modules)hint=tr3("Mark as installed only if present on the selected bus.|Marque como instalado se estiver no barramento escolhido.|Nur bei Anschluss an den gewählten Bus aktivieren.");
                    help->setToolTip(hint);
                    connect(help,&QToolButton::clicked,help,[help,hint]{QToolTip::showText(help->mapToGlobal(QPoint(0,18)),hint,help);});
                    row->addWidget(help);
                    w->setFixedWidth(f.options.size()>6 || f.key=="protoShifter"?355:175);
                    if(modules){
                        const int width=buttonPage && f.key.contains("Function")?380:pad?(f.options.isEmpty()?100:185):f.key=="legacyE-Throttle"?180:f.key=="moduleKeypad"?140:130;
                        w->setFixedWidth(qMax(width,w->sizeHint().width()));w->setFixedHeight(20);
                    }
                    if(f.key=="protoDrive" || f.key=="protoModel")w->setFixedWidth(460);
                    if(f.key=="protoDrive")static_cast<QComboBox*>(w)->setMaxVisibleItems(10);
                    if(speed)w->setFixedWidth(f.key=="sgSource"?216:f.key=="sgMode"?270:f.options.isEmpty()?100:194);
                    if(f.key.startsWith("sgKph")){
                        auto *wrap=new QWidget;wrap->setObjectName("row_"+f.key);
                        auto *bar=new QHBoxLayout(wrap);bar->setContentsMargins(0,0,0,0);bar->setSpacing(15);
                        auto *cal=new QPushButton(tr3("Calibrate (any rpm)|Calibrar (qualquer rpm)|Kalibrieren (beliebige Drehzahl)"));
                        bar->addWidget(w);bar->addWidget(cal);bar->addWidget(new QLabel("km/h / 1000rpm"));bar->addStretch();
                        connect(cal,&QPushButton::clicked,this,[this,w,title]{
                            bool ok=false;
                            double v=QInputDialog::getDouble(this,title,tr3("Measured speed (km/h)|Velocidade medida (km/h)|Gemessene Geschwindigkeit (km/h)"),0,0.01,999.99,2,&ok);
                            if(!ok)return;
                            int rpm=QInputDialog::getInt(this,title,cells.value("sgRPM").choice->currentText(),1000,1,100000,1,&ok);
                            if(!ok)return;
                            double ratio=qRound(v*10000/rpm)/10.;
                            if(ratio<=0 || ratio>999.9){
                                QMessageBox::warning(this,title,tr3("Ratio outside range|Relação fora do intervalo|Übersetzung außerhalb des Bereichs"));
                                return;
                            }
                            static_cast<QLineEdit*>(w)->setText(QString::number(ratio,'f',1));
                        });
                        form->addRow(label,wrap);
                    }else form->addRow(label,w);
                }else form->addRow(title,w);
            }else{
                auto *table=new QTableWidget(f.rows,f.cols);
                table->setObjectName("grid_"+f.key);
                table->horizontalHeader()->setDefaultSectionSize(72);
                table->verticalHeader()->setDefaultSectionSize(30);
                table->setFixedHeight(60+30*f.rows);
                for(int r=0;r<f.rows;r++)for(int col=0;col<f.cols;col++)
                    table->setCellWidget(r,col,editor(f,QString("%1.%2.%3").arg(f.key).arg(r).arg(col)));
                if(f.key=="targetSlip"){
                    for(int i=0;i<8;i++)for(bool x:{true,false}){
                        auto *axis=cells.value(QString(x?"slipXBins.0.%1":"slipYBins.0.%1").arg(i)).number;
                        auto *item=new QTableWidgetItem("—");
                        if(x)table->setHorizontalHeaderItem(i,item);
                        else table->setVerticalHeaderItem(i,item);
                        connect(axis,&QLineEdit::textChanged,table,[item](QString text){item->setText(text.isEmpty()?"—":text);});
                    }
                    table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
                }
                if(section=="traction" && f.rows==6){
                    for(int i=0;i<6;++i)for(bool horizontal:{true,false}){
                        const auto axis=horizontal?"tractionControlSpeedBins":"tractionControlSlipBins";
                        auto *line=cells.value(QString("%1.0.%2").arg(axis).arg(i)).number;
                        auto *label=new QTableWidgetItem("—");
                        if(horizontal)table->setHorizontalHeaderItem(i,label);
                        else table->setVerticalHeaderItem(i,label);
                        connect(line,&QLineEdit::textChanged,table,[label](QString v){label->setText(v.isEmpty()?"—":v);});
                    }
                    table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
                    table->setToolTip(tr3("Columns: speed (km/h) • Rows: slip ratio|Colunas: velocidade (km/h) • Linhas: deslizamento|Spalten: Geschwindigkeit (km/h) • Zeilen: Schlupf"));
                }
                form->addRow(new QLabel(title));
                form->addRow(table);
            }
        }
        if(g.id=="protocols"){
            auto *preview=new QLabel;
            preview->setObjectName("kmsPreview");
            preview->setWordWrap(true);
            form->addRow("KMS CAN IDs",preview);
            auto refresh=[this,form,preview]{
                auto protocol=cells.value("protoOutput").choice->currentData().toString();
                const bool kms=protocol=="KMS CAN display", v13=protocol=="Default 1.3";
                const bool active=kms || v13 || protocol=="Default 1.2";
                
                form->setRowVisible(cells.value("protoOffset").number,active);
                form->setRowVisible(cells.value("protoRate").choice,v13);
                const bool custom=v13 && cells.value("protoRate").choice->currentData().toString()=="customRate";
                for(auto name:{"protoSlow","protoFast"})form->setRowVisible(cells.value(name).number,custom);
                form->setRowVisible(preview,kms);
                if(!kms)return;
                auto str=cells.value("protoOffset").number->text().trimmed();
                bool ok=false;
                const int delta=(str.isEmpty()?QString("0"):str).toInt(&ok);
                if(!ok || delta< -40 || delta>1994){preview->setText("CAN ID Offset: -40 … 1994");return;}
                QStringList list;
                for(int id:{0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x35})
                    list<<"0x"+QString::number(id+delta,16).toUpper().rightJustified(3,'0');
                preview->setText(list.join("   "));
            };
            for(auto name:{"protoOutput","protoRate"})connect(cells.value(name).choice,&QComboBox::currentIndexChanged,panel,refresh);
            connect(cells.value("protoOffset").number,&QLineEdit::textChanged,panel,refresh);
            refresh();
        }
        if(g.id=="protocolsOBD"){
            auto *enabled=cells.value("protoObd").choice;
            auto refresh=[this,form,enabled]{
                const bool on=enabled->currentData().toString()=="true";
                
                form->setRowVisible(cells.value("protoCompliance").choice,on);
                form->setRowVisible(cells.value("protoVin").number,on);
            };
            connect(enabled,&QComboBox::currentIndexChanged,panel,refresh);
            refresh();
        }
        if(g.id.startsWith("rx")){
            auto *mode=cells.value(g.id+"Mode").choice;
            auto *timeout=cells.value(g.id+"UseTimeout").choice;
            auto *idLabel=qobject_cast<QLabel*>(form->labelForField(cells.value(g.id+"Id").number));
            auto *pidLabel=qobject_cast<QLabel*>(form->labelForField(cells.value(g.id+"Pid").number));
            auto *filter=cells.value(g.id+"Filter").choice;
            auto *sample=new QLineEdit(panel);
            sample->setObjectName("sample_"+g.id);
            sample->setPlaceholderText("01 02 A0 FF");
            sample->setMaxLength(23);
            sample->setMaximumWidth(215);
            auto *verdict=new QLabel(panel);
            verdict->setObjectName("result_"+g.id);
            form->addRow(tr3("Test frame (hex)|Mensagem de teste (hex)|Testdaten (hex)"),sample);
            form->addRow(tr3("Filter result|Resultado do filtro|Filterergebnis"),verdict);
            auto preview=[this,sample,verdict,filter,id=g.id]{
                verdict->setText("—");
                const auto op=filter->currentData().toString();
                if(op!="equal" && op!="different")return;
                const auto hex=sample->text().simplified().remove(' ').toLatin1();
                const auto frame=QByteArray::fromHex(hex);
                if(hex.isEmpty() || frame.size()>8 || frame.toHex()!=hex.toLower())return;
                auto read=[this,id](QString key){
                    const auto input=cells.value(id+key).number->text().trimmed();
                    bool ok=false;
                    int n=input.toInt(&ok,input.startsWith("0x",Qt::CaseInsensitive)?16:10);
                    return ok?n:-1;
                };
                const bool bits=cells.value(id+"PositionUnit").choice->currentData().toString()=="bitOffset";
                const int pos=read(bits?"MatchBit":"MatchByte"), expected=read("Match");
                if(pos<0 || pos>(bits?63:7))return;
                const int bit=bits?pos:pos*8;
                const bool wide=cells.value(id+"Width").choice->currentIndex()==2;
                const int full=wide?65535:255;
                int mask=cells.value(id+"Mask").number->text().trimmed().isEmpty()?0:read("Mask");
                if(bit+(wide?16:8)>frame.size()*8 || expected<0 || expected>full || mask<0 || mask>full)return;
                if(!mask)mask=full;
                // Extract consecutive octets LSB-first before applying the selected byte order.
                const auto octet=[&frame](int at){
                    const int index=at/8, shift=at%8;
                    int pair=quint8(frame.at(index));
                    if(shift)pair|=int(quint8(frame.at(index+1)))<<8;
                    return (pair>>shift)&255;
                };
                int value=octet(bit);
                if(wide){
                    const auto order=cells.value(id+"Endian").choice->currentData().toString();
                    if(order.isEmpty())return;
                    const int next=octet(bit+8);
                    value=order=="Big endian"?(value<<8)|next:(next<<8)|value;
                }
                const bool match=(value&mask)==(expected&mask);
                verdict->setText(match==(op=="equal")?tr3("Accepted|Aceite|Akzeptiert"):tr3("Rejected|Rejeitada|Abgelehnt"));
            };
            connect(sample,&QLineEdit::textChanged,panel,preview);
            for(const QString &key:QStringList{"MatchByte","MatchBit","Mask","Match"})
                connect(cells.value(g.id+key).number,&QLineEdit::textChanged,panel,preview);
            for(const QString &key:QStringList{"Width","Endian","Filter","PositionUnit"})
                connect(cells.value(g.id+key).choice,&QComboBox::currentIndexChanged,panel,preview);
            auto refresh=[this,mode,timeout,filter,sample,verdict,form,idLabel,pidLabel,id=g.id]{
                const QString selected=mode->currentData().toString();
                const bool obd=selected.startsWith("OBD2");
                const bool disabled=selected=="false";
                const bool testing=!disabled && filter->currentIndex()>1;
                form->setRowVisible(sample,testing);
                form->setRowVisible(verdict,testing);
                if(idLabel)idLabel->setText(obd?tr3("ECU response ID|ID de resposta da ECU|ECU-Antwort-ID"):"CAN ID");
                if(pidLabel)pidLabel->setText(selected=="OBD2 22"?tr3("Extended PID|PID estendido|Erweiterte PID"):"PID");
                for(auto it=cells.cbegin();it!=cells.cend();++it){
                    if(!it.key().startsWith(id) || it.key().at(id.size()).isDigit())continue;
                    const QString key=it.key().mid(id.size());
                    if(key=="Mode")continue;
                    bool visible=!disabled;
                    if(key=="Pid" || key=="Interval")visible=visible && (obd || selected.isEmpty());
                    if(key=="Width" || key=="PositionUnit" || key=="MatchBit" || key=="MatchByte" || key=="Mask" || key=="Match")
                        visible=visible && filter->currentData().toString()!="false";
                    if(key=="Timeout")visible=visible && timeout->currentData().toString()!="false";
                    if(key=="MatchBit" || key=="MatchByte"){
                        const bool bits=cells.value(id+"PositionUnit").choice->currentData().toString()=="bitOffset";
                        visible=visible && (bits==(key=="MatchBit"));
                    }
                    const Cell &cell=it.value();
                    QWidget *field=cell.number?static_cast<QWidget*>(cell.number):cell.choice;
                    form->setRowVisible(field,visible);
                }
            };
            connect(mode,&QComboBox::currentIndexChanged,panel,refresh);
            connect(timeout,&QComboBox::currentIndexChanged,panel,refresh);
            connect(cells.value(g.id+"PositionUnit").choice,&QComboBox::currentIndexChanged,panel,refresh);
            connect(filter,&QComboBox::currentIndexChanged,panel,refresh);
            refresh();
        }
        if(g.id.startsWith("tx")){
            auto *count=cells.value(g.id+"Count").choice;
            auto refresh=[this,count,form,id=g.id]{
                // Unset keeps every slot accessible in projects saved before the count selector.
                const int active=count->currentData().toString().toInt();
                for(int slot=1;slot<=8;++slot){
                    const QString prefix=id+"V"+QString::number(slot);
                    for(auto it=cells.cbegin();it!=cells.cend();++it){
                        if(!it.key().startsWith(prefix))continue;
                        const Cell &cell=it.value();
                        QWidget *field=cell.number?static_cast<QWidget*>(cell.number):cell.choice;
                        form->setRowVisible(field,!active || slot<=active);
                    }
                }
            };
            connect(count,&QComboBox::currentIndexChanged,panel,refresh);
            refresh();
        }
        if(g.id=="powerTarget"){
            auto *create=new QPushButton(tr3("Create base curve|Criar curva base|Basiskurve erstellen"));
            create->setObjectName("createPowerCurve");
            form->addRow(create);
            auto *importButton=new QPushButton(tr3("Import CSV baseline|Importar curva CSV|CSV-Basiskurve importieren"));
            importButton->setObjectName("importPowerCurve");
            form->addRow(importButton);
            connect(importButton,&QPushButton::clicked,this,[this]{
                const auto path=QFileDialog::getOpenFileName(this,"Power management",{},"CSV (*.csv)");
                if(path.isEmpty())return;
                QFile file(path);
                if(!file.open(QIODevice::ReadOnly)||file.size()>16*1024*1024){
                    QMessageBox::warning(this,"CSV",tr3("Cannot read file (16 MB maximum).|Erro de leitura (máximo 16 MB).|Lesefehler (max. 16 MB)."));return;
                }
                std::vector<LogSample> data;std::string error;
                if(!decodeLogCsv(file.readAll().toStdString(),data,error)){
                    QMessageBox::warning(this,"CSV",QString::fromStdString(error)+"\n"+QString::fromLatin1(LogCsvHeader)+",driven_kph,shaft_rpm");return;
                }
                importLog(data,data.front().seconds,data.back().seconds,false);
            });
            connect(create,&QPushButton::clicked,this,[this]{
                auto *source=cells.value("powerSource").choice;
                const bool rpm=source->currentData()=="shaft";
                QDialog dialog(this);
                dialog.setWindowTitle(tr3("Linear base curve|Curva base linear|Lineare Basiskurve"));
                auto *rows=new QFormLayout(&dialog);
                auto *time=new QDoubleSpinBox;time->setRange(0.007,10000);time->setDecimals(3);time->setMinimum(0.007);
                time->setSuffix(" s");rows->addRow(tr3("Duration|Duração|Dauer"),time);
                auto *first=new QDoubleSpinBox;auto *last=new QDoubleSpinBox;
                for(auto *box:{first,last}){
                    box->setRange(0,rpm?100000:3000);box->setDecimals(rpm?0:2);
                    box->setSuffix(rpm?" RPM":" km/h");
                }
                rows->addRow(tr3("Start|Início|Start"),first);
                rows->addRow(tr3("End|Fim|Ende"),last);
                auto *warning=new QLabel(tr3("Replaces time and selected target.|Substitui o tempo e o alvo selecionado.|Ersetzt Zeit und gewählten Sollwert."));
                rows->addRow(warning);
                auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
                rows->addRow(buttons);
                connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
                connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
                if(dialog.exec()!=QDialog::Accepted)return;
                for(int i=0;i<8;i++){
                    const auto suffix=".0."+QString::number(i);
                    cells.value("powerTimeBins"+suffix).number->setText(QString::number(time->value()*i/7.,'f',3));
                    const double v=first->value()+(last->value()-first->value())*i/7.;
                    cells.value((rpm?"powerTargetRpm":"powerTargetSpeed")+suffix).number->setText(QString::number(v,'f',rpm?0:2));
                }
            });
        }
        layout->addStretch();
        scroll->setWidget(body);
        if(g.id.startsWith("rx") || g.id.startsWith("tx")){
            const auto num=g.id.mid(2);
            panel->setTitle((g.id.startsWith("rx")?tr3("CAN input value |Entrada CAN |CAN-Eingang "):tr3("CAN Output |Saída CAN |CAN-Ausgang "))+num);
        }
        if(g.id=="blip"){
            auto *air=cells.value("blipAddedair").choice;
            auto *count=cells.value("blipGearcount").choice;
            auto *target=panel->findChild<QTableWidget*>("grid_blipThrottletarget");
            auto refresh=[this,form,air,count,target]{
                int n=count->currentData().toString().toInt();
                for(int i=1;i<=10;++i)form->setRowVisible(cells.value(QString("blipGear%1ratio").arg(i)).number,i<=n);
                bool etb=air->currentData().toString()=="E-Throttle";
                form->setRowVisible(target,etb);
                int row=0;QFormLayout::ItemRole role;form->getWidgetPosition(target,&row,&role);
                if(row>0)form->setRowVisible(row-1,etb);
            };
            connect(air,&QComboBox::currentIndexChanged,panel,refresh);
            connect(count,&QComboBox::currentIndexChanged,panel,refresh);refresh();
        }
        if(buttonPage){
            const auto prefix=g.fields.first().key.chopped(11);
            auto *mode=cells.value(prefix+"Mode").choice;
            auto *keep=cells.value(prefix+"Keep").choice;
            auto *second=cells.value(prefix+"Function2").choice;
            auto refresh=[=]{
                const auto steps=mode->currentData().toString();
                bool active=steps!="false";
                settingsForm->setRowVisible(keep,active && steps!="momentaryPdm");
                functionForm->setRowVisible(second,steps.startsWith("dual"));
                functionBox->setVisible(active);
                ledBox->setVisible(active);
            };
            connect(mode,&QComboBox::currentIndexChanged,panel,refresh);refresh();
        }
        if(g.id=="gearCalculation"){
            auto *mode=cells.value("sgMode").choice;
            auto *count=cells.value("sgCount").number;
            auto refresh=[this,mode,count,panel,form]{
                int m=mode->currentIndex();
                form->setRowVisible(cells.value("sgRPM").choice,m<=1);
                form->setRowVisible(cells.value("sgReset").choice,m==2);
                for(auto key:{"sgClutch","sgRelease"})form->setRowVisible(cells.value(key).number,m==2);
                for(auto key:{"sgPattern","sgBetween"})form->setRowVisible(cells.value(key).choice,m==4);
                form->setRowVisible(count,m<4);
                int n=count->text().isEmpty()?6:count->text().toInt();
                for(int i=1;i<=10;++i)form->setRowVisible(panel->findChild<QWidget*>("row_sgKph"+QString::number(i)),m<=1 && i<=n);
            };
            connect(mode,&QComboBox::currentIndexChanged,panel,refresh);
            connect(count,&QLineEdit::textChanged,panel,refresh);refresh();
        }
        if(g.id=="gearDelay" || g.id=="gearProp"){
            auto *toggle=cells.value(g.fields.first().key).choice;
            auto *a=cells.value(g.fields.at(1).key).number;
            auto *b=cells.value(g.fields.at(2).key).number;
            auto refresh=[=]{form->setRowVisible(a,toggle->currentIndex()==1);form->setRowVisible(b,toggle->currentIndex()==1);};
            connect(toggle,&QComboBox::currentIndexChanged,panel,refresh);refresh();
        }
        if(combined){
            combined->addWidget(panel);
            delete scroll;
        }else tabs->addTab(scroll,tr3(g.title));
    }
    static bool keypadFunction(const QString &key){
        return key.startsWith("canKeypad") && (key.endsWith("Function") || key.endsWith("Function2"));
    }
    // Old drafts used display strings as identifiers. Never guess a stage or limiter.
    static QString functionName(const QString &value){
        static const QMap<QString,QString> renamed{
            {"Chassis SPORT mode","Chassis SPORT MODE"},
            {"Cruise control, enable switch","Cruise control, Enable Switch"},
            {"DCT drivelogic DOWN","DCT Drivelogic DOWN"},
            {"DCT drivelogic UP","DCT Drivelogic UP"},
            {"EGT power cut, enable","EGT Power Cut, Enable"},
            {"Electric waterpump override","Electric Waterpump Override"},
            {"Error codes, clear all codes","Error codes, Clear all codes"},
            {"FAN + Electric waterpump override input","Fan + Electric Waterpump Override"},
            {"Fan override","Fan Override"},
            {"Fuel adaptation, enable adaptation","Fuel Adaptation, Enable Adaptation"},
            {"Ignition trim table, reset","Ignition Trim Table, Reset"},
            {"Lean power cut, enable","Lean Power Cut, Enable"},
            {"Nitrous purge","Nitrous purge input"},
            {"Shiftcut enable","Shiftcut Enable"},
            {"speed limit reset","Speed limit reset"},
            {"Throttle blip enable","Throttle Blip Enable"},
            {"Throttle blip trigger","Throttle Blip Trigger"},
            {"Disable traction control","Traction control, Disable"},
            {"Transbrake bump/creep button","Transbrake bump/creep button (Auto/8HP/Liberty)"},
            {"Transbrake hold button","Transbrake hold button (Auto/8HP/Liberty)"},
            {"Transmission Converter Slip Request","Transmission Converter Slip Request (8HP)"},
            {"Transmission DOWN shift","Transmission DOWN shift (Auto/Seq/8HP/DCT/DSG/TCU/Liberty ctrl)"},
            {"Transmission DRIVE switch","Transmission DRIVE switch (8HP)"},
            {"Transmission Gear 1 lockout","Transmission Gear 1 lockout (8HP)"},
            {"Transmission MANUAL switch","Transmission MANUAL switch (8HP/Liberty)"},
            {"Transmission Neutral Switch","Transmission Neutral switch (8HP/DCT/DSG/Liberty)"},
            {"Transmission PARK switch","Transmission PARK switch (8HP)"},
            {"Transmission Reverse Switch","Transmission Reverse switch (8HP/DCT/DSG)"},
            {"Transmission UP shift","Transmission UP shift (Auto/Seq/8HP/DCT/DSG/TCU/Liberty ctrl)"},
            {"Tripmeter, use Tripmeter 2/ fuel used 2","Tripmeter, use Tripmeter 2/Fuel used 2"},
            {"Virtual fuel tank Increase","Virtual fuel tank Increaase"},
            {"Virtual fuel tank reset level","Virtual fuel tank reset level/Reset fuel used"},
            {"Water/Methanol injection, enable","Water/Methanol Injection, enable"},
            {"Wheel setup (use setup 2 when active)","Wheel setup, use setup 2 when active"}
        };
        return renamed.value(value,value);
    }
    static bool legacyFunction(const QString &value){
        return value=="Neutral switch" || value=="Launch control switch, enable stage" ||
               value=="RPM limit, enable GP limiter";
    }
    static bool valid(const Field &spec,const QJsonValue &v){
        if(spec.key.startsWith("pdmView") && spec.key.endsWith("Byte") && v.toDouble()>7 && v.toDouble()<100)return false;
        if(spec.key.endsWith("Description"))return v.isString() && v.toString().size()<=128;
        if(spec.key=="protoVin"){
            const auto vin=v.toString();
            for(auto ch:vin)if(!QString("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789").contains(ch))return false;
            return vin.size()==17;
        }
        if(keypadFunction(spec.key))
            return v.isString() && (legacyFunction(v.toString()) || spec.options.contains(functionName(v.toString())));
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
    struct Baseline {
        std::array<double,8> time{},value{};
    };
    static bool baseline(const std::vector<LogSample> &samples,double start,double end,bool rpm,Baseline &out){
        if(!std::isfinite(start)||!std::isfinite(end)||start<0||end<0)return false;
        if(start>end)std::swap(start,end);
        auto first=std::lower_bound(samples.begin(),samples.end(),start,[](const LogSample &s,double t){return s.seconds<t;});
        auto last=std::upper_bound(first,samples.end(),end,[](double t,const LogSample &s){return t<s.seconds;});
        if(last-first<2)return false;
        --last;
        auto get=[rpm](const LogSample &s){return rpm?s.shaftRpm:s.drivenKph;};
        for(auto it=first;it<=last;++it){
            if(!std::isfinite(it->seconds)||(it!=first && it->seconds<=(it-1)->seconds))return false;
            const double n=get(*it);
            if(!std::isfinite(n)||n<0||n>(rpm?100000:3000))return false;
        }
        const double duration=last->seconds-first->seconds;
        if(duration<0.007 || duration>10000)return false;
        Baseline curve;
        auto right=first+1;
        for(int i=0;i<8;i++){
            const double elapsed=duration*(i/7.);
            const double t=first->seconds+elapsed;
            while(right<last && right->seconds<t)++right;
            const auto &left=*(right-1);
            const double ratio=(t-left.seconds)/(right->seconds-left.seconds);
            curve.time[i]=std::round(elapsed*1000)/1000;
            curve.value[i]=i==0?get(*first):i==7?get(*last):get(left)+(get(*right)-get(left))*ratio;
            if(i && curve.time[i]<=curve.time[i-1])return false;
        }
        out=curve;return true;
    }
    void previewCurve(const Baseline &curve,bool rpm){
        QDialog dlg(this);
        dlg.setWindowTitle(tr3("Import baseline|Importar curva base|Basiskurve importieren"));
        auto *layout=new QVBoxLayout(&dlg);
        auto *table=new QTableWidget(8,3);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setHorizontalHeaderLabels({"s",tr3("Current|Atual|Aktuell"),rpm?"shaft_rpm":"driven_kph"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setMinimumSize(420,310);
        const QString key=rpm?"powerTargetRpm":"powerTargetSpeed";
        for(int i=0;i<8;++i){
            const auto suffix=".0."+QString::number(i);
            table->setItem(i,0,new QTableWidgetItem(QString::number(curve.time[i],'f',3)));
            table->setItem(i,1,new QTableWidgetItem(cells.value(key+suffix).number->text()));
            table->setItem(i,2,new QTableWidgetItem(QString::number(curve.value[i],'f',rpm?0:2)));
        }
        layout->addWidget(table);
        auto *note=new QLabel(tr3("Replaces the shared time axis and selected target. Check the other curve and corrections.|Substitui o eixo temporal comum e o alvo selecionado. Revê a outra curva e as correções.|Ersetzt Zeitachse und gewählten Sollwert. Andere Kurve und Korrekturen prüfen."));
        note->setWordWrap(true);layout->addWidget(note);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
        layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        if(dlg.exec()!=QDialog::Accepted)return;
        auto *source=cells.value("powerSource").choice;
        source->setCurrentIndex(source->findData(rpm?"shaft":"Driven"));
        for(int i=0;i<8;++i){
            const auto suffix=".0."+QString::number(i);
            cells.value("powerTimeBins"+suffix).number->setText(table->item(i,0)->text());
            cells.value(key+suffix).number->setText(table->item(i,2)->text());
        }
        tabs->setCurrentIndex(2);
    }
    void importLog(const std::vector<LogSample> &samples,double start,double end,bool selected){
        Baseline wheel,shaft;
        const bool hasWheel=baseline(samples,start,end,false,wheel);
        const bool hasShaft=baseline(samples,start,end,true,shaft);
        auto *source=cells.value("powerSource").choice;
        bool rpm=source->currentData()=="shaft";
        if(selected && hasWheel!=hasShaft)rpm=hasShaft;
        if(!(rpm?hasShaft:hasWheel)){
            QMessageBox::information(this,"Power management",tr3("Missing or invalid data. Use a continuous interval with the required channel.|Dados inválidos ou em falta. Seleciona um intervalo contínuo com o canal necessário.|Fehlende oder ungültige Daten. Durchgehenden Bereich mit erforderlichem Kanal wählen.")+"\n"+(selected?"driven_kph / shaft_rpm":rpm?"shaft_rpm":"driven_kph"));
            return;
        }
        if(selected && hasWheel && hasShaft){
            bool ok=false;
            const auto channel=QInputDialog::getItem(this,"Power management",tr3("Source|Origem|Quelle"),{"driven_kph","shaft_rpm"},rpm?1:0,false,&ok);
            if(!ok)return;
            rpm=channel=="shaft_rpm";
        }
        previewCurve(rpm?shaft:wheel,rpm);
    }
    static double nominalMm(double width,double profile,double rim){
        if(width<=0 || profile<=0 || rim<=0)return 0;
        return (25.4*rim+2*width*profile/100.)*3.141592653589793;
    }
    void selectPdmView(const QString &id){
        ensurePdmPage(id);
        for(int i=0;i<tabs->count();++i)
            if(tabs->widget(i)->objectName()==id){tabs->setCurrentIndex(i);return;}
    }
    void selectPage(int page){tabs->setCurrentIndex(page);}
    static QString inconsistent(const QJsonObject &values){
        if(values.value("protoOutput").toString()=="KMS CAN display"){
            const double delta=values.value("protoOffset").toDouble();
            if(delta< -40 || delta>1994)return "CAN ID Offset";
        }
        if(values.value("pdmInstalled").toString()=="twoPdm"){
            QJsonObject second;
            for(auto it=values.begin();it!=values.end();++it)
                if(it.key().startsWith("pdm2Route") || it.key().startsWith("pdm2Button"))second.insert("pdm"+it.key().mid(4),it.value());
            if(values.value("pdm2Keypad").toString()=="Grayhill 15 • CANopen")return "Grayhill 15 / PDM 2";
            const auto issue=inconsistent(second);
            if(!issue.isEmpty())return "PDM 2 / "+issue;
        }
        if(values.value("pdmKeypad").toString()=="Grayhill 15 • CANopen"){
            if(values["pdmInstalled"].toString()!="true")return "Grayhill 15 / PDM";
            if(values["pdmRate"].toString()=="500kbps")return "Grayhill 15 / CAN 1 Mbit/s";
        }
        for(int i=1;i<=15;++i){
            const auto route="pdmRoute"+QString::number(i);
            const auto source=values[route+"Source"].toString();
            if(!source.startsWith("PDM Button "))continue;
            const auto mode=values["pdmButton"+source.section(' ',2,2)+"Mode"].toString();
            const int steps=mode=="momentaryPdm"?2:mode.toInt();
            if(mode=="false" || (steps && values[route+"State"].toInt(-1)>=steps))return source;
        }
        for(const QString &kind:QStringList{"obd","rx","tx"}){
            for(int i=1;i<=(kind=="obd"?1:kind=="rx"?36:10);++i){
                const QString p=kind+QString::number(i);
                if(values[p+"Format"].toString()=="11 bit" &&
                   (values[p+"Id"].toDouble()>2047 || values[p+"Response"].toDouble()>2047))return p+" ID";
                if(values[p+"Mode"].toString()=="OBD2 01" && values[p+"Pid"].toDouble()>255)return p+" PID";
                if(kind=="rx" && values[p+"Filter"].toString()!="false" && values[p+"Mode"].toString()!="false"){
                    const bool wide=values[p+"Width"].toString()=="16 bit";
                    if(values[p+"PositionUnit"].toString()=="bitOffset"){
                        if(values[p+"MatchBit"].toDouble()>(wide?48:56))return p+"MatchBit";
                    }else if(wide && values[p+"MatchByte"].toDouble()>6)return p+"MatchByte";
                    if(!wide && (values[p+"Mask"].toDouble()>255 || values[p+"Match"].toDouble()>255))return p+"Mask / Match";
                }
                unsigned used=0;
                const int count=values[p+"Count"].toString().toInt();
                for(int j=1;j<=(kind=="tx"?8:1);++j){
                    if(kind=="tx" && count && j>count)continue;
                    const QString k=p+"V"+QString::number(j);
                    if(values[k+"Div"].toDouble(1)==0)return k+"Div";
                    const int start=values[k+"Byte"].toInt(-1);
                    const int bytes=values[k+"Type"].toString().mid(1).toInt()/8;
                    if(start<0 || !bytes)continue;
                    if(start+bytes>8)return k+"Byte";
                    const unsigned mask=((1u<<bytes)-1)<<start;
                    if(used&mask)return k+"Byte";
                    used|=mask;
                }
            }
        }
        for(const auto &key:QStringList{"launchCutCurve.0.7","launchRetardCurve.0.7"})
            if(values.contains(key) && values[key].toDouble()!=0)return key+" = 0";
        for(int i=0;i<8;++i){
            const auto suffix=".0."+QString::number(i);
            const auto lo=values.value("adderMin"+suffix),hi=values.value("adderMax"+suffix);
            if(lo.isDouble() && hi.isDouble() && lo.toDouble()>hi.toDouble())return "Minimum / Maximum";
        }
        if(values.contains("slipX") && values["slipX"]==values["slipY"])return "X / Y";
        if(values["dualPid"]=="true" && values.contains("pidLow") && values.contains("pidHigh")
           && values["pidLow"].toDouble()>=values["pidHigh"].toDouble())return "pidLow / pidHigh";
        for(const auto &key:QStringList{"slipXBins","slipYBins","limitBins","throttleLimitBins","cutBins","powerTimeBins","launchTimeBins","powerErrorBins"}){
            double previous=-1e100;
            for(int i=0;i<8;++i){
                auto v=values.value(key+".0."+QString::number(i));
                if(v.isUndefined())continue;
                if(v.toDouble()<=previous)return key;
                previous=v.toDouble();
            }
        }
        return {};
    }
    static bool validProject(const QJsonValue &controls,QString &error){
        if(controls.isUndefined())return true; // Older projects predate these editors.
        const auto reject=[&](QString key){error="Invalid project controls: "+key;return false;};
        if(!controls.isObject())return reject("controls");
        const auto data=controls.toObject();
        static const QStringList sections{"idle","boost","launch","als","shift","can","gear","wheel","traction","slip","limiter","distance","rolling","power","rx","tx","obd","pdm","protocols","dsg","dct","hp8","blip"};
        const auto pdm=data["pdm"].toObject();
        const auto bus=pdm["pdmBus"].toString("CAN 1");
        const bool dual=pdm["pdmInstalled"].toString()=="twoPdm";
        if(dual || pdm["pdmInstalled"].toString()=="true"){
            const auto rate=data["can"].toObject().value(bus=="CAN 1"?"canBaudRate":"can2BaudRate").toString();
            const auto wanted=pdm["pdmKeypad"].toString()=="Grayhill 15 • CANopen"?QString("1Mbps"):pdm["pdmRate"].toString();
            const auto other=pdm["pdm2Rate"].toString();
            if(dual && !other.isEmpty() && ((!rate.isEmpty() && rate!=other) || (!wanted.isEmpty() && wanted!=other)))return reject("PDM 2 / "+bus+" / "+other);
            if(!rate.isEmpty() && !wanted.isEmpty() && rate!=wanted)return reject("PDM / "+bus+" / "+wanted);
        }
        for(auto part=data.begin();part!=data.end();++part){
            if(!sections.contains(part.key()) || !part.value().isObject())return reject(part.key());
            const auto values=part.value().toObject();
            const auto issue=inconsistent(values);
            if(!issue.isEmpty())return reject(issue);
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
        restore({{"format","Tunuino.TnDraft.1"},{"section",section},{"values",controls.value(section).toObject()}},error);
    }
    TnDraft(QString id,QString language):section(id),lang(language=="pt"?1:language=="de"?2:0){
        setObjectName("tnDraft_"+id);
        auto *layout=new QVBoxLayout(this);
        tabs=new QTabWidget;
        if(id=="rx" || id=="tx"){
            tabs->setObjectName("canChannelPages");
            tabs->tabBar()->hide();
            tabs->setStyleSheet("QTabWidget::pane{border:0;}");
        }
        layout->addWidget(tabs,1);
        if(id=="protocols" || id=="gear"){
            auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
            auto *body=new QWidget;auto *stack=new QVBoxLayout(body);
            stack->setContentsMargins(5,2,6,6);stack->setSpacing(6);
            auto *heading=new QLabel(id=="gear"?tr3("Speed/Gear|Velocidade/Mudança|Geschwindigkeit/Gang"):tr3("CAN Protocols|Protocolos CAN|CAN-Protokolle"));
            heading->setStyleSheet("font:bold 11pt 'Segoe UI';color:white;");
            stack->addWidget(heading);
            for(const auto &g:catalog())if(g.id.startsWith(id) && g.id!="gear")addGroup(g,stack);
            if(id=="gear"){
                auto *toggle=new QPushButton(tr3("Mechanical ratios|Relações mecânicas|Mechanische Übersetzungen"));
                toggle->setCheckable(true);stack->addWidget(toggle,0,Qt::AlignLeft);
                for(const auto &g:catalog())if(g.id=="gear")addGroup(g,stack);
                auto *mechanical=stack->itemAt(stack->count()-1)->widget();
                mechanical->hide();connect(toggle,&QPushButton::toggled,mechanical,&QWidget::setVisible);
                tabs->setStyleSheet("QTabWidget::pane{border:0;background:black;}");
            }
            stack->addStretch();scroll->setWidget(body);tabs->addTab(scroll,"CAN");tabs->tabBar()->hide();
            body->setStyleSheet("QGroupBox{border:1px solid #d32b23;border-radius:6px;margin-top:8px;padding:12px 9px 5px;background:#1a1a1b;color:white;}"
                "QGroupBox::title{subcontrol-origin:margin;left:8px;padding:0 5px;background:#1a1a1b;} QLabel{background:transparent;color:white;}"
                "QComboBox,QLineEdit{background:#eee;color:#171719;min-height:18px;border:1px solid #87878b;padding:1px 4px;}"
                "QComboBox QAbstractItemView{background:#eee;color:#161616;selection-background-color:#1574ba;}");
        }else for(const auto &g:catalog())if(g.id.startsWith(id,Qt::CaseSensitive))addGroup(g);
        if(id=="wheel" || id=="dsg" || id=="dct" || id=="hp8" || id=="blip")tabs->tabBar()->hide();
        if(id=="pdm"){
            tabs->setObjectName("pdmTabs");
            tabs->tabBar()->hide();
            tabs->setStyleSheet("QTabWidget::pane{border:0;background:black;}");
            layout->setContentsMargins(0,0,0,0);
            layout->setSpacing(0);

        }
        const auto depends=[this](QString key,QString value,QStringList fields){
            auto *source=cells.value(key).choice;
            auto refresh=[=]{
                const bool on=source->currentData().toString()==value;
                for(const auto &field:fields){
                    if(auto *grid=findChild<QTableWidget*>("grid_"+field))grid->setEnabled(on);
                    else if(auto *input=cells.value(field).number)input->setEnabled(on);
                }
            };
            connect(source,&QComboBox::currentIndexChanged,this,refresh);
            refresh();
        };
        if(id=="power"){
            depends("timedLimit","true",{"launchTimeBins","launchCutCurve","launchRetardCurve"});
            depends("powerSource","Driven",{"powerTargetSpeed"});
            depends("powerSource","shaft",{"powerTargetRpm"});
            depends("adderEnabled","true",{"adderMin","adderMax","adderUp","adderDown"});
            auto *source=cells.value("powerSource").choice;
            auto refreshPower=[=]{
                const bool on=cells.value("speedPower").choice->currentData()=="true";
                tabs->setTabEnabled(3,on);tabs->setTabEnabled(4,on);
                findChild<QPushButton*>("importPowerCurve")->setEnabled(source->currentIndex()>0);
                findChild<QPushButton*>("createPowerCurve")->setEnabled(on && source->currentIndex()>0);
            };
            connect(source,&QComboBox::currentIndexChanged,this,refreshPower);
            connect(cells.value("speedPower").choice,&QComboBox::currentIndexChanged,this,refreshPower);
            refreshPower();
        }
        if(id=="limiter"){
            depends("topMode","Fixed",{"topSpeed"});
            depends("topMode","Table",{"limitBins","limitTable"});
            depends("throttleLimitEnabled","true",{"throttleLimitBins","throttleLimit"});
        }
        if(id=="traction"){
            depends("dualPid","true",{"pidLow","pidHigh","tcHighP","tcHighI","tcHighD"});
            depends("cutLimit","true",{"cutBins","cutMax"});
        }
    }
    QJsonObject snapshot(QString &error)const{
        error.clear();
        QJsonObject values;
        for(auto it=cells.cbegin();it!=cells.cend();++it){
            const auto &c=it.value();
            QJsonValue value;
            if(c.number){
                auto str=c.number->text().trimmed();
                if(str.isEmpty())continue;
                if(it.key().startsWith("canKeys") && str==c.number->property("keypadDefault").toString())continue;
                if(it.key().endsWith("Description")){values.insert(it.key(),c.number->text());continue;}
                if(it.key()=="protoVin"){
                    value=str.toUpper();
                    if(!valid(c.spec,value)){error=invalid(it.key());return {};}
                    values.insert(it.key(),value);continue;
                }
                bool ok=false;double n=c.spec.unit=="ID" && str.startsWith("0x",Qt::CaseInsensitive)
                    ?str.toUInt(&ok,16):str.replace(',','.').toDouble(&ok);
                if(!ok){error=invalid(it.key());return {};}
                // Keep the draft format in milliseconds while displaying seconds.
                if(it.key().startsWith("rx") && it.key().endsWith("Timeout"))n*=1000.;
                value=n;
            }else{
                if(c.choice->currentIndex()==c.choice->property("initialIndex").toInt() && (c.choice->currentData().toString().isEmpty() ||
                    !c.choice->property("explicitDefault").toBool()))continue;
                value=c.choice->currentData().toString();
            }
            if(!valid(c.spec,value)){error=invalid(it.key());return {};}
            values.insert(it.key(),value);
        }
        const auto issue=inconsistent(values);
        if(!issue.isEmpty()){error=invalid(issue);return {};}
        return {{"format","Tunuino.TnDraft.1"},{"section",section},{"values",values}};
    }
    bool restore(const QJsonObject &doc,QString &error){
        error.clear();
        if(doc.size()!=3||doc["format"]!="Tunuino.TnDraft.1"||doc["section"]!=section||!doc["values"].isObject()){
            error=invalid(section);return false;
        }
        const auto values=doc["values"].toObject();
        if(section=="pdm"){
            for(auto it=values.begin();it!=values.end();++it){
                const auto owner=pdmOwners.constFind(it.key());
                if(owner!=pdmOwners.cend())ensurePdmPage(owner.value());
            }
        }
        const auto issue=inconsistent(values);
        if(!issue.isEmpty()){error=invalid(issue);return false;}
        for(auto it=values.begin();it!=values.end();++it)
            if(!cells.contains(it.key())||!valid(cells.value(it.key()).spec,it.value())){error=invalid(it.key());return false;}
        for(auto it=cells.cbegin();it!=cells.cend();++it){
            auto &c=it.value();auto v=values.value(it.key());
            if(c.number){
                if(it.key()=="protoVin" || it.key().endsWith("Description")){c.number->setText(v.toString());continue;}
                if(it.key().startsWith("canKeys")){
                    c.number->setText(v.isUndefined()?c.number->property("keypadDefault").toString():
                        it.key()=="canKeysId"?"0x"+QString::number(v.toInt(),16).toUpper():QString::number(v.toInt()));
                    continue;
                }
                const bool seconds=it.key().startsWith("rx") && it.key().endsWith("Timeout");
                c.number->setText(v.isUndefined()?QString():QString::number(v.toDouble()/(seconds?1000.:1.),'f',seconds?3:c.spec.decimals));
            }
            else {
                if(keypadFunction(it.key())){
                    auto *box=c.choice;
                    const int count=c.spec.options.size();
                    if(box->count()>count)box->removeItem(count);
                    if(v.isString()){
                        v=functionName(v.toString());
                        if(legacyFunction(v.toString())){
                            box->addItem(v.toString(),v.toString());
                            if(auto *list=qobject_cast<QListView*>(box->view()))list->setRowHidden(count,true);
                        }
                    }
                }
                c.choice->setProperty("explicitDefault",!v.isUndefined());
                c.choice->setCurrentIndex(v.isUndefined()?c.choice->property("initialIndex").toInt():c.choice->findData(v.toString()));
                if(c.choice->isEditable())c.choice->setEditText(c.choice->itemText(c.choice->currentIndex()));
            }
        }
        return true;
    }
};
}
