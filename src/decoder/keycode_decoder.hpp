#pragma once

#include <QString>
#include <cstdint>

namespace strata::decoder {

struct DecodedKey {
    QString primaryLabel;
    QString secondaryLabel;
    QString tooltip;
    QString category; // "alpha", "mod", "layer", "nav", "media", "symbol", "misc"
};

struct DecodedSensor {
    QString behavior;
    QString cwLabel;
    QString ccwLabel;
    QString tooltip;
    QString category;
};

class KeycodeDecoder {
public:
    static DecodedKey decode(const QString &behavior, uint32_t param1, uint32_t param2);
    static DecodedSensor decodeSensor(const QString &behavior, uint32_t param1, uint32_t param2);

    static QString hidUsageToLabel(uint32_t code);
    static QString modifierToLabel(uint32_t modCode);
    static QString normalizeLabel(const QString &label, const QString &behavior = {},
                                  uint32_t param1 = 0, uint32_t param2 = 0,
                                  const QString &tooltip = {});
};

} // namespace strata::decoder
