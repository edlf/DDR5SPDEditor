#include "supportdevicesgroup.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <initializer_list>

#include "profiletab.h"

using formhelpers::manufacturerText;
using formhelpers::moduleDeviceRoleName;
using formhelpers::parseManufacturer;

namespace {

constexpr SupportDevice supportDevices[] = {SupportDevice::SPDHub, SupportDevice::PMIC0, SupportDevice::PMIC1, SupportDevice::PMIC2,
                                            SupportDevice::ThermalSensors};

constexpr int deviceTypeCodes = 16;  // device type bits 3-0

QString supportDeviceName(const SupportDevice device) {
  static const QStringList names{QObject::tr("SPD hub"), QObject::tr("PMIC 0"), QObject::tr("PMIC 1"), QObject::tr("PMIC 2"), QObject::tr("Thermal sensors")};
  return names[static_cast<int>(device)];
}

// Revision bytes are major.minor nibbles, e.g. 0x12 is "1.2".
QString revisionText(const unsigned char revision) {
  return QString("%1.%2").arg(revision >> 4, 0, 16).arg(revision & 0xF, 0, 16).toUpper();
}

bool parseRevision(const QString& text, unsigned char& revision) {
  const QStringList parts = text.split('.');
  bool              majorValid = false;
  bool              minorValid = false;
  const uint        major = parts.value(0).toUInt(&majorValid, 16);
  const uint        minor = parts.value(1).toUInt(&minorValid, 16);
  if (parts.size() != 2 || !majorValid || !minorValid || major > 0xF || minor > 0xF) {
    return false;
  }
  revision = static_cast<unsigned char>((major << 4) | minor);
  return true;
}

void fillTypes(QComboBox* box, const std::function<std::string(unsigned char)>& typeName) {
  box->clear();
  for (int code = 0; code < deviceTypeCodes; code++) {
    const QString name = QString::fromStdString(typeName(static_cast<unsigned char>(code)));
    box->addItem(name.isEmpty() ? QObject::tr("Reserved (%1)").arg(code) : name);
  }
}

}  // namespace

SupportDevicesGroup::SupportDevicesGroup(QWidget* parent) : QGroupBox(parent) {
  auto*             grid = new QGridLayout(this);
  const QStringList headers{"", tr("Installed"), tr("Type"), tr("Revision"), tr("Manufacturer ID")};
  for (int column = 0; column < headers.size(); column++) {
    grid->addWidget(new QLabel(headers[column]), 0, column);
  }
  for (const SupportDevice device : supportDevices) {
    DeviceRow& row = supportRows[static_cast<size_t>(device)];
    row = addRow(grid, supportDeviceName(device), device == SupportDevice::ThermalSensors);
    fillTypes(row.type, [device](unsigned char type) { return supportDeviceTypeName(device, type); });
    connectRow(row, {[device](const DDR5SPD& open) { return open.getSupportDevice(device); },
                     [device](DDR5SPD& open, const DeviceInfo& info) { open.setSupportDevice(device, info); }});
  }
  for (size_t index = 0; index < moduleRows.size(); index++) {
    moduleRows[index] = addRow(grid, "", false);
    connectRow(moduleRows[index], {[index](const DDR5SPD& open) { return open.getModuleDevices().at(index).info; },
                                   [index](DDR5SPD& open, const DeviceInfo& info) { open.setModuleDevice(index, info); }});
  }
  auto* note = new QLabel(tr("Bytes 194-213 and 240-247. The parity bit of each manufacturer ID is set when it is stored."));
  note->setWordWrap(true);
  grid->addWidget(note, grid->rowCount(), 0, 1, headers.size());
}

SupportDevicesGroup::DeviceRow SupportDevicesGroup::addRow(QGridLayout* grid, const QString& name, const bool twoInstalledBits) {
  DeviceRow row{new QLabel(name), new QCheckBox(twoInstalledBits ? "TS0" : ""), twoInstalledBits ? new QCheckBox("TS1") : nullptr, new QComboBox, new QLineEdit,
                new QLineEdit};
  row.installed->setToolTip(tr("Device type bit 7"));
  row.type->setToolTip(tr("Device type bits 3-0"));
  row.revision->setInputMask("H.H");
  row.revision->setToolTip(tr("Major and minor revision, e.g. 1.2"));
  row.manufacturer->setInputMask("HH HH");
  row.manufacturer->setToolTip(tr("JEP106 continuation count and code"));

  const int gridRow = grid->rowCount();
  grid->addWidget(row.name, gridRow, 0);
  auto* installedBits = new QWidget;
  auto* installedLayout = new QHBoxLayout(installedBits);
  installedLayout->setContentsMargins(0, 0, 0, 0);
  installedLayout->addWidget(row.installed);
  if (row.secondInstalled != nullptr) {
    row.secondInstalled->setToolTip(tr("Device type bit 6"));
    installedLayout->addWidget(row.secondInstalled);
  }
  grid->addWidget(installedBits, gridRow, 1);
  grid->addWidget(row.type, gridRow, 2);
  grid->addWidget(row.revision, gridRow, 3);
  grid->addWidget(row.manufacturer, gridRow, 4);
  return row;
}

void SupportDevicesGroup::connectRow(const DeviceRow& row, const DeviceAccess& access) {
  connect(row.installed, &QCheckBox::toggled, this, [this, access](bool checked) { edit(access, [checked](DeviceInfo& info) { info.installed = checked; }); });
  if (row.secondInstalled != nullptr) {
    connect(row.secondInstalled, &QCheckBox::toggled, this,
            [this, access](bool checked) { edit(access, [checked](DeviceInfo& info) { info.secondInstalled = checked; }); });
  }
  connect(row.type, &QComboBox::currentIndexChanged, this, [this, access](int index) {
    if (index >= 0) edit(access, [index](DeviceInfo& info) { info.type = static_cast<unsigned char>(index); });
  });
  QLineEdit* revision = row.revision;
  connect(revision, &QLineEdit::editingFinished, this, [this, access, revision] {
    unsigned char value = 0;
    if (parseRevision(revision->text(), value)) edit(access, [value](DeviceInfo& info) { info.revision = value; });
    reload();
  });
  QLineEdit* manufacturer = row.manufacturer;
  connect(manufacturer, &QLineEdit::editingFinished, this, [this, access, manufacturer] {
    unsigned short id = 0;
    if (parseManufacturer(manufacturer->text(), id)) edit(access, [id](DeviceInfo& info) { info.manufacturer = id; });
    reload();  // shows the parity bit the setter set
  });
}

// Changes one field of the device: the others keep the values the SPD holds.
void SupportDevicesGroup::edit(const DeviceAccess& access, const std::function<void(DeviceInfo&)>& change) {
  DDR5SPD* open = spd ? spd() : nullptr;
  if (open == nullptr) {
    return;
  }
  DeviceInfo info = access.read(*open);
  change(info);
  access.write(*open, info);
}

void SupportDevicesGroup::setSPDSource(formhelpers::SPDSource source) {
  spd = std::move(source);
}

void SupportDevicesGroup::reload() {
  const DDR5SPD* open = spd ? spd() : nullptr;
  if (open == nullptr) {
    return;
  }
  const auto blocked = profiletab::blockSignalsIn(this);
  for (const SupportDevice device : supportDevices) {
    showRow(supportRows[static_cast<size_t>(device)], open->getSupportDevice(device));
  }
  showModuleDevices(*open);
}

// The annex decides how many module devices there are and what they are.
void SupportDevicesGroup::showModuleDevices(const DDR5SPD& open) {
  const std::vector<ModuleDevice> devices = open.getModuleDevices();
  for (size_t index = 0; index < moduleRows.size(); index++) {
    const DeviceRow& row = moduleRows[index];
    const bool       shown = index < devices.size();
    for (QWidget* widget : std::initializer_list<QWidget*>{row.name, row.installed->parentWidget(), row.type, row.revision, row.manufacturer}) {
      widget->setVisible(shown);
    }
    if (shown) {
      const ModuleDeviceRole role = devices[index].role;
      row.name->setText(moduleDeviceRoleName(role));
      fillTypes(row.type, [role](unsigned char type) { return moduleDeviceTypeName(role, type); });
      showRow(row, devices[index].info);
    }
  }
}

void SupportDevicesGroup::showRow(const DeviceRow& row, const DeviceInfo& info) {
  row.installed->setChecked(info.installed);
  if (row.secondInstalled != nullptr) {
    row.secondInstalled->setChecked(info.secondInstalled);
  }
  row.type->setCurrentIndex(info.type);
  row.revision->setText(revisionText(info.revision));
  row.manufacturer->setText(manufacturerText(info.manufacturer));
}
