#ifndef CASLATENCYEDIT_H
#define CASLATENCYEDIT_H

#include <QWidget>
#include <vector>

class QCheckBox;

// Checkbox grid for the supported CAS latencies, CL20 to CL98 in steps of 2.
// Each column holds five consecutive latencies (CL20-28, CL30-38, ...).
//
// Use it from Designer by promoting a QWidget to CASLatencyEdit (header
// "caslatencyedit.h").
class CASLatencyEdit : public QWidget {
  Q_OBJECT

 public:
  static constexpr int minCL = 20;
  static constexpr int maxCL = 98;

  explicit CASLatencyEdit(QWidget *parent = nullptr);

  bool isSupported(int cl) const;
  void setSupported(int cl, bool supported);

  // Unchecks every latency.
  void clear();

 signals:
  // Fires for user and programmatic changes alike.
  void supportedChanged(int cl, bool supported);

 private:
  QCheckBox *checkBox(int cl) const;

  std::vector<QCheckBox *> checkBoxes;  // index (cl - minCL) / 2
};

#endif  // CASLATENCYEDIT_H
