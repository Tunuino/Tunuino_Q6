#include "ui/PanelTheme.h"
#include <QApplication>
#include <QIcon>
#include <QStyleFactory>
#include "MainWindow.h"
#include <QSplashScreen>
#include <QPainter>
#include <QLinearGradient>
#include <QImage>

namespace {
QPixmap launchPanel(const QString &stage,int progress,bool setup=false) {
    constexpr int width=760,height=164;
    QPixmap image(width*2,height*2);
    image.setDevicePixelRatio(2);
    image.fill(Qt::black);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QLinearGradient bg(0,0,width,height);
    bg.setColorAt(0,QColor("#271619"));bg.setColorAt(.38,QColor("#141416"));bg.setColorAt(1,QColor("#09090b"));
    p.setBrush(bg);p.setPen(QPen(QColor("#c62029"),1.5));
    p.drawRoundedRect(QRectF(2,2,width-4,height-4),9,9);
    QPixmap logo(":/branding/tunuino.png");
    logo=logo.scaled(468,142,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    auto text=[&](QRect rect,const QString &label,int size,QColor ink,bool bold){
        QFont font("Segoe UI");font.setPixelSize(size);font.setBold(bold);
        p.setFont(font);p.setPen(ink);p.drawText(rect,Qt::AlignVCenter|Qt::AlignHCenter,label);
    };
    if(setup){
        p.drawPixmap(QRectF(175-logo.width()/4.,82-logo.height()/4.,logo.width()/2.,logo.height()/2.),logo,logo.rect());
        text({310,43,415,44},stage,26,Qt::white,true);
        text({310,89,415,30},"VERSION  "+QCoreApplication::applicationVersion(),16,QColor("#ff5656"),true);
        p.end();
        return image;
    }
    p.drawPixmap(QRectF(506-logo.width()/4.,64-logo.height()/4.,logo.width()/2.,logo.height()/2.),logo,logo.rect());
    // Only the engine region of the approved artwork is used. Version, branding
    // and loading stages are drawn independently for every build.
    static const QImage engine=[] {
        QImage tile=QImage(":/branding/engine-panel.png").copy(12,109,941,420).convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if(tile.isNull())return tile;
        QPainter mask(&tile);
        mask.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        QLinearGradient across(0,0,tile.width(),0);
        across.setColorAt(0,Qt::transparent);across.setColorAt(.21,Qt::black);
        across.setColorAt(.79,Qt::black);across.setColorAt(1,Qt::transparent);
        mask.fillRect(tile.rect(),across);
        QLinearGradient down(0,0,0,tile.height());
        down.setColorAt(0,Qt::transparent);down.setColorAt(.024,Qt::black);
        down.setColorAt(.974,Qt::black);down.setColorAt(1,Qt::transparent);
        mask.fillRect(tile.rect(),down);
        mask.end();
        return tile;
    }();
    p.drawImage(QRectF(2,20,256,114),engine,engine.rect());
    text({14,132,215,24},QCoreApplication::applicationVersion(),16,QColor("#ff4444"),true);

    const QRect track(266,122,478,26);
    p.setPen(QPen(QColor("#43373a"),1));
    p.setBrush(QColor("#212126"));
    p.drawRoundedRect(track.adjusted(-1,-1,1,1),3,3);
    QLinearGradient red(0,track.top(),0,track.bottom());
    red.setColorAt(0,QColor("#ff6868"));
    red.setColorAt(1,QColor("#c31a24"));
    if(progress>0){
        p.save();
        p.setClipRect(QRect(track.topLeft(),QSize(track.width()*qBound(0,progress,100)/100,track.height())));
        p.fillRect(track,red);
        for(int x=track.left()+24;x<track.right();x+=24)
            p.fillRect(QRect(x,track.top(),1,track.height()),QColor("#861c23"));
        p.restore();
    }
    text(track.translated(0,1),stage,12,QColor("#552025"),true);
    text(track,stage,12,Qt::white,true);
    p.end();
    return image;
}
}
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Tunuino Console");
    QApplication::setApplicationVersion(QStringLiteral(TUNUINO_CONSOLE_VERSION));
    QApplication::setWindowIcon(QIcon(":/branding/tunuino.png"));
    QApplication::setOrganizationName("Tunuino");
    if(app.arguments().contains("--render-setup-art")){
        const auto banner=launchPanel("Tunuino Console Setup",0,true);
        const auto splash=launchPanel("Tunuino is loading engine settings...",50);
        // Verify the actual rendered track in the Windows packaging path.
        for(int percent:{0,5,50,100}){
            const auto frame=launchPanel("Tunuino is loading...",percent).toImage();
            for(int x:{2,40,450}){
                const auto color=frame.pixelColor((266+x)*2,125*2);
                if((color.red()>150)!=(x<478*percent/100))return 1;
            }
        }
        return banner.toImage().convertToFormat(QImage::Format_RGB888).save("setup-panel.bmp")
            && splash.scaledToWidth(760,Qt::SmoothTransformation).save("startup.png") ? 0 : 1;
    }
    QSplashScreen splash(launchPanel("Tunuino is loading...",0));
    splash.show();
    splash.repaint();
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setStyleSheet(R"QSS(
        /* Tunuino tuning workspace */
        QMainWindow, QWidget { background: #101010; color: #e1e1e1; font-family: "Segoe UI"; font-size: 9pt; }
        QMenuBar { background: #030303; color: #efefea; font-size: 10pt; padding: 1px; border-bottom: 1px solid #81191c; }
        QMenuBar::item { padding: 3px 7px; }
        QMenuBar::item:selected, QMenu::item:selected { background: #9c1318; color: #ffffff; }
        QMenu { background: #171717; color: #efefea; font-size: 10pt; border: 1px solid #90241e; padding: 3px; }
        QMenu::item { padding: 5px 24px 5px 32px; }
        QMenu::separator { height: 1px; background: #92968f; margin: 4px 5px 4px 31px; }
        QTabWidget::pane { border: 1px solid #ce291e; background: #101010; }
        QTabBar::tab { background: #202020; border: 1px solid #4a2828; border-bottom: 0; padding: 4px 9px; margin-right: 1px; color: #d2d2d2; }
        QTabBar::tab:selected { background: #301714; color: #ffffff; border-top: 2px solid #cf252a; }
        QDockWidget { color: #e5e5e5; font-weight: 600; }
        QDockWidget::title { background: #202020; padding: 4px; border-bottom: 1px solid #a12020; }
        QTreeWidget, QListWidget, QTableWidget { background: #191919; alternate-background-color: #202020; color: #e5e5e5; border: 1px solid #4a2828; gridline-color: #383838; selection-background-color: #a31216; selection-color: white; }
        QTreeWidget::item, QListWidget::item { padding: 6px; }
        QTreeWidget::item:disabled { color: #777b80; }
        QMenuBar::item:disabled { color: #92948e; }
        QTreeWidget::item:selected, QListWidget::item:selected { background: #9c1318; color: white; }
        QHeaderView::section { background: #202020; color: #e7e7e7; padding: 5px; border: 1px solid #383838; }
        QWizard,QDialog,QWizardPage {background:#101010;color:#f1f1f1;}
        QToolBar {background:#101010;border:0;spacing:3px;}
        QToolButton:hover {background:#48201e;}
        QTableView {gridline-color:#383838;}
        QPushButton { background: #292929; color: #f0f0f0; border: 1px solid #696b6e; border-radius: 2px; padding: 7px 12px; }
        QPushButton:hover { background: #626469; border-color: #da3232; }
        QPushButton:disabled { background: #202020; color: #8c8d90; border-color: #45474a; }
        QGroupBox { background:#1b1b1b; border: 1px solid #ce291e; border-radius: 5px; margin-top: 11px; padding: 8px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }
        QStatusBar { background: #080808; color: #d9d9d9; border-top: 1px solid #494b4e; }
        QSplitter::handle { background: #515357; }
        QScrollBar { background: #191919; }
        QScrollBar::handle { background: #606267; min-height: 18px; min-width: 18px; }
    )QSS" + tunuino::PanelTheme::controls());
    const auto report=[&splash](int percent,const QString &stage){
        splash.setPixmap(launchPanel("Tunuino is loading "+stage+"...",percent));
        // Paint synchronously without dispatching timers during window construction.
        splash.QWidget::repaint();
    };
    report(5,"the workspace");
    MainWindow window(nullptr,report);
    report(100,"Start");
    window.show();
    splash.finish(&window);
    return app.exec();
}
