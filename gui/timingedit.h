#ifndef TIMINGEDIT_H
#define TIMINGEDIT_H

#include <QWidget>

class QLabel;
class QSpinBox;

// One editable memory timing: its name, the time in picoseconds, an optional
// lower limit in clock cycles, and the equivalent number of ticks. Editing
// either the time or the ticks lets the caller update the other.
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
  Q_PROPERTY(int ticksMaximum READ ticksMaximum WRITE setTicksMaximum)

 public:
  explicit TimingEdit(QWidget* parent = nullptr);

  QString label() const;
  void    setLabel(const QString&);

  bool isLowerLimitVisible() const;
  void setLowerLimitVisible(bool);

  int  ticksMaximum() const;
  void setTicksMaximum(int);

  int  time() const;
  void setTime(int);
  int  ticks() const;
  void setTicks(int);
  // Ticks are only meaningful with a cycle time; without one the box is
  // disabled and says so.
  void setTicksEditable(bool);
  int  lowerLimit() const;
  void setLowerLimit(int);

  // Resets all three values to zero.
  void clear();

 signals:
  // Forwarded from the spin boxes. timeChanged and lowerLimitChanged also fire
  // for setTime()/setLowerLimit(); ticksChanged only fires for user edits
  // (not setTicks()), and typing only emits it on Enter, arrow keys or focus
  // loss, because callers may round the ticks to a value the profile can store.
  void timeChanged(int);
  void ticksChanged(int);
  void lowerLimitChanged(int);
  void timeEditingFinished();
  void ticksEditingFinished();
  void lowerLimitEditingFinished();

 private:
  QLabel*   nameLabel;
  QSpinBox* timeBox;
  QSpinBox* lowerLimitBox;
  QWidget*  lowerLimitColumn;  // as wide as its title, with the narrower box left-aligned
  QSpinBox* ticksBox;
};

// Column titles for a stack of TimingEdit rows ("Name  Value  Ticks  [Lower
// Limit]"), sized to line up with them.
class TimingHeader : public QWidget {
  Q_OBJECT
  Q_PROPERTY(bool lowerLimitVisible READ isLowerLimitVisible WRITE setLowerLimitVisible)

 public:
  explicit TimingHeader(QWidget* parent = nullptr);

  bool isLowerLimitVisible() const;
  void setLowerLimitVisible(bool);

 private:
  QLabel* lowerLimitTitle;
};

#endif  // TIMINGEDIT_H
