#pragma once

#include "LockerUiPort.h"

#include <QMainWindow>
#include <array>
#include <functional>

class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPropertyAnimation;
class QPushButton;
class QStackedWidget;
class QTimer;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    using ServiceFactory = std::function<std::unique_ptr<LockerUiPort>()>;
    explicit MainWindow(ServiceFactory factory = {}, QWidget *parent = nullptr);

private:
    enum class Mode { Delivery, Pickup };
    static constexpr int CellCount = 12;

    void buildUi();
    QWidget *buildDeliveryPage();
    QWidget *buildPickupPage();
    void setMode(Mode mode);
    void resetDemo();
    void seedDemo();
    void logDelivery(const QString &action, const QString &number, const QString &receiver, const LockerUiResult &result);
    void refresh();
    void refreshCells();
    void selectCell(int id);
    void startScan(int id);
    void scanStep();
    void stopScan();
    void stopCellAnimation();
    void animateCell(int id, bool opening);
    void deliver();
    void pickup();
    void showFeedback(const QString &text, const char *tone = "info");
    void appendLog(const QString &text);

    ServiceFactory factory_;
    std::unique_ptr<LockerUiPort> service_;
    std::array<QPushButton *, CellCount> cells_{};
    int selected_ = 0;
    std::array<LockerUiCell, CellCount> cellStates_{};
    Mode mode_ = Mode::Delivery;
    int scanTarget_ = 0;
    int scanning_ = 0;

    QLabel *total_ = nullptr;
    QLabel *free_ = nullptr;
    QLabel *occupied_ = nullptr;
    QLabel *percent_ = nullptr;
    QLabel *feedback_ = nullptr;
    QLabel *receipt_ = nullptr;
    QPushButton *deliveryMode_ = nullptr;
    QPushButton *pickupMode_ = nullptr;
    QPushButton *confirm_ = nullptr;
    QPushButton *open_ = nullptr;
    QPushButton *reset_ = nullptr;
    QLineEdit *number_ = nullptr;
    QLineEdit *receiver_ = nullptr;
    QLineEdit *code_ = nullptr;
    QListWidget *log_ = nullptr;
    QStackedWidget *pages_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QTimer *scanTimer_ = nullptr;
    QPropertyAnimation *usageAnimation_ = nullptr;
    QPropertyAnimation *cellAnimation_ = nullptr;
    QWidget *cellOverlay_ = nullptr;
};
