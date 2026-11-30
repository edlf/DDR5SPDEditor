#include "formhelpers.h"

#include <QObject>
#include <QStringList>

namespace formhelpers {

QString manufacturerText(unsigned short id) {
  return QString("%1 %2").arg(id & 0xFF, 2, 16, QChar('0')).arg(id >> 8, 2, 16, QChar('0')).toUpper();
}

bool parseManufacturer(const QString& text, unsigned short& id) {
  const QStringList bytes = text.split(' ', Qt::SkipEmptyParts);
  if (bytes.size() != 2) {
    return false;
  }
  bool       lowValid = false;
  bool       highValid = false;
  const uint low = bytes[0].toUInt(&lowValid, 16);
  const uint high = bytes[1].toUInt(&highValid, 16);
  if (!lowValid || !highValid || low > 0xFF || high > 0xFF) {
    return false;
  }
  id = static_cast<unsigned short>(low | (high << 8));
  return true;
}

namespace {

QString describeDevice(const DeviceInfo& device, const std::string& typeName) {
  QString name = QString::fromStdString(typeName);
  if (name.isEmpty()) {
    name = QObject::tr("Reserved type %1").arg(device.type);
  }
  return QObject::tr("%1 rev %2, ID %3").arg(name, QString::fromStdString(revisionToString(device.revision)), manufacturerText(device.manufacturer));
}

}  // namespace

QString deviceText(const DeviceInfo& device, std::string (*typeName)(unsigned char), bool installed) {
  return installed ? describeDevice(device, typeName(device.type)) : QObject::tr("Not installed");
}

QString deviceText(const ModuleDevice& device) {
  return device.info.installed ? describeDevice(device.info, device.typeName) : QObject::tr("Not installed");
}

QString moduleDeviceRoleName(const ModuleDeviceRole role) {
  static const QStringList names{QObject::tr("Clock driver"),           QObject::tr("Clock driver 0"),
                                 QObject::tr("Clock driver 1"),         QObject::tr("Registering clock driver"),
                                 QObject::tr("Data buffers"),           QObject::tr("Multiplex registering clock driver"),
                                 QObject::tr("Multiplex data buffers"), QObject::tr("Differential memory buffer")};
  return names[static_cast<int>(role)];
}

}  // namespace formhelpers
