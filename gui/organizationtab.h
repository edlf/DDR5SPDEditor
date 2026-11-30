#ifndef ORGANIZATIONTAB_H
#define ORGANIZATIONTAB_H

#include <QWidget>
#include <memory>

#include "formhelpers.h"
#include "sdrampackageform.h"

namespace Ui {
class OrganizationTab;
}

class QComboBox;

// "Organization" tab: ranks, bus width and ECC (bytes 234-235), module
// dimensions and raw card (230-232), the second SDRAM of asymmetrical modules
// (8-11) and refresh management for both SDRAMs (54-69). The form is
// organizationtab.ui.
class OrganizationTab : public QWidget {
  Q_OBJECT

 public:
  explicit OrganizationTab(QWidget* parent = nullptr);
  ~OrganizationTab();

  void setSPDSource(formhelpers::SPDSource);
  // Shows the open SPD's values without writing anything back.
  void reload();

 private:
  void       connectOrganization();
  void       connectDimensions();
  void       fillRawCardDesigns();
  void       showOrganization(const DDR5SPD&);
  void       showDimensions(const DDR5SPD&);
  void       showSecondSDRAM(const DDR5SPD&);
  QComboBox* combo(const char* name);

  Ui::OrganizationTab*              ui;
  formhelpers::SPDSource            spd;
  std::unique_ptr<SDRAMPackageForm> secondSDRAMForm;
};

#endif  // ORGANIZATIONTAB_H
