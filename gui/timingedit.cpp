#include "timingedit.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <algorithm>

namespace {

constexpr int timeMaximum = 65535;
constexpr int lowerLimitMaximum = 99;
constexpr int defaultTicksMaximum = 200;
// Widest tick count any row allows (XMP/EXPO tRFC*), so every ticks column is the same width.
constexpr int widestTicksMaximum = 4000;

// Column headings; each column is at least as wide as its heading.
constexpr const char* nameHeading = "Name";
constexpr const char* timeHeading = "Value";
constexpr const char* ticksHeading = "Ticks";
constexpr const char* lowerLimitHeading = "Lower Limit";

struct ColumnWidths {
  int name;
  int time;
  int lowerLimit;
  int ticks;
};

QFont boldFont(QFont font) {
  font.setBold(true);
  return font;
}

int spinBoxWidth(int maximum) {
  QSpinBox box;
  box.setMaximum(maximum);
  return box.sizeHint().width();
}

// Shared by TimingEdit and TimingHeader so rows and titles line up. Each
// column fits both its widest content and its bold title.
ColumnWidths columnWidths(const QWidget* widget) {
  const QFontMetrics plain(widget->font());
  const QFontMetrics bold(boldFont(widget->font()));
  constexpr int      padding = 8;
  return {
      std::max({80, plain.horizontalAdvance("tCCD_L_WR2") + padding, bold.horizontalAdvance(nameHeading) + padding}),
      std::max(spinBoxWidth(timeMaximum), bold.horizontalAdvance(timeHeading) + padding),
      std::max(spinBoxWidth(lowerLimitMaximum), bold.horizontalAdvance(lowerLimitHeading) + padding),
      std::max(spinBoxWidth(widestTicksMaximum), bold.horizontalAdvance(ticksHeading) + padding),
  };
}

QHBoxLayout* rowLayout(QWidget* widget) {
  auto* layout = new QHBoxLayout(widget);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(6);
  return layout;
}

QSpinBox* makeSpinBox(QWidget* parent, const char* name, int maximum, int width) {
  auto* box = new QSpinBox(parent);
  box->setObjectName(name);
  box->setMaximum(maximum);
  box->setFixedWidth(width);
  return box;
}

}  // namespace

TimingEdit::TimingEdit(QWidget* parent) : QWidget(parent) {
  const ColumnWidths widths = columnWidths(this);

  nameLabel = new QLabel(this);
  nameLabel->setObjectName("name");
  nameLabel->setFixedWidth(widths.name);

  timeBox = makeSpinBox(this, "time", timeMaximum, widths.time);
  ticksBox = makeSpinBox(this, "ticks", defaultTicksMaximum, widths.ticks);
  ticksBox->setAlignment(Qt::AlignCenter);
  ticksBox->setKeyboardTracking(false);

  lowerLimitColumn = new QWidget(this);
  lowerLimitColumn->setFixedWidth(widths.lowerLimit);
  lowerLimitBox = makeSpinBox(lowerLimitColumn, "lowerLimit", lowerLimitMaximum, spinBoxWidth(lowerLimitMaximum));
  QHBoxLayout* lowerLimitLayout = rowLayout(lowerLimitColumn);
  lowerLimitLayout->addWidget(lowerLimitBox);
  lowerLimitLayout->addStretch();
  lowerLimitColumn->hide();

  QHBoxLayout* layout = rowLayout(this);
  layout->addWidget(nameLabel);
  layout->addWidget(timeBox);
  layout->addWidget(ticksBox);
  layout->addWidget(lowerLimitColumn);
  layout->addStretch();

  connect(timeBox, &QSpinBox::valueChanged, this, &TimingEdit::timeChanged);
  connect(ticksBox, &QSpinBox::valueChanged, this, &TimingEdit::ticksChanged);
  connect(lowerLimitBox, &QSpinBox::valueChanged, this, &TimingEdit::lowerLimitChanged);
  connect(timeBox, &QSpinBox::editingFinished, this, &TimingEdit::timeEditingFinished);
  connect(ticksBox, &QSpinBox::editingFinished, this, &TimingEdit::ticksEditingFinished);
  connect(lowerLimitBox, &QSpinBox::editingFinished, this, &TimingEdit::lowerLimitEditingFinished);
}

QString TimingEdit::label() const {
  return nameLabel->text();
}

void TimingEdit::setLabel(const QString& text) {
  nameLabel->setText(text);
}

bool TimingEdit::isLowerLimitVisible() const {
  return !lowerLimitColumn->isHidden();
}

void TimingEdit::setLowerLimitVisible(bool visible) {
  lowerLimitColumn->setVisible(visible);
}

int TimingEdit::ticksMaximum() const {
  return ticksBox->maximum();
}

void TimingEdit::setTicksMaximum(int maximum) {
  ticksBox->setMaximum(maximum);
}

int TimingEdit::time() const {
  return timeBox->value();
}

void TimingEdit::setTime(int value) {
  timeBox->setValue(value);
}

int TimingEdit::ticks() const {
  return ticksBox->value();
}

void TimingEdit::setTicks(int value) {
  // Showing ticks is not an edit: the box clamps to ticksMaximum, and a
  // clamped value must not be written back to the profile as if typed.
  const QSignalBlocker blocker(ticksBox);
  ticksBox->setValue(value);
}

void TimingEdit::setTicksEditable(bool editable) {
  ticksBox->setEnabled(editable);
  ticksBox->setToolTip(editable ? QString() : tr("Set the minimum cycle time to edit ticks."));
}

int TimingEdit::lowerLimit() const {
  return lowerLimitBox->value();
}

void TimingEdit::setLowerLimit(int value) {
  lowerLimitBox->setValue(value);
}

void TimingEdit::clear() {
  setTime(0);
  setTicks(0);
  setLowerLimit(0);
}

TimingHeader::TimingHeader(QWidget* parent) : QWidget(parent) {
  const ColumnWidths widths = columnWidths(this);
  const QFont        bold = boldFont(font());

  auto title = [&](const char* text, int width, Qt::Alignment alignment) {
    auto* label = new QLabel(text, this);
    label->setFont(bold);
    label->setFixedWidth(width);
    label->setAlignment(alignment | Qt::AlignVCenter);
    return label;
  };

  QHBoxLayout* layout = rowLayout(this);
  layout->addWidget(title(nameHeading, widths.name, Qt::AlignLeft));
  layout->addWidget(title(timeHeading, widths.time, Qt::AlignHCenter));
  layout->addWidget(title(ticksHeading, widths.ticks, Qt::AlignHCenter));
  lowerLimitTitle = title(lowerLimitHeading, widths.lowerLimit, Qt::AlignLeft);
  lowerLimitTitle->hide();
  layout->addWidget(lowerLimitTitle);
  layout->addStretch();
}

bool TimingHeader::isLowerLimitVisible() const {
  return !lowerLimitTitle->isHidden();
}

void TimingHeader::setLowerLimitVisible(bool visible) {
  lowerLimitTitle->setVisible(visible);
}
