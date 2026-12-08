#pragma once
#include "LockerTypes.h"

class LockerCell {
public:
    explicit LockerCell (int id); //创建一个空闲的格口
    int id() const;
    bool isFree() const;
    bool hasTrackingNumber(const std::string& number) const;
    bool matchsPickupCode(const std::string& code) const;
    std::string trackingNumber() const;
    bool store(const Parcel& parcel);
    bool take();
private:
    int id_;
    //记录当前格口是否被占用的
    CellSate state_;
    //包裹信息
    Parcel parcel_;
};