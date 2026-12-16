#include <QGridLayout>
#include <QTreeWidgetItemIterator>
#include <QListWidget>
#include <QScrollArea>
#include <QStyledItemDelegate>
#include <QActionGroup>
#include <QHash>
#include "calibration/SwitchInputs.h"
#include "calibration/OilPressureProtection.h"
#include <QPixmap>
#include "calibration/ProjectOutputs.h"
#include "calibration/ProjectEcuSelection.h"
#include "calibration/IoConfigurationWidget.h"
#include "calibration/UaefiPinoutWidget.h"
#include "ui/WriteButtonState.h"
#include "MainWindow.h"
#include "CanTools.h"
#include "parameters/TnDraft.h"
#include "workspace/DesktopController.h"
#include "ui/GeneralOptions.h"
#include "calibration/SensitivityCurve.h"
#include "dbw/DbwWidget.h"
#include "dbw/EtbAutotune.h"
#include "calibration/VtecMonitor.h"
#include "calibration/VvtMonitor.h"
#include <QToolBar>
#include "ui/ShortcutIcons.h"
#include "ui/CalibrationAppearance.h"
#include "project/MapProject.h"
#include "project/ProjectComparator.h"
#include "logging/TextLogWidget.h"
#include "logging/ScatterPlotWidget.h"
#include "NativeDfuFlash.h"
#include "logging/GraphLogWidget.h"
#include <QPainter>
#include <QClipboard>
#include <QApplication>
#include <QSignalBlocker>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPolygonF>
#include <QFrame>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QPointer>
#include <QSettings>
#include <QDockWidget>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QTabBar>
#include <QHeaderView>
#include <QWidget>
#include <QVBoxLayout>
#include <QTreeWidget>
#include <QColor>
#include <QFont>
#include <QStackedWidget>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QToolButton>
#include <QResizeEvent>
#include <QFontMetrics>
#include <QStyle>
#include <functional>
#include <QGroupBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QInputDialog>
#include <QRegularExpression>
#include <QSplitter>
#include <QAbstractItemView>
#include <QComboBox>
#include <QCheckBox>
#include <QSerialPortInfo>
#include <QAction>
#include <QActionGroup>
#include <QSettings>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QVersionNumber>
#include <QDesktopServices>
#include <QUrl>
#include <QListWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QSharedPointer>
#include <QVector>
#include <QByteArray>
#include <QFileDialog>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QtEndian>
#include <QDir>
#include <QCoreApplication>
#include <QPlainTextEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QScrollBar>
#include <QStringList>
#include <QMap>
#include <cmath>
#include <limits>
#include <algorithm>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>
#include <winusb.h>
#include <usbiodef.h>
#endif
#include "ecu/SerialSession.h"
#include "ecu/AutoConnection.h"
#include "ecu/EcuPowerState.h"
#include "ecu/MapWriteTransaction.h"
#include "protocol/MapPageCodec.h"
#include "calibration/SensorCalibrationWidget.h"
#include "calibration/SensorInputsWidget.h"
#include "calibration/VssMonitor.h"
#include "calibration/CamSignalWidget.h"
#include "calibration/SensorCurveWizard.h"
#include "parameters/ParameterWidget.h"
#include "parameters/TriggerWizard.h"
#include "display/TuneDisplayWidget.h"
#include "tools/ToolsSuite.h"
#include "tools/ScopeWidget.h"
#include "tools/OutputTestWidget.h"
#include "tools/AutotuneWidget.h"
#include "tools/ServiceDataWidget.h"
#include <QDateTime>
#include <QUuid>
#include <QCloseEvent>

// Live engine operating-point crosshair; visual overlay only, never edits cells.
class LiveMapTable final : public QTableWidget {
public:
    explicit LiveMapTable(QWidget *parent) : QTableWidget(16, 16, parent) {}
    void setOperatingPoint(double rpm, double kpa, const QStringList &rpmBins) {
        if (property("followCursorEnabled").isValid() && !property("followCursorEnabled").toBool()) { clearOperatingPoint(); return; }
        if (!std::isfinite(rpm) || !std::isfinite(kpa) || rpmBins.size() != 16) {
            clearOperatingPoint();
            return;
        }
        auto nearest = [](double value, const QVector<double> &bins) {
            int best = -1;
            double distance = std::numeric_limits<double>::infinity();
            for (int i = 0; i < bins.size(); ++i) {
                if (!std::isfinite(bins[i])) continue;
                const double d = std::abs(value - bins[i]);
                if (d < distance) { distance = d; best = i; }
            }
            return best;
        };
        QVector<double> rpmAxis, loadAxis;
        for (int col = 0; col < 16; ++col) {
            bool ok = false;
            const double v = rpmBins.at(col).toDouble(&ok);
            rpmAxis.append(ok ? v : std::numeric_limits<double>::quiet_NaN());
        }
        for (int row = 0; row < 16; ++row) {
            const auto *header = verticalHeaderItem(row);
            bool ok = false;
            const double v = header ? header->text().toDouble(&ok) : 0.0;
            loadAxis.append(ok ? v : std::numeric_limits<double>::quiet_NaN());
        }
        column_ = nearest(rpm, rpmAxis);
        row_ = nearest(kpa, loadAxis);
        viewport()->update();
    }
    void clearOperatingPoint() {
        if (row_ == -1 && column_ == -1) return;
        row_ = column_ = -1;
        viewport()->update();
    }
protected:
    void resizeEvent(QResizeEvent *event) override {
        QTableWidget::resizeEvent(event);
        const bool square=tunuino::enabledOption("square",false);horizontalHeader()->setSectionResizeMode(square?QHeaderView::Fixed:QHeaderView::Stretch);verticalHeader()->setSectionResizeMode(square?QHeaderView::Fixed:QHeaderView::Stretch);if(square){int side=qMax(1,qMin(viewport()->width()/qMax(1,columnCount()),viewport()->height()/qMax(1,rowCount())));for(int i=0;i<columnCount();++i)setColumnWidth(i,side);for(int i=0;i<rowCount();++i)setRowHeight(i,side);}
        // Adapt typography to actual cell width, not the MDI window size.
        // A fixed 9pt bold font was eliding values as "..." in compact maps.
        const int cellWidth = (std::max)(1, viewport()->width() / (std::max)(1, columnCount()));
        const int cellHeight = (std::max)(1, viewport()->height() / (std::max)(1, rowCount()));
        QFont valueFont = font();
        valueFont.setBold(true);
        int points = 11;
        for (; points > 4; --points) {
            valueFont.setPointSize(points);
            const QFontMetrics fm(valueFont);
            if (fm.horizontalAdvance(property("camTargetHeatmap").toBool()?QStringLiteral("-90.00"):QStringLiteral("9999")) + 6 <= cellWidth &&
                fm.height() + 2 <= cellHeight) break;
        }
        valueFont.setPointSize((std::max)(4, points));
        if (font().pointSize() != valueFont.pointSize()) setFont(valueFont);
        QFont headerFont = verticalHeader()->font();
        headerFont.setPointSize((std::max)(5, (std::min)(9, valueFont.pointSize())));
        verticalHeader()->setFont(headerFont);
    }
    void paintEvent(QPaintEvent *event) override {
        QTableWidget::paintEvent(event);
        if(tunuino::enabledOption("modified",true)){QPainter marks(viewport());marks.setPen(Qt::NoPen);marks.setBrush(QColor("#ffe32d"));for(int r=0;r<rowCount();++r)for(int c=0;c<columnCount();++c){auto *cell=item(r,c);if(cell&&cell->data(Qt::UserRole+77).isValid()&&cell->text()!=cell->data(Qt::UserRole+77).toString()){const auto rect=visualItemRect(cell);marks.drawPolygon(QPolygon{rect.topRight(),rect.topRight()+QPoint(-7,0),rect.topRight()+QPoint(0,7)});}}}
        if (row_ < 0 || column_ < 0) return;
        const QRect cell = visualRect(model()->index(row_, column_));
        if (cell.isEmpty()) return;
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing, false);
        QPen dark(QColor(18, 18, 18, 220), 4);
        painter.setPen(dark);
        painter.drawLine(cell.center().x(), 0, cell.center().x(), viewport()->height());
        painter.drawLine(0, cell.center().y(), viewport()->width(), cell.center().y());
        painter.setPen(QPen(QColor(255, 255, 255, 245), 2));
        painter.drawLine(cell.center().x(), 0, cell.center().x(), viewport()->height());
        painter.drawLine(0, cell.center().y(), viewport()->width(), cell.center().y());
        painter.setPen(QPen(QColor(255, 120, 25), 3));
        painter.drawRect(cell.adjusted(2, 2, -2, -2));
    }
private:
    int row_ = -1;
    int column_ = -1;
};

// Keep floating MDI windows entirely within the central workspace viewport.
class WorkspaceBoundsGuard final : public QObject {
public:
    explicit WorkspaceBoundsGuard(QMdiArea *area) : QObject(area), area_(area) {
        area_->viewport()->installEventFilter(this);
    }
    void watch(QMdiSubWindow *window) {
        window->setWindowFlags(Qt::SubWindow | Qt::FramelessWindowHint);
        window->setStyleSheet("QMdiSubWindow{background:#090909;border:0;}");
        window->installEventFilter(this);
        windows_.append(window);
    }
protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Resize && watched == area_->viewport()) {
            QTimer::singleShot(0, this, [this]() { for (const auto &w : windows_) clamp(w.data()); });
        } else if (event->type() == QEvent::Show || event->type() == QEvent::Move || event->type() == QEvent::Resize) {
            if (auto *w = qobject_cast<QMdiSubWindow *>(watched)) clamp(w);
        }
        return QObject::eventFilter(watched, event);
    }
private:
    void clamp(QMdiSubWindow *w) {
        if (!w || !w->isVisible() || w->isMaximized() || w->isMinimized() || adjusting_) return;
        const QRect bounds = area_->viewport()->rect();
        if (bounds.isEmpty()) return;
        adjusting_ = true;
        if(w->geometry()!=bounds)w->setGeometry(bounds);
        adjusting_ = false;
    }
    QMdiArea *area_;
    QList<QPointer<QMdiSubWindow>> windows_;
    bool adjusting_ = false;
};

// Read-only perspective surface. The plotted samples are taken directly from
// the visible ECU map table; empty cells never generate synthetic map values.

class MapSurfacePreview final : public QFrame {
public:
    explicit MapSurfacePreview(QTableWidget *source, QWidget *parent = nullptr)
        : QFrame(parent), source_(source) {
        setMinimumSize(310, 340);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setFrameShape(QFrame::StyledPanel);
        setCursor(Qt::OpenHandCursor);
        setToolTip(tr("Drag left/right/up/down to rotate; use mouse wheel to zoom; double-click to reset view."));
        connect(source_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem *) { update(); });
    }
protected:
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            lastPos_ = event->position();
            setCursor(Qt::ClosedHandCursor);
            event->accept();
            return;
        }
        QFrame::mousePressEvent(event);
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (dragging_) {
            const QPointF delta = event->position() - lastPos_;
            yaw_ += delta.x() * 0.012;
            pitch_ = qBound(0.12, pitch_ + delta.y() * 0.008, 1.48);
            lastPos_ = event->position();
            update();
            event->accept();
            return;
        }
        QFrame::mouseMoveEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = false;
            setCursor(Qt::OpenHandCursor);
            event->accept();
            return;
        }
        QFrame::mouseReleaseEvent(event);
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override {
        yaw_ = 0.72;
        pitch_ = 0.65;
        zoom_ = 1.0;
        update();
        event->accept();
    }
    void wheelEvent(QWheelEvent *event) override {
        zoom_ = qBound(0.4, zoom_ * (event->angleDelta().y() > 0 ? 1.12 : 1.0 / 1.12), 3.0);
        update();
        event->accept();
    }
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect().adjusted(1, 1, -1, -1), QColor(32, 35, 40));
        double z[16][16] = {};
        double minValue = 1e100, maxValue = -1e100;
        for (int row = 0; row < 16; ++row) {
            for (int col = 0; col < 16; ++col) {
                const auto *item = source_->item(row, col);
                bool ok = false;
                const double value = item ? item->text().toDouble(&ok) : 0.0;
                if (!ok || !std::isfinite(value)) {
                    painter.setPen(QColor(185, 188, 192));
                    painter.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap,
                                     tr("No valid map values available"));
                    return;
                }
                z[row][col] = value;
                minValue = (std::min)(minValue, value);
                maxValue = (std::max)(maxValue, value);
            }
        }
        const bool camTarget=source_->property("camTargetHeatmap").toBool();
        if(camTarget){minValue=(std::min)(0.,minValue);maxValue=(std::max)(30.,maxValue);}
        const double span = (std::max)(0.001, maxValue - minValue);
        const double cy = std::cos(yaw_), sy = std::sin(yaw_);
        const double cp = std::cos(pitch_), sp = std::sin(pitch_);
        struct Vertex { QPointF p; double depth; };
        auto projectHeight = [&](int row,int col,double h) -> Vertex {
            const double x = (col - 7.5) / 7.5;
            const double y = (row - 7.5) / 7.5;
            const double rx = x * cy - y * sy;
            const double ry = x * sy + y * cy;
            return {QPointF(rx, ry * cp - h * sp), ry * sp + h * cp};
        };
        const auto project=[&](int row,int col){return projectHeight(row,col,((z[row][col]-minValue)/span-.5)*.9);};
        Vertex verts[16][16];
        double left = 1e100, right = -1e100, top = 1e100, bottom = -1e100;
        for (int row = 0; row < 16; ++row)
            for (int col = 0; col < 16; ++col) {
                verts[row][col] = project(row, col);
                left = (std::min)(left, verts[row][col].p.x());
                right = (std::max)(right, verts[row][col].p.x());
                top = (std::min)(top, verts[row][col].p.y());
                bottom = (std::max)(bottom, verts[row][col].p.y());
            }
        if(camTarget)for(int row:{0,15})for(int col:{0,15})for(double h:{-.45,.45}){const auto v=projectHeight(row,col,h);left=(std::min)(left,v.p.x());right=(std::max)(right,v.p.x());top=(std::min)(top,v.p.y());bottom=(std::max)(bottom,v.p.y());}
        const QRectF view = QRectF(rect()).adjusted(16, 38, -16, -16);
        const double fit = (std::min)(view.width() / (std::max)(0.01, right-left),
                                      view.height() / (std::max)(0.01, bottom-top));
        const double scale = fit * 0.82 * zoom_;
        const QPointF center = view.center();
        const QPointF boundsCenter((left+right)*0.5, (top+bottom)*0.5);
        const bool cubic=tunuino::enabledOption("cubic",false);
        const int scheme=tunuino::option("scheme",0);
        auto screen = [&](const Vertex &v) { if(cubic)return center+(v.p-boundsCenter)*scale;return center+QPointF((v.p.x()-boundsCenter.x())*view.width()/(right-left)*.82*zoom_,(v.p.y()-boundsCenter.y())*view.height()/(bottom-top)*.82*zoom_); };
        struct Face { int row; int col; double depth; };
        QVector<Face> faces;
        faces.reserve(225);
        for (int row = 0; row < 15; ++row)
            for (int col = 0; col < 15; ++col)
                faces.append({row, col, (verts[row][col].depth + verts[row+1][col].depth
                    + verts[row][col+1].depth + verts[row+1][col+1].depth) * 0.25});
        std::sort(faces.begin(), faces.end(), [](const Face &a, const Face &b) {
            return a.depth < b.depth;
        });
        painter.save();
        painter.setClipRect(view);
        if(camTarget){painter.setPen(QPen(QColor(145,150,151),.8));painter.setBrush(Qt::NoBrush);for(double h:{-.45,.45})painter.drawPolygon(QPolygonF{screen(projectHeight(0,0,h)),screen(projectHeight(0,15,h)),screen(projectHeight(15,15,h)),screen(projectHeight(15,0,h))});for(int row:{0,15})for(int col:{0,15})painter.drawLine(screen(projectHeight(row,col,-.45)),screen(projectHeight(row,col,.45)));}
        for (const Face &face : faces) {
            const int row = face.row, col = face.col;
            const double avg = (z[row][col] + z[row+1][col] +
                                z[row][col+1] + z[row+1][col+1]) / 4.0;
            const double level = (avg - minValue) / span;
            const QColor color=camTarget?tunuino::tablePalette(qBound(0.,.5+avg/180.,1.),scheme):scheme==0?QColor::fromHsvF(.33-level*.32,.76,.86):tunuino::tablePalette(level,scheme);
            painter.setBrush(color);
            painter.setPen(QPen(color.darker(155), 0.6));
            painter.drawPolygon(QPolygonF{screen(verts[row][col]), screen(verts[row][col+1]),
                                           screen(verts[row+1][col+1]), screen(verts[row+1][col])});
        }
        painter.restore();
        if(camTarget){painter.setPen(QColor(220,223,225));painter.drawText(screen(projectHeight(15,15,-.45))+QPointF(-22,14),tr("RPM"));painter.drawText(screen(projectHeight(0,0,-.45))+QPointF(0,14),tr("MAP kPa"));painter.drawText(screen(projectHeight(15,0,.45))+QPointF(0,-6),tr("Angle °"));}
        painter.setPen(QColor(220, 223, 225));
        painter.drawText(QRect(8, 6, width()-16, 24), Qt::AlignLeft,
                         tr("3D map | drag to rotate | wheel to zoom | double-click to reset"));
    }
private:
    QTableWidget *source_;
    bool dragging_ = false;
    QPointF lastPos_;
    double yaw_ = 0.72;
    double pitch_ = 0.65;
    double zoom_ = 1.0;
};

namespace {
struct ConsoleWords {
    QString code=QSettings().value("interface/language","en").toString();
    QHash<QString,QStringList> labels{
        {"Idle control settings",{"Definições de ralenti","Leerlaufeinstellungen"}},
        {"Boost control settings",{"Definições do turbo","Ladedruckeinstellungen"}},
        {"Autoconnect / Work online",{QString::fromUtf8(u8"Ligação automática / Trabalhar online"),"Automatisch verbinden / Online arbeiten"}},
        {"Open log files",{"Abrir ficheiros de registo",QString::fromUtf8(u8"Protokolldateien öffnen")}},
        {"Finish the current operation first",{QString::fromUtf8(u8"Termine primeiro a operação em curso"),QString::fromUtf8(u8"Zuerst den laufenden Vorgang abschließen")}},
        {"Engine settings",{QString::fromUtf8(u8"Definições do motor"),QString::fromUtf8(u8"Motoreinstellungen")}},
        {"Manual firmware update",{QString::fromUtf8(u8"Atualização manual do firmware"),QString::fromUtf8(u8"Manuelles Firmware-Update")}},
        {"Tunuino settings",{QString::fromUtf8(u8"Definições da Tunuino"),QString::fromUtf8(u8"Tunuino-Einstellungen")}},
        {"Tunuino update",{QString::fromUtf8(u8"Atualização da Tunuino"),QString::fromUtf8(u8"Tunuino-Update")}},
        {"Panel refresh",{QString::fromUtf8(u8"Intervalo de atualização do painel"),QString::fromUtf8(u8"Anzeigeintervall")}},
        {"Menu and live data text",{QString::fromUtf8(u8"Texto dos menus e dados em tempo real"),QString::fromUtf8(u8"Menü- und Live-Datenschrift")}},
        {"Live display units",{QString::fromUtf8(u8"Unidades dos painéis em tempo real"),QString::fromUtf8(u8"Einheiten der Live-Anzeige")}},
        {"Temperature",{QString::fromUtf8(u8"Temperatura"),QString::fromUtf8(u8"Temperatur")}},
        {"Pressure",{QString::fromUtf8(u8"Pressão"),QString::fromUtf8(u8"Druck")}},
        {"Preferences (XML)",{QString::fromUtf8(u8"Preferências (XML)"),QString::fromUtf8(u8"Einstellungen (XML)")}},
        {"Import XML...",{QString::fromUtf8(u8"Importar XML..."),QString::fromUtf8(u8"XML importieren...")}},
        {"Export XML...",{QString::fromUtf8(u8"Exportar XML..."),QString::fromUtf8(u8"XML exportieren...")}},
        {"Cannot save preferences",{QString::fromUtf8(u8"Erro ao guardar as preferências"),QString::fromUtf8(u8"Speichern fehlgeschlagen")}},
        {"Preferences saved",{QString::fromUtf8(u8"Preferências guardadas"),QString::fromUtf8(u8"Einstellungen gespeichert")}},
        {"Invalid preferences file",{QString::fromUtf8(u8"Ficheiro de preferências inválido"),QString::fromUtf8(u8"Ungültige Einstellungsdatei")}},
        {"Press Apply to confirm",{QString::fromUtf8(u8"Clique em Aplicar para confirmar"),QString::fromUtf8(u8"Mit Übernehmen bestätigen")}},
        {"Cancel",{QString::fromUtf8(u8"Cancelar"),QString::fromUtf8(u8"Abbrechen")}},
        {"Opening this page disconnects the ECU. Continue?",{QString::fromUtf8(u8"Abrir esta página desliga a comunicação com a ECU. Continuar?"),QString::fromUtf8(u8"Beim Öffnen wird die ECU-Verbindung getrennt. Fortfahren?")}},
        {"Anti-lag",{QString::fromUtf8(u8"Anti-lag"),QString::fromUtf8(u8"Anti-Lag")}},
        {"Launch control",{QString::fromUtf8(u8"Controlo de arranque"),QString::fromUtf8(u8"Startregelung")}},
        {"Rolling launch",{QString::fromUtf8(u8"Arranque em movimento"),QString::fromUtf8(u8"Rollender Start")}},
        {"Shift cut",{QString::fromUtf8(u8"Corte na troca de mudan\u00e7a"),QString::fromUtf8(u8"Schaltunterbrechung")}},
        {"Power management",{QString::fromUtf8(u8"Gest\u00e3o de pot\u00eancia"),QString::fromUtf8(u8"Leistungsregelung")}},
        {"Gear setup",{QString::fromUtf8(u8"Configura\u00e7\u00e3o das mudan\u00e7as"),QString::fromUtf8(u8"Gangeinstellungen")}},
        {"Wheel setup",{QString::fromUtf8(u8"Configura\u00e7\u00e3o das rodas"),QString::fromUtf8(u8"Radeinstellungen")}},
        {"Speed limiter",{QString::fromUtf8(u8"Limitador de velocidade"),QString::fromUtf8(u8"Geschwindigkeitsbegrenzer")}},
        {"Distance counters",{QString::fromUtf8(u8"Contadores de dist\u00e2ncia"),QString::fromUtf8(u8"Streckenz\u00e4hler")}},
        {"Traction control",{QString::fromUtf8(u8"Controlo de tra\u00e7\u00e3o"),QString::fromUtf8(u8"Traktionskontrolle")}},
        {"Target slip",{QString::fromUtf8(u8"Deslizamento alvo"),QString::fromUtf8(u8"Sollschlupf")}},
        {"CAN Bus Settings",{QString::fromUtf8(u8"Defini\u00e7\u00f5es CAN"),QString::fromUtf8(u8"CAN-Einstellungen")}},
        {"CAN modules",{QString::fromUtf8(u8"M\u00f3dulos CAN"),QString::fromUtf8(u8"CAN-Module")}},
        {"CAN Protocols",{QString::fromUtf8(u8"Protocolos CAN"),QString::fromUtf8(u8"CAN-Protokolle")}},
        {"CAN OBD2 input",{QString::fromUtf8(u8"Entrada OBD2 CAN"),QString::fromUtf8(u8"CAN-OBD2-Eingang")}},
        {"CAN tools",{QString::fromUtf8(u8"Ferramentas CAN"),QString::fromUtf8(u8"CAN-Werkzeuge")}},
        {"CAN Inputs",{QString::fromUtf8(u8"Entradas CAN"),QString::fromUtf8(u8"CAN-Eing\u00e4nge")}},
        {"CAN Outputs",{QString::fromUtf8(u8"Sa\u00eddas CAN"),QString::fromUtf8(u8"CAN-Ausg\u00e4nge")}},
        {"ECU Tuning",{QString::fromUtf8(u8"Ajuste ECU"),QString::fromUtf8(u8"ECU-Tuning")}},
        {"Start",{QString::fromUtf8(u8"In\u00edcio"),QString::fromUtf8(u8"Start")}},
        {"Configuration",{QString::fromUtf8(u8"Configura\u00e7\u00e3o"),QString::fromUtf8(u8"Konfiguration")}},
        {"Limits",{QString::fromUtf8(u8"Limites"),QString::fromUtf8(u8"Grenzwerte")}},
        {"Idle control",{QString::fromUtf8(u8"Controlo do ralenti"),QString::fromUtf8(u8"Leerlaufregelung")}},
        {"Boost control",{QString::fromUtf8(u8"Controlo do turbo"),QString::fromUtf8(u8"Ladedruckregelung")}},
        {"Motorsport",{QString::fromUtf8(u8"Competi\u00e7\u00e3o"),QString::fromUtf8(u8"Motorsport")}},
        {"Speed / Gear",{QString::fromUtf8(u8"Velocidade / Mudan\u00e7a"),QString::fromUtf8(u8"Geschwindigkeit / Gang")}},
        {"CAN Bus",{QString::fromUtf8(u8"Rede CAN"),QString::fromUtf8(u8"CAN-Bus")}},
        {"Advanced",{QString::fromUtf8(u8"Avan\u00e7ado"),QString::fromUtf8(u8"Erweitert")}},
        {"Inputs",{QString::fromUtf8(u8"Entradas"),QString::fromUtf8(u8"Eing\u00e4nge")}},
        {"Tuning",{QString::fromUtf8(u8"Afina\u00e7\u00e3o"),QString::fromUtf8(u8"Abstimmung")}},
        {"Unavailable in this version",{QString::fromUtf8(u8"Indispon\u00edvel nesta vers\u00e3o"),QString::fromUtf8(u8"In dieser Version nicht verf\u00fcgbar")}},
        {"Select ECU",{QString::fromUtf8(u8"Selecionar ECU"),QString::fromUtf8(u8"ECU ausw\u00e4hlen")}},
        {"Shortcuts",{QString::fromUtf8(u8"Atalhos"),QString::fromUtf8(u8"Favoriten")}},
        {"Real time",{QString::fromUtf8(u8"Tempo real"),QString::fromUtf8(u8"Live-Daten")}},
        {"Logger",{QString::fromUtf8(u8"Registo"),QString::fromUtf8(u8"Log")}},
        {"Add shortcut",{QString::fromUtf8(u8"Adicionar aos atalhos"),QString::fromUtf8(u8"Zu Favoriten hinzuf\u00fcgen")}},
        {"Remove shortcut",{QString::fromUtf8(u8"Remover dos atalhos"),QString::fromUtf8(u8"Aus Favoriten entfernen")}},
        {"Right-click a page in Full or press Ctrl+D to add a shortcut.",{QString::fromUtf8(u8"Na vista Completa, clique com o bot\u00e3o direito numa p\u00e1gina ou prima Ctrl+D para criar um atalho."),QString::fromUtf8(u8"Unter Alle eine Seite mit der rechten Maustaste anklicken oder Strg+D dr\u00fccken.")}},
        {"Quick",{QString::fromUtf8(u8"R\u00e1pida"),QString::fromUtf8(u8"Schnell")}},
        {"Full",{QString::fromUtf8(u8"Completa"),QString::fromUtf8(u8"Alle")}},
        {"1  Connection",{QString::fromUtf8(u8"1  Liga\u00e7\u00e3o"),QString::fromUtf8(u8"1  Verbindung")}},
        {"2  Engine",{QString::fromUtf8(u8"2  Motor"),QString::fromUtf8(u8"2  Motor")}},
        {"3  Sensors",{QString::fromUtf8(u8"3  Sensores"),QString::fromUtf8(u8"3  Sensoren")}},
        {"4  Project",{QString::fromUtf8(u8"4  Projeto"),QString::fromUtf8(u8"4  Projekt")}},
        {"Saves a file on this PC. No ECU write.",{QString::fromUtf8(u8"Guarda um ficheiro no PC sem gravar na ECU."),QString::fromUtf8(u8"Speichert nur auf dem PC. Die ECU bleibt unver\u00e4ndert.")}},
        {"Offline - check USB",{QString::fromUtf8(u8"Offline - verificar USB"),QString::fromUtf8(u8"Offline - USB pr\u00fcfen")}},
        {"Online - view details",{QString::fromUtf8(u8"Online - ver detalhes"),QString::fromUtf8(u8"Online - Details anzeigen")}},
        {"Waiting for data",{QString::fromUtf8(u8"A aguardar dados"),QString::fromUtf8(u8"Warte auf Daten")}},
        {QString::fromUtf8(u8"File"),{QString::fromUtf8(u8"Ficheiro"),QString::fromUtf8(u8"Datei")}},
        {QString::fromUtf8(u8"Edit"),{QString::fromUtf8(u8"Editar"),QString::fromUtf8(u8"Bearbeiten")}},
        {QString::fromUtf8(u8"Desktops"),{QString::fromUtf8(u8"\u00c1reas de trabalho"),QString::fromUtf8(u8"Arbeitsbereiche")}},
        {QString::fromUtf8(u8"Tools"),{QString::fromUtf8(u8"Ferramentas"),QString::fromUtf8(u8"Werkzeuge")}},
        {QString::fromUtf8(u8"Window"),{QString::fromUtf8(u8"Janela"),QString::fromUtf8(u8"Fenster")}},
        {QString::fromUtf8(u8"Update"),{QString::fromUtf8(u8"Atualiza\u00e7\u00e3o"),QString::fromUtf8(u8"Aktualisierung")}},
        {QString::fromUtf8(u8"Help"),{QString::fromUtf8(u8"Ajuda"),QString::fromUtf8(u8"Hilfe")}},
        {QString::fromUtf8(u8"Language"),{QString::fromUtf8(u8"Idioma"),QString::fromUtf8(u8"Sprache")}},
        {QString::fromUtf8(u8"Open Project..."),{QString::fromUtf8(u8"Abrir projeto..."),QString::fromUtf8(u8"Projekt \u00f6ffnen...")}},
        {QString::fromUtf8(u8"Save Project as..."),{QString::fromUtf8(u8"Guardar projeto como..."),QString::fromUtf8(u8"Projekt speichern unter...")}},
        {QString::fromUtf8(u8"Project Comparator..."),{QString::fromUtf8(u8"Comparar projetos..."),QString::fromUtf8(u8"Projekte vergleichen...")}},
        {QString::fromUtf8(u8"Full screen"),{QString::fromUtf8(u8"Ecr\u00e3 inteiro"),QString::fromUtf8(u8"Vollbild")}},
        {QString::fromUtf8(u8"Exit"),{QString::fromUtf8(u8"Sair"),QString::fromUtf8(u8"Beenden")}},
        {QString::fromUtf8(u8"Undo"),{QString::fromUtf8(u8"Anular"),QString::fromUtf8(u8"R\u00fcckg\u00e4ngig")}},
        {QString::fromUtf8(u8"Redo"),{QString::fromUtf8(u8"Refazer"),QString::fromUtf8(u8"Wiederholen")}},
        {QString::fromUtf8(u8"Show undo list.."),{QString::fromUtf8(u8"Hist\u00f3rico de altera\u00e7\u00f5es..."),QString::fromUtf8(u8"\u00c4nderungsverlauf...")}},
        {QString::fromUtf8(u8"Restore desktops"),{QString::fromUtf8(u8"Repor \u00e1reas de trabalho"),QString::fromUtf8(u8"Arbeitsbereiche wiederherstellen")}},
        {QString::fromUtf8(u8"Store desktops"),{QString::fromUtf8(u8"Guardar \u00e1reas de trabalho"),QString::fromUtf8(u8"Arbeitsbereiche speichern")}},
        {QString::fromUtf8(u8"Update channel"),{QString::fromUtf8(u8"Canal de atualiza\u00e7\u00e3o"),QString::fromUtf8(u8"Update-Kanal")}},
        {QString::fromUtf8(u8"About"),{QString::fromUtf8(u8"Acerca de"),QString::fromUtf8(u8"\u00dcber")}},
        {QString::fromUtf8(u8"Write to ECU"),{QString::fromUtf8(u8"Gravar na ECU"),QString::fromUtf8(u8"In ECU schreiben")}},
        {QString::fromUtf8(u8"Firmware / USB DFU"),{QString::fromUtf8(u8"Firmware / USB DFU"),QString::fromUtf8(u8"Firmware / USB DFU")}},
        {QString::fromUtf8(u8"USB DFU status / instructions"),{QString::fromUtf8(u8"Estado e instru\u00e7\u00f5es USB DFU"),QString::fromUtf8(u8"USB DFU \u2013 Status und Anleitung")}},
        {QString::fromUtf8(u8"Test outputs"),{QString::fromUtf8(u8"Testar sa\u00eddas"),QString::fromUtf8(u8"Ausg\u00e4nge testen")}},
        {QString::fromUtf8(u8"Show assigned outputs"),{QString::fromUtf8(u8"Ver sa\u00eddas atribu\u00eddas"),QString::fromUtf8(u8"Zugewiesene Ausg\u00e4nge anzeigen")}},
        {QString::fromUtf8(u8"Show assigned inputs"),{QString::fromUtf8(u8"Ver entradas atribu\u00eddas"),QString::fromUtf8(u8"Zugewiesene Eing\u00e4nge anzeigen")}},
        {QString::fromUtf8(u8"Customize keys"),{QString::fromUtf8(u8"Personalizar teclas"),QString::fromUtf8(u8"Tasten anpassen")}},
        {QString::fromUtf8(u8"Navigation sections..."),{QString::fromUtf8(u8"Sec\u00e7\u00f5es de navega\u00e7\u00e3o..."),QString::fromUtf8(u8"Navigationsbereiche...")}},
        {QString::fromUtf8(u8"General options"),{QString::fromUtf8(u8"Op\u00e7\u00f5es gerais"),QString::fromUtf8(u8"Allgemeine Einstellungen")}},
        {QString::fromUtf8(u8"Logbook"),{QString::fromUtf8(u8"Di\u00e1rio"),QString::fromUtf8(u8"Logbuch")}},
        {QString::fromUtf8(u8"Scope"),{QString::fromUtf8(u8"Oscilosc\u00f3pio"),QString::fromUtf8(u8"Oszilloskop")}},
        {QString::fromUtf8(u8"Graph Log"),{QString::fromUtf8(u8"Registo gr\u00e1fico"),QString::fromUtf8(u8"Grafische Aufzeichnung")}},
        {QString::fromUtf8(u8"Tune Display"),{QString::fromUtf8(u8"Painel de afina\u00e7\u00e3o"),QString::fromUtf8(u8"Abstimmungsanzeige")}},
        {QString::fromUtf8(u8"Connection and sensors..."),{QString::fromUtf8(u8"Liga\u00e7\u00e3o e sensores..."),QString::fromUtf8(u8"Verbindung und Sensoren...")}},
        {QString::fromUtf8(u8"Search settings..."),{QString::fromUtf8(u8"Pesquisar defini\u00e7\u00f5es..."),QString::fromUtf8(u8"Einstellungen suchen...")}},
        {QString::fromUtf8(u8"1. Select ECU"),{QString::fromUtf8(u8"1. Selecionar ECU"),QString::fromUtf8(u8"1. ECU ausw\u00e4hlen")}},
        {QString::fromUtf8(u8"Use selected ECU"),{QString::fromUtf8(u8"Usar ECU selecionada"),QString::fromUtf8(u8"Ausgew\u00e4hlte ECU verwenden")}},
        {QString::fromUtf8(u8"Proteus selected. UAefi locked."),{QString::fromUtf8(u8"Proteus selecionada. UAefi bloqueada."),QString::fromUtf8(u8"Proteus ausgew\u00e4hlt. UAefi gesperrt.")}},
        {QString::fromUtf8(u8"ECU setup"),{QString::fromUtf8(u8"Configura\u00e7\u00e3o da ECU"),QString::fromUtf8(u8"ECU-Einstellungen")}},
        {QString::fromUtf8(u8"Proteus Pinout"),{QString::fromUtf8(u8"Pinagem Proteus"),QString::fromUtf8(u8"Proteus-Pinbelegung")}},
        {QString::fromUtf8(u8"UAefi Pinout"),{QString::fromUtf8(u8"Pinagem UAefi"),QString::fromUtf8(u8"UAefi-Pinbelegung")}},
        {QString::fromUtf8(u8"Sensors and inputs"),{QString::fromUtf8(u8"Sensores e entradas"),QString::fromUtf8(u8"Sensoren und Eing\u00e4nge")}},
        {QString::fromUtf8(u8"Switch inputs"),{QString::fromUtf8(u8"Entradas de interruptores"),QString::fromUtf8(u8"Schaltereing\u00e4nge")}},
        {QString::fromUtf8(u8"CAM 1 signal conditioning"),{QString::fromUtf8(u8"Tratamento do sinal CAM 1"),QString::fromUtf8(u8"Signalaufbereitung CAM 1")}},
        {QString::fromUtf8(u8"CAM 2 sensor"),{QString::fromUtf8(u8"Sensor CAM 2"),QString::fromUtf8(u8"CAM-2-Sensor")}},
        {QString::fromUtf8(u8"Vehicle speed sensor"),{QString::fromUtf8(u8"Sensor de velocidade"),QString::fromUtf8(u8"Geschwindigkeitssensor")}},
        {QString::fromUtf8(u8"Vehicle speed calibration"),{QString::fromUtf8(u8"Calibra\u00e7\u00e3o da velocidade"),QString::fromUtf8(u8"Geschwindigkeit kalibrieren")}},
        {QString::fromUtf8(u8"Oxygen sensor (Lambda)"),{QString::fromUtf8(u8"Sonda lambda"),QString::fromUtf8(u8"Lambdasonde")}},
        {QString::fromUtf8(u8"Throttle position (TPS / ETB 1 main)"),{QString::fromUtf8(u8"Posi\u00e7\u00e3o da borboleta (TPS / ETB 1)"),QString::fromUtf8(u8"Drosselklappenstellung (TPS / ETB 1)")}},
        {QString::fromUtf8(u8"Accelerator pedal (PPS)"),{QString::fromUtf8(u8"Pedal do acelerador (PPS)"),QString::fromUtf8(u8"Gaspedal (PPS)")}},
        {QString::fromUtf8(u8"Intake air temperature (IAT)"),{QString::fromUtf8(u8"Temperatura do ar de admiss\u00e3o (IAT)"),QString::fromUtf8(u8"Ansauglufttemperatur (IAT)")}},
        {QString::fromUtf8(u8"Coolant temperature (CLT)"),{QString::fromUtf8(u8"Temperatura do l\u00edquido de refrigera\u00e7\u00e3o (CLT)"),QString::fromUtf8(u8"K\u00fchlmitteltemperatur (CLT)")}},
        {QString::fromUtf8(u8"Manifold pressure (MAP)"),{QString::fromUtf8(u8"Press\u00e3o do coletor (MAP)"),QString::fromUtf8(u8"Saugrohrdruck (MAP)")}},
        {QString::fromUtf8(u8"Fuel pressure"),{QString::fromUtf8(u8"Press\u00e3o do combust\u00edvel"),QString::fromUtf8(u8"Kraftstoffdruck")}},
        {QString::fromUtf8(u8"Oil pressure"),{QString::fromUtf8(u8"Press\u00e3o do \u00f3leo"),QString::fromUtf8(u8"\u00d6ldruck")}},
        {QString::fromUtf8(u8"Battery voltage"),{QString::fromUtf8(u8"Tens\u00e3o da bateria"),QString::fromUtf8(u8"Batteriespannung")}},
        {QString::fromUtf8(u8"Outputs"),{QString::fromUtf8(u8"Sa\u00eddas"),QString::fromUtf8(u8"Ausg\u00e4nge")}},
        {QString::fromUtf8(u8"PWM outputs"),{QString::fromUtf8(u8"Sa\u00eddas PWM"),QString::fromUtf8(u8"PWM-Ausg\u00e4nge")}},
        {QString::fromUtf8(u8"Fuel pump"),{QString::fromUtf8(u8"Bomba de combust\u00edvel"),QString::fromUtf8(u8"Kraftstoffpumpe")}},
        {QString::fromUtf8(u8"Coolant fan"),{QString::fromUtf8(u8"Ventoinha do radiador"),QString::fromUtf8(u8"K\u00fchlerl\u00fcfter")}},
        {QString::fromUtf8(u8"Main relay"),{QString::fromUtf8(u8"Rel\u00e9 principal"),QString::fromUtf8(u8"Hauptrelais")}},
        {QString::fromUtf8(u8"Engine protection"),{QString::fromUtf8(u8"Prote\u00e7\u00e3o do motor"),QString::fromUtf8(u8"Motorschutz")}},
        {QString::fromUtf8(u8"Engine setup"),{QString::fromUtf8(u8"Configura\u00e7\u00e3o do motor"),QString::fromUtf8(u8"Motoreinstellungen")}},
        {QString::fromUtf8(u8"Engine and cylinders"),{QString::fromUtf8(u8"Motor e cilindros"),QString::fromUtf8(u8"Motor und Zylinder")}},
        {QString::fromUtf8(u8"Crankshaft trigger"),{QString::fromUtf8(u8"Sinal da cambota"),QString::fromUtf8(u8"Kurbelwellensignal")}},
        {QString::fromUtf8(u8"Camshaft synchronization"),{QString::fromUtf8(u8"Sincroniza\u00e7\u00e3o da \u00e1rvore de cames"),QString::fromUtf8(u8"Nockenwellensynchronisation")}},
        {QString::fromUtf8(u8"Battery compensation"),{QString::fromUtf8(u8"Compensa\u00e7\u00e3o da bateria"),QString::fromUtf8(u8"Batteriespannungskorrektur")}},
        {QString::fromUtf8(u8"Fueling"),{QString::fromUtf8(u8"Combust\u00edvel"),QString::fromUtf8(u8"Kraftstoff")}},
        {QString::fromUtf8(u8"Fuel Table"),{QString::fromUtf8(u8"Mapa de combust\u00edvel"),QString::fromUtf8(u8"Kraftstoffkennfeld")}},
        {QString::fromUtf8(u8"AFR Target"),{QString::fromUtf8(u8"AFR alvo"),QString::fromUtf8(u8"AFR-Sollwert")}},
        {QString::fromUtf8(u8"Fuel 3D Graph"),{QString::fromUtf8(u8"Gr\u00e1fico 3D de combust\u00edvel"),QString::fromUtf8(u8"3D-Kraftstoffkennfeld")}},
        {QString::fromUtf8(u8"Fuel calculation"),{QString::fromUtf8(u8"C\u00e1lculo de combust\u00edvel"),QString::fromUtf8(u8"Kraftstoffberechnung")}},
        {QString::fromUtf8(u8"Target lambda"),{QString::fromUtf8(u8"Lambda alvo"),QString::fromUtf8(u8"Lambda-Sollwert")}},
        {QString::fromUtf8(u8"Injector dead time"),{QString::fromUtf8(u8"Tempo morto do injetor"),QString::fromUtf8(u8"Einspritzventil-Totzeit")}},
        {QString::fromUtf8(u8"Warmup enrichment"),{QString::fromUtf8(u8"Enriquecimento a frio"),QString::fromUtf8(u8"Warmlaufanreicherung")}},
        {QString::fromUtf8(u8"Acceleration enrichment"),{QString::fromUtf8(u8"Enriquecimento em acelera\u00e7\u00e3o"),QString::fromUtf8(u8"Beschleunigungsanreicherung")}},
        {QString::fromUtf8(u8"Fuel cut"),{QString::fromUtf8(u8"Corte de combust\u00edvel"),QString::fromUtf8(u8"Kraftstoffabschaltung")}},
        {QString::fromUtf8(u8"Cylinder fuel trim"),{QString::fromUtf8(u8"Corre\u00e7\u00e3o por cilindro"),QString::fromUtf8(u8"Zylinderkorrektur")}},
        {QString::fromUtf8(u8"Lambda correction"),{QString::fromUtf8(u8"Corre\u00e7\u00e3o lambda"),QString::fromUtf8(u8"Lambdakorrektur")}},
        {QString::fromUtf8(u8"Lean protection"),{QString::fromUtf8(u8"Prote\u00e7\u00e3o contra mistura pobre"),QString::fromUtf8(u8"Magerschutz")}},
        {QString::fromUtf8(u8"Injector connections"),{QString::fromUtf8(u8"Liga\u00e7\u00f5es dos injetores"),QString::fromUtf8(u8"Einspritzventilanschl\u00fcsse")}},
        {QString::fromUtf8(u8"Ignition"),{QString::fromUtf8(u8"Igni\u00e7\u00e3o"),QString::fromUtf8(u8"Z\u00fcndung")}},
        {QString::fromUtf8(u8"Ignition Table"),{QString::fromUtf8(u8"Mapa de igni\u00e7\u00e3o"),QString::fromUtf8(u8"Z\u00fcndkennfeld")}},
        {QString::fromUtf8(u8"Ignition 3D Graph"),{QString::fromUtf8(u8"Gr\u00e1fico 3D de igni\u00e7\u00e3o"),QString::fromUtf8(u8"3D-Z\u00fcndkennfeld")}},
        {QString::fromUtf8(u8"Coil connections"),{QString::fromUtf8(u8"Liga\u00e7\u00f5es das bobinas"),QString::fromUtf8(u8"Z\u00fcndspulenanschl\u00fcsse")}},
        {QString::fromUtf8(u8"Coil dwell"),{QString::fromUtf8(u8"Tempo de carga da bobina"),QString::fromUtf8(u8"Spulenladezeit")}},
        {QString::fromUtf8(u8"Air temperature correction"),{QString::fromUtf8(u8"Corre\u00e7\u00e3o da temperatura do ar"),QString::fromUtf8(u8"Lufttemperaturkorrektur")}},
        {QString::fromUtf8(u8"Cylinder ignition trim"),{QString::fromUtf8(u8"Corre\u00e7\u00e3o de igni\u00e7\u00e3o por cilindro"),QString::fromUtf8(u8"Z\u00fcndkorrektur je Zylinder")}},
        {QString::fromUtf8(u8"Rev limiters"),{QString::fromUtf8(u8"Limitadores de rota\u00e7\u00e3o"),QString::fromUtf8(u8"Drehzahlbegrenzer")}},
        {QString::fromUtf8(u8"Parameters"),{QString::fromUtf8(u8"Par\u00e2metros"),QString::fromUtf8(u8"Parameter")}},
        {QString::fromUtf8(u8"Diagnostics"),{QString::fromUtf8(u8"Diagn\u00f3stico"),QString::fromUtf8(u8"Diagnose")}},
        {QString::fromUtf8(u8"Logs"),{QString::fromUtf8(u8"Registos"),QString::fromUtf8(u8"Aufzeichnungen")}},
        {QString::fromUtf8(u8"Text Log"),{QString::fromUtf8(u8"Registo de texto"),QString::fromUtf8(u8"Textprotokoll")}},
        {QString::fromUtf8(u8"Scatter Plot"),{QString::fromUtf8(u8"Dispers\u00e3o"),QString::fromUtf8(u8"Streudiagramm")}},
        {QString::fromUtf8(u8"Engine Status"),{QString::fromUtf8(u8"Estado do motor"),QString::fromUtf8(u8"Motorstatus")}},
        {QString::fromUtf8(u8"Copy report"),{QString::fromUtf8(u8"Copiar relat\u00f3rio"),QString::fromUtf8(u8"Bericht kopieren")}},
        {QString::fromUtf8(u8"Close"),{QString::fromUtf8(u8"Fechar"),QString::fromUtf8(u8"Schlie\u00dfen")}},
        {QString::fromUtf8(u8"Unavailable"),{QString::fromUtf8(u8"Indispon\u00edvel"),QString::fromUtf8(u8"Nicht verf\u00fcgbar")}},
        {QString::fromUtf8(u8"Battery"),{QString::fromUtf8(u8"Bateria"),QString::fromUtf8(u8"Batterie")}},
        {QString::fromUtf8(u8"Fuel"),{QString::fromUtf8(u8"Combust\u00edvel"),QString::fromUtf8(u8"Kraftstoff")}},
        {QString::fromUtf8(u8"AFR target"),{QString::fromUtf8(u8"AFR alvo"),QString::fromUtf8(u8"AFR-Sollwert")}},
        {QString::fromUtf8(u8"SENSOR READINGS"),{QString::fromUtf8(u8"LEITURAS DOS SENSORES"),QString::fromUtf8(u8"SENSORWERTE")}},
        {QString::fromUtf8(u8"Read from ECU"),{QString::fromUtf8(u8"Lido da ECU"),QString::fromUtf8(u8"Aus ECU gelesen")}},
        {QString::fromUtf8(u8"No current data"),{QString::fromUtf8(u8"Sem dados atuais"),QString::fromUtf8(u8"Keine aktuellen Daten")}},
        {QString::fromUtf8(u8"Sensor calibration: %1"),{QString::fromUtf8(u8"Calibra\u00e7\u00e3o dos sensores: %1"),QString::fromUtf8(u8"Sensorkalibrierung: %1")}},
        {QString::fromUtf8(u8"ADC available"),{QString::fromUtf8(u8"ADC dispon\u00edvel"),QString::fromUtf8(u8"ADC verf\u00fcgbar")}},
        {QString::fromUtf8(u8"ADC unavailable"),{QString::fromUtf8(u8"ADC indispon\u00edvel"),QString::fromUtf8(u8"ADC nicht verf\u00fcgbar")}},
        {QString::fromUtf8(u8"External power confirmed"),{QString::fromUtf8(u8"Alimenta\u00e7\u00e3o externa confirmada"),QString::fromUtf8(u8"Externe Versorgung best\u00e4tigt")}},
        {QString::fromUtf8(u8"External power not confirmed"),{QString::fromUtf8(u8"Alimenta\u00e7\u00e3o externa por confirmar"),QString::fromUtf8(u8"Externe Versorgung nicht best\u00e4tigt")}},
        {QString::fromUtf8(u8"ECU uptime: %1 s"),{QString::fromUtf8(u8"ECU ligada h\u00e1 %1 s"),QString::fromUtf8(u8"ECU-Laufzeit: %1 s")}},
        {QString::fromUtf8(u8"synchronised"),{QString::fromUtf8(u8"sincronizado"),QString::fromUtf8(u8"synchronisiert")}},
        {QString::fromUtf8(u8"not synchronised"),{QString::fromUtf8(u8"sem sincroniza\u00e7\u00e3o"),QString::fromUtf8(u8"nicht synchronisiert")}},
        {QString::fromUtf8(u8"Open project values may differ from ECU data."),{QString::fromUtf8(u8"Os valores do projeto podem diferir dos da ECU."),QString::fromUtf8(u8"Projektwerte k\u00f6nnen von den ECU-Daten abweichen.")}},
        {QString::fromUtf8(u8"No live sample. Select Proteus and connect the ECU over USB. Measurements are cleared when communication stops."),{QString::fromUtf8(u8"Sem dados. Selecione Proteus e ligue a ECU por USB. As leituras s\u00e3o limpas ao desligar."),QString::fromUtf8(u8"Keine Daten. Proteus ausw\u00e4hlen und ECU \u00fcber USB verbinden. Bei Verbindungsabbruch werden die Messwerte gel\u00f6scht.")}},
        {QString::fromUtf8(u8"Proteus | Connection and sensors"),{QString::fromUtf8(u8"Proteus | Liga\u00e7\u00e3o e sensores"),QString::fromUtf8(u8"Proteus | Verbindung und Sensoren")}},
        {QString::fromUtf8(u8"Trigger: %1 | Errors: %2"),{QString::fromUtf8(u8"Sinal: %1 | Erros: %2"),QString::fromUtf8(u8"Trigger: %1 | Fehler: %2")}},
        {QString::fromUtf8(u8"ECU DATA | Generation %1"),{QString::fromUtf8(u8"DADOS DA ECU | Gera\u00e7\u00e3o %1"),QString::fromUtf8(u8"ECU-DATEN | Generation %1")}},
        {QString::fromUtf8(u8" | Last sample %1 s ago"),{QString::fromUtf8(u8" | \u00daltima leitura h\u00e1 %1 s"),QString::fromUtf8(u8" | Letzter Messwert vor %1 s")}},
        {QString::fromUtf8(u8"Online | ECU connected"),{QString::fromUtf8(u8"Online | ECU ligada"),QString::fromUtf8(u8"Online | ECU verbunden")}},
        {QString::fromUtf8(u8"Online | USB bench connection; external ECU power not confirmed"),{QString::fromUtf8(u8"Online | USB ligado, alimenta\u00e7\u00e3o externa por confirmar"),QString::fromUtf8(u8"Online | USB verbunden, externe Versorgung nicht best\u00e4tigt")}},
        {QString::fromUtf8(u8"Offline | Waiting for ECU"),{QString::fromUtf8(u8"Offline | A aguardar ECU"),QString::fromUtf8(u8"Offline | Warten auf ECU")}},
        {QString::fromUtf8(u8"Offline | Detecting ECU"),{QString::fromUtf8(u8"Offline | A procurar ECU"),QString::fromUtf8(u8"Offline | ECU wird gesucht")}},
        {QString::fromUtf8(u8"ECU disconnected"),{QString::fromUtf8(u8"ECU desligada"),QString::fromUtf8(u8"ECU getrennt")}},
        {QString::fromUtf8(u8"ECU live: uptime %1 s | ADC %2 | trigger %3 | RPM/MAP/Lambda/CLT mask 0x%4 | trigger errors %5"),{QString::fromUtf8(u8"ECU ligada h\u00e1 %1 s | ADC %2 | Sinal %3 | RPM/MAP/Lambda/CLT 0x%4 | Erros %5"),QString::fromUtf8(u8"ECU-Laufzeit %1 s | ADC %2 | Trigger %3 | RPM/MAP/Lambda/CLT 0x%4 | Fehler %5")}},
        {QString::fromUtf8(u8"unavailable"),{QString::fromUtf8(u8"indispon\u00edvel"),QString::fromUtf8(u8"nicht verf\u00fcgbar")}},
        {QString::fromUtf8(u8" (no sync, ECU reports zero)"),{QString::fromUtf8(u8" (sem sincroniza\u00e7\u00e3o, ECU indica zero)"),QString::fromUtf8(u8" (ohne Synchronisation, ECU meldet null)")}},
    };
    QString display(const QString &source) const {
        if(code=="en")return source;
        const auto it=labels.constFind(source);
        return it==labels.cend()?source:it.value().at(code=="de"?1:0);
    }
    static QString normalized(const QString &text) {
        return text.normalized(QString::NormalizationForm_D).toCaseFolded()
            .remove(QRegularExpression(QStringLiteral("[\\p{M}]")));
    }
    bool matches(const QString &source,const QString &query) const {
        if(source.contains(query,Qt::CaseInsensitive))return true;
        const auto term=normalized(query);
        for(const auto &label:labels.value(source))
            if(normalized(label).contains(term))return true;
        return false;
    }
};
// Translate only what is drawn. Tree labels are persistent settings keys.
class TuningTree final : public QTreeWidget {
public:
    using QTreeWidget::QTreeWidget;
protected:
    void drawBranches(QPainter *p,const QRect &rect,const QModelIndex &idx) const override {
        p->save();
        const int step=indentation(),x=rect.right()-step/2,y=rect.center().y();
        p->setPen(QPen(QColor("#b0b0b0"),1,Qt::DotLine));
        auto level=idx;
        int line=x;
        while(level.isValid()){
            const bool more=level.row()+1<model()->rowCount(level.parent());
            if(level==idx || more)p->drawLine(line,rect.top(),line,more?rect.bottom():y);
            level=level.parent();line-=step;
        }
        p->drawLine(x,y,rect.right(),y);
        if(model()->hasChildren(idx)){
            p->fillRect(x-4,y-4,9,9,QColor("#e7e7e7"));
            p->setPen(QColor("#222222"));p->drawLine(x-3,y,x+3,y);
            if(!isExpanded(idx))p->drawLine(x,y-3,x,y+3);
        }
        p->restore();
    }
};
class ConsoleTreeLabels final : public QStyledItemDelegate {
    QSharedPointer<ConsoleWords> words;
public:
    ConsoleTreeLabels(QTreeWidget *tree,QSharedPointer<ConsoleWords> w)
        :QStyledItemDelegate(tree),words(w){}
    void initStyleOption(QStyleOptionViewItem *option,const QModelIndex &index) const override {
        QStyledItemDelegate::initStyleOption(option,index);
        option->text=words->display(option->text);
    }
};
}

MainWindow::MainWindow(QWidget *parent, StartupProgress startupProgress) : QMainWindow(parent) {
    auto *ecuSelection=new tunuino::ProjectEcuSelection(this);
    setWindowTitle("Tunuino Console");
    resize(1400, 850);
    // First MDI migration stage: retain the existing tab controller and ECU
    // connections, but host it in a movable, resizable, closable workspace window.
    auto *workspace = new QMdiArea(this);
    workspace->setObjectName(QStringLiteral("TunuinoWorkspace"));
    workspace->setViewMode(QMdiArea::SubWindowView);
    workspace->setBackground(QBrush(QColor(0, 0, 0)));
    setCentralWidget(workspace);
    auto *boundsGuard = new WorkspaceBoundsGuard(workspace);
    auto toolBusy=QSharedPointer<bool>::create(false);
    auto toolReply=QSharedPointer<std::function<void(const QByteArray&)>>::create();
    auto toolRuntime=QSharedPointer<bool>::create(false);
    auto toolLease=QSharedPointer<quint64>::create(0);
    // Hidden page registry only; no legacy "Tables and configuration" MDI window.
    auto *tabs = new QTabWidget(this);
    tabs->hide();
    auto settingsWindows = QSharedPointer<QVector<QPointer<QMdiSubWindow>>>::create(6);
    const auto openSettingsPage = [this, workspace, tabs, settingsWindows, boundsGuard,ecuSelection](int index) {
        if(!ecuSelection->proteus())return;
        if (index < 3 || index >= tabs->count()) return;
        auto &existing = (*settingsWindows)[index];
        if (!existing) {
            QWidget *page = tabs->widget(index);
            if (!page) return;
            const QString title = tabs->tabText(index);
            tabs->removeTab(index);
            page->setParent(nullptr);
            tabs->insertTab(index, new QWidget(tabs), title);
            auto *window = workspace->addSubWindow(page);
            window->setWindowTitle(title);window->setProperty("desktopWindowId",QString("settings:%1").arg(index));
            window->setAttribute(Qt::WA_DeleteOnClose, false);
            window->resize(1000, 740);
            existing = window;
            boundsGuard->watch(window);
        }
        existing->showNormal();
        if (existing->widget()) existing->widget()->show();
        existing->show();
        workspace->setActiveSubWindow(existing);
        existing->raise();
    };
    // Graph windows are independent from their map tables and can be closed
    // and reopened from the navigation tree without discarding ECU data.
    auto tuneWindow=QSharedPointer<QPointer<QMdiSubWindow>>::create();
    auto parameterNavigation=QSharedPointer<std::function<void(QString)>>::create();
    auto toolNavigation=QSharedPointer<std::function<void(int)>>::create();
    const auto openTuneDisplay=[=]{
        if(!ecuSelection->proteus())return;
        if(!*tuneWindow)return;auto *window=tuneWindow->data();
        if(window->isMinimized())window->showNormal();else window->show();
        window->widget()->show();workspace->setActiveSubWindow(window);window->raise();
    };
    auto fuelGraphWindow = QSharedPointer<QPointer<QMdiSubWindow>>::create();
    auto ignitionGraphWindow = QSharedPointer<QPointer<QMdiSubWindow>>::create();
    auto afrGraphWindowRef=QSharedPointer<QPointer<QMdiSubWindow>>::create();
    auto mapWindows = QSharedPointer<QVector<QPointer<QMdiSubWindow>>>::create(3);
    auto *navigationDock = new QDockWidget(tr("TUNUINO  |  Navigation"), this);
    navigationDock->setObjectName("NavigationDock");
    auto *navigationPanel = new QWidget(navigationDock);
    auto *navigationLayout = new QVBoxLayout(navigationPanel);
    navigationLayout->setContentsMargins(4, 4, 4, 4);
    navigationLayout->setSpacing(2);
    navigationPanel->setStyleSheet("QWidget{background:#080808;} QLineEdit{background:#f1f1f1;color:#171717;border:1px solid #878787;padding:3px;}");
    auto *navigationSearch = new QLineEdit(navigationPanel);
    navigationSearch->setPlaceholderText(tr("Search settings..."));
    navigationSearch->setClearButtonEnabled(true);
    navigationSearch->setObjectName("navigationSearch");
    navigationLayout->addWidget(navigationSearch);
    auto consoleWords=QSharedPointer<ConsoleWords>::create();
    if(consoleWords->code!="de" && consoleWords->code!="pt")consoleWords->code="en";
    const auto uiText=[consoleWords](const QString &source){return consoleWords->display(source);};
    // The target selector stays available even when both docks and shortcuts are hidden.
    // Start owns the visible controls. Keep the project selection logic and guards.
    ecuSelection->hide();
    auto *pickerChoice=ecuSelection->findChild<QComboBox*>("projectEcuChoice");
    auto *pickerApply=ecuSelection->findChild<QPushButton*>("projectEcuApply");
    auto *pickerMessage=ecuSelection->findChild<QLabel*>("projectEcuState");
    auto *headerBrand=new QLabel(menuBar());
    headerBrand->setPixmap(QPixmap(":/branding/tunuino.png").scaled(94,26,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    headerBrand->setContentsMargins(6,1,8,1);
    menuBar()->setCornerWidget(headerBrand,Qt::TopRightCorner);
    const auto updateEcuPicker=[=]{
        const bool pt=consoleWords->code=="pt", de=consoleWords->code=="de";
        const auto active=ecuSelection->selected();
        const auto candidate=pickerChoice->currentData().toString();
        const bool pending=!candidate.isEmpty() && candidate!=active;
        pickerApply->setText(pt?"Aplicar":de?QString::fromUtf8(u8"\u00dcbernehmen"):"Apply");
        pickerApply->setToolTip(uiText("Use selected ECU"));
        pickerApply->setEnabled(pending);
    };
    connect(pickerChoice,&QComboBox::currentIndexChanged,this,[=](int index){
        if(index==0 && !ecuSelection->selected().isEmpty()){
            QSignalBlocker blocker(pickerChoice);
            pickerChoice->setCurrentIndex(pickerChoice->findData(ecuSelection->selected()));
        }
        updateEcuPicker();
    });
    connect(pickerApply,&QPushButton::clicked,this,[=]{
        updateEcuPicker();
        if(pickerMessage->text().startsWith("Finish the active")){
            statusBar()->showMessage(consoleWords->code=="pt"?"Termine a tarefa em curso antes de mudar de ECU."
                :consoleWords->code=="de"?"Beenden Sie den laufenden Vorgang vor dem ECU-Wechsel.":pickerMessage->text(),8000);
        }
    });
    auto *navigationTree = new QTreeWidget(navigationPanel);
    navigationTree->setItemDelegate(new ConsoleTreeLabels(navigationTree,consoleWords));
    navigationTree->setObjectName("MainNavigation");navigationTree->setStyleSheet("QTreeWidget{font-family:'Segoe UI';font-size:10pt;}QTreeWidget::item{padding:1px 0;min-height:21px;}QTreeWidget::item:selected{background:#a7161a;color:white;}");navigationTree->setIconSize(QSize(18,18));
    navigationTree->setHeaderHidden(true);
    navigationTree->setIndentation(16);
    navigationTree->setMinimumWidth(200);
    navigationTree->setUniformRowHeights(true);
    navigationLayout->addWidget(navigationTree, 1);
    auto *navTitle=new QWidget(navigationDock);
    navTitle->setFixedHeight(1);
    navigationDock->setTitleBarWidget(navTitle);
    navigationDock->setMinimumWidth(242);
    navigationDock->setStyleSheet("QDockWidget::title{background:#050505;color:#e8e8e8;padding:2px;border:0;}");
    navigationDock->setWidget(navigationPanel);
    addDockWidget(Qt::LeftDockWidgetArea, navigationDock);
    const auto addCategory = [=](const QString &name, const QList<QPair<QString,int>> &children) {
        auto *category = new QTreeWidgetItem(navigationTree, QStringList(name));
        QFont font = category->font(0);
        font.setBold(true);
        category->setFont(0, font);
        for (const auto &child : children) {
            auto *item = new QTreeWidgetItem(category, QStringList(child.first));
            item->setData(0, Qt::UserRole, child.second);
        }
        return category;
    };
    const auto parameterItem=[=](QTreeWidgetItem *parent,const QString &name,const QString &key){
        auto *item=new QTreeWidgetItem(parent,{name});
        item->setData(0,Qt::UserRole,100);
        item->setData(0,Qt::UserRole+1,key);
        item->setIcon(0,tunuino::CalibrationAppearance::icon(tunuino::CalibrationAppearance::Parameters));
        return item;
    };
    auto *sensorsCategory = addCategory(tr("Sensors and inputs"), {});
    auto *switchItem=parameterItem(sensorsCategory,tr("Switch inputs"),"inputs.switches");
    auto *digital = new QTreeWidgetItem(sensorsCategory, {tr("Digital inputs")});
    parameterItem(digital, tr("CAM 1 signal conditioning"), "inputs.cam1");
    parameterItem(digital, tr("CAM 2 sensor"), "inputs.cam2");
    parameterItem(digital, tr("Vehicle speed sensor"), "inputs.vss");
    parameterItem(digital, tr("Vehicle speed calibration"), "speed.vehicle");
    parameterItem(sensorsCategory, tr("Oxygen sensor (Lambda)"), "sensor:Lambda");
    auto *position = new QTreeWidgetItem(sensorsCategory, {tr("Throttle and pedal position")});
    parameterItem(position, tr("Throttle position (TPS / ETB 1 main)"), "sensor:TPS");
    parameterItem(position, tr("ETB 1 TPS check"), "etb.1.sensors");
    parameterItem(position, tr("ETB 2 throttle position"), "etb.2.sensors");
    parameterItem(position, tr("Accelerator pedal (PPS)"), "etb.pedal");
    auto *temperature = new QTreeWidgetItem(sensorsCategory, {tr("Temperature")});
    parameterItem(temperature, tr("Intake air temperature (IAT)"), "sensor:IAT");
    parameterItem(temperature, tr("Coolant temperature (CLT)"), "sensor:CLT");
    auto *pressure = new QTreeWidgetItem(sensorsCategory, {tr("Pressure")});
    parameterItem(pressure, tr("Manifold pressure (MAP)"), "sensor:MAP");
    parameterItem(pressure, tr("Fuel pressure"), "sensor:Fuel pressure");
    parameterItem(pressure, tr("Oil pressure"), "sensor:Oil pressure");
    parameterItem(sensorsCategory, tr("Battery voltage"), "sensor:Battery");
    parameterItem(sensorsCategory, tr("Flex fuel"), "fuel.flex");

    auto *outputs = addCategory(tr("Outputs"), {});
    parameterItem(outputs, tr("PWM outputs"), "outputs.pwm");
    parameterItem(outputs, tr("Fuel pump"), "outputs.pump");
    parameterItem(outputs, tr("Coolant fan"), "outputs.fan");
    parameterItem(outputs, tr("Main relay"), "outputs.main");

    for (const auto &spec : tunuino::projectOutputs(false))
        parameterItem(outputs, spec.title, "projectOutput."+spec.key);
    for (const auto &spec : tunuino::projectOutputs(true)) {
        if (spec.key=="idle" || spec.key=="boost") {
            auto *item=parameterItem(outputs,spec.title,"projectOutput."+spec.key);
            item->setData(0,Qt::UserRole+2,"UAefi");
        }
    }

    auto *protection = addCategory(tr("Engine protection"), {});
    parameterItem(protection,tr("Oil pressure"),"protection.oil");

    auto *engineCategory=addCategory(tr("Engine setup"),{});
    parameterItem(engineCategory,tr("Engine and cylinders"),"ignition.firing");
    parameterItem(engineCategory,tr("Crankshaft trigger"),"ignition.primary");
    parameterItem(engineCategory,tr("Camshaft synchronization"),"ignition.phase");
    parameterItem(engineCategory,tr("Battery compensation"),"voltage.compensation");

    auto *fuelingCategory=addCategory(tr("Fueling"),{
        {tr("Fuel Table"),0},{tr("AFR Target"),2},{tr("Fuel 3D Graph"),7},{tr("Autotune"),12}});
    for(const auto &entry:QList<QPair<QString,QString>>{
        {tr("Fuel calculation"),"fuel.general"},{tr("Target lambda"),"fuel.target"},
        {tr("Injector dead time"),"injectors.deadtime"},{tr("Warmup enrichment"),"fuel.corrections"},
        {tr("Acceleration enrichment"),"fuel.acceleration"},{tr("Fuel cut"),"fuel.cut"},
        {tr("Cylinder fuel trim"),"fuel.trim"},{tr("Lambda correction"),"fuel.shortterm"},
        {tr("Lean protection"),"fuel.guard"},{tr("Injector connections"),"fuel.connections"}})
        parameterItem(fuelingCategory,entry.first,entry.second);

    auto *ignitionCategory=addCategory(tr("Ignition"),{
        {tr("Ignition Table"),1},{tr("Ignition 3D Graph"),8}});
    parameterItem(ignitionCategory,tr("Coil connections"),"ignition.connections");
    parameterItem(ignitionCategory,tr("Coil dwell"),"coils.dwell");
    parameterItem(ignitionCategory,tr("Air temperature correction"),"ignition.iat");
    parameterItem(ignitionCategory,tr("Cylinder ignition trim"),"ignition.trim");
    parameterItem(ignitionCategory,tr("Rev limiters"),"ignition.limit");

    auto *vvtCategory=addCategory(tr("VVT"),{});
    parameterItem(vvtCategory,tr("VTEC control"),"vtec.setup");
    parameterItem(vvtCategory,tr("CAM 1 control"),"vvt.parameters");
    parameterItem(vvtCategory,tr("CAM 1 PID"),"vvt.pid");
    parameterItem(vvtCategory,tr("CAM 1 target 1"),"vvt.table");
    parameterItem(vvtCategory,tr("CAM 1 target 2"),"vvt.table2");
    parameterItem(vvtCategory,tr("CAM 2 control"),"vvt.cam2.parameters");
    parameterItem(vvtCategory,tr("CAM 2 PID"),"vvt.cam2.pid");
    parameterItem(vvtCategory,tr("CAM 2 target 1"),"vvt.cam2.table");
    parameterItem(vvtCategory,tr("CAM 2 target 2"),"vvt.cam2.table2");

    auto *etbCategory=addCategory(tr("ETB"),{});
    for(int channel=1;channel<=2;++channel){auto *child=new QTreeWidgetItem(etbCategory,QStringList(tr("ETB %1").arg(channel)));const QString prefix=QString("etb.%1.").arg(channel);parameterItem(child,tr("Parameters"),prefix+"setup");parameterItem(child,tr("PID"),prefix+"pid");parameterItem(child,tr("Autotune"),prefix+"autotune");}

    auto *diagnosticsCategory=addCategory(tr("Diagnostics"),{
        {tr("Trigger Scope"),11},{tr("Live gauges"),13},{tr("Engine Status"),9}});
    for(const auto &entry:QList<QPair<QString,QString>>{
        {tr("Sensor readings"),"inputs.monitor"},{tr("Crankshaft signal"),"inputs.crank"},
        {tr("CAM 1 signal"),"inputs.cam1.monitor"},{tr("CAM 1 pulses"),"inputs.cam1.pulses"},{tr("CAM 2 signal"),"inputs.cam2.signal"},{tr("CAM 2 pulses"),"inputs.cam2.monitor"},{tr("VVT CAM 2 status"),"vvt.cam2.monitor"},
        {tr("Fuel and oil pressure"),"inputs.pressure.monitor"},{tr("Vehicle speed"),"speed.monitor"},
        {tr("VVT status"),"vvt.monitor"},{tr("VTEC status"),"vtec.monitor"}})
        parameterItem(diagnosticsCategory,entry.first,entry.second);
    auto *logCategory=addCategory(tr("Logs"),{{tr("Graph Log"),4},{tr("Tune Display"),10}});
    parameterItem(logCategory,tr("Text Log"),"analysis.text");
    parameterItem(logCategory,tr("Scatter Plot"),"analysis.scatter");
    auto engineStatusDockRef = QSharedPointer<QPointer<QDockWidget>>::create();
    const auto openNavigationPage=[tabs, workspace, openSettingsPage, fuelGraphWindow, ignitionGraphWindow, engineStatusDockRef, mapWindows, afrGraphWindowRef, openTuneDisplay, toolNavigation, parameterNavigation](QTreeWidgetItem *item, int) {
        if(!item->data(0,Qt::UserRole).isValid()){item->setExpanded(!item->isExpanded());return;}
        const int index = item->data(0, Qt::UserRole).toInt();
        if(item->data(0,Qt::UserRole+1).isValid()){if(*parameterNavigation)(*parameterNavigation)(item->data(0,Qt::UserRole+1).toString());}
        else if(item->parent()&&(index==11||index==12||index==17)){if(*toolNavigation)(*toolNavigation)(index);}
        else if(item->parent()&&index==13){if(*parameterNavigation)(*parameterNavigation)("runtime.gauges");}
        else if(item->parent()&&index==10){openTuneDisplay();}
        else if (item->parent() && index == 9) {
            if (*engineStatusDockRef) { (*engineStatusDockRef)->show(); (*engineStatusDockRef)->raise(); }
        } else if (item->parent() && (index == 7 || index == 8)) {
            auto window = (index == 7) ? *fuelGraphWindow : *ignitionGraphWindow;
            if (window) { window->showNormal(); if (window->widget()) window->widget()->show(); window->update(); workspace->setActiveSubWindow(window); }
        } else if (item->parent() && index >= 0 && index <= 2 && (*mapWindows)[index]) {
            auto window = (*mapWindows)[index];
            if(!window->property("generalSizeApplied").toBool()){const int widths[]={560,780,1000};window->resize(widths[qBound(0,tunuino::option("table3Size",2),2)],650);window->setProperty("generalSizeApplied",true);if(tunuino::option("table3Appearance",1)==0){auto graph=index==0?*fuelGraphWindow:index==1?*ignitionGraphWindow:*afrGraphWindowRef;if(graph){graph->showNormal();graph->widget()->show();const int half=workspace->viewport()->width()/2;window->setGeometry(0,0,half,workspace->viewport()->height());graph->setGeometry(half,0,half,workspace->viewport()->height());}}}
            window->showNormal();
            if (window->widget()) window->widget()->show();
            window->show();
            workspace->setActiveSubWindow(window);
            window->raise();
        } else if (item->parent() && index >= 0 && index < tabs->count()) {
            openSettingsPage(index);
        }
        else if (!item->parent()) item->setExpanded(!item->isExpanded());
    };
    connect(navigationTree,&QTreeWidget::itemClicked,tabs,openNavigationPage);
    connect(navigationSearch, &QLineEdit::textChanged, navigationTree, [navigationTree,consoleWords](const QString &query) {
        const QString term = query.trimmed();
        std::function<bool(QTreeWidgetItem*,bool)> filter=[&](QTreeWidgetItem *item,bool inherited){const bool own=inherited||term.isEmpty()||consoleWords->matches(item->text(0),term);bool match=own;for(int i=0;i<item->childCount();++i)match=filter(item->child(i),own)||match;item->setHidden(!match);if(!term.isEmpty()&&match)item->setExpanded(true);return match;};
        for(int i=0;i<navigationTree->topLevelItemCount();++i){auto *category=navigationTree->topLevelItem(i);const bool match=filter(category,false);category->setHidden(!match||!QSettings().value("tools/strategies/"+category->text(0),true).toBool());}
    });
    fuelingCategory->setExpanded(true);
    // Context inspector on the right; dockable and resizable independently of map grids.
    auto *inspectorDock = new QDockWidget(tr("TUNUINO  |  Configuration"), this);
    inspectorDock->setObjectName(QStringLiteral("ConfigurationInspectorDock"));
    inspectorDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    inspectorDock->setMinimumWidth(210);
    auto *inspectorBody = new QWidget(inspectorDock);
    auto *inspectorLayout = new QVBoxLayout(inspectorBody);
    auto *inspectorTitle = new QLabel(tr("Table information"), inspectorBody);
    inspectorTitle->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 11pt; color: #e69a32;"));
    inspectorLayout->addWidget(inspectorTitle);
    auto *inspectorDescription = new QLabel(inspectorBody);
    inspectorDescription->setWordWrap(true);
    inspectorLayout->addWidget(inspectorDescription);
    auto *inspectorSafety = new QLabel(tr("Calibration writes require a fresh ECU read, stopped engine and disarmed outputs."), inspectorBody);
    inspectorSafety->setWordWrap(true);
    inspectorSafety->setStyleSheet(QStringLiteral("color: #b8b8b8;"));
    inspectorLayout->addWidget(inspectorSafety);
    inspectorLayout->addStretch(1);
    inspectorDock->setWidget(inspectorBody);
    addDockWidget(Qt::RightDockWidgetArea, inspectorDock);
    inspectorDock->hide();
    resizeDocks({navigationDock, inspectorDock}, {235, 260}, Qt::Horizontal);
    const QStringList inspectorNotes = {
        tr("Fuel / VE table. ECU values must be read and verified before use."),
        tr("Ignition advance table. Verify trigger configuration and timing before running an engine."),
        tr("AFR target table. Confirm sensor calibration and operating conditions."),
        tr("Offline base maps. Illustrative examples are not calibrated engine tunes."),
        tr("Datalogging. Runtime channels and capture status."),
        tr("Firmware management. Check board identity before flashing."),
        tr("Calibration and setup. Configure sensors and engine parameters.")
    };
    connect(tabs, &QTabWidget::currentChanged, inspectorDescription, [inspectorTitle, inspectorDescription, inspectorNotes, tabs](int index) {
        inspectorTitle->setText(tabs->tabText(index));
        inspectorDescription->setText(index >= 0 && index < inspectorNotes.size() ? inspectorNotes.at(index) : QString());
    });
    inspectorDescription->setText(inspectorNotes.first());

    // Calibration workspace; explicit map writes are provided by the ECU menu.
    auto *fuelPage = new QWidget(tabs);
    auto *fuelLayout = new QVBoxLayout(fuelPage);
    fuelLayout->setContentsMargins(10, 10, 10, 10);
    fuelLayout->setSpacing(8);
    auto *fuelActions = new QWidget(fuelPage);
    auto *fuelActionsLayout = new QHBoxLayout(fuelActions);
    fuelActionsLayout->setContentsMargins(0, 0, 0, 0);
    auto *fuelRead = new QPushButton(tr("Read from ECU"), fuelActions);
    auto *fuelSave = new QPushButton(tr("Write to ECU"), fuelActions);
    fuelRead->setEnabled(false);
    fuelSave->setEnabled(false);
    fuelRead->setToolTip(QString());
    fuelSave->setToolTip(tr("Write the active Fuel Table through ECU > Write to ECU (F2)."));
    fuelRead->hide();
    fuelActionsLayout->addWidget(fuelSave);
    fuelActionsLayout->addStretch();
    fuelLayout->addWidget(fuelActions);
    const QStringList defaultRpmAxis = {QStringLiteral("200"), QStringLiteral("400"), QStringLiteral("600"), QStringLiteral("800"), QStringLiteral("1000"), QStringLiteral("1500"), QStringLiteral("2000"), QStringLiteral("2500"), QStringLiteral("3000"), QStringLiteral("3500"), QStringLiteral("4000"), QStringLiteral("4500"), QStringLiteral("5000"), QStringLiteral("5500"), QStringLiteral("6000"), QStringLiteral("7000")};
    const QStringList defaultMapAxis = {QStringLiteral("105"), QStringLiteral("100"), QStringLiteral("90"), QStringLiteral("80"), QStringLiteral("75"), QStringLiteral("70"), QStringLiteral("65"), QStringLiteral("60"), QStringLiteral("55"), QStringLiteral("50"), QStringLiteral("45"), QStringLiteral("40"), QStringLiteral("35"), QStringLiteral("30"), QStringLiteral("25"), QStringLiteral("20")};
    // Tunuino default offline tables: 16x16 cells in ascending MAP order.
    // Compact byte-packed values; AFR uses tenths. Display rows are reversed
    // so MAP increases from bottom to top. No ECU write is performed here.
    const QByteArray fuelDefaults = QByteArray::fromBase64("TExQNyUlIywqKiopKSkpKUxGUC4iJiMqMzIxMC8uLi5NTVUzKC4qNzQ0NDQ0NDQ0TE5RQTMzLz41NjY3Nzg4OFFZWj81OTU8NTY3ODk6OjpVWls4LzItNjs7Ozs7Ozs7V1pcQTU0NDtFREJBQD8+PlRZXUQ7NjU9RUVFRD5ERERWWWRFQTw7Qz09PDw8Ozs7SEtZR0JBQEM9PT4+Pj8/P01NWUZIRkRFP0JER0lMTU1OVFpITE1NUVZVVVRUU1NTTlZaTFhaWVZdXV1dXV1dXU5WXVFfYF9oYmNjZGVmZmZOVl5TY2ZrgI2JhYB8eHZ2T1RmYmttdIabjIeCeXh4eA==");
    const QByteArray ignitionDefaults = QByteArray::fromBase64("Dw0PGBkcHyEiIyQlJiYnKA8NDxgZHB8hIiMkJSYmJygPDQ8YGRwfISIjJCUmJicoDw0PGBkcHyEiIiQlJSUmJw8NDxcYHB8gIiIkJSUlJicPDRAXGBwfICEiIyQkJCUmDw0RFxgbHh8gISIjJCQlJg8NEBcYGx4fICEiIyQkJSYODRAXGBodHyAhIiMjIyQkDg0QERIUHR4fICEiIiIjIw4NEBESFB0eHyAgISEhIiIODREREhQaGx8fICAgICEhDQ0RERIUGhseHh8fHx8gIA0OERESFBobHh4eHh4eHx8NDxEREhMZGh0dHR0dHR0dDQ8RERITGxwcHBwQHBwcHA==");
    // Three trailing AFR samples were absent in the imported data; temporarily
    // repeat the last supplied sample to complete the 16x16 display grid.
    const QByteArray afrDefaults = QByteArray::fromBase64("k5OTlJeXlpOTk5OTk5OTk5OTk5SXl5aTk5OTk5OTk5OTk5OUl5eWk5OTk5OTk5OTlJaWlZOSkpKRkZCQkJOTk5SVlpSSkI+OjYyMjIyTk5OTlJWTko2Mi4mIh4eHj4+Pk5OTko6KioqIh4aGho6OjpOTk5GMiIiIhoWDg4ONjY6RkY+MiIOCgoKBgYGBjY2Ojo2MiYaCgoGBgYGBgY2NjouIiIaDgYGBgYCAgICMjIyHhoaEgoGBgYCAgICAiYmJgIGBgYCAgICAgICAgIaGhoCBgIB/f39/f39/f3+Dg4OAgH9+fn5+fn5+fn5+gICAgIB/fX19fX19fX19fX19fQ==");
    const QStringList fuelRpmBins = QStringLiteral("500,700,900,1500,2100,2900,3800,4700,5500,5700,5900,6100,6300,6700,7000,7200").split(',');
    const QStringList fuelMapBins = QStringLiteral("16,26,30,36,40,46,50,56,60,66,70,76,86,90,96,100").split(',');
    const QStringList ignitionRpmBins = QStringLiteral("500,1000,1500,2000,2500,3000,3500,4000,4500,5000,5500,6000,6300,6700,7000,7200").split(',');
    const QStringList ignitionMapBins = QStringLiteral("10,16,20,26,30,36,40,46,50,56,66,74,80,88,96,100").split(',');
    const QStringList afrRpmBins = QStringLiteral("500,700,900,1500,2100,2900,3800,4700,5500,5700,5900,6100,6300,6700,7000,7200").split(',');
    const QStringList afrMapBins = fuelMapBins;
    auto fillDefaultTable = [](QTableWidget *table, const QByteArray &packed, double divisor, const QStringList &mapAxis) {
        if (packed.size() != 256 || mapAxis.size() != 16) return;
        QStringList verticalLabels;
        for (int row = 0; row < 16; ++row) {
            const int sourceRow = 15 - row;
            verticalLabels.append(mapAxis.at(sourceRow));
            for (int col = 0; col < 16; ++col) {
                const int raw = static_cast<unsigned char>(packed.at(sourceRow * 16 + col));
                auto *item = new QTableWidgetItem(QString::number(raw / divisor, 'f', divisor == 1.0 ? 0 : 1));
                item->setTextAlignment(Qt::AlignCenter);
                table->setItem(row, col, item);
            }
        }
        table->setVerticalHeaderLabels(verticalLabels);
    };
    // Heatmap for the 2D calibration grids. The color range follows the
    // actual numeric cells and is refreshed after edits or opening a map.
    auto installMapHeatmap = [this](QTableWidget *table) {
        // Improve numeric readability without changing window geometry or cell sizes.
        QFont valueFont = table->font();
        valueFont.setPointSize(9);
        valueFont.setWeight(QFont::Bold);
        table->setFont(valueFont);
        const auto recolor = [table]() {
            // Read preferences once per grid, not once for every cell.
            const int scheme=tunuino::option("scheme",0);
            double minimum = 1e100, maximum = -1e100;
            for (int row = 0; row < table->rowCount(); ++row)
                for (int col = 0; col < table->columnCount(); ++col) {
                    const auto *item = table->item(row, col);
                    bool ok = false;
                    const double value = item ? item->text().toDouble(&ok) : 0.0;
                    if (!ok || !std::isfinite(value)) continue;
                    minimum = (std::min)(minimum, value);
                    maximum = (std::max)(maximum, value);
                }
            const double range = (std::max)(0.001, maximum - minimum);
            QSignalBlocker blocker(table);
            for (int row = 0; row < table->rowCount(); ++row)
                for (int col = 0; col < table->columnCount(); ++col) {
                    auto *item = table->item(row, col);
                    if (!item) continue;
                    bool ok = false;
                    const double value = item->text().toDouble(&ok);
                    if (!ok || !std::isfinite(value)) {
                        item->setBackground(QColor(92, 45, 49));
                        item->setForeground(QColor(255, 255, 255));
                        continue;
                    }
                    const double level = table->property("camTargetHeatmap").toBool()?qBound(0.,.5+value/180.,1.):qBound(0.0, (value - minimum) / range, 1.0);
                    // Blue/green for lower values, yellow/orange/red for higher.
                    const QColor color=tunuino::tablePalette(level,scheme);
                    item->setBackground(color);
                    item->setForeground(color.lightnessF() < 0.48 ? QColor(255, 255, 255)
                                                                      : QColor(20, 24, 28));
                }
        };
        recolor();
        connect(table, &QTableWidget::itemChanged, this, [recolor](QTableWidgetItem *) { recolor(); });
    };
    // Edit the selected rectangular region of the active offline map.
    // Read all source values before applying changes to avoid order-dependent smoothing.
    auto editMapRegion = [this](QTableWidget *table, int mode, bool afr) {
        if (!table) return;
        const auto ranges = table->selectedRanges();
        if (ranges.size() != 1) {
            QMessageBox::information(this, tr("Select map cells"),
                tr("Select one rectangular region of cells first."));
            return;
        }
        const QTableWidgetSelectionRange area = ranges.first();
        const int top = area.topRow(), bottom = area.bottomRow();
        const int left = area.leftColumn(), right = area.rightColumn();
        if (((mode == 0 || mode == 3) && (bottom == top || right == left)) ||
            (mode == 1 && right == left) || (mode == 2 && bottom == top)) {
            QMessageBox::information(this, tr("Interpolation"),
                tr("Select at least two rows and two columns to interpolate."));
            return;
        }
        double values[16][16] = {};
        for (int row = 0; row < 16; ++row)
            for (int col = 0; col < 16; ++col) {
                const auto *cell = table->item(row, col);
                bool ok = false;
                const double v = cell ? cell->text().toDouble(&ok) : 0.0;
                if (!ok || !std::isfinite(v)) {
                    QMessageBox::warning(this, tr("Invalid map"), tr("Correct invalid map values before editing."));
                    return;
                }
                values[row][col] = v;
            }
        double output[16][16] = {};
        for (int row = top; row <= bottom; ++row)
            for (int col = left; col <= right; ++col) {
                double value;
                if (mode == 4) {
                    // One pass, 3x3 weighted filter, constrained to the selection.
                    double total = 0.0, weightSum = 0.0;
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const int rr = row + dy, cc = col + dx;
                            if (rr < top || rr > bottom || cc < left || cc > right) continue;
                            const double weight = (dy == 0 ? 2.0 : 1.0) * (dx == 0 ? 2.0 : 1.0);
                            total += values[rr][cc] * weight;
                            weightSum += weight;
                        }
                    value = total / weightSum;
                } else if (mode == 1) {
                    const double x = double(col - left) / double(right - left);
                    value = (1.0-x)*values[row][left] + x*values[row][right];
                } else if (mode == 2) {
                    const double y = double(row - top) / double(bottom - top);
                    value = (1.0-y)*values[top][col] + y*values[bottom][col];
                } else {
                    const double x = double(col - left) / double(right - left);
                    const double y = double(row - top) / double(bottom - top);
                    value = (1.0-y)*((1.0-x)*values[top][left] + x*values[top][right])
                          + y*((1.0-x)*values[bottom][left] + x*values[bottom][right]);
                }
                output[row][col] = value;
            }
        for (int row = top; row <= bottom; ++row)
            for (int col = left; col <= right; ++col)
                table->item(row, col)->setText(QString::number(output[row][col], 'f', afr ? 1 : 0));
    };
    // Per-table undo/redo history. Snapshot changes once per event-loop turn,
    // so bulk interpolation/smoothing is one undoable operation.
    auto installTableEditControls = [this, editMapRegion](QHBoxLayout *bar, QTableWidget *table, bool afr) {
        struct History {
            QVector<QStringList> undo;
            QVector<QStringList> redo;
            QStringList current;
            bool pending = false;
            bool restoring = false;
        };
        auto history = QSharedPointer<History>::create();
        const auto snapshot = [table]() {
            QStringList result;
            result.reserve(256);
            for (int row = 0; row < 16; ++row)
                for (int col = 0; col < 16; ++col)
                    result.append(table->item(row, col) ? table->item(row, col)->text() : QString());
            return result;
        };
        history->current = snapshot();for(int r=0;r<16;++r)for(int c=0;c<16;++c)table->item(r,c)->setData(Qt::UserRole+77,table->item(r,c)->text());
        const auto restore = [table, history](const QStringList &values) {
            if (values.size() != 256) return;
            history->restoring = true;
            for (int row = 0; row < 16; ++row)
                for (int col = 0; col < 16; ++col)
                    if (auto *cell = table->item(row, col))
                        cell->setText(values.at(row * 16 + col));
            history->restoring = false;
        };
        const auto flush = [history, snapshot, table]() {
            history->pending = false;
            const QStringList next = snapshot();
            if (next == history->current) return;
            history->undo.append(history->current);
            if (history->undo.size() > 50) history->undo.removeFirst();
            history->redo.clear();
            history->current = next;table->setProperty("undoCount",history->undo.size());table->setProperty("redoCount",history->redo.size());
        };
        connect(table, &QTableWidget::itemChanged, this, [this, history, flush](QTableWidgetItem *) {
            if (history->restoring || history->pending) return;
            history->pending = true;
            QTimer::singleShot(0, this, [history, flush]() {
                if (history->pending) flush();
            });
        });
        auto *interpolate = new QAction(tr("Interpolate"), table);
        auto *smooth = new QAction(tr("Smooth"), table);
        auto *undo = new QAction(tr("Undo"), table);undo->setObjectName("tableUndo");
        auto *redo = new QAction(tr("Redo"), table);redo->setObjectName("tableRedo");
        // QAction objects have no visual widget: editing is available only through the context menu.
        Q_UNUSED(bar);
        connect(interpolate, &QAction::triggered, this, [table, afr, editMapRegion, flush]() {
            flush();
            editMapRegion(table, 3, afr);
            flush();
        });
        connect(smooth, &QAction::triggered, this, [table, afr, editMapRegion, flush]() {
            flush();
            editMapRegion(table, 4, afr);
            flush();
        });
        connect(undo, &QAction::triggered, this, [history, flush, snapshot, restore, table]() {
            flush();
            if (history->undo.isEmpty()) return;
            history->redo.append(history->current);
            const QStringList previous = history->undo.takeLast();
            restore(previous);
            history->current = snapshot();table->setProperty("undoCount",history->undo.size());table->setProperty("redoCount",history->redo.size());
        });
        connect(redo, &QAction::triggered, this, [history, flush, snapshot, restore, table]() {
            flush();
            if (history->redo.isEmpty()) return;
            history->undo.append(history->current);
            const QStringList next = history->redo.takeLast();
            restore(next);
            history->current = snapshot();table->setProperty("undoCount",history->undo.size());table->setProperty("redoCount",history->redo.size());
        });
        auto *historyAction=new QAction(tr("Show undo list.."),table);historyAction->setObjectName("tableHistory");
        connect(historyAction,&QAction::triggered,this,[this,history,flush]{flush();auto *dialog=new QDialog(this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setObjectName("undoHistoryDialog");dialog->setWindowTitle(tr("Undo list"));auto *layout=new QVBoxLayout(dialog);auto *list=new QListWidget(dialog);list->addItem(tr("Current state"));for(int i=history->undo.size()-1;i>=0;--i){const auto &newer=i+1<history->undo.size()?history->undo[i+1]:history->current;int changed=0;for(int cell=0;cell<newer.size();++cell)if(newer[cell]!=history->undo[i][cell])++changed;list->addItem(tr("Undo %1 — %2 changed cells").arg(history->undo.size()-i).arg(changed));}if(!history->redo.isEmpty())list->addItem(tr("%1 redo operations available").arg(history->redo.size()));layout->addWidget(list);dialog->resize(460,320);dialog->show();});
        // Context commands documented in EMU Black V3 Software Guide.
        // The existing interpolation and smoothing handlers retain their undo history.
        table->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(table, &QWidget::customContextMenuRequested, table,
                [table, afr, editMapRegion, flush, interpolate, smooth, undo, redo](const QPoint &point) {
            QMenu menu(table);
            auto *horizontalAction = menu.addAction(QObject::tr("Interpolate horizontally\tCtrl+H"));
            auto *verticalAction = menu.addAction(QObject::tr("Interpolate vertically\tCtrl+L"));
            auto *diagonalAction = menu.addAction(QObject::tr("Interpolate diagonally\tCtrl+D"));
            auto *smoothAction = menu.addAction(QObject::tr("Equalize selection\tE"));
            menu.addSeparator();
            auto *copyAction = menu.addAction(QObject::tr("Copy cells"));
            auto *pasteAction = menu.addAction(QObject::tr("Paste cells"));
            menu.addSeparator();
            auto *undoAction = menu.addAction(QObject::tr("Undo"));
            auto *redoAction = menu.addAction(QObject::tr("Redo"));
            QAction *chosen = menu.exec(table->viewport()->mapToGlobal(point));
            if (chosen == horizontalAction || chosen == verticalAction || chosen == diagonalAction) {
                flush();
                editMapRegion(table, chosen == horizontalAction ? 1 : chosen == verticalAction ? 2 : 3, afr);
                flush();
            }
            else if (chosen == smoothAction) smooth->trigger();
            else if (chosen == undoAction) undo->trigger();
            else if (chosen == redoAction) redo->trigger();
            else if (chosen == copyAction) {
                QStringList rows;
                const auto range = table->selectedRanges();
                if (range.isEmpty()) return;
                const auto area = range.first();
                for (int row = area.topRow(); row <= area.bottomRow(); ++row) {
                    QStringList cells;
                    for (int col = area.leftColumn(); col <= area.rightColumn(); ++col) {
                        const auto *item = table->item(row, col);
                        cells << (item ? item->text() : QString());
                    }
                    rows << cells.join(QLatin1Char('\t'));
                }
                QApplication::clipboard()->setText(rows.join(QLatin1Char('\n')));
            } else if (chosen == pasteAction) {
                const auto selected = table->selectedRanges();
                if (selected.isEmpty()) return;
                const QString clipboard = QApplication::clipboard()->text();
                const QStringList rows = clipboard.split(QLatin1Char('\n'));
                const int top = selected.first().topRow();
                const int left = selected.first().leftColumn();
                for (int r = 0; r < rows.size() && top + r < table->rowCount(); ++r) {
                    const QStringList cells = rows.at(r).split(QLatin1Char('\t'));
                    for (int c = 0; c < cells.size() && left + c < table->columnCount(); ++c) {
                        bool ok = false;
                        const double value = cells.at(c).trimmed().toDouble(&ok);
                        if (ok && std::isfinite(value) && table->item(top + r, left + c))
                            table->item(top + r, left + c)->setText(QString::number(value));
                    }
                }
            }
        });
    };
    // Offline map persistence; never sends data to the ECU.
    auto installMapFileActions = [this](QTableWidget *table, const QString &mapId,
                                        const QStringList &rpmAxis, const QStringList &mapAxis,
                                        double maximum, double minimum=0) {
        auto *openAction = new QAction(tr("Import table"), this);
        auto *saveAction = new QAction(tr("Export table"), this);
        connect(saveAction, &QAction::triggered, this, [this, table, mapId, rpmAxis, mapAxis, maximum, minimum]() {
            QJsonArray rows;
            for (int row = 0; row < 16; ++row) {
                QJsonArray values;
                for (int col = 0; col < 16; ++col) {
                    bool ok = false;
                    const auto *item = table->item(row, col);
                    const double value = item ? item->text().toDouble(&ok) : 0.0;
                    if (!ok || !std::isfinite(value) || value < minimum || value > maximum) {
                        QMessageBox::warning(this, tr("Invalid map"), tr("Invalid value at row %1, column %2.").arg(row+1).arg(col+1));
                        return;
                    }
                    values.append(value);
                }
                rows.append(values);
            }
            QJsonArray rpms, loads;
            auto *liveRpm=qobject_cast<QTableWidget*>(table->property("rpmGrid").value<QObject*>());
            for(int i=0;i<16;++i)rpms.append(liveRpm?liveRpm->item(0,i)->text().toDouble():rpmAxis.at(i).toDouble());
            for(int i=0;i<16;++i)loads.append(liveRpm?table->verticalHeaderItem(i)->text().toDouble():mapAxis.at(15-i).toDouble());
            QJsonObject doc;
            doc.insert(QStringLiteral("format"), QStringLiteral("tunuino-map-v1"));
            doc.insert(QStringLiteral("map"), mapId);
            doc.insert(QStringLiteral("rpm"), rpms);
            doc.insert(QStringLiteral("mapKpa"), loads);
            doc.insert(QStringLiteral("values"), rows);
            const QString filename = QFileDialog::getSaveFileName(this, tr("Export table"), mapId + QStringLiteral(".json"), tr("Tunuino table (*.json)"));
            if (filename.isEmpty()) return;
            QSaveFile file(filename);
            if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(doc).toJson(QJsonDocument::Indented)) < 0 || !file.commit())
                QMessageBox::warning(this, tr("Save failed"), tr("Could not save map."));
        });
        connect(openAction, &QAction::triggered, this, [this, table, mapId, rpmAxis, mapAxis, maximum, minimum]() {
            const QString filename = QFileDialog::getOpenFileName(this, tr("Import table"), QString(), tr("Tunuino table (*.json)"));
            if (filename.isEmpty()) return;
            QFile file(filename);
            if (!file.open(QIODevice::ReadOnly)) {
                QMessageBox::warning(this, tr("Open failed"), tr("Could not read map."));
                return;
            }
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
            const QJsonObject obj = doc.object();
            const QJsonArray rows = obj.value(QStringLiteral("values")).toArray();
            const QJsonArray rpms = obj.value(QStringLiteral("rpm")).toArray();
            const QJsonArray loads = obj.value(QStringLiteral("mapKpa")).toArray();
            bool valid = error.error == QJsonParseError::NoError && doc.isObject()
                && obj.value(QStringLiteral("format")).toString() == QStringLiteral("tunuino-map-v1")
                && obj.value(QStringLiteral("map")).toString() == mapId
                && rows.size() == 16 && rpms.size() == 16 && loads.size() == 16;
            auto *liveRpm=qobject_cast<QTableWidget*>(table->property("rpmGrid").value<QObject*>());
            for (int i = 0; valid && i < 16; ++i) {
                if (!rpms.at(i).isDouble() || !loads.at(i).isDouble()
                    || std::abs(rpms.at(i).toDouble() - (liveRpm?liveRpm->item(0,i)->text().toDouble():rpmAxis.at(i).toDouble())) > 0.01
                    || std::abs(loads.at(i).toDouble() - (liveRpm?table->verticalHeaderItem(i)->text().toDouble():mapAxis.at(15-i).toDouble())) > 0.01
                    || !rows.at(i).isArray() || rows.at(i).toArray().size() != 16) { valid = false; break; }
                const QJsonArray row = rows.at(i).toArray();
                for (int j = 0; j < 16; ++j) {
                    const QJsonValue v = row.at(j);
                    if (!v.isDouble() || !std::isfinite(v.toDouble()) || v.toDouble() < minimum || v.toDouble() > maximum) {
                        valid = false; break;
                    }
                }
            }
            if (!valid) {
                QMessageBox::warning(this, tr("Invalid map"), tr("Map type, axes, dimensions or cell values are incompatible."));
                return;
            }
            for (int i = 0; i < 16; ++i)
                for (int j = 0; j < 16; ++j)
                    table->item(i, j)->setText(QString::number(rows.at(i).toArray().at(j).toDouble(), 'f', mapId == QStringLiteral("afr") ? 1 : (mapId==QStringLiteral("vvt")||mapId==QStringLiteral("vvt2")||mapId.startsWith("cam2Target"))?2:0));
        });
        return qMakePair(openAction, saveAction);
    };
    // EMU Black V3: nine documented 3D-table toolbar actions.
    if(startupProgress)startupProgress(16,"map editors");
    // Graph is a separate MDI window; split commands tile the table and graph.
    auto installEcumasterToolbar = [this, workspace](QVBoxLayout *layout, QWidget *page,
        QTableWidget *table, const QPair<QAction *, QAction *> &files,
        QMdiSubWindow *graph, const QString &name, QSplitter *combined=nullptr) {
        auto *bar = new QHBoxLayout();
        bar->setSpacing(2);
        auto add = [bar, page](QStyle::StandardPixmap glyph, const QString &tip, const std::function<void()> &fn) {
            auto *button = new QToolButton(page);
            button->setIcon(page->style()->standardIcon(glyph));
            button->setToolTip(tip);
            button->setAccessibleName(tip);
            button->setToolButtonStyle(Qt::ToolButtonIconOnly);
            button->setIconSize(QSize(20, 20));
            button->setFixedSize(30, 30);
            button->setAutoRaise(true);
            QObject::connect(button, &QToolButton::clicked, page, [fn]() { fn(); });
            bar->addWidget(button);
            return button;
        };
        add(QStyle::SP_DirOpenIcon, tr("Open 3D table (offline)"), [files]() { files.first->trigger(); });
        add(QStyle::SP_DialogSaveButton, tr("Save 3D table (offline)"), [files]() { files.second->trigger(); });
        add(QStyle::SP_FileDialogDetailedView, tr("Only 3D table"), [graph, page, combined]() { if(combined){combined->widget(0)->show();combined->widget(1)->hide();return;}graph->hide(); if (auto *w = qobject_cast<QMdiSubWindow *>(page->parentWidget())) w->showNormal(); });
        add(QStyle::SP_ComputerIcon, tr("Only 3D graph"), [graph, workspace, page, combined]() {
            if(combined){combined->widget(0)->hide();combined->widget(1)->show();return;}
            if (auto *w = qobject_cast<QMdiSubWindow *>(page->parentWidget())) w->hide();
            graph->showNormal(); if (graph->widget()) graph->widget()->show();
            workspace->setActiveSubWindow(graph);
        });
        auto split = [graph, workspace, page, combined](bool vertical) {
            if(combined){combined->setOrientation(vertical?Qt::Vertical:Qt::Horizontal);combined->widget(0)->show();combined->widget(1)->show();const int span=vertical?combined->height():combined->width();combined->setSizes({span*3/5,span*2/5});return;}
            auto *tableWindow = qobject_cast<QMdiSubWindow *>(page->parentWidget());
            if (!tableWindow) return;
            tableWindow->showNormal();
            graph->showNormal();
            if (graph->widget()) graph->widget()->show();
            const QSize area = workspace->viewport()->size();
            const int availableWidth = (std::max)(1, area.width() - 8);
            const int availableHeight = (std::max)(1, area.height() - 8);
            if (vertical) {
                const int tableHeight = (std::max)(1, availableHeight * 3 / 5);
                tableWindow->setGeometry(0, 0, availableWidth, tableHeight);
                graph->setGeometry(0, tableHeight, availableWidth,
                                   (std::max)(1, availableHeight - tableHeight));
            } else {
                // A 16-column calibration grid needs more width than the 3D preview.
                // Equal halves cause clipped cells and RPM breakpoints.
                const int tableWidth = (std::max)(1, availableWidth * 3 / 5);
                tableWindow->setGeometry(0, 0, tableWidth, availableHeight);
                graph->setGeometry(tableWidth, 0,
                                   (std::max)(1, availableWidth - tableWidth), availableHeight);
            }
            tableWindow->raise();
        };
        add(QStyle::SP_TitleBarNormalButton, tr("Split vertically: table above graph"), [split]() { split(true); });
        add(QStyle::SP_TitleBarMaxButton, tr("Split horizontally: table beside graph"), [split]() { split(false); });
        auto *follow = add(QStyle::SP_ArrowRight, tr("Follow cursor (F)"), []() {});
        follow->setCheckable(true);
        follow->setChecked(true);
        table->setProperty("followCursorEnabled", true);
        QObject::connect(follow, &QToolButton::toggled, page, [table](bool enabled) {
            table->setProperty("followCursorEnabled", enabled);
            if (!enabled) if (auto *live = dynamic_cast<LiveMapTable *>(table)) live->clearOperatingPoint();
        });
        // Live operating-point tracking is managed by LiveMapTable.
        auto *modify = add(QStyle::SP_ArrowUp, tr("Automodify above (D)"), []() {});
        modify->setCheckable(true);
        QObject::connect(table, &QTableWidget::itemChanged, page, [table, modify](QTableWidgetItem *item) {
            if (!modify->isChecked() || !item) return;
            bool ok = false;
            const double value = item->text().toDouble(&ok);
            if (!ok || !std::isfinite(value)) return;
            QSignalBlocker block(table);
            for (int row = item->row() - 1; row >= 0; --row) {
                auto *above = table->item(row, item->column());
                if (!above) continue;
                bool valid = false;
                const double old = above->text().toDouble(&valid);
                if (valid && old < value) above->setText(item->text());
            }
        });
        add(QStyle::SP_DialogHelpButton, tr("Help: 3D table"), [this, name]() {
            QMessageBox::information(this, tr("3D table help"),
                tr("%1\nOpen/Save: offline map files. Table/Graph: switch views. "
                   "Split V/H: arrange table and graph. Follow: ECU operating-point cursor. "
                   "Auto above: raise lower values above the edited cell. "
                   "Right-click cells for interpolation and editing.").arg(name));
        });
        bar->addStretch();
        layout->insertLayout(0, bar);
    };
    auto *maps = new LiveMapTable(fuelPage);
    maps->setAlternatingRowColors(true);
    maps->setSelectionMode(QAbstractItemView::ExtendedSelection);
    maps->setSelectionBehavior(QAbstractItemView::SelectItems);
    maps->setCornerButtonEnabled(false);
    maps->setToolTip(tr("Tunuino offline base map. Validate before use on a real engine."));
    maps->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    maps->horizontalHeader()->setDefaultSectionSize(38);
    maps->horizontalHeader()->setMinimumSectionSize(18);
    maps->verticalHeader()->setMinimumSectionSize(16);
    maps->horizontalHeader()->setMinimumSectionSize(18);
    maps->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    maps->verticalHeader()->setDefaultSectionSize(28);
    maps->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    maps->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    maps->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    fillDefaultTable(maps, fuelDefaults, 1.0, fuelMapBins);
    installMapHeatmap(maps);
    installTableEditControls(fuelActionsLayout, maps, false);
    const auto fuelFileActions = installMapFileActions(maps, QStringLiteral("fuel"), fuelRpmBins, fuelMapBins, 255.0);
    maps->setCornerButtonEnabled(false);
    maps->horizontalHeader()->setToolTip(tr("RPM (rev/min)"));
    maps->verticalHeader()->setToolTip(tr("MAP (kPa)"));
    maps->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    maps->setMinimumSize(220, 180);
    auto *fuelGridPanel = new QWidget(fuelPage);
    auto *fuelGridLayout = new QVBoxLayout(fuelGridPanel);
    fuelGridLayout->setContentsMargins(0, 0, 0, 0);
    fuelGridLayout->setSpacing(3);
    auto *fuelAxisRow = new QHBoxLayout();
    fuelAxisRow->setSpacing(5);
    // MAP axis label is positioned to the left of the grid.
    fuelAxisRow->addWidget(maps, 1);
    auto *fuelRpmAxis = new QLabel(tr("M\nA\nP\n\nk\nP\na"), fuelGridPanel);
    fuelRpmAxis->setAlignment(Qt::AlignCenter);
    fuelRpmAxis->setFixedWidth(24);
    fuelRpmAxis->setWordWrap(false);
    fuelRpmAxis->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    fuelAxisRow->insertWidget(0, fuelRpmAxis, 0, Qt::AlignVCenter);
    fuelGridLayout->addLayout(fuelAxisRow, 1);
    maps->horizontalHeader()->hide();
    auto *fuelRpmValues = new QTableWidget(1, 16, fuelGridPanel);
    fuelRpmValues->horizontalHeader()->hide();
    fuelRpmValues->verticalHeader()->hide();
    fuelRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    fuelRpmValues->setFocusPolicy(Qt::NoFocus);
    fuelRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    fuelRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    fuelRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    fuelRpmValues->horizontalHeader()->setDefaultSectionSize(maps->horizontalHeader()->defaultSectionSize());
    fuelRpmValues->verticalHeader()->setDefaultSectionSize(28);
    fuelRpmValues->setMinimumHeight(32);
    fuelRpmValues->setMaximumHeight(32);
    fuelRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    fuelRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        fuelRpmValues->setColumnWidth(col, maps->columnWidth(col));
    connect(maps->horizontalHeader(), &QHeaderView::sectionResized,
            fuelRpmValues, [fuelRpmValues](int column, int, int width) {
                fuelRpmValues->setColumnWidth(column, width);
            });
    connect(maps->verticalHeader(), &QHeaderView::sectionResized,
            maps, [maps](int, int, int) {
                const int rowHeight = maps->rowHeight(0);
                QFont f = maps->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                maps->verticalHeader()->setFont(f);
            });
    QFont fuelRpmValuesFont = fuelRpmValues->font();
    fuelRpmValuesFont.setPointSize(6);
    fuelRpmValues->setFont(fuelRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(fuelRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        fuelRpmValues->setItem(0, i, cell);
    }
    auto *fuelBottomAxis = new QHBoxLayout();
    fuelBottomAxis->setContentsMargins(fuelRpmAxis->sizeHint().width() + 5 + maps->verticalHeader()->width(), 0, 0, 0);
    fuelBottomAxis->addWidget(fuelRpmValues, 1);
    fuelGridLayout->addLayout(fuelBottomAxis);

    auto *fuelMapAxis = new QLabel(tr("RPM (rev/min)"), fuelGridPanel);
    fuelMapAxis->setAlignment(Qt::AlignHCenter);
    fuelMapAxis->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    fuelGridLayout->addWidget(fuelMapAxis);
    // Edit MAP breakpoints by double-clicking the vertical header.
    connect(maps->verticalHeader(), &QHeaderView::sectionDoubleClicked, fuelPage,
            [maps](int row) {
        bool ok = false;
        const double current = maps->verticalHeaderItem(row)->text().toDouble();
        const double value = QInputDialog::getDouble(maps, QObject::tr("MAP breakpoint"),
            QObject::tr("MAP (kPa)"), current, 0.0, 500.0, 1, &ok);
        if (ok) maps->verticalHeaderItem(row)->setText(QString::number(value, 'f', 1));
    });
    auto *fuelWorkspace = new QHBoxLayout();
    fuelWorkspace->addWidget(fuelGridPanel, 1);
    auto *fuelSurface = new MapSurfacePreview(maps, fuelPage);
    // The 3D graph has its own MDI window; the table remains independently visible.
    auto *fuelGraphSubWindow = workspace->addSubWindow(fuelSurface);
    fuelGraphSubWindow->setWindowTitle(tr("Fuel | 3D Graph"));
    fuelGraphSubWindow->setAttribute(Qt::WA_DeleteOnClose, false);
    fuelGraphSubWindow->resize(450, 420);
    *fuelGraphWindow = fuelGraphSubWindow;
    // Graph windows open on demand from the navigation tree.
    boundsGuard->watch(fuelGraphSubWindow);
    fuelGraphSubWindow->move(35, 45);
    // Reopening a closed MDI subwindow must also re-show its contained graph widget.
    // Qt can leave the child hidden after a QMdiSubWindow close/show cycle.
    installEcumasterToolbar(fuelLayout, fuelPage, maps, fuelFileActions, fuelGraphSubWindow, tr("Fuel Table"));
    fuelLayout->addLayout(fuelWorkspace);
    
    tabs->addTab(fuelPage, tr("Fuel Table"));
    auto *ignitionPage = new QWidget(tabs);
    auto *ignitionLayout = new QVBoxLayout(ignitionPage);
    // Title is displayed by the MDI window.
    auto *ignitionActions = new QWidget(ignitionPage);
    auto *ignitionActionsLayout = new QHBoxLayout(ignitionActions);
    ignitionActionsLayout->setContentsMargins(0, 0, 0, 0);
    auto *ignitionRead = new QPushButton(tr("Read from ECU"), ignitionActions);
    auto *ignitionSave = new QPushButton(tr("Write to ECU"), ignitionActions);
    ignitionRead->setEnabled(false);
    ignitionSave->setEnabled(false);
    ignitionRead->hide();
    ignitionActionsLayout->addWidget(ignitionSave);
    ignitionActionsLayout->addStretch();
    ignitionLayout->addWidget(ignitionActions);
    auto *ignitionMap = new LiveMapTable(ignitionPage);
    ignitionMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ignitionMap->horizontalHeader()->setDefaultSectionSize(38);
    ignitionMap->horizontalHeader()->setMinimumSectionSize(18);
    ignitionMap->verticalHeader()->setMinimumSectionSize(16);
    ignitionMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ignitionMap->verticalHeader()->setDefaultSectionSize(28);
    ignitionMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    ignitionMap->setAlternatingRowColors(true);
    fillDefaultTable(ignitionMap, ignitionDefaults, 1.0, ignitionMapBins);
    installMapHeatmap(ignitionMap);
    installTableEditControls(ignitionActionsLayout, ignitionMap, false);
    const auto ignitionFileActions = installMapFileActions(ignitionMap, QStringLiteral("ignition"), ignitionRpmBins, ignitionMapBins, 90.0);
    ignitionMap->setCornerButtonEnabled(false);
    ignitionMap->horizontalHeader()->setToolTip(tr("RPM (rev/min)"));
    ignitionMap->verticalHeader()->setToolTip(tr("MAP (kPa)"));
    // Keep the ignition grid resizable inside its workspace window.
    // A fixed 16-column pixel width previously prevented the user from resizing it.
    ignitionMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ignitionMap->setMinimumSize(220, 180);
    auto *ignitionGridPanel = new QWidget(ignitionPage);
    auto *ignitionGridLayout = new QVBoxLayout(ignitionGridPanel);
    ignitionGridLayout->setContentsMargins(0, 0, 0, 0);
    ignitionGridLayout->setSpacing(3);
    auto *ignitionAxisRow = new QHBoxLayout();
    ignitionAxisRow->setSpacing(5);
    // MAP axis label is positioned to the left of the grid.
    ignitionAxisRow->addWidget(ignitionMap, 1);
    auto *ignitionRpmAxis = new QLabel(tr("M\nA\nP\n\nk\nP\na"), ignitionGridPanel);
    ignitionRpmAxis->setAlignment(Qt::AlignCenter);
    ignitionRpmAxis->setFixedWidth(24);
    ignitionRpmAxis->setWordWrap(false);
    ignitionRpmAxis->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    ignitionAxisRow->insertWidget(0, ignitionRpmAxis, 0, Qt::AlignVCenter);
    ignitionGridLayout->addLayout(ignitionAxisRow, 1);
    ignitionMap->horizontalHeader()->hide();
    auto *ignitionRpmValues = new QTableWidget(1, 16, ignitionGridPanel);
    ignitionRpmValues->horizontalHeader()->hide();
    ignitionRpmValues->verticalHeader()->hide();
    ignitionRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    ignitionRpmValues->setFocusPolicy(Qt::NoFocus);
    ignitionRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    ignitionRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ignitionRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ignitionRpmValues->horizontalHeader()->setDefaultSectionSize(ignitionMap->horizontalHeader()->defaultSectionSize());
    ignitionRpmValues->verticalHeader()->setDefaultSectionSize(28);
    ignitionRpmValues->setMinimumHeight(32);
    ignitionRpmValues->setMaximumHeight(32);
    ignitionRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ignitionRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        ignitionRpmValues->setColumnWidth(col, ignitionMap->columnWidth(col));
    connect(ignitionMap->horizontalHeader(), &QHeaderView::sectionResized,
            ignitionRpmValues, [ignitionRpmValues](int column, int, int width) {
                ignitionRpmValues->setColumnWidth(column, width);
            });
    connect(ignitionMap->verticalHeader(), &QHeaderView::sectionResized,
            ignitionMap, [ignitionMap](int, int, int) {
                const int rowHeight = ignitionMap->rowHeight(0);
                QFont f = ignitionMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                ignitionMap->verticalHeader()->setFont(f);
            });
    QFont ignitionRpmValuesFont = ignitionRpmValues->font();
    ignitionRpmValuesFont.setPointSize(6);
    ignitionRpmValues->setFont(ignitionRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(ignitionRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        ignitionRpmValues->setItem(0, i, cell);
    }
    auto *ignitionBottomAxis = new QHBoxLayout();
    ignitionBottomAxis->setContentsMargins(ignitionRpmAxis->sizeHint().width() + 5 + ignitionMap->verticalHeader()->width(), 0, 0, 0);
    ignitionBottomAxis->addWidget(ignitionRpmValues, 1);
    ignitionGridLayout->addLayout(ignitionBottomAxis);

    auto *ignitionMapAxis = new QLabel(tr("RPM (rev/min)"), ignitionGridPanel);
    ignitionMapAxis->setAlignment(Qt::AlignHCenter);
    ignitionMapAxis->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    ignitionGridLayout->addWidget(ignitionMapAxis);
    // Edit MAP breakpoints by double-clicking the vertical header.
    connect(ignitionMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, ignitionPage,
            [ignitionMap](int row) {
        bool ok = false;
        const double current = ignitionMap->verticalHeaderItem(row)->text().toDouble();
        const double value = QInputDialog::getDouble(ignitionMap, QObject::tr("MAP breakpoint"),
            QObject::tr("MAP (kPa)"), current, 0.0, 500.0, 1, &ok);
        if (ok) ignitionMap->verticalHeaderItem(row)->setText(QString::number(value, 'f', 1));
    });
    auto *ignitionWorkspace = new QHBoxLayout();
    ignitionWorkspace->addWidget(ignitionGridPanel, 1);
    auto *ignitionSurface = new MapSurfacePreview(ignitionMap, ignitionPage);
    // The 3D graph has its own MDI window; the table remains independently visible.
    auto *ignitionGraphSubWindow = workspace->addSubWindow(ignitionSurface);
    ignitionGraphSubWindow->setWindowTitle(tr("Ignition | 3D Graph"));
    ignitionGraphSubWindow->setAttribute(Qt::WA_DeleteOnClose, false);
    ignitionGraphSubWindow->resize(450, 420);
    *ignitionGraphWindow = ignitionGraphSubWindow;
    boundsGuard->watch(ignitionGraphSubWindow);
    ignitionGraphSubWindow->move(75, 85);
    installEcumasterToolbar(ignitionLayout, ignitionPage, ignitionMap, ignitionFileActions, ignitionGraphSubWindow, tr("Ignition Table"));
    ignitionLayout->addLayout(ignitionWorkspace, 1);
    tabs->addTab(ignitionPage, tr("Ignition Table"));
    // AFR is displayed using a 14.7 reference; native storage and control use lambda.
    auto *afrPage = new QWidget(tabs);
    auto *afrLayout = new QVBoxLayout(afrPage);
    // Title is displayed by the MDI window.
    auto *afrMap = new LiveMapTable(afrPage);
    afrMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    afrMap->horizontalHeader()->setDefaultSectionSize(38);
    afrMap->horizontalHeader()->setMinimumSectionSize(18);
    afrMap->verticalHeader()->setMinimumSectionSize(16);
    afrMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    afrMap->verticalHeader()->setDefaultSectionSize(28);
    afrMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    afrMap->setAlternatingRowColors(true);
    afrMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    afrMap->setMinimumSize(220, 180);

    QStringList rpmHeaders, loadHeaders;
    for (int i = 0; i < 16; ++i) {
        rpmHeaders.append(afrRpmBins.at(i));
        loadHeaders.append(afrMapBins.at(15 - i));
    }
    afrMap->setVerticalHeaderLabels(loadHeaders);
    afrMap->horizontalHeader()->hide();
    fillDefaultTable(afrMap, afrDefaults, 10.0, afrMapBins);
    installMapHeatmap(afrMap);
    auto *afrEditBar = new QHBoxLayout();
    afrEditBar->addStretch();
    installTableEditControls(afrEditBar, afrMap, true);
    // Context menu owns the editing actions; no right-side editing buttons.
    const auto afrFileActions = installMapFileActions(afrMap, QStringLiteral("afr"), afrRpmBins, afrMapBins, 25.0);
    auto *afrGridPanel = new QWidget(afrPage);
    auto *afrGridLayout = new QVBoxLayout(afrGridPanel);
    afrGridLayout->setContentsMargins(0, 0, 0, 0);
    afrGridLayout->setSpacing(3);
    auto *afrAxisRow = new QHBoxLayout();
    afrAxisRow->setSpacing(5);
    auto *afrMapAxisLabel = new QLabel(tr("M\nA\nP\n\nk\nP\na"), afrGridPanel);
    afrMapAxisLabel->setAlignment(Qt::AlignCenter);
    afrMapAxisLabel->setFixedWidth(24);
    afrMapAxisLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    afrAxisRow->addWidget(afrMapAxisLabel, 0, Qt::AlignVCenter);
    afrAxisRow->addWidget(afrMap, 1);
    afrGridLayout->addLayout(afrAxisRow, 1);
    connect(afrMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, afrPage, [afrMap](int row){
        bool ok=false;const double value=QInputDialog::getDouble(afrMap,QObject::tr("MAP breakpoint"),QObject::tr("MAP (kPa)"),afrMap->verticalHeaderItem(row)->text().toDouble(),0,500,2,&ok);
        if(ok)afrMap->verticalHeaderItem(row)->setText(QString::number(value,'f',2));
    });
    auto *afrRpmValues = new QTableWidget(1, 16, afrGridPanel);
    afrRpmValues->horizontalHeader()->hide();
    afrRpmValues->verticalHeader()->hide();
    afrRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    afrRpmValues->setFocusPolicy(Qt::NoFocus);
    afrRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    afrRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    afrRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    afrRpmValues->setMinimumHeight(32);
    afrRpmValues->setMaximumHeight(32);
    afrRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    afrRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        afrRpmValues->setColumnWidth(col, afrMap->columnWidth(col));
    connect(afrMap->horizontalHeader(), &QHeaderView::sectionResized,
            afrRpmValues, [afrRpmValues](int column, int, int width) {
                afrRpmValues->setColumnWidth(column, width);
            });
    connect(afrMap->verticalHeader(), &QHeaderView::sectionResized,
            afrMap, [afrMap](int, int, int) {
                const int rowHeight = afrMap->rowHeight(0);
                QFont f = afrMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                afrMap->verticalHeader()->setFont(f);
            });
    QFont afrRpmValuesFont = afrRpmValues->font();
    afrRpmValuesFont.setPointSize(6);
    afrRpmValues->setFont(afrRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(afrRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        afrRpmValues->setItem(0, i, cell);
    }
    auto *afrBottomAxis = new QHBoxLayout();
    afrBottomAxis->setContentsMargins(afrMapAxisLabel->width() + 5 + afrMap->verticalHeader()->width(), 0, 0, 0);
    afrBottomAxis->addWidget(afrRpmValues, 1);
    afrGridLayout->addLayout(afrBottomAxis);
    auto *afrRpmLabel = new QLabel(tr("RPM (rev/min)"), afrGridPanel);
    afrRpmLabel->setAlignment(Qt::AlignHCenter);
    afrRpmLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    afrGridLayout->addWidget(afrRpmLabel);
    auto *afrSurface = new MapSurfacePreview(afrMap, afrPage);
    auto *afrGraphWindow = workspace->addSubWindow(afrSurface);*afrGraphWindowRef=afrGraphWindow;
    afrGraphWindow->setWindowTitle(tr("AFR Target | 3D Graph"));
    afrGraphWindow->setAttribute(Qt::WA_DeleteOnClose, false);
    afrGraphWindow->resize(450, 420);
    boundsGuard->watch(afrGraphWindow);
    afrGraphWindow->hide();
    installEcumasterToolbar(afrLayout, afrPage, afrMap, afrFileActions, afrGraphWindow, tr("AFR Target"));
    afrLayout->addWidget(afrGridPanel, 1);
    auto *afrFoot = new QLabel(tr("RPM (columns) / MAP kPa (rows). AFR uses a 14.7 reference; the ECU controls lambda. Write the table, then select it in Target lambda."), afrPage);
    afrFoot->setWordWrap(true);
    afrLayout->addWidget(afrFoot);
    tabs->addTab(afrPage, tr("AFR Target"));

    if(startupProgress)startupProgress(28,"valve timing settings");
    auto *vvtPage = new QWidget();
    auto *vvtLayout = new QVBoxLayout(vvtPage);
    // Title is displayed by the MDI window.
    auto *vvtMap = new LiveMapTable(vvtPage);
    vvtMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    vvtMap->horizontalHeader()->setDefaultSectionSize(38);
    vvtMap->horizontalHeader()->setMinimumSectionSize(12);
    vvtMap->verticalHeader()->setMinimumSectionSize(16);
    vvtMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    vvtMap->verticalHeader()->setDefaultSectionSize(28);
    vvtMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    vvtMap->setAlternatingRowColors(true);
    vvtMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    vvtMap->setMinimumSize(220, 180);

    QStringList vvtRpmHeaders, vvtLoadHeaders;
    for (int i = 0; i < 16; ++i) {
        vvtRpmHeaders.append(fuelRpmBins.at(i));
        vvtLoadHeaders.append(fuelMapBins.at(15 - i));
    }
    vvtMap->setVerticalHeaderLabels(vvtLoadHeaders);
    vvtMap->horizontalHeader()->hide();
    for(int r=0;r<16;++r)for(int c=0;c<16;++c){auto *cell=new QTableWidgetItem(QStringLiteral("0.00"));cell->setTextAlignment(Qt::AlignCenter);vvtMap->setItem(r,c,cell);}
    vvtMap->setProperty("camTargetHeatmap",true);
    installMapHeatmap(vvtMap);
    auto *vvtEditBar = new QHBoxLayout();
    vvtEditBar->addStretch();
    installTableEditControls(vvtEditBar, vvtMap, true);
    // Context menu owns the editing actions; no right-side editing buttons.
    const auto vvtFileActions = installMapFileActions(vvtMap, QStringLiteral("vvt"), fuelRpmBins, fuelMapBins, 90.0, -90.0);
    auto *vvtGridPanel = new QWidget(vvtPage);
    auto *vvtGridLayout = new QVBoxLayout(vvtGridPanel);
    vvtGridLayout->setContentsMargins(0, 0, 0, 0);
    vvtGridLayout->setSpacing(3);
    auto *vvtAxisRow = new QHBoxLayout();
    vvtAxisRow->setSpacing(5);
    auto *vvtMapAxisLabel = new QLabel(tr("M\nA\nP\n\nk\nP\na"), vvtGridPanel);
    vvtMapAxisLabel->setAlignment(Qt::AlignCenter);
    vvtMapAxisLabel->setFixedWidth(24);
    vvtMapAxisLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    vvtAxisRow->addWidget(vvtMapAxisLabel, 0, Qt::AlignVCenter);
    vvtAxisRow->addWidget(vvtMap, 1);
    vvtGridLayout->addLayout(vvtAxisRow, 1);
    connect(vvtMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, vvtPage, [vvtMap](int row){
        bool ok=false;const double value=QInputDialog::getDouble(vvtMap,QObject::tr("MAP breakpoint"),QObject::tr("MAP (kPa)"),vvtMap->verticalHeaderItem(row)->text().toDouble(),0,500,2,&ok);
        if(ok)vvtMap->verticalHeaderItem(row)->setText(QString::number(value,'f',2));
    });
    auto *vvtRpmValues = new QTableWidget(1, 16, vvtGridPanel);
    vvtRpmValues->horizontalHeader()->hide();
    vvtRpmValues->verticalHeader()->hide();
    vvtRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    vvtRpmValues->setFocusPolicy(Qt::NoFocus);
    vvtRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    vvtRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    vvtRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    vvtRpmValues->setMinimumHeight(32);
    vvtRpmValues->setMaximumHeight(32);
    vvtRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    vvtRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        vvtRpmValues->setColumnWidth(col, vvtMap->columnWidth(col));
    connect(vvtMap->horizontalHeader(), &QHeaderView::sectionResized,
            vvtRpmValues, [vvtRpmValues](int column, int, int width) {
                vvtRpmValues->setColumnWidth(column, width);QFont font=vvtRpmValues->font();int points=8;for(;points>4;--points){font.setPointSize(points);if(QFontMetrics(font).horizontalAdvance(QStringLiteral("20000"))+3<=width)break;}font.setPointSize(points);vvtRpmValues->setFont(font);
            });
    connect(vvtMap->verticalHeader(), &QHeaderView::sectionResized,
            vvtMap, [vvtMap](int, int, int) {
                const int rowHeight = vvtMap->rowHeight(0);
                QFont f = vvtMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                vvtMap->verticalHeader()->setFont(f);
            });
    QFont vvtRpmValuesFont = vvtRpmValues->font();
    vvtRpmValuesFont.setPointSize(6);
    vvtRpmValues->setFont(vvtRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(fuelRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        vvtRpmValues->setItem(0, i, cell);
    }
    auto *vvtBottomAxis = new QHBoxLayout();
    vvtBottomAxis->setContentsMargins(vvtMapAxisLabel->width() + 5 + vvtMap->verticalHeader()->width(), 0, 0, 0);
    vvtBottomAxis->addWidget(vvtRpmValues, 1);
    vvtGridLayout->addLayout(vvtBottomAxis);
    auto *vvtRpmLabel = new QLabel(tr("RPM (rev/min)"), vvtGridPanel);
    vvtRpmLabel->setAlignment(Qt::AlignHCenter);
    vvtRpmLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    vvtGridLayout->addWidget(vvtRpmLabel);
    auto *vvtSurface = new MapSurfacePreview(vvtMap, vvtPage);
    auto *vvtSplit=new QSplitter(Qt::Horizontal,vvtPage);vvtSplit->setObjectName("cam1Angle1Split");vvtSplit->setChildrenCollapsible(false);vvtGridPanel->setMinimumWidth(180);vvtSurface->setMinimumSize(100,100);
    vvtSplit->addWidget(vvtGridPanel);vvtSplit->addWidget(vvtSurface);vvtSplit->setStretchFactor(0,3);vvtSplit->setStretchFactor(1,2);vvtSplit->setSizes({600,400});
    installEcumasterToolbar(vvtLayout, vvtPage, vvtMap, vvtFileActions, nullptr, tr("CAM1 angle 1"),vvtSplit);
    vvtLayout->addWidget(vvtSplit,1);
    auto *vvtFoot = new QLabel(tr("Target advance in crank degrees. Select CAM1 angle 1 in Parameters after writing the table. Initial zero values are inactive references; review the actual engine calibration."), vvtPage);
    vvtFoot->setWordWrap(true);
    vvtMap->setToolTip(vvtFoot->text());vvtFoot->hide();
    vvtMap->setProperty("rpmGrid",QVariant::fromValue(static_cast<QObject*>(vvtRpmValues)));vvtMap->setObjectName("vvtTargetTable");vvtRpmValues->setObjectName("vvtTargetRpm");
    auto *vvtTableWindow=workspace->addSubWindow(vvtPage);
    vvtTableWindow->setWindowTitle(tr("CAM 1 - CAM1 angle 1 [°]"));vvtTableWindow->setProperty("desktopWindowId","parameter:vvt.table");
    vvtTableWindow->setAttribute(Qt::WA_DeleteOnClose,false);vvtTableWindow->resize(1000,740);boundsGuard->watch(vvtTableWindow);vvtTableWindow->hide();

    auto *camSecondPage = new QWidget();
    auto *camSecondLayout = new QVBoxLayout(camSecondPage);
    // Title is displayed by the MDI window.
    auto *camSecondMap = new LiveMapTable(camSecondPage);
    camSecondMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camSecondMap->horizontalHeader()->setDefaultSectionSize(38);
    camSecondMap->horizontalHeader()->setMinimumSectionSize(12);
    camSecondMap->verticalHeader()->setMinimumSectionSize(16);
    camSecondMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camSecondMap->verticalHeader()->setDefaultSectionSize(28);
    camSecondMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    camSecondMap->setAlternatingRowColors(true);
    camSecondMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    camSecondMap->setMinimumSize(220, 180);

    QStringList camSecondRpmHeaders, camSecondLoadHeaders;
    for (int i = 0; i < 16; ++i) {
        camSecondRpmHeaders.append(fuelRpmBins.at(i));
        camSecondLoadHeaders.append(fuelMapBins.at(15 - i));
    }
    camSecondMap->setVerticalHeaderLabels(camSecondLoadHeaders);
    camSecondMap->horizontalHeader()->hide();
    for(int r=0;r<16;++r)for(int c=0;c<16;++c){auto *cell=new QTableWidgetItem(QStringLiteral("0.00"));cell->setTextAlignment(Qt::AlignCenter);camSecondMap->setItem(r,c,cell);}
    camSecondMap->setProperty("camTargetHeatmap",true);
    installMapHeatmap(camSecondMap);
    auto *camSecondEditBar = new QHBoxLayout();
    camSecondEditBar->addStretch();
    installTableEditControls(camSecondEditBar, camSecondMap, true);
    // Context menu owns the editing actions; no right-side editing buttons.
    const auto camSecondFileActions = installMapFileActions(camSecondMap, QStringLiteral("vvt2"), fuelRpmBins, fuelMapBins, 90.0, -90.0);
    auto *camSecondGridPanel = new QWidget(camSecondPage);
    auto *camSecondGridLayout = new QVBoxLayout(camSecondGridPanel);
    camSecondGridLayout->setContentsMargins(0, 0, 0, 0);
    camSecondGridLayout->setSpacing(3);
    auto *camSecondAxisRow = new QHBoxLayout();
    camSecondAxisRow->setSpacing(5);
    auto *camSecondMapAxisLabel = new QLabel(tr("M\nA\nP\n\nk\nP\na"), camSecondGridPanel);
    camSecondMapAxisLabel->setAlignment(Qt::AlignCenter);
    camSecondMapAxisLabel->setFixedWidth(24);
    camSecondMapAxisLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camSecondAxisRow->addWidget(camSecondMapAxisLabel, 0, Qt::AlignVCenter);
    camSecondAxisRow->addWidget(camSecondMap, 1);
    camSecondGridLayout->addLayout(camSecondAxisRow, 1);
    connect(camSecondMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, camSecondPage, [camSecondMap](int row){
        bool ok=false;const double value=QInputDialog::getDouble(camSecondMap,QObject::tr("MAP breakpoint"),QObject::tr("MAP (kPa)"),camSecondMap->verticalHeaderItem(row)->text().toDouble(),0,500,2,&ok);
        if(ok)camSecondMap->verticalHeaderItem(row)->setText(QString::number(value,'f',2));
    });
    auto *camSecondRpmValues = new QTableWidget(1, 16, camSecondGridPanel);
    camSecondRpmValues->horizontalHeader()->hide();
    camSecondRpmValues->verticalHeader()->hide();
    camSecondRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    camSecondRpmValues->setFocusPolicy(Qt::NoFocus);
    camSecondRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    camSecondRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camSecondRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camSecondRpmValues->setMinimumHeight(32);
    camSecondRpmValues->setMaximumHeight(32);
    camSecondRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    camSecondRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        camSecondRpmValues->setColumnWidth(col, camSecondMap->columnWidth(col));
    connect(camSecondMap->horizontalHeader(), &QHeaderView::sectionResized,
            camSecondRpmValues, [camSecondRpmValues](int column, int, int width) {
                camSecondRpmValues->setColumnWidth(column, width);QFont font=camSecondRpmValues->font();int points=8;for(;points>4;--points){font.setPointSize(points);if(QFontMetrics(font).horizontalAdvance(QStringLiteral("20000"))+3<=width)break;}font.setPointSize(points);camSecondRpmValues->setFont(font);
            });
    connect(camSecondMap->verticalHeader(), &QHeaderView::sectionResized,
            camSecondMap, [camSecondMap](int, int, int) {
                const int rowHeight = camSecondMap->rowHeight(0);
                QFont f = camSecondMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                camSecondMap->verticalHeader()->setFont(f);
            });
    QFont camSecondRpmValuesFont = camSecondRpmValues->font();
    camSecondRpmValuesFont.setPointSize(6);
    camSecondRpmValues->setFont(camSecondRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(fuelRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        camSecondRpmValues->setItem(0, i, cell);
    }
    auto *camSecondBottomAxis = new QHBoxLayout();
    camSecondBottomAxis->setContentsMargins(camSecondMapAxisLabel->width() + 5 + camSecondMap->verticalHeader()->width(), 0, 0, 0);
    camSecondBottomAxis->addWidget(camSecondRpmValues, 1);
    camSecondGridLayout->addLayout(camSecondBottomAxis);
    auto *camSecondRpmLabel = new QLabel(tr("RPM (rev/min)"), camSecondGridPanel);
    camSecondRpmLabel->setAlignment(Qt::AlignHCenter);
    camSecondRpmLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camSecondGridLayout->addWidget(camSecondRpmLabel);
    auto *camSecondSurface = new MapSurfacePreview(camSecondMap, camSecondPage);
    auto *camSecondSplit=new QSplitter(Qt::Horizontal,camSecondPage);camSecondSplit->setObjectName("cam1Angle2Split");camSecondSplit->setChildrenCollapsible(false);camSecondGridPanel->setMinimumWidth(180);camSecondSurface->setMinimumSize(100,100);
    camSecondSplit->addWidget(camSecondGridPanel);camSecondSplit->addWidget(camSecondSurface);camSecondSplit->setStretchFactor(0,3);camSecondSplit->setStretchFactor(1,2);camSecondSplit->setSizes({600,400});
    installEcumasterToolbar(camSecondLayout, camSecondPage, camSecondMap, camSecondFileActions, nullptr, tr("CAM1 angle 2"),camSecondSplit);
    camSecondLayout->addWidget(camSecondSplit,1);
    auto *camSecondFoot = new QLabel(tr("Target advance in crank degrees. Select CAM1 angle 2 in Parameters after writing the table. Initial zero values are inactive references; review the actual engine calibration."), camSecondPage);
    camSecondFoot->setWordWrap(true);
    camSecondMap->setToolTip(camSecondFoot->text());camSecondFoot->hide();
    camSecondMap->setProperty("rpmGrid",QVariant::fromValue(static_cast<QObject*>(camSecondRpmValues)));camSecondMap->setObjectName("vvtTargetTable2");camSecondRpmValues->setObjectName("vvtTargetRpm2");
    auto *camSecondTableWindow=workspace->addSubWindow(camSecondPage);
    camSecondTableWindow->setWindowTitle(tr("CAM 1 - CAM1 angle 2 [°]"));camSecondTableWindow->setProperty("desktopWindowId","parameter:vvt.table2");
    auto *camTwoPage = new QWidget();
    auto *camTwoLayout = new QVBoxLayout(camTwoPage);
    // Title is displayed by the MDI window.
    auto *camTwoMap = new LiveMapTable(camTwoPage);
    camTwoMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camTwoMap->horizontalHeader()->setDefaultSectionSize(38);
    camTwoMap->horizontalHeader()->setMinimumSectionSize(12);
    camTwoMap->verticalHeader()->setMinimumSectionSize(16);
    camTwoMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camTwoMap->verticalHeader()->setDefaultSectionSize(28);
    camTwoMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    camTwoMap->setAlternatingRowColors(true);
    camTwoMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    camTwoMap->setMinimumSize(220, 180);

    QStringList camTwoRpmHeaders, camTwoLoadHeaders;
    for (int i = 0; i < 16; ++i) {
        camTwoRpmHeaders.append(fuelRpmBins.at(i));
        camTwoLoadHeaders.append(fuelMapBins.at(15 - i));
    }
    camTwoMap->setVerticalHeaderLabels(camTwoLoadHeaders);
    camTwoMap->horizontalHeader()->hide();
    for(int r=0;r<16;++r)for(int c=0;c<16;++c){auto *cell=new QTableWidgetItem(QStringLiteral("0.00"));cell->setTextAlignment(Qt::AlignCenter);camTwoMap->setItem(r,c,cell);}
    camTwoMap->setProperty("camTargetHeatmap",true);
    installMapHeatmap(camTwoMap);
    auto *camTwoEditBar = new QHBoxLayout();
    camTwoEditBar->addStretch();
    installTableEditControls(camTwoEditBar, camTwoMap, true);
    // Context menu owns the editing actions; no right-side editing buttons.
    const auto camTwoFileActions = installMapFileActions(camTwoMap, QStringLiteral("cam2Target1"), fuelRpmBins, fuelMapBins, 90.0, -90.0);
    auto *camTwoGridPanel = new QWidget(camTwoPage);
    auto *camTwoGridLayout = new QVBoxLayout(camTwoGridPanel);
    camTwoGridLayout->setContentsMargins(0, 0, 0, 0);
    camTwoGridLayout->setSpacing(3);
    auto *camTwoAxisRow = new QHBoxLayout();
    camTwoAxisRow->setSpacing(5);
    auto *camTwoMapAxisLabel = new QLabel(tr("M\nA\nP\n\nk\nP\na"), camTwoGridPanel);
    camTwoMapAxisLabel->setAlignment(Qt::AlignCenter);
    camTwoMapAxisLabel->setFixedWidth(24);
    camTwoMapAxisLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camTwoAxisRow->addWidget(camTwoMapAxisLabel, 0, Qt::AlignVCenter);
    camTwoAxisRow->addWidget(camTwoMap, 1);
    camTwoGridLayout->addLayout(camTwoAxisRow, 1);
    connect(camTwoMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, camTwoPage, [camTwoMap](int row){
        bool ok=false;const double value=QInputDialog::getDouble(camTwoMap,QObject::tr("MAP breakpoint"),QObject::tr("MAP (kPa)"),camTwoMap->verticalHeaderItem(row)->text().toDouble(),0,500,2,&ok);
        if(ok)camTwoMap->verticalHeaderItem(row)->setText(QString::number(value,'f',2));
    });
    auto *camTwoRpmValues = new QTableWidget(1, 16, camTwoGridPanel);
    camTwoRpmValues->horizontalHeader()->hide();
    camTwoRpmValues->verticalHeader()->hide();
    camTwoRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    camTwoRpmValues->setFocusPolicy(Qt::NoFocus);
    camTwoRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    camTwoRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camTwoRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camTwoRpmValues->setMinimumHeight(32);
    camTwoRpmValues->setMaximumHeight(32);
    camTwoRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    camTwoRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        camTwoRpmValues->setColumnWidth(col, camTwoMap->columnWidth(col));
    connect(camTwoMap->horizontalHeader(), &QHeaderView::sectionResized,
            camTwoRpmValues, [camTwoRpmValues](int column, int, int width) {
                camTwoRpmValues->setColumnWidth(column, width);QFont font=camTwoRpmValues->font();int points=8;for(;points>4;--points){font.setPointSize(points);if(QFontMetrics(font).horizontalAdvance(QStringLiteral("20000"))+3<=width)break;}font.setPointSize(points);camTwoRpmValues->setFont(font);
            });
    connect(camTwoMap->verticalHeader(), &QHeaderView::sectionResized,
            camTwoMap, [camTwoMap](int, int, int) {
                const int rowHeight = camTwoMap->rowHeight(0);
                QFont f = camTwoMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                camTwoMap->verticalHeader()->setFont(f);
            });
    QFont camTwoRpmValuesFont = camTwoRpmValues->font();
    camTwoRpmValuesFont.setPointSize(6);
    camTwoRpmValues->setFont(camTwoRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(fuelRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        camTwoRpmValues->setItem(0, i, cell);
    }
    auto *camTwoBottomAxis = new QHBoxLayout();
    camTwoBottomAxis->setContentsMargins(camTwoMapAxisLabel->width() + 5 + camTwoMap->verticalHeader()->width(), 0, 0, 0);
    camTwoBottomAxis->addWidget(camTwoRpmValues, 1);
    camTwoGridLayout->addLayout(camTwoBottomAxis);
    auto *camTwoRpmLabel = new QLabel(tr("RPM (rev/min)"), camTwoGridPanel);
    camTwoRpmLabel->setAlignment(Qt::AlignHCenter);
    camTwoRpmLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camTwoGridLayout->addWidget(camTwoRpmLabel);
    auto *camTwoSurface = new MapSurfacePreview(camTwoMap, camTwoPage);
    auto *camTwoSplit=new QSplitter(Qt::Horizontal,camTwoPage);camTwoSplit->setObjectName("cam2Angle1Split");camTwoSplit->setChildrenCollapsible(false);camTwoGridPanel->setMinimumWidth(180);camTwoSurface->setMinimumSize(100,100);
    camTwoSplit->addWidget(camTwoGridPanel);camTwoSplit->addWidget(camTwoSurface);camTwoSplit->setStretchFactor(0,3);camTwoSplit->setStretchFactor(1,2);camTwoSplit->setSizes({600,400});
    installEcumasterToolbar(camTwoLayout, camTwoPage, camTwoMap, camTwoFileActions, nullptr, tr("CAM2 angle 1"),camTwoSplit);
    camTwoLayout->addWidget(camTwoSplit,1);
    auto *camTwoFoot = new QLabel(tr("Target advance in crank degrees. Select CAM2 angle 1 in Parameters after writing the table. Initial zero values are inactive references; review the actual engine calibration."), camTwoPage);
    camTwoFoot->setWordWrap(true);
    camTwoMap->setToolTip(camTwoFoot->text());camTwoFoot->hide();
    camTwoMap->setProperty("rpmGrid",QVariant::fromValue(static_cast<QObject*>(camTwoRpmValues)));camTwoMap->setObjectName("cam2TargetTable");camTwoRpmValues->setObjectName("cam2TargetRpm");
    auto *camTwoTableWindow=workspace->addSubWindow(camTwoPage);
    camTwoTableWindow->setWindowTitle(tr("CAM 2 - CAM2 angle 1 [°]"));camTwoTableWindow->setProperty("desktopWindowId","parameter:vvt.cam2.table");
    camTwoTableWindow->setAttribute(Qt::WA_DeleteOnClose,false);camTwoTableWindow->resize(1000,740);boundsGuard->watch(camTwoTableWindow);camTwoTableWindow->hide();

    auto *camTwoSecondPage = new QWidget();
    auto *camTwoSecondLayout = new QVBoxLayout(camTwoSecondPage);
    // Title is displayed by the MDI window.
    auto *camTwoSecondMap = new LiveMapTable(camTwoSecondPage);
    camTwoSecondMap->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camTwoSecondMap->horizontalHeader()->setDefaultSectionSize(38);
    camTwoSecondMap->horizontalHeader()->setMinimumSectionSize(12);
    camTwoSecondMap->verticalHeader()->setMinimumSectionSize(16);
    camTwoSecondMap->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    camTwoSecondMap->verticalHeader()->setDefaultSectionSize(28);
    camTwoSecondMap->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    camTwoSecondMap->setAlternatingRowColors(true);
    camTwoSecondMap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    camTwoSecondMap->setMinimumSize(220, 180);

    QStringList camTwoSecondRpmHeaders, camTwoSecondLoadHeaders;
    for (int i = 0; i < 16; ++i) {
        camTwoSecondRpmHeaders.append(fuelRpmBins.at(i));
        camTwoSecondLoadHeaders.append(fuelMapBins.at(15 - i));
    }
    camTwoSecondMap->setVerticalHeaderLabels(camTwoSecondLoadHeaders);
    camTwoSecondMap->horizontalHeader()->hide();
    for(int r=0;r<16;++r)for(int c=0;c<16;++c){auto *cell=new QTableWidgetItem(QStringLiteral("0.00"));cell->setTextAlignment(Qt::AlignCenter);camTwoSecondMap->setItem(r,c,cell);}
    camTwoSecondMap->setProperty("camTargetHeatmap",true);
    installMapHeatmap(camTwoSecondMap);
    auto *camTwoSecondEditBar = new QHBoxLayout();
    camTwoSecondEditBar->addStretch();
    installTableEditControls(camTwoSecondEditBar, camTwoSecondMap, true);
    // Context menu owns the editing actions; no right-side editing buttons.
    const auto camTwoSecondFileActions = installMapFileActions(camTwoSecondMap, QStringLiteral("cam2Target2"), fuelRpmBins, fuelMapBins, 90.0, -90.0);
    auto *camTwoSecondGridPanel = new QWidget(camTwoSecondPage);
    auto *camTwoSecondGridLayout = new QVBoxLayout(camTwoSecondGridPanel);
    camTwoSecondGridLayout->setContentsMargins(0, 0, 0, 0);
    camTwoSecondGridLayout->setSpacing(3);
    auto *camTwoSecondAxisRow = new QHBoxLayout();
    camTwoSecondAxisRow->setSpacing(5);
    auto *camTwoSecondMapAxisLabel = new QLabel(tr("M\nA\nP\n\nk\nP\na"), camTwoSecondGridPanel);
    camTwoSecondMapAxisLabel->setAlignment(Qt::AlignCenter);
    camTwoSecondMapAxisLabel->setFixedWidth(24);
    camTwoSecondMapAxisLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camTwoSecondAxisRow->addWidget(camTwoSecondMapAxisLabel, 0, Qt::AlignVCenter);
    camTwoSecondAxisRow->addWidget(camTwoSecondMap, 1);
    camTwoSecondGridLayout->addLayout(camTwoSecondAxisRow, 1);
    connect(camTwoSecondMap->verticalHeader(), &QHeaderView::sectionDoubleClicked, camTwoSecondPage, [camTwoSecondMap](int row){
        bool ok=false;const double value=QInputDialog::getDouble(camTwoSecondMap,QObject::tr("MAP breakpoint"),QObject::tr("MAP (kPa)"),camTwoSecondMap->verticalHeaderItem(row)->text().toDouble(),0,500,2,&ok);
        if(ok)camTwoSecondMap->verticalHeaderItem(row)->setText(QString::number(value,'f',2));
    });
    auto *camTwoSecondRpmValues = new QTableWidget(1, 16, camTwoSecondGridPanel);
    camTwoSecondRpmValues->horizontalHeader()->hide();
    camTwoSecondRpmValues->verticalHeader()->hide();
    camTwoSecondRpmValues->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    camTwoSecondRpmValues->setFocusPolicy(Qt::NoFocus);
    camTwoSecondRpmValues->setSelectionMode(QAbstractItemView::NoSelection);
    camTwoSecondRpmValues->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camTwoSecondRpmValues->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    camTwoSecondRpmValues->setMinimumHeight(32);
    camTwoSecondRpmValues->setMaximumHeight(32);
    camTwoSecondRpmValues->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    camTwoSecondRpmValues->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    // Match the 16 RPM breakpoints to the exact 16 map column widths.
    // Independent Stretch headers drift apart as the MDI window shrinks.
    for (int col = 0; col < 16; ++col)
        camTwoSecondRpmValues->setColumnWidth(col, camTwoSecondMap->columnWidth(col));
    connect(camTwoSecondMap->horizontalHeader(), &QHeaderView::sectionResized,
            camTwoSecondRpmValues, [camTwoSecondRpmValues](int column, int, int width) {
                camTwoSecondRpmValues->setColumnWidth(column, width);QFont font=camTwoSecondRpmValues->font();int points=8;for(;points>4;--points){font.setPointSize(points);if(QFontMetrics(font).horizontalAdvance(QStringLiteral("20000"))+3<=width)break;}font.setPointSize(points);camTwoSecondRpmValues->setFont(font);
            });
    connect(camTwoSecondMap->verticalHeader(), &QHeaderView::sectionResized,
            camTwoSecondMap, [camTwoSecondMap](int, int, int) {
                const int rowHeight = camTwoSecondMap->rowHeight(0);
                QFont f = camTwoSecondMap->verticalHeader()->font();
                f.setPointSize((std::max)(5, (std::min)(9, rowHeight / 3)));
                camTwoSecondMap->verticalHeader()->setFont(f);
            });
    QFont camTwoSecondRpmValuesFont = camTwoSecondRpmValues->font();
    camTwoSecondRpmValuesFont.setPointSize(6);
    camTwoSecondRpmValues->setFont(camTwoSecondRpmValuesFont);
    for (int i = 0; i < 16; ++i) {
        auto *cell = new QTableWidgetItem(fuelRpmBins.at(i));
        cell->setTextAlignment(Qt::AlignCenter);
        camTwoSecondRpmValues->setItem(0, i, cell);
    }
    auto *camTwoSecondBottomAxis = new QHBoxLayout();
    camTwoSecondBottomAxis->setContentsMargins(camTwoSecondMapAxisLabel->width() + 5 + camTwoSecondMap->verticalHeader()->width(), 0, 0, 0);
    camTwoSecondBottomAxis->addWidget(camTwoSecondRpmValues, 1);
    camTwoSecondGridLayout->addLayout(camTwoSecondBottomAxis);
    auto *camTwoSecondRpmLabel = new QLabel(tr("RPM (rev/min)"), camTwoSecondGridPanel);
    camTwoSecondRpmLabel->setAlignment(Qt::AlignHCenter);
    camTwoSecondRpmLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #e69a32;"));
    camTwoSecondGridLayout->addWidget(camTwoSecondRpmLabel);
    auto *camTwoSecondSurface = new MapSurfacePreview(camTwoSecondMap, camTwoSecondPage);
    auto *camTwoSecondSplit=new QSplitter(Qt::Horizontal,camTwoSecondPage);camTwoSecondSplit->setObjectName("cam2Angle2Split");camTwoSecondSplit->setChildrenCollapsible(false);camTwoSecondGridPanel->setMinimumWidth(180);camTwoSecondSurface->setMinimumSize(100,100);
    camTwoSecondSplit->addWidget(camTwoSecondGridPanel);camTwoSecondSplit->addWidget(camTwoSecondSurface);camTwoSecondSplit->setStretchFactor(0,3);camTwoSecondSplit->setStretchFactor(1,2);camTwoSecondSplit->setSizes({600,400});
    installEcumasterToolbar(camTwoSecondLayout, camTwoSecondPage, camTwoSecondMap, camTwoSecondFileActions, nullptr, tr("CAM2 angle 2"),camTwoSecondSplit);
    camTwoSecondLayout->addWidget(camTwoSecondSplit,1);
    auto *camTwoSecondFoot = new QLabel(tr("Target advance in crank degrees. Select CAM2 angle 2 in Parameters after writing the table. Initial zero values are inactive references; review the actual engine calibration."), camTwoSecondPage);
    camTwoSecondFoot->setWordWrap(true);
    camTwoSecondMap->setToolTip(camTwoSecondFoot->text());camTwoSecondFoot->hide();
    camTwoSecondMap->setProperty("rpmGrid",QVariant::fromValue(static_cast<QObject*>(camTwoSecondRpmValues)));camTwoSecondMap->setObjectName("cam2TargetTable2");camTwoSecondRpmValues->setObjectName("cam2TargetRpm2");
    auto *camTwoSecondTableWindow=workspace->addSubWindow(camTwoSecondPage);
    camTwoSecondTableWindow->setWindowTitle(tr("CAM 2 - CAM2 angle 2 [°]"));camTwoSecondTableWindow->setProperty("desktopWindowId","parameter:vvt.cam2.table2");
    camTwoSecondTableWindow->setAttribute(Qt::WA_DeleteOnClose,false);camTwoSecondTableWindow->resize(1000,740);boundsGuard->watch(camTwoSecondTableWindow);camTwoSecondTableWindow->hide();
    camSecondTableWindow->setAttribute(Qt::WA_DeleteOnClose,false);camSecondTableWindow->resize(1000,740);boundsGuard->watch(camSecondTableWindow);camSecondTableWindow->hide();

    // Each map is an independent MDI window. Keep its tab index reserved so
    // existing navigation indices for the other configuration pages stay stable.
    const QVector<QWidget *> mapPages{fuelPage, ignitionPage, afrPage};
    const QStringList mapTitles{tr("Fuel Table"), tr("Ignition Table"), tr("AFR Target")};
    for (int index = 2; index >= 0; --index) {
        // QTabWidget hides the removed page. Detach it before handing
        // ownership to QMdiSubWindow, then explicitly restore visibility.
        tabs->removeTab(index);
        QWidget *page = mapPages.at(index);
        page->setParent(nullptr);
        auto *placeholder = new QWidget(tabs);
        auto *placeholderLayout = new QVBoxLayout(placeholder);
        auto *openMap = new QPushButton(tr("Show %1").arg(mapTitles.at(index)), placeholder);
        placeholderLayout->addWidget(openMap, 0, Qt::AlignCenter);
        tabs->insertTab(index, placeholder, mapTitles.at(index));
        auto *window = workspace->addSubWindow(page);
        window->setWindowTitle(mapTitles.at(index));
        window->setAttribute(Qt::WA_DeleteOnClose, false);
        window->resize(1000, 740);
        window->move(35 + index * 35, 35 + index * 35);
        (*mapWindows)[index] = window;
        boundsGuard->watch(window);
        connect(openMap, &QPushButton::clicked, this, [workspace, window]() {
            window->showNormal();
            window->show();
            workspace->setActiveSubWindow(window);
        });
        window->hide();
    }
    // Start with an empty workspace. Open maps and graphs only on user request.
    if (*fuelGraphWindow) (*fuelGraphWindow)->hide();
    if (*ignitionGraphWindow) (*ignitionGraphWindow)->hide();
    workspace->setActiveSubWindow(nullptr);
    // User-selected external tune preview. No network access or ECU write path.
    auto *importPage = new QWidget(tabs);
    auto *importLayout = new QVBoxLayout(importPage);
    auto *importTitle = new QLabel(tr("BASE MAPS  |  Tunuino offline examples"), importPage);
    importTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: #e69a32;"));
    importLayout->addWidget(importTitle);
    auto *importNotice = new QLabel(tr("Original example maps are offline only. Values are not validated and cannot be flashed."), importPage);
    importNotice->setWordWrap(true);
    importLayout->addWidget(importNotice);
    auto *presetBar = new QHBoxLayout();
    auto *presetLabel = new QLabel(tr("Original example profile"), importPage);
    auto *presetSelect = new QComboBox(importPage);
    presetSelect->addItem(tr("Naturally aspirated - illustrative"), 0);
    presetSelect->addItem(tr("Turbo - illustrative"), 1);
    auto *presetMap = new QComboBox(importPage);
    presetMap->addItem(tr("Fuel / VE"), 0);
    presetMap->addItem(tr("Ignition advance"), 1);
    presetMap->addItem(tr("AFR Target"), 2);
    auto *presetLoad = new QPushButton(tr("Preview example"), importPage);
    presetBar->addWidget(presetLabel);
    presetBar->addWidget(presetSelect);
    presetBar->addWidget(presetMap);
    presetBar->addWidget(presetLoad);
    importLayout->addLayout(presetBar);
    auto *saveExample = new QPushButton(tr("Save example as JSON"), importPage);
    auto *openExample = new QPushButton(tr("Open JSON"), importPage);
    presetBar->addWidget(openExample);
    presetBar->addWidget(saveExample);
    auto *importTable = new QTableWidget(importPage);
    importTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    importTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    importTable->horizontalHeader()->setDefaultSectionSize(65);
    importTable->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    importTable->verticalHeader()->setDefaultSectionSize(28);
    importTable->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    importLayout->addWidget(importTable, 1);
    auto *importStatus = new QLabel(tr("No local tune loaded"), importPage);
    auto editableExample = QSharedPointer<bool>::create(false);
    auto loadedExample = QSharedPointer<QJsonObject>::create();
    importStatus->setWordWrap(true);
    importLayout->addWidget(importStatus);
    connect(presetLoad, &QPushButton::clicked, this, [=]() {
        // These are original mathematical examples, not tested engine calibrations.
        // They cannot be sent to an ECU through this page.
        const bool turbo = presetSelect->currentData().toInt() == 1;
        const int kind = presetMap->currentData().toInt();
        const double rpm[16] = {500,750,1000,1250,1500,1750,2000,2500,3000,3500,4000,4500,5000,5500,6000,6500};
        const double mapNA[16] = {20,25,30,35,40,45,50,55,60,65,70,75,80,85,90,100};
        const double mapTurbo[16] = {20,30,40,50,60,70,80,90,100,110,120,130,145,160,180,200};
        const double *load = turbo ? mapTurbo : mapNA;
        *editableExample = true;
        *loadedExample = QJsonObject();
        importTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
        importTable->clear();
        importTable->setRowCount(16);
        importTable->setColumnCount(16);
        QStringList horizontal, vertical;
        for (int c = 0; c < 16; ++c) horizontal.append(QString::number(rpm[c]));
        for (int r = 0; r < 16; ++r) vertical.append(QString::number(load[r]));
        importTable->setHorizontalHeaderLabels(horizontal);
        importTable->setVerticalHeaderLabels(vertical);
        for (int r = 0; r < 16; ++r) {
            for (int c = 0; c < 16; ++c) {
                const double normalizedLoad = load[r] / 100.0;
                const double normalizedRpm = rpm[c] / 6500.0;
                double value = 0.0;
                if (kind == 0)
                    value = 35.0 + 42.0 * normalizedLoad + 9.0 * normalizedRpm;
                else if (kind == 1)
                    value = 12.0 + 18.0 * normalizedRpm - 8.0 * normalizedLoad - (turbo ? 8.0 * qMax(0.0, normalizedLoad - 1.0) : 0.0);
                else
                    value = 14.7 - 2.0 * qMax(0.0, normalizedLoad - 0.55) - (turbo ? 0.8 * qMax(0.0, normalizedLoad - 1.0) : 0.0);
                auto *cell = new QTableWidgetItem(QString::number(value, 'f', 2));
                cell->setToolTip(tr("Illustrative calculated value. Not validated for any engine."));
                importTable->setItem(r, c, cell);
            }
        }
        importStatus->setText(tr("EXAMPLE ONLY — %1 / %2. Columns: RPM. Rows: MAP (kPa). Not a safe tune; do not flash.").arg(presetSelect->currentText(), presetMap->currentText()));
    });
    connect(saveExample, &QPushButton::clicked, this, [=]() {
        if (!*editableExample || importTable->rowCount() != 16 || importTable->columnCount() != 16) {
            QMessageBox::information(this, tr("Base Maps"), tr("Preview an original example before saving."));
            return;
        }
        const QString filename = QFileDialog::getSaveFileName(this, tr("Save offline example"), QStringLiteral("tunuino-example.json"), tr("JSON files (*.json)"));
        if (filename.isEmpty()) return;
        QJsonObject document;
        document.insert(QStringLiteral("format"), QStringLiteral("tunuino-offline-example-v1"));
        document.insert(QStringLiteral("validated"), false);
        document.insert(QStringLiteral("ecuWritable"), false);
        document.insert(QStringLiteral("profile"), loadedExample->isEmpty() ? presetSelect->currentText() : loadedExample->value(QStringLiteral("profile")).toString());
        document.insert(QStringLiteral("map"), loadedExample->isEmpty() ? presetMap->currentText() : loadedExample->value(QStringLiteral("map")).toString());
        document.insert(QStringLiteral("rowAxis"), QStringLiteral("MAP_kPa"));
        document.insert(QStringLiteral("columnAxis"), QStringLiteral("RPM"));
        QJsonArray rpm, pressure, cells;
        for (int c = 0; c < 16; ++c) rpm.append(importTable->horizontalHeaderItem(c)->text().toDouble());
        for (int r = 0; r < 16; ++r) {
            pressure.append(importTable->verticalHeaderItem(r)->text().toDouble());
            QJsonArray row;
            for (int c = 0; c < 16; ++c) {
                const auto *cell = importTable->item(r,c);
                bool ok = false;
                const double value = cell ? cell->text().toDouble(&ok) : 0.0;
                if (!ok || !std::isfinite(value)) {
                    QMessageBox::warning(this, tr("Invalid map"), tr("All 256 cells must contain finite numbers."));
                    return;
                }
                row.append(value);
            }
            cells.append(row);
        }
        document.insert(QStringLiteral("rpm"), rpm);
        document.insert(QStringLiteral("mapKpa"), pressure);
        document.insert(QStringLiteral("values"), cells);
        QSaveFile output(filename);
        if (!output.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, tr("Save failed"), output.errorString());
            return;
        }
        const QByteArray payload = QJsonDocument(document).toJson(QJsonDocument::Indented);
        if (output.write(payload) != payload.size() || !output.commit()) {
            QMessageBox::warning(this, tr("Save failed"), output.errorString());
            return;
        }
        importStatus->setText(tr("Saved illustrative offline map to %1. Never flash without calibration.").arg(filename));
    });
    connect(openExample, &QPushButton::clicked, this, [=]() {
        const QString filename = QFileDialog::getOpenFileName(this, tr("Open Tunuino offline map"), QString(), tr("JSON files (*.json)"));
        if (filename.isEmpty()) return;
        QFile file(filename);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) {
            QMessageBox::warning(this, tr("Open failed"), tr("File cannot be read or exceeds 1 MB."));
            return;
        }
        QJsonParseError error;
        const QJsonDocument json = QJsonDocument::fromJson(file.readAll(), &error);
        const QJsonObject obj = json.object();
        const QJsonArray rpm = obj.value(QStringLiteral("rpm")).toArray();
        const QJsonArray pressure = obj.value(QStringLiteral("mapKpa")).toArray();
        const QJsonArray rows = obj.value(QStringLiteral("values")).toArray();
        if (error.error != QJsonParseError::NoError ||
            obj.value(QStringLiteral("format")).toString() != QLatin1String("tunuino-offline-example-v1") ||
            rpm.size() != 16 || pressure.size() != 16 || rows.size() != 16 ||
            obj.value(QStringLiteral("validated")).toBool(true) ||
            obj.value(QStringLiteral("ecuWritable")).toBool(true)) {
            QMessageBox::warning(this, tr("Invalid map"), tr("Not a supported offline example."));
            return;
        }
        QStringList h, v;
        QVector<double> numbers;
        bool valid = true;
        for (int i = 0; i < 16; ++i) {
            if (!rpm[i].isDouble() || !pressure[i].isDouble()) { valid = false; break; }
            h.append(QString::number(rpm[i].toDouble()));
            v.append(QString::number(pressure[i].toDouble()));
            const QJsonArray row = rows[i].toArray();
            if (row.size() != 16) { valid = false; break; }
            for (const auto &item : row) {
                if (!item.isDouble() || !std::isfinite(item.toDouble())) { valid = false; break; }
                numbers.append(item.toDouble());
            }
            if (!valid) break;
        }
        if (!valid || numbers.size() != 256) {
            QMessageBox::warning(this, tr("Invalid map"), tr("Axes and all 256 values must be numeric."));
            return;
        }
        *loadedExample = obj;
        *editableExample = true;
        importTable->clear();
        importTable->setRowCount(16);
        importTable->setColumnCount(16);
        importTable->setHorizontalHeaderLabels(h);
        importTable->setVerticalHeaderLabels(v);
        for (int r = 0; r < 16; ++r)
            for (int c = 0; c < 16; ++c)
                importTable->setItem(r, c, new QTableWidgetItem(QString::number(numbers[r * 16 + c], 'f', 2)));
        importTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
        importStatus->setText(tr("Offline example loaded: %1. Double-click to edit. Not validated; ECU write disabled.").arg(filename));
    });
    tabs->addTab(importPage, tr("Base Maps"));

    auto *graphLog = new tunuino::GraphLogWidget(tabs);
    tabs->addTab(graphLog, tr("Graph Log"));
    auto *tools=new tunuino::ToolsSuite(this,navigationTree);
    tools->openIoConfiguration=[=]{if(*parameterNavigation)(*parameterNavigation)("io.configuration");};
    auto *serviceTool=new tunuino::ServiceDataWidget;
    auto *scopeTool=new tunuino::ScopeWidget;
    auto *triggerWizard=new tunuino::TriggerWizard;
    auto *outputTestTool=new tunuino::OutputTestWidget;
    auto *autotuneTool=new tunuino::AutotuneWidget;
    const auto toolWindow=[=](QWidget *widget,const QString &title){auto *window=workspace->addSubWindow(widget);window->setWindowTitle(title);window->setAttribute(Qt::WA_DeleteOnClose,false);window->resize(900,640);boundsGuard->watch(window);window->hide();return window;};
    auto *serviceWindow=toolWindow(serviceTool,tr("ECU information and Logbook"));
    if(startupProgress)startupProgress(40,"diagnostic tools");
    auto *scopeWindow=toolWindow(scopeTool,tr("Scope"));auto *outputTestWindow=toolWindow(outputTestTool,tr("Test outputs"));auto *autotuneWindow=toolWindow(autotuneTool,autotuneTool->windowTitle());
    const auto showTool=[=](QMdiSubWindow *window){if(!ecuSelection->proteus())return;window->showNormal();window->widget()->show();workspace->setActiveSubWindow(window);window->raise();};
    autotuneWindow->setProperty("desktopWindowId",QStringLiteral("Autotune|"));
    connect(autotuneTool,&QWidget::windowTitleChanged,autotuneWindow,&QWidget::setWindowTitle);
    const auto openAutotune=[=](bool parameters){if(!ecuSelection->proteus())return;if(parameters)autotuneTool->configure();else autotuneTool->review();showTool(autotuneWindow);};
    *toolNavigation=[=](int index){if(index==11)showTool(scopeWindow);else openAutotune(index==12);};
    tools->openServiceData=[=](int page){showTool(serviceWindow);serviceTool->showPage(page);};
    tools->openScope=[=]{showTool(scopeWindow);};tools->openOutputTest=[=]{showTool(outputTestWindow);};tools->openAutotune=[=]{openAutotune(true);};
    auto *tuneDisplay=new tunuino::TuneDisplayWidget;
    auto *tuneSubWindow=workspace->addSubWindow(tuneDisplay);
    tuneSubWindow->setWindowTitle(tr("Tune Display"));
    tuneSubWindow->setAttribute(Qt::WA_DeleteOnClose,false);const int gaugeWidths[]={600,780,1020};tuneSubWindow->resize(gaugeWidths[qBound(0,tunuino::option("gaugeSize",1),2)],560);
    *tuneWindow=tuneSubWindow;boundsGuard->watch(tuneSubWindow);tuneSubWindow->hide();

    auto *firmwarePage = new QWidget(tabs);
    auto *firmwareLayout = new QVBoxLayout(firmwarePage);
    auto *firmwareHeading = new QLabel(tr("FIRMWARE  |  Device management"), firmwarePage);
    firmwareHeading->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 11pt; color: #e69a32;"));
    firmwareLayout->addWidget(firmwareHeading);
    auto *firmwareInfo = new QLabel(tr("USB DFU device management. Windows bootloader detection is available without external tools. Native DFU flashing is experimental. Firmware is read back and verified after programming."), firmwarePage);
    firmwareInfo->setWordWrap(true);
    firmwareLayout->addWidget(firmwareInfo);
    auto *dfuForm = new QFormLayout();
    auto *imagePath = new QLineEdit(firmwarePage);
    imagePath->setReadOnly(true);
    auto *browseImage = new QPushButton(tr("Select firmware .bin..."), firmwarePage);
    auto *imageRow = new QWidget(firmwarePage);
    auto *imageRowLayout = new QHBoxLayout(imageRow);
    imageRowLayout->setContentsMargins(0, 0, 0, 0);
    imageRowLayout->addWidget(imagePath, 1);
    imageRowLayout->addWidget(browseImage);
    dfuForm->addRow(tr("Firmware image"), imageRow);
    auto *dfuPort = new QComboBox(firmwarePage);
    dfuPort->setEditable(false);
    dfuForm->addRow(tr("USB DFU device"), dfuPort);
    firmwareLayout->addLayout(dfuForm);
    auto *dfuButtons = new QHBoxLayout();
    auto *detectDfu = new QPushButton(tr("Detect USB DFU"), firmwarePage);
    auto *flashDfu = new QPushButton(tr("Flash and verify"), firmwarePage);
    flashDfu->setEnabled(true);
    auto *inspectBin = new QPushButton(tr("Validate firmware .bin"), firmwarePage);
    dfuButtons->addWidget(detectDfu);
    dfuButtons->addWidget(inspectBin);
    auto *prepareFlash = new QPushButton(tr("Prepare flash (no write)"), firmwarePage);
    dfuButtons->addWidget(prepareFlash);
    dfuButtons->addWidget(flashDfu);
    dfuButtons->addStretch();
    firmwareLayout->addLayout(dfuButtons);
    auto *dfuStatus = new QLabel(tr("Select the firmware .bin and detect USB DFU, then use Flash and verify."), firmwarePage);
    dfuStatus->setWordWrap(true);
    firmwareLayout->addWidget(dfuStatus);
    auto *dfuLog = new QPlainTextEdit(firmwarePage);
    dfuLog->setReadOnly(true);
    dfuLog->setMaximumBlockCount(500);
    firmwareLayout->addWidget(dfuLog, 1);
    connect(browseImage, &QPushButton::clicked, firmwarePage, [imagePath, firmwarePage]() {
        const QString file = QFileDialog::getOpenFileName(firmwarePage, QObject::tr("Select ECU firmware"), QString(), QObject::tr("Binary firmware (*.bin)"));
        if (!file.isEmpty()) imagePath->setText(file);
    });
    connect(flashDfu, &QPushButton::clicked, firmwarePage, [=]() {
#ifdef Q_OS_WIN
        QFile firmware(imagePath->text());
        if (!firmware.open(QIODevice::ReadOnly)) {
            dfuLog->appendPlainText(tr("FLASH BLOCKED: select a firmware .bin."));
            return;
        }
        const QByteArray image = firmware.readAll();
        if (image.size() < 8 || image.size() > 1048576) {
            dfuLog->appendPlainText(tr("FLASH BLOCKED: invalid firmware size."));
            return;
        }
        const QString imageHash = QString::fromLatin1(QCryptographicHash::hash(image,
            QCryptographicHash::Sha256).toHex());
        const QString warning = tr("This operation erases ECU Flash sectors and replaces the firmware.\n\n"
            "Firmware: %1\nBytes: %2\nSHA256: %3\n\n"
            "Confirm that the firmware is intended for this ECU and that the engine and actuators are disconnected. "
            "The ECU may require DFU recovery if interrupted.")
            .arg(QFileInfo(imagePath->text()).fileName()).arg(image.size()).arg(imageHash);
        if (QMessageBox::warning(firmwarePage, tr("Confirm destructive ECU Flash operation"),
            warning, QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        flashDfu->setEnabled(false);
        detectDfu->setEnabled(false);
        dfuLog->appendPlainText(tr("Starting native DFU flash; do not disconnect power or USB."));
        const bool success = TunuinoDfu::flash(image,
            [dfuLog](const QString &message) { dfuLog->appendPlainText(message); });
        dfuStatus->setText(success ? tr("Flash and verify PASS.")
            : tr("Flash blocked or failed. See DFU log; do not assume ECU is programmed."));
        flashDfu->setEnabled(true);
        detectDfu->setEnabled(true);
#else
        dfuLog->appendPlainText(tr("Native USB DFU flashing is Windows-only."));
#endif
    });
    connect(prepareFlash, &QPushButton::clicked, firmwarePage, [=]() {
        QFile file(imagePath->text());
        if (!file.open(QIODevice::ReadOnly)) {
            dfuLog->appendPlainText(tr("Flash preparation blocked: select a firmware .bin first."));
            return;
        }
        const QByteArray bytes = file.readAll();
        if (bytes.size() < 8 || bytes.size() > 1024 * 1024) {
            dfuLog->appendPlainText(tr("Flash preparation blocked: invalid firmware size."));
            return;
        }
        const auto *raw = reinterpret_cast<const uchar *>(bytes.constData());
        const quint32 stack = qFromLittleEndian<quint32>(raw);
        const quint32 reset = qFromLittleEndian<quint32>(raw + 4);
        if (stack < 0x20000000u || stack >= 0x20030000u || stack % 8u != 0
                || !(reset & 1u) || (reset & ~quint32(1)) < 0x08000000u
                || (reset & ~quint32(1)) >= 0x08000000u + quint32(bytes.size())) {
            dfuLog->appendPlainText(tr("Flash preparation blocked: invalid vector table."));
            return;
        }
        // STM32 1 MiB single-bank sectors: 4x16 KiB, 1x64 KiB, 7x128 KiB.
        const quint32 sectorEnds[] = {16384,32768,49152,65536,131072,
            262144,393216,524288,655360,786432,917504,1048576};
        int sectors = 0;
        while (sectors < 12 && sectorEnds[sectors] < quint32(bytes.size()))
            ++sectors;
        ++sectors;
        dfuLog->appendPlainText(tr("Flash plan ONLY (no write): %1 bytes, sectors 0-%2, start 0x08000000")
            .arg(bytes.size()).arg(sectors - 1));
        const quint32 eraseBytes = sectorEnds[sectors - 1];
        const int transferBytes = 2048;
        const int writeBlocks = (bytes.size() + transferBytes - 1) / transferBytes;
        dfuLog->appendPlainText(tr("Erase footprint: %1 bytes; program blocks: %2 (max %3 bytes each); readback bytes: %4")
            .arg(eraseBytes).arg(writeBlocks).arg(transferBytes).arg(bytes.size()));
        dfuLog->appendPlainText(tr("Erase sector start addresses:"));
        for (int i = 0; i < sectors; ++i) {
            const quint32 offset = i == 0 ? 0 : sectorEnds[i - 1];
            dfuLog->appendPlainText(tr("  Sector %1: 0x%2")
                .arg(i).arg(0x08000000u + offset, 8, 16, QLatin1Char('0')));
        }
        dfuLog->appendPlainText(tr("Preparation is read-only. Flash and verify programs the image and verifies it by reading it back."));
        dfuLog->appendPlainText(tr("Firmware SHA256: %1")
            .arg(QString::fromLatin1(QCryptographicHash::hash(bytes,
                QCryptographicHash::Sha256).toHex())));
        dfuLog->appendPlainText(tr("Preparation only: no erase/write attempted. This plan does not prove board compatibility."));
    });
    connect(inspectBin, &QPushButton::clicked, firmwarePage, [=]() {
        const QString path = imagePath->text();
        QFile file(path);
        if (path.isEmpty() || !file.open(QIODevice::ReadOnly)) {
            dfuLog->appendPlainText(tr("BIN validation: select an accessible .bin file first."));
            return;
        }
        const qint64 size = file.size();
        if (size < 8 || size > 1024 * 1024) {
            dfuLog->appendPlainText(tr("BIN rejected: size %1 bytes (expected 8 to 1048576).").arg(size));
            return;
        }
        const QByteArray bytes = file.readAll();
        if (bytes.size() != size) {
            dfuLog->appendPlainText(tr("BIN rejected: incomplete file read."));
            return;
        }
        const quint32 stack = qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(bytes.constData()));
        const quint32 reset = qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(bytes.constData() + 4));
        const bool stackValid = stack >= 0x20000000u && stack < 0x20030000u && (stack % 8u == 0u);
        const bool resetValid = (reset & 1u) && (reset & ~quint32(1)) >= 0x08000000u
            && (reset & ~quint32(1)) < (0x08000000u + quint32(size));
        const QString digest = QString::fromLatin1(QCryptographicHash::hash(bytes,
            QCryptographicHash::Sha256).toHex());
        dfuLog->appendPlainText(tr("BIN preflight: %1 bytes, SHA256 %2").arg(size).arg(digest));
        dfuLog->appendPlainText(tr("Vector table: initial SP=0x%1, reset handler=0x%2")
            .arg(stack, 8, 16, QLatin1Char('0')).arg(reset, 8, 16, QLatin1Char('0')));
        dfuLog->appendPlainText(stackValid && resetValid
            ? tr("BIN vector preflight passed. This does NOT prove ECU compatibility.")
            : tr("BIN vector preflight FAILED. Do not flash this image."));
    });
    connect(detectDfu, &QPushButton::clicked, firmwarePage, [=]() {
        if (property("ecuTransportOpen").toBool() || !firmwarePage->isVisible()) return;
        dfuPort->clear();
        flashDfu->setEnabled(true);
        dfuLog->clear();
#ifdef Q_OS_WIN
        // Read-only native Windows enumeration: no external ST tool required.
        HDEVINFO devices = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
        if (devices == INVALID_HANDLE_VALUE) {
            dfuStatus->setText(tr("Windows USB enumeration failed."));
            return;
        }
        SP_DEVINFO_DATA deviceInfo{};
        deviceInfo.cbSize = sizeof(deviceInfo);
        for (DWORD index = 0; SetupDiEnumDeviceInfo(devices, index, &deviceInfo); ++index) {
            wchar_t hardwareIds[4096]{};
            if (!SetupDiGetDeviceRegistryPropertyW(devices, &deviceInfo, SPDRP_HARDWAREID,
                    nullptr, reinterpret_cast<PBYTE>(hardwareIds), sizeof(hardwareIds), nullptr))
                continue;
            const QString hardwareId = QString::fromWCharArray(hardwareIds).toUpper();
            // ST's ROM USB DFU bootloader has VID 0483 and PID DF11.
            if (!hardwareId.contains(QStringLiteral("VID_0483&PID_DF11"))) continue;
            wchar_t description[512]{};
            SetupDiGetDeviceRegistryPropertyW(devices, &deviceInfo, SPDRP_DEVICEDESC,
                nullptr, reinterpret_cast<PBYTE>(description), sizeof(description), nullptr);
            const QString name = QString::fromWCharArray(description);
            wchar_t service[512]{};
            const bool hasService = SetupDiGetDeviceRegistryPropertyW(devices, &deviceInfo,
                SPDRP_SERVICE, nullptr, reinterpret_cast<PBYTE>(service), sizeof(service), nullptr) != FALSE;
            wchar_t manufacturer[512]{};
            const bool hasManufacturer = SetupDiGetDeviceRegistryPropertyW(devices, &deviceInfo,
                SPDRP_MFG, nullptr, reinterpret_cast<PBYTE>(manufacturer), sizeof(manufacturer), nullptr) != FALSE;
            wchar_t instanceId[1024]{};
            const bool hasInstanceId = SetupDiGetDeviceInstanceIdW(devices, &deviceInfo,
                instanceId, DWORD(sizeof(instanceId) / sizeof(instanceId[0])), nullptr) != FALSE;
            const QString driverService = hasService ? QString::fromWCharArray(service) : tr("(unknown)");
            const QString driverManufacturer = hasManufacturer ? QString::fromWCharArray(manufacturer) : tr("(unknown)");
            const QString deviceInstance = hasInstanceId ? QString::fromWCharArray(instanceId) : hardwareId;
            dfuPort->addItem(QStringLiteral("STM32 BOOTLOADER — %1").arg(name), deviceInstance);
            dfuLog->appendPlainText(tr("Windows detected: %1 (%2)").arg(name, hardwareId));
            dfuLog->appendPlainText(tr("Driver service: %1").arg(driverService));
            dfuLog->appendPlainText(tr("Driver manufacturer: %1").arg(driverManufacturer));
            dfuLog->appendPlainText(tr("Device instance: %1").arg(deviceInstance));
            // Locate the WinUSB device interface associated with this exact PnP
            // instance. SetupDi device presence alone is not a usable USB handle.
            const GUID winUsbInterface = {0xA5DCBF10, 0x6530, 0x11D2,
                {0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED}};
            HDEVINFO interfaces = SetupDiGetClassDevsW(&winUsbInterface, nullptr, nullptr,
                DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
            bool interfaceFound = false;
            if (interfaces != INVALID_HANDLE_VALUE) {
                SP_DEVICE_INTERFACE_DATA iface{};
                iface.cbSize = sizeof(iface);
                for (DWORD n = 0; SetupDiEnumDeviceInterfaces(interfaces, nullptr,
                        &winUsbInterface, n, &iface); ++n) {
                    DWORD needed = 0;
                    SetupDiGetDeviceInterfaceDetailW(interfaces, &iface, nullptr, 0, &needed, nullptr);
                    if (!needed) continue;
                    QByteArray detailStorage(int(needed), char(0));
                    auto *detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W *>(detailStorage.data());
                    detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
                    SP_DEVINFO_DATA linked{};
                    linked.cbSize = sizeof(linked);
                    if (!SetupDiGetDeviceInterfaceDetailW(interfaces, &iface, detail, needed, nullptr, &linked))
                        continue;
                    wchar_t linkedId[1024]{};
                    if (!SetupDiGetDeviceInstanceIdW(interfaces, &linked, linkedId, 1024, nullptr))
                        continue;
                    if (QString::fromWCharArray(linkedId).compare(deviceInstance, Qt::CaseInsensitive) != 0)
                        continue;
                    interfaceFound = true;
                    HANDLE handle = CreateFileW(detail->DevicePath, GENERIC_READ | GENERIC_WRITE,
                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
                    if (handle == INVALID_HANDLE_VALUE) {
                        dfuLog->appendPlainText(tr("WinUSB interface found; opening failed (Windows error %1).")
                            .arg(GetLastError()));
                        break;
                    }
                    WINUSB_INTERFACE_HANDLE usb = nullptr;
                    if (!WinUsb_Initialize(handle, &usb)) {
                        dfuLog->appendPlainText(tr("WinUSB initialization failed (Windows error %1).")
                            .arg(GetLastError()));
                    } else {
                        USB_DEVICE_DESCRIPTOR descriptor{};
                        ULONG transferred = 0;
                        if (WinUsb_GetDescriptor(usb, USB_DEVICE_DESCRIPTOR_TYPE, 0, 0,
                                reinterpret_cast<PUCHAR>(&descriptor), sizeof(descriptor), &transferred)
                                && transferred == sizeof(descriptor)) {
                            dfuLog->appendPlainText(tr("WinUSB open OK: VID %1, PID %2, USB %3.%4")
                                .arg(descriptor.idVendor, 4, 16, QLatin1Char('0'))
                                .arg(descriptor.idProduct, 4, 16, QLatin1Char('0'))
                                .arg((descriptor.bcdUSB >> 8) & 0xff)
                                .arg((descriptor.bcdUSB >> 4) & 0xf));
                        } else {
                            dfuLog->appendPlainText(tr("WinUSB opened; device descriptor read failed (Windows error %1).")
                                .arg(GetLastError()));
                        }
                        // Inspect DFU interface alternate settings and memory layout
                        // strings. These standard descriptor requests are read-only.
                        USB_INTERFACE_DESCRIPTOR ifaceDescriptor{};
                        if (WinUsb_QueryInterfaceSettings(usb, 0, &ifaceDescriptor)) {
                            dfuLog->appendPlainText(tr("USB interface: class=%1, subclass=%2, protocol=%3, alternate=%4")
                                .arg(unsigned(ifaceDescriptor.bInterfaceClass))
                                .arg(unsigned(ifaceDescriptor.bInterfaceSubClass))
                                .arg(unsigned(ifaceDescriptor.bInterfaceProtocol))
                                .arg(unsigned(ifaceDescriptor.bAlternateSetting)));
                            if (ifaceDescriptor.bInterfaceClass != 0xFE ||
                                    ifaceDescriptor.bInterfaceSubClass != 0x01) {
                                dfuLog->appendPlainText(tr("Warning: selected USB interface is not DFU class/subclass."));
                            }
                            if (ifaceDescriptor.iInterface != 0) {
                                UCHAR stringBytes[256]{};
                                ULONG stringLength = 0;
                                if (WinUsb_GetDescriptor(usb, USB_STRING_DESCRIPTOR_TYPE,
                                        ifaceDescriptor.iInterface, 0x0409, stringBytes,
                                        sizeof(stringBytes), &stringLength)
                                        && stringLength >= 2 && stringBytes[1] == USB_STRING_DESCRIPTOR_TYPE) {
                                    const int chars = qMin(int(stringBytes[0]), int(stringLength)) / 2 - 1;
                                    QString layout;
                                    for (int j = 0; j < chars; ++j) {
                                        const unsigned code = unsigned(stringBytes[2 + 2*j])
                                            | (unsigned(stringBytes[3 + 2*j]) << 8);
                                        layout.append(QChar(ushort(code)));
                                    }
                                    dfuLog->appendPlainText(tr("DFU interface memory descriptor: %1").arg(layout));
                                } else {
                                    dfuLog->appendPlainText(tr("DFU interface string descriptor unavailable (Windows error %1).")
                                        .arg(GetLastError()));
                                }
                            }
                        } else {
                            dfuLog->appendPlainText(tr("USB interface descriptor unavailable (Windows error %1).")
                                .arg(GetLastError()));
                        }
                        // Parse the DFU functional descriptor from the configuration
                        // descriptor before allowing any future upload implementation.
                        // This is a standard USB descriptor read, not a memory read.
                        UCHAR configBytes[1024]{};
                        ULONG configLength = 0;
                        if (WinUsb_GetDescriptor(usb, USB_CONFIGURATION_DESCRIPTOR_TYPE, 0, 0,
                                configBytes, sizeof(configBytes), &configLength)
                                && configLength >= 9) {
                            bool foundDfu = false;
                            for (ULONG offset = 0; offset + 2 <= configLength;) {
                                const UCHAR len = configBytes[offset];
                                if (len < 2 || offset + len > configLength) break;
                                if (configBytes[offset + 1] == 0x21 && len >= 9) {
                                    const unsigned attributes = configBytes[offset + 2];
                                    const unsigned transferSize = unsigned(configBytes[offset + 5])
                                        | (unsigned(configBytes[offset + 6]) << 8);
                                    const unsigned version = unsigned(configBytes[offset + 7])
                                        | (unsigned(configBytes[offset + 8]) << 8);
                                    dfuLog->appendPlainText(tr("DFU capabilities: upload=%1, download=%2, transfer=%3 bytes, DFU version=0x%4")
                                        .arg((attributes & 0x02) ? tr("yes") : tr("no"))
                                        .arg((attributes & 0x01) ? tr("yes") : tr("no"))
                                        .arg(transferSize)
                                        .arg(version, 4, 16, QLatin1Char('0')));
                                    foundDfu = true;
                                    break;
                                }
                                offset += len;
                            }
                            if (!foundDfu)
                                dfuLog->appendPlainText(tr("DFU functional descriptor not found; memory reading not enabled."));
                        } else {
                            dfuLog->appendPlainText(tr("USB configuration descriptor unavailable; memory reading not enabled."));
                        }
                        // DFU_GETSTATE (0x05) and DFU_GETSTATUS (0x03) are
                        // read-only USB class requests. Never issue DNLOAD here.
                        UCHAR state = 0xff;
                        ULONG received = 0;
                        WINUSB_SETUP_PACKET stateRequest{};
                        stateRequest.RequestType = 0xA1;
                        stateRequest.Request = 0x05;
                        stateRequest.Value = 0;
                        stateRequest.Index = 0;
                        stateRequest.Length = 1;
                        if (WinUsb_ControlTransfer(usb, stateRequest, &state, 1, &received, nullptr)
                                && received == 1) {
                            dfuLog->appendPlainText(tr("DFU GETSTATE OK: state=%1").arg(unsigned(state)));
                        } else {
                            dfuLog->appendPlainText(tr("DFU GETSTATE failed (Windows error %1).")
                                .arg(GetLastError()));
                        }
                        UCHAR status[6]{};
                        received = 0;
                        WINUSB_SETUP_PACKET statusRequest{};
                        statusRequest.RequestType = 0xA1;
                        statusRequest.Request = 0x03;
                        statusRequest.Value = 0;
                        statusRequest.Index = 0;
                        statusRequest.Length = 6;
                        if (WinUsb_ControlTransfer(usb, statusRequest, status, 6, &received, nullptr)
                                && received == 6) {
                            const unsigned pollMs = unsigned(status[1]) | (unsigned(status[2]) << 8)
                                | (unsigned(status[3]) << 16);
                            dfuLog->appendPlainText(tr("DFU GETSTATUS OK: status=%1, poll=%2 ms, state=%3, iString=%4")
                                .arg(unsigned(status[0])).arg(pollMs)
                                .arg(unsigned(status[4])).arg(unsigned(status[5])));
                        } else {
                            dfuLog->appendPlainText(tr("DFU GETSTATUS failed (Windows error %1).")
                                .arg(GetLastError()));
                        }
                        // DFU_CLRSTATUS is only valid in dfuERROR (state 10).
                        // Never send it on a healthy or unidentified interface.
                        if (received == 6 && status[4] == 10) {
                            WINUSB_SETUP_PACKET clearRequest{};
                            clearRequest.RequestType = 0x21;
                            clearRequest.Request = 0x04;
                            clearRequest.Value = 0;
                            clearRequest.Index = 0;
                            clearRequest.Length = 0;
                            ULONG cleared = 0;
                            UCHAR unused = 0;
                            if (WinUsb_ControlTransfer(usb, clearRequest, &unused, 0, &cleared, nullptr)) {
                                dfuLog->appendPlainText(tr("DFU CLRSTATUS sent (no flash erase/write)."));
                                UCHAR after[6]{};
                                ULONG afterLength = 0;
                                if (WinUsb_ControlTransfer(usb, statusRequest, after, 6, &afterLength, nullptr)
                                        && afterLength == 6) {
                                    dfuLog->appendPlainText(tr("DFU after CLRSTATUS: status=%1, state=%2")
                                        .arg(unsigned(after[0])).arg(unsigned(after[4])));
                                } else {
                                    dfuLog->appendPlainText(tr("DFU status after CLRSTATUS failed (Windows error %1).")
                                        .arg(GetLastError()));
                                }
                            } else {
                                dfuLog->appendPlainText(tr("DFU CLRSTATUS failed (Windows error %1).")
                                    .arg(GetLastError()));
                            }
                        }
                        // STM32 DfuSe: set address pointer with DNLOAD block 0.
                        // This command changes the bootloader read cursor only;
                        // it does not erase or program flash. Read exactly 256 bytes.
                        UCHAR ready[6]{};
                        ULONG readyLength = 0;
                        if (WinUsb_ControlTransfer(usb, statusRequest, ready, 6, &readyLength, nullptr)
                                && readyLength == 6 && ready[0] == 0 && ready[4] == 2) {
                            WINUSB_SETUP_PACKET addressRequest{};
                            addressRequest.RequestType = 0x21;
                            addressRequest.Request = 0x01; // DFU_DNLOAD
                            addressRequest.Value = 0;
                            addressRequest.Index = 0;
                            addressRequest.Length = 5;
                            UCHAR addressCommand[5] = {0x21, 0x00, 0x00, 0x00, 0x08};
                            ULONG sent = 0;
                            if (WinUsb_ControlTransfer(usb, addressRequest, addressCommand, 5, &sent, nullptr)
                                    && sent == 5) {
                                UCHAR pointerStatus[6]{};
                                ULONG pointerLength = 0;
                                if (WinUsb_ControlTransfer(usb, statusRequest, pointerStatus, 6,
                                        &pointerLength, nullptr) && pointerLength == 6) {
                                    const unsigned poll = unsigned(pointerStatus[1])
                                        | (unsigned(pointerStatus[2]) << 8)
                                        | (unsigned(pointerStatus[3]) << 16);
                                    if (poll > 0 && poll <= 1000) Sleep(poll);
                                    UCHAR finalStatus[6]{};
                                    ULONG finalLength = 0;
                                    if (WinUsb_ControlTransfer(usb, statusRequest, finalStatus, 6,
                                            &finalLength, nullptr) && finalLength == 6
                                            && finalStatus[0] == 0 && finalStatus[4] == 5) {
                                        // DNLOAD leaves the device in dfuDNLOAD-IDLE (5).
                                        // DFU_UPLOAD is only legal after DFU_ABORT returns it
                                        // to dfuIDLE (2). The address pointer is retained.
                                        WINUSB_SETUP_PACKET toIdle{};
                                        toIdle.RequestType = 0x21;
                                        toIdle.Request = 0x06; // DFU_ABORT
                                        toIdle.Index = 0;
                                        toIdle.Length = 0;
                                        UCHAR unusedByte = 0;
                                        ULONG abortLength = 0;
                                        const bool aborted = WinUsb_ControlTransfer(usb, toIdle,
                                            &unusedByte, 0, &abortLength, nullptr) != FALSE;
                                        UCHAR idleStatus[6]{};
                                        ULONG idleLength = 0;
                                        const bool idle = aborted &&
                                            WinUsb_ControlTransfer(usb, statusRequest, idleStatus, 6,
                                                &idleLength, nullptr) && idleLength == 6
                                            && idleStatus[0] == 0 && idleStatus[4] == 2;
                                        dfuLog->appendPlainText(tr("DFU before UPLOAD: ABORT=%1, status=%2, state=%3")
                                            .arg(aborted ? tr("OK") : tr("FAILED"))
                                            .arg(unsigned(idleStatus[0])).arg(unsigned(idleStatus[4])));
                                        if (idle) {
                                        // Read only the selected firmware length, never beyond
                                        // the 1 MiB internal Flash descriptor. No erase/write.
                                        QFile reference(imagePath->text());
                                        const bool referenceOpen = !imagePath->text().isEmpty()
                                            && reference.open(QIODevice::ReadOnly);
                                        const qint64 firmwareSize = referenceOpen ? reference.size() : 256;
                                        const qint64 targetSize = firmwareSize;
                                        if (targetSize < 8 || targetSize > 1024 * 1024) {
                                            dfuLog->appendPlainText(tr("Flash read skipped: invalid selected firmware size."));
                                        } else {
                                            QByteArray flash;
                                            flash.reserve(int(targetSize));
                                            bool complete = true;
                                            const int transferSize = 2048;
                                            for (int offset = 0; offset < targetSize; offset += transferSize) {
                                                const int length = int(qMin(qint64(transferSize), targetSize - offset));
                                                WINUSB_SETUP_PACKET upload{};
                                                upload.RequestType = 0xA1;
                                                upload.Request = 0x02; // DFU_UPLOAD
                                                upload.Value = USHORT(2 + offset / transferSize);
                                                upload.Index = 0;
                                                upload.Length = USHORT(length);
                                                UCHAR chunk[2048]{};
                                                ULONG readLength = 0;
                                                const BOOL ok = WinUsb_ControlTransfer(usb, upload, chunk,
                                                    ULONG(length), &readLength, nullptr);
                                                if (!ok || readLength != ULONG(length)) {
                                                    const DWORD error = ok ? 0 : GetLastError();
                                                    dfuLog->appendPlainText(tr("Flash read FAILED at offset %1: received %2/%3 bytes, Windows error %4")
                                                        .arg(offset).arg(readLength).arg(length).arg(error));
                                                    complete = false;
                                                    break;
                                                }
                                                flash.append(reinterpret_cast<const char *>(chunk), length);
                                            }
                                            if (complete && flash.size() == targetSize) {
                                                dfuLog->appendPlainText(tr("Flash read OK: %1 bytes at 0x08000000; SHA256=%2")
                                                    .arg(flash.size())
                                                    .arg(QString::fromLatin1(QCryptographicHash::hash(
                                                        flash, QCryptographicHash::Sha256).toHex())));
                                                dfuLog->appendPlainText(tr("First 32 bytes: %1")
                                                    .arg(QString::fromLatin1(flash.left(32).toHex(' '))));
                                                if (referenceOpen) {
                                                    const QByteArray expected = reference.readAll();
                                                    if (expected.size() == firmwareSize
                                                            && flash.left(expected.size()) == expected) {
                                                        dfuLog->appendPlainText(tr("Firmware comparison PASS: all %1 firmware bytes match.")
                                                            .arg(expected.size()));
                                                    } else {
                                                        int mismatch = 0;
                                                        while (mismatch < expected.size() && mismatch < flash.size()
                                                            && expected[mismatch] == flash[mismatch]) ++mismatch;
                                                        dfuLog->appendPlainText(tr("Firmware comparison DIFFERENT at offset 0x%1.")
                                                            .arg(mismatch, 8, 16, QLatin1Char('0')));
                                                    }
                                                }
                                            }
                                        }
                                        } else {
                                            dfuLog->appendPlainText(tr("Flash read skipped: DFU did not return to idle after address selection."));
                                        }
                                    } else {
                                        dfuLog->appendPlainText(tr("Address pointer not ready: status=%1, state=%2")
                                            .arg(unsigned(finalStatus[0])).arg(unsigned(finalStatus[4])));
                                    }
                                }
                            } else {
                                dfuLog->appendPlainText(tr("DFU set-address failed (Windows error %1)")
                                    .arg(GetLastError()));
                            }
                            // Return the DFU state machine to idle after an upload.
                            WINUSB_SETUP_PACKET abortRequest{};
                            abortRequest.RequestType = 0x21;
                            abortRequest.Request = 0x06; // DFU_ABORT
                            abortRequest.Index = 0;
                            abortRequest.Length = 0;
                            UCHAR dummy = 0;
                            ULONG ignored = 0;
                            WinUsb_ControlTransfer(usb, abortRequest, &dummy, 0, &ignored, nullptr);
                        } else {
                            dfuLog->appendPlainText(tr("Flash read skipped: DFU is not in idle state."));
                        }
                        WinUsb_Free(usb);
                    }
                    CloseHandle(handle);
                    break;
                }
                SetupDiDestroyDeviceInfoList(interfaces);
            }
            if (!interfaceFound)
                dfuLog->appendPlainText(tr("No matching WinUSB interface path found; USB handle not opened."));
            dfuLog->appendPlainText(tr("DFU diagnostics may read Flash. No Flash erase or programming operation was attempted."));
        }
        SetupDiDestroyDeviceInfoList(devices);
        dfuStatus->setText(dfuPort->count() > 0
            ? tr("STM32 USB DFU bootloader detected by Windows. Select the firmware and use Flash and verify.")
            : tr("No STM32 DFU bootloader (VID 0483 / PID DF11) found. Check bootloader mode and USB driver."));
#else
        dfuStatus->setText(tr("Native DFU detection is available on Windows only."));
#endif
    });
    // The menu and Configuration share the same firmware page.
    // Keep its widget as a hidden tab page to preserve the existing DFU controls.
    tabs->addTab(firmwarePage, tr("Firmware"));
    const int firmwareTabIndex = tabs->indexOf(firmwarePage);
    tabs->tabBar()->setTabVisible(firmwareTabIndex, false);
    // Each calibration has one persistent MDI window. No second navigation tree.
    tabs->tabBar()->hide();
    auto sensorPanels=QSharedPointer<QVector<tunuino::SensorCalibrationWidget*>>::create();
    auto parameterPanels=QSharedPointer<QVector<tunuino::ParameterWidget*>>::create();
    auto parameterWindows=QSharedPointer<QMap<QString,QPointer<QMdiSubWindow>>>::create();(*parameterWindows)["vvt.table"]=vvtTableWindow;(*parameterWindows)["vvt.table2"]=camSecondTableWindow;(*parameterWindows)["vvt.cam2.table"]=camTwoTableWindow;(*parameterWindows)["vvt.cam2.table2"]=camTwoSecondTableWindow;
    auto dbwSignals=std::make_shared<tunuino::DbwSignals>();
    auto *dbwSetup = new tunuino::DbwWidget(dbwSignals);
    dbwSetup->setParent(this);
    dbwSetup->hide();
    auto *dbwMonitor = new tunuino::DbwWidget(dbwSignals, true);
    dbwMonitor->setParent(this);
    dbwMonitor->hide();
    auto *textLog=new tunuino::TextLogWidget;auto *textWindow=toolWindow(textLog,tr("Text Log"));(*parameterWindows)["analysis.text"]=textWindow;
    auto *scatter=new tunuino::ScatterPlotWidget(graphLog);auto *scatterWindow=toolWindow(scatter,tr("Scatter Plot"));(*parameterWindows)["analysis.scatter"]=scatterWindow;
    graphLog->inspectionChanged=[=](const tunuino::LogSample *sample){textLog->inspect(sample);};
    auto *gaugeDisplay=new tunuino::TuneDisplayWidget(nullptr,true);auto *gaugeWindow=toolWindow(gaugeDisplay,tr("Gauges"));(*parameterWindows)["runtime.gauges"]=gaugeWindow;const int gaugeSizes[]={600,780,1020};gaugeWindow->resize(gaugeSizes[qBound(0,tunuino::option("gaugeSize",1),2)],560);
    QPushButton *tpsReadButton=nullptr;QLabel *tpsReadStatus=nullptr;
    for(auto kind:{tunuino::SensorKind::Tps,tunuino::SensorKind::Map,tunuino::SensorKind::Clt,tunuino::SensorKind::Iat,tunuino::SensorKind::Lambda,tunuino::SensorKind::Battery,tunuino::SensorKind::FuelPressure,tunuino::SensorKind::OilPressure}){
        auto *panel=new tunuino::SensorCalibrationWidget(kind);sensorPanels->append(panel);const auto name=tunuino::SensorCalibrationCodec::name(kind);
        auto *window=toolWindow(panel,tr("Sensors and inputs - %1").arg(name));window->resize(panel->sizeHint()+QSize(12,30));(*parameterWindows)["sensor:"+name]=window;
    }
    auto inputPanels=QSharedPointer<QVector<tunuino::SensorInputsWidget*>>::create();
    const QStringList inputKeys{"inputs.analog","inputs.crank","inputs.cam1","inputs.temperature","inputs.pressure"};
    for(int mode=0;mode<5;++mode){if(mode==2)continue;auto *panel=new tunuino::SensorInputsWidget(tunuino::SensorInputsWidget::Mode(mode));inputPanels->append(panel);panel->openScope=[=]{showTool(scopeWindow);};auto *window=toolWindow(panel,panel->title());window->resize(panel->sizeHint()+QSize(12,30));(*parameterWindows)[mode==0?"inputs.monitor":mode==2?"inputs.cam1.monitor":mode==4?"inputs.pressure.monitor":inputKeys[mode]]=window;}
    // Retain reference data when reopening older projects.
    auto *camSensitivity = new tunuino::SensitivityCurve(this);
    camSensitivity->hide();
    auto *cam1PulseMonitor=new tunuino::VssMonitor(nullptr,tunuino::VssMonitor::Source::Cam1);auto *cam1PulseWindow=toolWindow(cam1PulseMonitor,tr("CAM 1 - Live pulses"));(*parameterWindows)["inputs.cam1.pulses"]=cam1PulseWindow;cam1PulseWindow->resize(cam1PulseMonitor->sizeHint()+QSize(12,30));
    auto *cam1Signal=new tunuino::CamSignalWidget(false);auto *cam1SignalWindow=toolWindow(cam1Signal,tr("CAM 1 - Signal and phase"));(*parameterWindows)["inputs.cam1.monitor"]=cam1SignalWindow;cam1SignalWindow->resize(cam1Signal->sizeHint()+QSize(12,30));
    auto *cam2Signal=new tunuino::CamSignalWidget(true);auto *cam2SignalWindow=toolWindow(cam2Signal,tr("CAM 2 - Signal and phase"));(*parameterWindows)["inputs.cam2.signal"]=cam2SignalWindow;cam2SignalWindow->resize(cam2Signal->sizeHint()+QSize(12,30));
    auto *secondVvtMonitor=new tunuino::VvtMonitor(true);auto *secondVvtWindow=toolWindow(secondVvtMonitor,tr("VVT - CAM 2 - ECU state"));(*parameterWindows)["vvt.cam2.monitor"]=secondVvtWindow;secondVvtWindow->resize(secondVvtMonitor->sizeHint()+QSize(12,30));
    auto *cam2Monitor=new tunuino::VssMonitor(nullptr,tunuino::VssMonitor::Source::Cam2);auto *cam2Window=toolWindow(cam2Monitor,tr("CAM 2 - Live pulses"));(*parameterWindows)["inputs.cam2.monitor"]=cam2Window;cam2Window->resize(cam2Monitor->sizeHint()+QSize(12,30));
    auto *vssMonitor=new tunuino::VssMonitor;auto *vssWindow=toolWindow(vssMonitor,tr("Vehicle speed - Live readings"));(*parameterWindows)["speed.monitor"]=vssWindow;vssWindow->resize(vssMonitor->sizeHint()+QSize(12,30));
    auto *vtecMonitor=new tunuino::VtecMonitor;auto *vtecWindow=toolWindow(vtecMonitor,tr("VTEC - ECU state"));(*parameterWindows)["vtec.monitor"]=vtecWindow;vtecWindow->resize(vtecMonitor->sizeHint()+QSize(12,30));
    auto *vvtMonitor=new tunuino::VvtMonitor;auto *vvtWindow=toolWindow(vvtMonitor,tr("VVT - CAM 1 - ECU state"));(*parameterWindows)["vvt.monitor"]=vvtWindow;vvtWindow->resize(vvtMonitor->sizeHint()+QSize(12,30));
    auto sensorWizards=QSharedPointer<QMap<QString,QPointer<tunuino::SensorCurveWizard>>>::create();
    (*sensorWizards)["sensorwizard:IAT"]=new tunuino::SensorCurveWizard(tunuino::SensorKind::Iat,false,this);
    (*sensorWizards)["sensorwizard:CLT"]=new tunuino::SensorCurveWizard(tunuino::SensorKind::Clt,false,this);
    (*sensorWizards)["sensorwizard:Temperature"]=new tunuino::SensorCurveWizard(tunuino::SensorKind::Iat,true,this);
    (*sensorWizards)["sensorwizard:MAP"]=new tunuino::SensorCurveWizard(tunuino::SensorKind::Map,false,this);
    (*sensorWizards)["sensorwizard:Pressure"]=new tunuino::SensorCurveWizard(tunuino::SensorKind::Map,false,this,true);
    for(auto *sensor:*sensorPanels){
        const auto kind=sensor->kind();
        const QString wizardKey=kind==tunuino::SensorKind::Iat?"sensorwizard:IAT":
            kind==tunuino::SensorKind::Clt?"sensorwizard:CLT":
            kind==tunuino::SensorKind::Map?"sensorwizard:MAP":
            tunuino::SensorCalibrationCodec::pressure(kind)?"sensorwizard:Pressure":QString{};
        if(wizardKey.isEmpty())continue;
        if(auto *bar=sensor->findChild<QLabel*>("sensorHeading")){
            auto *assistant=new QAction(tr("Calibration assistant"),bar);
            bar->addAction(assistant);
            connect(assistant,&QAction::triggered,this,[=]{(*sensorWizards)[wizardKey]->open();});
        }
    }
    auto *crankTabs=new QTabWidget;
    crankTabs->setObjectName("crankshaftTrigger");
    auto *crankWindow=toolWindow(crankTabs,tr("Crankshaft trigger"));
    crankWindow->setProperty("desktopWindowId","parameter:ignition.primary");
    crankWindow->resize(720,520);
    for(const auto &block:tunuino::ParameterCatalog::blocks()){
        auto *panel=new tunuino::ParameterWidget(block);
        parameterPanels->append(panel);
        if(block.key=="ignition.primary" || block.key=="inputs.primary") {
            crankTabs->addTab(panel,block.key=="ignition.primary"?tr("Primary trigger"):tr("Signal conditioning"));
            (*parameterWindows)[block.key]=crankWindow;
            continue;
        }
        if(block.key.endsWith(".outputs")||block.key=="inputs.pressure"){
            panel->setParent(this);
            panel->hide();
            continue;
        }
        auto *window=toolWindow(panel,block.title);
        window->resize(panel->sizeHint()+QSize(12,30));
        (*parameterWindows)[block.key]=window;
    }
    auto *etbTune1=new tunuino::EtbAutotune(0),*etbTune2=new tunuino::EtbAutotune(1);
    for(auto *tune:{etbTune1,etbTune2}){const int channel=tune==etbTune1?1:2;auto *window=toolWindow(tune,tr("ETB %1 - PID Autotune").arg(channel));window->resize(tune->sizeHint()+QSize(12,30));(*parameterWindows)[QString("etb.%1.autotune").arg(channel)]=window;}
    for(auto *panel:*parameterPanels)panel->centralizeAssignments();
    for(auto *panel:*parameterPanels)if(panel->block().key.endsWith(".outputs")){
        panel->configureEngineAssignments=[=]{
            if(*parameterNavigation)(*parameterNavigation)("io.configuration");
        };
    }
    crankTabs->addTab(triggerWizard,tr("Timing setup"));
    triggerWizard->openScope=[=]{showTool(scopeWindow);};triggerWizard->openFiringOrder=[=]{if(*parameterNavigation)(*parameterNavigation)("ignition.firing");};
    scopeTool->captured=[=](const tunuino::ToolSnapshot &source,const QByteArray &header,const QByteArray &samples){triggerWizard->observeScope(source,header,samples);};
    auto *proteusOutputs = new tunuino::ProjectOutputs(false);
    auto *uaefiOutputs = new tunuino::ProjectOutputs(true);
    auto *proteusOutputWindow = toolWindow(proteusOutputs,tr("Outputs"));
    auto *uaefiOutputWindow = toolWindow(uaefiOutputs,tr("Outputs"));
    for (auto *w : {proteusOutputWindow,uaefiOutputWindow}) w->resize(480,260);
    auto *proteusOil = new tunuino::OilPressureProtection;
    auto *uaefiOil = new tunuino::OilPressureProtection;
    auto *proteusOilWindow = toolWindow(proteusOil,tr("Engine protection - Oil pressure"));
    auto *uaefiOilWindow = toolWindow(uaefiOil,tr("Engine protection - Oil pressure"));
    for (auto *w : {proteusOilWindow,uaefiOilWindow}) w->resize(495,420);
    if(startupProgress)startupProgress(55,"inputs and outputs");
    auto *proteusSwitches=new tunuino::SwitchInputs(false);
    auto *uaefiSwitches=new tunuino::SwitchInputs(true);
    auto *proteusSwitchWindow=toolWindow(proteusSwitches,tr("Sensors and inputs - Switch inputs"));
    auto *uaefiSwitchWindow=toolWindow(uaefiSwitches,tr("Sensors and inputs - Switch inputs"));
    for(auto *w:{proteusSwitchWindow,uaefiSwitchWindow}) w->resize(580,250);
    *parameterNavigation=[=](const QString &key){
        const bool uaefi=ecuSelection->selected()=="UAefi";
        if ((key=="protection.oil" || key=="inputs.switches") && !ecuSelection->selected().isEmpty()) {
            auto *w=key=="inputs.switches" ? (uaefi?uaefiSwitchWindow:proteusSwitchWindow) : (uaefi?uaefiOilWindow:proteusOilWindow);
            w->showNormal();w->widget()->show();workspace->setActiveSubWindow(w);w->raise();
            return;
        }
        if (!ecuSelection->selected().isEmpty() && (key.startsWith("projectOutput.") ||
                (uaefi && (key=="outputs.pump" || key=="outputs.fan" || key=="outputs.main")))) {
            const auto id=key.section('.',1);
            for (const auto &spec:tunuino::projectOutputs(uaefi)) {
                if (spec.key!=id) continue;
                auto *w=uaefi?uaefiOutputWindow:proteusOutputWindow;
                (uaefi?uaefiOutputs:proteusOutputs)->open(id);
                w->setWindowTitle(tr("Outputs - %1").arg(spec.title));
                w->showNormal(); w->widget()->show(); workspace->setActiveSubWindow(w); w->raise();
                break;
            }
            return;
        }
        if((key=="io.uaefi.pinout"&&ecuSelection->selected()!="UAefi")||(key!="io.uaefi.pinout"&&!ecuSelection->proteus()))return;if((*sensorWizards).contains(key)){(*sensorWizards)[key]->open();return;}if(key=="ignition.primary" || key=="inputs.primary" || key=="ignition.wizard"){
            crankTabs->setCurrentIndex(key=="inputs.primary"?1:0);
            showTool(crankWindow);
            return;
        }auto *window=(*parameterWindows).value(key).data();if(!window)return;if(!window->property("parameterOpened").toBool()){if(auto *parameters=dynamic_cast<tunuino::ParameterWidget*>(window->widget()))window->resize(parameters->sizeHint()+QSize(12,30));window->setProperty("parameterOpened",true);}window->showNormal();window->widget()->show();workspace->setActiveSubWindow(window);window->raise();};
    auto *ioConfiguration = new tunuino::IoConfigurationWidget;
    proteusOutputs->reserved=[=](const QString &contact) {
        if (ioConfiguration->usesContact(contact)) return true;
        for(auto *panel:*parameterPanels) if(panel->block().key=="outputs.pwm") {
            auto values=panel->editorState()["values"].toObject();
            for(auto prefix:{QString("idle"),QString("boost")}) {
                const auto ls=QString("LS%1").arg(values[prefix+"Channel"].toInt());
                for(const auto &pin:tunuino::proteusPins(1))
                    if(pin.signal==ls && contact==QString("J102/%1").arg(pin.number)) return true;
            }
        }
        return false;
    };
    ioConfiguration->setProperty("ecuBoard","Proteus");
    ioConfiguration->configurationAllowed=[=]{return ecuSelection->proteus() && !property("mapWriteBusy").toBool();};
    ioConfiguration->openConfiguration = [=](const QString &key) { (*parameterNavigation)(key); };
    auto *ioWindow = toolWindow(ioConfiguration, tr("Proteus Pinout"));
    ioWindow->setProperty("desktopWindowId",QStringLiteral("Inputs and outputs|ioConfiguration"));
    ioWindow->resize(1000, 660);
    ioConfiguration->setStyleSheet(
        "QWidget#ioConfiguration{background:black;color:white;}"
        "QTableWidget{background:#141414;alternate-background-color:#1d1d1d;gridline-color:#353535;border:1px solid #9a1d21;selection-background-color:#951419;}"
        "QHeaderView::section{background:#191919;color:#fff;border:0;border-bottom:1px solid #af191b;padding:4px;}"
        "QTabWidget::pane{background:#101010;border:1px solid #a91619;}"
        "QTabBar::tab{background:#171717;color:white;padding:4px 8px;}"
        "QTabBar::tab:selected{background:#751013;border:1px solid #d22;}"
        "QTableWidget QPushButton{background:#202020;color:white;border:1px solid #505050;padding:2px;}"
        "QTableWidget QPushButton:hover{background:#8c1518;}"
        "QComboBox{background:white;color:black;border:1px solid #bbb;padding:3px;}");
    (*parameterWindows)["io.configuration"] = ioWindow;
    auto *ioItem = new QTreeWidgetItem(QStringList{tr("ECU setup")});
    QFont ioFont=ioItem->font(0);ioFont.setBold(true);ioItem->setFont(0,ioFont);
    navigationTree->insertTopLevelItem(0, ioItem);
    auto *proteusItem=new QTreeWidgetItem(ioItem,{tr("ECU Proteus")});proteusItem->setFont(0,ioFont);
    parameterItem(proteusItem,tr("Proteus Pinout"),"io.configuration");
    auto *uaefiItem=new QTreeWidgetItem(ioItem,{tr("ECU UAefi")});uaefiItem->setFont(0,ioFont);
    auto *uaefiPinout=new tunuino::UaefiPinoutWidget;
    auto *uaefiWindow=toolWindow(uaefiPinout,tr("UAefi Pinout"));uaefiWindow->resize(850,680);
    (*parameterWindows)["io.uaefi.pinout"]=uaefiWindow;
    parameterItem(uaefiItem,tr("UAefi Pinout"),"io.uaefi.pinout");
    ioItem->setExpanded(true);proteusItem->setExpanded(true);uaefiItem->setExpanded(true);
    const int avContacts[] = {13,24,14,25,15,26,16,27,17,28,18};
    const int atContacts[] = {19,30,20,31};

    for (auto *sensor : *sensorPanels) {
        const auto name = tunuino::SensorCalibrationCodec::name(sensor->kind());
        const bool temperature = tunuino::SensorCalibrationCodec::temperature(sensor->kind());
        QStringList choices{tr("Disabled")};
        for (int i = 0; i < (temperature ? 4 : 11); ++i)
            choices << QString("%1%2 — J103 / %3").arg(temperature ? "AT" : "AV")
                .arg(i + 1).arg(temperature ? atContacts[i] : avContacts[i]);
        ioConfiguration->add(sensor, {name, temperature ? "AT" : "AV", choices,
            [sensor] { return sensor->editorState()["input"].toInt(); },
            [sensor](int input, QString &error) {
                auto state = sensor->editorState();
                state["input"] = input;
                return sensor->restoreEditor(state, true, error);
            },
            [] { return true; },
            [=] { ioConfiguration->openConfiguration("sensor:" + name); },
            sensor->findChild<QPushButton*>("sensorSave"),[sensor,name]{return sensor->kind()==tunuino::SensorKind::Tps?tr("TPS / ETB 1 main"):name;}});
    }
    for (auto *parameters : *parameterPanels) {
        const auto key=parameters->block().key;
        const bool analog=key=="fuel.flex";
        const bool solenoid=key=="vtec.setup"||key=="vvt.parameters"||key=="vvt.cam2.parameters";
        const bool digital=key=="inputs.vss"||key=="inputs.cam2";
        if(!analog&&!solenoid&&!digital)continue;
        for(const auto &field:parameters->block().fields){
            if(field.key!=(analog?"input":solenoid?"output":key=="inputs.vss"?"vssInput":"cam2Input"))continue;
            const QString name=analog?tr("Flex fuel"):key=="vtec.setup"?tr("VTEC solenoid"):
                key=="vvt.parameters"?tr("VVT CAM 1 solenoid"):key=="vvt.cam2.parameters"?tr("VVT CAM 2 solenoid"):
                key=="inputs.vss"?tr("Vehicle speed"):tr("CAM 2 sensor");
            ioConfiguration->add(parameters, {name,analog?"AV":solenoid?"LS":key,field.choices,
                [parameters,field]{return parameters->editorState()["values"].toObject()[field.key].toInt();},
                [parameters,field](int selected,QString &error){
                    auto state=parameters->editorState();
                    auto values=state["values"].toObject();
                    values[field.key]=selected;
                    state["values"]=values;
                    return parameters->editConnections(state,error);
                },
                []{return true;},
                [=]{ioConfiguration->openConfiguration(key);},
                parameters->findChild<QPushButton*>("parameterSave")});
        }
    }
    for(auto *panel:*parameterPanels)if(panel->block().page==12){for(const auto &field:panel->block().fields){
        const bool bridge=field.key=="bridge",input=field.key.startsWith("input");if(!bridge&&!input)continue;
        const int index=input?field.key.mid(5).toInt():-1;QStringList choices;
        if(bridge)choices=field.choices;else{choices<<tr("Disabled");for(int i=0;i<11;++i)choices<<QString("AV%1 — J103 / %2").arg(i+1).arg(avContacts[i]);}
        const QStringList roles{tr("Accelerator pedal main"),tr("Accelerator pedal check"),tr("ETB 1 main"),tr("ETB 1 TPS check"),tr("ETB 2 TPS main"),tr("ETB 2 TPS check")};
        const QString name=bridge?(panel->block().key=="etb.1.setup"?tr("ETB 1 motor"):tr("ETB 2 motor")):roles.value(index);
        ioConfiguration->add(panel, {name,bridge?"HBRIDGE":"AV",choices,
            [panel,field]{return panel->editorState()["values"].toObject()[field.key].toInt();},
            [panel,field](int selected,QString &error){auto state=panel->editorState();auto values=state["values"].toObject();values[field.key]=selected;state["values"]=values;return panel->editConnections(state,error);},
            []{return true;},
            [=]{(*parameterNavigation)(panel->block().key);},panel->findChild<QPushButton*>("parameterSave")});
    }}
    for(auto *profile:*parameterPanels)if(profile->block().key=="ignition.firing"){
        const auto profilePage = [=](QString key, QString title) {
            auto *page = new QWidget;
            page->setObjectName(key);
            auto *layout = new QVBoxLayout(page);
            layout->addStretch();
            auto *note = new QLabel(tr("The first engine profile write includes all cylinder and relay connections."),page);
            note->setWordWrap(true);
            layout->addWidget(note);
            auto *save = new QPushButton(tr("Write to ECU"),page);
            save->setObjectName("engineProfileWrite");
            layout->addWidget(save,0,Qt::AlignLeft);
            auto *source = profile->findChild<QPushButton*>("parameterSave");
            connect(save,&QPushButton::clicked,page,[=]{profile->saveProfileSection(key);});
            auto *status = profile->findChild<QLabel*>("parameterStatus");
            auto *feedback = new QLabel(page);
            feedback->setWordWrap(true);
            layout->insertWidget(layout->indexOf(save),feedback);
            auto *timer = new QTimer(page);
            const auto refresh = [=] {
                note->setVisible(!profile->hasStoredEngineProfile());
                feedback->setText(status->text());
                feedback->setVisible(!status->isHidden());
                save->setEnabled(source->isEnabled());
                tunuino::showPendingWrite(save,profile->profileSectionPending(key));
            };
            connect(timer,&QTimer::timeout,page,[=]{if(page->isVisible())refresh();});
            refresh();
            timer->start(200);
            auto *w = toolWindow(page,title);
            w->resize(560,key.startsWith("outputs.") ? 235 : 400);
            (*parameterWindows)[key] = w;
            return page;
        };
        auto *injectors = profilePage("fuel.connections",tr("Fueling - Injector connections"));
        auto *coils = profilePage("ignition.connections",tr("Ignition - Coil connections"));
        auto *pump = profilePage("outputs.pump",tr("Outputs - Fuel pump"));
        auto *fan = profilePage("outputs.fan",tr("Outputs - Coolant fan"));
        const auto profileSetting = [=](QWidget *page, QString key, QString label, bool temperature) {
            auto *layout = static_cast<QVBoxLayout*>(page->layout());
            auto *form = layout->findChild<QFormLayout*>("outputSettings");
            if (!form) {
                form = new QFormLayout;
                form->setObjectName("outputSettings");
                form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
                layout->insertLayout(0,form);
            }
            auto *value = new QDoubleSpinBox(page);
            value->setObjectName(key);
            value->setDecimals(temperature ? 2 : 0);
            value->setRange(0,temperature ? 120 : 3000);
            value->setKeyboardTracking(false);
            value->setSuffix(temperature ? tr(" °C") : tr(" ms"));
            form->addRow(label,value);
            const int scale = temperature ? 100 : 1;
            const auto refresh = [=] {
                const auto engine = profile->editorState()["engineProfile"].toObject();
                QSignalBlocker blocker(value);
                if (key=="fanOnCenti") value->setMinimum((engine["fanOffCenti"].toInt()+1)/100.);
                if (key=="fanOffCenti") value->setMaximum((engine["fanOnCenti"].toInt()-1)/100.);
                value->setValue(engine[key].toDouble()/scale);
            };
            refresh();
            auto *timer = new QTimer(value);
            connect(timer,&QTimer::timeout,page,[=]{if(page->isVisible() && !value->hasFocus())refresh();});
            timer->start(200);
            connect(value,&QDoubleSpinBox::valueChanged,page,[=](double number){
                if (!ecuSelection->proteus() || !profile->isEnabled()) { refresh(); return; }
                auto state=profile->editorState();
                auto engine=state["engineProfile"].toObject();
                engine[key]=qRound(number*scale);
                state["engineProfile"]=engine;
                QString error;
                if (!profile->editConnections(state,error)) {refresh();statusBar()->showMessage(error,10000);}
            });
        };
        profileSetting(pump,"pumpPrimeMs",tr("Pump prime time"),false);
        profileSetting(fan,"fanOnCenti",tr("Fan on temperature"),true);
        profileSetting(fan,"fanOffCenti",tr("Fan off temperature"),true);
        profilePage("outputs.main",tr("Outputs - Main relay"));
        const auto partner=[](const QJsonObject &engine,int row){
            if(engine["operation"].toInt()<3)return -1;
            const auto cylinders=engine["cylinders"].toArray();
            if(row>=cylinders.size())return -1;
            const int angle=cylinders[row].toObject()["tdc"].toInt();
            for(int i=0;i<cylinders.size();++i)
                if(i!=row&&qAbs(cylinders[i].toObject()["tdc"].toInt()-angle)==36000)return i;
            return -1;
        };
        const int ls[]={3,15,4,16,5,6,7,19,8,20,9,21,10,11,12,23};
        const int ign[]={35,34,22,33,32,31,30,29,28,27,26,25};
        for(bool spark:{false,true})for(int row=0;row<12;++row){
            const QString field=spark?"coil":"injector";
            const QString name=(spark?tr("Ignition — cylinder %1"):tr("Injector — cylinder %1")).arg(row+1);
            QStringList choices{tr("Not assigned")};
            for(int port=0;port<(spark?12:16);++port)
                choices<<QString("%1%2 — J102 / %3").arg(spark?"IGN":"LS").arg(port+1).arg(spark?ign[port]:ls[port]);
            ioConfiguration->add(spark ? coils : injectors, {name,spark?"IGN":"LS",choices,
                [profile,row,field]{
                    const auto cylinders=profile->editorState()["engineProfile"].toObject()["cylinders"].toArray();
                    return row<cylinders.size()?cylinders[row].toObject()[field].toInt(-1)+1:0;
                },
                [profile,row,field,spark,partner](int selected,QString &error){
                    auto state=profile->editorState();
                    auto engine=state["engineProfile"].toObject();
                    auto cylinders=engine["cylinders"].toArray();
                    if(row>=cylinders.size()){error=tr("Configure the cylinder count first.");return false;}
                    auto cylinder=cylinders[row].toObject();
                    cylinder[field]=selected-1;
                    cylinders[row]=cylinder;
                    const int pair=spark?partner(engine,row):-1;
                    if(pair>=0){auto other=cylinders[pair].toObject();other[field]=selected-1;cylinders[pair]=other;}
                    engine["cylinders"]=cylinders;
                    state["engineProfile"]=engine;
                    return profile->editConnections(state,error);
                },
                [profile,row,spark,partner]{
                    const auto engine=profile->editorState()["engineProfile"].toObject();
                    if(row>=engine["cylinders"].toArray().size())return false;
                    const int pair=spark?partner(engine,row):-1;
                    return pair<0||pair>row;
                },
                [=]{ioConfiguration->openConfiguration(spark?"ignition.connections":"fuel.connections");},
                profile->findChild<QPushButton*>("parameterSave"),
                [profile,row,spark,partner,name]{
                    const int pair=spark?partner(profile->editorState()["engineProfile"].toObject(),row):-1;
                    return pair>=0?tr("Ignition — cylinders %1 / %2").arg(row+1).arg(pair+1):name;
                }});
        }
    }
    for (auto *trigger : *parameterPanels) if (trigger->block().key == "ignition.primary") {
        ioConfiguration->add(trigger, {tr("Crankshaft sensor"), "Crank",
            {tr("Disabled"), tr("J101 / 5 (+), 13 (-)")},
            [trigger] { return trigger->editorState()["values"].toObject()["capture"].toInt(); },
            [trigger](int input, QString &error) {
                auto state = trigger->editorState();
                auto values = state["values"].toObject();
                values["capture"] = input;
                state["values"] = values;
                return trigger->editConnections(state,error);
            },
            [] { return true; },
            [=] { (*parameterNavigation)("ignition.primary"); },
            trigger->findChild<QPushButton*>("parameterSave")});
    }
    for (auto *trigger : *parameterPanels) if (trigger->block().key == "ignition.primary") {
        tunuino::IoConfigurationWidget::Binding cam{tr("CAM 1 sensor"),"CAM1",
            {tr("Disabled"),tr("J101 / 4 (+), 12 (-)")},
            [trigger]{return trigger->editorState()["values"].toObject()["capture"].toInt();},
            [trigger](int input,QString &error){
                auto state=trigger->editorState();auto values=state["values"].toObject();
                values["capture"]=input;state["values"]=values;return trigger->editConnections(state,error);
            },[]{return true;},[=]{(*parameterNavigation)("ignition.primary");},
            trigger->findChild<QPushButton*>("parameterSave")};
        cam.connectionHelp=tr("Trigger capture is shared by CAM 1 and the crankshaft sensor. Enabling or disabling it changes both inputs. These pins are dedicated; no alternate pin can be selected.");
        ioConfiguration->add(trigger, cam);
    }
    for (auto *profile : *parameterPanels) if (profile->block().key == "ignition.firing") {
        const QStringList roles{tr("Fuel pump relay"), tr("Cooling fan relay"), tr("Main relay")};
        const int pins[] = {3,15,4,16,5,6,7,19,8,20,9,21,10,11,12,23};
        QStringList choices{tr("Disabled")};
        for (int i = 0; i < 16; ++i) choices << QString("LS%1 — J102 / %2").arg(i+1).arg(pins[i]);
        for (int i = 0; i < roles.size(); ++i) {
            const QString key = QStringList{"outputs.pump","outputs.fan","outputs.main"}.at(i);
            auto *owner = parameterWindows->value(key)->widget();
            ioConfiguration->add(owner, {roles[i], "LS", choices,
                [profile, i] { return profile->editorState()["engineProfile"].toObject()["auxiliaryOutputs"].toArray()[i].toInt(); },
                [profile, i](int output, QString &error) {
                    auto state = profile->editorState();
                    auto engine = state["engineProfile"].toObject();
                    auto outputs = engine["auxiliaryOutputs"].toArray();
                    outputs[i] = output;
                    engine["auxiliaryOutputs"] = outputs;
                    state["engineProfile"] = engine;
                    return profile->editConnections(state,error);
                },
                [] { return true; },
                [=] { (*parameterNavigation)(key); },
                profile->findChild<QPushButton*>("parameterSave")});
        }
    }
    auto *dock = new QDockWidget(tr("Engine Status"), this);
    dock->setObjectName("EngineStatusDock");
    auto *statusPanel = new QWidget(dock);
    auto *statusLayout = new QVBoxLayout(statusPanel);
    statusLayout->setContentsMargins(10, 12, 10, 12);
    statusLayout->setSpacing(8);
    auto *readingsTitle = new QLabel(tr("LIVE ENGINE DATA"), statusPanel);
    readingsTitle->setStyleSheet(QStringLiteral("font-weight: bold; color: #e69a32;"));
    statusLayout->addWidget(readingsTitle);
    auto *readings = new QFormLayout();
    readings->setLabelAlignment(Qt::AlignLeft);
    auto liveReadings = QSharedPointer<QVector<QLabel *>>::create();
    for (const char *parameter : {"RPM", "TPS", "MAP", "Lambda", "CLT", "IAT", "Battery"}) {
        auto *value = new QLabel(tr("No telemetry"), statusPanel);
        value->setStyleSheet(QStringLiteral("color: #a9aaad;"));
        readings->addRow(QString::fromLatin1(parameter), value);
        liveReadings->append(value);
    }
    statusLayout->addLayout(readings);
    // Read only validated, real telemetry values from the Engine Status panel.
    // Invalid or disconnected telemetry removes the crosshair rather than simulating it.
    auto *operatingPointTimer = new QTimer(this);
    operatingPointTimer->setInterval(150);
    connect(operatingPointTimer, &QTimer::timeout, this,
            [maps, ignitionMap, afrMap, vvtMap, vvtRpmValues, camSecondMap, camSecondRpmValues, camTwoMap,camTwoRpmValues,camTwoSecondMap,camTwoSecondRpmValues, liveReadings, fuelRpmBins, ignitionRpmBins, afrRpmBins]() {
        bool rpmOk = false, mapOk = false;
        const double rpm = liveReadings->at(0)->text().section(QLatin1Char(' '), 0, 0).toDouble(&rpmOk);
        const QString mapText = liveReadings->at(2)->text();
        const double kpa = mapText.section(QLatin1Char(' '), 0, 0).toDouble(&mapOk);
        if (!rpmOk || !mapOk) {
            maps->clearOperatingPoint();
            ignitionMap->clearOperatingPoint();
            afrMap->clearOperatingPoint();vvtMap->clearOperatingPoint();camSecondMap->clearOperatingPoint();camTwoMap->clearOperatingPoint();camTwoSecondMap->clearOperatingPoint();
            return;
        }
        maps->setOperatingPoint(rpm, kpa, fuelRpmBins);
        ignitionMap->setOperatingPoint(rpm, kpa, ignitionRpmBins);
        afrMap->setOperatingPoint(rpm, kpa, afrRpmBins);
        QStringList vvtBins;for(int i=0;i<16;++i)vvtBins<<vvtRpmValues->item(0,i)->text();vvtMap->setOperatingPoint(rpm,kpa,vvtBins);vvtBins.clear();for(int i=0;i<16;++i)vvtBins<<camSecondRpmValues->item(0,i)->text();camSecondMap->setOperatingPoint(rpm,kpa,vvtBins);for(auto pair:{qMakePair(camTwoMap,camTwoRpmValues),qMakePair(camTwoSecondMap,camTwoSecondRpmValues)}){vvtBins.clear();for(int i=0;i<16;++i)vvtBins<<pair.second->item(0,i)->text();pair.first->setOperatingPoint(rpm,kpa,vvtBins);}
    });
    operatingPointTimer->start();

    auto *identityTitle = new QLabel(tr("ECU CONNECTION"), statusPanel);
    identityTitle->setStyleSheet(QStringLiteral("font-weight: bold; color: #e69a32;"));
    statusLayout->addSpacing(12);
    statusLayout->addWidget(identityTitle);
    connectionStatus_ = new QLabel(tr("ECU disconnected"), statusPanel);
    connectionStatus_->setObjectName(QStringLiteral("EcuConnectionStatus"));
    connectionStatus_->setWordWrap(true);
    connectionStatus_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    statusLayout->addWidget(connectionStatus_);
    statusLayout->addStretch(1);
    dock->setWidget(statusPanel);
    dock->setMinimumWidth(245);
    dock->setMaximumWidth(400);
    addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->hide();
    *engineStatusDockRef = dock;
    auto *session = new tunuino::SerialSession(this);
    session->setTargetAllowed(false);
    auto identityVerified = QSharedPointer<bool>::create(false);
    auto ecuOnline = QSharedPointer<bool>::create(false);
    auto ecuClean = QSharedPointer<bool>::create(false);
    auto powerState = QSharedPointer<tunuino::EcuPowerState>::create();
    auto ecuIdentity = QSharedPointer<QByteArray>::create();
    auto *writer = new tunuino::MapWriteTransaction(this);
    auto readBusy = QSharedPointer<bool>::create(false);
    auto validationPending = QSharedPointer<bool>::create(false);
    auto writePending = QSharedPointer<bool>::create(false);
    auto ecuGeneration = QSharedPointer<quint32>::create(0);
    struct MapBase { QByteArray bytes, identity; quint32 generation=0; };
    auto mapBases = QSharedPointer<std::array<MapBase,7>>::create();
    struct SensorBase { QByteArray header,aux,identity,controls,controls2,etb;quint32 generation=0; };
    auto sensorBase=QSharedPointer<SensorBase>::create();
    auto *mapProject=new tunuino::MapProject(this);
    auto projectLoaded=QSharedPointer<bool>::create(false);
    auto projectPages=QSharedPointer<QJsonObject>::create();
    auto activeSensorWrite=QSharedPointer<int>::create(-1);
    auto activeParameterFinished=QSharedPointer<std::function<void(bool,const QString&)>>::create();
    auto *afrSave=new QPushButton(tr("Write to ECU"),this);afrSave->setObjectName("afrWriteToEcu");afrLayout->addWidget(afrSave, 0, Qt::AlignLeft);
    auto *vvtSave=new QPushButton(tr("Write to ECU"),this);vvtSave->setObjectName("vvtWriteToEcu");vvtLayout->addWidget(vvtSave, 0, Qt::AlignLeft);
    auto *camSecondSave=new QPushButton(tr("Write to ECU"),this);camSecondSave->setObjectName("vvtWriteToEcu2");camSecondLayout->addWidget(camSecondSave, 0, Qt::AlignLeft);
    auto *camTwoSave=new QPushButton(tr("Write to ECU"),this);camTwoSave->setObjectName("cam2WriteToEcu");camTwoLayout->addWidget(camTwoSave,0,Qt::AlignLeft);
    auto *camTwoSecondSave=new QPushButton(tr("Write to ECU"),this);camTwoSecondSave->setObjectName("cam2WriteToEcu2");camTwoSecondLayout->addWidget(camTwoSecondSave,0,Qt::AlignLeft);
    const auto mapEditorBytes = [=](int page, QString &error) -> QByteArray {
        auto *table=page==2?maps:page==3?ignitionMap:page==7?vvtMap:page==8?camSecondMap:page==10?camTwoMap:page==11?camTwoSecondMap:afrMap; auto *rpm=page==2?fuelRpmValues:page==3?ignitionRpmValues:page==7?vvtRpmValues:page==8?camSecondRpmValues:page==10?camTwoRpmValues:page==11?camTwoSecondRpmValues:afrRpmValues;
        tunuino::MapPageValues values;
        bool valid=true;
        for (int i=0;i<16;++i) {
            bool ok=false; const auto *point=rpm->item(0,i); values.rpm[i]=point?point->text().toDouble(&ok):0; valid &= ok;
            const auto *load=table->verticalHeaderItem(15-i); ok=false;
            values.load[i]=load?load->text().toDouble(&ok):0; valid &= ok;
        }
        for (int row=0;row<16;++row) for(int col=0;col<16;++col) {
            const auto *cell=table->item(15-row,col);bool ok=false;
            values.cells[size_t(row*16+col)]=cell?cell->text().toDouble(&ok):0;valid &= ok;
        }
        if (!valid) {
            error = tr("All map values must be numeric.");
            return {};
        }
        return tunuino::MapPageCodec::encode(page, values, error);
    };
    const auto refreshMapWriteColors = [=] {
        const int pages[] = {2, 3, 5, 7, 8, 10, 11};
        QPushButton *buttons[] = {fuelSave, ignitionSave, afrSave, vvtSave, camSecondSave, camTwoSave, camTwoSecondSave};
        for (int i = 0; i < 7; ++i) {
            const auto &base = (*mapBases)[i];
            QString error;
            const auto edited = base.bytes.isEmpty() ? QByteArray{} : mapEditorBytes(pages[i], error);
            tunuino::showPendingWrite(buttons[i], !edited.isEmpty() && edited != base.bytes);
        }
    };
    auto *writeColorTimer = new QTimer(this);
    writeColorTimer->setSingleShot(true);
    connect(writeColorTimer, &QTimer::timeout, this, refreshMapWriteColors);
    const auto scheduleWriteColors = [writeColorTimer] { writeColorTimer->start(0); };
    for (auto *table : {static_cast<QTableWidget*>(maps), static_cast<QTableWidget*>(ignitionMap),
                        static_cast<QTableWidget*>(afrMap), static_cast<QTableWidget*>(vvtMap),
                        static_cast<QTableWidget*>(camSecondMap), static_cast<QTableWidget*>(camTwoMap),static_cast<QTableWidget*>(camTwoSecondMap),camTwoRpmValues,camTwoSecondRpmValues, fuelRpmValues, ignitionRpmValues,
                        afrRpmValues, vvtRpmValues, camSecondRpmValues}) {
        connect(table, &QTableWidget::itemChanged, this, scheduleWriteColors);
        connect(table->model(), &QAbstractItemModel::headerDataChanged, this, scheduleWriteColors);
    }
    auto writeActionRef = QSharedPointer<QPointer<QAction>>::create();
    const auto updateWriteAvailability = [=]() {
        refreshMapWriteColors();
        const bool ready = ecuSelection->proteus() && *ecuOnline && *ecuClean && *identityVerified && session->isOpen() && !writer->busy() && !*writePending && !*readBusy && !*validationPending && !*toolBusy && !*toolReply;
        const auto &fuelBase=(*mapBases)[0]; const auto &ignitionBase=(*mapBases)[1];
        fuelSave->setEnabled(ready && !fuelBase.bytes.isEmpty() && fuelBase.identity==*ecuIdentity && fuelBase.generation!=0 && fuelBase.generation==*ecuGeneration);
        ignitionSave->setEnabled(ready && !ignitionBase.bytes.isEmpty() && ignitionBase.identity==*ecuIdentity && ignitionBase.generation!=0 && ignitionBase.generation==*ecuGeneration);
        const auto &afrBase=(*mapBases)[2];afrSave->setEnabled(ready&&tunuino::MapPageCodec::afrSupported(*ecuIdentity)&&afrBase.bytes.size()==576&&afrBase.identity==*ecuIdentity&&afrBase.generation==*ecuGeneration);
        const auto &vvtBase=(*mapBases)[3];vvtSave->setEnabled(ready&&tunuino::VvtCodec::tableSupported(*ecuIdentity)&&vvtBase.bytes.size()==576&&vvtBase.identity==*ecuIdentity&&vvtBase.generation==*ecuGeneration);
        const auto &secondBase=(*mapBases)[4];camSecondSave->setEnabled(ready&&tunuino::VvtCodec::advancedSupported(*ecuIdentity)&&secondBase.bytes.size()==576&&secondBase.identity==*ecuIdentity&&secondBase.generation==*ecuGeneration);
        for(int i=5;i<7;++i){const auto &base=(*mapBases)[i];(i==5?camTwoSave:camTwoSecondSave)->setEnabled(ready&&tunuino::Vvt2Codec::supported(*ecuIdentity)&&base.bytes.size()==576&&base.identity==*ecuIdentity&&base.generation==*ecuGeneration);}
        const bool sensorReady=ready&&sensorBase->header.size()==256&&sensorBase->aux.size()==256
            &&sensorBase->identity==*ecuIdentity&&sensorBase->generation==*ecuGeneration;
        // Read-only target queries do not invalidate the ADC sample stream.
        dbwSignals->available=ecuSelection->proteus()&&*ecuOnline&&*ecuClean&&*identityVerified&&session->isOpen()&&!writer->busy()&&!*writePending&&!*readBusy&&!*validationPending&&!*toolBusy&&sensorBase->header.size()==256&&sensorBase->aux.size()==256&&sensorBase->identity==*ecuIdentity&&sensorBase->generation==*ecuGeneration;
        if(!dbwSignals->available)dbwSignals->invalidate();
        for(auto *panel:*sensorPanels)panel->setAvailable(sensorReady);for(auto *panel:*inputPanels)panel->setAvailable(sensorReady);
        for(auto *panel:*parameterPanels)panel->setAvailable(sensorReady);
        if(sensorReady&&!triggerWizard->hasCurrentBase(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration))triggerWizard->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration);
        triggerWizard->setAvailable(sensorReady);
        if (*writeActionRef) {
            const auto *window=workspace->activeSubWindow(); auto *page=window==crankWindow?crankTabs->currentWidget():(window?window->widget():nullptr);
            const auto *sensorPage=dynamic_cast<const tunuino::SensorCalibrationWidget*>(page);
            (*writeActionRef)->setEnabled(((page==fuelPage || page==fuelSurface) && fuelSave->isEnabled())
                || ((page==ignitionPage || page==ignitionSurface) && ignitionSave->isEnabled())
                || ((page==afrPage || page==afrSurface) && afrSave->isEnabled())
                || ((page==vvtPage || page==vvtSurface) && vvtSave->isEnabled())
                || ((page==camSecondPage || page==camSecondSurface) && camSecondSave->isEnabled())
                || ((page==camTwoPage||page==camTwoSurface)&&camTwoSave->isEnabled())
                || ((page==camTwoSecondPage||page==camTwoSecondSurface)&&camTwoSecondSave->isEnabled())
                || (sensorReady&&((page&&page->findChild<QPushButton*>("engineProfileWrite"))||(sensorPage&&sensorPage->writeEnabled())||dynamic_cast<const tunuino::ParameterWidget*>(page)||(page==triggerWizard&&triggerWizard->reviewReady()))));
        }
    };
    auto connectionClock = QSharedPointer<QElapsedTimer>::create();
    connectionClock->start();
    auto *connectionBadge = new QPushButton(tr("OFFLINE"), this);
    connectionBadge->setFlat(true);
    connectionBadge->setAutoDefault(false);
    connectionBadge->setObjectName(QStringLiteral("EcuConnectionBadge"));

    connectionBadge->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);
    // Read-only view of the same samples and calibration results as Engine Status.
    auto *diagnostics = new QDialog(this);
    diagnostics->setObjectName("ProteusDiagnostics");
    diagnostics->setWindowTitle(tr("Proteus | Connection and sensors"));
    diagnostics->resize(520,540);
    auto *diagLayout = new QVBoxLayout(diagnostics);
    auto *diagTitle = new QLabel(diagnostics);
    diagTitle->setWordWrap(true);
    diagLayout->addWidget(diagTitle);
    auto *diagReport = new QPlainTextEdit(diagnostics);
    diagReport->setReadOnly(true);
    diagReport->setObjectName("ProteusReport");
    diagLayout->addWidget(diagReport);
    auto *diagButtons = new QHBoxLayout;
    auto *copyReport = new QPushButton(tr("Copy report"),diagnostics);
    auto *closeReport = new QPushButton(tr("Close"),diagnostics);
    diagButtons->addWidget(copyReport);
    diagButtons->addStretch();
    diagButtons->addWidget(closeReport);
    diagLayout->addLayout(diagButtons);
    connect(closeReport,&QPushButton::clicked,diagnostics,&QDialog::hide);
    connect(copyReport,&QPushButton::clicked,diagnostics,[=]{
        QApplication::clipboard()->setText(diagTitle->text()+"\n"+diagReport->toPlainText());
    });
    auto sampleAge = QSharedPointer<QElapsedTimer>::create();
    auto runtimeFlags=QSharedPointer<QStringList>::create();
    auto *diagTimer = new QTimer(diagnostics);
    diagTimer->setInterval(500);
    const auto refreshDiagTitle = [=]{
        const QString age = sampleAge->isValid()
            ? uiText(" | Last sample %1 s ago").arg(sampleAge->elapsed()/1000)
            : QString();
        diagTitle->setText(uiText(connectionStatus_->text())+age);
        connectionBadge->setToolTip(connectionStatus_->text()+"\n"+connectionStatus_->toolTip()
            +tr("\nClick for connection and sensor details"));
    };
    connect(diagTimer,&QTimer::timeout,diagnostics,refreshDiagTitle);
    diagTimer->start();
    const auto showDiagnostics = [=]{
        refreshDiagTitle();
        diagnostics->show();
        diagnostics->raise();
        diagnostics->activateWindow();
    };
    connectionBadge->setCursor(Qt::PointingHandCursor);
    connect(connectionBadge,&QPushButton::clicked,this,showDiagnostics);
    const auto setConnectionIndicator = [=](bool online) {
        *ecuOnline = online;
        connectionBadge->setText(online ? tr("ONLINE") : tr("OFFLINE"));
        connectionBadge->setStyleSheet(online
            ? QStringLiteral("color:white;background:#236238;border-radius:4px;padding:4px 22px;")
            : QStringLiteral("color:#202020;background:#939393;border-radius:4px;padding:4px 22px;"));
        if (!online) {
            sampleAge->invalidate();
            diagReport->setPlainText(uiText("No live sample. Select Proteus and connect the ECU over USB. Measurements are cleared when communication stops."));
            dbwSignals->available=false;dbwSignals->invalidate();
            for(auto *panel:*sensorPanels)panel->setAvailable(false);for(auto *panel:*inputPanels)panel->setAvailable(false);
            for(auto *panel:*parameterPanels)panel->setAvailable(false);triggerWizard->setAvailable(false);
            graphLog->setConnected(false);
            tuneDisplay->setConnected(false);gaugeDisplay->setConnected(false);textLog->disconnected();
            autotuneTool->disconnected();
            for (auto *value : *liveReadings) value->setText(tr("Unavailable"));
            maps->clearOperatingPoint();
            ignitionMap->clearOperatingPoint();
            afrMap->clearOperatingPoint();
        }
    };
    setConnectionIndicator(false);
    // The firmware runtime command is read-only: O + offset(U16 BE) + count(U16 BE).
    auto *liveTimer = new QTimer(this);
    liveTimer->setInterval(500);
    auto requestLive = [session, identityVerified, writer, writePending]() {
        if (!*identityVerified || !session->isOpen() || writer->busy() || *writePending) return;
        QByteArray command(5, char(0));
        command[0] = 'O';
        command[4] = char(100);
        (void)session->exchange(command, 1500);
    };
    connect(liveTimer, &QTimer::timeout, this, requestLive);
    struct MapTransfer {
        int page = 0;
        int offset = 0;
        QByteArray bytes;
    };
    auto transfer = QSharedPointer<MapTransfer>::create();
    auto autoSync = QSharedPointer<bool>::create(false);
    auto sendChunk = [session, transfer]() -> bool {
        const int total = (transfer->page == 1 || transfer->page == 4 || transfer->page == 6 || transfer->page == 9 || transfer->page == 12) ? 256 : 576;
        if (!transfer->page || transfer->offset >= total) return false;
        const int count = qMin(64, total - transfer->offset);
        QByteArray command(7, char(0));
        command[0] = 'r';
        command[1] = char(0);
        command[2] = char(transfer->page);
        command[3] = char((transfer->offset >> 8) & 0xff);
        command[4] = char(transfer->offset & 0xff);
        command[5] = char((count >> 8) & 0xff);
        command[6] = char(count & 0xff);
        return session->exchange(command, 3000);
    };
    auto abortTransfer = [=](const QString &message) {
        const int page = transfer->page;
        *readBusy = false;
        *autoSync = false;
        transfer->page = 0;
        transfer->offset = 0;
        transfer->bytes.clear();
        fuelRead->setEnabled(*ecuOnline && *identityVerified && session->isOpen());
        ignitionRead->setEnabled(*ecuOnline && *identityVerified && session->isOpen());
        if (tpsReadButton) tpsReadButton->setEnabled(*ecuOnline && *identityVerified && session->isOpen());
        // Transfer feedback is displayed in the status bar.
        statusBar()->showMessage(message, 10000);
        liveTimer->start();
        updateWriteAvailability();
    };
    auto startTransfer = [=](int page) {
        if (!*ecuOnline || !*identityVerified || !session->isOpen() || transfer->page || writer->busy() || *writePending) return;
        liveTimer->stop();
        transfer->page = page;
        *readBusy = true;
        updateWriteAvailability();
        transfer->offset = 0;
        transfer->bytes.clear();
        fuelSave->setEnabled(false); ignitionSave->setEnabled(false);
        if (*writeActionRef) (*writeActionRef)->setEnabled(false);
        fuelRead->setEnabled(false);
        ignitionRead->setEnabled(false);
        if (tpsReadButton) tpsReadButton->setEnabled(false);
        // Transfer progress is displayed in the status bar.
        statusBar()->showMessage(tr("Reading ECU page %1...").arg(page));
        if (!sendChunk()) abortTransfer(tr("Unable to request map page"));
    };
    if (tpsReadButton) connect(tpsReadButton, &QPushButton::clicked, this, [=]() { startTransfer(1); });
    connect(fuelRead, &QPushButton::clicked, this, [=]() { startTransfer(2); });
    connect(ignitionRead, &QPushButton::clicked, this, [=]() { startTransfer(3); });
    auto *fileMenu = new QMenu(tr("File"),this);
    fileMenu->setObjectName("projectFileMenu");
    auto *openProject = fileMenu->addAction(tr("Open Project..."));
    openProject->setShortcut(QKeySequence::Open);
    auto *saveProject = fileMenu->addAction(tr("Save Project as..."));
    saveProject->setShortcut(QKeySequence::Save);
    openProject->setObjectName("fileOpenMap");saveProject->setObjectName("fileSaveMap");
    mapProject->canUse=[=]{return !writer->busy()&&!*writePending&&!*readBusy&&!*validationPending&&!*toolBusy;};
    const auto drafts=QSharedPointer<QMap<QString,QPointer<QMdiSubWindow>>>::create();
    const auto storedControls=QSharedPointer<QJsonObject>::create();
    const auto syncPdm=QSharedPointer<std::function<void(QString,QString,QString,QString)>>::create();
    const auto syncDrive=QSharedPointer<std::function<void(QString)>>::create();
    const auto loadControls=[=](const QJsonObject &controls){
        *storedControls=controls;
        const auto pdm=controls.value("pdm").toObject();
        if(*syncPdm)(*syncPdm)(pdm.value("pdmInstalled").toString(),pdm.value("moduleKeypad").toString(),pdm.value("canKeypad1Type").toString(),pdm.value("canKeypad2Type").toString());
        if(*syncDrive)(*syncDrive)(controls.value("protocols").toObject().value("protoDrive").toString());
        for(auto window:*drafts)if(window){
            if(auto *editor=dynamic_cast<tunuino::TnDraft*>(window->widget()))editor->loadProject(controls);
        }
    };
    mapProject->capture=[=](QString &error){
        if(ecuSelection->selected().isEmpty()){error=tr("Select an ECU before saving or configuring a project.");return QJsonObject{};}
        if(ecuSelection->selected()=="UAefi") {
            auto doc=tunuino::MapProject::uaefiReference();
            uaefiOil->appendTo(doc); uaefiSwitches->appendTo(doc);
            if(!uaefiOutputs->state().isEmpty()) doc["projectOutputs"]=uaefiOutputs->state();
            return doc;
        }
        auto pages=*projectPages;if(pages.isEmpty())pages=tunuino::MapProject::defaultPages();
        const auto live=tools->snapshot?tools->snapshot():tunuino::ToolSnapshot{};
        if(!*projectLoaded&&live.valid()){const QStringList names{"header","fuel","ignition","aux"};for(int i=0;i<4;++i)pages[names[i]]=QString::fromLatin1(live.pages[i].toHex());if(!live.pages[4].isEmpty())pages["afr"]=QString::fromLatin1(live.pages[4].toHex());if(!live.pages[5].isEmpty())pages["controls"]=QString::fromLatin1(live.pages[5].toHex());if(!live.pages[6].isEmpty())pages["vvt"]=QString::fromLatin1(live.pages[6].toHex());if(!live.pages[7].isEmpty())pages["vvt2"]=QString::fromLatin1(live.pages[7].toHex());if(!live.pages[8].isEmpty())for(int i=8;i<11;++i)pages[QStringList{"cam2Controls","cam2Target1","cam2Target2"}[i-8]]=QString::fromLatin1(live.pages[i].toHex());}
        if(!*projectLoaded&&live.valid()&&!live.pages[11].isEmpty())pages["etb"]=QString::fromLatin1(live.pages[11].toHex());
        QJsonObject tables,parameters,sensors;
        const QList<QTableWidget*> grids{maps,ignitionMap,afrMap,vvtMap,camSecondMap,camTwoMap,camTwoSecondMap},rpms{fuelRpmValues,ignitionRpmValues,afrRpmValues,vvtRpmValues,camSecondRpmValues,camTwoRpmValues,camTwoSecondRpmValues};const QStringList names{"fuel","ignition","afr","vvt","vvt2","cam2Target1","cam2Target2"};
        for(int i=0;i<7;++i){const auto state=tunuino::MapProject::tableState(grids[i],rpms[i]);if(!tunuino::MapProject::tableState(grids[i],rpms[i],state,(i==1||i>=3)?-90:0,i==0?300:(i==1||i>=3)?90:25,false,error))return QJsonObject{};tables[names[i]]=state;}
        for(auto *panel:*parameterPanels)parameters[panel->block().key]=panel->editorState();
        for(auto *panel:*sensorPanels)sensors[tunuino::SensorCalibrationCodec::name(panel->kind())]=panel->editorState();
        const auto curve=camSensitivity->state();if(!camSensitivity->restore(curve,false,error))return QJsonObject{};
        QJsonObject doc{{"ecuSelection","Proteus"},{"projectOutputs",proteusOutputs->state()},{"dbw",dbwSignals->state()},{"curves",QJsonObject{{"cam1Sensitivity",curve}}},{"target",QJsonObject{{"family",1},{"mcu",1},{"hardwareRevision",7},{"schema",2}}},{"pages",pages},{"tables",tables},{"parameters",parameters},{"sensors",sensors},{"trigger",triggerWizard->editorState()},{"service",QJsonObject{{"comment",serviceTool->projectComment()}}}};
        proteusOil->appendTo(doc); proteusSwitches->appendTo(doc);
        auto controls=*storedControls;
        for(auto it=drafts->cbegin();it!=drafts->cend();++it){
            if(!it.value())continue;
            auto *editor=dynamic_cast<tunuino::TnDraft*>(it.value()->widget());
            if(!editor)continue;
            const auto part=editor->snapshot(error);
            if(part.isEmpty())return QJsonObject{};
            const auto values=part["values"].toObject();
            if(values.isEmpty())controls.remove(it.key());
            else controls.insert(it.key(),values);
        }
        if(!tunuino::TnDraft::validProject(controls,error))return QJsonObject{};
        if(!controls.isEmpty())doc.insert("controls",controls);
        return doc;
    };
    mapProject->apply=[=](const QJsonObject &document,QString &error){
        if(!mapProject->canUse()){error=tr("Finish the active ECU operation before opening a project.");return false;}
        auto *switches=document.value("ecuSelection")=="UAefi"?uaefiSwitches:proteusSwitches;
        if(!switches->valid(document.value("switchInputs"))){error=tr("Invalid switch input settings.");return false;}
        const auto oil=document.value("oilPressureProtection");
        if(!tunuino::OilPressureProtection::valid(oil)){error=tr("Invalid oil pressure protection settings.");return false;}
        if(document.value("ecuSelection")=="UAefi") {
            auto reference=document;reference.remove("switchInputs");reference.remove("oilPressureProtection");reference.remove("projectOutputs");
            if(!uaefiOutputs->valid(document.value("projectOutputs")) || reference!=tunuino::MapProject::uaefiReference()){error=tr("Invalid UAefi reference project. No configuration was changed.");return false;}
            if(!ecuSelection->select("UAefi",error)) return false;
            loadControls({});
            uaefiOil->restore(oil); uaefiSwitches->restore(document["switchInputs"].toObject());
            uaefiOutputs->restore(document["projectOutputs"].toObject());
            return true;
        }
        if((document.contains("ecuSelection")&&document["ecuSelection"]!="Proteus")||document["target"].toObject()!=QJsonObject{{"family",1},{"mcu",1},{"hardwareRevision",7},{"schema",2}}){error=tr("Project ECU is incompatible. No configuration was changed.");return false;}
        const auto dbwState=document.contains("dbw")?document["dbw"].toObject():tunuino::DbwSignals::defaults();if(!dbwSignals->restore(dbwState,false,error))return false;
        const auto curve=document.contains("curves")?document["curves"].toObject()["cam1Sensitivity"].toObject():tunuino::SensitivityCurve::defaultState();if(!camSensitivity->restore(curve,false,error))return false;
        auto tables=document["tables"].toObject();if(!tables.contains("vvt"))tables["vvt"]=tunuino::MapProject::vvtTableState(QByteArray::fromHex(document["pages"].toObject()["vvt"].toString().toLatin1()));if(!tables.contains("vvt2"))tables["vvt2"]=tunuino::MapProject::vvtTableState(QByteArray::fromHex(document["pages"].toObject()["vvt2"].toString().toLatin1()));auto parameters=tunuino::ParameterCatalog::migrateVvt(document["parameters"].toObject(),QByteArray::fromHex(document["pages"].toObject()["controls"].toString().toLatin1()));auto sensors=document["sensors"].toObject();
        for(const auto &key:{"cam2Target1","cam2Target2"})if(!tables.contains(key))tables[key]=tunuino::MapProject::vvtTableState(QByteArray::fromHex(document["pages"].toObject()[key].toString().toLatin1()));
        // Older v2 projects have six sensor editors. Add only the two new
        // pressure editors from their stored base; never discard legacy fields.
        const auto storedHeader=QByteArray::fromHex(document["pages"].toObject()["header"].toString().toLatin1());
        if(!tunuino::Cam2Codec::format(storedHeader)){error=tr("Invalid CAM 2 extension.");return false;}
        if(!tunuino::VssCodec::format(storedHeader)){error=tr("Invalid VSS extension.");return false;}
        if(!tunuino::SensorCalibrationCodec::camInputFormat(storedHeader)){error=tr("Invalid CAM input filter extension.");return false;}
        if(!tunuino::SensorCalibrationCodec::primaryInputFormat(storedHeader)){error=tr("Invalid primary input filter extension.");return false;}
        if(!tunuino::SensorCalibrationCodec::inputFilterFormat(storedHeader)){error=tr("Invalid analog input filter extension.");return false;}
        if(!tunuino::SensorCalibrationCodec::pressureFormat(storedHeader)){error=tr("Invalid project pressure extension.");return false;}
        for(auto kind:{tunuino::SensorKind::FuelPressure,tunuino::SensorKind::OilPressure}){const auto name=tunuino::SensorCalibrationCodec::name(kind);if(!sensors.contains(name)){const auto c=tunuino::SensorCalibrationCodec::decode(kind,storedHeader,QByteArray(256,0));sensors[name]=QJsonObject{{"input",c.channel},{"volts",QJsonArray{tunuino::SensorCalibrationCodec::voltage(c.raw[0],storedHeader),tunuino::SensorCalibrationCodec::voltage(c.raw[1],storedHeader)}},{"values",QJsonArray{c.values[0],c.values[1]}}};}}
        if (!parameters.contains("outputs.pwm")) {
            auto aux = QByteArray::fromHex(document["pages"].toObject()["aux"].toString().toLatin1());
            if (aux.size() != 256) { error = tr("Invalid auxiliary configuration page."); return false; }
            if (!aux[0]) aux = tunuino::SensorCalibrationCodec::tpsDefaults();
            QJsonObject values;
            for (const auto &block : tunuino::ParameterCatalog::blocks()) {
                if (block.key != "outputs.pwm") continue;
                for (const auto &field : block.fields)
                    values[field.key] = tunuino::ParameterCatalog::value(aux, field);
            }
            parameters["outputs.pwm"] = QJsonObject{{"values", values}};
        }
        if(!parameters.contains("inputs.pressure")){QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="inputs.pressure")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(storedHeader,field);parameters["inputs.pressure"]=QJsonObject{{"values",values}};}
        if(!parameters.contains("inputs.analog")){QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="inputs.analog")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(storedHeader,field);parameters["inputs.analog"]=QJsonObject{{"values",values}};}
        if(!parameters.contains("inputs.primary")){QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="inputs.primary")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(storedHeader,field);parameters["inputs.primary"]=QJsonObject{{"values",values}};}
        if(!parameters.contains("inputs.cam1")){QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="inputs.cam1")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(storedHeader,field);parameters["inputs.cam1"]=QJsonObject{{"values",values}};}
        if(!parameters.contains("inputs.cam2")){const auto header=tunuino::Cam2Codec::defaults(storedHeader);QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="inputs.cam2")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(header,field);parameters["inputs.cam2"]=QJsonObject{{"values",values}};}
        for(const auto &key:{QString("inputs.vss"),QString("speed.vehicle")})if(!parameters.contains(key)){const auto header=tunuino::VssCodec::defaults(storedHeader);QJsonObject values;for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key==key)for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(header,field);parameters[key]=QJsonObject{{"values",values}};}
        if(!parameters.contains("vtec.setup")){QJsonObject values;const auto storedControl=document["pages"].toObject().contains("controls")?QByteArray::fromHex(document["pages"].toObject()["controls"].toString().toLatin1()):QByteArray(256,0);if(!tunuino::VtecCodec::format(storedControl)){error=tr("Invalid VTEC configuration page.");return false;}const auto control=storedControl[0]?storedControl:tunuino::VtecCodec::defaults();for(const auto &block:tunuino::ParameterCatalog::blocks())if(block.key=="vtec.setup")for(const auto &field:block.fields)values[field.key]=tunuino::ParameterCatalog::value(control,field);parameters["vtec.setup"]=QJsonObject{{"values",values}};}
        if(parameters.size()!=parameterPanels->size()||sensors.size()!=sensorPanels->size()){error=tr("This map does not contain all supported parameters and sensors.");return false;}
        const QList<QTableWidget*> grids{maps,ignitionMap,afrMap,vvtMap,camSecondMap,camTwoMap,camTwoSecondMap},rpms{fuelRpmValues,ignitionRpmValues,afrRpmValues,vvtRpmValues,camSecondRpmValues,camTwoRpmValues,camTwoSecondRpmValues};const QStringList names{"fuel","ignition","afr","vvt","vvt2","cam2Target1","cam2Target2"};
        for(int i=0;i<7;++i)if(!tunuino::MapProject::tableState(grids[i],rpms[i],tables[names[i]].toObject(),(i==1||i>=3)?-90:0,i==0?300:(i==1||i>=3)?90:25,false,error))return false;
        for(auto *panel:*parameterPanels)if(!panel->restoreEditor(parameters[panel->block().key].toObject(),false,error))return false;
        for(auto *panel:*sensorPanels)if(!panel->restoreEditor(sensors[tunuino::SensorCalibrationCodec::name(panel->kind())].toObject(),false,error))return false;
        if(!triggerWizard->restoreEditor(document["trigger"].toObject(),false,error))return false;
        const QJsonValue comment=document["service"].toObject()["comment"];if(!comment.isString()||comment.toString().size()>128){error=tr("Invalid project comment.");return false;}
        // All content is validated before changing any editor. File data never
        // replaces the trusted live ECU snapshot used by the write transaction.
        if(!proteusOutputs->valid(document.value("projectOutputs"))){error=tr("Invalid Proteus output settings.");return false;}
        if(!tunuino::TnDraft::validProject(document.value("controls"),error))return false;
        if(!ecuSelection->select("Proteus",error))return false;
        loadControls(document.value("controls").toObject());
        proteusOil->restore(oil); proteusSwitches->restore(document["switchInputs"].toObject());
        proteusOutputs->restore(document["projectOutputs"].toObject());
        dbwSignals->restore(dbwState,true,error);dbwSetup->sync();dbwMonitor->sync();
        *projectPages=document["pages"].toObject();*projectLoaded=true;
        const auto live=tools->snapshot?tools->snapshot():tunuino::ToolSnapshot{};
        const auto header=live.valid()?live.pages[0]:QByteArray::fromHex((*projectPages)["header"].toString().toLatin1());
        const auto aux=live.valid()?live.pages[3]:QByteArray::fromHex((*projectPages)["aux"].toString().toLatin1());
        QByteArray identity=live.valid()?live.identity:QByteArray(32,0);if(!live.valid())identity[19]=char(255);const quint32 generation=live.valid()?live.generation:1;
        for(auto *panel:*parameterPanels){panel->keepProjectEdits(false);panel->load(header,aux,identity,generation,panel->block().page==12?(live.valid()&&!live.pages[11].isEmpty()?live.pages[11]:document["pages"].toObject().contains("etb")?QByteArray::fromHex(document["pages"].toObject()["etb"].toString().toLatin1()):QByteArray(256,0)):panel->block().page==9?(live.valid()&&!live.pages[8].isEmpty()?live.pages[8]:document["pages"].toObject().contains("cam2Controls")?QByteArray::fromHex(document["pages"].toObject()["cam2Controls"].toString().toLatin1()):QByteArray(256,0)):(live.valid()?live.pages[5]:document["pages"].toObject().contains("controls")?QByteArray::fromHex(document["pages"].toObject()["controls"].toString().toLatin1()):QByteArray(256,0)));panel->restoreEditor(parameters[panel->block().key].toObject(),true,error);panel->keepProjectEdits(true);if(!live.valid())panel->setAvailable(false);}
        for(auto *panel:*sensorPanels){panel->keepProjectEdits(false);panel->load(header,aux,identity,generation);panel->restoreEditor(sensors[tunuino::SensorCalibrationCodec::name(panel->kind())].toObject(),true,error);panel->keepProjectEdits(true);if(!live.valid())panel->setAvailable(false);}
        triggerWizard->keepProjectEdits(false);if(live.valid())triggerWizard->load(header,aux,identity,generation);else triggerWizard->loadOffline(header,aux);triggerWizard->restoreEditor(document["trigger"].toObject(),true,error);triggerWizard->keepProjectEdits(true);if(!live.valid())triggerWizard->setAvailable(false);
        for(int i=0;i<7;++i)tunuino::MapProject::tableState(grids[i],rpms[i],tables[names[i]].toObject(),(i==1||i>=3)?-90:0,i==0?300:(i==1||i>=3)?90:25,true,error);
        camSensitivity->restore(curve,true,error);serviceTool->setProjectComment(comment.toString());fuelSurface->update();ignitionSurface->update();afrSurface->update();
        statusBar()->showMessage(tr("Project opened locally. No ECU write was performed."),10000);return true;
    };
    for(const auto &wizard:*sensorWizards)wizard->prepare=[=](tunuino::SensorKind kind,const QJsonObject &curve,QString &error){
        if(!mapProject->canUse()){error=tr("Wait for the current ECU operation to finish.");return false;}
        for(auto *panel:*sensorPanels)if(panel->kind()==kind){auto state=panel->editorState();state["volts"]=curve["volts"];state["values"]=curve["values"];if(!panel->restoreEditor(state,false,error))return false;panel->restoreEditor(state,true,error);panel->keepProjectEdits(true);statusBar()->showMessage(tr("Sensor curve prepared locally. Input preserved; no ECU write."),10000);return true;}
        error=tr("This sensor has no native calibration editor.");return false;
    };
    dbwSetup->preparePrimaryTps=[=]{
        QString error;
        if(!mapProject->canUse()||!dbwSignals->fresh()||!dbwSignals->assignmentError().isEmpty()||!dbwSignals->calibrated(2)||!dbwSignals->calibrated(3)){QMessageBox::warning(this,tr("Primary TPS"),tr("Connect and synchronize the ECU, assign independent inputs and calibrate both TPS signals first."));return;}
        for(auto *panel:*sensorPanels)if(panel->kind()==tunuino::SensorKind::Tps){auto state=panel->editorState();const auto signal=dbwSignals->tracks[2];state["input"]=signal.channel;state["volts"]=QJsonArray{signal.rest,signal.full};
            if(!panel->restoreEditor(state,false,error)){QMessageBox::warning(this,tr("Primary TPS"),error);return;}
            panel->restoreEditor(state,true,error);panel->keepProjectEdits(true);if(*parameterNavigation)(*parameterNavigation)("sensor:TPS");statusBar()->showMessage(tr("Primary TPS prepared locally. Review and use Write to ECU. Redundant DBW control remains unavailable."),10000);return;}
    };
    mapProject->applyEdits=[=](const QJsonObject &desired,QString &error){
        if(!ecuSelection->proteus()){error=tr("Select Proteus before editing its configuration.");return false;}
        if(!mapProject->canUse()){error=tr("Wait for the active ECU operation to finish.");return false;}
        const auto current=mapProject->capture(error);if(current.isEmpty())return false;
        if(!tunuino::TnDraft::validProject(desired.value("controls"),error))return false;
        auto newFields=desired.keys(), oldFields=current.keys();
        newFields.removeAll("controls");oldFields.removeAll("controls");
        newFields.removeAll("switchInputs");oldFields.removeAll("switchInputs");
        if(!proteusSwitches->valid(desired.value("switchInputs"))){error=tr("Invalid switch input settings.");return false;}
        newFields.removeAll("oilPressureProtection");oldFields.removeAll("oilPressureProtection");
        if(!tunuino::OilPressureProtection::valid(desired.value("oilPressureProtection"))){error=tr("Invalid oil pressure protection settings.");return false;}
        if(newFields!=oldFields||desired["target"]!=current["target"]||desired["pages"]!=current["pages"]){error=tr("Comparator cannot replace the ECU target or stored base pages.");return false;}
        if(!proteusOutputs->valid(desired.value("projectOutputs"))){error=tr("Invalid Proteus output settings.");return false;}
        if(!dbwSignals->restore(desired["dbw"].toObject(),false,error))return false;
        const auto params=desired["parameters"].toObject(),sensors=desired["sensors"].toObject(),tables=desired["tables"].toObject();
        if(params.keys()!=current["parameters"].toObject().keys()||sensors.keys()!=current["sensors"].toObject().keys()||tables.keys()!=current["tables"].toObject().keys()){error=tr("Comparison requires compatible editor blocks.");return false;}
        for(auto *panel:*parameterPanels)if(params[panel->block().key]!=current["parameters"].toObject()[panel->block().key]&&!panel->restoreEditor(params[panel->block().key].toObject(),false,error))return false;
        for(auto *panel:*sensorPanels){auto key=tunuino::SensorCalibrationCodec::name(panel->kind());if(sensors[key]!=current["sensors"].toObject()[key]&&!panel->restoreEditor(sensors[key].toObject(),false,error))return false;}
        const QList<QTableWidget*> grids{maps,ignitionMap,afrMap,vvtMap,camSecondMap,camTwoMap,camTwoSecondMap},rpms{fuelRpmValues,ignitionRpmValues,afrRpmValues,vvtRpmValues,camSecondRpmValues,camTwoRpmValues,camTwoSecondRpmValues};const QStringList names{"fuel","ignition","afr","vvt","vvt2","cam2Target1","cam2Target2"};
        for(int i=0;i<7;++i)if(tables[names[i]]!=current["tables"].toObject()[names[i]]&&!tunuino::MapProject::tableState(grids[i],rpms[i],tables[names[i]].toObject(),(i==1||i>=3)?-90:0,i==0?300:(i==1||i>=3)?90:25,false,error))return false;
        if(desired["trigger"]!=current["trigger"]&&!triggerWizard->restoreEditor(desired["trigger"].toObject(),false,error))return false;
        const auto curve=desired["curves"].toObject()["cam1Sensitivity"].toObject();if(!camSensitivity->restore(curve,false,error))return false;
        if(!desired["service"].toObject()["comment"].isString()||desired["service"].toObject()["comment"].toString().size()>128){error=tr("Invalid project comment.");return false;}
        // Validate the complete selection first; mutate only the changed editors.
        if(desired.contains("controls") && desired.value("controls")!=current.value("controls"))
            loadControls(desired.value("controls").toObject());
        proteusSwitches->restore(desired["switchInputs"].toObject());
        proteusOil->restore(desired.value("oilPressureProtection"));
        if(desired["projectOutputs"]!=current["projectOutputs"]) proteusOutputs->restore(desired["projectOutputs"].toObject());
        if(desired["dbw"]!=current["dbw"]){dbwSignals->restore(desired["dbw"].toObject(),true,error);dbwSetup->sync();dbwMonitor->sync();}
        for(auto *panel:*parameterPanels)if(params[panel->block().key]!=current["parameters"].toObject()[panel->block().key]){panel->restoreEditor(params[panel->block().key].toObject(),true,error);panel->keepProjectEdits(true);}
        for(auto *panel:*sensorPanels){auto key=tunuino::SensorCalibrationCodec::name(panel->kind());if(sensors[key]!=current["sensors"].toObject()[key]){panel->restoreEditor(sensors[key].toObject(),true,error);panel->keepProjectEdits(true);}}
        for(int i=0;i<7;++i)if(tables[names[i]]!=current["tables"].toObject()[names[i]])tunuino::MapProject::tableState(grids[i],rpms[i],tables[names[i]].toObject(),(i==1||i>=3)?-90:0,i==0?300:(i==1||i>=3)?90:25,true,error);
        if(desired["trigger"]!=current["trigger"]){triggerWizard->restoreEditor(desired["trigger"].toObject(),true,error);triggerWizard->keepProjectEdits(true);}
        if(desired["curves"]!=current["curves"])camSensitivity->restore(curve,true,error);
        if(desired["service"]!=current["service"])serviceTool->setProjectComment(desired["service"].toObject()["comment"].toString());
        statusBar()->showMessage(tr("Selected differences applied locally. No ECU write."),10000);return true;
    };
    auto *comparator=new tunuino::ProjectComparator(mapProject);auto *compareWindow=toolWindow(comparator,tr("Project Comparator"));
    auto *compareAction=fileMenu->addAction(tr("Project Comparator..."));compareAction->setObjectName("fileCompareProject");connect(compareAction,&QAction::triggered,this,[=]{showTool(compareWindow);});
    serviceTool->saveMap=[mapProject]{mapProject->saveAs();};
    connect(openProject,&QAction::triggered,mapProject,&tunuino::MapProject::openDialog);
    connect(saveProject,&QAction::triggered,mapProject,&tunuino::MapProject::saveAs);
    fileMenu->addSeparator();
    auto *fullScreen = fileMenu->addAction(tr("Full screen"));
    fullScreen->setShortcut(QKeySequence(QStringLiteral("Ctrl+F")));
    fullScreen->setCheckable(true);
    connect(fullScreen, &QAction::toggled, this, [this](bool enabled) {
        if (enabled) showFullScreen(); else showNormal();
    });
    fileMenu->addSeparator();
    auto *exitAction = fileMenu->addAction(tr("Exit"), this, &QWidget::close);
    exitAction->setShortcut(QKeySequence(QStringLiteral("Alt+X")));
    auto *editMenu=new QMenu(tr("Edit"),this);editMenu->setObjectName("EditMenu");
    auto *editUndo=editMenu->addAction(tr("Undo"));editUndo->setObjectName("editUndo");editUndo->setIcon(QIcon::fromTheme("edit-undo",style()->standardIcon(QStyle::SP_ArrowBack)));editUndo->setShortcut(QKeySequence("Ctrl+Z"));
    if(startupProgress)startupProgress(69,"project tools");
    auto *editRedo=editMenu->addAction(tr("Redo"));editRedo->setObjectName("editRedo");editRedo->setIcon(QIcon::fromTheme("edit-redo",style()->standardIcon(QStyle::SP_ArrowForward)));editRedo->setShortcut(QKeySequence("Ctrl+Y"));
    auto *editHistory=editMenu->addAction(tr("Show undo list.."));editHistory->setObjectName("editHistory");editMenu->addSeparator();
    const auto tableCommand=[=](const QString &name){auto *window=workspace->activeSubWindow();return window?window->widget()->findChild<QAction*>(name):nullptr;};
    connect(editUndo,&QAction::triggered,this,[=]{if(auto *action=tableCommand("tableUndo"))action->trigger();});
    connect(editRedo,&QAction::triggered,this,[=]{if(auto *action=tableCommand("tableRedo"))action->trigger();});
    connect(editHistory,&QAction::triggered,this,[=]{if(auto *action=tableCommand("tableHistory"))action->trigger();});
    const auto updateEditMenu=[=]{auto *undo=tableCommand("tableUndo");auto *redo=tableCommand("tableRedo");auto *history=tableCommand("tableHistory");editUndo->setEnabled(undo&&undo->parent()->property("undoCount").toInt()>0);editRedo->setEnabled(redo&&redo->parent()->property("redoCount").toInt()>0);editHistory->setEnabled(history);};
    connect(editMenu,&QMenu::aboutToShow,this,updateEditMenu);connect(workspace,&QMdiArea::subWindowActivated,this,[=](QMdiSubWindow*){updateEditMenu();});
    auto *editTimer=new QTimer(this);editTimer->setInterval(150);connect(editTimer,&QTimer::timeout,this,updateEditMenu);editTimer->start();
    auto *desktopsMenu=new QMenu(tr("Desktops"),this);desktopsMenu->setObjectName("DesktopsMenu");
    auto *windowMenu=new QMenu(tr("Window"),this);windowMenu->setObjectName("WindowMenu");
    auto *toolsMenu = new QMenu(tr("Tools"),this);
    auto *tuneDisplayAction=toolsMenu->addAction(tr("Tune Display"),this,openTuneDisplay);
    tuneDisplayAction->setShortcut(QKeySequence(QStringLiteral("F7")));
    auto *graphLogAction = toolsMenu->addAction(tr("Graph Log"));
    graphLogAction->setShortcut(QKeySequence(QStringLiteral("F6")));
    connect(graphLogAction, &QAction::triggered, this, [openSettingsPage]() { openSettingsPage(4); });
    tools->populate(toolsMenu,graphLogAction,tuneDisplayAction);
    toolsMenu->addAction(tr("Connection and sensors..."),this,showDiagnostics);

    tools->snapshot=[=]{
        tunuino::ToolSnapshot result;
        if(!*ecuOnline||!*ecuClean||!*identityVerified||!session->isOpen()||*readBusy||*validationPending||writer->busy()||*writePending)return result;
        if(sensorBase->identity!=*ecuIdentity||sensorBase->generation!=*ecuGeneration)return result;
        for(int i=0;i<(tunuino::Vvt2Codec::supported(*ecuIdentity)?7:tunuino::VvtCodec::advancedSupported(*ecuIdentity)?5:tunuino::VvtCodec::tableSupported(*ecuIdentity)?4:tunuino::MapPageCodec::afrSupported(*ecuIdentity)?3:2);++i){const auto &base=(*mapBases)[i];if(base.identity!=*ecuIdentity||base.generation!=*ecuGeneration)return result;}
        result.identity=*ecuIdentity;result.generation=*ecuGeneration;result.pages={sensorBase->header,(*mapBases)[0].bytes,(*mapBases)[1].bytes,sensorBase->aux,tunuino::MapPageCodec::afrSupported(*ecuIdentity)?(*mapBases)[2].bytes:QByteArray{},tunuino::VtecCodec::supported(*ecuIdentity)?sensorBase->controls:QByteArray{},tunuino::VvtCodec::tableSupported(*ecuIdentity)?(*mapBases)[3].bytes:QByteArray{},tunuino::VvtCodec::advancedSupported(*ecuIdentity)?(*mapBases)[4].bytes:QByteArray{},tunuino::Vvt2Codec::supported(*ecuIdentity)?sensorBase->controls2:QByteArray{},tunuino::Vvt2Codec::supported(*ecuIdentity)?(*mapBases)[5].bytes:QByteArray{},tunuino::Vvt2Codec::supported(*ecuIdentity)?(*mapBases)[6].bytes:QByteArray{},tunuino::EtbCodec::supported(*ecuIdentity)?sensorBase->etb:QByteArray{}};return result;
    };
    const auto changeToolBusy=[=](bool busy){*toolBusy=busy;setProperty("ecuToolBusy",busy);updateWriteAvailability();};
    serviceTool->busyChanged=changeToolBusy;
    scopeTool->busyChanged=changeToolBusy;outputTestTool->busyChanged=changeToolBusy;autotuneTool->busyChanged=changeToolBusy;
    const auto triggerSnapshot=[=]{
        tunuino::ToolSnapshot result;
        if(!*ecuOnline||!*ecuClean||!*identityVerified||!session->isOpen()||*readBusy||*validationPending||writer->busy()||*writePending)return result;
        if(sensorBase->identity!=*ecuIdentity||sensorBase->generation!=*ecuGeneration)return result;
        result.identity=*ecuIdentity;result.generation=*ecuGeneration;result.pages[0]=sensorBase->header;result.pages[3]=sensorBase->aux;return result;
    };
    scopeTool->ready=[=]{return *ecuOnline&&*identityVerified&&session->isOpen()&&!writer->busy()&&!*writePending&&!*readBusy&&!*validationPending&&(!*toolBusy||scopeTool->busy());};
    serviceTool->snapshot=tools->snapshot;serviceTool->canStart=[=]{return !*toolBusy&&!*toolReply;};
    scopeTool->snapshot=triggerSnapshot;
    outputTestTool->snapshot=tools->snapshot;autotuneTool->snapshot=tools->snapshot;
    outputTestTool->canStart=[=]{return !*toolBusy&&!*toolReply;};autotuneTool->canStart=outputTestTool->canStart;
    const auto toolExchange=[=](const QByteArray &request,std::function<void(const QByteArray&)> reply){
        if(!*ecuOnline||!*identityVerified||!session->isOpen()||session->isBusy()||*toolReply||writer->busy()||*writePending||*readBusy||*validationPending)return false;
        *toolReply=std::move(reply);*toolRuntime=!request.isEmpty()&&request[0]=='O';const auto lease=++*toolLease;
        const int timeout=request.startsWith("TUNUINO:N")&&request.size()>9&&quint8(request[9])>=2?15000:1500;
        if(!session->exchange(request,timeout)){*toolReply={};return false;}
        QTimer::singleShot(timeout+300,this,[=]{if(*toolReply&&*toolLease==lease){auto callback=std::move(*toolReply);*toolReply={};callback({});}});return true;
    };
    for(auto *tune:{etbTune1,etbTune2}){
        tune->configurationPending=[=]{for(auto *panel:*parameterPanels)if(panel->block().page==12&&panel->findChild<QPushButton*>("parameterSave")->property("ecuWritePending").toBool())return true;for(auto *panel:*sensorPanels)if(panel->kind()==tunuino::SensorKind::Tps&&panel->findChild<QPushButton*>("sensorSave")->property("ecuWritePending").toBool())return true;return false;};
        tune->exchange=toolExchange;tune->snapshot=tools->snapshot;tune->busyChanged=changeToolBusy;tune->ready=[=]{return !*toolReply&&(!*toolBusy||tune->busy());};
        const QString key=tune==etbTune1?"etb.1.pid":"etb.2.pid";
        for(auto *panel:*parameterPanels)if(panel->block().key==key){
            tune->applyCandidate=[panel](double kp,double ki,double kd,QString &error){auto state=panel->editorState();auto values=state["values"].toObject();values["kp"]=kp;values["ki"]=ki;values["kd"]=kd;state["values"]=values;const bool okay=panel->restoreEditor(state,true,error);if(okay)panel->keepProjectEdits(true);return okay;};
            tune->writePid=[panel]{panel->save();};tune->pidWriteEnabled=[panel]{return panel->findChild<QPushButton*>("parameterSave")->isEnabled();};tune->pidPending=[panel]{return panel->findChild<QPushButton*>("parameterSave")->property("ecuWritePending").toBool();};
        }
    }
    for(auto *panel:*parameterPanels)if(panel->block().page==12&&(panel->block().key=="etb.pedal"||panel->block().key.endsWith(".sensors"))){
        panel->captureEtbCalibration=[=](bool full){
            const auto base=tools->snapshot();if(!base.valid()||!tunuino::EtbCodec::supported(base.identity)||*toolBusy){statusBar()->showMessage(tr("Connect a supporting ECU and stop other ECU tools before capturing ETB signals."),10000);return;}
            const auto editor=panel->editorState();for(const auto &field:panel->block().fields)if(field.key.startsWith("input")&&editor["values"].toObject()[field.key].toInt()!=quint8(base.pages[11][field.offset])){statusBar()->showMessage(tr("Write the central input assignment before capturing its voltage."),15000);return;}
            const bool pedal=panel->block().key=="etb.pedal";const int channel=panel->block().key=="etb.2.sensors"?1:0;QElapsedTimer requested;requested.start();
            toolExchange(QByteArray("TUNUINO:X",9)+char(12)+char(channel),[=](const QByteArray &reply){
                const auto current=tools->snapshot();if(current.identity!=base.identity||current.generation!=base.generation||panel->editorState()!=editor||requested.elapsed()>1000||!tunuino::EtbCodec::reply(reply,channel,base.generation)||!reply[49]||!reply[50]){statusBar()->showMessage(tr("Capture requires current raw ADC data, stopped engine and all outputs disarmed."),15000);return;}
                const int offset=pedal?24:20;auto state=editor;auto values=state["values"].toObject();for(int i=0;i<2;++i){const int voltage=tunuino::SensorCalibrationCodec::u16(reply,offset+2*i);if(voltage<125||voltage>4750){statusBar()->showMessage(tr("Signal is too close to ground or supply. Calibration preserved."),15000);return;}const int index=pedal?i:2+2*channel+i;values[QString(full?"full%1":"rest%1").arg(index)]=voltage/1000.;}state["values"]=values;QString error;if(panel->restoreEditor(state,true,error))panel->keepProjectEdits(true);else statusBar()->showMessage(error,15000);
            });
        };
    }
    cam1PulseMonitor->exchange=toolExchange;cam1PulseMonitor->snapshot=triggerSnapshot;cam1PulseMonitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    for(auto *panel:{cam1Signal,cam2Signal}){panel->exchange=toolExchange;panel->snapshot=triggerSnapshot;panel->ready=[=]{return !*toolBusy&&!*toolReply;};}
    secondVvtMonitor->exchange=toolExchange;secondVvtMonitor->snapshot=tools->snapshot;secondVvtMonitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    cam2Monitor->exchange=toolExchange;cam2Monitor->snapshot=tools->snapshot;cam2Monitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    vvtMonitor->exchange=toolExchange;vvtMonitor->snapshot=tools->snapshot;vvtMonitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    for(auto *panel:*parameterPanels)if(panel->block().key=="vvt.parameters"||panel->block().key=="vvt.cam2.parameters")panel->captureCamReference=[=]{
        const bool second=panel->block().page==9;
        const auto base=tools->snapshot();if(!base.valid()||!(second?tunuino::Vvt2Codec::supported(base.identity):tunuino::VvtCodec::supported(base.identity))||base.pages[second?8:5][65]){statusBar()->showMessage(tr("Read a supporting ECU and disable VVT in the stored ECU configuration before copying a base edge."),15000);return;}
        const auto editor=panel->editorState();QElapsedTimer requested;requested.start();
        if(!toolExchange(second?"TUNUINO:G":"TUNUINO:H",[=](const QByteArray &reply){
            const auto current=tools->snapshot();
            if(current.identity!=base.identity||current.generation!=base.generation||current.pages!=base.pages||panel->editorState()!=editor||reply.size()!=32||reply[0]!=0||reply[1]!=1||(quint8(reply[2])&7)!=7||reply[3]||reply[31]||tunuino::ServiceDataCodec::u32(reply,24)!=base.generation||tunuino::SensorCalibrationCodec::u16(reply,28)!=quint8(base.pages[0][3])||quint8(reply[30])!=quint8(base.pages[0][4])){statusBar()->showMessage(tr("No current synchronized cam edge, or the ECU/editor changed. Reference preserved."),15000);return;}
            const auto edge=tunuino::ServiceDataCodec::u64(reply,8),sample=tunuino::ServiceDataCodec::u64(reply,16);const auto raw=tunuino::ServiceDataCodec::u32(reply,4);
            const double maxAge=editor["values"].toObject()["feedbackAge"].toDouble();
            if(raw>=72000||sample<edge||sample-edge+quint64(requested.elapsed())*1000u>quint64(maxAge*1000)){statusBar()->showMessage(tr("Cam feedback is too old. Reference preserved."),15000);return;}
            auto state=editor;auto values=state["values"].toObject();values["reference"]=raw/100.0;state["values"]=values;QString error;
            if(!panel->restoreEditor(state,true,error)){statusBar()->showMessage(error,15000);return;}panel->keepProjectEdits(true);
            statusBar()->showMessage(tr("Measured cam edge copied locally. Verify the unpowered mechanical position and travel before writing. No output command was sent."),15000);
        }))statusBar()->showMessage(tr("ECU communication busy. Reference preserved."),10000);
    };
    vtecMonitor->exchange=toolExchange;vtecMonitor->snapshot=tools->snapshot;vtecMonitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    vssMonitor->exchange=toolExchange;vssMonitor->snapshot=tools->snapshot;vssMonitor->ready=[=]{return !*toolBusy&&!*toolReply;};
    serviceTool->exchange=toolExchange;
    scopeTool->exchange=toolExchange;outputTestTool->exchange=toolExchange;
    autotuneTool->previewPage=[=]{tunuino::MapPageValues values;bool valid=true;for(int i=0;i<16;++i){bool ok=false;values.rpm[i]=fuelRpmValues->item(0,i)->text().toDouble(&ok);valid&=ok;values.load[i]=maps->verticalHeaderItem(15-i)->text().toDouble(&ok);valid&=ok;}for(int r=0;r<16;++r)for(int c=0;c<16;++c){bool ok=false;values.cells[r*16+c]=maps->item(15-r,c)->text().toDouble(&ok);valid&=ok;}QString error;return valid?tunuino::MapPageCodec::encode(2,values,error):QByteArray{};};
    autotuneTool->selectionChanged=[=](const QVector<int> &cells){maps->clearSelection();for(int cell:cells)maps->item(15-cell/16,cell%16)->setSelected(true);};
    autotuneTool->applyToEditor=[=](const tunuino::ToolSnapshot &base,const QByteArray &expected,const QByteArray &desired){
        const auto current=tools->snapshot();if(current.identity!=base.identity||current.generation!=base.generation||current.pages!=base.pages||!tunuino::MapPageCodec::valid(2,desired))return false;
        tunuino::MapPageValues values;bool valid=true;
        for(int i=0;i<16;++i){bool ok=false;values.rpm[i]=fuelRpmValues->item(0,i)->text().toDouble(&ok);valid&=ok;values.load[i]=maps->verticalHeaderItem(15-i)->text().toDouble(&ok);valid&=ok;}
        for(int r=0;r<16;++r)for(int c=0;c<16;++c){bool ok=false;values.cells[r*16+c]=maps->item(15-r,c)->text().toDouble(&ok);valid&=ok;}
        QString error;if(!valid||tunuino::MapPageCodec::encode(2,values,error)!=expected)return false;
        for(int r=0;r<16;++r)for(int c=0;c<16;++c)maps->item(15-r,c)->setText(QString::number(tunuino::SensorCalibrationCodec::u16(desired,64+2*(r*16+c))/100.0,'f',2));return true;
    };
    auto *validationAction = new QAction(tr("Check ECU configuration (read-only)"),this);
    validationAction->setEnabled(false);
    connect(validationAction, &QAction::triggered, this, [=]() {
        if (!*ecuOnline || !*identityVerified || !session->isOpen() || transfer->page || *validationPending || writer->busy() || *writePending || *toolBusy || *toolReply) return;
        liveTimer->stop();
        *validationPending = true;
        updateWriteAvailability();
        if (!session->exchange(QByteArray("TUNUINO:V"), 3000)) {
            *validationPending = false;
            liveTimer->start(); updateWriteAvailability();
        }
    });
    writer->send = [session](const QByteArray &request,int timeout) { return session->exchange(request,timeout); };
    writer->savePrevious = [](const QByteArray &identity,quint32 generation,const tunuino::MapWriteTransaction::Pages &pages) {
        const QString directory=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+QStringLiteral("/ecu-history");
        if (!QDir().mkpath(directory)) return false;
        QJsonArray data; QByteArray all;
        for (const auto &page:pages) { if(page.isEmpty())continue; data.append(QString::fromLatin1(page.toHex())); all+=page; }
        const QJsonObject object{{QStringLiteral("format"),QStringLiteral("tunuino-ecu-snapshot-v1")},
            {QStringLiteral("identity"),QString::fromLatin1(identity.toHex())},
            {QStringLiteral("generation"),double(generation)},{QStringLiteral("pages"),data},
            {QStringLiteral("sha256"),QString::fromLatin1(QCryptographicHash::hash(all,QCryptographicHash::Sha256).toHex())}};
        const QString name=QString::fromLatin1(identity.mid(20,12).toHex())+QStringLiteral("-")
            +QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"))+QStringLiteral("-")
            +QUuid::createUuid().toString(QUuid::WithoutBraces)+QStringLiteral(".json");
        QSaveFile file(directory+QStringLiteral("/")+name);
        const QByteArray bytes=QJsonDocument(object).toJson(QJsonDocument::Compact);
        return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
    };
    const auto freezeMapEditing = [=](bool frozen) {
        openProject->setEnabled(!frozen);saveProject->setEnabled(!frozen);
        fuelPage->setEnabled(!frozen); ignitionPage->setEnabled(!frozen);afrPage->setEnabled(!frozen);vvtPage->setEnabled(!frozen);camSecondPage->setEnabled(!frozen);camTwoPage->setEnabled(!frozen);camTwoSecondPage->setEnabled(!frozen);
        for(auto *panel:*sensorPanels)panel->setEnabled(!frozen);for(auto *panel:*parameterPanels)panel->setEnabled(!frozen);triggerWizard->setEnabled(!frozen);
        for (auto *action : {fuelFileActions.first,fuelFileActions.second,ignitionFileActions.first,ignitionFileActions.second,afrFileActions.first,afrFileActions.second})
            action->setEnabled(!frozen);
    };
    writer->completed = [=](bool success,bool uncertain,const QString &message) {
        *writePending=false; setProperty("mapWriteBusy",false); freezeMapEditing(false);
        (*mapBases)[0]={}; (*mapBases)[1]={};(*mapBases)[2]={};(*mapBases)[3]={};(*mapBases)[4]={};(*mapBases)[5]={};(*mapBases)[6]={}; *sensorBase={};
        if(*activeParameterFinished){auto done=std::move(*activeParameterFinished);*activeParameterFinished={};done(success,message);}
        if(success&&*activeSensorWrite>=0)for(auto *panel:*sensorPanels)if(int(panel->kind())==*activeSensorWrite)panel->saved();
        statusBar()->showMessage(message,30000);
        if (success) {
            *ecuGeneration=writer->generation(); *ecuClean=true;
            validationAction->setEnabled(*ecuOnline);
            if (*ecuOnline && *identityVerified && session->isOpen()) {
                *autoSync=true;
                QTimer::singleShot(0,this,[=] { startTransfer(1); });
            }
        } else {
            // A failed or uncertain operation is never repeated. Reconnect only
            // performs the normal read path; the next write needs an explicit action.
            if (!writer->writeRequested() && writer->identityMatched() && session->isOpen() && *identityVerified) {
                *autoSync=true;liveTimer->start();requestLive();
                validationAction->setEnabled(*ecuOnline);
            } else session->close();
            QTimer::singleShot(0,this,[this,uncertain,message] {
                QMessageBox::warning(this,uncertain?tr("ECU save requires verification"):tr("ECU map write stopped"),message);
            });
        }
        updateWriteAvailability();
    };
    struct PendingMapWrite { int page=0,sensor=-1; QByteArray desired,base,identity,mask; quint32 generation=0; };
    auto pendingWrite = QSharedPointer<PendingMapWrite>::create();
    auto *writeLaunch = new QTimer(this); writeLaunch->setInterval(25);
    auto writeWait = QSharedPointer<QElapsedTimer>::create();
    connect(writeLaunch,&QTimer::timeout,this,[=] {
        if (!*writePending) { writeLaunch->stop();if(!writer->busy()&&*activeParameterFinished){auto done=std::move(*activeParameterFinished);*activeParameterFinished={};done(false,tr("Write request cancelled before starting."));}return; }
        if (!*ecuOnline || !*identityVerified || !session->isOpen() || writeWait->elapsed()>3000) {
            writeLaunch->stop(); *writePending=false; setProperty("mapWriteBusy",false); freezeMapEditing(false);
            if (*identityVerified && session->isOpen())liveTimer->start();
            validationAction->setEnabled(*ecuOnline);
            fuelRead->setEnabled(*ecuOnline);ignitionRead->setEnabled(*ecuOnline);if(tpsReadButton)tpsReadButton->setEnabled(*ecuOnline);
            updateWriteAvailability();
            if(*activeParameterFinished){auto done=std::move(*activeParameterFinished);*activeParameterFinished={};done(false,tr("ECU unavailable or communication busy. No write started."));}
            statusBar()->showMessage(tr("Map write cancelled: ECU unavailable or communication busy."),10000);return;
        }
        if (session->isBusy()) return;
        writeLaunch->stop(); *writePending=false;
        const bool started=pendingWrite->sensor==-2?writer->startParameters(pendingWrite->page,pendingWrite->desired,pendingWrite->base,pendingWrite->identity,pendingWrite->generation,pendingWrite->mask):pendingWrite->sensor>=0?writer->startSensor(tunuino::SensorKind(pendingWrite->sensor),pendingWrite->desired,pendingWrite->base,pendingWrite->identity,pendingWrite->generation):
            writer->start(pendingWrite->page,pendingWrite->desired,pendingWrite->base,pendingWrite->identity,pendingWrite->generation);
        if (!started) {
            setProperty("mapWriteBusy",false); freezeMapEditing(false); liveTimer->start();
            validationAction->setEnabled(*ecuOnline);
            fuelRead->setEnabled(*ecuOnline);ignitionRead->setEnabled(*ecuOnline);if(tpsReadButton)tpsReadButton->setEnabled(*ecuOnline);
            updateWriteAvailability();
            if(*activeParameterFinished){auto done=std::move(*activeParameterFinished);*activeParameterFinished={};done(false,tr("Write could not start. Re-read the ECU configuration."));}
            QMessageBox::warning(this,tr("ECU map write"),tr("Map write could not start. Re-read the ECU and check map values."));
        }
    });
    const auto queueMapWrite = [=](int page) {
        if (!*ecuOnline || !*identityVerified || !session->isOpen() || transfer->page || *validationPending || writer->busy() || *writePending || *toolBusy || *toolReply) return;
        const auto base=(*mapBases)[size_t(page==11?6:page==10?5:page==8?4:page==7?3:page==5?2:page-2)];
        if (base.bytes.isEmpty() || base.identity!=*ecuIdentity) return;
        QString error;
        const auto desired = mapEditorBytes(page, error);
        if (desired.isEmpty()) {
            QMessageBox::warning(this, tr("Invalid ECU map"), error);
            return;
        }
        const QString name=page==2?tr("Fuel Table"):page==3?tr("Ignition Table"):page==7?tr("CAM1 angle 1"):page==8?tr("CAM1 angle 2"):page==10?tr("CAM2 angle 1"):page==11?tr("CAM2 angle 2"):tr("AFR Target (14.7 reference)");
        if (QMessageBox::question(this,tr("Write to ECU"),tr("Save %1 to the connected ECU? The engine must be stopped and outputs disarmed. Other settings will be preserved.").arg(name),QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes) return;
        if (!*ecuOnline || !*identityVerified || !session->isOpen() || transfer->page
            || *ecuIdentity!=base.identity || *ecuGeneration!=base.generation) {
            statusBar()->showMessage(tr("ECU changed while confirming. Wait for a fresh read before writing."),15000);return;
        }
        pendingWrite->sensor=-1;*activeSensorWrite=-1;*activeParameterFinished={};
        pendingWrite->page=page;pendingWrite->desired=desired;pendingWrite->base=base.bytes;
        pendingWrite->identity=base.identity;pendingWrite->generation=base.generation;
        *writePending=true;setProperty("mapWriteBusy",true);writeWait->start();liveTimer->stop();validationAction->setEnabled(false);
        fuelRead->setEnabled(false);ignitionRead->setEnabled(false);if(tpsReadButton)tpsReadButton->setEnabled(false);
        freezeMapEditing(true);updateWriteAvailability();writeLaunch->start();
        statusBar()->showMessage(tr("Checking ECU and preparing %1 write...").arg(name));
    };
    for(auto *panel:*sensorPanels)panel->writeRequested=[=](tunuino::SensorKind kind,const QByteArray &desired){
        if(!*ecuOnline||!*ecuClean||!*identityVerified||!session->isOpen()||transfer->page||*validationPending||writer->busy()||*writePending||*toolBusy||*toolReply)return;
        const auto base=*sensorBase;
        if(base.header.size()!=256||base.aux.size()!=256||base.identity!=*ecuIdentity||base.generation!=*ecuGeneration)return;
        const QString name=tunuino::SensorCalibrationCodec::name(kind);
        if(QMessageBox::question(this,tr("Write sensor to ECU"),tr("Save %1 calibration to the ECU? Engine must be stopped and outputs disarmed. Other calibrations and maps will be preserved.").arg(name),QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
        if(!*ecuOnline||!*identityVerified||!session->isOpen()||transfer->page||*ecuIdentity!=base.identity||*ecuGeneration!=base.generation)return;
        pendingWrite->sensor=int(kind);*activeSensorWrite=int(kind);*activeParameterFinished={};pendingWrite->page=tunuino::SensorCalibrationCodec::page(kind);
        pendingWrite->desired=desired;pendingWrite->base=tunuino::SensorCalibrationCodec::auxiliary(kind)?base.aux:base.header;
        pendingWrite->identity=base.identity;pendingWrite->generation=base.generation;
        *writePending=true;setProperty("mapWriteBusy",true);writeWait->start();liveTimer->stop();validationAction->setEnabled(false);
        fuelRead->setEnabled(false);ignitionRead->setEnabled(false);if(tpsReadButton)tpsReadButton->setEnabled(false);
        freezeMapEditing(true);updateWriteAvailability();writeLaunch->start();
        statusBar()->showMessage(tr("Checking ECU and preparing %1 calibration...").arg(name));
    };
    const auto queueParameters=[=](const QString &title,int page,const QByteArray &desired,const QByteArray &mask,std::function<void(bool,const QString&)> done)->bool{
        if(!*ecuOnline||!*ecuClean||!*identityVerified||!session->isOpen()||transfer->page||*validationPending||writer->busy()||*writePending||*toolBusy||*toolReply)return false;
        const auto base=*sensorBase;if(base.identity!=*ecuIdentity||base.generation!=*ecuGeneration)return false;
        if(QMessageBox::question(this,tr("Write parameters to ECU"),tr("Save %1? Engine must be stopped and outputs disarmed. Only this block is written; other window edits are separate.").arg(title),QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return false;
        if(!*ecuOnline||!*identityVerified||!session->isOpen()||transfer->page||*ecuIdentity!=base.identity||*ecuGeneration!=base.generation)return false;
        pendingWrite->sensor=-2;*activeSensorWrite=-1;*activeParameterFinished=std::move(done);pendingWrite->page=page;pendingWrite->desired=desired;pendingWrite->mask=mask;pendingWrite->base=page==1?base.header:page==6?base.controls:page==9?base.controls2:page==12?base.etb:base.aux;pendingWrite->identity=base.identity;pendingWrite->generation=base.generation;
        *writePending=true;setProperty("mapWriteBusy",true);writeWait->start();liveTimer->stop();validationAction->setEnabled(false);freezeMapEditing(true);updateWriteAvailability();writeLaunch->start();return true;
    };
    for(auto *panel:*parameterPanels)panel->writeRequested=[=](int page,const QByteArray &desired,const QByteArray &mask){queueParameters(panel->block().title,page,desired,mask,[panel,desired,mask](bool success,const QString&){
        if(success)panel->acknowledgeProfileSection(desired,mask);
    });};
    triggerWizard->writeRequested=[=](int page,const QByteArray &desired,const QByteArray &mask){return queueParameters(tr("Ignition - Trigger wizard"),page,desired,mask,[triggerWizard](bool success,const QString &message){triggerWizard->writeFinished(success,message);});};
    connect(fuelSave,&QPushButton::clicked,this,[=] { queueMapWrite(2); });
    connect(ignitionSave,&QPushButton::clicked,this,[=] { queueMapWrite(3); });
    connect(afrSave,&QPushButton::clicked,this,[=] { queueMapWrite(5); });
    connect(vvtSave,&QPushButton::clicked,this,[=] { queueMapWrite(7); });
    connect(camSecondSave,&QPushButton::clicked,this,[=] { queueMapWrite(8); });
    connect(camTwoSave,&QPushButton::clicked,this,[=] { queueMapWrite(10); });
    connect(camTwoSecondSave,&QPushButton::clicked,this,[=] { queueMapWrite(11); });
    connect(crankTabs,&QTabWidget::currentChanged,this,[=]{updateWriteAvailability();});
    connect(workspace,&QMdiArea::subWindowActivated,this,[=](QMdiSubWindow*) { updateWriteAvailability(); });
    auto *updateMenu = new QMenu(tr("Update"),this);
    auto *helpMenu = new QMenu(tr("Help"),this);
    auto *checkUpdates = new QAction(tr("Check for updates..."),this);tools->checkForUpdates=[checkUpdates]{checkUpdates->trigger();};
    updateMenu->addAction(checkUpdates);
    auto *channels = updateMenu->addMenu(tr("Update channel"));
    auto *channelGroup = new QActionGroup(channels);
    const auto selectedChannel = QSettings("Tunuino","TunuinoConsole").value("updates/channel","beta").toString();
    for (const QString &id : {QStringLiteral("beta"), QStringLiteral("stable")}) {
        auto *action = channels->addAction(id=="beta" ? tr("Beta") : tr("Stable"));
        channelGroup->addAction(action);
        action->setCheckable(true);
        action->setChecked(id==selectedChannel);
        connect(action,&QAction::triggered,this,[id] {
            QSettings("Tunuino","TunuinoConsole").setValue("updates/channel",id);
        });
    }
    connect(checkUpdates, &QAction::triggered, this, [this, checkUpdates]() {
        const QString channel = QSettings(QStringLiteral("Tunuino"), QStringLiteral("TunuinoConsole"))
            .value(QStringLiteral("updates/channel"), QStringLiteral("beta")).toString() == QLatin1String("stable")
            ? QStringLiteral("stable") : QStringLiteral("beta");
        // Public HTTPS manifest: no GitHub login or token is used by the Console.
        const QUrl manifestUrl(QStringLiteral("https://tunuino.github.io/Tunuino/updates/") + channel + QStringLiteral(".json"));
        auto *network = new QNetworkAccessManager(this);
        checkUpdates->setEnabled(false);
        QNetworkRequest manifestRequest(manifestUrl);
        manifestRequest.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
        manifestRequest.setRawHeader("Cache-Control", "no-cache, no-store, max-age=0");
        manifestRequest.setRawHeader("Pragma", "no-cache");
        auto *reply = network->get(manifestRequest);
        connect(reply, &QNetworkReply::finished, this, [this, reply, network, checkUpdates, channel]() {
            checkUpdates->setEnabled(true);
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
                QMessageBox::warning(this, tr("Console updates"),
                    tr("The public %1 update feed is not available yet. No sign-in is required.").arg(channel));
                network->deleteLater();
                return;
            }
            const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
            const QJsonObject item = document.object();
            const QString version = item.value(QStringLiteral("version")).toString();
            const QUrl packageUrl(item.value(QStringLiteral("url")).toString());
            const QByteArray expectedHash = item.value(QStringLiteral("sha256")).toString().toLatin1().toLower();
            const bool valid = !version.isEmpty() && QVersionNumber::fromString(version).segmentCount() > 0
                && packageUrl.isValid() && packageUrl.scheme() == QLatin1String("https")
                && expectedHash.size() == 64 &&
                std::all_of(expectedHash.cbegin(), expectedHash.cend(), [](char c) {
                    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
                });
            if (!valid) {
                QMessageBox::warning(this, tr("Console updates"), tr("Invalid update manifest. Installation cancelled."));
                network->deleteLater();
                return;
            }
            const QVersionNumber installed = QVersionNumber::fromString(QCoreApplication::applicationVersion());
            if (installed.segmentCount() && QVersionNumber::compare(QVersionNumber::fromString(version), installed) <= 0) {
                QMessageBox::information(this, tr("Console updates"),
                    tr("No newer %1 update is published.\nInstalled: %2\nPublished: %3\n\nThe Windows Setup artifact may be newer than the public update feed.")
                        .arg(channel, QCoreApplication::applicationVersion(), version));
                network->deleteLater();
                return;
            }
            if (QMessageBox::question(this, tr("Console update available"),
                    tr("Download and install Console %1 (%2)? Firmware will not be changed.").arg(version, channel))
                != QMessageBox::Yes) {
                network->deleteLater();
                return;
            }
            auto *download = network->get(QNetworkRequest(packageUrl));
            connect(download, &QNetworkReply::finished, this, [this, download, network, expectedHash, version]() {
                download->deleteLater();
                network->deleteLater();
                const QByteArray bytes = download->readAll();
                if (download->error() != QNetworkReply::NoError || bytes.isEmpty()
                    || QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() != expectedHash) {
                    QMessageBox::warning(this, tr("Console updates"), tr("Download failed or SHA-256 verification failed. Nothing was installed."));
                    return;
                }
                const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                    + QStringLiteral("/updates");
                if (!QDir().mkpath(folder)) {
                    QMessageBox::warning(this, tr("Console updates"), tr("Cannot create the update directory."));
                    return;
                }
                const QString installer = folder + QStringLiteral("/Tunuino-Console-") + version + QStringLiteral(".exe");
                QSaveFile output(installer);
                if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) {
                    QMessageBox::warning(this, tr("Console updates"), tr("Cannot save the verified installer."));
                    return;
                }
                if (QMessageBox::question(this, tr("Install Console update"),
                        tr("The verified installer is ready. Close the Console and launch installation now?"))
                    == QMessageBox::Yes) {
                    if (property("mapWriteBusy").toBool()||property("ecuToolBusy").toBool()) {
                        QMessageBox::information(this,tr("Console update"),tr("Finish or stop the active ECU tool/write before installing an update."));return;
                    }
                    if (QProcess::startDetached(installer, QStringList()))
                        QCoreApplication::quit();
                    else
                        QMessageBox::warning(this, tr("Console updates"), tr("Could not start the installer."));
                }
            });
        });
    });
    auto *desktopController=new tunuino::DesktopController(this,workspace,navigationDock,navigationTree,editMenu,desktopsMenu,windowMenu,helpMenu);
    desktopController->ensureWindow=[=](const QString &id)->QMdiSubWindow*{if(!id.startsWith("settings:"))return nullptr;bool ok=false;const int index=id.mid(9).toInt(&ok);if(!ok||(index!=4&&index!=5))return nullptr;openSettingsPage(index);return (*settingsWindows)[index];};
    desktopController->contextHelp=[=]{if(auto *window=workspace->activeSubWindow()){if(auto *parameters=dynamic_cast<tunuino::ParameterWidget*>(window->widget()))return parameters->block().help;const auto text=window->widget()->toolTip();if(!text.isEmpty())return text;}if(auto *item=navigationTree->currentItem())if(!item->toolTip(0).isEmpty())return item->toolTip(0);return tr("Select a parameter window. F1 opens general help and the supported signal pinout.");};
    // A saved desktop must not open editors before the user chooses an ECU.
    auto *aboutAction = helpMenu->addAction(tr("About"));
    connect(aboutAction,&QAction::triggered,this,[this,ecuSelection,ecuOnline] {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("About Tunuino Console"));
        dialog.setStyleSheet("QDialog { background: #101010; } QLabel { color: #e8eaec; }");
        dialog.resize(540,320);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(24,18,24,18);
        auto *status = new QLabel(*ecuOnline ? tr("ECU ONLINE") : tr("ECU OFFLINE"),&dialog);
        layout->addWidget(status,0,Qt::AlignRight);
        layout->addStretch();
        auto *logo = new QLabel(&dialog);
        logo->setPixmap(QPixmap(":/branding/tunuino.png").scaled(360,144,Qt::KeepAspectRatio,Qt::SmoothTransformation));
        layout->addWidget(logo,0,Qt::AlignCenter);
        layout->addWidget(new QLabel(tr("Tunuino Console"),&dialog),0,Qt::AlignCenter);
        layout->addStretch();
        auto *footer = new QHBoxLayout;
        footer->addWidget(new QLabel(tr("Console version %1").arg(QCoreApplication::applicationVersion()),&dialog));
        footer->addStretch();
        const auto board = ecuSelection->selected();
        footer->addWidget(new QLabel(board.isEmpty() ? tr("No ECU selected") : tr("Project ECU: %1").arg(board),&dialog));
        layout->addLayout(footer);
        dialog.exec();
    });
    auto *ecuMenu = new QMenu(tr("ECU"),this);
    ecuMenu->addAction(validationAction);
    auto *writeActiveMap=ecuMenu->addAction(tr("Write to ECU"));
    *writeActionRef=writeActiveMap;writeActiveMap->setShortcut(QKeySequence(QStringLiteral("F2")));
    writeActiveMap->setEnabled(false);
    connect(writeActiveMap,&QAction::triggered,this,[=] {
        const auto *window=workspace->activeSubWindow();auto *page=window==crankWindow?crankTabs->currentWidget():(window?window->widget():nullptr);
        if(page==fuelPage || page==fuelSurface)fuelSave->click();
        else if(page==ignitionPage || page==ignitionSurface)ignitionSave->click();
        else if(page==afrPage || page==afrSurface)afrSave->click();
        else if(page==vvtPage || page==vvtSurface)vvtSave->click();
        else if(page==camSecondPage || page==camSecondSurface)camSecondSave->click();
        else if(page==camTwoPage||page==camTwoSurface)camTwoSave->click();
        else if(page==camTwoSecondPage||page==camTwoSecondSurface)camTwoSecondSave->click();
        else if(auto *sensor=dynamic_cast<tunuino::SensorCalibrationWidget*>(page))sensor->save();
        else if(auto *parameters=dynamic_cast<tunuino::ParameterWidget*>(page))parameters->save();
        else if(page==triggerWizard)triggerWizard->save();
        else if(page) if(auto *save=page->findChild<QPushButton*>("engineProfileWrite")) save->click();
    });

    auto *openFirmware = ecuMenu->addAction(tr("Firmware / USB DFU"));
    connect(openFirmware, &QAction::triggered, this, [=]() {
        if (writer->busy() || *writePending) return;
        if(!ecuSelection->proteus() || *readBusy || *validationPending || *toolBusy)return;
        if(session->isOpen() && QMessageBox::question(this,uiText("Manual firmware update"),
            uiText("Opening this page disconnects the ECU. Continue?"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        openSettingsPage(firmwareTabIndex);
        session->close();
    });
    auto *dfuInfo = ecuMenu->addAction(tr("USB DFU status / instructions"));
    connect(dfuInfo, &QAction::triggered, this, [this]() {
        QMessageBox::information(this, tr("Firmware / DFU"),
            tr("Enter USB DFU bootloader mode, select a verified firmware image and detect the device. Flash and verify programs the selected image and verifies it by reading it back."));
    });
    // Commands remain in their menus; no legacy icon toolbar is constructed or restored.
    const auto applyOptions=[=]{resizeDocks({navigationDock},{tunuino::option("panelSize",297)},Qt::Horizontal);for(auto *grid:{maps,ignitionMap,afrMap}){grid->itemChanged(grid->item(0,0));QResizeEvent resize(grid->size(),grid->size());QApplication::sendEvent(grid,&resize);grid->viewport()->update();}fuelSurface->update();ignitionSurface->update();afrSurface->update();tuneDisplay->update();for(auto *widget:findChildren<QWidget*>())widget->update();};
    tools->optionsChanged=applyOptions;applyOptions();desktopController->identitySupplier=[=]{auto state=tools->snapshot?tools->snapshot():tunuino::ToolSnapshot{};return state.valid()?state.identity.mid(20,12):QByteArray{};};
    auto allowAutoConnect=QSharedPointer<bool>::create(true);
    if(startupProgress)startupProgress(79,"connection settings");
    tunuino::AutoConnection::Hooks autoConnectionHooks;
    autoConnectionHooks.ports = [] {
        QVector<tunuino::AutoPort> result;
        for (const auto &port : QSerialPortInfo::availablePorts())
            result.append({port.portName(), port.vendorIdentifier(), port.productIdentifier()});
        return result;
    };
    autoConnectionHooks.isOpen = [session] { return session->isOpen(); };
    autoConnectionHooks.suspended = [=] { return !*allowAutoConnect || !ecuSelection->proteus()||firmwarePage->isVisible(); };
    autoConnectionHooks.close = [session] { session->close(); };
    autoConnectionHooks.begin = [=](const QString &name) {
        liveTimer->stop();
        transfer->page = 0;
        transfer->offset = 0;
        transfer->bytes.clear();
        *identityVerified = false;
        *autoSync = false;
        powerState->reset();
        ecuIdentity->clear();
        connectionStatus_->setText(tr("Offline | Detecting ECU"));
        if (!session->open(name, 115200)) return false;
        if (!session->exchange(QByteArray("TUNUINO?"), 1500)) {
            session->close();
            return false;
        }
        return true;
    };
    auto *autoConnection = new tunuino::AutoConnection(autoConnectionHooks, this);
    connect(session, &tunuino::SerialSession::connectionChanged, this, [=](bool connected) {
        setProperty("ecuTransportOpen", connected);
        if (!connected) {
            *writePending=false; *readBusy=false; setProperty("mapWriteBusy",false); freezeMapEditing(false);
            (*mapBases)[0]={}; (*mapBases)[1]={};(*mapBases)[2]={};(*mapBases)[3]={};(*mapBases)[4]={};(*mapBases)[5]={};(*mapBases)[6]={}; *sensorBase={}; *ecuGeneration=0; *ecuClean=false;
            writer->transportFailed(tr("ECU disconnected during map write."));
            setConnectionIndicator(false);
            powerState->reset();
            ecuIdentity->clear();
        }
        if (!connected) { connectionStatus_->setToolTip(QString()); *autoSync = false; liveTimer->stop(); transfer->page = 0; *identityVerified = false; *validationPending = false; validationAction->setEnabled(false); fuelRead->setEnabled(false); ignitionRead->setEnabled(false); if (tpsReadButton) tpsReadButton->setEnabled(false); connectionStatus_->setText(tr("Offline | Waiting for ECU")); updateWriteAvailability(); }
    });
    connect(session, &tunuino::SerialSession::exchangeFailed, this, [=](const QString &error) {
        writer->transportFailed(error);
        setConnectionIndicator(false);
        updateWriteAvailability();
        liveTimer->stop();
        transfer->page = 0;
        *autoSync = false;
        *identityVerified = false;
        *validationPending = false;
        validationAction->setEnabled(false);
        fuelRead->setEnabled(false);
        ignitionRead->setEnabled(false);
        if (tpsReadButton) tpsReadButton->setEnabled(false);
        connectionStatus_->setText(tr("Offline | Waiting for ECU"));
        statusBar()->showMessage(error, 10000);
    });
    connect(session, &tunuino::SerialSession::responseReceived, this, [=](const QByteArray &data) {
        if(*toolReply){auto callback=std::move(*toolReply);*toolReply={};const bool runtime=*toolRuntime;callback(data);if(!runtime)return;}
        if (writer->busy()) { writer->receive(data); return; }
        if (*validationPending) {
            *validationPending = false;
            liveTimer->start(); updateWriteAvailability();
            if (data.size() != 16 || quint8(data[0]) != 0 || quint8(data[1]) != 1) {
                QMessageBox::warning(this, tr("ECU configuration"),
                    tr("Invalid validation response. No ECU settings changed."));
                return;
            }
            const auto read32 = [&data](int i) -> quint32 {
                return (quint32(quint8(data[i])) << 24) | (quint32(quint8(data[i+1])) << 16)
                    | (quint32(quint8(data[i+2])) << 8) | quint32(quint8(data[i+3]));
            };
            QMessageBox::information(this, tr("ECU configuration"),
                tr("Staged changes: %1\\nPersisted: %2\\nValidation errors: 0x%3\\nGeneration: %4\\nHeader CRC32: 0x%5\\n\\nRead-only inspection.")
                    .arg(quint8(data[2]) ? tr("Yes") : tr("No"))
                    .arg(quint8(data[3]) ? tr("Yes") : tr("No"))
                    .arg(QString::number(read32(4), 16))
                    .arg(read32(8))
                    .arg(QString::number(read32(12), 16)));
            return;
        }
        if (transfer->page) {
            const int total = (transfer->page == 1 || transfer->page == 4 || transfer->page == 6 || transfer->page == 9 || transfer->page == 12) ? 256 : 576;
            const int count = qMin(64, total - transfer->offset);
            if (data.size() != count + 1 || quint8(data[0]) != 0) {
                abortTransfer(tr("Invalid map response; table not updated"));
                return;
            }
            transfer->bytes.append(data.constData() + 1, count);
            transfer->offset += count;
            if (transfer->offset < total) {
                if (!sendChunk()) abortTransfer(tr("Map read interrupted"));
                return;
            }
            if (transfer->bytes.size() != total) {
                abortTransfer(tr("Incomplete map read"));
                return;
            }
            const auto u16 = [transfer](int offset) -> quint16 {
                return (quint16(quint8(transfer->bytes[offset])) << 8)
                    | quint16(quint8(transfer->bytes[offset + 1]));
            };
            if (transfer->page == 1) {
                const bool schemaValid=u16(0)==2;
                if(schemaValid){sensorBase->header=transfer->bytes;sensorBase->controls.clear();sensorBase->controls2.clear();sensorBase->etb.clear();}
                if(schemaValid&&*autoSync){transfer->page=0;transfer->offset=0;transfer->bytes.clear();QTimer::singleShot(0,this,[=]{startTransfer(4);});}
                else abortTransfer(schemaValid?tr("Configuration page read"):tr("Unsupported ECU calibration schema"));
                return;
            }
            if(transfer->page==4){
                sensorBase->aux=transfer->bytes;sensorBase->identity=*ecuIdentity;sensorBase->generation=*ecuGeneration;
                if(!*projectLoaded&&sensorBase->header.size()==256){*projectPages=QJsonObject{{"header",QString::fromLatin1(sensorBase->header.toHex())},{"fuel",QString::fromLatin1((*mapBases)[0].bytes.toHex())},{"ignition",QString::fromLatin1((*mapBases)[1].bytes.toHex())},{"aux",QString::fromLatin1(sensorBase->aux.toHex())}};}
                if(sensorBase->header.size()==256){for(auto *panel:*inputPanels)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration);for(auto *panel:*sensorPanels)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration);for(auto *panel:*parameterPanels)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration,panel->block().page==12?sensorBase->etb:panel->block().page==9?sensorBase->controls2:sensorBase->controls);triggerWizard->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration);}
                if(*autoSync){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(2);});return;}
                abortTransfer(tr("ECU synchronized: Fuel, Ignition and sensor calibrations."));return;
            }
            if(transfer->page==5){
                const auto bytes=transfer->bytes;if(!tunuino::MapPageCodec::valid(5,bytes)){abortTransfer(tr("Invalid native AFR Target page; editor preserved."));return;}
                (*mapBases)[2]={bytes,*ecuIdentity,*ecuGeneration};if(!*projectLoaded)(*projectPages)["afr"]=QString::fromLatin1(bytes.toHex());
                if(!*projectLoaded&&bytes!=QByteArray(576,0)){QStringList loads;for(int i=0;i<16;++i){afrRpmValues->item(0,i)->setText(QString::number(u16(2*i)));loads.prepend(QString::number(u16(32+2*i)/100.));}afrMap->setVerticalHeaderLabels(loads);for(int r=0;r<16;++r)for(int c=0;c<16;++c)afrMap->item(15-r,c)->setText(QString::number(u16(64+2*(r*16+c))*14.7/1000.,'f',2));afrSurface->update();}
                if(tunuino::VtecCodec::supported(*ecuIdentity)){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(6);});return;}
                abortTransfer(bytes==QByteArray(576,0)?tr("ECU synchronized. AFR Target table is not configured; reference editor retained. Write the table, then explicitly enable RPM/MAP target mode."):tr("ECU synchronized including native AFR Target. AFR uses a 14.7 reference; control uses lambda."));return;
            }
            if(transfer->page==6){
                if(!tunuino::VtecCodec::format(transfer->bytes)){sensorBase->controls.clear();abortTransfer(tr("Invalid VTEC page; editor preserved."));return;}
                sensorBase->controls=transfer->bytes;if(!*projectLoaded)(*projectPages)["controls"]=QString::fromLatin1(transfer->bytes.toHex());
                for(auto *panel:*parameterPanels)if(panel->block().page==6)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration,panel->block().page==12?sensorBase->etb:panel->block().page==9?sensorBase->controls2:sensorBase->controls);
                if(tunuino::VvtCodec::tableSupported(*ecuIdentity)){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(7);});return;}
                abortTransfer(tr("ECU synchronized including AFR Target and VTEC configuration."));return;
            }
            if(transfer->page==7){
                const auto bytes=transfer->bytes;if(!tunuino::MapPageCodec::valid(7,bytes)){abortTransfer(tr("Invalid VVT target table; editor preserved."));return;}
                (*mapBases)[3]={bytes,*ecuIdentity,*ecuGeneration};if(!*projectLoaded){(*projectPages)["vvt"]=QString::fromLatin1(bytes.toHex());QString error;tunuino::MapProject::tableState(vvtMap,vvtRpmValues,tunuino::MapProject::vvtTableState(bytes),-90,90,true,error);vvtSurface->update();}
                if(tunuino::VvtCodec::advancedSupported(*ecuIdentity)){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(8);});return;}
                abortTransfer(tr("ECU synchronized including CAM1 angle 1. Reading does not arm outputs."));return;
            }
            if(transfer->page==8){
                const auto bytes=transfer->bytes;if(!tunuino::MapPageCodec::valid(8,bytes)){abortTransfer(tr("Invalid VVT target table; editor preserved."));return;}
                (*mapBases)[4]={bytes,*ecuIdentity,*ecuGeneration};if(!*projectLoaded){(*projectPages)["vvt2"]=QString::fromLatin1(bytes.toHex());QString error;tunuino::MapProject::tableState(camSecondMap,camSecondRpmValues,tunuino::MapProject::vvtTableState(bytes),-90,90,true,error);camSecondSurface->update();}
                if(tunuino::Vvt2Codec::supported(*ecuIdentity)){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(9);});return;}
                abortTransfer(tr("ECU synchronized including CAM1 angle 1 and CAM1 angle 2. Reading does not arm outputs."));return;
            }
            if(transfer->page==9){
                if(!tunuino::Vvt2Codec::format(transfer->bytes)){abortTransfer(tr("Invalid CAM 2 control page; editor preserved."));return;}
                sensorBase->controls2=transfer->bytes;if(!*projectLoaded)(*projectPages)["cam2Controls"]=QString::fromLatin1(transfer->bytes.toHex());
                for(auto *panel:*parameterPanels)if(panel->block().page==9)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration,sensorBase->controls2);
                transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(10);});return;
            }
            if(transfer->page==10||transfer->page==11){
                const int page=transfer->page;const auto bytes=transfer->bytes;
                if(!tunuino::MapPageCodec::valid(page,bytes)){abortTransfer(tr("Invalid CAM 2 target table; editor preserved."));return;}
                (*mapBases)[page==10?5:6]={bytes,*ecuIdentity,*ecuGeneration};
                if(!*projectLoaded){(*projectPages)[page==10?"cam2Target1":"cam2Target2"]=QString::fromLatin1(bytes.toHex());QString error;tunuino::MapProject::tableState(page==10?camTwoMap:camTwoSecondMap,page==10?camTwoRpmValues:camTwoSecondRpmValues,tunuino::MapProject::vvtTableState(bytes),-90,90,true,error);(page==10?camTwoSurface:camTwoSecondSurface)->update();}
                if(page==10){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(11);});return;}
                if(tunuino::EtbCodec::supported(*ecuIdentity)){transfer->page=0;transfer->bytes.clear();transfer->offset=0;QTimer::singleShot(0,this,[=]{startTransfer(12);});return;}
                abortTransfer(tr("ECU synchronized including independent CAM 1 and CAM 2 VVT controls and target maps."));return;
            }
            if(transfer->page==12){
                if(!tunuino::EtbCodec::format(transfer->bytes)){abortTransfer(tr("Invalid ETB configuration; editor preserved."));return;}
                sensorBase->etb=transfer->bytes;if(!*projectLoaded)(*projectPages)["etb"]=QString::fromLatin1(transfer->bytes.toHex());
                for(auto *panel:*parameterPanels)if(panel->block().page==12)panel->load(sensorBase->header,sensorBase->aux,*ecuIdentity,*ecuGeneration,sensorBase->etb);
                abortTransfer(tr("ECU synchronized including both ETB controllers and native calibrations."));return;
            }
            bool valid = true;
            for (int i = 0; i < 16; ++i) {
                if (u16(2 * i) > 20000 || u16(32 + 2 * i) > 50000 ||
                    (i && (u16(2 * i) <= u16(2 * (i - 1)) ||
                           u16(32 + 2 * i) <= u16(32 + 2 * (i - 1))))) valid = false;
            }
            const int page = transfer->page;
            for (int i = 0; i < 256; ++i) {
                const qint16 value = qint16(u16(64 + 2 * i));
                if ((page == 2 && (value < 0 || value > 30000)) ||
                    (page == 3 && (value < -9000 || value > 9000))) valid = false;
            }
            if (!valid) {
                abortTransfer(tr("Map axes or cells failed validation; table unchanged"));
                return;
            }
            (*mapBases)[size_t(page-2)]={transfer->bytes,*ecuIdentity,*ecuGeneration};
            auto *table = page == 2 ? maps : ignitionMap;
            QStringList rpmLabels, loadLabels;
            for (int i = 0; i < 16; ++i) {
                rpmLabels.append(QString::number(u16(2 * i)));
                loadLabels.append(QString::number(u16(32 + 2 * i) / 100.0, 'f', 1));
            }
            // Rows are MAP load (kPa); columns are engine speed (RPM).
            // Firmware storage is load-major: cells[load][rpm].
            auto *rpmValues = (table == maps) ? fuelRpmValues : ignitionRpmValues;
            if(!*projectLoaded){
            for (int i = 0; i < 16; ++i)
                rpmValues->item(0, i)->setText(rpmLabels.at(i));
            std::reverse(loadLabels.begin(), loadLabels.end());
            table->setVerticalHeaderLabels(loadLabels);
            for (int row = 0; row < 16; ++row)
                for (int col = 0; col < 16; ++col)
                    table->item(15 - row, col)->setText(QString::number(qint16(u16(64 + 2 * (row * 16 + col))) / 100.0, 'f', 2));
            }
            // Force the independent 3D view to repaint after the complete ECU map arrives.
            (page == 2 ? fuelSurface : ignitionSurface)->update();
            if (*autoSync && (page == 2 || page == 3)) {
                transfer->page = 0;
                transfer->offset = 0;
                transfer->bytes.clear();
                const int next=page==2?3:tunuino::MapPageCodec::afrSupported(*ecuIdentity)?5:0;
                if(next)QTimer::singleShot(0,this,[=]{startTransfer(next);});else abortTransfer(tr("ECU configuration and maps loaded."));
            } else {
                const bool completed = *autoSync && page == 3;
                abortTransfer(completed
                    ? tr("ECU synchronized: configuration, Fuel and Ignition maps. Other parameters are not yet supported.")
                    : tr("Map page %1 read from ECU (read-only)").arg(page));
            }
            return;
        }
        if (*identityVerified) {
            // Status + 100-byte runtime record; never treat invalid channels as zero readings.
            if (data.size() != 101 || quint8(data[0]) != 0) {
                liveTimer->stop();
                session->close();
                statusBar()->showMessage(tr("Offline | Invalid ECU runtime response; reconnecting automatically."));
                return;
            }
            if (data.mid(1, 31) != ecuIdentity->mid(1, 31)) {
                session->close();
                return;
            }
            const bool previouslyClean=*ecuClean;
            *ecuClean=(quint8(data[40])&2)==0;
            const quint32 previousGeneration=*ecuGeneration;
            *ecuGeneration=(quint32(quint8(data[57]))<<24)|(quint32(quint8(data[58]))<<16)
                |(quint32(quint8(data[59]))<<8)|quint32(quint8(data[60]));
            const bool wasOnline = *ecuOnline;
            const bool wasPowered = powerState->online();
            const bool powered = powerState->update(data, connectionClock->elapsed());
            // A verified runtime reply establishes communication even on USB
            // power alone. Supply monitoring must not prevent map sync or
            // sensor setup; actuator tests retain their own power checks.
            const QString connectedText = powered ? tr("Online | ECU connected")
                : tr("Online | USB bench connection; external ECU power not confirmed");
            if (!wasOnline && ecuIdentity->size()==32) {
                connectionStatus_->setToolTip(tr("Proteus F427 v0.7 | Firmware %1.%2.%3 | USB protocol %4")
                    .arg(quint8(ecuIdentity->at(13))).arg(quint8(ecuIdentity->at(14)))
                    .arg(quint8(ecuIdentity->at(15))).arg(quint8(ecuIdentity->at(8))));
            }
            if (!wasOnline) {
                setConnectionIndicator(true);
                validationAction->setEnabled(true);
                if (*ecuClean) { *autoSync = true; startTransfer(1); }
            }
            if (!wasOnline || wasPowered != powered || (*ecuClean && !previouslyClean)) {
                connectionStatus_->setText(connectedText);
                if (!powered) statusBar()->showMessage(tr("ONLINE | USB bench connection; external ECU power not confirmed"), 5000);
            }
            if (!*ecuClean) {
                (*mapBases)[0]={}; (*mapBases)[1]={};(*mapBases)[2]={};(*mapBases)[3]={};(*mapBases)[4]={};(*mapBases)[5]={};(*mapBases)[6]={};*sensorBase={};
                connectionStatus_->setText(tr("Online | Temporary ECU changes; reset ECU before writing"));
            }
            const auto u32 = [&data](int at) -> quint32 {
                return (quint32(quint8(data[at])) << 24) | (quint32(quint8(data[at+1])) << 16)
                    | (quint32(quint8(data[at+2])) << 8) | quint32(quint8(data[at+3]));
            };
            const quint8 mask = quint8(data[1 + 38]);
            const auto setReading = [liveReadings](int index, bool valid, const QString &value) {
                if (index < liveReadings->size()) liveReadings->at(index)->setText(valid ? value : QObject::tr("Unavailable"));
            };
            // A stopped engine has zero RPM even when the trigger decoder has no sync.
            // Only show zero if the ECU explicitly reports zero RPM and no trigger errors;
            // never turn a nonzero, unvalidated reading into a valid RPM value.
            const quint32 rpmMilli = u32(1 + 40);
            const quint32 triggerErrors = u32(1 + 96);
            const bool stoppedEngine = !(mask & 1) && rpmMilli == 0 && triggerErrors == 0;
            setReading(0, (mask & 1) || stoppedEngine,
                QString::number(rpmMilli / 1000.0, 'f', 0) + QStringLiteral(" rpm"));
            setReading(2, mask & 2, QString::number(u32(1 + 44) / 1000.0, 'f', 1) + QStringLiteral(" kPa"));
            setReading(3, mask & 4, QString::number(u32(1 + 48) / 1000000.0, 'f', 3));
            setReading(4, mask & 8, QString::number(qint32(u32(1 + 52)) / 1000.0, 'f', 1) + QStringLiteral(" C"));
            // Auxiliary readings use stored calibrations and the actual selected ADC inputs.
            // Never manufacture these readings from unrelated raw ADC channels.
            double calibratedTps=0;
            const bool etbTps=tunuino::EtbCodec::supported(*ecuIdentity)&&sensorBase->etb.size()==256&&sensorBase->etb[0]&&(sensorBase->etb[48]||sensorBase->etb[128]);
            const bool tpsValid=sensorBase->generation==*ecuGeneration&&sensorBase->identity==*ecuIdentity
                &&(etbTps?tunuino::EtbCodec::primaryTps(sensorBase->etb,sensorBase->aux,sensorBase->header,data,calibratedTps):tunuino::SensorCalibrationCodec::tpsPercent(sensorBase->aux,data,calibratedTps));
            setReading(1,tpsValid,QString::number(calibratedTps,'f',2)+QStringLiteral(" %"));
            double calibratedIat=0,calibratedBattery=0;
            const bool sameSensorBase=sensorBase->generation==*ecuGeneration&&sensorBase->identity==*ecuIdentity;
            const bool iatValid=sameSensorBase&&tunuino::SensorCalibrationCodec::auxiliaryReading(tunuino::SensorKind::Iat,sensorBase->aux,data,calibratedIat);
            const bool batteryValid=sameSensorBase&&tunuino::SensorCalibrationCodec::auxiliaryReading(tunuino::SensorKind::Battery,sensorBase->aux,data,calibratedBattery);
            setReading(5,iatValid,QString::number(calibratedIat,'f',2)+QStringLiteral(" C"));
            setReading(6,batteryValid,QString::number(calibratedBattery,'f',2)+QStringLiteral(" V"));
            std::array<double, tunuino::LogChannelCount> logValues;
            logValues.fill(std::numeric_limits<double>::quiet_NaN());
            if ((mask & 1) || stoppedEngine) logValues[0] = rpmMilli / 1000.0;
            if(tpsValid)logValues[1]=calibratedTps;
            if(iatValid)logValues[5]=calibratedIat;
            if(batteryValid)logValues[6]=calibratedBattery;
            if (mask & 2) logValues[2] = u32(1 + 44) / 1000.0;
            if (mask & 4) logValues[3] = u32(1 + 48) / 1000000.0;
            if (mask & 8) logValues[4] = qint32(u32(1 + 52)) / 1000.0;
            graphLog->setConnected(true);
            textLog->setReadings(logValues);graphLog->appendRuntime(logValues);
            tuneDisplay->setConnected(true);gaugeDisplay->setConnected(true);
            const bool nativeTarget=tunuino::MapPageCodec::afrSupported(*ecuIdentity);
            const double tuneTarget=sameSensorBase&&!nativeTarget?tunuino::ecuTargetLambda(sensorBase->aux,data):std::numeric_limits<double>::quiet_NaN();
            tuneDisplay->setReadings(logValues,tuneTarget);gaugeDisplay->setReadings(logValues,tuneTarget);
            if(!nativeTarget)autotuneTool->sample(logValues,tuneTarget);
            else if(sameSensorBase&&*ecuClean){
                const auto targetIdentity=*ecuIdentity;const auto targetGeneration=*ecuGeneration;
                const auto sampledAt=connectionClock->elapsed();
                toolExchange(QByteArray("TUNUINO:L"),[=](const QByteArray &reply){
                    updateWriteAvailability();
                    if(!*ecuOnline||!*ecuClean||*ecuIdentity!=targetIdentity||*ecuGeneration!=targetGeneration
                        ||connectionClock->elapsed()-sampledAt>1500||reply.size()!=9||quint8(reply[0])!=0||quint8(reply[1])!=1
                        ||!(quint8(reply[2])&1)||(quint8(reply[2])&~3))return;
                    const quint32 generation=(quint32(quint8(reply[5]))<<24)|(quint32(quint8(reply[6]))<<16)|(quint32(quint8(reply[7]))<<8)|quint8(reply[8]);
                    const bool tableSource=(tunuino::SensorCalibrationCodec::u16(sensorBase->aux,70)&4096)!=0;
                    const int target=(quint8(reply[3])<<8)|quint8(reply[4]);
                    if(generation!=targetGeneration||bool(quint8(reply[2])&2)!=tableSource||target<650||target>1300)return;
                    tuneDisplay->setReadings(logValues,target/1000.0);gaugeDisplay->setReadings(logValues,target/1000.0);
                    autotuneTool->sample(logValues,target/1000.0);
                });
            }
            dbwSignals->observe(tools->snapshot?tools->snapshot():tunuino::ToolSnapshot{},data);
            for(auto *panel:*sensorPanels)panel->updateRaw(data);for(auto *panel:*inputPanels)panel->updateRaw(data);
            if (*ecuClean && previousGeneration && (previousGeneration!=*ecuGeneration || !previouslyClean || *autoSync) && !transfer->page && !*writePending) {
                (*mapBases)[0]={}; (*mapBases)[1]={};(*mapBases)[2]={};(*mapBases)[3]={};(*mapBases)[4]={};(*mapBases)[5]={};(*mapBases)[6]={}; *sensorBase={}; *autoSync=true;
                QTimer::singleShot(0,this,[=] { startTransfer(1); });
            }
            if (!transfer->page) updateWriteAvailability();
            const quint8 flags = quint8(data[1 + 39]);
            const quint32 uptimeSeconds = u32(1 + 32);
            *runtimeFlags=QStringList{(flags&1)?QStringLiteral("OK"):uiText("Unavailable"),
                (flags&8)?uiText("synchronised"):uiText("not synchronised"),QString::number(triggerErrors)};
            sampleAge->start();
            QStringList channelNames{uiText("RPM"),uiText("TPS"),uiText("MAP"),uiText("Lambda"),uiText("CLT"),uiText("IAT"),uiText("Battery")};
            QStringList report{connectionStatus_->toolTip(),
                uiText("ECU uptime: %1 s").arg(uptimeSeconds),
                powered ? uiText("External power confirmed") : uiText("External power not confirmed"),
                (flags & 1) ? uiText("ADC available") : uiText("ADC unavailable"),
                uiText("Trigger: %1 | Errors: %2").arg((flags & 8) ? uiText("synchronised") : uiText("not synchronised")).arg(triggerErrors),
                QString(),uiText("SENSOR READINGS")};
            for (int n=0; n<channelNames.size() && n<liveReadings->size(); ++n) {
                QString reading=uiText(liveReadings->at(n)->text());
                if (n==0 && stoppedEngine) reading+=uiText(" (no sync, ECU reports zero)");
                report << channelNames.at(n)+": "+reading;
            }
            report << QString() << uiText("ECU DATA | Generation %1").arg(*ecuGeneration);
            const auto baseStatus=[=](const QByteArray &id,quint32 gen,bool present){
                return present && gen && gen==*ecuGeneration && id==*ecuIdentity
                    ? uiText("Read from ECU") : uiText("No current data");
            };
            const QStringList pages{uiText("Fuel"),uiText("Ignition"),uiText("AFR target")};
            for(int n=0;n<pages.size();++n){
                const auto &base=(*mapBases)[n];
                report << pages.at(n)+": "+baseStatus(base.identity,base.generation,!base.bytes.isEmpty());
            }
            report << uiText("Sensor calibration: %1").arg(baseStatus(sensorBase->identity,sensorBase->generation,!sensorBase->header.isEmpty()));
            if (*projectLoaded) report << uiText("Open project values may differ from ECU data.");
            const QString summary=report.join('\n');
            if (diagReport->toPlainText()!=summary) {
                const int scroll = diagReport->verticalScrollBar()->value();
                diagReport->setPlainText(summary);
                diagReport->verticalScrollBar()->setValue(scroll);
            }
            refreshDiagTitle();
            statusBar()->showMessage(uiText("ECU live: uptime %1 s | ADC %2 | trigger %3 | RPM/MAP/Lambda/CLT mask 0x%4 | trigger errors %5")
                .arg(uptimeSeconds)
                .arg((flags & 1) ? uiText("OK") : uiText("unavailable"))
                .arg((flags & 8) ? uiText("synchronised") : uiText("not synchronised"))
                .arg(QString::number(mask, 16))
                .arg(triggerErrors));
            return;
        }
        if (const auto reason = tunuino::EcuPowerState::identityError(data)) {
            session->close();
            connectionStatus_->setText(tr("Offline | %1").arg(QString::fromLatin1(reason)));
            return;
        }
        *ecuIdentity = data;
        *identityVerified = true;
        powerState->reset();
        connectionStatus_->setText(tr("Connecting | ECU identified; waiting for runtime data"));
        liveTimer->start();
        requestLive();
    });
    // Quick access uses the same editors and read-only values as full navigation.
    auto *modeStrip=new QWidget(navigationPanel);
    auto *modeLayout=new QHBoxLayout(modeStrip);
    modeLayout->setContentsMargins(0,0,0,0);
    modeLayout->setSpacing(2);
    auto *quickMode=new QPushButton(modeStrip);
    auto *fullMode=new QPushButton(modeStrip);
    quickMode->setObjectName("quickMode");
    fullMode->setObjectName("fullMode");
    auto *pinMode=new QPushButton(modeStrip);
    pinMode->setObjectName("pinMode");
    auto *tuneMode=new QPushButton(modeStrip);
    tuneMode->setObjectName("tuneMode");
    for(auto *button:{tuneMode,pinMode,quickMode,fullMode}){
        button->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Fixed);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setStyleSheet("QPushButton{font-size:8pt;padding:4px 2px;background:#171717;border:1px solid #333;border-radius:3px;}"
                              "QPushButton:checked{background:#241212;border:1px solid #ce2929;color:white;}");
        modeLayout->addWidget(button);
    }
    modeLayout->addStretch();
    navigationLayout->insertWidget(0,modeStrip);
    navigationLayout->removeWidget(navigationSearch);
    auto *moreModes=new QPushButton("...",modeStrip);
    moreModes->setObjectName("navigationModes");
    moreModes->setFixedSize(34,22);
    moreModes->setStyleSheet("QPushButton{padding:0 10px 0 1px;border:1px solid #444;color:white;background:#181818;}");
    auto *otherViews=new QMenu(moreModes);
    auto *quickView=otherViews->addAction("Quick");
    auto *fullView=otherViews->addAction("Full");
    connect(quickView,&QAction::triggered,quickMode,&QPushButton::click);
    connect(fullView,&QAction::triggered,fullMode,&QPushButton::click);
    moreModes->setMenu(otherViews);modeLayout->addWidget(moreModes);
    quickMode->hide();fullMode->hide();
    auto *quickScroll=new QScrollArea(navigationPanel);
    quickScroll->setObjectName("quickSetup");
    quickScroll->setFrameShape(QFrame::NoFrame);
    quickScroll->setWidgetResizable(true);
    auto *quickBody=new QWidget;
    auto *quickLayout=new QVBoxLayout(quickBody);
    quickLayout->setContentsMargins(2,2,2,6);
    quickLayout->setSpacing(3);
    quickScroll->setWidget(quickBody);
    navigationLayout->addWidget(quickScroll,1);
    const auto quickSection=[=](const QString &title){
        auto *label=new QLabel(quickBody);
        label->setProperty("quickLabel",title);
        label->setStyleSheet("color:#e9ae55;font-weight:bold;padding:6px 1px 2px;");
        quickLayout->addWidget(label);
    };
    const auto quickLink=[=](const QString &name,const QString &key){
        auto *button=new QPushButton(quickBody);
        button->setObjectName("quick_"+key);
        button->setProperty("quickLabel",name);
        button->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        button->setStyleSheet("QPushButton{text-align:left;padding:5px 7px;background:#202020;border:1px solid #454545;}"
                              "QPushButton:hover,QPushButton:focus{border-color:#e43131;background:#411616;}");
        quickLayout->addWidget(button);
        connect(button,&QPushButton::clicked,this,[=]{
            if(!ecuSelection->proteus())return;
            if(key=="diagnostics"){showDiagnostics();return;}
            if(key=="project"){saveProject->trigger();return;}
            if(*parameterNavigation)(*parameterNavigation)(key);
        });
        return button;
    };
    quickSection("1  Connection");
    auto *quickConnection=quickLink("Connection and sensors...","diagnostics");
    quickLink("Proteus Pinout","io.configuration");
    quickSection("2  Engine");
    quickLink("Engine and cylinders","ignition.firing");
    quickLink("Crankshaft trigger","ignition.primary");
    quickLink("Injector connections","fuel.connections");
    quickLink("Coil connections","ignition.connections");
    quickSection("3  Sensors");
    const QStringList quickKeys{"sensor:TPS","sensor:MAP","sensor:Lambda","sensor:CLT","sensor:IAT","sensor:Battery"};
    const QStringList shortNames{"TPS","MAP","Lambda","CLT","IAT","Battery"};
    const QStringList sensorTitles{"Throttle position (TPS / ETB 1 main)","Manifold pressure (MAP)","Oxygen sensor (Lambda)",
        "Coolant temperature (CLT)","Intake air temperature (IAT)","Battery voltage"};
    QList<QPushButton*> quickSensors;
    for(int i=0;i<quickKeys.size();++i)quickSensors.append(quickLink(shortNames[i],quickKeys[i]));
    quickSection("4  Project");
    auto *quickSave=quickLink("Save Project as...","project");
    auto *saveHint=new QLabel(quickBody);
    saveHint->setProperty("quickLabel","Saves a file on this PC. No ECU write.");
    saveHint->setWordWrap(true);
    saveHint->setStyleSheet("color:#b4bdc8;padding:3px;");
    quickLayout->addWidget(saveHint);
    quickLayout->addStretch();
    const auto refreshQuickValues=[=]{
        if(!ecuSelection->proteus() || quickScroll->isHidden())return;
        const bool fresh=*ecuOnline && sampleAge->isValid() && sampleAge->elapsed()<3000;
        quickConnection->setText(!*ecuOnline ? uiText("Offline - check USB") :
            fresh ? uiText("Online - view details") : uiText("Waiting for data"));
        quickSave->setEnabled(saveProject->isEnabled());
        for(int i=0;i<quickSensors.size();++i){
            const auto value=fresh ? liveReadings->at(i+1)->text() : QString();
            const auto reading=value.isEmpty() || value=="Unavailable" || value=="No telemetry"
                ? QString::fromUtf8(u8"\u2014") : value;
            quickSensors[i]->setText(uiText(shortNames[i])+"     "+reading);
            quickSensors[i]->setToolTip(uiText(sensorTitles[i])+" | "+(reading==QString::fromUtf8(u8"\u2014")?uiText("Unavailable"):reading));
        }
    };
    auto *shortcutPanel=new QWidget(navigationPanel);
    shortcutPanel->setObjectName("shortcutPanel");
    auto *shortcutLayout=new QVBoxLayout(shortcutPanel);
    shortcutLayout->setContentsMargins(0,0,0,0);
    auto *shortcutHint=new QLabel(shortcutPanel);
    shortcutHint->setWordWrap(true);
    shortcutHint->setStyleSheet("padding:8px;color:#c0cbd5;");
    auto *savedPages=new QListWidget(shortcutPanel);
    savedPages->setObjectName("savedPages");
    savedPages->setStyleSheet("QListWidget{border:0;} QListWidget::item{padding:7px 3px;border-bottom:1px solid #44484c;} QListWidget::item:hover{background:#45211e;}");
    savedPages->setContextMenuPolicy(Qt::CustomContextMenu);
    shortcutLayout->addWidget(shortcutHint);
    shortcutLayout->addWidget(savedPages,1);
    navigationLayout->addWidget(shortcutPanel,1);
    // Persist existing page keys, never translated titles or editor values.
    const auto pageKey=[](QTreeWidgetItem *item)->QString{
        if(!item || !item->parent() || item->childCount() || !item->data(0,Qt::UserRole).isValid())return {};
        const auto key=item->data(0,Qt::UserRole+1).toString();
        if(key=="io.uaefi.pinout" || item->data(0,Qt::UserRole+2).toString()=="UAefi")return {};
        return key.isEmpty()?QString("page/%1").arg(item->data(0,Qt::UserRole).toInt()):key;
    };
    const auto findPage=[=](const QString &key)->QTreeWidgetItem*{
        if(key.isEmpty())return nullptr;
        for(QTreeWidgetItemIterator it(navigationTree);*it;++it)
            if(pageKey(*it)==key)return *it;
        return nullptr;
    };
    const auto shortcutKey=QStringLiteral("interface/proteusPages");
    auto pins=QSharedPointer<QStringList>::create(QSettings().value(shortcutKey).toStringList());
    pins->removeDuplicates();
    const auto renderPins=[=]{
        savedPages->clear();
        for(const auto &key:*pins){
            auto *page=findPage(key);
            if(!page)continue;
            auto *entry=new QListWidgetItem(page->icon(0),uiText(page->text(0)),savedPages);
            entry->setData(Qt::UserRole,key);
            entry->setToolTip(uiText(page->parent()->text(0))+" / "+entry->text());
        }
        shortcutHint->setVisible(!savedPages->count());
    };
    const auto togglePin=[=](const QString &key){
        if(!ecuSelection->proteus() || !findPage(key))return;
        if(!pins->removeAll(key))pins->append(key);
        QSettings().setValue(shortcutKey,*pins);
        renderPins();
    };
    auto *pinAction=new QAction(navigationTree);
    pinAction->setObjectName("togglePageShortcut");
    pinAction->setShortcut(QKeySequence("Ctrl+D"));
    pinAction->setShortcutContext(Qt::WidgetShortcut);
    navigationTree->addAction(pinAction);
    connect(pinAction,&QAction::triggered,this,[=]{
        auto *item=navigationTree->currentItem();
        if(item && !item->isDisabled())togglePin(pageKey(item));
    });
    const auto pinMenu=[=](QWidget *view,const QPoint &pos,const QString &key){
        if(!ecuSelection->proteus() || key.isEmpty())return;
        QMenu menu(view);
        auto *action=menu.addAction(uiText(pins->contains(key)?"Remove shortcut":"Add shortcut"));
        if(menu.exec(view->mapToGlobal(pos))==action)togglePin(key);
    };
    navigationTree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(navigationTree,&QTreeWidget::customContextMenuRequested,this,[=](const QPoint &pos){
        auto *page=navigationTree->itemAt(pos);
        if(page && !page->isDisabled())pinMenu(navigationTree->viewport(),pos,pageKey(page));
    });
    connect(savedPages,&QListWidget::customContextMenuRequested,this,[=](const QPoint &pos){
        if(auto *entry=savedPages->itemAt(pos))pinMenu(savedPages->viewport(),pos,entry->data(Qt::UserRole).toString());
    });
    const auto usePin=[=](QListWidgetItem *entry){
        if(!entry || !ecuSelection->proteus())return;
        auto *page=findPage(entry->data(Qt::UserRole).toString());
        if(page && !page->isDisabled())openNavigationPage(page,0);
    };
    connect(savedPages,&QListWidget::itemClicked,this,usePin);
    auto *openPin=new QAction(savedPages);
    openPin->setShortcut(QKeySequence(Qt::Key_Return));
    openPin->setShortcutContext(Qt::WidgetShortcut);
    savedPages->addAction(openPin);
    connect(openPin,&QAction::triggered,this,[=]{usePin(savedPages->currentItem());});
    // A compact functional index. Every editor link resolves through the original page registry.
    auto *tuneTree=new TuningTree(navigationPanel);
    tuneTree->setObjectName("TuningIndex");
    tuneTree->setHeaderHidden(true);
    tuneTree->setIndentation(15);
    tuneTree->setUniformRowHeights(true);
    tuneTree->setExpandsOnDoubleClick(false);
    tuneTree->setContextMenuPolicy(Qt::CustomContextMenu);
    tuneTree->setItemDelegate(new ConsoleTreeLabels(tuneTree,consoleWords));
    navigationLayout->addWidget(tuneTree,1);
    navigationLayout->addWidget(navigationSearch);
    const auto section=[=](const QString &name){
        auto *root=new QTreeWidgetItem(tuneTree,QStringList{name});
        auto font=root->font(0);font.setBold(true);root->setFont(0,font);
        return root;
    };
    const auto addPageLink=[=](QTreeWidgetItem *root,QTreeWidgetItem *source){
        const auto key=pageKey(source);
        if(key.isEmpty())return;
        auto *entry=new QTreeWidgetItem(root,QStringList{source->text(0)});
        entry->setData(0,Qt::UserRole,key);
    };
    const auto addGroup=[=](QTreeWidgetItem *root,QTreeWidgetItem *source){
        for(QTreeWidgetItemIterator it(navigationTree);*it;++it){
            auto *ancestor=(*it)->parent();
            while(ancestor && ancestor!=source)ancestor=ancestor->parent();
            if(ancestor==source)addPageLink(root,*it);
        }
    };
    if(startupProgress)startupProgress(89,"navigation");
    auto *tuneStart=section("Start");
    tuneTree->setCurrentItem(tuneStart);
    auto *setupRoot=section("Configuration");
    addGroup(setupRoot,engineCategory);
    for(int i=0;i<setupRoot->childCount();++i)
        if(setupRoot->child(i)->text(0)=="Engine and cylinders")setupRoot->child(i)->setText(0,"Engine settings");
    auto *panelOptions=new QAction(this);
    panelOptions->setObjectName("consoleSettingsAction");
    const auto configLink=[=](const QString &title){
        auto *item=new QTreeWidgetItem(setupRoot,QStringList{title});
        item->setData(0,Qt::UserRole+8,true);
        return item;
    };
    auto *manualUpdate=configLink("Manual firmware update");
    auto *preferencesEntry=configLink("Tunuino settings");
    auto *consoleUpdate=configLink("Tunuino update");
    setupRoot->setExpanded(true);
    auto *limitsRoot=section("Limits");
    addGroup(limitsRoot,protection);
    for(const auto &key:{"ignition.limit","fuel.guard","fuel.cut"})addPageLink(limitsRoot,findPage(key));
    addGroup(section("Fuel"),fuelingCategory);
    addGroup(section("Ignition"),ignitionCategory);
    const auto draftLink=[=](QTreeWidgetItem *root,QString title,QString id){
        auto *entry=new QTreeWidgetItem(root,QStringList{title});
        entry->setData(0,Qt::UserRole+9,id);
        entry->setData(0,Qt::UserRole+8,true);
        entry->setToolTip(0,"Proteus F4 • Offline");
    };
    draftLink(section("Idle control"),"Idle control settings","idle");
    draftLink(section("Boost control"),"Boost control settings","boost");
    auto *sportRoot=section("Motorsport");
    draftLink(sportRoot,"Anti-lag","als");
    draftLink(sportRoot,"Launch control","launch");
    draftLink(sportRoot,"Rolling launch","rolling");
    draftLink(sportRoot,"Shift cut","shift");
    draftLink(sportRoot,"Power management","power");
    auto *powerEntry=sportRoot->child(sportRoot->childCount()-1);
    const auto driveRoot=QSharedPointer<QTreeWidgetItem*>::create(nullptr);
    *syncDrive=[=](QString protocol){
        QString key,title;
        if(protocol.startsWith("VAG Automatic")){key="dsg";title="DSG";}
        else if(protocol.startsWith("BMW DCT")){key="dct";title="DCT";}
        else if(protocol=="Dodge 8HP"){key="hp8";title="Dodge 8HP";}
        if(*driveRoot && (*driveRoot)->text(0)==title)return;
        if(*driveRoot){
            auto *previous=drafts->value((*driveRoot)->child(0)->data(0,Qt::UserRole+9).toString()).data();
            if(previous)previous->hide();
            delete *driveRoot;*driveRoot=nullptr;
        }
        if(auto *blip=drafts->value("blip").data())blip->hide();
        for(int i=sportRoot->childCount()-1;i>=0;--i)
            if(sportRoot->child(i)->data(0,Qt::UserRole+9)=="blip")delete sportRoot->child(i);
        if(key.isEmpty())return;
        auto *root=new QTreeWidgetItem(QStringList{title});
        *driveRoot=root;
        root->setFont(0,sportRoot->font(0));
        tuneTree->insertTopLevelItem(tuneTree->indexOfTopLevelItem(sportRoot),root);
        draftLink(root,title+" Settings",key);
        draftLink(root,title+" Control",key);
        root->child(1)->setData(0,Qt::UserRole+10,1);
        root->setExpanded(true);
        if(key=="dsg" || key=="dct"){
            draftLink(sportRoot,"Throttle Blip","blip");
            auto *item=sportRoot->takeChild(sportRoot->childCount()-1);
            sportRoot->insertChild(sportRoot->indexOfChild(powerEntry),item);
        }
    };
    auto *speedRoot=section("Speed/Gear");
    draftLink(speedRoot,"Speed/Gear","gear");
    draftLink(speedRoot,"Wheel setup","wheel");
    draftLink(speedRoot,"Sensor setup","wheel");
    speedRoot->child(2)->setData(0,Qt::UserRole+10,1);
    draftLink(speedRoot,"Speed limiter","limiter");
    draftLink(speedRoot,"Distance counters","distance");
    draftLink(speedRoot,"Traction control setup","traction");
    draftLink(speedRoot,"Traction control Target Slip","slip");
    auto *canRoot=section("CAN Bus");
    draftLink(canRoot,"CAN Bus Settings","can");
    const auto pdmLink=[=](QTreeWidgetItem *root,QString title,int page){
        draftLink(root,title,"pdm");
        root->child(root->childCount()-1)->setData(0,Qt::UserRole+10,page);
    };
    pdmLink(canRoot,"CAN Modules",0);
    draftLink(canRoot,"CAN Protocols","protocols");
    draftLink(canRoot,"CAN OBD2 input","obd");
    auto *canToolsRoot=new QTreeWidgetItem(canRoot,QStringList{"CAN Tools"});
    auto *analyzerEntry=new QTreeWidgetItem(canToolsRoot,QStringList{"CAN Analyzer"});
    analyzerEntry->setData(0,Qt::UserRole+8,true);
    for(int i=1;i<=4;++i){
        auto *test=new QTreeWidgetItem(canToolsRoot,QStringList{QString("CAN Test Output %1").arg(i)});
        test->setData(0,Qt::UserRole+8,true);
    }
    auto *canTools=new tunuino::CanTools(consoleWords->code);
    auto *canToolsWindow=toolWindow(canTools,"CAN Tools • Offline");
    const auto canGroup=[=](QString title,QString label,QString sectionId,int count){
        auto *root=new QTreeWidgetItem(canRoot,QStringList{title});
        for(int i=0;i<count;++i){
            draftLink(root,label+" "+QString::number(i+1),sectionId);
            root->child(i)->setData(0,Qt::UserRole+10,i);
        }
    };
    canGroup("CAN Inputs","CAN input value","rx",36);
    canGroup("CAN Outputs","CAN Output","tx",10);
    auto *advancedRoot=section("Advanced");
    for(auto *source:{vvtCategory,etbCategory}){
        auto *sub=new QTreeWidgetItem(advancedRoot,QStringList{source->text(0)});
        addGroup(sub,source);
    }
    addGroup(section("Inputs"),sensorsCategory);
    addGroup(section("Outputs"),outputs);
    addGroup(section("Diagnostics"),diagnosticsCategory);
    auto *tuningRoot=section("Tuning");
    addPageLink(tuningRoot,findPage("page/12"));
    addGroup(tuningRoot,logCategory);
    const auto pdmRoots=QSharedPointer<QList<QTreeWidgetItem*>>::create();
    const auto canKeys=QSharedPointer<QList<QTreeWidgetItem*>>::create();
    const auto syncPadPages=[=](int index,QString model){
        if(index>=canKeys->size())return;
        auto *root=canKeys->at(index);
        if(root->data(0,Qt::UserRole+10).toInt()!=9+index)return;
        if(root->data(0,Qt::UserRole+11).toString()==model)return;
        root->setData(0,Qt::UserRole+11,model);
        if(tuneTree->currentItem() && tuneTree->currentItem()->parent()==root)tuneTree->setCurrentItem(root);
        while(root->childCount())delete root->takeChild(0);
        const bool race=model=="Blink Marine Racepad",pkp=model=="Blink Marine PKP-3500-SI-MT";
        const int buttons=race?12:pkp?15:qBound(0,model.section(' ',-1).toInt(),15);
        const int encoders=race?4:pkp?2:0;
        const int base=12+19*index;
        for(int i=0;i<buttons;++i)pdmLink(root,QString("Button %1").arg(i+1),base+i);
        for(int i=0;i<encoders;++i)pdmLink(root,QString("Encoder %1").arg(i+1),base+15+i);
        auto font=root->font(0);font.setBold(buttons>0);root->setFont(0,font);
    };
    *syncPdm=[=](QString installed,QString keypad,QString first,QString second){
        const int count=installed=="twoPdm"?2:installed=="true"?1:0;
        const int keys=keypad=="twoKeypads"?2:keypad=="installed"?1:0;
        if(pdmRoots->size()==count && canKeys->size()==(keys?keys+1:0)){
            if(keys)syncPadPages(0,first);
            if(keys==2)syncPadPages(1,second);
            return;
        }
        auto *current=tuneTree->currentItem();
        auto *top=current;
        while(top && top->parent())top=top->parent();
        if(current && (pdmRoots->contains(top) || canKeys->contains(current) || canKeys->contains(current->parent())))
            tuneTree->setCurrentItem(canRoot->child(1));
        if(auto *window=drafts->value("pdm").data()){
            if(auto *editor=dynamic_cast<tunuino::TnDraft*>(window->widget()))editor->selectPage(0);
            window->setWindowTitle("CAN Modules");
        }
        while(!pdmRoots->isEmpty())delete pdmRoots->takeLast();
        while(!canKeys->isEmpty())delete canKeys->takeLast();
        for(int i=0;i<count;++i){
            auto *root=new QTreeWidgetItem(QStringList{QString("PDM %1").arg(i+1)});
            root->setFont(0,canRoot->font(0));
            tuneTree->insertTopLevelItem(tuneTree->indexOfTopLevelItem(canRoot)+1+i,root);
            pdmRoots->append(root);
            const auto view=QString("pdmView%1").arg(i+1);
            const auto device=QString("PDM%1 ").arg(i+1);
            const auto folder=[&](QTreeWidgetItem *parent,QString title){
                auto *child=new QTreeWidgetItem(parent,QStringList{title});
                child->setFont(0,root->font(0));
                return child;
            };
            const auto link=[&](QTreeWidgetItem *parent,QString title,QString suffix){
                draftLink(parent,title,"pdm");
                parent->child(parent->childCount()-1)->setData(0,Qt::UserRole+12,view+suffix);
            };
            link(root,"PDM Version","Version");
            link(root,"PDM Settings","Settings");
            auto *outputs=folder(root,"PDM Outputs");
            link(outputs,"Output functions","Functions");
            link(outputs,"Output settings","Faults");
            link(outputs,"Output default states","Defaults");
            link(outputs,"Output 3-8 modes","Modes");
            const auto series=[&](QTreeWidgetItem *parent,QString name,QString label,QString suffix,int size){
                auto *node=folder(parent,name);
                for(int j=1;j<=size;++j)link(node,label+QString::number(j),suffix+QString::number(j));
            };
            series(root,"PDM Inputs","Input ","Input",7);
            auto *advanced=folder(root,"PDM Advanced");
            series(advanced,"PDM Internal outputs","PDM Internal Output ","Internal",10);
            series(advanced,"PDM CAN Inputs",device+"CAN input value ","Rx",12);
            series(advanced,"PDM CAN Outputs",device+"CAN Output ","Tx",6);
            series(advanced,"PDM Bit Builder channels","PDM Bit Builder ","Bits",6);
            link(root,device+"Error codes","Errors");
        }
        for(int i=0;i<keys;++i){
            pdmLink(canRoot,QString("Keypad %1 settings").arg(i+1),9+i);
            canKeys->append(canRoot->child(canRoot->childCount()-1));
            syncPadPages(i,i?second:first);
        }
        if(keys){
            pdmLink(canRoot,"Keypad Setup",11);
            canKeys->append(canRoot->child(canRoot->childCount()-1));
        }
    };
    auto *home=new QWidget(workspace->viewport());
    home->setObjectName("StartPage");
    home->setStyleSheet("#StartPage{background:black;} #StartPage QLabel{color:#f4f4f4;background:black;font:9pt 'Segoe UI';}"
        "#StartPage QComboBox{background:#f4f4f4;color:#101010;border:1px solid #ccc;padding:3px 6px;min-width:176px;}"
        "#StartPage QComboBox QAbstractItemView{background:white;color:black;selection-background-color:#97171a;selection-color:white;}"
        "#StartPage QPushButton{padding:4px 10px;background:#282828;color:white;border:1px solid #777;}"
        "#StartPage QPushButton:enabled{background:#881317;border-color:#cc3131;}"
        "#StartPage QPushButton:disabled{color:#aaa;}");
    auto *form=new QGridLayout(home);
    form->setContentsMargins(10,8,10,8);form->setHorizontalSpacing(10);form->setVerticalSpacing(6);
    auto *startInfo=new QLabel(home);startInfo->setObjectName("StartInfo");
    form->addWidget(startInfo,0,0,1,3);
    auto *boardLabel=new QLabel(home);
    auto *homeChoice=new QComboBox(home);homeChoice->setObjectName("startEcuChoice");
    for(int n=0;n<pickerChoice->count();++n)homeChoice->addItem(pickerChoice->itemText(n),pickerChoice->itemData(n));
    auto *homeApply=new QPushButton(home);homeApply->setObjectName("startEcuApply");
    form->addWidget(boardLabel,1,0);form->addWidget(homeChoice,1,1);form->addWidget(homeApply,1,2);
    auto *homeState=new QLabel(home);form->addWidget(homeState,2,0,1,3);
    auto *homePinout=new QPushButton(home);homePinout->setObjectName("startPinout");
    form->addWidget(homePinout,3,1);
    auto *homeBack=new QPushButton(home);form->addWidget(homeBack,3,2);
    home->move(6,7);
    const auto refreshStart=[=]{
        const bool pt=consoleWords->code=="pt", de=consoleWords->code=="de";
        const QString board=ecuSelection->selected();
        const bool valid=ecuSelection->proteus() && *ecuOnline && ecuIdentity->size()==32;
        const QString fw=valid?QString("%1.%2.%3").arg(quint8(ecuIdentity->at(13))).arg(quint8(ecuIdentity->at(14))).arg(quint8(ecuIdentity->at(15))):"-";
        startInfo->setText(QString("Tunuino Console   %1\nFirmware   %2\nHardware   %3\n").arg(QStringLiteral(TUNUINO_CONSOLE_VERSION),fw,valid?"Proteus F427 v0.7":"-"));
        boardLabel->setText(pt?"Tipo de ECU":de?"ECU-Typ":"ECU type");
        homeChoice->setAccessibleName(boardLabel->text());
        homeChoice->setItemText(0,uiText("Select ECU"));
        {QSignalBlocker guard(homeChoice);homeChoice->setCurrentIndex(pickerChoice->currentIndex());}
        homeApply->setText(pickerApply->text());homeApply->setEnabled(pickerApply->isEnabled());
        homeState->setText(board.isEmpty()?uiText("Select ECU"):(pt?"Ativa: ":de?"Aktiv: ":"Active: ")+board+"   /   "+connectionBadge->text());
        homePinout->setText(uiText(board=="UAefi"?"UAefi Pinout":"Proteus Pinout"));
        homePinout->setVisible(!board.isEmpty());homePinout->setEnabled(board==homeChoice->currentData().toString());
        homeBack->setText(uiText("Close"));homeBack->setVisible(!board.isEmpty() && workspace->activeSubWindow()!=nullptr);
        home->adjustSize();
    };
    connect(homeChoice,&QComboBox::currentIndexChanged,this,[=](int index){
        pickerChoice->setCurrentIndex(index);refreshStart();
    });
    connect(pickerChoice,&QComboBox::currentIndexChanged,this,refreshStart);
    connect(homeApply,&QPushButton::clicked,pickerApply,&QPushButton::click);
    connect(homeBack,&QPushButton::clicked,home,&QWidget::hide);
    connect(homePinout,&QPushButton::clicked,this,[=]{
        if(!ecuSelection->selected().isEmpty() && *parameterNavigation)
            (*parameterNavigation)(ecuSelection->proteus()?"io.configuration":"io.uaefi.pinout");
        home->hide();
    });
    connect(workspace,&QMdiArea::subWindowActivated,home,[=](QMdiSubWindow *w){
        const bool startOnly=ecuSelection->selected().isEmpty();
        home->setVisible(startOnly || !w);
        if(startOnly || !w){refreshStart();home->raise();}
        if(w && w->widget()!=firmwarePage && firmwarePage->isVisible())
            if(auto *page=qobject_cast<QMdiSubWindow*>(firmwarePage->parentWidget()))page->hide();
    });
    connect(diagTimer,&QTimer::timeout,home,[=]{if(home->isVisible())refreshStart();});
    refreshStart();
    home->setVisible(!workspace->activeSubWindow());
    const auto tuneAvailability=[=]{
        for(QTreeWidgetItemIterator it(tuneTree);*it;++it){
            auto *item=*it;
            if(item==tuneStart || item->childCount() || item->data(0,Qt::UserRole+8).toBool())continue;
            const bool missing=item->data(0,Qt::UserRole+7).toBool() || !item->data(0,Qt::UserRole).isValid();
            item->setDisabled(missing);
            item->setToolTip(0,missing?uiText("Unavailable in this version"):
                ecuSelection->proteus()?QString():uiText("Select ECU"));
        }
    };
    const auto launchTunePage=[=](QTreeWidgetItem *entry,int){
        if(!entry || entry->isDisabled())return;
        if(entry==preferencesEntry){panelOptions->trigger();return;}
        if(entry==consoleUpdate){checkUpdates->trigger();return;}
        if(entry==manualUpdate && ecuSelection->proteus()){openFirmware->trigger();return;}
        const bool folder=entry->childCount() && entry->data(0,Qt::UserRole+9).toString()!="pdm";
        if(entry==tuneStart || (!folder && !ecuSelection->proteus())){
            if(firmwarePage->isVisible())
                if(auto *page=qobject_cast<QMdiSubWindow*>(firmwarePage->parentWidget()))page->hide();
            refreshStart();home->show();home->raise();homeChoice->setFocus();return;
        }
        if(!folder)home->hide();
        if(folder){entry->setExpanded(!entry->isExpanded());return;}
        if(entry->parent()==canToolsRoot){
            canTools->setCurrentIndex(canToolsRoot->indexOfChild(entry));
            showTool(canToolsWindow);return;
        }
        const auto draftId=entry->data(0,Qt::UserRole+9).toString();
        if(!draftId.isEmpty()){
            auto &draft=(*drafts)[draftId];
            if(!draft){
                auto *editor=new tunuino::TnDraft(draftId,consoleWords->code);
                if(draftId=="pdm"){
                    auto *installed=editor->findChild<QComboBox*>("f4_pdmInstalled");
                    auto *keys=editor->findChild<QComboBox*>("f4_moduleKeypad");
                    auto *first=editor->findChild<QComboBox*>("f4_canKeypad1Type");
                    auto *second=editor->findChild<QComboBox*>("f4_canKeypad2Type");
                    auto update=[=]{(*syncPdm)(installed->currentData().toString(),keys->currentData().toString(),
                                              first->currentData().toString(),second->currentData().toString());};
                    connect(first,&QComboBox::currentIndexChanged,tuneTree,update);
                    connect(second,&QComboBox::currentIndexChanged,tuneTree,update);
                    connect(installed,&QComboBox::currentIndexChanged,tuneTree,update);
                    connect(keys,&QComboBox::currentIndexChanged,tuneTree,update);
                }
                if(draftId=="protocols"){
                    auto *drive=editor->findChild<QComboBox*>("f4_protoDrive");
                    connect(drive,&QComboBox::currentIndexChanged,tuneTree,[=]{(*syncDrive)(drive->currentData().toString());});
                }
                editor->loadProject(*storedControls);
                draft=toolWindow(editor,uiText(entry->text(0))+" • Offline");
            }
            if(draftId=="rx" || draftId=="tx" || draftId=="wheel" || draftId=="dsg" || draftId=="dct" || draftId=="hp8"){
                draft->setWindowTitle(entry->text(0));
                if(auto *editor=dynamic_cast<tunuino::TnDraft*>(draft->widget()))
                    editor->selectPage(entry->data(0,Qt::UserRole+10).toInt());
            }
            if(draftId=="pdm"){
                draft->setWindowTitle(entry->text(0));
                if(auto *editor=dynamic_cast<tunuino::TnDraft*>(draft->widget())){
                    const auto view=entry->data(0,Qt::UserRole+12).toString();
                    if(view.isEmpty())editor->selectPage(entry->data(0,Qt::UserRole+10).toInt());
                    else editor->selectPdmView(view);
                }
            }
            showTool(draft.data());
            return;
        }
        auto *source=findPage(entry->data(0,Qt::UserRole).toString());
        if(source && !source->isDisabled() && ecuSelection->proteus())openNavigationPage(source,0);
    };
    graphLog->powerCurveLabel=[=]()->QString{
        return consoleWords->code=="pt"?QStringLiteral("Importar seleção para gestão de potência"):
            consoleWords->code=="de"?QStringLiteral("Auswahl in Leistungsregelung importieren"):
            QStringLiteral("Import selection into Power management");
    };
    graphLog->importPowerCurve=[=]{
        if(!ecuSelection->proteus())return;
        const double start=graphLog->view().selectionBegin,end=graphLog->view().selectionEnd;
        launchTunePage(powerEntry,0);
        auto page=drafts->value("power");
        if(!page)return;
        tuneTree->setCurrentItem(powerEntry);
        if(auto *editor=dynamic_cast<tunuino::TnDraft*>(page->widget()))
            editor->importLog(graphLog->samples(),start,end,true);
    };
    connect(tuneTree,&QTreeWidget::itemClicked,this,launchTunePage);
    connect(tuneTree,&QTreeWidget::customContextMenuRequested,this,[=](const QPoint &pos){
        if(auto *entry=tuneTree->itemAt(pos))pinMenu(tuneTree->viewport(),pos,entry->data(0,Qt::UserRole).toString());
    });
    auto *tunePin=new QAction(tuneTree);
    tunePin->setShortcut(QKeySequence("Ctrl+D"));
    tunePin->setShortcutContext(Qt::WidgetShortcut);
    tuneTree->addAction(tunePin);
    connect(tunePin,&QAction::triggered,this,[=]{
        if(auto *entry=tuneTree->currentItem())togglePin(entry->data(0,Qt::UserRole).toString());
    });
    auto *tuneEnter=new QAction(tuneTree);
    tuneEnter->setShortcut(QKeySequence(Qt::Key_Return));
    tuneEnter->setShortcutContext(Qt::WidgetShortcut);
    tuneTree->addAction(tuneEnter);
    connect(tuneEnter,&QAction::triggered,this,[=]{launchTunePage(tuneTree->currentItem(),0);});

    // Keep live data visible while editing a page. Use only validated Console readings.
    auto *stripDock=new QDockWidget("Live",this);
    stripDock->setObjectName("LiveSummaryDock");
    auto *stripTitle=new QWidget(stripDock);
    stripTitle->setFixedHeight(1);
    stripDock->setTitleBarWidget(stripTitle);
    stripDock->setFeatures(QDockWidget::DockWidgetClosable);
    auto *stripBody=new QWidget(stripDock);
    stripBody->setObjectName("LiveSummary");
    stripBody->setStyleSheet("#LiveSummary{background:#141414;border:1px solid #a72525;border-radius:4px;} QLabel{background:transparent;}");
    auto *stripLayout=new QHBoxLayout(stripBody);
    stripLayout->setContentsMargins(6,3,6,3);
    stripLayout->setSpacing(4);
    QList<QLabel*> summaryValues;
    for(const auto &name:QStringList{"RPM","TPS","MAP","Lambda","CLT","IAT","Battery"}){
        auto *column=new QVBoxLayout;
        column->setSpacing(0);
        auto *caption=new QLabel(name,stripBody);
        caption->setStyleSheet("color:#e0e0e0;font-size:8pt;");
        auto *value=new QLabel("-",stripBody);
        value->setObjectName("summary_"+name);
        value->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        value->setStyleSheet("color:white;font:600 11pt 'Segoe UI';");
        column->addWidget(caption);column->addWidget(value);
        stripLayout->addLayout(column,1);
        summaryValues.append(value);
    }
    // A compact data panel above the live instruments, using the existing session only.
    auto *lowerPanel=new QWidget(stripDock);
    lowerPanel->setObjectName("TelemetryShelf");
    auto *lowerLayout=new QVBoxLayout(lowerPanel);
    lowerLayout->setSpacing(2);
    lowerLayout->setContentsMargins(5,0,5,0);
    auto *liveStrip=new QWidget(lowerPanel);
    auto *liveActions=new QHBoxLayout(liveStrip);
    liveActions->setSpacing(2);liveActions->setContentsMargins(0,0,0,0);
    auto *logPage=new QPushButton(liveStrip);
    auto *livePage=new QPushButton(liveStrip);
    auto *pinPage=new QPushButton(liveStrip);
    auto *dataFilter=new QLineEdit(liveStrip);
    dataFilter->setObjectName("channelFilter");
    dataFilter->setClearButtonEnabled(true);
    dataFilter->setFixedWidth(152);
    dataFilter->setStyleSheet("background:#333;color:white;padding:2px;border:1px solid #555;");
    for(auto *b:{logPage,livePage,pinPage}){
        b->setStyleSheet("QPushButton{font-size:8pt;padding:2px 8px;background:#1a1a1a;border:1px solid #373737;}"
                         "QPushButton:hover,QPushButton:checked{border:1px solid #b42121;color:white;}");
        liveActions->addWidget(b);
    }
    livePage->setCheckable(true);livePage->setChecked(true);
    liveActions->addSpacing(8);liveActions->addWidget(dataFilter);liveActions->addStretch();
    auto *gridHost=new QWidget(lowerPanel);
    gridHost->setObjectName("TelemetryGrid");
    gridHost->setStyleSheet("#TelemetryGrid{background:#181818;border:1px solid #ae1717;border-radius:4px;}"
        "QLabel{background:transparent;color:#eee;font-size:9pt;}");
    auto *dataGrid=new QGridLayout(gridHost);
    dataGrid->setContentsMargins(9,4,9,5);dataGrid->setHorizontalSpacing(14);dataGrid->setVerticalSpacing(1);
    const QStringList columnTitles{"Engine","Inputs","ECU","Diagnostics"};
    const QStringList metrics{"RPM","MAP","Lambda","TPS","CLT","IAT","Battery","Firmware","USB","ADC","Trigger","Errors"};
    QList<QLabel*> dataCells;
    for(int col=0;col<4;++col){
        auto *caption=new QLabel(columnTitles[col],gridHost);
        caption->setStyleSheet("color:#ffe445;font-weight:bold;");
        dataGrid->addWidget(caption,0,col);dataGrid->setColumnStretch(col,1);
        for(int row=0;row<3;++row){
            auto *cell=new QLabel(gridHost);
            cell->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            dataCells.append(cell);dataGrid->addWidget(cell,row+1,col);
        }
    }
    lowerLayout->addWidget(liveStrip);
    lowerLayout->addWidget(gridHost);
    auto *desktopBar=findChild<QTabBar*>("desktopTabs");
    if(desktopBar){
        desktopBar->setParent(lowerPanel);
        desktopBar->show();
        desktopBar->setStyleSheet("QTabBar{background:black;}QTabBar::tab{background:#181818;color:white;padding:2px 10px;border:1px solid #333;}"
                                  "QTabBar::tab:selected{border:1px solid #bb2222;background:#201414;}");
        auto *desktopRow=new QHBoxLayout;
        desktopRow->addWidget(desktopBar);desktopRow->addStretch();
        lowerLayout->addLayout(desktopRow);
    }
    lowerLayout->addWidget(stripBody);
    stripDock->setWidget(lowerPanel);
    connect(logPage,&QPushButton::clicked,graphLogAction,&QAction::trigger);
    connect(pinPage,&QPushButton::clicked,pinMode,&QPushButton::click);
    connect(livePage,&QPushButton::toggled,gridHost,&QWidget::setVisible);
    connect(livePage,&QPushButton::toggled,dataFilter,&QWidget::setVisible);


    addDockWidget(Qt::BottomDockWidgetArea,stripDock);
    windowMenu->addAction(stripDock->toggleViewAction());
    stripDock->toggleViewAction()->setEnabled(true);
    setCorner(Qt::BottomLeftCorner,Qt::BottomDockWidgetArea);
    const auto panelReading=[=](int index)->QString{
        const auto raw=liveReadings->at(index)->text();
        bool ok=false;
        double n=raw.section(' ',0,0).toDouble(&ok);
        if(!ok)return raw;
        if((index==4 || index==5) && raw.endsWith(" C") && gridHost->property("temperature").toString()=="F")
            return QString::number(n*1.8+32,'f',1)+QStringLiteral(" F");
        if(index==2 && raw.endsWith(" kPa")){
            const auto unit=gridHost->property("pressure").toString();
            if(unit=="bar")return QString::number(n/100,'f',3)+" bar";
            if(unit=="psi")return QString::number(n*0.145037738,'f',2)+" psi";
        }
        return raw;
    };
    const auto refreshSummary=[=]{
        const bool current=ecuSelection->proteus() && *ecuOnline && sampleAge->isValid() && sampleAge->elapsed()<3000;
        for(int i=0;i<summaryValues.size();++i){
            const auto v=current?panelReading(i):QString();
            const bool valid=!v.isEmpty() && v!="Unavailable" && v!="No telemetry";
            summaryValues[i]->setText(valid?v:QString::fromUtf8(u8"\u2014"));
            summaryValues[i]->setToolTip(valid?v:uiText("Unavailable"));
        }
    };
    connect(diagTimer,&QTimer::timeout,this,refreshSummary);
    const auto updateShelf=[=]{
        const bool fresh=ecuSelection->proteus() && *ecuOnline && sampleAge->isValid() && sampleAge->elapsed()<3000;
        const QString dash=QString::fromUtf8(u8"\u2014");
        const int order[]={0,2,3,1,4,5,6};
        for(int i=0;i<metrics.size();++i){
            QString value=dash;
            if(fresh && i<7)value=panelReading(order[i]);
            if(fresh && i==7 && ecuIdentity->size()==32)
                value=QString("%1.%2.%3").arg(quint8(ecuIdentity->at(13))).arg(quint8(ecuIdentity->at(14))).arg(quint8(ecuIdentity->at(15)));
            if(i==8)value=connectionBadge->text();
            if(fresh && i>=9)value=runtimeFlags->value(i-9,dash);
            if(value=="Unavailable" || value=="No telemetry")value=dash;
            auto *cell=dataCells[i];
            const auto title=uiText(metrics[i]);
            const auto query=dataFilter->text().trimmed();
            cell->setText(title+"    "+value);
            cell->setToolTip(cell->text());
            cell->setVisible(title.contains(query,Qt::CaseInsensitive)||metrics[i].contains(query,Qt::CaseInsensitive));
        }
    };
    connect(diagTimer,&QTimer::timeout,this,updateShelf);
    connect(dataFilter,&QLineEdit::textChanged,this,updateShelf);
    updateShelf();
    auto tuningPreferred=QSharedPointer<bool>::create(QSettings().value("interface/tuningIndex",true).toBool());
    auto useShortcuts=QSharedPointer<bool>::create(QSettings().value("interface/showShortcuts",false).toBool());
    auto preferQuick=QSharedPointer<bool>::create(QSettings().value("interface/quickSetup",true).toBool());
    const auto updateNavMode=[=]{
        const bool proteus=ecuSelection->proteus();
        const bool tuning=(*tuningPreferred || ecuSelection->selected().isEmpty()) && ecuSelection->selected()!="UAefi" && navigationSearch->text().trimmed().isEmpty();
        const bool pinned=!tuning && proteus && *useShortcuts && navigationSearch->text().trimmed().isEmpty();
        const bool quick=!tuning && !pinned && proteus && *preferQuick && navigationSearch->text().trimmed().isEmpty();
        tuneTree->setVisible(tuning);
        modeStrip->setVisible(proteus || ecuSelection->selected().isEmpty());
        pinMode->setEnabled(proteus);quickMode->setEnabled(proteus);fullMode->setEnabled(proteus);
        tuneAvailability();
        (tuning?tuneMode:pinned?pinMode:quick?quickMode:fullMode)->setChecked(true);
        shortcutPanel->setVisible(pinned);
        logPage->setEnabled(proteus);pinPage->setEnabled(proteus);
        navigationTree->setVisible(!tuning && !quick && !pinned);
        quickScroll->setVisible(quick);
        refreshQuickValues();
    };
    const auto setTuning=[=](bool enabled){
        *tuningPreferred=enabled;
        QSettings().setValue("interface/tuningIndex",enabled);
    };
    connect(tuneMode,&QPushButton::clicked,this,[=]{
        setTuning(true);
        navigationSearch->clear();
        updateNavMode();
    });
    const auto chooseMode=[=](bool quick){
        setTuning(false);
        *useShortcuts=false;
        QSettings().setValue("interface/showShortcuts",false);
        *preferQuick=quick;
        QSettings().setValue("interface/quickSetup",quick);
        if(quick)navigationSearch->clear();
        updateNavMode();
    };
    connect(pinMode,&QPushButton::clicked,this,[=]{
        setTuning(false);
        *useShortcuts=true;
        QSettings().setValue("interface/showShortcuts",true);
        navigationSearch->clear();
        renderPins();
        updateNavMode();
    });
    connect(quickMode,&QPushButton::clicked,this,[=]{chooseMode(true);});
    connect(fullMode,&QPushButton::clicked,this,[=]{chooseMode(false);});
    connect(navigationSearch,&QLineEdit::textChanged,this,updateNavMode);
    connect(diagTimer,&QTimer::timeout,this,refreshQuickValues);
    const auto translateQuick=[=]{
        pinPage->setText(uiText("Shortcuts"));
        quickView->setText(uiText("Quick"));
        fullView->setText(uiText("Full"));
        dataFilter->setPlaceholderText(consoleWords->code=="pt"?"Procurar valor":consoleWords->code=="de"?"Wert suchen":"Search value");
        tuneMode->setText(uiText("ECU Tuning"));
        tuneTree->viewport()->update();
        tuneTree->doItemsLayout();
        tuneAvailability();
        refreshSummary();
        pinMode->setText(uiText("Shortcuts"));
        shortcutHint->setText(uiText("Right-click a page in Full or press Ctrl+D to add a shortcut."));
        livePage->setText(uiText("Real time"));
        logPage->setText(uiText("Logger"));
        renderPins();
        quickMode->setText(uiText("Quick"));
        fullMode->setText(uiText("Full"));
        for(auto *label:quickBody->findChildren<QLabel*>())
            label->setText(uiText(label->property("quickLabel").toString()));
        for(auto *button:quickBody->findChildren<QPushButton*>()){
            const auto title=uiText(button->property("quickLabel").toString());
            button->setText(title);
            button->setToolTip(title);
        }
        refreshQuickValues();
    };
    const auto enforceEcuSelection=[=] {
        updateNavMode();
        setProperty("selectedEcu",ecuSelection->selected());
        session->setTargetAllowed(ecuSelection->proteus());
        proteusItem->setDisabled(!ecuSelection->proteus());
        uaefiItem->setDisabled(ecuSelection->selected()!="UAefi");
        for(int i=1;i<navigationTree->topLevelItemCount();++i)navigationTree->topLevelItem(i)->setDisabled(!ecuSelection->proteus());
        const bool uaefi=ecuSelection->selected()=="UAefi";
        sensorsCategory->setDisabled(ecuSelection->selected().isEmpty());
        for(int i=0;i<sensorsCategory->childCount();++i) {
            auto *item=sensorsCategory->child(i);
            item->setHidden(uaefi && item!=switchItem);
        }
        protection->setDisabled(ecuSelection->selected().isEmpty());
        outputs->setDisabled(ecuSelection->selected().isEmpty());
        for (int i=0;i<outputs->childCount();++i) {
            auto *item=outputs->child(i);
            item->setHidden((item->data(0,Qt::UserRole+2)=="UAefi" && !uaefi) ||
                            (uaefi && item->data(0,Qt::UserRole+1)=="outputs.pwm"));
        }
        for(auto *window:workspace->subWindowList()) {
            const bool allowed=(window==uaefiWindow || window==uaefiOutputWindow || window==uaefiOilWindow || window==uaefiSwitchWindow)?ecuSelection->selected()=="UAefi":ecuSelection->proteus();
            window->setEnabled(allowed);if(!allowed&&!window->isHidden())window->hide();
        }
        toolsMenu->menuAction()->setEnabled(ecuSelection->proteus());
        ecuMenu->menuAction()->setEnabled(ecuSelection->proteus());
        compareAction->setEnabled(ecuSelection->proteus());
        updateWriteAvailability();
        if(!ecuSelection->proteus())connectionStatus_->setText(ecuSelection->selected().isEmpty()?tr("OFFLINE | Select ECU first"):tr("OFFLINE | UAefi selected — project editing"));
    };
    ecuSelection->mayChange=mapProject->canUse;
    ecuSelection->changed=[=]{updateEcuPicker();enforceEcuSelection();refreshStart();home->show();home->raise();};
    auto enforcing=QSharedPointer<bool>::create(false);
    connect(workspace,&QMdiArea::subWindowActivated,this,[=](QMdiSubWindow*){if(*enforcing)return;*enforcing=true;enforceEcuSelection();*enforcing=false;});
    enforceEcuSelection();
    // Change presentation without reconstructing the session or the editors.
    auto *languageMenu=helpMenu->addMenu("Language");
    languageMenu->setObjectName("ConsoleLanguage");
    auto *languages=new QActionGroup(languageMenu);
    languages->setExclusive(true);
    auto *commandBar=new QWidget(menuBar());
    commandBar->setObjectName("consoleCommandBar");
    auto *rowCommands=new QHBoxLayout(commandBar);
    rowCommands->setContentsMargins(5,2,4,2);
    rowCommands->setSpacing(3);
    const auto commandIcon=[](int kind){
        QPixmap pix(56,56);pix.fill(Qt::transparent);
        QPainter p(&pix);p.scale(2,2);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        const auto box=[&](int x,int y,int w,int h,const char *color){
            p.fillRect(x,y,w,h,QColor(color));
        };
        if(kind==0){
            p.setBrush(QColor("#73777b"));p.drawEllipse(2,2,24,24);
            p.setBrush(Qt::white);
            p.drawPolygon(QPolygonF{QPointF(16,3),{6,16},{13,16},{11,25},{22,11},{15,11}});
        }else if(kind==1){
            box(2,5,11,7,"#ffaf19");box(2,8,24,16,"#ed9514");box(2,10,24,12,"#ffcf33");
        }else if(kind==2){
            box(3,3,22,22,"#8d929c");box(7,3,14,9,"#dce4ec");box(8,16,12,9,"#333941");box(15,18,3,6,"#eeeef1");
        }else if(kind==3){
            box(2,4,12,20,"#c64e63");box(14,4,12,20,"#488bda");
            QFont f("Segoe UI");f.setBold(true);f.setPixelSize(11);p.setFont(f);p.setPen(Qt::white);
            p.drawText(QRect(2,4,12,20),Qt::AlignCenter,"A");p.drawText(QRect(14,4,12,20),Qt::AlignCenter,"B");
        }else{
            p.setBrush(QColor("#279ed8"));p.drawEllipse(3,3,22,22);
            p.setBrush(Qt::white);p.drawPolygon(QPolygonF{QPointF(11,7),{22,14},{11,21}});
        }
        p.end();pix.setDevicePixelRatio(2);return QIcon(pix);
    };
    const auto command=[=](const char *id,int kind,QAction *action){
        auto *b=new QToolButton(commandBar);
        b->setObjectName(id);
        b->setAutoRaise(true);
        b->setStyleSheet("QToolButton{background:transparent;border:1px solid transparent;border-radius:4px;color:white;}QToolButton:hover{background:#353535;border-color:#777;} QToolButton:checked{background:#16432e;} QToolButton::menu-indicator{image:none;}");
        b->setFixedSize(32,32);
        if(action){
            b->setEnabled(action->isEnabled());
            connect(action,&QAction::changed,b,[=]{b->setEnabled(action->isEnabled());});
            connect(b,&QToolButton::clicked,action,&QAction::trigger);
        }
        if(kind>=0)b->setIcon(commandIcon(kind));
        b->setIconSize(QSize(26,26));rowCommands->addWidget(b);
        return b;
    };
    auto *onlineSwitch=command("onlineSwitch",0,nullptr);
    onlineSwitch->setCheckable(true);onlineSwitch->setChecked(true);
    connect(onlineSwitch,&QToolButton::clicked,this,[=](bool enabled){
        if(!enabled && (writer->busy() || *writePending || *readBusy || *validationPending || *toolBusy || property("mapWriteBusy").toBool())){
            onlineSwitch->setChecked(true);
            statusBar()->showMessage(uiText("Finish the current operation first"),5000);return;
        }
        *allowAutoConnect=enabled;
        if(!enabled && session->isOpen())session->close();
        if(enabled && !ecuSelection->proteus()){
            refreshStart();home->show();home->raise();homeChoice->setFocus();
        }
    });
    auto *openButton=command("commandOpen",1,openProject);
    auto *saveButton=command("commandSave",2,saveProject);
    auto *compareButton=command("commandCompare",3,compareAction);
    rowCommands->addSpacing(10);
    auto *logsButton=command("commandLogs",4,nullptr);
    connect(logsButton,&QToolButton::clicked,this,[=]{
        if(!ecuSelection->proteus()){
            refreshStart();home->show();home->raise();homeChoice->setFocus();
            statusBar()->showMessage(uiText("Select ECU"),5000);return;
        }
        home->hide();
        graphLogAction->trigger();
        if(auto *loadLog=graphLog->findChild<QAction*>("logOpen"))loadLog->trigger();
    });
    rowCommands->addSpacing(44);
    connectionBadge->setMinimumWidth(180);
    rowCommands->addWidget(connectionBadge);
    // Keep the command shortcuts independent of the retired drop-down menus.
    for(auto *group:{fileMenu,editMenu,helpMenu})
        for(auto *action:group->actions())
            if(!action->shortcut().isEmpty())addAction(action);
    auto *helpButton=command("commandHelp",-1,nullptr);
    helpButton->setText("?");
    helpButton->setStyleSheet("QToolButton{background:#b22125;color:white;border-radius:13px;font-weight:bold;}QToolButton::menu-indicator{image:none;}");
    helpButton->setFixedSize(26,26);
    connect(helpButton,&QToolButton::clicked,findChild<QAction*>("generalHelp"),&QAction::trigger);
    menuBar()->setMinimumHeight(38);
    menuBar()->setCornerWidget(commandBar,Qt::TopLeftCorner);
    const auto labelCommands=[=]{
        const auto label=[](QToolButton *button,const QString &title){
            button->setAccessibleName(title);button->setToolTip(title);
        };
        label(onlineSwitch,uiText("Autoconnect / Work online"));
        label(openButton,openProject->text());label(saveButton,saveProject->text());
        label(compareButton,compareAction->text());label(logsButton,uiText("Open log files"));
        label(helpButton,uiText("Help"));
    };
    const auto applyLanguage=[=]{
        translateQuick();
        refreshStart();
        for(auto *action:findChildren<QAction*>()){
            if(!action->property("tunuinoSourceLabel").isValid()){
                if(!consoleWords->labels.contains(action->text()))continue;
                action->setProperty("tunuinoSourceLabel",action->text());
            }
            action->setText(uiText(action->property("tunuinoSourceLabel").toString()));
        }
        labelCommands();
        navigationSearch->setPlaceholderText(uiText("Search settings..."));
        navigationTree->viewport()->update();
        navigationTree->doItemsLayout();
        updateEcuPicker();
        diagnostics->setWindowTitle(uiText("Proteus | Connection and sensors"));
        copyReport->setText(uiText("Copy report"));
        closeReport->setText(uiText("Close"));
        if(!sampleAge->isValid())diagReport->setPlainText(uiText("No live sample. Select Proteus and connect the ECU over USB. Measurements are cleared when communication stops."));
        refreshDiagTitle();
    };
    for(const auto &code:QStringList{"en","pt","de"}){
        auto *choice=languageMenu->addAction(code=="pt"?QString::fromUtf8(u8"Portugu\u00eas"):code=="de"?QStringLiteral("Deutsch"):QStringLiteral("English"));
        choice->setObjectName("language_"+code);
        choice->setCheckable(true);
        languages->addAction(choice);
        choice->setChecked(consoleWords->code==code);
        connect(choice,&QAction::triggered,this,[=]{
            consoleWords->code=code;
            QSettings().setValue("interface/language",code);
            applyLanguage();
        });
    }
    const auto applyPanelOptions=[=]{
        QSettings prefs;
        const auto speed=prefs.value("panel/interval","500").toString();
        diagTimer->setInterval(speed=="250"?250:speed=="1000"?1000:500);
        const auto size=prefs.value("panel/text","10").toString();
        const int points=size=="9"?9:size=="11"?11:10;
        tuneTree->setStyleSheet(QString("QTreeWidget{background:#202020;color:white;font:%1pt 'Segoe UI';border:1px solid #bf2922;border-radius:4px;padding:3px;}"
            "QTreeWidget::item{padding:1px 3px;min-height:19px;} QTreeWidget::item:hover{background:#402020;}"
            "QTreeWidget::item:selected{background:#ce321c;color:white;} QTreeWidget::item:disabled{color:#969696;}").arg(points));
        gridHost->setStyleSheet(QString("#TelemetryGrid{background:#181818;border:1px solid #ae1717;border-radius:4px;}"
            "QLabel{background:transparent;color:#eee;font-size:%1pt;}").arg(points));
        gridHost->setProperty("pressure",prefs.value("panel/pressure","kPa"));
        gridHost->setProperty("temperature",prefs.value("panel/temperature","C"));
        refreshSummary();
        updateShelf();
    };
    applyPanelOptions();
    connect(panelOptions,&QAction::triggered,this,[=]{
        QDialog dialog(this);
        dialog.setObjectName("consolePreferences");
        dialog.setWindowTitle(uiText("Tunuino settings"));
        dialog.setMinimumWidth(470);
        dialog.setStyleSheet("QDialog{background:#181818;color:white;} QGroupBox{border:1px solid #cc3028;border-radius:5px;margin-top:10px;padding:12px 8px 6px;color:white;}"
            "QGroupBox::title{subcontrol-origin:margin;left:10px;padding:0 6px;background:#181818;}"
            "QLabel{color:white;} QComboBox{background:#eee;color:#161616;padding:3px;min-width:145px;} QComboBox QAbstractItemView{background:#eee;color:#161616;}");
        auto *layout=new QVBoxLayout(&dialog);
        const auto group=[&](QString title){
            auto *box=new QGroupBox(title,&dialog);
            layout->addWidget(box);
            auto *form=new QFormLayout(box);
            form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
            return form;
        };
        QMap<QString,QComboBox*> fields;
        QSettings prefs;
        const auto field=[&](QFormLayout *form,QString name,QString key,QStringList values,QStringList labels,QString current){
            auto *combo=new QComboBox(&dialog);
            combo->setObjectName("preference_"+key);
            for(int i=0;i<values.size();++i)combo->addItem(labels.value(i,values[i]),values[i]);
            combo->setCurrentIndex(qMax(0,combo->findData(current)));
            form->addRow(name,combo);
            fields.insert(key,combo);
        };
        auto *general=group(uiText("Tunuino settings"));
        field(general,uiText("Language"),"language",{"en","pt","de"},{"English",QString::fromUtf8(u8"Português"),"Deutsch"},consoleWords->code);
        field(general,uiText("Panel refresh"),"interval",{"250","500","1000"},{"250 ms","500 ms","1000 ms"},prefs.value("panel/interval","500").toString());
        field(general,uiText("Menu and live data text"),"text",{"9","10","11"},{"9 pt","10 pt","11 pt"},prefs.value("panel/text","10").toString());
        auto *feed=new QComboBox(&dialog);
        feed->setObjectName("consoleUpdateChannel");
        for(auto *action:channelGroup->actions()){
            feed->addItem(action->text());
            if(action->isChecked())feed->setCurrentIndex(feed->count()-1);
        }
        general->addRow(uiText("Update channel"),feed);
        auto *units=group(uiText("Live display units"));
        field(units,uiText("Temperature"),"temperature",{"C","F"},{QString::fromUtf8(u8"°C"),QString::fromUtf8(u8"°F")},gridHost->property("temperature").toString());
        field(units,uiText("Pressure"),"pressure",{"kPa","bar","psi"},{},gridHost->property("pressure").toString());
        auto *files=group(uiText("Preferences (XML)"));
        auto *read=new QPushButton(uiText("Import XML..."));
        auto *save=new QPushButton(uiText("Export XML..."));
        files->addRow(read,save);
        auto *status=new QLabel(&dialog);
        layout->addWidget(status);
        connect(save,&QPushButton::clicked,&dialog,[&]{
            auto path=QFileDialog::getSaveFileName(&dialog,save->text(),"Tunuino.xml","XML (*.xml)");
            if(path.isEmpty())return;
            QSaveFile out(path);
            status->setText(uiText("Cannot save preferences"));
            if(!out.open(QIODevice::WriteOnly))return;
            QXmlStreamWriter xml(&out);
            xml.writeStartDocument();
            xml.writeStartElement("TunuinoPanel");
            for(auto it=fields.cbegin();it!=fields.cend();++it)xml.writeAttribute(it.key(),it.value()->currentData().toString());
            xml.writeEndElement();xml.writeEndDocument();
            if(!xml.hasError() && out.commit())status->setText(uiText("Preferences saved"));
        });
        connect(read,&QPushButton::clicked,&dialog,[&]{
            const auto path=QFileDialog::getOpenFileName(&dialog,read->text(),QString(),"XML (*.xml)");
            if(path.isEmpty())return;
            QFile in(path);
            status->setText(uiText("Invalid preferences file"));
            if(!in.open(QIODevice::ReadOnly)||in.size()>8192)return;
            QXmlStreamReader xml(&in);
            QMap<QString,int> indices;
            while(!xml.atEnd()){
                xml.readNext();
                if(xml.isDTD() || (xml.isCharacters() && !xml.isWhitespace()))return;
                if(!xml.isStartElement())continue;
                if(!indices.isEmpty() || xml.name().toString()!="TunuinoPanel" || xml.attributes().size()!=fields.size())return;
                for(auto it=fields.cbegin();it!=fields.cend();++it){
                    int index=it.value()->findData(xml.attributes().value(it.key()).toString());
                    if(index<0)return;
                    indices.insert(it.key(),index);
                }
            }
            if(xml.hasError() || indices.size()!=fields.size())return;
            for(auto it=indices.cbegin();it!=indices.cend();++it)fields[it.key()]->setCurrentIndex(it.value());
            status->setText(uiText("Press Apply to confirm"));
        });
        auto *buttons=new QDialogButtonBox(&dialog);
        buttons->addButton(pickerApply->text(),QDialogButtonBox::AcceptRole);
        buttons->addButton(uiText("Cancel"),QDialogButtonBox::RejectRole);
        layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()!=QDialog::Accepted)return;
        if(auto *channel=channelGroup->actions().value(feed->currentIndex()))
            if(!channel->isChecked())channel->trigger();
        for(auto it=fields.cbegin();it!=fields.cend();++it)
            if(it.key()!="language")prefs.setValue("panel/"+it.key(),it.value()->currentData());
        if(auto *action=languageMenu->findChild<QAction*>("language_"+fields["language"]->currentData().toString()))action->trigger();
        applyPanelOptions();
    });
    if(startupProgress)startupProgress(96,"preferences");
    applyLanguage();
    const auto startOffline=[=]{
        if(!ecuSelection->selected().isEmpty() || *ecuOnline)return;
        for(auto *page:workspace->subWindowList())page->hide();
        workspace->setActiveSubWindow(nullptr);
        tuneTree->setCurrentItem(tuneStart);
        refreshStart();
        home->show();
        home->raise();
        homeChoice->setFocus();
    };
    startOffline();
    QTimer::singleShot(0,this,startOffline);
    autoConnection->start();
    statusBar()->showMessage(tr("Select the project ECU first. The other ECU remains locked."));
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (property("mapWriteBusy").toBool()||property("ecuToolBusy").toBool()) {
        statusBar()->showMessage(tr("Finish or stop the active ECU tool/write before closing the Console."));
        event->ignore();return;
    }
    if(!tunuino::enabledOption("noExitAsk",true)&&QMessageBox::question(this,tr("Exit"),tr("Are you sure you want to exit the application?"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){event->ignore();return;}
    if(!property("selectedEcu").toString().isEmpty()){
        if(auto *controller=dynamic_cast<tunuino::DesktopController*>(findChild<QObject*>("desktopController")))controller->store();
    }
    QMainWindow::closeEvent(event);
}
