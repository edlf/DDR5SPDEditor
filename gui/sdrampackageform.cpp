#include "sdrampackageform.h"

#include <QComboBox>
#include <QSignalBlocker>
#include <vector>

#include "formhelpers.h"
#include "profiletab.h"

using namespace ddr5_structs;
using formhelpers::comboIndex;
using formhelpers::indexOf;

namespace {

// Bytes 5-7 (or 9-11) combos: item i shows values[i].
struct ValueCombo {
  const char*                 widget;
  std::vector<unsigned short> values;
  unsigned short (SDRAMPackage::*get)() const;
  void (SDRAMPackage::*set)(const unsigned short);
};

const ValueCombo valueCombos[] = {
    {"cbBankGroups",        {bankGroupsBitsMap.begin(), bankGroupsBitsMap.end()},       &SDRAMPackage::getBankGroups,      &SDRAMPackage::setBankGroups     },
    {"cbBanksPerBankGroup",
     {banksPerBankGroupBitsMap.begin(), banksPerBankGroupBitsMap.end()},
     &SDRAMPackage::getBanksPerBankGroup,
     &SDRAMPackage::setBanksPerBankGroup                                                                                                                    },
    {"cbColumnAddresses",   {columnAddressBitsMap.begin(), columnAddressBitsMap.end()}, &SDRAMPackage::getColumnAddresses, &SDRAMPackage::setColumnAddresses},
    {"cbRowAddresses",      {rowAddressBitsMap.begin(), rowAddressBitsMap.end()},       &SDRAMPackage::getRowAddresses,    &SDRAMPackage::setRowAddresses   },
    {"cbDeviceWidth",       {deviceWidthMap.begin(), deviceWidthMap.end()},             &SDRAMPackage::getDeviceWidth,     &SDRAMPackage::setDeviceWidth    },
};

// After an edit, show what the SPD actually holds (setters ignore values they
// can't encode).
void showIndex(QComboBox* box, int index) {
  const QSignalBlocker blocker(box);
  box->setCurrentIndex(index);
}

}  // namespace

SDRAMPackageForm::SDRAMPackageForm(QWidget* formIn, const QString& suffixIn, PackageSource packageIn)
    : form(formIn), suffix(suffixIn), package(std::move(packageIn)) {
  connectDensityAndDies();
  connectValueCombos();
}

QComboBox* SDRAMPackageForm::combo(const char* name) const {
  return profiletab::findWidget<QComboBox>(form, QString(name) + suffix);
}

void SDRAMPackageForm::connectDensityAndDies() const {
  QComboBox* density = combo("cbDensity");
  QObject::connect(density, &QComboBox::currentIndexChanged, form, [source = package, density](int index) {
    SDRAMPackage* sdram = source();
    if (sdram == nullptr || index < 0 || index >= static_cast<int>(densityMap.size())) {
      return;
    }
    sdram->setDensity(densityMap[index]);
    showIndex(density, indexOf(densityMap, sdram->getDensity()));
  });
  QComboBox* dies = combo("cbDiesPerPackage");
  QObject::connect(dies, &QComboBox::currentIndexChanged, form, [source = package, dies](int index) {
    SDRAMPackage* sdram = source();
    if (sdram == nullptr || index < 0 || index > static_cast<int>(DiesPerPackage::_16H_3DS)) {
      return;
    }
    sdram->setDiesPerPackage(static_cast<DiesPerPackage>(index));
    showIndex(dies, comboIndex(sdram->getDiesPerPackage(), DiesPerPackage::Reserved));
  });
}

void SDRAMPackageForm::connectValueCombos() const {
  for (const ValueCombo& field : valueCombos) {
    QComboBox* box = combo(field.widget);
    QObject::connect(box, &QComboBox::currentIndexChanged, form, [source = package, box, &field](int index) {
      SDRAMPackage* sdram = source();
      if (sdram == nullptr || index < 0 || index >= static_cast<int>(field.values.size())) {
        return;
      }
      (sdram->*field.set)(field.values[index]);
      showIndex(box, indexOf(field.values, (sdram->*field.get)()));
    });
  }
}

void SDRAMPackageForm::reload() const {
  const SDRAMPackage* sdram = package();
  if (sdram == nullptr) {
    return;
  }
  showIndex(combo("cbDensity"), indexOf(densityMap, sdram->getDensity()));
  showIndex(combo("cbDiesPerPackage"), comboIndex(sdram->getDiesPerPackage(), DiesPerPackage::Reserved));
  for (const ValueCombo& field : valueCombos) {
    showIndex(combo(field.widget), indexOf(field.values, (sdram->*field.get)()));
  }
}
