#include "refreshmanagementgroup.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QStringList>

#include "profiletab.h"

namespace {

constexpr RefreshManagementLevel levels[] = {RefreshManagementLevel::RFM, RefreshManagementLevel::ARFM_A, RefreshManagementLevel::ARFM_B,
                                             RefreshManagementLevel::ARFM_C};

QString levelName(const RefreshManagementLevel level) {
  static const QStringList names{QObject::tr("RFM"), QObject::tr("ARFM level A"), QObject::tr("ARFM level B"), QObject::tr("ARFM level C")};
  return names[static_cast<int>(level)];
}

QComboBox* comboWith(const QStringList& items, const QString& toolTip) {
  auto* box = new QComboBox;
  box->addItems(items);
  box->setToolTip(toolTip);
  return box;
}

// RAAIMT items: 32, 40, ... 80 activations; fine granularity refresh halves them.
QStringList initialThresholdItems() {
  QStringList items;
  for (unsigned short threshold = minRAAIMT; threshold <= maxRAAIMT; threshold += raaimtStep) {
    items << QObject::tr("%1 (FGR %2)").arg(threshold).arg(threshold / 2);
  }
  return items;
}

int initialThresholdIndex(const unsigned short threshold) {
  const bool listed = threshold >= minRAAIMT && threshold <= maxRAAIMT && threshold % raaimtStep == 0;
  return listed ? (threshold - minRAAIMT) / raaimtStep : -1;
}

// RAAMMT items: 3x-6x RAAIMT; fine granularity refresh doubles them.
QStringList maximumThresholdItems() {
  QStringList items;
  for (unsigned char multiplier = minRAAMMTMultiplier; multiplier <= maxRAAMMTMultiplier; multiplier++) {
    items << QObject::tr("%1x (FGR %2x)").arg(multiplier).arg(2 * multiplier);
  }
  return items;
}

int maximumThresholdIndex(const unsigned char multiplier) {
  const bool listed = multiplier >= minRAAMMTMultiplier && multiplier <= maxRAAMMTMultiplier;
  return listed ? multiplier - minRAAMMTMultiplier : -1;
}

// Combo index == code; codes past the listed items are reserved.
template <class E>
int codeIndex(const E value, const QComboBox* box) {
  const int code = static_cast<int>(value);
  return code < box->count() ? code : -1;
}

}  // namespace

RefreshManagementGroup::RefreshManagementGroup(QWidget* parent) : QGroupBox(parent) {
  auto* grid = new QGridLayout(this);
  addHeader(grid);
  for (const RefreshManagementLevel level : levels) {
    rows[static_cast<size_t>(level)] = addLevelRow(grid, level);
    connectLevelRow(level, rows[static_cast<size_t>(level)]);
  }
  auto* note =
      new QLabel(tr("Copies of the SDRAM's MR58 and MR59 from its data sheet. RAAIMT and RAAMMT are for normal refresh mode; "
                    "FGR shows the fine granularity refresh values."));
  note->setWordWrap(true);
  grid->addWidget(note, grid->rowCount(), 0, 1, grid->columnCount());
}

void RefreshManagementGroup::addHeader(QGridLayout* grid) {
  const QStringList headers{
      "", tr("Required / supported"), tr("RAAIMT"), tr("RAAMMT"), tr("RAA decrement per REF"), tr("BRC support"), tr("Recommended BRC"), tr("DRFM")};
  for (int column = 0; column < headers.size(); column++) {
    grid->addWidget(new QLabel(headers[column]), 0, column);
  }
}

RefreshManagementGroup::LevelRow RefreshManagementGroup::addLevelRow(QGridLayout* grid, const RefreshManagementLevel level) {
  const bool isRFM = level == RefreshManagementLevel::RFM;
  LevelRow   row{new QCheckBox(isRFM ? tr("Required") : tr("Supported")),
               comboWith(initialThresholdItems(), tr("First byte bits 4-1: Rolling Accumulated ACT Initial Management Threshold")),
               comboWith(maximumThresholdItems(), tr("First byte bits 7-5: Rolling Accumulated ACT Maximum Management Threshold")),
               comboWith({tr("RAAIMT"), tr("RAAIMT / 2")}, tr("Second byte bits 7-6")),
               comboWith({tr("BRC2, BRC3, BRC4"), tr("BRC2 only")}, tr("Second byte bit 3: bounded refresh configurations the SDRAM supports")),
               comboWith({tr("BRC2"), tr("BRC3"), tr("BRC4")}, tr("Second byte bits 2-1: the module supplier's recommendation")),
               new QCheckBox(tr("Supported"))};
  row.enabled->setToolTip(isRFM ? tr("First byte bit 0: refresh management required") : tr("First byte bit 0: ARFM level supported"));
  row.directedRefresh->setToolTip(tr("Second byte bit 0: directed refresh management"));

  const int gridRow = grid->rowCount();
  grid->addWidget(new QLabel(levelName(level)), gridRow, 0);
  const QList<QWidget*> widgets{row.enabled,    row.initialThreshold, row.maximumThreshold, row.decrement,
                                row.brcSupport, row.boundedRefresh,   row.directedRefresh};
  for (int column = 0; column < widgets.size(); column++) {
    grid->addWidget(widgets[column], gridRow, column + 1);
  }
  return row;
}

void RefreshManagementGroup::connectLevelRow(const RefreshManagementLevel level, const LevelRow& row) {
  connect(row.enabled, &QCheckBox::toggled, this, [this, level](bool checked) { edit(level, [checked](auto& settings) { settings.enabled = checked; }); });
  connect(row.initialThreshold, &QComboBox::currentIndexChanged, this, [this, level](int index) {
    if (index >= 0) edit(level, [index](auto& settings) { settings.initialThreshold = minRAAIMT + index * raaimtStep; });
  });
  connect(row.maximumThreshold, &QComboBox::currentIndexChanged, this, [this, level](int index) {
    if (index >= 0) edit(level, [index](auto& settings) { settings.maximumThresholdMultiplier = minRAAMMTMultiplier + index; });
  });
  connect(row.decrement, &QComboBox::currentIndexChanged, this, [this, level](int index) {
    if (index >= 0) edit(level, [index](auto& settings) { settings.decrement = static_cast<RAADecrement>(index); });
  });
  connect(row.brcSupport, &QComboBox::currentIndexChanged, this, [this, level](int index) {
    if (index >= 0) edit(level, [index](auto& settings) { settings.onlyBRC2Supported = index == 1; });
  });
  connect(row.boundedRefresh, &QComboBox::currentIndexChanged, this, [this, level](int index) {
    if (index >= 0) edit(level, [index](auto& settings) { settings.boundedRefresh = static_cast<BoundedRefresh>(index); });
  });
  connect(row.directedRefresh, &QCheckBox::toggled, this,
          [this, level](bool checked) { edit(level, [checked](auto& settings) { settings.directedRefreshSupported = checked; }); });
}

// Changes one field: the others keep the codes the SPD holds, even reserved ones.
void RefreshManagementGroup::edit(const RefreshManagementLevel level, const std::function<void(RefreshManagementSettings&)>& change) {
  SDRAMPackage* sdram = package ? package() : nullptr;
  if (sdram == nullptr) {
    return;
  }
  RefreshManagementSettings settings = sdram->getRefreshManagement(level);
  change(settings);
  sdram->setRefreshManagement(level, settings);
}

void RefreshManagementGroup::setPackageSource(PackageSource source) {
  package = std::move(source);
}

void RefreshManagementGroup::reload() {
  const SDRAMPackage* sdram = package ? package() : nullptr;
  if (sdram == nullptr) {
    return;
  }
  const auto blocked = profiletab::blockSignalsIn(this);
  for (const RefreshManagementLevel level : levels) {
    showLevel(rows[static_cast<size_t>(level)], sdram->getRefreshManagement(level));
  }
}

void RefreshManagementGroup::showLevel(const LevelRow& row, const RefreshManagementSettings& settings) {
  row.enabled->setChecked(settings.enabled);
  row.initialThreshold->setCurrentIndex(initialThresholdIndex(settings.initialThreshold));
  row.maximumThreshold->setCurrentIndex(maximumThresholdIndex(settings.maximumThresholdMultiplier));
  row.decrement->setCurrentIndex(codeIndex(settings.decrement, row.decrement));
  row.brcSupport->setCurrentIndex(settings.onlyBRC2Supported ? 1 : 0);
  row.boundedRefresh->setCurrentIndex(codeIndex(settings.boundedRefresh, row.boundedRefresh));
  row.directedRefresh->setChecked(settings.directedRefreshSupported);
}
