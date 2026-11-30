#ifndef HEXVIEWTAB_H
#define HEXVIEWTAB_H

#include <QAbstractTableModel>
#include <QByteArray>
#include <QWidget>

#include "formhelpers.h"

class QLabel;
class QTableView;

// The SPD bytes, 16 per row with their ASCII, marking the bytes that differ
// from the baseline (the file as last opened or saved).
class HexBytesModel : public QAbstractTableModel {
  Q_OBJECT

 public:
  static constexpr int bytesPerRow = 16;
  static constexpr int asciiColumn = bytesPerRow;

  using QAbstractTableModel::QAbstractTableModel;

  void setBytes(const QByteArray& current, const QByteArray& baseline);
  int  changedByteCount() const;

  int      rowCount(const QModelIndex& parent = QModelIndex()) const override;
  int      columnCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

 private:
  bool     isChanged(const int offset) const;
  bool     rowHasChange(const int row) const;
  QVariant byteData(const int offset, const int role) const;
  QVariant asciiData(const int row, const int role) const;

  QByteArray current;
  QByteArray baseline;
};

// "Hex" tab: the whole file in hex, read-only, with changed bytes highlighted.
class HexViewTab : public QWidget {
  Q_OBJECT

 public:
  explicit HexViewTab(QWidget* parent = nullptr);

  void setSPDSource(formhelpers::SPDSource);
  // The bytes changes are counted against, e.g. after opening or saving.
  void setBaseline(const QByteArray&);
  void reload();

 private:
  HexBytesModel*         model;
  QTableView*            view;
  QLabel*                summary;
  QByteArray             baseline;
  formhelpers::SPDSource spd;
};

#endif  // HEXVIEWTAB_H
