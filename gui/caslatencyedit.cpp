#include "caslatencyedit.h"

#include <QCheckBox>
#include <QGridLayout>

namespace {

constexpr int rowsPerColumn = 5;

}  // namespace

CASLatencyEdit::CASLatencyEdit(QWidget* parent) : QWidget(parent) {
  auto* layout = new QGridLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setHorizontalSpacing(6);
  layout->setVerticalSpacing(0);

  for (int cl = minCL; cl <= maxCL; cl += 2) {
    const int index = (cl - minCL) / 2;
    auto*     box = new QCheckBox(QString("CL%1").arg(cl), this);
    box->setObjectName(QString("cbCL%1").arg(cl));
    connect(box, &QCheckBox::toggled, this, [this, cl](bool checked) { emit supportedChanged(cl, checked); });
    layout->addWidget(box, index % rowsPerColumn, index / rowsPerColumn);
    checkBoxes.push_back(box);
  }

  // Matches the layout the hand-placed grid had in Designer.
  checkBoxes.front()->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QCheckBox* CASLatencyEdit::checkBox(int cl) const {
  if (cl < minCL || cl > maxCL || cl % 2 != 0) {
    return nullptr;
  }
  return checkBoxes[(cl - minCL) / 2];
}

bool CASLatencyEdit::isSupported(int cl) const {
  QCheckBox* box = checkBox(cl);
  return box != nullptr && box->isChecked();
}

void CASLatencyEdit::setSupported(int cl, bool supported) {
  if (QCheckBox* box = checkBox(cl)) {
    box->setChecked(supported);
  }
}

void CASLatencyEdit::clear() {
  for (QCheckBox* box : checkBoxes) {
    box->setChecked(false);
  }
}
