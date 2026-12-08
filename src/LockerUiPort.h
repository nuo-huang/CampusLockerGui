#pragma once

#include <QString>
#include <QVector>
#include <memory>

// Presentation-only projection. Implement the port with the original LockerService;
// do not choose a slot or generate/validate a pickup code here.
struct LockerUiCell {
    int id; // Convert the service ID to the displayed 1-based ID at this boundary.
    bool free;
    QString trackingNumber;
};

struct LockerUiResult {
    bool ok = false;
    int id = 0;        // Actual 1-based ID returned by the operation.
    QString code;     // Actual pickup code on successful delivery.
    QString message;  // Optional user-safe failure message; no other parcel's data.
};

class LockerUiPort {
public:
    virtual ~LockerUiPort() = default;
    virtual int capacity() const = 0;
    virtual int freeCount() const = 0;
    virtual QVector<LockerUiCell> snapshot() const = 0;
    virtual LockerUiResult deliver(const QString &number, const QString &receiver, int preferredCellId = 0) = 0;
    virtual LockerUiResult pickup(const QString &code) = 0;
};

// src/LockerServiceAdapter.cpp supplies this factory once the original API types
// are available. Each call constructs a new, empty LockerService for the demo.
std::unique_ptr<LockerUiPort> makeLockerServicePort();
