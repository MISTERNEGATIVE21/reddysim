#include "vcd_parser.h"

#include <QHash>
#include <QStringList>
#include <algorithm>

namespace reddysim {

bool WaveSignal::hasValueAt(uint64_t t, WaveVal *out) const {
    if (changes.isEmpty() || t < changes.first().time)
        return false;
    auto it = std::upper_bound(changes.cbegin(), changes.cend(), t,
                               [](uint64_t time, const WaveChange &c) { return time < c.time; });
    if (it == changes.cbegin())
        return false;
    --it;
    if (out)
        *out = it->val;
    return true;
}

bool WaveSignal::nextEdge(uint64_t t, uint64_t *out) const {
    auto it = std::upper_bound(changes.cbegin(), changes.cend(), t,
                               [](uint64_t time, const WaveChange &c) { return time < c.time; });
    if (it == changes.cend())
        return false;
    if (out)
        *out = it->time;
    return true;
}

bool WaveSignal::prevEdge(uint64_t t, uint64_t *out) const {
    auto it = std::lower_bound(changes.cbegin(), changes.cend(), t,
                               [](const WaveChange &c, uint64_t time) { return c.time < time; });
    if (it == changes.cbegin())
        return false;
    --it;
    if (out)
        *out = it->time;
    return true;
}

static int64_t signExtend(uint64_t val, int width) {
    if (width <= 0 || width >= 64)
        return static_cast<int64_t>(val);
    int shift = 64 - width;
    return static_cast<int64_t>(val << shift) >> shift;
}

QString formatWaveVal(const WaveVal &v, int width, Radix radix) {
    if (v.isX) return QStringLiteral("X");
    if (v.isZ) return QStringLiteral("Z");
    if (width <= 1)
        return (v.val & 1ULL) ? QStringLiteral("1") : QStringLiteral("0");
    switch (radix) {
    case Radix::Hex: {
        int digits = std::clamp((width + 3) / 4, 1, 16);
        return QStringLiteral("0x") + QString::number(v.val, 16).toUpper().rightJustified(digits, QLatin1Char('0'));
    }
    case Radix::Dec:
        return QString::number(v.val);
    case Radix::Bin: {
        int w = std::clamp(width, 1, 16);
        return QStringLiteral("0b") + QString::number(v.val, 2).rightJustified(w, QLatin1Char('0'));
    }
    case Radix::Signed:
        return QString::number(signExtend(v.val, width));
    }
    return QString();
}

QString radixLabel(Radix radix) {
    switch (radix) {
    case Radix::Hex: return QStringLiteral("HEX");
    case Radix::Dec: return QStringLiteral("DEC");
    case Radix::Bin: return QStringLiteral("BIN");
    case Radix::Signed: return QStringLiteral("SGN");
    }
    return QStringLiteral("HEX");
}

Radix nextRadix(Radix radix) {
    return static_cast<Radix>((static_cast<int>(radix) + 1) % 4);
}

static WaveVal parseBinVal(QStringView bits) {
    WaveVal wv;
    for (QChar ch : bits) {
        char c = ch.toLatin1();
        if (c == '1') {
            wv.val = (wv.val << 1) | 1ULL;
        } else if (c == '0') {
            wv.val = wv.val << 1;
        } else if (c == 'x' || c == 'X') {
            wv.isX = true;
            wv.val = wv.val << 1;
        } else if (c == 'z' || c == 'Z') {
            wv.isZ = true;
            wv.val = wv.val << 1;
        }
    }
    return wv;
}

static void recordChange(WaveSignal &sig, uint64_t time, const WaveVal &val) {
    if (!sig.changes.isEmpty() && sig.changes.last().time == time) {
        sig.changes.last().val = val;
    } else if (!sig.changes.isEmpty() && sig.changes.last().val == val) {
        return;
    } else {
        sig.changes.append({time, val});
    }
}

WaveData parseVcd(const QString &text, const QString &title) {
    WaveData out;
    out.title = title;
    QStringList scopes;
    QHash<QString, QVector<int>> idToIdxs;
    bool inHeader = true;
    bool expectTimescale = false;
    uint64_t curTime = 0;
    bool sawTime = false;

    const auto lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty())
            continue;

        if (inHeader) {
            const auto toks = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (toks.isEmpty())
                continue;
            if (expectTimescale) {
                out.timescale = toks.first();
                expectTimescale = false;
                continue;
            }
            const QString &kw = toks.first();
            if (kw == QLatin1String("$timescale")) {
                if (toks.size() >= 2 && toks[1] != QLatin1String("$end"))
                    out.timescale = toks[1];
                else
                    expectTimescale = true;
            } else if (kw == QLatin1String("$scope") && toks.size() >= 3) {
                scopes.append(toks[2]);
            } else if (kw == QLatin1String("$upscope")) {
                if (!scopes.isEmpty())
                    scopes.removeLast();
            } else if (kw == QLatin1String("$var") && toks.size() >= 5) {
                WaveSignal sig;
                sig.kind = toks[1];
                sig.width = std::max(1, toks[2].toInt());
                sig.id = toks[3];
                const QString &ref = toks[4];
                if (scopes.size() > 1) {
                    QStringList sub = scopes.mid(1);
                    sub.append(ref);
                    sig.name = sub.join(QLatin1Char('.'));
                } else {
                    sig.name = ref;
                }
                sig.radix = (sig.width == 1) ? Radix::Bin : Radix::Hex;
                int idx = out.traces.size();
                out.traces.append(std::move(sig));
                idToIdxs[toks[3]].append(idx);
            } else if (kw == QLatin1String("$enddefinitions")) {
                inHeader = false;
            }
            continue;
        }

        const QChar c0 = line[0];
        if (c0 == QLatin1Char('#')) {
            bool ok = false;
            uint64_t ts = QStringView(line).mid(1).trimmed().toULongLong(&ok);
            if (ok) {
                curTime = ts;
                if (!sawTime) {
                    out.startTime = curTime;
                    sawTime = true;
                }
                if (curTime > out.endTime)
                    out.endTime = curTime;
            }
        } else if (c0 == QLatin1Char('b') || c0 == QLatin1Char('B')) {
            qsizetype sp = line.indexOf(QLatin1Char(' '));
            if (sp > 1) {
                WaveVal wv = parseBinVal(QStringView(line).mid(1, sp - 1));
                QString id = line.mid(sp + 1).trimmed();
                const auto it = idToIdxs.constFind(id);
                if (it != idToIdxs.cend()) {
                    for (int sidx : it.value())
                        recordChange(out.traces[sidx], curTime, wv);
                }
            }
        } else if (c0 == QLatin1Char('0') || c0 == QLatin1Char('1') ||
                   c0 == QLatin1Char('x') || c0 == QLatin1Char('X') ||
                   c0 == QLatin1Char('z') || c0 == QLatin1Char('Z')) {
            if (line.size() >= 2) {
                WaveVal wv;
                if (c0 == QLatin1Char('1')) wv.val = 1;
                else if (c0 == QLatin1Char('x') || c0 == QLatin1Char('X')) wv.isX = true;
                else if (c0 == QLatin1Char('z') || c0 == QLatin1Char('Z')) wv.isZ = true;
                QString id = line.mid(1).trimmed();
                const auto it = idToIdxs.constFind(id);
                if (it != idToIdxs.cend()) {
                    for (int sidx : it.value())
                        recordChange(out.traces[sidx], curTime, wv);
                }
            }
        }
    }

    if (out.endTime <= out.startTime)
        out.endTime = out.startTime + 10;
    return out;
}

} // namespace reddysim
