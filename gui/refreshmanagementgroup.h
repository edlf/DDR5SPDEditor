#ifndef REFRESHMANAGEMENTGROUP_H
#define REFRESHMANAGEMENTGROUP_H

#include <QGroupBox>
#include <array>
#include <functional>

#include "sdrampackage.h"

class QCheckBox;
class QComboBox;
class QGridLayout;

// Edits the refresh management (RFM) and adaptive refresh management (ARFM
// A-C) settings of one SDRAM package: one row per level, one column per field
// of bytes 54-69 (JESD400-5D Tables 54-60).
class RefreshManagementGroup : public QGroupBox {
  Q_OBJECT

 public:
  // The package of the open SPD, or nullptr when no file is open.
  using PackageSource = std::function<SDRAMPackage*()>;

  explicit RefreshManagementGroup(QWidget* parent = nullptr);

  void setPackageSource(PackageSource);
  // Shows the package's settings without writing anything back.
  void reload();

 private:
  struct LevelRow {
    QCheckBox* enabled;
    QComboBox* initialThreshold;
    QComboBox* maximumThreshold;
    QComboBox* decrement;
    QComboBox* brcSupport;
    QComboBox* boundedRefresh;
    QCheckBox* directedRefresh;
  };

  void     addHeader(QGridLayout*);
  LevelRow addLevelRow(QGridLayout*, const RefreshManagementLevel);
  void     connectLevelRow(const RefreshManagementLevel, const LevelRow&);
  void     showLevel(const LevelRow&, const RefreshManagementSettings&);
  void     edit(const RefreshManagementLevel, const std::function<void(RefreshManagementSettings&)>& change);

  std::array<LevelRow, ddr5_structs::refreshManagementLevels> rows;
  PackageSource                                               package;
};

#endif  // REFRESHMANAGEMENTGROUP_H
