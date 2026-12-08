#include "LockerUiPort.h"
#include "LockerService.h"

namespace {
QString failureMessage(ResultCode code, bool delivery)
{
    switch (code) {
    case ResultCode::Success:
        return {};
    case ResultCode::InvalidInput:
        return delivery ? QStringLiteral("存件失败：请核对快递单号和收件人姓名。")
                        : QStringLiteral("取件失败：请输入有效取件码。");
    case ResultCode::DuplicateTrackingNumber:
        return QStringLiteral("存件失败：该快递单号已存入。");
    case ResultCode::Full:
        return QStringLiteral("存件失败：柜体已满。");
    case ResultCode::PickupCoedNotFound:
        return QStringLiteral("取件失败：未找到该取件码。");
    case ResultCode::CodeRangeExhausted:
        return QStringLiteral("存件失败：取件码已用尽。");
    }
    return QStringLiteral("操作失败，请重试。");
}

LockerUiResult toUiResult(const OperationResult &result, bool delivery)
{
    if (result.code == ResultCode::Success)
        return {true, result.cellId, QString::fromStdString(result.pickupCode), {}};
    return {false, 0, {}, failureMessage(result.code, delivery)};
}

class LockerServiceAdapter final : public LockerUiPort {
public:
    int capacity() const override { return service_.capacity(); }
    int freeCount() const override { return service_.freeCount(); }

    QVector<LockerUiCell> snapshot() const override
    {
        const auto cells = service_.snapshot();
        QVector<LockerUiCell> result;
        result.reserve(service_.capacity());
        for (const auto &cell : cells)
            result.push_back({cell.id(), cell.isFree(), QString::fromStdString(cell.trackingNumber())});
        return result;
    }

    LockerUiResult deliver(const QString &number, const QString &receiver, int preferredCellId) override
    {
        return toUiResult(service_.deliver(number.toStdString(), receiver.toStdString(), preferredCellId), true);
    }

    LockerUiResult pickup(const QString &code) override
    {
        return toUiResult(service_.pickup(code.toStdString()), false);
    }

private:
    LockerService service_;
};
} // namespace

std::unique_ptr<LockerUiPort> makeLockerServicePort()
{
    return std::make_unique<LockerServiceAdapter>();
}
