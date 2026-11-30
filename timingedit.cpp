#include "timingedit.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <algorithm>

namespace {

constexpr int timeMaximum = 65535;
constexpr int lowerLimitMaximum = 99;
constexpr int defaultTicksMaximum = 200;
// Widest tick count any row allows (tRFC*), so every ticks column is the same width.
constexpr int widestTicksMaximum = 2000;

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
ColumnWidths columnWidths(const QWidget *widget) {
  const QFontMetrics plain(widget->font());
  const QFontMetrics bold(boldFont(widget->font()));
  constexpr int padding = 8;
  return {
      std::max({80, plain.horizontalAdvance("tCCD_L_WR2") + padding, bold.horizontalAdvance("Name") + padding}),
      std::max(spinBoxWidth(timeMaximum), bold.horizontalAdvance("Value") + padding),
      std::max(spinBoxWidth(lowerLimitMaximum), bold.horizontalAdvance("Lower Tick Limit") + padding),
      std::max(spinBoxWidth(widestTicksMaximum), bold.horizontalAdvance("Ticks") + padding),
  };
}

QHBoxLayout *rowLayout(QWidget *widget) {
  auto *layout = new QHBoxLayout(widget);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(6);
  return layout;
}

QSpinBox *makeSpinBox(QWidget *parent, const char *name, int maximum, int width) {
  auto *box = new QSpinBox(parent);
  box->setObjectName(name);
  box->setMaximum(maximum);
  box->setFixedWidth(width);
  return box;
}

}  // namespace

TimingEdit::TimingEdit(QWidget *parent) : QWidget(parent) {
  const ColumnWidths widths = columnWidths(this);

  nameLabel = new QLabel(this);
  nameLabel->setObjectName("name");
  nameLabel->setFixedWidth(widths.name);

  timeBox = makeSpinBox(this, "time", timeMaximum, widths.time);
  ticksBox = makeSpinBox(this, "ticks", defaultTicksMaximum, widths.ticks);
  ticksBox->setAlignment(Qt::AlignCenter);

  ticksLabel = new QLabel("0", this);
  ticksLabel->setObjectName("ticksLabel");
  ticksLabel->setFixedWidth(widths.ticks);
  ticksLabel->setAlignment(Qt::AlignCenter);
  ticksLabel->hide();

  lowerLimitColumn = new QWidget(this);
  lowerLimitColumn->setFixedWidth(widths.lowerLimit);
  lowerLimitBox = makeSpinBox(lowerLimitColumn, "lowerLimit", lowerLimitMaximum, spinBoxWidth(lowerLimitMaximum));
  QHBoxLayout *lowerLimitLayout = rowLayout(lowerLimitColumn);
  lowerLimitLayout->addWidget(lowerLimitBox);
  lowerLimitLayout->addStretch();
  lowerLimitColumn->hide();

  QHBoxLayout *layout = rowLayout(this);
  layout->addWidget(nameLabel);
  layout->addWidget(timeBox);
  layout->addWidget(lowerLimitColumn);
  layout->addWidget(ticksBox);
  layout->addWidget(ticksLabel);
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

void TimingEdit::setLabel(const QString &text) {
  nameLabel->setText(text);
}

bool TimingEdit::isLowerLimitVisible() const {
  return !lowerLimitColumn->isHidden();
}

void TimingEdit::setLowerLimitVisible(bool visible) {
  lowerLimitColumn->setVisible(visible);
}

bool TimingEdit::areTicksEditable() const {
  return !ticksBox->isHidden();
}

void TimingEdit::setTicksEditable(bool editable) {
  if (editable) {
    ticksBox->setValue(ticksLabel->text().toInt());
  }
  ticksBox->setVisible(editable);
  ticksLabel->setVisible(!editable);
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
  return areTicksEditable() ? ticksBox->value() : ticksLabel->text().toInt();
}

void TimingEdit::setTicks(int value) {
  // The label shows the value as given; the spin box clamps to ticksMaximum.
  ticksLabel->setText(QString::number(value));
  if (areTicksEditable()) {
    ticksBox->setValue(value);
  }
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

TimingHeader::TimingHeader(QWidget *parent) : QWidget(parent) {
  const ColumnWidths widths = columnWidths(this);
  const QFont bold = boldFont(font());

  auto title = [&](const char *text, int width, Qt::Alignment alignment) {
    auto *label = new QLabel(text, this);
    label->setFont(bold);
    label->setFixedWidth(width);
    label->setAlignment(alignment | Qt::AlignVCenter);
    return label;
  };

  QHBoxLayout *layout = rowLayout(this);
  layout->addWidget(title("Name", widths.name, Qt::AlignLeft));
  layout->addWidget(title("Value", widths.time, Qt::AlignHCenter));
  lowerLimitTitle = title("Lower Tick Limit", widths.lowerLimit, Qt::AlignLeft);
  lowerLimitTitle->hide();
  layout->addWidget(lowerLimitTitle);
  layout->addWidget(title("Ticks", widths.ticks, Qt::AlignHCenter));
  layout->addStretch();
}

bool TimingHeader::isLowerLimitVisible() const {
  return !lowerLimitTitle->isHidden();
}

void TimingHeader::setLowerLimitVisible(bool visible) {
  lowerLimitTitle->setVisible(visible);
}
