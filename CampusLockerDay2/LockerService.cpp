#include "LockerService.h"
#include <QRandomGenerator>
#include <algorithm>

LockerService::LockerService(){
    for (int id =1; id <= 12; ++id) {
        cells_.emplace_back(id);
    }

}

bool LockerService::hasTrackingNumber(const std::string& number) const {
    for (const LockerCell& cell : cells_) {
        if (cell.hasTrackingNumber(number)) {
            return true;
        }
    }
    return false;
}

std::string LockerService::generatePickupCode() const {
    // 使用系统随机源；仅检查当前占用格口，避免有效取件码冲突。
    for (int attempt = 0; attempt < 128; ++attempt) {
        const auto code = std::to_string(QRandomGenerator::system()->bounded(100000, 1000000));
        const bool used = std::any_of(cells_.begin(), cells_.end(), [&code](const LockerCell& cell) {
            return cell.matchsPickupCode(code);
        });
        if (!used) {
            return code;
        }
    }
    return {};
}

//投递的时候依次检查，输入，重复，找空的格口，最后写入包裹
OperationResult LockerService::deliver(const std::string& number,
    const std::string& receiver, int preferredCellId) {
    if (number.empty() || receiver.empty()) {
        return {ResultCode::InvalidInput,-1,""};
    }

    //如果已经有相同单号的时候返回，避免重复投递
    if (hasTrackingNumber(number)) {
        return {ResultCode::DuplicateTrackingNumber,-1,""};
    }

    auto target = std::find_if(cells_.begin(), cells_.end(), [preferredCellId](const LockerCell& cell) {
        return cell.id() == preferredCellId && cell.isFree();
    });
    if (target == cells_.end()) {
        target = std::find_if(cells_.begin(), cells_.end(), [](const LockerCell& cell) {
            return cell.isFree();
        });
    }
    if (target == cells_.end()) {
        return {ResultCode::Full,-1,""};
    }

    const std::string code = generatePickupCode();
    if (code.empty()) {
        return {ResultCode::CodeRangeExhausted,-1,""};
    }
    Parcel parcel{number,receiver,code};
    if (!target->store(parcel)) {
        return {ResultCode::InvalidInput,-1,""};
    }
    return {ResultCode::Success,target->id(),code};
}

OperationResult  LockerService::pickup(const std::string& code) {
    if (code.empty()) {
        return {ResultCode::InvalidInput,-1,""};
    }

    for (LockerCell& cell : cells_) {
        if (cell.matchsPickupCode(code)) {
            int id = cell.id();
            //取件完成以后格口是需要被释放的
            cell.take();
            return{ResultCode::Success,id,""};
        }
    }

    return {ResultCode::PickupCoedNotFound,-1,""};
}

int LockerService::freeCount() const{
    int count  = 0;
    //使用只读引用在遍历
    for (const LockerCell& cell : cells_) {
        if (cell.isFree()) {
            ++count;
        }
    }

    return count;
}

int LockerService::capacity() const {
    //将返回的数据转换为整型
    return static_cast<int>(cells_.size());
}

//快照
std::vector<LockerCell> LockerService::snapshot() const {
    return cells_;
}
