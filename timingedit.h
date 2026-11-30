#ifndef TIMINGEDIT_H
#define TIMINGEDIT_H

#include <QWidget>

class QLabel;
class QSpinBox;

// One editable memory timing: its name, the time in picoseconds, an optional
// lower limit in clock cycles, and the equivalent number of ticks. Ticks are
// a spin box (JEDEC tab) or, with ticksEditable off, a read-only label (XMP
// and EXPO tabs).
//
//   tRRD_L  [ 5000 ]  [ 8 ]  [ 14 ]
//   name     time      lower  ticks
//
// Use it from Designer by promoting a QWidget to TimingEdit (header
// "timingedit.h") and setting the "label" property. TimingHeader draws the
// matching column titles. Every instance uses the same column widths, so
// stacked rows line up.
class TimingEdit : public QWidget {
  Q_OBJECT
  Q_PROPERTY(QString label READ label WRITE setLabel)
  Q_PROPERTY(bool lowerLimitVisible READ isLowerLimitVisible WRITE setLowerLimitVisible)
  Q_PROPERTY(bool ticksEditable READ areTicksEditable WRITE setTicksEditable)
  Q_PROPERTY(int ticksMaximum READ ticksMaximum WRITE setTicksMaximum)

 public:
  explicit TimingEdit(QWidget *parent = nullptr);

  QString label() const;
  void setLabel(const QString &);

  bool isLowerLimitVisible() const;
  void setLowerLimitVisible(bool);

  bool areTicksEditable() const;
  void setTicksEditable(bool);

  int ticksMaximum() const;
  void setTicksMaximum(int);

  int time() const;
  void setTime(int);
  int ticks() const;
  void setTicks(int);
  int lowerLimit() const;
  void setLowerLimit(int);

  // Resets all three values to zero.
  void clear();

 signals:
  // Forwarded from the spin boxes, so they also fire on programmatic changes.
  // The ticks signals only come from the editable ticks spin box.
  void timeChanged(int);
  void ticksChanged(int);
  void lowerLimitChanged(int);
  void timeEditingFinished();
  void ticksEditingFinished();
  void lowerLimitEditingFinished();

 private:
  QLabel *nameLabel;
  QSpinBox *timeBox;
  QSpinBox *lowerLimitBox;
  QWidget *lowerLimitColumn;  // as wide as its title, with the narrower box left-aligned
  QSpinBox *ticksBox;
  QLabel *ticksLabel;
};

// Column titles for a stack of TimingEdit rows ("Name  Value  [Lower Tick
// Limit]  Ticks"), sized to line up with them.
class TimingHeader : public QWidget {
  Q_OBJECT
  Q_PROPERTY(bool lowerLimitVisible READ isLowerLimitVisible WRITE setLowerLimitVisible)

 public:
  explicit TimingHeader(QWidget *parent = nullptr);

  bool isLowerLimitVisible() const;
  void setLowerLimitVisible(bool);

 private:
  QLabel *lowerLimitTitle;
};

#endif  // TIMINGEDIT_H
