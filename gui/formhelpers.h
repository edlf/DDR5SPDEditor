#ifndef FORMHELPERS_H
#define FORMHELPERS_H

// Helpers shared by the module and organization forms: showing coded values
// in combo boxes, support device descriptions, and where widgets find the
// open SPD.

#include <QString>
#include <algorithm>
#include <functional>
#include <string>

#include "ddr5spd.h"

namespace formhelpers {

// The open file, or nullptr when none is open. MainWindow replaces the SPD
// object on every open, so widgets ask for it instead of keeping a pointer.
using SPDSource = std::function<DDR5SPD*()>;

// Index of value in values, or -1 (no selection) for one the spec reserves.
template <class Container, class T>
int indexOf(const Container& values, const T& value) {
  const auto it = std::find(values.begin(), values.end(), value);
  return it == values.end() ? -1 : static_cast<int>(it - values.begin());
}

// Combo boxes list their values in code order, so index == code. A value the
// spec reserves shows no selection.
template <class E>
int comboIndex(E value, E reserved) {
  return value == reserved ? -1 : static_cast<int>(value);
}

// Manufacturer ID bytes in SPD order (JEP106: continuation count, then code),
// e.g. "80 2C", and back. parseManufacturer returns false for other text.
QString manufacturerText(unsigned short id);
bool    parseManufacturer(const QString& text, unsigned short& id);

// "PMIC5100 rev 1.0, ID 8A 8C", or "Not installed".
QString deviceText(const DeviceInfo& device, std::string (*typeName)(unsigned char), bool installed);
QString deviceText(const ModuleDevice& device);

// "Clock driver 0", "Registering clock driver", ...
QString moduleDeviceRoleName(const ModuleDeviceRole);

}  // namespace formhelpers

#endif  // FORMHELPERS_H
