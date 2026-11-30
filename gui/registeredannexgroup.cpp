#include "registeredannexgroup.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <initializer_list>

#include "profiletab.h"

using formhelpers::comboIndex;

namespace {

struct NamedClockOutput {
  RCDClockOutput output;
  const char*    name;
};

constexpr NamedClockOutput namedClockOutputs[] = {
    {RCDClockOutput::QACK, "QACK"},
    {RCDClockOutput::QBCK, "QBCK"},
    {RCDClockOutput::QCCK, "QCCK"},
    {RCDClockOutput::QDCK, "QDCK"},
    {RCDClockOutput::BCK,  "BCK" },
};

struct NamedOutput {
  RCDOutput   output;
  const char* name;
};

constexpr NamedOutput namedOutputs[] = {
    {RCDOutput::QACA,              "QACA"                        },
    {RCDOutput::QBCA,              "QBCA"                        },
    {RCDOutput::DCS1AndQxCS1,      "DCS1_n input, QxCS1_n"       },
    {RCDOutput::DataBufferControl, "BCS_n, BCOM, BRST_n (LRDIMM)"},
    {RCDOutput::QCA13,             "Q[B:A]CA13"                  },
    {RCDOutput::QACS,              "QACS[1:0]_n"                 },
    {RCDOutput::QBCS,              "QBCS[1:0]_n"                 },
};

struct NamedDriver {
  RCDDriver   driver;
  const char* name;
  const char* toolTip;
};

constexpr NamedDriver namedDrivers[] = {
    {RCDDriver::QACK,           "QACK",                   "Byte 250 bits 1-0 (RW0A)"},
    {RCDDriver::QBCK,           "QBCK",                   "Byte 250 bits 3-2 (RW0A)"},
    {RCDDriver::QCCK,           "QCCK",                   "Byte 250 bits 5-4 (RW0A)"},
    {RCDDriver::QDCK,           "QDCK",                   "Byte 250 bits 7-6 (RW0A)"},
    {RCDDriver::AddressCommand, "Address/command (QxCA)", "Byte 252 bits 1-0 (RW0C)"},
    {RCDDriver::ChipSelect,     "Chip selects (QxCS_n)",  "Byte 252 bits 5-4 (RW0C)"},
    {RCDDriver::BCK,            "BCK (LRDIMM)",           "Byte 253 bits 4-3 (RW0D)"},
    {RCDDriver::BCOMAndBCS,     "BCOM, BCS_n (LRDIMM)",   "Byte 253 bits 1-0 (RW0D)"},
};

struct NamedSlewOutput {
  RCDSlewOutput output;
  const char*   name;
  const char*   toolTip;
};

constexpr NamedSlewOutput namedSlewOutputs[] = {
    {RCDSlewOutput::QCK,        "QCK (differential)",   "Byte 254 bits 1-0 (RW0E)"},
    {RCDSlewOutput::QCA,        "QCA",                  "Byte 254 bits 3-2 (RW0E)"},
    {RCDSlewOutput::QCS,        "QCS_n",                "Byte 254 bits 5-4 (RW0E)"},
    {RCDSlewOutput::BCOMAndBCS, "BCOM, BCS_n (LRDIMM)", "Byte 255 bits 1-0 (RW0F)"},
    {RCDSlewOutput::BCK,        "BCK (LRDIMM)",         "Byte 255 bits 3-2 (RW0F)"},
};

QComboBox* comboWith(const QStringList& items, const QString& toolTip) {
  auto* box = new QComboBox;
  box->addItems(items);
  box->setToolTip(toolTip);
  return box;
}

void addSectionLabel(QGridLayout* grid, const QString& text) {
  auto* label = new QLabel(QString("<b>%1</b>").arg(text));
  grid->addWidget(label, grid->rowCount(), 0, 1, 2);
}

void addLabelledRow(QGridLayout* grid, const QString& label, QWidget* widget) {
  const int row = grid->rowCount();
  grid->addWidget(new QLabel(label), row, 0);
  grid->addWidget(widget, row, 1);
}

}  // namespace

RegisteredAnnexGroup::RegisteredAnnexGroup(QWidget* parent) : QGroupBox(parent) {
  auto* grid = new QGridLayout(this);
  addClockOutputs(grid);
  addOutputEnables(grid);
  addDriveStrengths(grid);
  addSlewRates(grid);
  addDQSRttPark(grid);
  addMultiplexedRankFields(grid);
  addNote(grid);
}

void RegisteredAnnexGroup::addClockOutputs(QGridLayout* grid) {
  addSectionLabel(grid, tr("Clock outputs enabled (byte 248, RW08)"));
  auto* row = new QWidget;
  auto* layout = new QHBoxLayout(row);
  layout->setContentsMargins(0, 0, 0, 0);
  for (const NamedClockOutput& named : namedClockOutputs) {
    auto* box = new QCheckBox(named.name);
    layout->addWidget(box);
    clockOutputs.emplace_back(named.output, box);
    const RCDClockOutput output = named.output;
    connect(box, &QCheckBox::toggled, this, [this, output](bool enabled) {
      if (DDR5SPD* open = editableSPD()) open->rcdControlWords().setClockOutputEnabled(output, enabled);
    });
  }
  grid->addWidget(row, grid->rowCount(), 0, 1, 2);
}

void RegisteredAnnexGroup::addOutputEnables(QGridLayout* grid) {
  addSectionLabel(grid, tr("Outputs enabled (byte 249, RW09)"));
  int column = 0;
  int row = grid->rowCount();
  for (const NamedOutput& named : namedOutputs) {
    auto* box = new QCheckBox(named.name);
    grid->addWidget(box, row, column);
    outputEnables.emplace_back(named.output, box);
    const RCDOutput output = named.output;
    connect(box, &QCheckBox::toggled, this, [this, output](bool enabled) {
      if (DDR5SPD* open = editableSPD()) open->rcdControlWords().setOutputEnabled(output, enabled);
    });
    column = 1 - column;
    row += column == 0 ? 1 : 0;
  }
}

void RegisteredAnnexGroup::addDriveStrengths(QGridLayout* grid) {
  addSectionLabel(grid, tr("Drive strength (bytes 250, 252, 253)"));
  for (const NamedDriver& named : namedDrivers) {
    QComboBox* box = comboWith({tr("Light"), tr("Moderate"), tr("Strong")}, named.toolTip);
    addLabelledRow(grid, named.name, box);
    driveStrengths.emplace_back(named.driver, box);
    const RCDDriver driver = named.driver;
    connect(box, &QComboBox::currentIndexChanged, this, [this, driver](int index) {
      DDR5SPD* open = editableSPD();
      if (index >= 0 && open) open->rcdControlWords().setDriveStrength(driver, static_cast<RCDDriveStrength>(index));
    });
  }
}

void RegisteredAnnexGroup::addSlewRates(QGridLayout* grid) {
  addSectionLabel(grid, tr("Output slew rate (bytes 254-255)"));
  for (const NamedSlewOutput& named : namedSlewOutputs) {
    QComboBox* box = comboWith({tr("Moderate"), tr("Fast"), tr("Slow")}, named.toolTip);
    addLabelledRow(grid, named.name, box);
    slewRates.emplace_back(named.output, box);
    const RCDSlewOutput output = named.output;
    connect(box, &QComboBox::currentIndexChanged, this, [this, output](int index) {
      DDR5SPD* open = editableSPD();
      if (index >= 0 && open) open->rcdControlWords().setSlewRate(output, static_cast<RCDSlewRate>(index));
    });
  }
}

void RegisteredAnnexGroup::addDQSRttPark(QGridLayout* grid) {
  dqsRttPark = comboWith(
      {tr("Off"), tr("RZQ/1 (240 Ω)"), tr("RZQ/2 (120 Ω)"), tr("RZQ/3 (80 Ω)"), tr("RZQ/4 (60 Ω)"), tr("RZQ/5 (48 Ω)"), tr("RZQ/6 (40 Ω)"), tr("RZQ/7 (34 Ω)")},
      tr("Byte 256 bits 2-0 (DB RW86)"));
  addLabelledRow(grid, tr("DQS RTT_PARK (LRDIMM)"), dqsRttPark);
  connect(dqsRttPark, &QComboBox::currentIndexChanged, this, [this](int index) {
    DDR5SPD* open = editableSPD();
    if (index >= 0 && open && open->isRegistered()) open->registeredAnnex().setDQSRttPark(static_cast<DQSRttPark>(index));
  });
}

// Annex A.4: MRCD RW09 bit 7, RW0C bits 7-6 and the MDB bytes 256-257.
void RegisteredAnnexGroup::addMultiplexedRankFields(QGridLayout* grid) {
  addSectionLabel(grid, tr("MRDIMM only"));
  dcs1Input = new QCheckBox(tr("DCS1_n input enabled"));
  dcs1Input->setToolTip(tr("Byte 249 bit 7 (MRCD RW09)"));
  grid->addWidget(dcs1Input, grid->rowCount(), 0, 1, 2);
  connect(dcs1Input, &QCheckBox::toggled, this, [this](bool enabled) {
    if (DDR5SPD* open = multiplexedRankSPD()) open->multiplexedRankAnnex().setDCS1InputEnabled(enabled);
  });
  chipSelect1Output = comboWith({tr("Normal rank/mux mode"), tr("Disabled"), tr("Driven low")}, tr("Byte 252 bits 7-6 (MRCD RW0C)"));
  addLabelledRow(grid, tr("Q[B:A]CS1_n outputs"), chipSelect1Output);
  connect(chipSelect1Output, &QComboBox::currentIndexChanged, this, [this](int index) {
    DDR5SPD* open = multiplexedRankSPD();
    if (index >= 0 && open) open->multiplexedRankAnnex().setChipSelect1Output(static_cast<ChipSelect1Output>(index));
  });
  dutyCycleAdjuster = comboWith({tr("Configuration 0"), tr("Configuration 1")}, tr("Byte 256 bit 0: copy of the MDB's read-only PG[C]RWE0"));
  addLabelledRow(grid, tr("MDB duty cycle adjuster"), dutyCycleAdjuster);
  connect(dutyCycleAdjuster, &QComboBox::currentIndexChanged, this, [this](int index) {
    DDR5SPD* open = multiplexedRankSPD();
    if (index >= 0 && open) open->multiplexedRankAnnex().setDutyCycleAdjusterConfiguration(static_cast<unsigned char>(index));
  });
  receiverType = comboWith({tr("Unmatched"), tr("Matched")}, tr("Byte 257 bit 0: copy of the MDB's read-only PG[70]RWE1"));
  addLabelledRow(grid, tr("MDB DRAM interface receiver"), receiverType);
  connect(receiverType, &QComboBox::currentIndexChanged, this, [this](int index) {
    DDR5SPD* open = multiplexedRankSPD();
    if (index >= 0 && open) open->multiplexedRankAnnex().setDRAMInterfaceReceiver(static_cast<DRAMInterfaceReceiver>(index));
  });
}

void RegisteredAnnexGroup::addNote(QGridLayout* grid) {
  auto* note =
      new QLabel(tr("Only RDIMM, LRDIMM and MRDIMM modules have a registering clock driver; their chips are listed under Support devices. "
                    "LRDIMM fields are 0 on RDIMMs."));
  note->setWordWrap(true);
  grid->addWidget(note, grid->rowCount(), 0, 1, 2);
}

void RegisteredAnnexGroup::setSPDSource(formhelpers::SPDSource source) {
  spd = std::move(source);
}

DDR5SPD* RegisteredAnnexGroup::editableSPD() const {
  DDR5SPD* open = spd ? spd() : nullptr;
  return open != nullptr && open->hasRegisteringClockDriver() ? open : nullptr;
}

DDR5SPD* RegisteredAnnexGroup::multiplexedRankSPD() const {
  DDR5SPD* open = editableSPD();
  return open != nullptr && open->getModuleAnnex() == ModuleAnnex::MultiplexedRank ? open : nullptr;
}

void RegisteredAnnexGroup::reload() {
  const auto     blocked = profiletab::blockSignalsIn(this);
  const DDR5SPD* open = editableSPD();
  setEnabled(open != nullptr);
  showNotApplicable();
  if (open == nullptr) {
    return;
  }
  showControlWords(open->rcdControlWords());
  if (open->isRegistered()) {
    dqsRttPark->setCurrentIndex(static_cast<int>(open->registeredAnnex().getDQSRttPark()));
  } else {
    showMultiplexedRankFields(open->multiplexedRankAnnex());
  }
  dqsRttPark->setEnabled(open->isRegistered());
  for (QWidget* field : std::initializer_list<QWidget*>{dcs1Input, chipSelect1Output, dutyCycleAdjuster, receiverType}) {
    field->setEnabled(!open->isRegistered());
  }
}

void RegisteredAnnexGroup::showControlWords(const RCDControlWords& controlWords) {
  for (const auto& [output, box] : clockOutputs) {
    box->setChecked(controlWords.isClockOutputEnabled(output));
  }
  for (const auto& [output, box] : outputEnables) {
    box->setChecked(controlWords.isOutputEnabled(output));
  }
  for (const auto& [driver, box] : driveStrengths) {
    box->setCurrentIndex(comboIndex(controlWords.getDriveStrength(driver), RCDDriveStrength::Reserved));
  }
  for (const auto& [output, box] : slewRates) {
    box->setCurrentIndex(comboIndex(controlWords.getSlewRate(output), RCDSlewRate::Reserved));
  }
}

void RegisteredAnnexGroup::showMultiplexedRankFields(const MultiplexedRankAnnex& annex) {
  dcs1Input->setChecked(annex.isDCS1InputEnabled());
  chipSelect1Output->setCurrentIndex(comboIndex(annex.getChipSelect1Output(), ChipSelect1Output::Reserved));
  dutyCycleAdjuster->setCurrentIndex(annex.getDutyCycleAdjusterConfiguration());
  receiverType->setCurrentIndex(static_cast<int>(annex.getDRAMInterfaceReceiver()));
}

// Fields that don't apply to the module type show nothing.
void RegisteredAnnexGroup::showNotApplicable() {
  for (const auto& [output, box] : clockOutputs) {
    box->setChecked(false);
  }
  for (const auto& [output, box] : outputEnables) {
    box->setChecked(false);
  }
  for (const auto& [driver, box] : driveStrengths) {
    box->setCurrentIndex(-1);
  }
  for (const auto& [output, box] : slewRates) {
    box->setCurrentIndex(-1);
  }
  dqsRttPark->setCurrentIndex(-1);
  dcs1Input->setChecked(false);
  chipSelect1Output->setCurrentIndex(-1);
  dutyCycleAdjuster->setCurrentIndex(-1);
  receiverType->setCurrentIndex(-1);
}
