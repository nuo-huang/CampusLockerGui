#include "MainWindow.h"

#include <QButtonGroup>
#include <QDateTime>
#include <QEasingCurve>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QRandomGenerator>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>
#include <utility>

namespace {
const char *theme = R"QSS(
QWidget#surface, QScrollArea#viewportScroll, QWidget#qt_scrollarea_viewport { background: #F8FAFC; }
QWidget { color: #0F172A; font-size: 14px; }
QFrame#card { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }
QLabel#title { font-size: 26px; font-weight: bold; }
QLabel#section { font-size: 17px; font-weight: bold; }
QLabel#muted { color: #475569; }
QLabel#metric { font-size: 23px; font-weight: bold; }
QLabel#metric[tone="green"] { color: #047857; }
QLabel#metric[tone="amber"] { color: #B45309; }
QPushButton, QToolButton { background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 9px;
    padding: 7px 12px; font-weight: bold; }
QPushButton:hover, QToolButton:hover { background: #F1F5F9; }
QPushButton:focus, QToolButton:focus { border-color: #4F46E5; }
QPushButton:disabled { color: #64748B; background: #F1F5F9; }
QPushButton[role="mode"] { border-radius: 14px; font-size: 16px; min-height: 27px; }
QPushButton#deliveryMode:checked, QPushButton#confirm:enabled { color: white; background: #4F46E5; border-color: #4F46E5; }
QPushButton#pickupMode:checked, QPushButton#open:enabled { color: white; background: #059669; border-color: #059669; }
QPushButton#deliveryMode:checked:focus, QPushButton#confirm:enabled:focus { border-color: #1E1B4B; }
QPushButton#pickupMode:checked:focus, QPushButton#open:enabled:focus { border-color: #064E3B; }
QPushButton#cell { padding: 5px; border: 2px solid #6EE7B7; border-radius: 12px; background: #ECFDF5; color: #047857; font-weight: bold; }
QPushButton#cell[occupied="true"] { border-color: #FCD34D; background: #FFFBEB; color: #92400E; }
QPushButton#cell[available="false"] { border-color: #CBD5E1; background: #F1F5F9; color: #475569; }
QPushButton#cell:enabled:hover, QPushButton#cell:enabled:focus { border-color: #059669; }
QPushButton#cell[highlight="selected"] { border-color: #4F46E5; background: #EEF2FF; color: #3730A3; }
QPushButton#cell[highlight="scan"] { border-color: #0284C7; background: #E0F2FE; color: #075985; }
QLabel#cellOverlay { background: #4F46E5; color: white; border-radius: 9px; font-weight: bold; }
QLabel#cellOverlay[opening="true"] { background: #047857; }
QLabel#feedback, QLabel#receipt { padding: 9px; border-radius: 9px; background: #EFF6FF; color: #1E40AF; }
QLabel#feedback[tone="success"], QLabel#receipt { background: #DCFCE7; color: #166534; }
QLabel#feedback[tone="error"] { background: #FEE2E2; color: #991B1B; }
QLineEdit, QListWidget { background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 8px; padding: 5px; }
QLineEdit:focus, QListWidget:focus { border-color: #4F46E5; }
QLineEdit:disabled { color: #64748B; background: #F1F5F9; }
QListWidget::item { padding: 4px; }
QListWidget::item:selected { color: #312E81; background: #E0E7FF; }
QProgressBar { border: none; border-radius: 5px; background: #E2E8F0; }
QProgressBar::chunk { background: #4F46E5; border-radius: 5px; }
)QSS";

QLabel *label(const QString &text, const char *name = "")
{
    auto *widget = new QLabel(text);
    widget->setTextFormat(Qt::PlainText);
    widget->setObjectName(QString::fromLatin1(name));
    return widget;
}

QVBoxLayout *layoutFor(QWidget *widget, int margin = 14)
{
    auto *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(margin, margin, margin, margin);
    layout->setSpacing(8);
    return layout;
}

QFrame *card()
{
    auto *widget = new QFrame;
    widget->setObjectName(QStringLiteral("card"));
    return widget;
}

QString cellNumber(int id)
{
    return QStringLiteral("%1").arg(id, 2, 10, QLatin1Char('0'));
}

void repolish(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}
} // namespace

MainWindow::MainWindow(ServiceFactory factory, QWidget *parent)
    : QMainWindow(parent), factory_(std::move(factory))
{
    buildUi();
    setStyleSheet(QString::fromLatin1(theme));

    scanTimer_ = new QTimer(this);
    scanTimer_->setInterval(120);
    connect(scanTimer_, &QTimer::timeout, this, &MainWindow::scanStep);

    usageAnimation_ = new QPropertyAnimation(progress_, "value", this);
    usageAnimation_->setDuration(360);
    usageAnimation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(progress_, &QProgressBar::valueChanged, this, [this](int value) {
        percent_->setText(QStringLiteral("%1%").arg(value));
    });

    cellAnimation_ = new QPropertyAnimation(this);
    cellAnimation_->setPropertyName("geometry");
    cellAnimation_->setEasingCurve(QEasingCurve::InOutCubic);
    connect(cellAnimation_, &QPropertyAnimation::finished, this, &MainWindow::stopCellAnimation);
    resetDemo();
    seedDemo();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("校园智能快递柜"));
    resize(1120, 780);
    setMinimumSize(820, 560);
    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("viewportScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    setCentralWidget(scroll);
    auto *surface = new QWidget;
    surface->setObjectName(QStringLiteral("surface"));
    scroll->setWidget(surface);
    auto *root = layoutFor(surface, 20);
    root->setSpacing(12);

    auto *header = new QHBoxLayout;
    header->addWidget(label(QStringLiteral("校园智能快递柜"), "title"));
    header->addStretch();
    reset_ = new QPushButton(QStringLiteral("重置"));
    header->addWidget(reset_);
    root->addLayout(header);
    connect(reset_, &QPushButton::clicked, this, &MainWindow::resetDemo);

    auto *modes = new QHBoxLayout;
    auto *modeGroup = new QButtonGroup(this);
    modeGroup->setExclusive(true);
    deliveryMode_ = new QPushButton(QStringLiteral("寄件 / 存件模式"));
    pickupMode_ = new QPushButton(QStringLiteral("取件模式"));
    deliveryMode_->setObjectName(QStringLiteral("deliveryMode"));
    pickupMode_->setObjectName(QStringLiteral("pickupMode"));
    for (auto *button : {deliveryMode_, pickupMode_}) {
        button->setProperty("role", QStringLiteral("mode"));
        button->setCheckable(true);
        modeGroup->addButton(button);
        modes->addWidget(button, 1);
    }
    root->addLayout(modes);
    connect(deliveryMode_, &QPushButton::clicked, this, [this] { setMode(Mode::Delivery); });
    connect(pickupMode_, &QPushButton::clicked, this, [this] { setMode(Mode::Pickup); });

    auto *statistics = new QHBoxLayout;
    auto addMetric = [statistics](const QString &name, const char *tone, QLabel *&value) {
        auto *box = card();
        auto *column = layoutFor(box, 10);
        column->addWidget(label(name, "muted"));
        value = label(QStringLiteral("—"), "metric");
        value->setProperty("tone", QString::fromLatin1(tone));
        column->addWidget(value);
        column->addStretch();
        statistics->addWidget(box, 1);
        return column;
    };
    addMetric(QStringLiteral("总格口数"), "", total_);
    addMetric(QStringLiteral("剩余空闲"), "green", free_);
    addMetric(QStringLiteral("当前占用"), "amber", occupied_);
    auto *usage = addMetric(QStringLiteral("柜体使用率"), "", percent_);
    progress_ = new QProgressBar;
    progress_->setRange(0, 100);
    progress_->setValue(0);
    progress_->setTextVisible(false);
    progress_->setFixedHeight(10);
    progress_->setAccessibleName(QStringLiteral("柜体使用率"));
    usage->insertWidget(2, progress_);
    root->addLayout(statistics);

    feedback_ = label({}, "feedback");
    feedback_->setWordWrap(true);
    root->addWidget(feedback_);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(12);
    root->addLayout(columns, 1);
    auto *matrix = card();
    auto *matrixLayout = layoutFor(matrix);
    matrixLayout->addWidget(label(QStringLiteral("柜体状态"), "section"));
    matrixLayout->addWidget(label(QStringLiteral("绿色：空闲    ·    琥珀色：已占用"), "muted"));
    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    matrixLayout->addLayout(grid, 1);
    for (int index = 0; index < CellCount; ++index) {
        auto *cell = new QPushButton;
        cell->setObjectName(QStringLiteral("cell"));
        cell->setMinimumSize(68, 68);
        cell->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        grid->addWidget(cell, index / 4, index % 4);
        connect(cell, &QPushButton::clicked, this, [this, index] { selectCell(index + 1); });
        cells_[index] = cell;
    }
    columns->addWidget(matrix, 3);

    auto *right = new QVBoxLayout;
    right->setSpacing(12);
    columns->addLayout(right, 2);
    auto *forms = card();
    auto *formsLayout = layoutFor(forms);
    pages_ = new QStackedWidget;
    pages_->addWidget(buildDeliveryPage());
    pages_->addWidget(buildPickupPage());
    formsLayout->addWidget(pages_);
    right->addWidget(forms, 1);

    auto *logs = card();
    auto *logsLayout = layoutFor(logs);
    auto *logHeader = new QHBoxLayout;
    logHeader->addWidget(label(QStringLiteral("操作日志"), "section"), 1);
    auto *clear = new QPushButton(QStringLiteral("清空"));
    logHeader->addWidget(clear);
    logsLayout->addLayout(logHeader);
    log_ = new QListWidget;
    log_->setAccessibleName(QStringLiteral("操作日志"));
    log_->setMinimumHeight(160);
    log_->setMaximumHeight(250);
    log_->setWordWrap(true);
    logsLayout->addWidget(log_);
    right->addWidget(logs);
    connect(clear, &QPushButton::clicked, log_, &QListWidget::clear);
}

QWidget *MainWindow::buildDeliveryPage()
{
    auto *page = new QWidget;
    auto *layout = layoutFor(page, 0);
    layout->addWidget(label(QStringLiteral("存入包裹"), "section"));
    auto *hint = label(QStringLiteral("优先存入所选格口；若已占用或未选择，则从 01 号起自动分配空柜。"), "muted");
    hint->setWordWrap(true);
    layout->addWidget(hint);
    number_ = new QLineEdit;
    number_->setPlaceholderText(QStringLiteral("输入快递单号"));
    receiver_ = new QLineEdit;
    receiver_->setPlaceholderText(QStringLiteral("输入收件人姓名"));
    const auto addField = [layout](const QString &name, QLineEdit *field) {
        auto *caption = label(name);
        caption->setBuddy(field);
        field->setAccessibleName(name);
        layout->addWidget(caption);
        layout->addWidget(field);
    };
    addField(QStringLiteral("快递单号"), number_);
    addField(QStringLiteral("收件人姓名"), receiver_);
    confirm_ = new QPushButton(QStringLiteral("确认存入"));
    confirm_->setObjectName(QStringLiteral("confirm"));
    layout->addWidget(confirm_);
    receipt_ = label({}, "receipt");
    receipt_->setWordWrap(true);
    receipt_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    receipt_->hide();
    layout->addWidget(receipt_);
    layout->addStretch();
    connect(confirm_, &QPushButton::clicked, this, &MainWindow::deliver);
    connect(receiver_, &QLineEdit::returnPressed, this, &MainWindow::deliver);
    return page;
}

QWidget *MainWindow::buildPickupPage()
{
    auto *page = new QWidget;
    auto *layout = layoutFor(page, 0);
    layout->addWidget(label(QStringLiteral("领取包裹"), "section"));
    code_ = new QLineEdit;
    code_->setPlaceholderText(QStringLiteral("输入取件码"));
    code_->setAccessibleName(QStringLiteral("取件码"));
    auto *caption = label(QStringLiteral("取件码"));
    caption->setBuddy(code_);
    layout->addWidget(caption);
    layout->addWidget(code_);
    open_ = new QPushButton(QStringLiteral("确认取件"));
    open_->setObjectName(QStringLiteral("open"));
    layout->addWidget(open_);
    layout->addStretch();
    connect(open_, &QPushButton::clicked, this, &MainWindow::pickup);
    connect(code_, &QLineEdit::returnPressed, this, &MainWindow::pickup);
    return page;
}

void MainWindow::setMode(Mode mode)
{
    if (mode != mode_) {
        selected_ = 0;
        stopScan();
        stopCellAnimation();
        receipt_->clear();
        receipt_->hide();
        code_->clear();
    }
    mode_ = mode;
    deliveryMode_->setChecked(mode == Mode::Delivery);
    pickupMode_->setChecked(mode == Mode::Pickup);
    pages_->setCurrentIndex(mode == Mode::Delivery ? 0 : 1);
    refreshCells();
    if (service_) {
        showFeedback(mode == Mode::Delivery ? QStringLiteral("填写存件信息，系统将自动分配格口。")
                                             : QStringLiteral("请输入取件码验证包裹。"));
    }
}

void MainWindow::resetDemo()
{
    stopScan();
    stopCellAnimation();
    service_ = factory_ ? factory_() : nullptr;
    selected_ = 0;
    number_->clear();
    receiver_->clear();
    code_->clear();
    receipt_->clear();
    receipt_->hide();
    log_->clear();
    setMode(Mode::Delivery);
    refresh();
    if (service_) {
        showFeedback(QStringLiteral("演示数据已重置，柜体状态已从服务重新读取。"));
        appendLog(QStringLiteral("重置演示数据"));
    } else {
        showFeedback(QStringLiteral("界面预览：未连接 CampusLockerDay2，存取和扫描功能不可用。"));
    }
}

void MainWindow::seedDemo()
{
    if (!service_)
        return;
    QVector<int> available;
    for (const auto &cell : service_->snapshot()) {
        if (cell.free)
            available.append(cell.id);
    }
    if (available.size() < 2)
        return;
    auto *random = QRandomGenerator::global();
    const int count = random->bounded(1, qMin(8, available.size() - 1) + 1);
    log_->clear();
    for (int i = 0; i < count; ++i) {
        const int id = available.takeAt(random->bounded(available.size()));
        const auto number = QStringLiteral("DEMO-%1").arg(i + 1, 3, 10, QLatin1Char('0'));
        const auto receiver = QStringLiteral("演示收件人%1").arg(i + 1);
        const auto result = service_->deliver(number, receiver, id);
        if (result.ok) {
            logDelivery(QStringLiteral("初始演示存件"), number, receiver, result);
        } else {
            appendLog(result.message);
        }
    }
    refresh();
    showFeedback(QStringLiteral("填写存件信息，或选择空闲格口后存件。"));
}

void MainWindow::logDelivery(const QString &action, const QString &number, const QString &receiver, const LockerUiResult &result)
{
    appendLog(QStringLiteral("%1：%2 号柜\n单号：%3\n收件人：%4\n取件码：%5")
                  .arg(action, cellNumber(result.id), number, receiver, result.code));
}

void MainWindow::refresh()
{
    cellStates_.fill(LockerUiCell{});
    const int capacity = service_ ? service_->capacity() : CellCount;
    const int freeCount = service_ ? service_->freeCount() : 0;
    const int taken = capacity - freeCount;
    const int usage = capacity > 0 ? (taken * 100 + capacity / 2) / capacity : 0;
    if (service_) {
        for (const auto &cell : service_->snapshot()) {
            if (cell.id >= 1 && cell.id <= CellCount)
                cellStates_[cell.id - 1] = cell;
        }
    }
    total_->setText(QString::number(capacity));
    free_->setText(service_ ? QString::number(freeCount) : QStringLiteral("—"));
    occupied_->setText(service_ ? QString::number(taken) : QStringLiteral("—"));
    progress_->setVisible(bool(service_));
    usageAnimation_->stop();
    percent_->setText(service_ ? QStringLiteral("%1%").arg(progress_->value()) : QStringLiteral("—"));
    if (service_ && progress_->value() != usage) {
        usageAnimation_->setStartValue(progress_->value());
        usageAnimation_->setEndValue(usage);
        usageAnimation_->start();
    }

    number_->setEnabled(bool(service_));
    receiver_->setEnabled(bool(service_));
    code_->setEnabled(bool(service_));
    open_->setEnabled(bool(service_));
    reset_->setEnabled(bool(service_));
    refreshCells();
}

void MainWindow::refreshCells()
{
    const bool connected = bool(service_);
    const bool selectable = connected && mode_ == Mode::Delivery && !scanTimer_->isActive();
    if (selected_ && !selectable)
        selected_ = 0;
    for (int index = 0; index < CellCount; ++index) {
        auto *cell = cells_[index];
        const auto &state = cellStates_[index];
        const int id = index + 1;
        cell->setProperty("available", connected);
        cell->setProperty("occupied", connected && !state.free);
        cell->setEnabled(selectable);
        cell->setProperty("highlight", scanning_ == id ? QStringLiteral("scan")
                                    : selected_ == id ? QStringLiteral("selected") : QString());
        auto status = !connected ? QStringLiteral("未连接") : state.free ? QStringLiteral("Free") : QStringLiteral("Occupied");
        if (selected_ == id)
            status += state.free ? QStringLiteral(" · 已选") : QStringLiteral(" · 自动改分配");
        if (connected && !state.free)
            status += QStringLiteral("\n") + state.trackingNumber;
        cell->setText(QStringLiteral("%1 号柜\n%2").arg(cellNumber(id), status));
        repolish(cell);
    }
    confirm_->setEnabled(connected && mode_ == Mode::Delivery && !scanTimer_->isActive());
}

void MainWindow::selectCell(int id)
{
    if (!service_ || mode_ != Mode::Delivery || scanTimer_->isActive()
        || id < 1 || id > CellCount)
        return;
    selected_ = selected_ == id ? 0 : id;
    refreshCells();
    showFeedback(!selected_ ? QStringLiteral("已取消选择，系统将自动分配空柜。")
                            : cellStates_[id - 1].free
                                ? QStringLiteral("已选择 %1 号柜，将优先存入该柜。").arg(cellNumber(id))
                                : QStringLiteral("%1 号柜已占用，将从 01 号起查找空柜。").arg(cellNumber(id)));
}

void MainWindow::startScan(int id)
{
    stopScan();
    stopCellAnimation();
    if (id < 1 || id > CellCount)
        return;
    scanTarget_ = id;
    scanTimer_->start();
    scanStep();
}

void MainWindow::scanStep()
{
    // The service has already committed the operation. This is visual only.
    if (scanning_ == scanTarget_) {
        const int id = scanTarget_;
        stopScan();
        refreshCells();
        animateCell(id, true);
        return;
    }
    ++scanning_;
    refreshCells();
}

void MainWindow::stopScan()
{
    scanTimer_->stop();
    scanning_ = 0;
    scanTarget_ = 0;
}

void MainWindow::stopCellAnimation()
{
    cellAnimation_->stop();
    cellAnimation_->setTargetObject(nullptr);
    delete cellOverlay_;
    cellOverlay_ = nullptr;
}

void MainWindow::animateCell(int id, bool opening)
{
    stopCellAnimation();
    if (id < 1 || id > CellCount)
        return;
    auto *cell = cells_[id - 1];
    auto *overlay = label(opening ? QStringLiteral("柜门已打开") : QStringLiteral("已选空柜"), "cellOverlay");
    overlay->setParent(cell);
    overlay->setAlignment(Qt::AlignCenter);
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    overlay->setProperty("opening", opening);
    cellOverlay_ = overlay;
    const auto expanded = cell->rect().adjusted(4, 4, -4, -4);
    const QRect collapsed(expanded.left(), expanded.top(), 2, expanded.height());
    const auto compact = expanded.adjusted(5, 5, -5, -5);
    overlay->setGeometry(opening ? collapsed : compact);
    overlay->show();
    overlay->raise();
    cellAnimation_->setTargetObject(overlay);
    cellAnimation_->setDuration(opening ? 1050 : 620);
    cellAnimation_->setStartValue(opening ? collapsed : compact);
    cellAnimation_->setKeyValueAt(0.27, expanded);
    cellAnimation_->setKeyValueAt(0.70, opening ? expanded : compact);
    cellAnimation_->setEndValue(opening ? collapsed : expanded);
    cellAnimation_->start();
}

void MainWindow::deliver()
{
    if (!service_ || mode_ != Mode::Delivery || scanTimer_->isActive())
        return;
    receipt_->clear();
    receipt_->hide();
    stopCellAnimation();
    const auto number = number_->text();
    const auto receiver = receiver_->text();
    const auto result = service_->deliver(number, receiver, selected_);
    if (!result.ok) {
        refresh();
        showFeedback(result.message, "error");
        appendLog(QStringLiteral("存件失败"));
        return;
    }

    const int intended = selected_;
    selected_ = 0;
    number_->clear();
    receiver_->clear();
    refresh();
    const auto slot = cellNumber(result.id);
    receipt_->setText(QStringLiteral("存件凭证\n实际格口：%1 号柜\n取件码：%2").arg(slot, result.code));
    receipt_->show();
    showFeedback(intended && intended != result.id
                     ? QStringLiteral("存件成功 · %1 号柜不可用，已从头分配 %2 号柜。").arg(cellNumber(intended), slot)
                     : intended ? QStringLiteral("存件成功 · 已存入所选 %1 号柜。").arg(slot)
                                : QStringLiteral("存件成功 · 已自动分配 %1 号柜。").arg(slot), "success");
    logDelivery(QStringLiteral("存件成功"), number, receiver, result);
    startScan(result.id);
}

void MainWindow::pickup()
{
    if (!service_ || mode_ != Mode::Pickup)
        return;
    stopCellAnimation();
    const auto result = service_->pickup(code_->text());
    if (!result.ok) {
        refresh();
        showFeedback(result.message, "error");
        appendLog(QStringLiteral("取件失败"));
        return;
    }
    code_->clear();
    refresh();
    const auto slot = cellNumber(result.id);
    showFeedback(QStringLiteral("取件成功 · %1 号柜柜门已打开。").arg(slot), "success");
    appendLog(QStringLiteral("取件成功：%1 号柜").arg(slot));
    animateCell(result.id, true);
}

void MainWindow::showFeedback(const QString &text, const char *tone)
{
    feedback_->setText(text);
    feedback_->setProperty("tone", QString::fromLatin1(tone));
    repolish(feedback_);
}

void MainWindow::appendLog(const QString &text)
{
    log_->insertItem(0, QStringLiteral("%1  %2").arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), text));
    if (log_->count() > 200)
        delete log_->takeItem(log_->count() - 1);
    log_->scrollToTop();
}
