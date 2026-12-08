#include "LockerCell.h"


LockerCell::LockerCell(int id) : id_(id), state_(CellSate::Free), parcel_{} {}

int LockerCell::id() const {return id_;}

bool LockerCell::isFree() const { return state_ == CellSate::Free; }

bool LockerCell::hasTrackingNumber(const std::string& number) const{
    //检查一下格口是否有包裹
    return !isFree() && parcel_.trackingNumber == number;
}

bool LockerCell::matchsPickupCode(const std::string& code) const{
    return !isFree() && parcel_.pickupCode == code;
}

std::string LockerCell::trackingNumber() const {
    return isFree() ? "" : parcel_.trackingNumber;
}

//存件的是时候去检查相关的的信息
bool LockerCell::store(const Parcel& parcel) {
    if (!isFree() || parcel.trackingNumber.empty()
        || parcel.receiver.empty() || parcel.pickupCode.empty()) {
        return false;
        }
    //存件完成
    parcel_ = parcel;
    //将格口的状态标记为占用
    state_ = CellSate::Occupied;
    return true;
}
//释放当前格口
bool LockerCell::take() {
    if (isFree()) {
        return false;
    }

    parcel_ = Parcel{};
    state_ = CellSate::Free;
    return true;
}
