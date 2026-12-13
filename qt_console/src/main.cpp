#include <QApplication>
#include <QIcon>
#include <QStyleFactory>
#include "MainWindow.h"
#include <QSplashScreen>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QDir>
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
    p.setPen(Qt::NoPen);
    for(int i=0;i<28;++i){
        p.setBrush(QColor(255,255,255,6));
        p.drawPolygon(QPolygonF{{10.+i*12,113},{60.+i*12,12},{62.+i*12,12},{12.+i*12,113}});
    }
    // Original coupe silhouette, drawn in logical pixels for high DPI displays.
    p.translate(14,12);
    p.setBrush(QColor("#070708"));p.drawEllipse(QRectF(7,86,285,15));
    QPainterPath body;
    body.moveTo(9,83);body.lineTo(17,61);body.lineTo(69,51);
    body.cubicTo(98,33,125,22,162,28);body.lineTo(220,51);
    body.cubicTo(259,55,276,60,283,74);body.lineTo(290,85);
    body.lineTo(271,89);body.lineTo(19,89);body.closeSubpath();
    QLinearGradient paint(0,26,0,90);
    paint.setColorAt(0,QColor("#ff8b45"));paint.setColorAt(.47,QColor("#f64220"));
    paint.setColorAt(.54,QColor("#ff7142"));paint.setColorAt(.68,QColor("#e52917"));paint.setColorAt(1,QColor("#730a13"));
    p.setBrush(paint);p.drawPath(body);
    auto shape=[&](const char *colour,const QPolygonF &points){p.setBrush(QColor(colour));p.drawPolygon(points);};
    shape("#121319",{{79,51},{116,33},{131,32},{122,50}});
    shape("#16191e",{{130,50},{137,32},{161,32},{207,51}});
    shape("#3b454e",{{142,34},{160,34},{194,48},{154,42}});
    shape("#24242b",{{82,85},{159,69},{240,58},{181,80},{162,86}});
    shape("#f0eeee",{{89,83},{187,67},{153,78}});
    shape("#fff2d6",{{250,62},{274,66},{279,72},{260,70}});
    shape("#111115",{{265,80},{282,77},{285,85},{262,85}});
    shape("#131318",{{13,86},{292,85},{290,90},{18,91}});
    shape("#17171a",{{6,38},{64,38},{64,42},{37,43},{43,55},{33,56},{26,43},{6,43}});
    shape("#ffcf82",{{15,63},{41,61},{34,66},{15,68}});
    for(int x:{61,231}){
        p.save();p.translate(x,82);
        for(auto pair:{qMakePair(22,(const char*)"#09090b"),qMakePair(16,(const char*)"#878a91"),qMakePair(14,(const char*)"#17171b")}){
            p.setBrush(QColor(pair.second));p.drawEllipse(QPoint(0,0),pair.first,pair.first);
        }
        p.setPen(QPen(QColor("#c1c5cb"),1.5));
        for(int i=0;i<10;++i){p.drawLine(1,2,4,13);p.rotate(36);}
        p.setPen(Qt::NoPen);p.setBrush(QColor("#e33924"));p.drawEllipse(QPoint(0,0),3,3);p.restore();
    }
    p.translate(-14,-12);
    QPixmap logo(":/branding/tunuino.png");
    logo=logo.scaled(468,142,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    p.drawPixmap(QRectF(540-logo.width()/4.,48-logo.height()/4.,logo.width()/2.,logo.height()/2.),logo,logo.rect());
    auto text=[&](QRect rect,const QString &label,int size,QColor ink,bool bold){
        QFont font("Segoe UI");font.setPixelSize(size);font.setBold(bold);
        p.setFont(font);p.setPen(ink);p.drawText(rect,Qt::AlignVCenter|Qt::AlignHCenter,label);
    };
    text({20,121,272,24},"VERSION  "+QCoreApplication::applicationVersion(),14,QColor("#ff5656"),true);
    text({335,84,403,29},stage,setup?18:14,Qt::white,true);
    p.setPen(Qt::NoPen);
    for(int n=0;n<40;++n){
        p.setBrush(n<progress?QColor("#e52c36"):QColor("#343438"));
        p.drawRect(QRectF(339+n*10,125,8,setup?4:12));
    }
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
        const auto banner=launchPanel("Tunuino Console Setup",40,true);
        const auto splash=launchPanel("Loading Tunuino Console...",18);
        return banner.toImage().convertToFormat(QImage::Format_RGB888).save("setup-panel.bmp")
            && splash.scaledToWidth(760,Qt::SmoothTransformation).save("startup.png") ? 0 : 1;
    }
    QSplashScreen splash(launchPanel("Starting Tunuino Console...",4));
    splash.show();
    splash.repaint();
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setStyleSheet(R"QSS(
        /* Tunuino tuning workspace */
        QMainWindow, QWidget { background: #101010; color: #e1e1e1; font-family: "Segoe UI"; font-size: 9pt; }
        QMenuBar { background: #030303; color: #efefea; font-size: 10pt; padding: 1px; border-bottom: 1px solid #81191c; }
        QMenuBar::item { padding: 3px 7px; }
        QMenuBar::item:selected, QMenu::item:selected { background: #9c1318; color: #ffffff; }
        QMenu { background: #171717; color: #efefea; font-size: 10pt; border: 1px solid #b1b5ad; padding: 3px; }
        QMenu::item { padding: 5px 24px 5px 32px; }
        QMenu::separator { height: 1px; background: #92968f; margin: 4px 5px 4px 31px; }
        QTabWidget::pane { border: 1px solid #45474a; background: #191919; }
        QTabBar::tab { background: #202020; border: 1px solid #4a2828; border-bottom: 0; padding: 4px 9px; margin-right: 1px; color: #d2d2d2; }
        QTabBar::tab:selected { background: #4a2828; color: #ffffff; border-top: 2px solid #cf252a; }
        QDockWidget { color: #e5e5e5; font-weight: 600; }
        QDockWidget::title { background: #202020; padding: 4px; border-bottom: 1px solid #a12020; }
        QTreeWidget, QListWidget, QTableWidget { background: #191919; alternate-background-color: #202020; color: #e5e5e5; border: 1px solid #4a2828; gridline-color: #4c4e52; selection-background-color: #a31216; selection-color: white; }
        QTreeWidget::item, QListWidget::item { padding: 6px; }
        QTreeWidget::item:disabled { color: #777b80; }
        QMenuBar::item:disabled { color: #92948e; }
        QTreeWidget::item:selected, QListWidget::item:selected { background: #9c1318; color: white; }
        QHeaderView::section { background: #3b3d40; color: #e7e7e7; padding: 5px; border: 1px solid #525458; }
        QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox { background: #202020; color: #f0f0f0; border: 1px solid #65676a; border-radius: 2px; padding: 5px; }
        QLineEdit:focus, QDoubleSpinBox:focus, QComboBox:focus { border: 1px solid #cf252a; }
        QComboBox QAbstractItemView { background: #202020; color: white; selection-background-color: #9c1318; }
        QPushButton { background: #292929; color: #f0f0f0; border: 1px solid #696b6e; border-radius: 2px; padding: 7px 12px; }
        QPushButton:hover { background: #626469; border-color: #da3232; }
        QPushButton:disabled { background: #202020; color: #8c8d90; border-color: #45474a; }
        QGroupBox { border: 1px solid #525458; border-radius: 2px; margin-top: 13px; padding: 10px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }
        QStatusBar { background: #080808; color: #d9d9d9; border-top: 1px solid #494b4e; }
        QSplitter::handle { background: #515357; }
        QScrollBar { background: #191919; }
        QScrollBar::handle { background: #606267; min-height: 18px; min-width: 18px; }
    )QSS");
    splash.setPixmap(launchPanel("Loading Tunuino Console...",18));
    splash.repaint();
    MainWindow window;
    splash.setPixmap(launchPanel("Opening workspace...",40));
    splash.repaint();
    window.show();
    splash.finish(&window);
    return app.exec();
}
