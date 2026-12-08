#pragma once
#include <string>


//使用枚举表示格口的一个占用状态
enum class CellSate {Free,Occupied};
enum class ResultCode {
    Success,//成功
    InvalidInput,//满柜
    DuplicateTrackingNumber,//重复单号
    Full,
    PickupCoedNotFound,//找不到取件码
    CodeRangeExhausted

};

//包裹信息结构体
struct Parcel {
    std::string trackingNumber;
    std::string receiver;
    std::string pickupCode;
};

//把处理结果类型，格口编号，取件码一起返回
struct OperationResult {
    ResultCode code;
    //成功时编号。失败的时候约定用-1
    int cellId;
    //取件码
    std::string pickupCode;
};