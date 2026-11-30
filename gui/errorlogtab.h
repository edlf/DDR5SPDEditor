#ifndef ERRORLOGTAB_H
#define ERRORLOGTAB_H

#include <QWidget>

#include "formhelpers.h"

class QLabel;
class QTableWidget;
struct ErrorLog;

// "Error logs" tab: the BIOS error logs in the end-user bytes 640-1023
// (JESD400-5D section 21), decoded, one row per log. Read-only.
class ErrorLogTab : public QWidget {
  Q_OBJECT

 public:
  explicit ErrorLogTab(QWidget* parent = nullptr);

  void setSPDSource(formhelpers::SPDSource);
  void reload();

 private:
  void addRow(const ErrorLog&);

  QLabel*                summary;
  QTableWidget*          table;
  formhelpers::SPDSource spd;
};

#endif  // ERRORLOGTAB_H
