#include "organizationtab.h"

#include <QComboBox>
#include <QSpinBox>
#include <array>

#include "./ui_organizationtab.h"
#include "profiletab.h"

using formhelpers::indexOf;
using profiletab::findWidget;

namespace {

// Item i of each combo box shows values[i].
constexpr std::array<unsigned short, 4> subChannelItems{1, 2, 4, 8};
constexpr std::array<unsigned short, 4> primaryBusWidthItems{8, 16, 32, 64};
constexpr std::array<unsigned short, 3> busWidthExtensionItems{0, 4, 8};
constexpr int                           symmetricalItem = 0;
constexpr int                           asymmetricalItem = 1;

}  // namespace

OrganizationTab::OrganizationTab(QWidget* parent) : QWidget(parent), ui(new Ui::OrganizationTab) {
  ui->setupUi(this);
  fillRawCardDesigns();
  connectOrganization();
  connectDimensions();
}

OrganizationTab::~OrganizationTab() {
  delete ui;
}

QComboBox* OrganizationTab::combo(const char* name) {
  return findWidget<QComboBox>(this, name);
}

void OrganizationTab::setSPDSource(formhelpers::SPDSource source) {
  spd = std::move(source);
  auto secondSDRAM = [source = spd]() -> SDRAMPackage* { return source() ? &source()->secondSDRAM : nullptr; };
  auto firstSDRAM = [source = spd]() -> SDRAMPackage* { return source() ? &source()->firstSDRAM : nullptr; };
  secondSDRAMForm = std::make_unique<SDRAMPackageForm>(this, "_2", secondSDRAM);
  ui->groupBoxFirstRefresh->setPackageSource(firstSDRAM);
  ui->groupBoxSecondRefresh->setPackageSource(secondSDRAM);
}

// Raw card designs are listed by name; the item data is the code.
void OrganizationTab::fillRawCardDesigns() {
  QComboBox* designs = combo("cbRawCardDesign");
  for (unsigned char code = 0; code <= rawCardDesignNone; code++) {
    const QString name = QString::fromStdString(rawCardDesignName(code));
    if (!name.isEmpty()) {
      designs->addItem(code == rawCardDesignNone ? tr("ZZ (no JEDEC reference design)") : name, code);
    }
  }
}

void OrganizationTab::connectOrganization() {
  connect(combo("cbPackageRanks"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setPackageRanks(index + 1);
  });
  connect(combo("cbRankMix"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index < 0 || !spd()) {
      return;
    }
    spd()->setAsymmetrical(index == asymmetricalItem);
    reload();  // the second SDRAM was cleared or copied from the first
  });
  connect(combo("cbSubChannels"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setSubChannels(subChannelItems[index]);
  });
  connect(combo("cbPrimaryBusWidth"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setPrimaryBusWidth(primaryBusWidthItems[index]);
  });
  connect(combo("cbBusWidthExtension"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setBusWidthExtension(busWidthExtensionItems[index]);
  });
}

void OrganizationTab::connectDimensions() {
  connect(combo("cbNominalHeight"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setNominalHeightCode(index);
  });
  connect(combo("cbThicknessFront"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setMaximumThicknessCode(ModuleSide::Front, index);
  });
  connect(combo("cbThicknessBack"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && spd()) spd()->setMaximumThicknessCode(ModuleSide::Back, index);
  });
  QComboBox* design = combo("cbRawCardDesign");
  auto*      revision = findWidget<QSpinBox>(this, "sbRawCardRevision");
  auto       storeRawCard = [this, design, revision] {
    if (design->currentIndex() < 0 || !spd()) {
      return;
    }
    spd()->setReferenceRawCard({static_cast<unsigned char>(design->currentData().toUInt()), static_cast<unsigned char>(revision->value())});
    showDimensions(*spd());
  };
  connect(design, &QComboBox::currentIndexChanged, this, storeRawCard);
  connect(revision, &QSpinBox::valueChanged, this, storeRawCard);
}

void OrganizationTab::reload() {
  const DDR5SPD* open = spd ? spd() : nullptr;
  if (open == nullptr) {
    return;
  }
  const auto blocked = profiletab::blockSignalsIn(this);
  showOrganization(*open);
  showDimensions(*open);
  showSecondSDRAM(*open);
  ui->groupBoxFirstRefresh->reload();
}

void OrganizationTab::showOrganization(const DDR5SPD& open) {
  combo("cbPackageRanks")->setCurrentIndex(open.getPackageRanks() - 1);
  combo("cbRankMix")->setCurrentIndex(open.isAsymmetrical() ? asymmetricalItem : symmetricalItem);
  combo("cbSubChannels")->setCurrentIndex(indexOf(subChannelItems, open.getSubChannels()));
  combo("cbPrimaryBusWidth")->setCurrentIndex(indexOf(primaryBusWidthItems, open.getPrimaryBusWidth()));
  combo("cbBusWidthExtension")->setCurrentIndex(indexOf(busWidthExtensionItems, open.getBusWidthExtension()));
}

void OrganizationTab::showDimensions(const DDR5SPD& open) {
  const QSignalBlocker designBlocker(combo("cbRawCardDesign"));
  auto*                revision = findWidget<QSpinBox>(this, "sbRawCardRevision");
  const QSignalBlocker revisionBlocker(revision);
  combo("cbNominalHeight")->setCurrentIndex(open.getNominalHeightCode());
  combo("cbThicknessFront")->setCurrentIndex(open.getMaximumThicknessCode(ModuleSide::Front));
  combo("cbThicknessBack")->setCurrentIndex(open.getMaximumThicknessCode(ModuleSide::Back));
  const RawCard rawCard = open.getReferenceRawCard();
  combo("cbRawCardDesign")->setCurrentIndex(combo("cbRawCardDesign")->findData(rawCard.design));
  const bool hasDesign = rawCard.design != rawCardDesignNone;
  revision->setEnabled(hasDesign);
  revision->setValue(hasDesign ? rawCard.revision : 0);
}

// Symmetrical modules have no second SDRAM.
void OrganizationTab::showSecondSDRAM(const DDR5SPD& open) {
  const bool asymmetrical = open.isAsymmetrical();
  findWidget<QWidget>(this, "groupBoxSDRAM_2")->setEnabled(asymmetrical);
  ui->groupBoxSecondRefresh->setEnabled(asymmetrical);
  secondSDRAMForm->reload();
  ui->groupBoxSecondRefresh->reload();
}
