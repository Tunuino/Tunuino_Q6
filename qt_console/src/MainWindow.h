#pragma once
#include <QMainWindow>
#include <functional>
class QLabel;
class QCloseEvent;
class MainWindow final : public QMainWindow {
public:
    using StartupProgress = std::function<void(int,const QString &)>;
    explicit MainWindow(QWidget *parent = nullptr, StartupProgress startupProgress = {});
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    QLabel *connectionStatus_;
};
