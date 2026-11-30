#include "hexviewtab.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QTableView>
#include <QVBoxLayout>

namespace {

const QColor changedBackground(255, 170, 0, 140);

unsigned char byteAt(const QByteArray& bytes, const int offset) {
  return static_cast<unsigned char>(bytes[offset]);
}

QString hexByte(const unsigned char byte) {
  return QString("%1").arg(byte, 2, 16, QChar('0')).toUpper();
}

QChar printable(const unsigned char byte) {
  return byte >= 0x20 && byte < 0x7F ? QChar(byte) : QChar('.');
}

}  // namespace

void HexBytesModel::setBytes(const QByteArray& currentIn, const QByteArray& baselineIn) {
  beginResetModel();
  current = currentIn;
  baseline = baselineIn;
  endResetModel();
}

// A byte past the end of the baseline counts as changed.
bool HexBytesModel::isChanged(const int offset) const {
  return offset >= baseline.size() || byteAt(baseline, offset) != byteAt(current, offset);
}

bool HexBytesModel::rowHasChange(const int row) const {
  for (int offset = row * bytesPerRow; offset < std::min<int>(current.size(), (row + 1) * bytesPerRow); offset++) {
    if (isChanged(offset)) {
      return true;
    }
  }
  return false;
}

int HexBytesModel::changedByteCount() const {
  int changed = 0;
  for (int offset = 0; offset < current.size(); offset++) {
    changed += isChanged(offset) ? 1 : 0;
  }
  return changed;
}

int HexBytesModel::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : (current.size() + bytesPerRow - 1) / bytesPerRow;
}

int HexBytesModel::columnCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : bytesPerRow + 1;
}

QVariant HexBytesModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid()) {
    return {};
  }
  if (index.column() == asciiColumn) {
    return asciiData(index.row(), role);
  }
  const int offset = index.row() * bytesPerRow + index.column();
  return offset < current.size() ? byteData(offset, role) : QVariant();
}

QVariant HexBytesModel::byteData(const int offset, const int role) const {
  const bool changed = isChanged(offset);
  switch (role) {
    case Qt::DisplayRole:
      return hexByte(byteAt(current, offset));
    case Qt::BackgroundRole:
      return changed ? QVariant(changedBackground) : QVariant();
    case Qt::TextAlignmentRole:
      return Qt::AlignCenter;
    case Qt::ToolTipRole: {
      const QString where = tr("Byte %1 (0x%2)").arg(offset).arg(offset, 3, 16, QChar('0'));
      if (!changed) {
        return where;
      }
      const QString was = offset < baseline.size() ? hexByte(byteAt(baseline, offset)) : tr("absent");
      return tr("%1: was %2, now %3").arg(where, was, hexByte(byteAt(current, offset)));
    }
    default:
      return {};
  }
}

QVariant HexBytesModel::asciiData(const int row, const int role) const {
  if (role == Qt::BackgroundRole) {
    return rowHasChange(row) ? QVariant(changedBackground.lighter(130)) : QVariant();
  }
  if (role != Qt::DisplayRole) {
    return {};
  }
  QString text;
  for (int offset = row * bytesPerRow; offset < std::min<int>(current.size(), (row + 1) * bytesPerRow); offset++) {
    text += printable(byteAt(current, offset));
  }
  return text;
}

QVariant HexBytesModel::headerData(int section, Qt::Orientation orientation, int role) const {
  if (role != Qt::DisplayRole) {
    return {};
  }
  if (orientation == Qt::Vertical) {
    return QString("0x%1").arg(section * bytesPerRow, 3, 16, QChar('0'));
  }
  return section == asciiColumn ? tr("ASCII") : QString::number(section, 16).toUpper();
}

HexViewTab::HexViewTab(QWidget* parent) : QWidget(parent), model(new HexBytesModel(this)), view(new QTableView), summary(new QLabel) {
  auto* layout = new QVBoxLayout(this);
  layout->addWidget(summary);
  view->setModel(model);
  view->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  view->setEditTriggers(QAbstractItemView::NoEditTriggers);
  view->setSelectionMode(QAbstractItemView::ContiguousSelection);
  view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  view->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  view->verticalHeader()->setFont(view->font());
  layout->addWidget(view);
}

void HexViewTab::setSPDSource(formhelpers::SPDSource source) {
  spd = std::move(source);
}

void HexViewTab::setBaseline(const QByteArray& bytes) {
  baseline = bytes;
  reload();
}

void HexViewTab::reload() {
  const DDR5SPD* open = spd ? spd() : nullptr;
  if (open == nullptr) {
    model->setBytes({}, {});
    summary->clear();
    return;
  }
  model->setBytes(open->getBytes(), baseline);
  const int changed = model->changedByteCount();
  summary->setText(changed == 0 ? tr("%1 bytes, none changed since the file was opened or saved.").arg(open->getBytes().size())
                                : tr("%1 bytes; %n changed since the file was opened or saved (highlighted; hover for the old value). "
                                     "Saving also updates the checksums.",
                                     "", changed)
                                      .arg(open->getBytes().size()));
}
