#ifndef SDRAMPACKAGEFORM_H
#define SDRAMPACKAGEFORM_H

#include <QString>
#include <QWidget>
#include <functional>

#include "sdrampackage.h"

class QComboBox;

// Connects the SDRAM combo boxes of a form (cbDensity, cbDiesPerPackage,
// cbBankGroups, cbBanksPerBankGroup, cbColumnAddresses, cbRowAddresses and
// cbDeviceWidth, each name followed by suffix) to one SDRAMPackage.
class SDRAMPackageForm {
 public:
  // The package of the open SPD, or nullptr when no file is open.
  using PackageSource = std::function<SDRAMPackage*()>;

  SDRAMPackageForm(QWidget* form, const QString& suffix, PackageSource);

  // Shows the package's values without writing anything back.
  void reload() const;

 private:
  QComboBox* combo(const char* name) const;
  void       connectDensityAndDies() const;
  void       connectValueCombos() const;

  QWidget*      form;
  QString       suffix;
  PackageSource package;
};

#endif  // SDRAMPACKAGEFORM_H
