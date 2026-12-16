#include <QSet>
#include <QTreeWidgetItemIterator>
#include <QBuffer>
#include "../src/CanTools.h"
#include <QSpinBox>
#include <QPainter>
#include <QListWidget>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include "calibration/ProjectEcuSelection.h"
#include "calibration/IoConfigurationWidget.h"
// Integration check using the real Console and its File menu.
// Offline only; settings/files are isolated in a temporary directory.
#include "MainWindow.h"
#include "ecu/SerialSession.h"
#include "tools/ToolsSuite.h"
#include "tools/ScopeWidget.h"
#include "parameters/TriggerWizard.h"
#include "dbw/DbwWidget.h"
#include "workspace/DesktopController.h"
#include "calibration/SensitivityCurve.h"
#include "tools/AutotuneWidget.h"
#include "project/MapProject.h"
#include "project/ProjectComparator.h"
#include "parameters/ParameterWidget.h"
#include "parameters/TriggerPresets.h"
#include "calibration/SensorCurveWizard.h"
#include "calibration/SensorCalibrationWidget.h"
#include <QCheckBox>
#include <QToolBar>
#include <QToolButton>
#include <QComboBox>
#include <QListView>
#include <QScrollBar>
#include <QImage>
#include <QLabel>
#include "parameters/TnDraft.h"
#include <QPushButton>
#include <QApplication>
#include <QSplitter>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QSettings>
#include <QDoubleSpinBox>
#include <QTreeWidget>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QJsonArray>
#include <QFile>
#include <QAction>
#include <QFileDialog>
#include <QTimer>
#include <QDialog>
#include <QElapsedTimer>
#include <QTest>
#include "ui/CalibrationAppearance.h"
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<"Failed "<<#x<<" line "<<__LINE__<<": "<<error.toStdString()<<std::endl;std::exit(1);}}while(false)
int main(int argc,char **argv){QApplication app(argc,argv);app.setStyle(QStyleFactory::create("Fusion"));QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);QTemporaryDir temp;app.setOrganizationName("TunuinoTest");app.setApplicationName("CompleteMap");QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,temp.path());QString error;
    if(!qEnvironmentVariable("TUNUINO_MENU_STYLE").isEmpty()){QFile css(qEnvironmentVariable("TUNUINO_MENU_STYLE"));CHECK(css.open(QIODevice::ReadOnly));app.setStyleSheet(QString::fromUtf8(css.readAll()));}
    QElapsedTimer elapsed;elapsed.start();const auto checkpoint=[&](const char *stage){std::cout<<"CompleteMapSmoke ["<<elapsed.elapsed()<<" ms] "<<stage<<std::endl;};
    checkpoint("construct main window");
    const auto checkOfflineStart=[&](MainWindow &console){
        app.processEvents();
        auto *choice=console.findChild<QComboBox*>("startEcuChoice");
        auto *tree=console.findChild<QTreeWidget*>("TuningIndex");
        auto *area=console.findChild<QMdiArea*>();
        CHECK(console.property("selectedEcu").toString().isEmpty());
        CHECK(choice && choice->isVisible() && choice->currentIndex()==0);
        CHECK(tree && tree->isVisible() && tree->currentItem()==tree->topLevelItem(0));
        CHECK(area && !area->activeSubWindow());
        for(auto *page:area->subWindowList())CHECK(page->isHidden());
    };
    {
        MainWindow first;
        first.show();
        checkOfflineStart(first);
        auto *choice=first.findChild<QComboBox*>("startEcuChoice");
        choice->setCurrentIndex(choice->findData("Proteus"));
        first.findChild<QPushButton*>("startEcuApply")->click();
        first.findChild<QPushButton*>("startPinout")->click();
        app.processEvents();
        CHECK(first.findChild<QMdiArea*>()->activeSubWindow());
        CHECK(first.close());
        CHECK(!QSettings().value("workspace/desktops").toByteArray().isEmpty());
    }
    MainWindow window;window.show();app.processEvents();
    checkOfflineStart(window);
    if(!qEnvironmentVariable("TUNUINO_LAYOUT_PREVIEW").isEmpty()){
        window.showNormal();window.resize(1100,680);app.processEvents();
        const auto startShot=window.grab();
        auto *choice=window.findChild<QComboBox*>("startEcuChoice");
        auto *apply=window.findChild<QPushButton*>("startEcuApply");
        auto *pinout=window.findChild<QPushButton*>("startPinout");
        CHECK(choice && apply && pinout);
        choice->setCurrentIndex(choice->findData("Proteus"));
        apply->click();app.processEvents();
        CHECK(pinout->isVisible());
        pinout->click();app.processEvents();
        auto *pins=window.findChild<QMdiArea*>()->activeSubWindow();
        CHECK(pins && pins->windowTitle()=="Proteus Pinout");
        pins->resize(1000,660);
        app.processEvents();
        const auto pinsShot=pins->grab();
        QPixmap comparison(qMax(startShot.width(),pinsShot.width()),startShot.height()+pinsShot.height());
        comparison.fill(Qt::black);
        {QPainter draw(&comparison);draw.drawPixmap(0,0,startShot);draw.drawPixmap(0,startShot.height(),pinsShot);}
        CHECK(comparison.save(qEnvironmentVariable("TUNUINO_LAYOUT_PREVIEW")));
        auto *tree=window.findChild<QTreeWidget*>("TuningIndex");
        for(QTreeWidgetItemIterator it(tree);*it;++it){
            QStringList path;
            for(auto *node=*it;node;node=node->parent())path.prepend(node->text(0));
            std::cout<<"CONSOLE_MENU "<<((*it)->isDisabled()?"-":"+")<<path.join(" > ").toUtf8().constData()<<std::endl;
        }
        auto *busRoot=tree->topLevelItem(9);
        tree->itemClicked(busRoot->child(1),0);app.processEvents();
        auto *modules=window.findChild<QWidget*>("tnDraft_pdm");CHECK(modules);
        auto *keyboard=modules->findChild<QComboBox*>("f4_moduleKeypad");CHECK(keyboard);
        keyboard->setCurrentIndex(2);
        modules->findChild<QComboBox*>("f4_canKeypad1Type")->setCurrentIndex(6);
        tree->itemClicked(busRoot->child(7)->child(0),0);
        modules->findChild<QComboBox*>("f4_canKeypad1Button1Mode")->setCurrentIndex(9);
        app.processEvents();
        {
            auto *area=window.findChild<QMdiArea*>();
            auto *active=area->activeSubWindow();CHECK(active);
            window.resize(1440,1000);app.processEvents();
            QByteArray png;QBuffer output(&png);output.open(QIODevice::WriteOnly);
            if(modules->grab().save(&output,"PNG"))
                for(int i=0;i<png.size();i+=3000)std::cout<<"BUTTON_PREVIEW "<<png.mid(i,3000).toBase64().constData()<<std::endl;
            window.resize(1100,680);app.processEvents();
        }
        tree->itemClicked(tree->topLevelItem(9)->child(2),0);app.processEvents();
        auto *protocols=window.findChild<QWidget*>("tnDraft_protocols");CHECK(protocols);
        auto *kms=protocols->findChild<QComboBox*>("f4_protoOutput");CHECK(kms);
        CHECK(protocols->layout()->count()==1);
        app.processEvents();
        QByteArray shot;QBuffer out(&shot);out.open(QIODevice::WriteOnly);
        if(protocols->grab().scaledToWidth(820,Qt::SmoothTransformation).save(&out,"PNG"))
            for(int i=0;i<shot.size();i+=3000)std::cout<<"PROTOCOLS_PREVIEW "<<shot.mid(i,3000).toBase64().constData()<<std::endl;
        tree->itemClicked(tree->topLevelItem(9)->child(4)->child(0),0);
        app.processEvents();
        auto *panel=window.findChild<QTabWidget*>("offlineCanTools");
            if(qEnvironmentVariableIsSet("GITHUB_ACTIONS")){
                QByteArray preview;QBuffer buffer(&preview);buffer.open(QIODevice::WriteOnly);
                if(panel->grab().scaledToWidth(820,Qt::SmoothTransformation).save(&buffer,"PNG"))
                    for(int offset=0;offset<preview.size();offset+=3000)
                        std::cout<<"CAN_PREVIEW "<<preview.mid(offset,3000).toBase64().constData()<<std::endl;
            }
        std::_Exit(0);
    }
    auto *project=dynamic_cast<tunuino::MapProject*>(window.findChild<QObject*>("mapProject"));CHECK(project);
    auto *ecuSelection=dynamic_cast<tunuino::ProjectEcuSelection*>(window.findChild<QWidget*>("projectEcuSelection"));CHECK(ecuSelection&&ecuSelection->selected().isEmpty());
    auto *targetSession=window.findChild<tunuino::SerialSession*>();CHECK(targetSession&&!targetSession->targetAllowed());
    CHECK(!targetSession->open("locked-ecu")&&!targetSession->exchange("TUNUINO:W"));
    CHECK(project->capture(error).isEmpty());
    auto *initialTree=window.findChild<QTreeWidget*>("MainNavigation");CHECK(initialTree&&initialTree->topLevelItem(1)->isDisabled());
    for(auto *w:window.findChild<QMdiArea*>()->subWindowList())CHECK(!w->isEnabled()&&w->isHidden());
    const auto selectionPreview=qEnvironmentVariable("TUNUINO_IO_PREVIEW");if(!selectionPreview.isEmpty())CHECK(window.grab().save(selectionPreview+"-select-first.png"));
    auto *boardChoice=ecuSelection->findChild<QComboBox*>("projectEcuChoice");CHECK(boardChoice);
    auto *cornerLogo=qobject_cast<QLabel*>(window.menuBar()->cornerWidget(Qt::TopRightCorner));
    CHECK(cornerLogo && !cornerLogo->pixmap().isNull());
    CHECK(!ecuSelection->isVisible() && !boardChoice->isVisible());
    auto *applyTarget=ecuSelection->findChild<QPushButton*>("projectEcuApply");
    CHECK(applyTarget && !applyTarget->isVisible() && !applyTarget->isEnabled());
    auto *startChoice=window.findChild<QComboBox*>("startEcuChoice");
    auto *startApply=window.findChild<QPushButton*>("startEcuApply");
    auto *startPins=window.findChild<QPushButton*>("startPinout");
    CHECK(startChoice && startApply && startPins && startChoice->isVisible() && startApply->isVisible());
    startChoice->setCurrentIndex(startChoice->findData("Proteus"));
    CHECK(boardChoice->currentData()=="Proteus" && startApply->isEnabled());
    CHECK(ecuSelection->selected().isEmpty() && applyTarget->isEnabled());
    startApply->click();app.processEvents();
    CHECK(startChoice->isVisible() && startPins->isVisible());
    CHECK(!window.findChild<QMdiArea*>()->activeSubWindow() || window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()!="Proteus Pinout");
    CHECK(!applyTarget->isEnabled());
    auto *quickAccess=window.findChild<QWidget*>("quickSetup");
    auto *quickMode=window.findChild<QPushButton*>("quickMode");
    auto *fullMode=window.findChild<QPushButton*>("fullMode");
    auto *quickSearch=window.findChild<QLineEdit*>("navigationSearch");
    CHECK(quickAccess && quickMode && fullMode && quickSearch);
    auto *indexTree=window.findChild<QTreeWidget*>("TuningIndex");
    auto *indexTab=window.findChild<QPushButton*>("tuneMode");
    CHECK(indexTree && indexTab && indexTab->isChecked() && !indexTree->isHidden());
    CHECK(indexTree->topLevelItemCount()==15);
    {
        auto *config=indexTree->topLevelItem(1);
        CHECK(config->isExpanded());
        for(int i=0;i<config->childCount();++i)
            CHECK(config->child(i)->text(0)!="Proteus Pinout" && config->child(i)->data(0,Qt::UserRole).toString()!="io.configuration");
        const int n=config->childCount();
        CHECK(n>=3 && config->child(n-3)->text(0)=="Manual firmware update");
        CHECK(config->child(n-1)->text(0)=="Tunuino update");
        CHECK(config->child(n-2)->text(0)=="Tunuino settings" && !config->child(n-2)->isDisabled());
        bool inspected=false;
        QTimer::singleShot(0,&window,[&]{
            auto *dialog=window.findChild<QDialog*>("consolePreferences");
            CHECK(dialog);
            for(const auto &key:QStringList{"language","interval","text","pressure","temperature"}){
                auto *box=dialog->findChild<QComboBox*>("preference_"+key);
                CHECK(box && box->count()>=2);
            }
            CHECK(dialog->findChild<QComboBox*>("consoleUpdateChannel")->count()==2);
            inspected=true;
            dialog->reject();
        });
        indexTree->itemClicked(config->child(n-2),0);
        CHECK(inspected && ecuSelection->proteus());
    }
    CHECK(indexTree->topLevelItem(0)->text(0)=="Start");
    CHECK(indexTree->topLevelItem(3)->text(0)=="Fuel");
    CHECK(indexTree->topLevelItem(3)->child(0)->data(0,Qt::UserRole).toString()=="page/0");
    CHECK(indexTree->topLevelItem(7)->childCount()==5);
    CHECK(indexTree->topLevelItem(8)->childCount()==7);
    CHECK(indexTree->topLevelItem(9)->childCount()==7 && !indexTree->topLevelItem(9)->isDisabled());
    CHECK(!indexTree->topLevelItem(9)->child(0)->isDisabled());
    CHECK(!indexTree->topLevelItem(9)->child(1)->isDisabled());
    {
        const auto previous=project->capture(error);
        {
            auto *can=indexTree->topLevelItem(9);
            indexTree->itemClicked(can->child(2),0);app.processEvents();
            auto *protocols=dynamic_cast<tunuino::TnDraft*>(window.findChild<QWidget*>("tnDraft_protocols"));
            CHECK(protocols && protocols->isVisible());
            CHECK(protocols->layout()->count()==1);
            const auto emptyProtocols=protocols->snapshot(error);
            auto *drive=protocols->findChild<QComboBox*>("f4_protoDrive");CHECK(drive);
            const QStringList driveNames{"BMW DCT (GEN1/GEN2)(500kbit)","CANTCU V1.1 TCU control(base id 0x450)","Dodge 8HP TCU control (500kbit)","External TCU control V1","External TCU control V2","Turbolamik ZF 6HP/8HP TCU control (base id 0x450)","VAG Automatic pre 2012 (DQ250/DQ500/ZF 5HP) TCU control, (500kbit)","VW Haldex GEN1 TCU control, (500kbit)","BETA: Mercedes 722.6 / NAG1 (EGS52) (use only if instructed)"};
            CHECK(drive->count()==10);
            for(int i=1;i<10;++i)CHECK(drive->itemText(i)==driveNames.at(i-1));
            for(int i:{4,5}){
                drive->setCurrentIndex(i);
                const auto external=protocols->snapshot(error);
                CHECK(!external.isEmpty() && protocols->restore(emptyProtocols,error));
                CHECK(protocols->restore(external,error) && drive->currentIndex()==i);
            }
            CHECK(protocols->restore(emptyProtocols,error));
            auto *sport=indexTree->topLevelItem(7);
            for(auto name:QStringList{"DSG","Dodge 8HP","DCT"}){
                int pos=drive->findText(name=="DSG"?"VAG Automatic":name=="DCT"?"BMW DCT":name,Qt::MatchStartsWith);
                CHECK(pos>0);drive->setCurrentIndex(pos);
                auto *box=indexTree->topLevelItem(7);
                CHECK(box->text(0)==name && indexTree->topLevelItem(8)==sport && box->childCount()==2);
                for(int i=0;i<2;++i){
                    CHECK(box->child(i)->text(0)==name+(i?" Control":" Settings"));
                    indexTree->itemClicked(box->child(i),0);app.processEvents();
                    auto *editor=window.findChild<QWidget*>("tnDraft_"+box->child(i)->data(0,Qt::UserRole+9).toString());
                    CHECK(editor && editor->findChild<QTabWidget*>()->currentIndex()==i);
                }
                if(name=="DSG"){
                    CHECK(sport->child(4)->text(0)=="Throttle Blip");
                    indexTree->itemClicked(sport->child(4),0);app.processEvents();
                    CHECK(window.findChild<QWidget*>("tnDraft_blip"));
                }
                indexTree->itemClicked(can->child(2),0);app.processEvents();
            }
            const auto dctDoc=protocols->snapshot(error);
            CHECK(protocols->restore(emptyProtocols,error) && indexTree->topLevelItem(7)==sport);
            CHECK(protocols->restore(dctDoc,error) && indexTree->topLevelItem(7)->text(0)=="DCT");
            CHECK(protocols->restore(emptyProtocols,error) && sport->childCount()==5);
            auto *kms=protocols->findChild<QComboBox*>("f4_protoOutput");
            auto *offset=protocols->findChild<QLineEdit*>("f4_protoOffset");
            auto *preview=protocols->findChild<QLabel*>("kmsPreview");
            CHECK(kms && offset && preview && kms->count()==4);
            kms->setCurrentIndex(kms->findData("KMS CAN display"));
            CHECK(preview->text()=="0x028   0x029   0x02A   0x02B   0x02C   0x02D   0x035");
            offset->setText("2");
            CHECK(preview->text()=="0x02A   0x02B   0x02C   0x02D   0x02E   0x02F   0x037");
            offset->setText("-41");CHECK(protocols->snapshot(error).isEmpty());
            offset->setText("1995");CHECK(protocols->snapshot(error).isEmpty());
            offset->setText("-1");
            auto *vin=protocols->findChild<QLineEdit*>("f4_protoVin");
            protocols->findChild<QComboBox*>("f4_protoObd")->setCurrentIndex(1);
            vin->setText("bad");CHECK(protocols->snapshot(error).isEmpty());
            vin->setText("ABCDEFGHIJKLMNOP1");
            const auto configDoc=protocols->snapshot(error);
            CHECK(!configDoc.isEmpty() && protocols->restore(emptyProtocols,error));
            CHECK(protocols->restore(configDoc,error) && offset->text()=="-1" && vin->text()=="ABCDEFGHIJKLMNOP1");
            CHECK(protocols->restore(emptyProtocols,error));
            auto *tools=can->child(4);
            CHECK(tools->childCount()==5 && !tools->child(0)->isDisabled());
            indexTree->itemClicked(tools->child(0),0);app.processEvents();
            auto *panel=window.findChild<QTabWidget*>("offlineCanTools");
            CHECK(panel && panel->isVisible() && panel->currentIndex()==0);
            auto *analyzer=dynamic_cast<tunuino::CanTools*>(panel);
            auto *frames=panel->findChild<QTableWidget*>("canFrames");
            auto *mode=panel->findChild<QComboBox*>("canCaptureMode");
            CHECK(analyzer && frames && frames->columnCount()==15 && mode && mode->count()==5 && mode->currentIndex()==0);

            CHECK(analyzer->importFrames("(12.345) can0 123#01FF\n(12.445) can0 123#AABB\nTX can1 18FF0001#42"));
            CHECK(frames->rowCount()==2 && frames->item(0,3)->text()=="2");
            CHECK(frames->item(0,6)->text()=="AA" && frames->item(0,14)->text()=="0.1000");
            CHECK(frames->item(1,1)->text()=="Out" && frames->item(1,0)->text()=="CAN 2");
            CHECK(!analyzer->importFrames("can0 324#FF\ncan0 800#01") && frames->rowCount()==2);
            const auto pathCan=temp.filePath("capture.skv");
            CHECK(analyzer->saveFrames(pathCan));
            QFile savedCan(pathCan);CHECK(savedCan.open(QIODevice::ReadOnly));
            auto contents=savedCan.readAll();
            CHECK(contents.count('\n')==4 && contents.contains("01;FF") && contents.contains("AA;BB"));
            panel->findChild<QComboBox*>("canByteDisplay")->setCurrentIndex(1);
            panel->findChild<QComboBox*>("canIdDisplay")->setCurrentIndex(1);
            CHECK(frames->item(0,2)->text()=="291" && frames->item(0,6)->text()=="170");
            frames->selectRow(0);
            panel->findChild<QAction*>("canFilterSelected")->trigger();
            CHECK(frames->rowCount()==1);
            panel->findChild<QPushButton*>("canClearFilter")->click();
            CHECK(frames->rowCount()==2);
            CHECK(mode->itemText(4)=="Enabled, BSD/LIN");
            mode->setCurrentIndex(4);
            CHECK(frames->rowCount()==0 && !analyzer->importFrames("can0 101#AA"));
            CHECK(!panel->findChild<QPushButton*>("canReset")->isEnabled());
            CHECK(!panel->findChild<QPushButton*>("canSave")->isEnabled());
            CHECK(panel->findChild<QLabel*>("canModeStatus")->text().contains("BSD/LIN"));
            CHECK(!analyzer->saveFrames(temp.filePath("bsd.skv")));
            mode->setCurrentIndex(3);
            CHECK(frames->rowCount()==2 && panel->findChild<QPushButton*>("canSave")->isEnabled());
            panel->findChild<QPushButton*>("canReset")->click();
            mode->setCurrentIndex(2);
            CHECK(analyzer->importFrames("can0 123#FF\nTX can0 222#AB") && frames->rowCount()==1 && frames->item(0,1)->text()=="Out");
            indexTree->itemClicked(tools->child(1),0);app.processEvents();
            CHECK(panel->currentIndex()==1);
            for(int i=1;i<=4;++i){
                CHECK(tools->child(i)->text(0)==QString("CAN Test Output %1").arg(i));
                indexTree->itemClicked(tools->child(i),0);app.processEvents();
                CHECK(panel->currentIndex()==i);
                auto *page=panel->currentWidget();
                auto *testId=page->findChild<QLineEdit*>("canTestId");
                auto *byte=page->findChild<QLineEdit*>("canD7");
                CHECK(testId && testId->text()=="0x1" && byte && byte->text()=="0x0");
                CHECK(page->findChild<QComboBox*>("canRate")->count()==8);
                CHECK(!page->findChild<QPushButton*>("canSend")->isEnabled());
                testId->setText("2048");CHECK(testId->property("invalid").toBool());
                page->findChild<QComboBox*>("canIdType")->setCurrentIndex(1);
                CHECK(testId->text()=="0x800" && !testId->property("invalid").toBool());
                byte->setText("256");CHECK(byte->property("invalid").toBool());
                byte->setText(QString::number(10+i));byte->editingFinished();
                page->findChild<QSpinBox*>("canLength")->setValue(7);CHECK(!byte->isEnabled());
            }
            CHECK(panel->widget(1)->findChild<QLineEdit*>("canD7")->text()=="0xB");
            CHECK(can->child(5)->childCount()==36 && can->child(6)->childCount()==10);
            CHECK(indexTree->topLevelItemCount()==15);
            indexTree->itemClicked(can->child(1),0);app.processEvents();
            auto *editor=dynamic_cast<tunuino::TnDraft*>(window.findChild<QWidget*>("tnDraft_pdm"));
            CHECK(editor);
            auto *tabs=editor->findChild<QTabWidget*>("pdmTabs");
            CHECK(tabs && tabs->currentIndex()==0);
            CHECK(tabs->currentWidget()->findChildren<QGroupBox*>().size()==3);
            CHECK(tabs->tabBar()->isHidden() && editor->findChild<QLabel*>("modulesHeading")->isVisible());
            for(auto *button:editor->findChildren<QPushButton*>())CHECK(!button->isVisible());
            auto *keypads=editor->findChild<QComboBox*>("f4_moduleKeypad");
            auto *etb=editor->findChild<QComboBox*>("f4_legacyE-Throttle");
            CHECK(keypads && etb && keypads->count()==3 && etb->count()==3);
            const auto empty=editor->snapshot(error);
            keypads->setCurrentIndex(2);etb->setCurrentIndex(2);
            const auto accessoryDoc=editor->snapshot(error);
            CHECK(accessoryDoc["values"].toObject()["moduleKeypad"].toString()=="twoKeypads");
            keypads->setCurrentIndex(0);etb->setCurrentIndex(0);
            CHECK(editor->restore(accessoryDoc,error) && keypads->currentIndex()==2 && etb->currentIndex()==2);
            CHECK(editor->restore(empty,error) && editor->snapshot(error)==empty);
            CHECK(editor->findChild<QComboBox*>("f4_moduleExpansion4")->count()==2);
            CHECK(editor->findChild<QComboBox*>("f4_pdmBus")->currentText()=="CAN 1");
            auto *installed=editor->findChild<QComboBox*>("f4_pdmInstalled");
            CHECK(installed && installed->currentData().toString()=="false");
            installed->setCurrentIndex(installed->findData("true"));
            auto *pdm=indexTree->topLevelItem(10);
            CHECK(pdm && pdm->text(0)=="PDM 1" && pdm->childCount()==6);
            const auto withPdm=editor->snapshot(error);
            CHECK(!withPdm.isEmpty());
            indexTree->itemClicked(pdm->child(1),0);app.processEvents();
            CHECK(tabs->currentIndex()==1 && tabs->tabBar()->isHidden());
            CHECK(pdm->child(2)->childCount()==4 && pdm->child(3)->childCount()==7);
            CHECK(pdm->child(4)->childCount()==4);
            CHECK(pdm->child(4)->child(0)->childCount()==10 && pdm->child(4)->child(1)->childCount()==12);
            CHECK(pdm->child(4)->child(2)->childCount()==6 && pdm->child(4)->child(3)->childCount()==6);
            auto *sleep=editor->findChild<QLineEdit*>("f4_pdmSleep");
            auto *low=editor->findChild<QComboBox*>("f4_pdmLowPower");
            CHECK(sleep && low && sleep->isHidden());
            auto *preset=editor->findChild<QComboBox*>("f4_pdmSleepPreset");
            low->setCurrentIndex(1);CHECK(preset && !preset->isHidden() && sleep->isHidden());
            preset->setCurrentIndex(4);CHECK(!sleep->isHidden());low->setCurrentIndex(0);
            CHECK(sleep->isHidden());preset->setCurrentIndex(0);
            CHECK(!editor->findChild<QComboBox*>("f4_pdmView1Internal1Logic"));
            editor->selectPdmView("pdmView1Internal1");
            auto saved=withPdm;
            auto config=saved.value("values").toObject();
            config.insert("pdmView2Rx12Mode2","Inverted Momentary");
            saved.insert("values",config);
            CHECK(editor->restore(saved,error));
            auto *logic=editor->findChild<QComboBox*>("f4_pdmView1Internal1Logic");
            auto *rxMode=editor->findChild<QComboBox*>("f4_pdmView2Rx12Mode2");
            auto *rxAction=editor->findChild<QComboBox*>("f4_pdmView2Rx12Function2");
            CHECK(logic && logic->count()==17 && rxMode && rxMode->count()==4 && rxMode->currentIndex()==1);
            CHECK(rxAction && rxAction->findData("PDM Counter 6 Reset")>=0);
            logic->setCurrentIndex(16);rxMode->setCurrentIndex(3);
            auto state=editor->snapshot(error);
            CHECK(!state.isEmpty() && editor->restore(withPdm,error) && editor->restore(state,error));
            CHECK(logic->currentIndex()==16 && rxMode->currentIndex()==3);
            CHECK(editor->restore(withPdm,error));
            auto *input=pdm->child(3)->child(6);
            indexTree->itemClicked(input,0);app.processEvents();
            CHECK(tabs->currentWidget()->objectName()=="pdmView1Input7");
            auto *latch=editor->findChild<QComboBox*>("f4_pdmView1Input7Latch");
            auto *third=editor->findChild<QComboBox*>("f4_pdmView1Input7Function3");
            CHECK(latch && third && third->isHidden());
            latch->setCurrentIndex(6);CHECK(!third->isHidden());latch->setCurrentIndex(0);
            auto *nested=pdm->child(4)->child(3)->child(5);
            indexTree->setCurrentItem(nested);
            indexTree->itemClicked(nested,0);
            CHECK(tabs->currentWidget()->objectName()=="pdmView1Bits6");
            installed->setCurrentIndex(0);
            CHECK(indexTree->topLevelItemCount()==15 && tabs->currentIndex()==0);
            editor->loadProject(QJsonObject{{"pdm",withPdm.value("values")}});
            CHECK(indexTree->topLevelItemCount()==16);
            editor->loadProject(QJsonObject{});
            CHECK(indexTree->topLevelItemCount()==15);
            CHECK(installed->count()==3);
            for(int n=0;n<=2;++n)for(int k=0;k<=2;++k){
                installed->setCurrentIndex(n);keypads->setCurrentIndex(k);
                CHECK(indexTree->topLevelItemCount()==15+n);
                CHECK(indexTree->topLevelItem(10+n)->text(0)=="Advanced");
                for(int i=1;i<=n;++i)CHECK(indexTree->topLevelItem(9+i)->text(0)==QString("PDM %1").arg(i));
                CHECK(can->childCount()==7+k+(k?1:0));
                if(k)CHECK(can->child(7+k)->text(0)=="Keypad Setup");
                for(int i=1;i<=k;++i)CHECK(can->child(6+i)->text(0)==QString("Keypad %1 settings").arg(i));
            }
            for(int i=1;i<=2;++i){
                auto *device=indexTree->topLevelItem(9+i);
                QList<QTreeWidgetItem*> pending{device};
                QSet<QString> pages;
                while(!pending.isEmpty()){
                    auto *item=pending.takeFirst();
                    for(int j=0;j<item->childCount();++j)pending.append(item->child(j));
                    if(item->childCount())continue;
                    indexTree->itemClicked(item,0);
                    const auto id=tabs->currentWidget()->objectName();
                    CHECK(id.startsWith(QString("pdmView%1").arg(i)) && id==item->data(0,Qt::UserRole+12).toString());
                    pages.insert(id);
                }
                CHECK(pages.size()==48);
            }
            auto *name1=editor->findChild<QLineEdit*>("f4_pdmView1Functions20Description");
            auto *name2=editor->findChild<QLineEdit*>("f4_pdmView2Functions20Description");
            CHECK(name1 && name2);
            name1->setText("First");name2->setText("Second");
            auto pdmCopy=editor->snapshot(error);
            CHECK(!pdmCopy.isEmpty());
            name1->clear();name2->clear();
            CHECK(editor->restore(pdmCopy,error) && name1->text()=="First" && name2->text()=="Second");
            indexTree->itemClicked(indexTree->topLevelItem(11)->child(1),0);
            CHECK(tabs->currentIndex()==5);
            auto *supply=editor->findChild<QComboBox*>("f4_pdm2Supply");
            CHECK(supply);supply->setCurrentIndex(1);
            for(int i=7;i<=9;++i){
                indexTree->itemClicked(can->child(i),0);
                CHECK(tabs->currentIndex()==i+2);
            }
            auto *setupPage=tabs->currentWidget();
            CHECK(setupPage->findChildren<QGroupBox*>().size()==3);
            auto *targetId=setupPage->findChild<QComboBox*>("f4_canKeysTarget");
            auto *setId=setupPage->findChild<QComboBox*>("f4_canKeysSet");
            auto *idField=setupPage->findChild<QLineEdit*>("f4_canKeysId");
            auto *brightness=setupPage->findChild<QLineEdit*>("f4_canKeysBrightness");
            auto *encoder=setupPage->findChild<QLineEdit*>("f4_canKeysEncoder");
            CHECK(targetId && setId && idField && brightness && encoder);
            auto *keyModel=setupPage->findChild<QComboBox*>("f4_canKeysModel");
            auto *keyShow=setupPage->findChild<QComboBox*>("f4_canKeysShow");
            auto *keyColor=setupPage->findChild<QComboBox*>("f4_canKeysColor");
            CHECK(keyModel && keyShow && keyColor);
            CHECK(keyModel->itemText(1)=="Racepad (don't write to other keypads!)");
            CHECK(keyShow->itemText(0)=="Off" && keyShow->itemText(1)=="Led show" && keyColor->itemText(0)=="Off");
            keyModel->setCurrentIndex(1);
            keyShow->setCurrentIndex(1);
            CHECK(targetId->currentText()=="Keypad 1 (0x21)" && setId->itemText(1)=="Keypad 2 (0x22)");
            CHECK(idField->text()=="0x15" && brightness->text()=="63" && encoder->text()=="0");
            CHECK(setupPage->findChildren<QPushButton*>().size()==2);
            for(auto *write:setupPage->findChildren<QPushButton*>())CHECK(!write->isEnabled());
            brightness->setText("64");CHECK(editor->snapshot(error).isEmpty());brightness->setText("42");
            encoder->setText("256");CHECK(editor->snapshot(error).isEmpty());encoder->setText("255");
            targetId->setCurrentIndex(1);idField->setText("0x2A");
            auto *type=editor->findChild<QComboBox*>("f4_canKeypad2Type");
            auto *padOne=editor->findChild<QComboBox*>("f4_canKeypad1Type");
            CHECK(type && padOne && type->count()==8 && padOne->count()==8);
            for(int pad=0;pad<2;++pad){
                auto *selector=pad?type:padOne;
                auto *node=can->child(7+pad);
                const int counts[]={0,4,6,8,12,15,16,17};
                for(int i=0;i<8;++i){
                    selector->setCurrentIndex(i);
                    CHECK(node->childCount()==counts[i]);
                }
                CHECK(node->child(14)->text(0)=="Button 15" && node->child(16)->text(0)=="Encoder 2");
                selector->setCurrentIndex(6);
                CHECK(node->child(12)->text(0)=="Encoder 1");
                indexTree->itemClicked(node->child(15),0);app.processEvents();
                CHECK(tabs->currentIndex()==30+pad*19);
                CHECK(tabs->currentWidget()->findChild<QComboBox*>(QString("f4_canKeypad%1Encoder4Pattern").arg(pad+1))->count()==3);
                indexTree->itemClicked(node->child(0),0);app.processEvents();
                auto *steps=tabs->currentWidget()->findChild<QComboBox*>(QString("f4_canKeypad%1Button1Mode").arg(pad+1));
                CHECK(steps && steps->count()==10);
                const QString base=QString("f4_canKeypad%1Button1").arg(pad+1);
                auto *firstFn=editor->findChild<QComboBox*>(base+"Function");
                auto *secondFn=editor->findChild<QComboBox*>(base+"Function2");
                auto *keepState=editor->findChild<QComboBox*>(base+"Keep");
                auto *color2=editor->findChild<QComboBox*>(base+"Led2");
                CHECK(firstFn && secondFn && keepState && color2 && firstFn->isEditable());
                CHECK(!firstFn->isVisibleTo(tabs->currentWidget()));
                steps->setCurrentIndex(1);
                CHECK(firstFn->isVisibleTo(tabs->currentWidget()) && !secondFn->isVisibleTo(tabs->currentWidget()));
                CHECK(keepState->isHidden() && color2->count()==8);
                steps->setCurrentIndex(8+pad);
                CHECK(!keepState->isHidden() && secondFn->isVisibleTo(tabs->currentWidget()));
                for(auto *fn:{firstFn,secondFn}){
                    CHECK(fn->count()==167);
                    CHECK(fn->itemData(0).toString()=="No direct function");
                    CHECK(fn->itemData(24).toString()=="Counter 1 down");
                    CHECK(fn->itemData(82).toString()=="Launch control switch, enable stage 3");
                    CHECK(fn->itemData(102).toString()=="RPM limit, enable GP limiter 3");
                    CHECK(fn->itemData(166).toString()=="WIFI, enable");
                    for(int i=0;i<fn->count();++i)CHECK(fn->findData(fn->itemData(i))==i);
                }
                firstFn->setCurrentIndex(firstFn->findData("Fan Override"));
                secondFn->setCurrentIndex(secondFn->findData("Timer 6 stop/reset"));
                color2->setCurrentIndex(color2->findData("Cyan"));
                steps->setCurrentIndex(0);
                CHECK(!color2->isVisibleTo(tabs->currentWidget()));
                steps->setCurrentIndex(8+pad);
                auto *desc=tabs->currentWidget()->findChild<QLineEdit*>(QString("f4_canKeypad%1Button1Description").arg(pad+1));
                CHECK(desc);desc->setText(QString("Test %1").arg(pad));
                indexTree->itemClicked(node,0);app.processEvents();
                CHECK(tabs->currentIndex()==9+pad);
            }
            padOne->setCurrentIndex(0);type->setCurrentIndex(2);
            const auto both=editor->snapshot(error);
            CHECK(!both.isEmpty() && editor->restore(empty,error));
            CHECK(indexTree->topLevelItemCount()==15 && can->childCount()==7);
            auto oldButtons=both.value("values").toObject();
            oldButtons.insert("canKeypad1Button1Function","Fan override");
            oldButtons.insert("canKeypad2Button1Function2","RPM limit, enable GP limiter");
            editor->loadProject(QJsonObject{{"pdm",oldButtons}});
            const auto migrated=editor->snapshot(error).value("values").toObject();
            CHECK(migrated.value("canKeypad1Button1Function").toString()=="Fan Override");
            CHECK(migrated.value("canKeypad2Button1Function2").toString()=="RPM limit, enable GP limiter");
            editor->loadProject(QJsonObject{{"pdm",both.value("values")}});
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad2Button1Function2")->count()==167);
            CHECK(indexTree->topLevelItemCount()==17 && can->childCount()==10);
            CHECK(supply->currentIndex()==1 && type->currentIndex()==2);
            CHECK(can->child(7)->childCount()==0 && can->child(8)->childCount()==6);
            CHECK(editor->findChild<QLineEdit*>("f4_canKeypad2Button1Description")->text()=="Test 1");
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad1Button1Mode")->currentIndex()==8);
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad2Button1Mode")->currentIndex()==9);
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad1Button1Function")->currentData().toString()=="Fan Override");
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad2Button1Function2")->currentData().toString()=="Timer 6 stop/reset");
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad2Button1Led2")->currentData().toString()=="Cyan");
            CHECK(keyModel->currentData().toString()=="Racepad PKP-3500-SI-MT");
            CHECK(keyShow->currentData().toString()=="LED show");
            CHECK(targetId->currentIndex()==1 && setId->currentIndex()==0 && idField->text()=="0x2A");
            CHECK(brightness->text()=="42" && encoder->text()=="255");
            CHECK(editor->findChild<QComboBox*>("f4_pdmSupply")->currentIndex()==0);
            CHECK(editor->findChild<QComboBox*>("f4_canKeypad1Type")->currentIndex()==0);
            CHECK(editor->restore(empty,error));
            QJsonObject settings{{"pdmInstalled","true"},{"pdmBus","CAN 2"},{"pdmRate","1Mbps"},
                {"pdmKeypad","Grayhill 15 • CANopen"},{"pdmButton15Mode","3"},
                {"pdmRoute1Source","PDM Button 15 State"},{"pdmRoute1State",2}};
            QJsonObject projectData{{"pdm",settings},{"can",QJsonObject{{"can2BaudRate","500kbps"}}}};
            CHECK(!tunuino::TnDraft::validProject(projectData,error));
            projectData["can"]=QJsonObject{{"can2BaudRate","1Mbps"}};
            CHECK(tunuino::TnDraft::validProject(projectData,error));
            editor->loadProject(projectData);
            CHECK(editor->snapshot(error)["values"].toObject()==settings);
            settings["pdmRoute1State"]=3;
            CHECK(!tunuino::TnDraft::inconsistent(settings).isEmpty());
            settings["pdmRoute1State"]=2;
            settings["pdmRate"]="500kbps";
            CHECK(!tunuino::TnDraft::inconsistent(settings).isEmpty());
            CHECK(editor->restore(empty,error));
        }
        const QList<QPair<int,int>> pages{{5,0},{6,0},{7,0},{7,1},{7,2},{7,3},{7,4},{8,0},{8,1},{8,2},{8,3},{8,4},{8,5},{8,6},{9,0},{9,3},{9,5},{9,6}};
        for(auto pair:pages){
            auto *item=indexTree->topLevelItem(pair.first)->child(pair.second);
            if(pair.first==9 && pair.second>=5){
                auto *last=item->child(item->childCount()-1);
                indexTree->itemClicked(last,0);app.processEvents();
                auto *current=window.findChild<QMdiArea*>()->activeSubWindow();
                CHECK(current);
                auto *pages=current->widget()->findChild<QTabWidget*>("canChannelPages");
                CHECK(pages && pages->currentIndex()==item->childCount()-1);
                auto *lastId=pages->currentWidget()->findChild<QLineEdit*>(pair.second==5?"f4_rx36Id":"f4_tx10Id");
                CHECK(lastId);lastId->setText("2048");
                pages->currentWidget()->findChild<QComboBox*>(pair.second==5?"f4_rx36Format":"f4_tx10Format")->setCurrentIndex(1);
                CHECK(dynamic_cast<tunuino::TnDraft*>(current->widget())->snapshot(error).isEmpty());
                lastId->clear();
                pages->currentWidget()->findChild<QComboBox*>(pair.second==5?"f4_rx36Format":"f4_tx10Format")->setCurrentIndex(0);
                item=item->child(0);
            }
            CHECK(item && !item->isDisabled());
            indexTree->itemClicked(item,0);app.processEvents();
            auto *active=window.findChild<QMdiArea*>()->activeSubWindow();
            CHECK(active);
            auto *draft=dynamic_cast<tunuino::TnDraft*>(active->widget());
            CHECK(draft && draft->layout()->count()==1);
            CHECK(draft && draft->objectName()=="tnDraft_"+item->data(0,Qt::UserRole+9).toString());
            CHECK(draft->snapshot(error)["values"].toObject().isEmpty());
            if(pair.first==7 && pair.second==2){
                auto *mode=draft->findChild<QComboBox*>("f4_rollingMode");
                CHECK(mode && mode->findData("rpmLock")>0 && mode->findData("speedLock")>0);
            }
            if(pair.first==7 && pair.second==4){
                auto *enable=draft->findChild<QComboBox*>("f4_speedPower");
                auto *source=draft->findChild<QComboBox*>("f4_powerSource");
                auto *curve=draft->findChild<QPushButton*>("createPowerCurve");
                auto *end=draft->findChild<QLineEdit*>("f4_launchCutCurve.0.7");
                CHECK(enable && source && curve && end && !curve->isEnabled());
                enable->setCurrentIndex(enable->findData("true"));
                source->setCurrentIndex(source->findData("shaft"));
                CHECK(curve->isEnabled());
                {
                    std::vector<tunuino::LogSample> samples(3),parsed;
                    for(int i=0;i<3;i++){
                        samples[i].seconds=10+i*3.5;samples[i].values[0]=4000;
                        samples[i].shaftRpm=1000+350*i;samples[i].drivenKph=35*i;
                    }
                    std::string csvError;
                    CHECK(tunuino::decodeLogCsv(tunuino::encodeLogCsv(samples),parsed,csvError));
                    tunuino::TnDraft::Baseline base;
                    CHECK(tunuino::TnDraft::baseline(parsed,17,10,true,base));
                    CHECK(base.time[0]==0 && base.time[7]==7 && base.value[3]==1300);
                    CHECK(tunuino::TnDraft::baseline(parsed,10,17,false,base));
                    CHECK(base.value[7]==70);
                    parsed[1].shaftRpm=std::numeric_limits<double>::quiet_NaN();
                    CHECK(!tunuino::TnDraft::baseline(parsed,10,17,true,base));
                    CHECK(!tunuino::TnDraft::baseline(parsed,10,10,false,base));
                    auto *last=draft->findChild<QLineEdit*>("f4_powerTargetSpeed.0.7");
                    CHECK(last && last->text().isEmpty());
                    QTimer::singleShot(0,draft,[]{auto *dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(dlg)dlg->reject();});
                    draft->previewCurve(base,false);
                    CHECK(last->text().isEmpty());
                    QTimer::singleShot(0,draft,[]{auto *dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(dlg)dlg->accept();});
                    draft->previewCurve(base,false);
                    CHECK(last->text()=="70.00" && source->currentData()=="Driven");
                    for(int i=0;i<8;i++){
                        draft->findChild<QLineEdit*>("f4_powerTimeBins.0."+QString::number(i))->clear();
                        draft->findChild<QLineEdit*>("f4_powerTargetSpeed.0."+QString::number(i))->clear();
                    }
                }
                end->setText("1");CHECK(draft->snapshot(error).isEmpty());
                end->setText("0");CHECK(!draft->snapshot(error).isEmpty());
                end->clear();source->setCurrentIndex(0);enable->setCurrentIndex(0);
            }
            if(pair.first==8 && pair.second==0){
                CHECK(draft->findChild<QLineEdit*>("f4_gearRatio10"));
                auto *source=draft->findChild<QComboBox*>("f4_sgSource");
                auto *count=draft->findChild<QLineEdit*>("f4_sgCount");
                auto *row=draft->findChild<QWidget*>("row_sgKph7");
                CHECK(source && source->count()==7 && source->currentIndex()==2 && count && row && row->isHidden());
                count->setText("7");CHECK(!row->isHidden());count->clear();CHECK(row->isHidden());
            }
            if(pair.first==8 && pair.second==1){
                CHECK(qRound(tunuino::TnDraft::nominalMm(205,55,16))==1985);
                CHECK(tunuino::TnDraft::nominalMm(0,55,16)==0);
                CHECK(draft->findChild<QLineEdit*>("f4_rear2"));
            }
            if(pair.first==8 && pair.second==3){
                auto *mode=draft->findChild<QComboBox*>("f4_topMode");
                auto *limit=draft->findChild<QLineEdit*>("f4_topSpeed");
                auto *table=draft->findChild<QTableWidget*>("grid_limitTable");
                CHECK(mode && limit && table);
                mode->setCurrentIndex(1);CHECK(limit->isEnabled() && !table->isEnabled());
                mode->setCurrentIndex(2);CHECK(!limit->isEnabled() && table->isEnabled());
                mode->setCurrentIndex(0);
            }
            if(pair.first==8 && pair.second==4){
                auto *offset=draft->findChild<QLineEdit*>("f4_odometerOffset");
                CHECK(offset);
                offset->setText("300001");CHECK(draft->snapshot(error).isEmpty());offset->clear();
            }
            if(pair.first==8 && pair.second==6){
                auto *x=draft->findChild<QLineEdit*>("f4_slipXBins.0.0");
                auto *next=draft->findChild<QLineEdit*>("f4_slipXBins.0.1");
                auto *table=draft->findChild<QTableWidget*>("grid_targetSlip");
                CHECK(x && next && table && table->rowCount()==8);
                x->setText("50");next->setText("20");
                CHECK(table->horizontalHeaderItem(0)->text()=="50" && draft->snapshot(error).isEmpty());
                x->clear();next->clear();
            }
            if(pair.first==8 && pair.second==5){
                auto *axis=draft->findChild<QLineEdit*>("f4_tractionControlSpeedBins.0.0");
                auto *grid=draft->findChild<QTableWidget*>("grid_tractionControlEtbDrop");
                CHECK(axis && grid && grid->rowCount()==6 && grid->columnCount()==6);
                axis->setText("45");
                CHECK(grid->horizontalHeaderItem(0)->text()=="45");
                axis->clear();
            }
            if(pair.first==9 && pair.second!=0){
                const QString prefix=pair.second==3?"obd1":pair.second==5?"rx1":"tx1";
                auto *id=draft->findChild<QLineEdit*>("f4_"+prefix+"Id");
                auto *format=draft->findChild<QComboBox*>("f4_"+prefix+"Format");
                CHECK(id && format);
                format->setCurrentIndex(1);
                id->setText("0x800");CHECK(draft->snapshot(error).isEmpty());
                id->setText("0x7FF");CHECK(draft->snapshot(error)["values"].toObject()[prefix+"Id"].toInt()==2047);
                id->clear();format->setCurrentIndex(0);
                if(pair.second==5){
                    auto *mode=draft->findChild<QComboBox*>("f4_rx1Mode");
                    auto *pid=draft->findChild<QLineEdit*>("f4_rx1Pid");
                    auto *timer=draft->findChild<QLineEdit*>("f4_rx1Timeout");
                    auto *use=draft->findChild<QComboBox*>("f4_rx1UseTimeout");
                    CHECK(mode && pid && timer && use);
                    const auto blank=draft->snapshot(error);
                    mode->setCurrentIndex(1);CHECK(id->isHidden());
                    mode->setCurrentIndex(2);CHECK(!id->isHidden() && pid->isHidden());
                    mode->setCurrentIndex(3);CHECK(!pid->isHidden());
                    pid->setText("0x100");CHECK(draft->snapshot(error).isEmpty());
                    mode->setCurrentIndex(4);
                    timer->setText("1,25");
                    use->setCurrentIndex(1);CHECK(timer->isHidden());
                    use->setCurrentIndex(2);CHECK(!timer->isHidden());
                    const auto rxDoc=draft->snapshot(error);
                    CHECK(rxDoc["values"].toObject()["rx1Timeout"].toInt()==1250);
                    CHECK(draft->restore(blank,error) && draft->restore(rxDoc,error));
                    CHECK(timer->text()=="1.250" && !pid->isHidden());
                    auto *filter=draft->findChild<QComboBox*>("f4_rx1Filter");
                    auto *frame=draft->findChild<QLineEdit*>("sample_rx1");
                    auto *result=draft->findChild<QLabel*>("result_rx1");
                    CHECK(filter && frame && result);
                    mode->setCurrentIndex(2);
                    filter->setCurrentIndex(2);
                    auto *offset=draft->findChild<QLineEdit*>("f4_rx1MatchByte");
                    offset->setText("0");
                    draft->findChild<QLineEdit*>("f4_rx1Match")->setText("0xAB");
                    draft->findChild<QLineEdit*>("f4_rx1Mask")->setText("0xF0");
                    frame->setText("A1 01");
                    CHECK(result->text()=="Accepted");
                    filter->setCurrentIndex(3);
                    CHECK(result->text()=="Rejected");
                    draft->findChild<QComboBox*>("f4_rx1Width")->setCurrentIndex(2);
                    draft->findChild<QComboBox*>("f4_rx1Endian")->setCurrentIndex(2);
                    CHECK(result->text()=="Accepted");
                    offset->setText("7");CHECK(draft->snapshot(error).isEmpty());
                    offset->setText("0");
                    const auto filtered=draft->snapshot(error);
                    CHECK(error.isEmpty() && !filtered.isEmpty());
                    filter->setCurrentIndex(1);CHECK(frame->isHidden());
                    CHECK(draft->restore(filtered,error) && !frame->isHidden());
                    auto *unit=draft->findChild<QComboBox*>("f4_rx1PositionUnit");
                    auto *bit=draft->findChild<QLineEdit*>("f4_rx1MatchBit");
                    CHECK(unit && bit && bit->isHidden() && !offset->isHidden());
                    unit->setCurrentIndex(unit->findData("bitOffset"));
                    CHECK(!bit->isHidden() && offset->isHidden());
                    bit->setText("4");
                    filter->setCurrentIndex(2);
                    frame->setText("B0 4A 03");
                    draft->findChild<QLineEdit*>("f4_rx1Mask")->setText("0");
                    draft->findChild<QLineEdit*>("f4_rx1Match")->setText("0xAB34");
                    CHECK(result->text()=="Accepted");
                    draft->findChild<QComboBox*>("f4_rx1Endian")->setCurrentIndex(1);
                    CHECK(result->text()=="Rejected");
                    bit->setText("49");CHECK(draft->snapshot(error).isEmpty());
                    bit->setText("48");
                    const auto bitsDoc=draft->snapshot(error);
                    CHECK(!bitsDoc.isEmpty());
                    CHECK(draft->restore(filtered,error) && bit->isHidden());
                    CHECK(draft->restore(bitsDoc,error) && bit->text()=="48" && offset->isHidden());
                    draft->findChild<QComboBox*>("f4_rx1Width")->setCurrentIndex(1);
                    draft->findChild<QLineEdit*>("f4_rx1Match")->setText("0xFE");
                    bit->setText("56");frame->setText("00 00 00 00 00 00 00 FE");
                    CHECK(result->text()=="Accepted" && !draft->snapshot(error).isEmpty());
                    bit->setText("57");CHECK(draft->snapshot(error).isEmpty());
                    CHECK(draft->restore(blank,error));
                }
                if(pair.second==6){
                    auto *count=draft->findChild<QComboBox*>("f4_tx1Count");
                    auto *second=draft->findChild<QLineEdit*>("f4_tx1V2Byte");
                    CHECK(count && second && count->count()==9);
                    const auto emptyTx=draft->snapshot(error);
                    second->setText("3");
                    count->setCurrentIndex(1);
                    CHECK(second->isHidden());
                    const auto one=draft->snapshot(error);
                    CHECK(error.isEmpty() && one["values"].toObject()["tx1Count"].toString()=="1");
                    CHECK(draft->restore(emptyTx,error) && !second->isHidden());
                    CHECK(draft->restore(one,error) && second->isHidden());
                    count->setCurrentIndex(2);
                    CHECK(!second->isHidden() && second->text()=="3");
                    CHECK(draft->restore(emptyTx,error));
                    CHECK(tunuino::TnDraft::inconsistent({{"tx1Count","1"},{"tx1V1Byte",0},{"tx1V1Type","U16"},{"tx1V2Byte",1},{"tx1V2Type","S8"}}).isEmpty());
                    CHECK(!tunuino::TnDraft::inconsistent({{"tx1V1Byte",7},{"tx1V1Type","U16"}}).isEmpty());
                    CHECK(!tunuino::TnDraft::inconsistent({{"tx1V1Byte",0},{"tx1V1Type","U16"},{"tx1V2Byte",1},{"tx1V2Type","S8"}}).isEmpty());
                }
            }
            if(pair.first==9 && pair.second==0)CHECK(draft->findChild<QComboBox*>("f4_canVssNbcType")->count()==7);
            if(pair.first==6){
                auto *grid=draft->findChild<QTableWidget*>("grid_boostTableOpenLoop");
                CHECK(grid && grid->rowCount()==8 && grid->columnCount()==8);
                auto *field=draft->findChild<QLineEdit*>("f4_boostTableOpenLoop.0.0");
                CHECK(field);
                field->setText("10,5");auto doc=draft->snapshot(error);CHECK(error.isEmpty());
                CHECK(doc["format"]=="Tunuino.TnDraft.1");
                auto wrongFormat=doc;wrongFormat["format"]="unknown";CHECK(!draft->restore(wrongFormat,error));
                field->setText("100.5");CHECK(draft->snapshot(error).isEmpty());
                CHECK(draft->restore(doc,error) && field->text()=="10.5");
                doc["section"]="idle";CHECK(!draft->restore(doc,error) && field->text()=="10.5");
                CHECK(draft->restore({{"format","Tunuino.TnDraft.1"},{"section","boost"},{"values",QJsonObject{}}},error));
            }
            active->hide();
        }
        CHECK(project->capture(error)==previous);
        indexTree->itemClicked(indexTree->topLevelItem(0),0);
    }
    CHECK(indexTree->topLevelItem(11)->childCount()>0 && indexTree->topLevelItem(12)->childCount()>0);
    CHECK(window.findChild<QDockWidget*>("LiveSummaryDock"));
    CHECK(window.findChild<QLabel*>("summary_MAP"));
    quickSearch->setText("MAP");
    CHECK(indexTree->isHidden() && !initialTree->isHidden());
    quickSearch->clear();
    CHECK(!indexTree->isHidden() && initialTree->isHidden());
    indexTree->itemClicked(indexTree->topLevelItem(0),0);
    CHECK(startChoice->isVisible());quickMode->click();
    CHECK(quickMode->isChecked() && !quickAccess->isHidden() && initialTree->isHidden());
    CHECK(quickAccess->findChild<QPushButton*>("quick_sensor:MAP"));
    CHECK(!quickAccess->findChild<QPushButton*>("quick_write"));
    quickSearch->setText("MAP");
    CHECK(quickAccess->isHidden() && !initialTree->isHidden());
    quickSearch->clear();
    CHECK(!quickAccess->isHidden() && initialTree->isHidden());
    fullMode->click();
    CHECK(!initialTree->isHidden() && !QSettings().value("interface/quickSetup").toBool());
    auto *pagePins=window.findChild<QListWidget*>("savedPages");
    auto *pinTab=window.findChild<QPushButton*>("pinMode");
    auto *togglePage=initialTree->findChild<QAction*>("togglePageShortcut");
    CHECK(pagePins && pinTab && togglePage && pagePins->count()==0);
    const auto fuelEntries=initialTree->findItems("Fuel Table",Qt::MatchExactly|Qt::MatchRecursive);
    CHECK(!fuelEntries.isEmpty());
    initialTree->setCurrentItem(fuelEntries.first());
    togglePage->trigger();
    CHECK(pagePins->count()==1 && pagePins->item(0)->text()=="Fuel Table");
    CHECK(QSettings().value("interface/proteusPages").toStringList().contains("page/0"));
    pinTab->click();
    CHECK(initialTree->isHidden() && quickAccess->isHidden() && pinTab->isChecked());
    quickSearch->setText("MAP");
    CHECK(!initialTree->isHidden());
    quickSearch->clear();
    CHECK(pinTab->isChecked() && pagePins->count()==1);
    fullMode->click();
    initialTree->setCurrentItem(fuelEntries.first());
    togglePage->trigger();
    CHECK(pagePins->count()==0);
    togglePage->trigger();
    quickMode->click();
    CHECK(quickMode->isChecked() && QSettings().value("interface/quickSetup").toBool());
    CHECK(ecuSelection->proteus()&&targetSession->targetAllowed());
    if(!qEnvironmentVariable("TUNUINO_SERIAL_TEST_PORT").isEmpty()){
        auto *session=window.findChild<tunuino::SerialSession*>();CHECK(session);CHECK(session->open(qEnvironmentVariable("TUNUINO_SERIAL_TEST_PORT")));CHECK(session->exchange("TUNUINO?"));
        tunuino::ToolsSuite *tools=nullptr;for(auto *object:window.findChildren<QObject*>())if(auto *candidate=dynamic_cast<tunuino::ToolsSuite*>(object))tools=candidate;CHECK(tools);
        tunuino::ScopeWidget *scope=nullptr;for(auto *widget:window.findChildren<QWidget*>())if(auto *candidate=dynamic_cast<tunuino::ScopeWidget*>(widget))scope=candidate;CHECK(scope&&scope->snapshot);
        for(int n=0;n<500&&!scope->snapshot().diagnosticValid();++n)QTest::qWait(20);
        const auto base=scope->snapshot();CHECK(base.diagnosticValid()&&base.pages[0][128]==0);
        CHECK(tools->snapshot().valid()==qEnvironmentVariable("TUNUINO_SERIAL_FAULT").isEmpty());
        auto *wizard=dynamic_cast<tunuino::TriggerWizard*>(window.findChild<QWidget*>("triggerWizard"));CHECK(wizard);
        auto *primaryForm=wizard->findChild<QTableWidget*>("primaryTriggerForm");
        CHECK(primaryForm && !primaryForm->showGrid() && primaryForm->rowCount()==5);
        CHECK(primaryForm->styleSheet().contains("#1b1b1b") && primaryForm->styleSheet().contains("#f1f1f1"));
        CHECK(primaryForm->cellWidget(0,1)->maximumWidth()==215);
        wizard->next();CHECK(wizard->currentId()==2&&wizard->reviewReady());
        auto localDraft=wizard->editorState();localDraft["capture"]=false;CHECK(wizard->restoreEditor(localDraft,true,error));wizard->keepProjectEdits(true);wizard->loadOffline(base.pages[0],base.pages[3]);CHECK(!wizard->reviewReady());
        QPushButton *capture=nullptr;for(auto *button:scope->findChildren<QPushButton*>())if(button->text()=="Capture")capture=button;CHECK(capture);capture->click();
        for(int n=0;n<200&&scope->busy();++n)QTest::qWait(20);CHECK(!scope->busy()&&scope->findChild<QLabel*>("triggerScopeStatus")->text().contains("No crank/cam edges"));
        CHECK(wizard->hasCurrentBase(base.pages[0],base.pages[3],base.identity,base.generation));CHECK(wizard->editorState()["capture"].toBool()==false);wizard->next();CHECK(wizard->reviewReady());
        const auto preview=qEnvironmentVariable("TUNUINO_TRIGGER_BOOTSTRAP_PREVIEW");if(!preview.isEmpty()){wizard->resize(720,540);app.processEvents();wizard->grab().save(preview+"-review.png");scope->resize(720,480);scope->grab().save(preview+"-scope.png");}
        session->close();std::cout<<"Real MainWindow serial bootstrap without engine profile passed.\n";return 0;
    }
    auto *sensorTree=window.findChild<QTreeWidget*>("MainNavigation");CHECK(sensorTree);CHECK(sensorTree->topLevelItemCount()==11);
    QStringList roots;for(int i=0;i<sensorTree->topLevelItemCount();++i)roots<<sensorTree->topLevelItem(i)->text(0);
    CHECK(roots==QStringList({"ECU setup","Sensors and inputs","Outputs","Engine protection","Engine setup","Fueling","Ignition","VVT","ETB","Diagnostics","Logs"}));
    CHECK(!sensorTree->topLevelItem(1)->isDisabled());
    auto *ioRoot=sensorTree->topLevelItem(0);CHECK(ioRoot->childCount()==2&&!ioRoot->data(0,Qt::UserRole).isValid());
    CHECK(ioRoot->child(0)->text(0)=="ECU Proteus"&&ioRoot->child(0)->child(0)->text(0)=="Proteus Pinout");
    CHECK(ioRoot->child(1)->text(0)=="ECU UAefi"&&ioRoot->child(1)->child(0)->text(0)=="UAefi Pinout");

    const auto openSensor=[&](const QString &key){QTreeWidgetItemIterator sensorItem(sensorTree);while(*sensorItem){if((*sensorItem)->data(0,Qt::UserRole+1).toString()==key){sensorTree->itemClicked(*sensorItem,0);app.processEvents();return;}++sensorItem;}
        auto *central=dynamic_cast<tunuino::IoConfigurationWidget*>(window.findChild<QWidget*>("ioConfiguration"));
        CHECK(central && central->openConfiguration);central->openConfiguration(key);app.processEvents();};
    openSensor("inputs.switches");
    auto *proteusSwitchWindow=window.findChild<QMdiArea*>()->activeSubWindow();
    auto *mapPin=proteusSwitchWindow->findChild<QComboBox*>("switchPin.map");
    CHECK(mapPin && mapPin->count()==5 && mapPin->findData("J101/1")==-1 && mapPin->findData("J101/10")==-1);
    mapPin->setCurrentIndex(mapPin->findData("J101/2"));
    CHECK(project->capture(error)["switchInputs"].toObject()["map"].toObject()["pin"]=="J101/2");
    openSensor("io.configuration");
    CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->widget()->objectName()=="ioConfiguration");
    CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Proteus Pinout");
    CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->property("desktopWindowId")=="Inputs and outputs|ioConfiguration");
    const auto beforeUaefi=project->capture(error);
    CHECK(ioRoot->child(1)->isDisabled()&&!ioRoot->child(0)->isDisabled());
    const auto mayChange=ecuSelection->mayChange;ecuSelection->mayChange=[]{return false;};
    CHECK(!ecuSelection->select("UAefi",error)&&ecuSelection->proteus()&&project->capture(error)==beforeUaefi);ecuSelection->mayChange=mayChange;
    openSensor("io.uaefi.pinout");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Proteus Pinout");
    boardChoice->setCurrentIndex(boardChoice->findData("UAefi"));ecuSelection->findChild<QPushButton*>("projectEcuApply")->click();app.processEvents();
    CHECK(ecuSelection->selected()=="UAefi"&&!targetSession->targetAllowed());
    CHECK(quickAccess->isHidden() && !initialTree->isHidden());
    CHECK(!targetSession->open("locked-ecu")&&!targetSession->exchange("TUNUINO:W"));
    CHECK(ioRoot->child(0)->isDisabled()&&!ioRoot->child(1)->isDisabled()&&!sensorTree->topLevelItem(1)->isDisabled());
    CHECK(startChoice->currentData()=="UAefi");startPins->click();app.processEvents();
    auto *uaefiWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(uaefiWindow);
    CHECK(uaefiWindow->windowTitle()=="UAefi Pinout"&&uaefiWindow->widget()->property("ecuBoard")=="UAefi");
    auto *uaefiTabs=uaefiWindow->findChild<QTabWidget*>("uaefiConnectors");auto *uaefiTable=uaefiWindow->findChild<QTableWidget*>("uaefiPinTable");
    CHECK(uaefiTabs&&uaefiTabs->count()==5&&uaefiTable&&!uaefiWindow->findChild<QTableWidget*>("ioAssignments"));
    const int counts[]={8,18,20,16,6};
    for(int c=0;c<5;++c){uaefiTabs->setCurrentIndex(c);app.processEvents();CHECK(uaefiTable->rowCount()==counts[c]);
        auto *photo=dynamic_cast<tunuino::ConnectorPhotoWidget*>(uaefiTabs->currentWidget());CHECK(photo&&photo->hasPhoto());
        QTest::mouseClick(photo,Qt::LeftButton,Qt::NoModifier,photo->pinCenter(1).toPoint());
        CHECK(uaefiWindow->findChild<QLabel*>("uaefiPinDetail")->text().contains(QString(QChar('A'+c))+"1"));
        CHECK(project->capture(error)==tunuino::MapProject::uaefiReference()); // No Proteus configuration can enter the UAefi project.
        app.processEvents();
        const auto preview=qEnvironmentVariable("TUNUINO_IO_PREVIEW");if(!preview.isEmpty())CHECK(uaefiWindow->grab().save(preview+QString("-UAefi-%1.png").arg(QChar('A'+c))));
    }
    const auto uaefiPreview=qEnvironmentVariable("TUNUINO_IO_PREVIEW");if(!uaefiPreview.isEmpty())CHECK(window.grab().save(uaefiPreview+"-ECU-navigation.png"));
    openSensor("inputs.switches");
    auto *switchWindow=window.findChild<QMdiArea*>()->activeSubWindow();
    auto *clutchPin=switchWindow->findChild<QComboBox*>("switchPin.clutch");
    auto *brakePin=switchWindow->findChild<QComboBox*>("switchPin.brake");
    CHECK(clutchPin && brakePin && clutchPin->count()==4);
    clutchPin->setCurrentIndex(clutchPin->findData("D2"));
    CHECK(brakePin->findData("D2")==-1);
    CHECK(project->capture(error)["switchInputs"].toObject()["clutch"].toObject()["pin"]=="D2");
    openSensor("protection.oil");
    auto *oilWindow=window.findChild<QMdiArea*>()->activeSubWindow();
    CHECK(oilWindow->windowTitle()=="Engine protection - Oil pressure");
    auto *oilTable=oilWindow->findChild<QTableWidget*>();
    CHECK(oilTable && oilTable->rowCount()==6);
    qobject_cast<QSpinBox*>(oilTable->cellWidget(2,1))->setValue(175);
    CHECK(project->capture(error)["oilPressureProtection"].toObject()["minimumKPa"].toArray()[2]==175);
    openSensor("projectOutput.tach");
    auto *outputWindow=window.findChild<QMdiArea*>()->activeSubWindow();
    CHECK(outputWindow->windowTitle()=="Outputs - Tacho output");
    auto *pinChoice=outputWindow->findChild<QComboBox*>("projectOutputPin");
    CHECK(pinChoice && pinChoice->count()==5 && pinChoice->findData("B7")>0);
    pinChoice->setCurrentIndex(pinChoice->findData("B7"));
    openSensor("projectOutput.frequency");
    CHECK(outputWindow->findChild<QComboBox*>("projectOutputPin")->findData("B7")==-1);
    CHECK(project->capture(error)["projectOutputs"].toObject()["tach"].toObject()["pin"]=="B7");
    openSensor("io.uaefi.pinout");
    const auto uaefiDocument=project->capture(error);CHECK(project->save(temp.path()+"/uaefi-reference.tnproj",error));
    CHECK(!project->applyEdits(beforeUaefi,error));
    auto mixedUaefi=uaefiDocument;mixedUaefi["pages"]=beforeUaefi["pages"];CHECK(!project->apply(mixedUaefi,error));
    CHECK(ecuSelection->selected()=="UAefi"&&project->capture(error)==uaefiDocument);
    openSensor("io.configuration");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()==uaefiWindow);
    auto *inactiveIo=dynamic_cast<tunuino::IoConfigurationWidget*>(window.findChild<QWidget*>("ioConfiguration"));CHECK(inactiveIo&&!inactiveIo->isEnabled());

    auto *inactiveChoice=window.findChild<QComboBox*>("connection:TPS");CHECK(inactiveChoice);inactiveChoice->activated(1);
    boardChoice->setCurrentIndex(boardChoice->findData("Proteus"));ecuSelection->findChild<QPushButton*>("projectEcuApply")->click();app.processEvents();
    CHECK(uaefiWindow->isHidden()&&!uaefiWindow->isEnabled());CHECK(startChoice->currentData()=="Proteus");
    startPins->click();app.processEvents();CHECK(window.findChild<QMdiArea*>()->activeSubWindow() && window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Proteus Pinout");
    CHECK(project->capture(error)==beforeUaefi);

    CHECK(project->open(temp.path()+"/uaefi-reference.tnproj",error)&&ecuSelection->selected()=="UAefi");
    CHECK(project->capture(error)==uaefiDocument);CHECK(project->apply(beforeUaefi,error)&&ecuSelection->proteus());
    CHECK(project->capture(error)==beforeUaefi);
    auto legacyProteus=beforeUaefi;legacyProteus.remove("ecuSelection");CHECK(project->apply(legacyProteus,error)&&ecuSelection->proteus());
    CHECK(project->capture(error)==beforeUaefi);

    auto *ioTable=window.findChild<QTableWidget*>("ioAssignments");
    CHECK(ioTable && ioTable->rowCount() >= 13);
    CHECK(ioTable->item(0,0)->text() != "Ain 1 digital filter");
    auto *centralIo=dynamic_cast<tunuino::IoConfigurationWidget*>(window.findChild<QWidget*>("ioConfiguration"));
    auto *pinout=dynamic_cast<tunuino::ProteusPinoutWidget*>(window.findChild<QWidget*>("proteusPinout"));
    auto *connectorTabs=window.findChild<QTabWidget*>("proteusConnectors");
    auto *pinTable=window.findChild<QTableWidget*>("proteusPinTable");
    CHECK(centralIo&&pinout&&connectorTabs&&connectorTabs->count()==3&&pinTable);
    const auto beforePinBrowse=project->capture(error);
    for(int connector=0;connector<3;++connector){
        connectorTabs->setCurrentIndex(connector);app.processEvents();
        auto *photo=dynamic_cast<tunuino::ProteusConnectorPhoto*>(connectorTabs->currentWidget());
        CHECK(photo&&photo->hasPhoto());
        CHECK(pinTable->rowCount()==(connector==0?23:35));
        if(!qEnvironmentVariable("TUNUINO_IO_PREVIEW").isEmpty()) CHECK(centralIo->grab().save(qEnvironmentVariable("TUNUINO_IO_PREVIEW")+QString("-J10%1.png").arg(connector+1)));
        QTest::mouseClick(photo,Qt::LeftButton,Qt::NoModifier,photo->pinCenter(1).toPoint());
        CHECK(window.findChild<QLabel*>("proteusPinDetail")->text().contains(QString("J10%1/1").arg(connector+1)));
    }
    QTest::qWait(250);CHECK(project->capture(error)==beforePinBrowse);
    CHECK(window.findChild<QLabel*>("proteusPinDetail")->text().contains("J103/1"));
    connectorTabs->setCurrentIndex(0);app.processEvents();
    centralIo->refresh();
    const auto beforePinClick=project->capture(error);
    pinout->selectPin(0,5);app.processEvents();
    auto *crankWindow=window.findChild<QMdiArea*>()->activeSubWindow();
    auto *crankTabs=qobject_cast<QTabWidget*>(crankWindow->widget());CHECK(crankTabs);
    auto *primary=dynamic_cast<tunuino::ParameterWidget*>(crankTabs->currentWidget());
    CHECK(primary && primary->block().key=="ignition.primary");
    CHECK(ioTable->item(ioTable->currentRow(),0)->text()=="Crankshaft sensor");
    CHECK(project->capture(error)==beforePinClick);
    auto *crankChoice=primary->findChild<QComboBox*>("connection:Crankshaft sensor");
    auto *camChoice=primary->findChild<QComboBox*>("connection:CAM 1 sensor");
    CHECK(camChoice && crankChoice && camChoice->currentText()=="Disabled" && crankChoice->currentText()=="Disabled");
    CHECK(camChoice->toolTip().contains("shared") && camChoice->itemText(1).contains("J101 / 4"));
    CHECK(!primary->findChild<QPushButton*>("parameterSave")->isEnabled());
    camChoice->activated(1);
    CHECK(primary->editorState()["values"].toObject()["capture"].toInt()==1);
    CHECK(crankChoice->currentIndex()==1 && camChoice->currentIndex()==1);
    CHECK(pinTable->item(3,3)->text().contains("CAM 1 sensor") && !pinTable->item(3,3)->text().contains("disabled"));
    crankChoice->activated(0);
    CHECK(camChoice->currentText()=="Disabled" && pinTable->item(4,3)->text().contains("disabled"));
    CHECK(project->capture(error)==beforePinClick);
    openSensor("io.configuration");
    pinout->selectPin(0,4);app.processEvents();
    CHECK(ioTable->item(ioTable->currentRow(),0)->text()=="CAM 1 sensor");
    CHECK(window.findChild<QMdiArea*>()->activeSubWindow()==crankWindow && crankTabs->currentWidget()==primary);
    openSensor("outputs.fan");
    auto *fan=window.findChild<QMdiArea*>()->activeSubWindow()->widget();
    auto *on=fan->findChild<QDoubleSpinBox*>("fanOnCenti");
    auto *off=fan->findChild<QDoubleSpinBox*>("fanOffCenti");
    CHECK(on && off && fan->findChild<QComboBox*>("connection:Cooling fan relay"));
    CHECK(on->value()==90 && off->value()==85);
    on->setValue(97.5);
    CHECK(project->capture(error)["parameters"].toObject()["ignition.firing"].toObject()["engineProfile"].toObject()["fanOnCenti"].toInt()==9750);
    if(!qEnvironmentVariable("TUNUINO_IO_PREVIEW").isEmpty())CHECK(fan->grab().save(qEnvironmentVariable("TUNUINO_IO_PREVIEW")+"-fan.png"));
    on->setValue(90);
    openSensor("outputs.pump");
    auto *pump=window.findChild<QMdiArea*>()->activeSubWindow()->widget();
    auto *prime=pump->findChild<QDoubleSpinBox*>("pumpPrimeMs");
    CHECK(prime && pump->findChild<QComboBox*>("connection:Fuel pump relay"));
    const auto previousPrime=prime->value();
    prime->setValue(1350);
    CHECK(project->capture(error)["parameters"].toObject()["ignition.firing"].toObject()["engineProfile"].toObject()["pumpPrimeMs"].toInt()==1350);
    prime->setValue(previousPrime);
    CHECK(project->capture(error)==beforePinClick);
    openSensor("io.configuration");
    if(!qEnvironmentVariable("TUNUINO_IO_PREVIEW").isEmpty()){
        auto *ioWindow=window.findChild<QMdiArea*>()->activeSubWindow();
        app.processEvents();
        CHECK(ioWindow->grab().save(qEnvironmentVariable("TUNUINO_IO_PREVIEW")));
        CHECK(window.grab().save(qEnvironmentVariable("TUNUINO_IO_PREVIEW")+"-workspace.png"));
    }
    openSensor("inputs.analog");auto *inputWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(inputWindow&&inputWindow->windowTitle()=="Sensors and inputs - Analog inputs");inputWindow->close();
    openSensor("inputs.primary");auto *primaryInputWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(primaryInputWindow==crankWindow&&primaryInputWindow->windowTitle()=="Crankshaft trigger");auto *primaryFields=crankTabs->currentWidget()->findChild<QTableWidget*>("parameters");CHECK(primaryFields&&primaryFields->rowCount()==4&&primaryFields->isRowHidden(0)&&primaryFields->isRowHidden(1)&&primaryFields->isRowHidden(2)&&!primaryFields->isRowHidden(3));primaryInputWindow->close();
    openSensor("inputs.cam1");auto *camInputWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(camInputWindow&&camInputWindow->windowTitle()=="Digital inputs - CAM 1");auto *camFields=camInputWindow->widget()->findChild<QTableWidget*>("parameters");CHECK(camFields&&camFields->rowCount()==3&&camFields->isRowHidden(0)&&camFields->isRowHidden(1)&&!camFields->isRowHidden(2));camInputWindow->close();
    openSensor("inputs.cam2");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Digital inputs - CAM 2");
    auto *pressureAssignmentEditor=window.findChild<QWidget*>("inputs.pressure");CHECK(pressureAssignmentEditor&&pressureAssignmentEditor->isHidden());
    openSensor("inputs.vss");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Digital inputs - VSS");openSensor("speed.vehicle");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="VSS and Gearbox - Vehicle speed");
    auto *iat=dynamic_cast<tunuino::SensorCalibrationWidget*>(window.findChild<QWidget*>("sensorIAT"));CHECK(iat);CHECK(iat->findChild<QTableWidget*>("sensorPoints")->isRowHidden(0));const auto beforeWizard=project->capture(error);const QJsonValue oldInput=iat->editorState()["input"];
    openSensor("sensorwizard:IAT");auto *sensorWizard=dynamic_cast<tunuino::SensorCurveWizard*>(window.findChild<QDialog*>("iatSensorWizard"));CHECK(sensorWizard&&sensorWizard->isVisible()&&sensorWizard->isModal());auto *sensorOk=sensorWizard->findChild<QPushButton*>("sensorWizardOk");CHECK(sensorOk&&!sensorOk->isEnabled());
    for(int i=0;i<3;++i)sensorWizard->findChild<QDoubleSpinBox*>(QString("sensorWizardValue%1").arg(i))->setValue(i==1?3950:2500);CHECK(sensorOk->isEnabled());sensorOk->click();CHECK(!sensorWizard->isVisible());CHECK(iat->editorState()["input"]==oldInput);CHECK(project->capture(error)["parameters"]==beforeWizard["parameters"]&&project->capture(error)["pages"]==beforeWizard["pages"]);
    const auto prepared=project->capture(error);openSensor("sensorwizard:IAT");sensorWizard->reject();CHECK(project->capture(error)==prepared);
    openSensor("sensorwizard:Pressure");auto *pressureWizard=dynamic_cast<tunuino::SensorCurveWizard*>(window.findChild<QDialog*>("pressureSensorWizard"));CHECK(pressureWizard&&pressureWizard->isVisible());pressureWizard->findChild<QDoubleSpinBox*>("sensorWizardValue0")->setValue(.5);pressureWizard->findChild<QDoubleSpinBox*>("sensorWizardValue2")->setValue(4.5);pressureWizard->findChild<QDoubleSpinBox*>("sensorWizardValue3")->setValue(300);pressureWizard->findChild<QPushButton*>("sensorWizardOk")->click();CHECK(!pressureWizard->isVisible());
    CHECK(project->capture(error)["sensors"].toObject()["Fuel pressure"].toObject()["volts"].toArray()==QJsonArray({.5,4.5}));
    auto *firing=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QWidget*>("ignition.firing"));CHECK(firing);CHECK(firing->findChild<QTableWidget*>("engineProfileAssignments")->isColumnHidden(1)&&firing->findChild<QTableWidget*>("engineProfileAssignments")->isColumnHidden(2));firing->findChild<QDoubleSpinBox*>("cylinders")->setValue(6);
    const auto profileBeforeConnection=firing->editorState();
    bool foundInjectorConnection=false;
    for(int row=0;row<ioTable->rowCount();++row)if(ioTable->item(row,0)->text()=="Injector — cylinder 1"){
        qobject_cast<QPushButton*>(ioTable->cellWidget(row,2))->click();
        auto *owner=window.findChild<QMdiArea*>()->activeSubWindow()->widget();
        auto *connection=owner->findChild<QComboBox*>("connection:"+ioTable->item(row,0)->text());CHECK(connection);
        CHECK(connection->isEnabled()&&connection->itemText(0)=="No pin selected"); // Local wiring edits remain available offline.
        CHECK(!owner->findChild<QPushButton*>("engineProfileWrite")->isEnabled());
        connection->setCurrentIndex(1);
        CHECK(QMetaObject::invokeMethod(connection,"activated",Qt::DirectConnection,Q_ARG(int,1)));
        CHECK(firing->editorState()["engineProfile"].toObject()["cylinders"].toArray()[0].toObject()["injector"].toInt()==0);
        openSensor("io.configuration");centralIo->refresh();ioTable->setCurrentCell(row,0);app.processEvents();
        CHECK(connectorTabs->currentIndex()==1);
        auto *outputPhoto=dynamic_cast<tunuino::ProteusConnectorPhoto*>(connectorTabs->currentWidget());
        CHECK(outputPhoto&&outputPhoto->highlighted().contains(3));
        CHECK(pinTable->item(2,3)->text().contains("Injector"));
        const auto beforePhotoClick=project->capture(error);
        QTest::mouseClick(outputPhoto,Qt::LeftButton,Qt::NoModifier,outputPhoto->pinCenter(3).toPoint());
        CHECK(ioTable->currentRow()==row&&project->capture(error)==beforePhotoClick);
        if(!qEnvironmentVariable("TUNUINO_IO_PREVIEW").isEmpty()) CHECK(centralIo->grab().save(qEnvironmentVariable("TUNUINO_IO_PREVIEW")+"-linked.png"));

        CHECK(firing->restoreEditor(profileBeforeConnection,true,error));
        foundInjectorConnection=true;
    }
    CHECK(foundInjectorConnection);

    auto *tree=window.findChild<QTreeWidget*>("MainNavigation");CHECK(tree);QTreeWidgetItemIterator it(tree);while(*it){if((*it)->data(0,Qt::UserRole+1).toString()=="ignition.firing"){tree->itemClicked(*it,0);break;}++it;}app.processEvents();CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle()=="Ignition - Firing order");
    auto data=project->capture(error);CHECK(!data.isEmpty());auto tables=data["tables"].toObject();for(const auto &name:{"fuel","ignition","afr"}){auto t=tables[name].toObject();auto rows=t["cells"].toArray(),row=rows[0].toArray();row[0]=QString(name)=="fuel"?123.45:QString(name)=="ignition"?-12.34:12.8;rows[0]=row;t["cells"]=rows;tables[name]=t;}data["tables"]=tables;
    auto parameters=data["parameters"].toObject();auto general=parameters["fuel.general"].toObject(),values=general["values"].toObject();values["requiredFuel"]=6.75;general["values"]=values;parameters["fuel.general"]=general;data["parameters"]=parameters;data["service"]=QJsonObject{{"comment","Full six-cylinder map"}};
    {
        CHECK(!data.contains("controls"));
        auto *cell=window.findChild<QLineEdit*>("f4_boostTableOpenLoop.0.0");
        auto *mode=window.findChild<QComboBox*>("f4_idleMode");
        CHECK(mode && cell);
        auto *gear=window.findChild<QLineEdit*>("f4_gearRatio10");
        auto *wheel=window.findChild<QLineEdit*>("f4_front2");
        auto *slip=window.findChild<QLineEdit*>("f4_tractionControlEtbDrop.5.5");
        auto *target=window.findChild<QLineEdit*>("f4_targetSlip.7.7");
        auto *distance=window.findChild<QComboBox*>("f4_distanceReset");
        auto *limit=window.findChild<QLineEdit*>("f4_switchedLimit1");
        CHECK(gear && wheel && slip && target && distance && limit);
        auto *rolling=window.findChild<QComboBox*>("f4_rollingMode");
        auto *power=window.findChild<QLineEdit*>("f4_timerPause");
        CHECK(rolling && power);rolling->setCurrentIndex(1);power->setText("12.5");
        target->setText("7.5");distance->setCurrentIndex(2);limit->setText("85");
        gear->setText("0.85");wheel->setText("1985.2");slip->setText("-5");
        mode->setCurrentIndex(1);cell->setText("12,5");
        const auto edited=project->capture(error);CHECK(edited.contains("controls"));
        CHECK(edited["pages"]==data["pages"]);
        auto controlPath=temp.filePath("native-controls.tnproj");
        CHECK(project->save(controlPath,error));
        CHECK(project->apply(data,error));
        CHECK(cell->text().isEmpty() && mode->currentIndex()==0);
        CHECK(project->open(controlPath,error));
        CHECK(cell->text()=="12.5" && mode->currentIndex()==1);
        CHECK(rolling->currentIndex()==1 && power->text()=="12.50");
        CHECK(target->text()=="7.50" && distance->currentIndex()==2 && limit->text()=="85.00");
        CHECK(gear->text()=="0.85" && wheel->text()=="1985.2" && slip->text()=="-5");
        CHECK(project->capture(error)==edited);
        auto invalid=edited;
        invalid["controls"]=QJsonObject{{"boost",QJsonObject{{"boostTableOpenLoop.0.0",101}}}};
        CHECK(!project->apply(invalid,error));
        CHECK(project->capture(error)==edited);
        CHECK(project->apply(data,error));
        CHECK(cell->text().isEmpty() && mode->currentIndex()==0);
    }
    CHECK(project->apply(data,error));CHECK(project->capture(error)==data);const auto path=temp.path()+"/whole.tnproj";CHECK(project->save(path,error));QFile file(path);CHECK(file.open(QIODevice::ReadOnly));const auto saved=file.readAll();file.close();
    firing->findChild<QDoubleSpinBox*>("cylinders")->setValue(2);CHECK(project->capture(error)!=data);CHECK(project->open(path,error));CHECK(firing->findChild<QDoubleSpinBox*>("cylinders")->value()==6);CHECK(project->capture(error)==data);
    auto bad=data;auto sensors=bad["sensors"].toObject(),tps=sensors["TPS"].toObject();tps["input"]=99;sensors["TPS"]=tps;bad["sensors"]=sensors;const auto corrupt=temp.path()+"/invalid.tnproj";QFile invalid(corrupt);CHECK(invalid.open(QIODevice::WriteOnly));invalid.write(tunuino::MapProject::encode(bad,error));invalid.close();CHECK(!project->open(corrupt,error));CHECK(project->capture(error)==data);
    checkpoint("project round-trip complete; open save dialog");
    auto *save=window.findChild<QAction*>("fileSaveMap");CHECK(save);CHECK(save->text()=="Save Project as...");CHECK(window.findChild<QAction*>("fileOpenMap")->text()=="Open Project...");CHECK(save->shortcut()==QKeySequence::Save);bool dialogChecked=false;
    QTimer::singleShot(100,[&]{for(auto *widget:QApplication::topLevelWidgets())if(auto *dialog=qobject_cast<QFileDialog*>(widget)){CHECK(dialog->nameFilters()==QStringList{"Tunuino project (*.tnproj)"});CHECK(dialog->defaultSuffix()=="tnproj");CHECK(dialog->selectedFiles().value(0).endsWith(".tnproj"));CHECK(!dialog->selectedFiles().value(0).contains("fuel.json"));dialogChecked=true;dialog->reject();}});save->trigger();CHECK(dialogChecked);
    checkpoint("save dialog closed; caption controls");
    auto *mdi=window.findChild<QMdiArea*>();QMdiSubWindow *sub=nullptr;for(auto *candidate:mdi->subWindowList())if(candidate->widget()==firing)sub=candidate;CHECK(sub);sub->showNormal();mdi->setActiveSubWindow(sub);app.processEvents();
    CHECK(sub->windowFlags().testFlag(Qt::FramelessWindowHint));
    CHECK(sub->pos()==QPoint(0,0));
    CHECK(sub->width()>=mdi->viewport()->width() && sub->height()>=mdi->viewport()->height());
    CHECK(!firing->findChild<QTableWidget*>("parameters")->showGrid());
    CHECK(!firing->findChild<QToolBar*>());
    auto *engineHeading=firing->findChild<QLabel*>("parameterSection");
    auto *orderPanel=firing->findChild<QWidget*>("parameterPanel");
    CHECK(engineHeading && orderPanel && engineHeading->actions().size()==4);
    CHECK(engineHeading->y()<16 && orderPanel->y()<=engineHeading->geometry().bottom()+10);
    CHECK(firing->findChild<QDoubleSpinBox*>("cylinders")->value()==6);
    checkpoint("integrated crankshaft tabs");
    CHECK(!window.findChild<QDialog*>("triggerPresetDialog"));
    QStringList crankEntries;
    for(QTreeWidgetItemIterator it(tree);*it;++it){
        const auto key=(*it)->data(0,Qt::UserRole+1).toString();
        if(key=="ignition.primary"||key=="inputs.primary"||key=="ignition.wizard") crankEntries<<(*it)->text(0);
    }
    CHECK(crankEntries==QStringList{"Crankshaft trigger"});
    openSensor("ignition.primary");
    CHECK(mdi->activeSubWindow()==crankWindow&&crankTabs->currentWidget()==primary);
    CHECK(!crankTabs->cornerWidget() && !crankTabs->findChild<QPushButton*>("crankTriggerPresets"));
    CHECK(crankTabs->count()==3);
    const auto beforePreset=project->capture(error);
    QJsonObject beforeOrder,expected;
    CHECK(tunuino::TriggerPresets::apply(beforePreset,1,tunuino::TriggerPresets::Primary,beforeOrder,error));
    CHECK(tunuino::TriggerPresets::apply(beforeOrder,0,tunuino::TriggerPresets::Firing,expected,error));
    CHECK(project->capture(error)==beforePreset);
    const auto engine=expected["parameters"].toObject()["ignition.firing"].toObject()["engineProfile"].toObject();CHECK(engine["order"].toArray()==QJsonArray({0,4,2,5,1,3}));CHECK(expected["pages"]==beforePreset["pages"]);
    const auto afterPreset=project->capture(error);CHECK(!tunuino::TriggerPresets::apply(afterPreset,0,tunuino::TriggerPresets::Secondary,expected,error));CHECK(project->capture(error)==afterPreset);
    const auto beforePressureWizard=project->capture(error);openSensor("sensorwizard:Pressure");pressureWizard->findChild<QComboBox*>("pressureWizardTarget")->setCurrentIndex(1);pressureWizard->findChild<QDoubleSpinBox*>("sensorWizardValue3")->setValue(1000);pressureWizard->findChild<QPushButton*>("sensorWizardOk")->click();CHECK(!pressureWizard->isVisible());const auto pressureDraft=project->capture(error);CHECK(pressureDraft["pages"]==beforePressureWizard["pages"]&&pressureDraft["parameters"]==beforePressureWizard["parameters"]);CHECK(pressureDraft["sensors"].toObject()["Oil pressure"].toObject()["values"].toArray()==QJsonArray({0,1000}));
    auto legacy=pressureDraft;auto six=legacy["sensors"].toObject();six.remove("Fuel pressure");six.remove("Oil pressure");legacy["sensors"]=six;CHECK(project->apply(legacy,error));const auto upgraded=project->capture(error);auto eight=upgraded["sensors"].toObject();CHECK(eight.size()==8);CHECK(eight["Fuel pressure"].toObject()["input"]==0&&eight["Oil pressure"].toObject()["input"]==0);eight.remove("Fuel pressure");eight.remove("Oil pressure");CHECK(eight==six&&upgraded["pages"]==legacy["pages"]);
    auto oldInputs=project->capture(error);auto oldParameters=oldInputs["parameters"].toObject();oldParameters.remove("inputs.analog");oldParameters.remove("inputs.primary");oldParameters.remove("inputs.cam1");oldParameters.remove("inputs.cam2");oldParameters.remove("inputs.pressure");oldParameters.remove("inputs.vss");oldParameters.remove("speed.vehicle");oldInputs["parameters"]=oldParameters;CHECK(project->apply(oldInputs,error));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.analog"));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.primary"));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.cam1"));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.cam2"));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.pressure"));CHECK(project->capture(error)["parameters"].toObject().contains("inputs.vss"));CHECK(project->capture(error)["parameters"].toObject().contains("speed.vehicle"));
    auto badInputs=project->capture(error);auto badPages=badInputs["pages"].toObject();auto badHeader=QByteArray::fromHex(badPages["header"].toString().toLatin1());badHeader[70]=2;badPages["header"]=QString::fromLatin1(badHeader.toHex());badInputs["pages"]=badPages;CHECK(!project->apply(badInputs,error));
    auto badPrimaryProject=project->capture(error);auto primaryPages=badPrimaryProject["pages"].toObject();auto primaryBytes=QByteArray::fromHex(primaryPages["header"].toString().toLatin1());primaryBytes[5]=2;primaryPages["header"]=QString::fromLatin1(primaryBytes.toHex());badPrimaryProject["pages"]=primaryPages;CHECK(!project->apply(badPrimaryProject,error));
    auto badCamProject=project->capture(error);auto camPages=badCamProject["pages"].toObject();auto camBytes=QByteArray::fromHex(camPages["header"].toString().toLatin1());camBytes[98]=2;camPages["header"]=QString::fromLatin1(camBytes.toHex());badCamProject["pages"]=camPages;CHECK(!project->apply(badCamProject,error));
    auto badVssProject=project->capture(error);auto vssPages=badVssProject["pages"].toObject();auto vssBytes=QByteArray::fromHex(vssPages["header"].toString().toLatin1());vssBytes[82]=2;vssPages["header"]=QString::fromLatin1(vssBytes.toHex());badVssProject["pages"]=vssPages;CHECK(!project->apply(badVssProject,error));
    auto badCam2Project=project->capture(error);const auto beforeBadCam2=badCam2Project;auto cam2Pages=badCam2Project["pages"].toObject();auto cam2Bytes=QByteArray::fromHex(cam2Pages["header"].toString().toLatin1());cam2Bytes[57]=2;cam2Pages["header"]=QString::fromLatin1(cam2Bytes.toHex());badCam2Project["pages"]=cam2Pages;CHECK(!project->apply(badCam2Project,error));CHECK(project->capture(error)==beforeBadCam2);
    auto *dbwSetup=dynamic_cast<tunuino::DbwWidget*>(window.findChild<QWidget*>("dbwSignalSetup"));CHECK(dbwSetup && dbwSetup->isHidden());
    CHECK(dbwSetup->findChild<QComboBox*>("dbwInput0")->count()==2);CHECK(!dbwSetup->findChild<QAction*>("dbwCaptureRest")->isEnabled());
    const auto dbwOriginal=project->capture(error);auto withDbw=dbwOriginal;auto dbwState=withDbw["dbw"].toObject();auto dbwRows=dbwState["signals"].toArray();auto dbwRow=dbwRows[0].toObject();dbwRow["input"]=9;dbwRow["rest"]=.5;dbwRow["full"]=4.5;dbwRows[0]=dbwRow;dbwState["signals"]=dbwRows;withDbw["dbw"]=dbwState;
    CHECK(project->applyEdits(withDbw,error));CHECK(project->capture(error)["dbw"]==dbwState);CHECK(project->capture(error)["pages"]==dbwOriginal["pages"]);
    CHECK(dbwSetup->findChild<QComboBox*>("dbwInput0")->count()==3&&dbwSetup->findChild<QComboBox*>("dbwInput0")->currentData()==9);
    auto badDbw=withDbw;auto badDbwState=dbwState;badDbwState["disagreement"]=50;badDbw["dbw"]=badDbwState;CHECK(!project->apply(badDbw,error));CHECK(project->capture(error)["dbw"]==dbwState);
    CHECK(!project->applyEdits(badDbw,error));CHECK(project->capture(error)["dbw"]==dbwState);
    CHECK(project->save(temp.filePath("dbw.tnproj"),error));CHECK(project->applyEdits(dbwOriginal,error));CHECK(project->open(temp.filePath("dbw.tnproj"),error));CHECK(project->capture(error)["dbw"]==dbwState);
    auto legacyDbw=project->capture(error);legacyDbw.remove("dbw");CHECK(project->apply(legacyDbw,error));CHECK(project->capture(error)["dbw"]==tunuino::DbwSignals::defaults());
    CHECK(project->apply(dbwOriginal,error));
    openSensor("vtec.setup");auto *vtecPanel=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());CHECK(vtecPanel&&vtecPanel->block().page==6);CHECK(!vtecPanel->findChild<QCheckBox*>("enabled")->isChecked());CHECK(vtecPanel->findChild<QComboBox*>("output")->count()==2);CHECK(vtecPanel->findChild<QTableWidget*>("parameters")->isRowHidden(1));
    const auto vtecBeforeAssignment=vtecPanel->editorState();
    bool foundVtecConnection=false;
    for(int row=0;row<ioTable->rowCount();++row)if(ioTable->item(row,0)->text()=="VTEC solenoid"){
        qobject_cast<QPushButton*>(ioTable->cellWidget(row,2))->click();
        auto *owner=window.findChild<QMdiArea*>()->activeSubWindow()->widget();
        auto *connection=owner->findChild<QComboBox*>("connection:"+ioTable->item(row,0)->text());CHECK(connection);
        connection->setCurrentIndex(1);
        CHECK(QMetaObject::invokeMethod(connection,"activated",Qt::DirectConnection,Q_ARG(int,1)));
        CHECK(vtecPanel->editorState()["values"].toObject()["output"].toInt()==1);
        CHECK(vtecPanel->findChild<QTableWidget*>("parameters")->isRowHidden(1));
        CHECK(vtecPanel->restoreEditor(vtecBeforeAssignment,true,error));
        foundVtecConnection=true;
    }
    CHECK(foundVtecConnection);
    if(!qEnvironmentVariable("TUNUINO_VTEC_UI_PREVIEW").isEmpty()){
        app.processEvents();
        CHECK(vtecPanel->grab().save(qEnvironmentVariable("TUNUINO_VTEC_UI_PREVIEW")));
    }
    openSensor("vtec.monitor");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->widget()->objectName()=="vtecMonitor");
    const auto vtecBase=project->capture(error);auto legacyVtec=vtecBase;auto legacyVtecParams=legacyVtec["parameters"].toObject();legacyVtecParams.remove("vtec.setup");legacyVtec["parameters"]=legacyVtecParams;CHECK(project->apply(legacyVtec,error));CHECK(project->capture(error)["parameters"].toObject()["vtec.setup"].toObject()["values"].toObject()["enabled"]==0);
    CHECK(project->capture(error)["pages"]==vtecBase["pages"]);CHECK(project->apply(vtecBase,error));
    openSensor("vvt.parameters");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->widget()->findChild<QAction*>("vvtCaptureReference"));
    openSensor("vvt.parameters");auto *vvtActuator=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());CHECK(vvtActuator&&vvtActuator->block().key=="vvt.parameters"&&vvtActuator->findChild<QComboBox*>("enabled")->currentIndex()==0);for(int row=0;row<vvtActuator->block().fields.size();++row)if(vvtActuator->block().fields[row].key=="output"){
        auto *grid=vvtActuator->findChild<QTableWidget*>("parameters");
        CHECK(grid->isRowHidden(row));
        vvtActuator->findChild<QToolButton*>("vvtAdvanced")->setChecked(true);
        CHECK(grid->isRowHidden(row));
    }
    openSensor("vvt.monitor");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->widget()->objectName()=="vvtMonitor");
    openSensor("vvt.table");auto *vvtTargetWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(vvtTargetWindow&&vvtTargetWindow->windowTitle()=="CAM 1 - CAM1 angle 1 [°]");
    auto *vvtCells=window.findChild<QTableWidget*>("vvtTargetTable");auto *vvtRpm=window.findChild<QTableWidget*>("vvtTargetRpm");CHECK(vvtCells&&vvtRpm&&vvtCells->rowCount()==16&&vvtCells->columnCount()==16);vvtCells->item(0,0)->setText("-12.34");vvtRpm->item(0,0)->setText("501");
    auto vvtDraft=project->capture(error);CHECK(vvtDraft["tables"].toObject()["vvt"].toObject()["cells"].toArray()[0].toArray()[0].toDouble()==-12.34);CHECK(project->apply(vvtDraft,error));CHECK(project->capture(error)==vvtDraft);
    auto oldVvtMap=vvtDraft;auto oldTables=oldVvtMap["tables"].toObject();oldTables.remove("vvt");oldTables.remove("vvt2");oldVvtMap["tables"]=oldTables;CHECK(project->apply(oldVvtMap,error));CHECK(project->capture(error)["tables"].toObject()["vvt"]==tunuino::MapProject::vvtTableState());
    CHECK(project->apply(vvtDraft,error));
    if(!qEnvironmentVariable("TUNUINO_VVT_MAP_PREVIEW").isEmpty()){vvtTargetWindow->resize(900,620);vvtTargetWindow->move(0,0);app.processEvents();vvtTargetWindow->grab().save(qEnvironmentVariable("TUNUINO_VVT_MAP_PREVIEW"));vvtTargetWindow->resize(620,450);app.processEvents();vvtTargetWindow->grab().save(qEnvironmentVariable("TUNUINO_VVT_MAP_PREVIEW")+"-small.png");}
    auto *vvtSplit=window.findChild<QSplitter*>("cam1Angle1Split");CHECK(vvtSplit&&vvtSplit->count()==2&&!vvtSplit->widget(0)->isHidden()&&!vvtSplit->widget(1)->isHidden());
    openSensor("vvt.table2");auto *secondWindow=window.findChild<QMdiArea*>()->activeSubWindow();CHECK(secondWindow->windowTitle()=="CAM 1 - CAM1 angle 2 [°]");auto *secondCells=window.findChild<QTableWidget*>("vvtTargetTable2");CHECK(secondCells&&secondCells!=vvtCells);secondCells->item(0,0)->setText("15.67");const auto twoTables=project->capture(error);CHECK(twoTables["tables"].toObject()["vvt2"].toObject()["cells"].toArray()[0].toArray()[0].toDouble()==15.67&&twoTables["tables"].toObject()["vvt"]==vvtDraft["tables"].toObject()["vvt"]);CHECK(project->apply(twoTables,error));
    openSensor("vvt.cam2.parameters");auto *cam2Control=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());CHECK(cam2Control&&cam2Control->block().page==9);CHECK(cam2Control->findChild<QAction*>("vvtCaptureReference"));
    for(int row=0;row<cam2Control->block().fields.size();++row)if(cam2Control->block().fields[row].key=="output"){cam2Control->findChild<QToolButton*>("vvtAdvanced")->setChecked(true);CHECK(cam2Control->findChild<QTableWidget*>("parameters")->isRowHidden(row));}
    openSensor("vvt.cam2.pid");CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->widget()->objectName()=="vvt.cam2.pid");
    for(const auto &key:{"vvt.cam2.table","vvt.cam2.table2"}){openSensor(key);CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle().startsWith("CAM 2 -"));}
    auto *cam2First=window.findChild<QTableWidget*>("cam2TargetTable"),*cam2Second=window.findChild<QTableWidget*>("cam2TargetTable2");CHECK(cam2First&&cam2Second&&cam2First!=cam2Second&&cam2First!=vvtCells);cam2First->item(0,0)->setText("18.25");cam2Second->item(0,0)->setText("-3.50");
    const auto fourCams=project->capture(error);CHECK(fourCams["tables"].toObject()["cam2Target1"].toObject()["cells"].toArray()[0].toArray()[0].toDouble()==18.25);CHECK(fourCams["tables"].toObject()["cam2Target2"].toObject()["cells"].toArray()[0].toArray()[0].toDouble()==-3.5);CHECK(project->apply(fourCams,error)&&project->capture(error)==fourCams);
    CHECK(project->save(temp.path()+"/dual-cam.tnproj",error));cam2First->item(0,0)->setText("0.00");CHECK(project->open(temp.path()+"/dual-cam.tnproj",error)&&project->capture(error)==fourCams);
    for(const auto &key:{"inputs.cam1.pulses","inputs.cam2.signal","vvt.cam2.monitor"}){openSensor(key);CHECK(window.findChild<QMdiArea*>()->activeSubWindow());}
    const auto cam2Preview=qEnvironmentVariable("TUNUINO_CAM2_UI_PREVIEW");if(!cam2Preview.isEmpty()){
        openSensor("vvt.cam2.parameters");auto *w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(680,660);app.processEvents();CHECK(w->grab().save(cam2Preview+"-parameters.png"));
        openSensor("vvt.cam2.pid");w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(620,390);app.processEvents();CHECK(w->grab().save(cam2Preview+"-pid.png"));
        openSensor("vvt.cam2.table");w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(900,540);app.processEvents();CHECK(w->grab().save(cam2Preview+"-table.png"));
        CHECK(window.grab().save(cam2Preview+"-workspace.png"));
    }
    for(int channel=1;channel<=2;++channel){const QString prefix=QString("etb.%1.").arg(channel);for(const auto &key:{"setup","sensors","pid","autotune"}){openSensor(prefix+key);CHECK(window.findChild<QMdiArea*>()->activeSubWindow()->windowTitle().startsWith(QString("ETB %1").arg(channel)));}
        openSensor(prefix+"setup");auto *panel=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());CHECK(panel&&panel->block().page==12);for(int row=0;row<panel->block().fields.size();++row)if(panel->block().fields[row].key=="bridge")CHECK(panel->findChild<QTableWidget*>("parameters")->isRowHidden(row));
        openSensor(prefix+"sensors");panel=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());CHECK(panel);for(int row=0;row<panel->block().fields.size();++row)if(panel->block().fields[row].key.startsWith("input"))CHECK(panel->findChild<QTableWidget*>("parameters")->isRowHidden(row));CHECK(panel->findChild<QAction*>("etbCaptureRest")&&panel->findChild<QAction*>("etbCaptureFull"));
        openSensor(prefix+"pid");panel=dynamic_cast<tunuino::ParameterWidget*>(window.findChild<QMdiArea*>()->activeSubWindow()->widget());panel->findChild<QDoubleSpinBox*>("kp")->setValue(channel==1?.65:.85);
    }
    const auto etbProject=project->capture(error);CHECK(etbProject["parameters"].toObject()["etb.1.pid"].toObject()["values"].toObject()["kp"].toDouble()==.65);CHECK(etbProject["parameters"].toObject()["etb.2.pid"].toObject()["values"].toObject()["kp"].toDouble()==.85);CHECK(project->save(temp.path()+"/etb.tnproj",error)&&project->open(temp.path()+"/etb.tnproj",error)&&project->capture(error)==etbProject);
    const auto etbPreview=qEnvironmentVariable("TUNUINO_ETB_UI_PREVIEW");if(!etbPreview.isEmpty()){
        for(const auto &key:{"setup","sensors","pid","autotune"}){openSensor(QString("etb.1.")+key);auto *w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(QString(key)=="autotune"?850:650,QString(key)=="autotune"?500:QString(key)=="setup"?590:420);app.processEvents();CHECK(w->grab().save(etbPreview+"-"+key+".png"));}
        for(int i=0;i<sensorTree->topLevelItemCount();++i){auto *root=sensorTree->topLevelItem(i);root->setExpanded(root->text(0)=="ETB");if(root->text(0)=="ETB")for(int j=0;j<root->childCount();++j)root->child(j)->setExpanded(true);}app.processEvents();CHECK(window.grab().save(etbPreview+"-workspace.png"));
    }
    if(!qEnvironmentVariable("TUNUINO_CAM_REFERENCE_PREVIEW").isEmpty()){openSensor("vvt.parameters");auto *w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(620,620);app.processEvents();w->grab().save(qEnvironmentVariable("TUNUINO_CAM_REFERENCE_PREVIEW")+"-parameters.png");openSensor("vvt.pid");w=window.findChild<QMdiArea*>()->activeSubWindow();w->resize(620,390);app.processEvents();w->grab().save(qEnvironmentVariable("TUNUINO_CAM_REFERENCE_PREVIEW")+"-pid.png");openSensor("vvt.table");vvtTargetWindow->resize(1000,540);app.processEvents();vvtTargetWindow->grab().save(qEnvironmentVariable("TUNUINO_CAM_REFERENCE_PREVIEW")+"-table.png");}
    const auto beforeVvt=project->capture(error);auto legacyVvt=beforeVvt;auto legacyVvtParams=legacyVvt["parameters"].toObject();for(const auto &key:legacyVvtParams.keys())if(key.startsWith("vvt."))legacyVvtParams.remove(key);legacyVvt["parameters"]=legacyVvtParams;CHECK(project->apply(legacyVvt,error));CHECK(project->capture(error)["pages"]==beforeVvt["pages"]);CHECK(project->capture(error)["parameters"].toObject()["vvt.parameters"].toObject()["values"].toObject()["enabled"]==0);CHECK(project->apply(beforeVvt,error));
    checkpoint("project validation complete; desktop and menus");
    // Reference menus operate on layout/history only; ECU/project data stays intact.
    CHECK(!window.findChild<QMenu*>("allConsoleMenus"));
    CHECK(!window.findChild<QToolButton*>("commandMenu"));
    auto *directHelp=window.findChild<QToolButton*>("commandHelp");
    CHECK(directHelp && !directHelp->menu());
    const auto menuItems=[&](const QString &name){QStringList labels;auto *menu=window.findChild<QMenu*>(name);CHECK(menu);for(auto *action:menu->actions())if(!action->isSeparator())labels<<action->text();return labels;};
    CHECK(menuItems("EditMenu")==QStringList({"Undo","Redo","Show undo list..","Show/hide Tree view panel","Show/hide Event log"}));CHECK(menuItems("WindowMenu")==QStringList({"Tile Horizontally","Tile Vertically","Next","Previous","Close all windows","Live"}));
    auto *liveSummaryDock=window.findChild<QDockWidget*>("LiveSummaryDock");
    CHECK(liveSummaryDock && !liveSummaryDock->isHidden());
    liveSummaryDock->toggleViewAction()->trigger();CHECK(liveSummaryDock->isHidden());
    liveSummaryDock->toggleViewAction()->trigger();CHECK(!liveSummaryDock->isHidden());
    auto *desktops=dynamic_cast<tunuino::DesktopController*>(window.findChild<QObject*>("desktopController"));CHECK(desktops);const auto projectBeforeMenus=project->capture(error);const auto originalLayout=desktops->document();CHECK(window.findChild<QTabBar*>("desktopTabs")->count()==6);CHECK(window.findChild<QAction*>("desktopNext")->shortcut()==QKeySequence("Ctrl+Shift+P"));
    auto legacyDesktopDocument=QJsonDocument::fromJson(originalLayout).object();
    auto legacyDesktops=legacyDesktopDocument["desktops"].toArray();
    legacyDesktops.append(QJsonObject{{"name","Extra 1"},{"windows",QJsonArray{}}});
    auto retainedDesktop=legacyDesktops[0].toObject();
    CHECK(!retainedDesktop["windows"].toArray().isEmpty());
    retainedDesktop["name"]="Extra 2";
    legacyDesktops.append(retainedDesktop);
    legacyDesktopDocument["desktops"]=legacyDesktops;
    legacyDesktopDocument["active"]=7;
    CHECK(desktops->applyDocument(QJsonDocument(legacyDesktopDocument).toJson(),error));
    CHECK(window.findChild<QTabBar*>("desktopTabs")->count()==7 && desktops->currentDesktop()==6);
    CHECK(desktops->applyDocument(originalLayout,error));
    auto *desktopKey=window.findChild<QAction*>("desktopSwitch0");desktopKey->setShortcut(QKeySequence("Ctrl+Alt+1"));desktops->store();window.findChild<QAction*>("desktopNext")->trigger();CHECK(window.findChild<QAction*>("desktopSwitch0")==desktopKey&&desktopKey->shortcut()==QKeySequence("Ctrl+Alt+1"));CHECK(desktops->currentDesktop()==1);for(auto *w:mdi->subWindowList())CHECK(w->isHidden());openSensor("ignition.firing");CHECK(firing->findChild<QDoubleSpinBox*>("cylinders")->value()==6);auto *deskWindow=mdi->activeSubWindow();deskWindow->setGeometry(25,30,680,500);const auto deskRect=deskWindow->geometry();window.findChild<QAction*>("desktopPrevious")->trigger();CHECK(desktops->currentDesktop()==0);window.findChild<QAction*>("desktopNext")->trigger();CHECK(deskWindow->geometry()==deskRect&&!deskWindow->isHidden());CHECK(project->capture(error)==projectBeforeMenus);
    CHECK(desktops->restore(error));CHECK(desktops->currentDesktop()==0);auto brokenLayout=QJsonDocument::fromJson(originalLayout).object();brokenLayout["active"]=99;CHECK(!desktops->applyDocument(QJsonDocument(brokenLayout).toJson(),error));CHECK(desktops->currentDesktop()==0);
    openSensor("ignition.firing");openSensor("inputs.primary");window.findChild<QAction*>("windowHorizontal")->trigger();CHECK(mdi->activeSubWindow()->width()>300);window.findChild<QAction*>("windowVertical")->trigger();CHECK(mdi->activeSubWindow()->height()>100);window.findChild<QAction*>("windowCloseAll")->trigger();for(auto *w:mdi->subWindowList())CHECK(w->isHidden());CHECK(project->capture(error)==projectBeforeMenus);
    auto *navDock=window.findChild<QDockWidget*>("NavigationDock");CHECK(navDock&&!navDock->isHidden());window.findChild<QAction*>("editTree")->trigger();CHECK(navDock->isHidden());CHECK(!navDock->isAncestorOf(startChoice));CHECK(!ecuSelection->isVisible());CHECK(cornerLogo->isVisibleTo(window.menuBar()));window.findChild<QAction*>("editTree")->trigger();CHECK(!navDock->isHidden());auto *events=window.findChild<QDockWidget*>("EventLogDock");window.findChild<QAction*>("editEvents")->trigger();CHECK(!events->isHidden());window.findChild<QAction*>("editEvents")->trigger();
    window.findChild<QAction*>("showPinout")->trigger();auto *helpBrowser=window.findChild<QTextBrowser*>("generalHelpBrowser");CHECK(helpBrowser&&helpBrowser->toPlainText().contains("J101 / 10")&&helpBrowser->toPlainText().contains("IGN12"));helpBrowser->window()->close();openSensor("ignition.firing");window.findChild<QAction*>("contextHelp")->trigger();CHECK(!window.findChild<QDockWidget*>("ContextHelpDock")->isHidden());window.findChild<QAction*>("contextHelp")->trigger();
    QMdiSubWindow *fuelWindow=nullptr;for(auto *w:mdi->subWindowList())if(w->windowTitle()=="Fuel Table")fuelWindow=w;CHECK(fuelWindow);fuelWindow->showNormal();mdi->setActiveSubWindow(fuelWindow);QTableWidget *fuelGrid=nullptr;for(auto *grid:fuelWindow->findChildren<QTableWidget*>())if(grid->rowCount()==16&&grid->columnCount()==16)fuelGrid=grid;CHECK(fuelGrid);const auto oldCell=fuelGrid->item(0,0)->text();fuelGrid->item(0,0)->setText("132.25");app.processEvents();QTest::qWait(180);auto *editUndo=window.findChild<QAction*>("editUndo");CHECK(editUndo&&editUndo->isEnabled());editUndo->trigger();CHECK(fuelGrid->item(0,0)->text()==oldCell);QTest::qWait(180);window.findChild<QAction*>("editRedo")->trigger();CHECK(fuelGrid->item(0,0)->text()=="132.25");window.findChild<QAction*>("editUndo")->trigger();window.findChild<QAction*>("editHistory")->trigger();CHECK(window.findChild<QDialog*>("undoHistoryDialog"));window.findChild<QDialog*>("undoHistoryDialog")->close();CHECK(project->capture(error)==projectBeforeMenus);CHECK(desktops->applyDocument(originalLayout,error));
    checkpoint("CAM sensitivity and monitors");
    auto *sensitivity=dynamic_cast<tunuino::SensitivityCurve*>(window.findChild<QWidget*>("cam1Sensitivity"));CHECK(sensitivity && sensitivity->isHidden());auto curveProject=project->capture(error);const auto oldPages=curveProject["pages"];auto curve=sensitivity->state();auto volts=curve["volts"].toArray();volts[1]=.60;curve["volts"]=volts;CHECK(sensitivity->restore(curve,true,error));auto changedCurve=project->capture(error);CHECK(changedCurve["pages"]==oldPages&&changedCurve["curves"]!=curveProject["curves"]);CHECK(project->apply(curveProject,error));CHECK(sensitivity->state()["volts"].toArray()[1].toDouble()==.53);auto invalidCurve=curve;auto invalidRpm=curve["rpm"].toArray();invalidRpm[1]=750;invalidCurve["rpm"]=invalidRpm;CHECK(!sensitivity->restore(invalidCurve,true,error));
    openSensor("inputs.cam1.monitor");CHECK(mdi->activeSubWindow()->windowTitle()=="CAM 1 - Signal and phase");openSensor("inputs.pressure.monitor");CHECK(mdi->activeSubWindow()->windowTitle()=="Pressure sensors");
    CHECK(!window.findChild<QToolBar*>("MainToolbar"));
    auto *shelf=window.findChild<QWidget*>("TelemetryShelf");
    CHECK(shelf && shelf->findChild<QTabBar*>("desktopTabs") && shelf->findChild<QLineEdit*>("channelFilter"));
    auto *barCommands=window.menuBar()->cornerWidget(Qt::TopLeftCorner);
    CHECK(barCommands && barCommands->findChild<QPushButton*>("EcuConnectionBadge"));
    CHECK(window.menuBar()->actions().isEmpty());
    for(const auto &name:QStringList{"onlineSwitch","commandOpen","commandSave","commandCompare","commandLogs"}){
        auto *button=barCommands->findChild<QToolButton*>(name);
        CHECK(button && button->isVisible() && !button->icon().isNull());
    }
    const QStringList commands=QStringList({"Write to ECU","Open Project...","Save Project as...","Restore desktops","Store desktops","Test outputs","Show assigned outputs","Show assigned inputs","Customize keys","Navigation sections...","Logbook","Autotune","General options","Scope","Graph Log","Tune Display"});
    for(const auto &name:commands){
        QAction *command=nullptr;
        for(auto *group:window.findChildren<QMenu*>())
            for(auto *action:group->actions())if(action->text()==name)command=action;
        CHECK(command);
        if(name=="Write to ECU")CHECK(!command->isEnabled());
    }
    checkpoint("general options persistence");
    tunuino::GeneralOptionsDialog optionsDialog(&window);CHECK(!optionsDialog.findChild<QPushButton*>("Monitors and panels..."));CHECK(optionsDialog.findChild<QComboBox*>("appearance")&&optionsDialog.findChild<QComboBox*>("gaugeType"));CHECK(!optionsDialog.findChild<QComboBox*>("rtaAlgorithm")&&!optionsDialog.findChild<QCheckBox*>("loadY"));CHECK(!optionsDialog.findChild<QCheckBox*>("toolbar"));optionsDialog.findChild<QComboBox*>("gaugeType")->setCurrentIndex(2);optionsDialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();CHECK(tunuino::option("gaugeType",1)==2);QSettings().setValue("general/toolbar",true);QSettings().setValue("general/gaugeType",0);
    if(!qEnvironmentVariable("TUNUINO_OPTIONS_PREVIEW").isEmpty()){tunuino::GeneralOptionsDialog optionsPreview;optionsPreview.resize(590,1040);optionsPreview.show();app.processEvents();CHECK(optionsPreview.grab().save(qEnvironmentVariable("TUNUINO_OPTIONS_PREVIEW")+"-options.png"));optionsPreview.hide();tunuino::SensitivityCurve curvePreview;CHECK(curvePreview.restore(sensitivity->state(),true,error));curvePreview.resize(800,410);curvePreview.show();app.processEvents();CHECK(curvePreview.grab().save(qEnvironmentVariable("TUNUINO_OPTIONS_PREVIEW")+"-sensitivity.png"));}
    checkpoint("general options menu without legacy toolbar");
    QAction *generalAction=nullptr;for(auto *action:window.findChildren<QAction*>())if(action->text()=="General options")generalAction=action;CHECK(generalAction);QTimer::singleShot(0,&window,[&]{auto *dialog=dynamic_cast<tunuino::GeneralOptionsDialog*>(QApplication::activeModalWidget());CHECK(dialog);CHECK(!dialog->findChild<QCheckBox*>("toolbar"));dialog->findChild<QDoubleSpinBox*>("panelSize")->setValue(310);dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();});generalAction->trigger();
    CHECK(!window.findChild<QToolBar*>("MainToolbar"));
    CHECK(tunuino::option("panelSize",297)==310);
    // Fueling always offers parameters first; Cancel and OK both reveal the review.
    auto *learner=window.findChild<QWidget*>("autotuneReview");CHECK(learner);QMdiSubWindow *learnerWindow=nullptr;for(auto *w:mdi->subWindowList())if(w->widget()==learner)learnerWindow=w;CHECK(learnerWindow);learnerWindow->hide();
    for(bool accept:{false,true}){QTimer::singleShot(0,&window,[&,accept]{auto *dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());CHECK(dialog&&dialog->objectName()=="autotuneSetup");dialog->findChild<QDialogButtonBox*>()->button(accept?QDialogButtonBox::Ok:QDialogButtonBox::Cancel)->click();});QTreeWidgetItemIterator entry(tree);bool opened=false;while(*entry){if((*entry)->text(0)=="Autotune"&&(*entry)->parent()&&(*entry)->parent()->text(0)=="Fueling"){tree->itemClicked(*entry,0);opened=true;break;}++entry;}CHECK(opened&&learnerWindow->isVisible()&&mdi->activeSubWindow()==learnerWindow&&learnerWindow->windowTitle()=="Autotune - PROPOSED VE");learnerWindow->hide();}
    CHECK(project->capture(error)==curveProject);CHECK(!learner->findChild<QAction*>("autotuneApply100")->isEnabled());
    checkpoint("project comparator and analysis navigation");
    openSensor("analysis.text");CHECK(mdi->activeSubWindow()->windowTitle()=="Text Log");openSensor("analysis.scatter");CHECK(mdi->activeSubWindow()->windowTitle()=="Scatter Plot");
    window.findChild<QAction*>("fileCompareProject")->trigger();CHECK(mdi->activeSubWindow()->windowTitle()=="Project Comparator");auto *comparator=dynamic_cast<tunuino::ProjectComparator*>(window.findChild<QWidget*>("projectComparator"));CHECK(comparator);
    const auto compareBase=project->capture(error);auto source=compareBase;auto sourceTables=source["tables"].toObject(),sourceFuel=sourceTables["fuel"].toObject();auto sourceRows=sourceFuel["cells"].toArray(),sourceRow=sourceRows[0].toArray();sourceRow[0]=141.25;sourceRows[0]=sourceRow;sourceFuel["cells"]=sourceRows;sourceTables["fuel"]=sourceFuel;source["tables"]=sourceTables;source["service"]=QJsonObject{{"comment","Comparator import"}};auto sourceParams=source["parameters"].toObject(),sourceGeneral=sourceParams["fuel.general"].toObject(),sourceValues=sourceGeneral["values"].toObject();sourceValues["requiredFuel"]=7.;sourceGeneral["values"]=sourceValues;sourceParams["fuel.general"]=sourceGeneral;source["parameters"]=sourceParams;
    QFile compareFile(temp.path()+"/compare.tnproj");CHECK(compareFile.open(QIODevice::WriteOnly));compareFile.write(tunuino::MapProject::encode(source,error));compareFile.close();CHECK(comparator->load(compareFile.fileName(),error));auto *compTables=comparator->findChild<QTableWidget*>("compareTables"),*compVars=comparator->findChild<QTableWidget*>("compareVariables");CHECK(compTables->rowCount()==1&&compVars->rowCount()==2);compTables->selectRow(0);CHECK(comparator->applySelected(error));auto afterTable=project->capture(error);CHECK(afterTable["tables"]==source["tables"]&&afterTable["pages"]==compareBase["pages"]&&afterTable["parameters"]==compareBase["parameters"]&&afterTable["service"]==compareBase["service"]);
    compVars->selectAll();auto manual=afterTable;manual["service"]=QJsonObject{{"comment","Manual local edit"}};CHECK(project->applyEdits(manual,error));CHECK(!comparator->applySelected(error));CHECK(project->capture(error)==manual);CHECK(comparator->compare(error));compVars->selectAll();CHECK(comparator->applySelected(error));CHECK(project->capture(error)["parameters"]==source["parameters"]&&project->capture(error)["service"]==source["service"]&&project->capture(error)["pages"]==compareBase["pages"]);
    auto invalidSelection=project->capture(error);auto invalidTables=invalidSelection["tables"].toObject(),invalidFuel=invalidTables["fuel"].toObject();auto invalidRows=invalidFuel["cells"].toArray(),invalidRow=invalidRows[0].toArray();invalidRow[0]=9999;invalidRows[0]=invalidRow;invalidFuel["cells"]=invalidRows;invalidTables["fuel"]=invalidFuel;invalidSelection["tables"]=invalidTables;const auto beforeInvalid=project->capture(error);CHECK(!project->applyEdits(invalidSelection,error));CHECK(project->capture(error)==beforeInvalid);
    auto axisSource=source;auto axisTables=axisSource["tables"].toObject(),axisFuel=axisTables["fuel"].toObject();auto axisRpm=axisFuel["rpm"].toArray();axisRpm[0]=axisRpm[0].toDouble()+1;axisFuel["rpm"]=axisRpm;auto axisRows=axisFuel["cells"].toArray(),axisRow=axisRows[0].toArray();axisRow[0]=142.25;axisRows[0]=axisRow;axisFuel["cells"]=axisRows;axisTables["fuel"]=axisFuel;axisSource["tables"]=axisTables;CHECK(compareFile.open(QIODevice::WriteOnly|QIODevice::Truncate));compareFile.write(tunuino::MapProject::encode(axisSource,error));compareFile.close();CHECK(comparator->load(compareFile.fileName(),error));CHECK(compTables->rowCount()==2);for(int r=0;r<compTables->rowCount();++r)if(compTables->item(r,0)->text().contains("Cell"))compTables->selectRow(r);const auto beforeAxis=project->capture(error);CHECK(!comparator->applySelected(error));CHECK(project->capture(error)==beforeAxis);compTables->selectAll();CHECK(comparator->applySelected(error));CHECK(project->capture(error)["tables"]==axisSource["tables"]&&project->capture(error)["pages"]==compareBase["pages"]);
    CHECK(project->apply(compareBase,error));
    if(!qEnvironmentVariable("TUNUINO_ANALYSIS_PREVIEW").isEmpty()){tunuino::ProjectComparator preview(project);CHECK(preview.load(compareFile.fileName(),error));preview.resize(1000,500);preview.show();app.processEvents();CHECK(preview.grab().save(qEnvironmentVariable("TUNUINO_ANALYSIS_PREVIEW")+"-compare.png"));}
    checkpoint("render native map windows");
    for(const auto &title:{QString("Fuel Table"),QString("AFR Target")}){
        QTreeWidgetItemIterator entry(tree);bool opened=false;
        while(*entry){if((*entry)->text(0)==title){tree->itemClicked(*entry,0);opened=true;break;}++entry;}
        CHECK(opened);app.processEvents();auto *mapWindow=mdi->activeSubWindow();CHECK(mapWindow&&mapWindow->windowTitle()==title);
        mapWindow->resize(900,620);mapWindow->move(0,0);app.processEvents();CHECK(!mapWindow->grab().isNull());
        if(title=="AFR Target"){
            const auto state=project->capture(error)["tables"].toObject()["afr"].toObject();const auto points=state["rpm"].toArray();for(int i=1;i<points.size();++i)CHECK(points[i].toDouble()>points[i-1].toDouble());
            bool editableAxis=false;for(auto *grid:mapWindow->findChildren<QTableWidget*>())if(grid->rowCount()==1&&grid->columnCount()==16)editableAxis=grid->editTriggers().testFlag(QAbstractItemView::DoubleClicked);CHECK(editableAxis);
            if(!qEnvironmentVariable("TUNUINO_AFR_PREVIEW").isEmpty())CHECK(mapWindow->grab().save(qEnvironmentVariable("TUNUINO_AFR_PREVIEW")));
        }
        mapWindow->close();mapWindow->showNormal();app.processEvents();CHECK(!mapWindow->grab().isNull());mapWindow->hide();
    }
    checkpoint("USB-only runtime connection (simulated transport replies)");
    auto *session=window.findChild<tunuino::SerialSession*>();
    auto *badge=window.findChild<QPushButton*>("EcuConnectionBadge");
    auto *connectionStatus=window.findChild<QLabel*>("EcuConnectionStatus");
    CHECK(session&&badge&&connectionStatus&&badge->text()=="OFFLINE");
    auto *usbDetails=window.findChild<QDialog*>("ProteusDiagnostics");
    auto *usbReport=window.findChild<QPlainTextEdit*>("ProteusReport");
    CHECK(usbDetails && usbReport && usbReport->isReadOnly());
    auto *choosePt=window.findChild<QAction*>("language_pt");
    auto *chooseDe=window.findChild<QAction*>("language_de");
    auto *chooseEn=window.findChild<QAction*>("language_en");
    CHECK(choosePt && chooseDe && chooseEn && chooseEn->isChecked());
    choosePt->trigger();
    CHECK(fullMode->text()=="Completa");
    CHECK(pinTab->text()=="Atalhos" && pagePins->count()==1 && pagePins->item(0)->text()==QString::fromUtf8(u8"Mapa de combust\u00edvel"));
    CHECK(window.findChild<QMenu*>("projectFileMenu")->title()=="Ficheiro");
    CHECK(QSettings().value("interface/language").toString()=="pt");
    CHECK(usbReport->toPlainText().startsWith("Sem dados."));
    chooseDe->trigger();
    CHECK(quickMode->text()=="Schnell");
    CHECK(pinTab->text()=="Favoriten" && pagePins->count()==1 && pagePins->item(0)->text()=="Kraftstoffkennfeld");
    CHECK(window.findChild<QMenu*>("projectFileMenu")->title()=="Datei");
    CHECK(QSettings().value("interface/language").toString()=="de");
    CHECK(usbReport->toPlainText().startsWith("Keine Daten."));
    chooseEn->trigger();
    CHECK(window.findChild<QMenu*>("projectFileMenu")->title()=="File");
    CHECK(QSettings().value("interface/language").toString()=="en");
    CHECK(badge->text()=="OFFLINE");
    badge->click();
    CHECK(usbDetails->isVisible());
    CHECK(usbReport->toPlainText().contains("No live sample"));
    usbDetails->close();
    QByteArray identity(32,0);identity.replace(1,7,"TUNUINO");
    identity[8]=1;identity[9]=1;identity[10]=1;identity[12]=7;identity[20]=42;
    session->responseReceived(identity);
    CHECK(badge->text()=="OFFLINE"); // Identity alone cannot establish runtime communication.
    QByteArray usbRuntime(101,0);usbRuntime.replace(0,32,identity);usbRuntime[60]=1;
    session->responseReceived(usbRuntime); // ADC unavailable must not block communication.
    CHECK(badge->text()=="ONLINE"&&connectionStatus->text().contains("USB bench"));
    CHECK(usbReport->toPlainText().contains("ADC unavailable"));
    CHECK(usbReport->toPlainText().contains("MAP: Unavailable"));
    CHECK(usbReport->toPlainText().contains("External power not confirmed"));
    usbRuntime[40]=1; // ADC valid, external supply reads zero volts.
    session->responseReceived(usbRuntime);
    CHECK(badge->text()=="ONLINE"&&connectionStatus->text().contains("USB bench"));
    auto poweredRuntime=usbRuntime;const unsigned supplyRaw=1619;
    poweredRuntime[83]=char(supplyRaw>>8);poweredRuntime[84]=char(supplyRaw);
    session->responseReceived(poweredRuntime);QTest::qWait(300);session->responseReceived(poweredRuntime);
    CHECK(badge->text()=="ONLINE"&&!connectionStatus->text().contains("USB bench"));
    session->responseReceived(usbRuntime);
    CHECK(badge->text()=="ONLINE"&&connectionStatus->text().contains("USB bench"));
    session->connectionChanged(false);
    CHECK(badge->text()=="OFFLINE"); // Actual transport loss still disconnects the UI.
    CHECK(usbReport->toPlainText().contains("No live sample"));
    CHECK(!usbReport->toPlainText().contains("ECU uptime"));
    checkpoint("all checks complete");
    std::cout<<"Real File/Save Project as from Firing order: full 6-cylinder map round-trip, all three tables, parameters, comment, atomic rejection and complete-project dialog and caption maximize/minimize/close/reopen passed offline\n"<<std::flush;
    std::_Exit(0);
}
