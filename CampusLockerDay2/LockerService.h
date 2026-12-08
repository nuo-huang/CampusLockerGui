#pragma once
#include "LockerCell.h"
#include <vector>

class LockerService {
public:
    LockerService();
    OperationResult deliver(const std::string& number,
        const std::string& receiver, int preferredCellId = 0);
    OperationResult  pickup(const std::string& code);
    int freeCount() const;
    int capacity() const;
    std::vector<LockerCell> snapshot() const;
private:
    bool hasTrackingNumber(const std::string& number) const;
    //容器中每个元素都是一个独立的格口，保存各自的编号，状态，包裹
    std::vector<LockerCell> cells_;
    // 生成与当前待取包裹不重复的六位随机取件码。
    std::string generatePickupCode() const;
};