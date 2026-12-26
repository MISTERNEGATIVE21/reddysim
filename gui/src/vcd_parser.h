#pragma once

#include <QString>
#include <QVector>
#include <cstdint>

namespace reddysim {

enum class Radix { Hex = 0, Dec = 1, Bin = 2, Signed = 3 };

struct WaveVal {
    uint64_t val = 0;
    bool isX = false;
    bool isZ = false;
    bool operator==(const WaveVal &o) const = default;
};

struct WaveChange {
    uint64_t time = 0;
    WaveVal val;
};

struct WaveSignal {
    QString id;
    QString name;
    int width = 1;
    QString kind;
    QVector<WaveChange> changes;
    Radix radix = Radix::Hex;

    bool hasValueAt(uint64_t t, WaveVal *out) const;
    bool nextEdge(uint64_t t, uint64_t *out) const;
    bool prevEdge(uint64_t t, uint64_t *out) const;
};

struct WaveData {
    QString title;
    QString timescale = QStringLiteral("1ns");
    QVector<WaveSignal> traces;
    uint64_t startTime = 0;
    uint64_t endTime = 10;
};

WaveData parseVcd(const QString &text, const QString &title);
QString formatWaveVal(const WaveVal &v, int width, Radix radix);
QString radixLabel(Radix radix);
Radix nextRadix(Radix radix);

} // namespace reddysim
