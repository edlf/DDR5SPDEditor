#include "errorlogtab.h"

#include <QHeaderView>
#include <QLabel>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <array>

#include "errorlog.h"

namespace {

QString hexOffset(const size_t offset) {
  return QString("%1 (0x%2)").arg(offset).arg(offset, 3, 16, QChar('0'));
}

QString timestampText(const ErrorLogTimestamp& time) {
  return QString("%1-%2-%3 %4:%5:%6")
      .arg(time.year)
      .arg(time.month, 2, 10, QChar('0'))
      .arg(time.day, 2, 10, QChar('0'))
      .arg(time.hour, 2, 10, QChar('0'))
      .arg(time.minute, 2, 10, QChar('0'))
      .arg(time.second, 2, 10, QChar('0'));
}

// Byte n+4 bits 4-0 (Table 171).
QString errorsText(const ErrorLog& log) {
  if (log.type != dramErrorLogType) {
    return QObject::tr("Log type %1 (reserved)").arg(log.type);
  }
  QStringList errors;
  if (log.uncorrectableError) errors << QObject::tr("Uncorrectable");
  if (log.correctableError) errors << QObject::tr("Correctable");
  if (log.errorCheckScrubError) errors << QObject::tr("ECS");
  if (log.hPPRRequired) errors << QObject::tr("hPPR required");
  if (log.pprResourceError) errors << QObject::tr("PPR resource");
  return errors.isEmpty() ? QObject::tr("None flagged") : errors.join(", ");
}

QString ranksText(const std::array<bool, 2>& ranks) {
  QStringList selected;
  for (size_t rank = 0; rank < ranks.size(); rank++) {
    if (ranks[rank]) selected << QString::number(rank);
  }
  return selected.isEmpty() ? "-" : selected.join("+");
}

QString devicesText(const std::array<bool, dqsPerSubChannel>& devices) {
  QStringList selected;
  for (size_t dqs = 0; dqs < devices.size(); dqs++) {
    if (devices[dqs]) selected << QString("DQS%1").arg(dqs);
  }
  return selected.isEmpty() ? "-" : selected.join(" ");
}

QString addressText(const DRAMErrorLocation& location) {
  return QObject::tr("CID %1%2, BG %3, BA %4, row 0x%5, column 0x%6, PS %7%8")
      .arg(location.chipID)
      .arg(location.chipID3OrRow17 ? QObject::tr(" (CID3/R17 set)") : "")
      .arg(location.bankGroup)
      .arg(location.bankAddress)
      .arg(location.row, 0, 16)
      .arg(location.column, 0, 16)
      .arg(location.pseudoChannel ? 1 : 0)
      .arg(location.parity ? QObject::tr(", parity") : "");
}

QString temperatureText(const unsigned char code) {
  if (code == 0) {
    return "-";
  }
  const int celsius = errorLogTemperatureBase + code;
  return code == 1 ? QObject::tr("≤%1 °C").arg(celsius) : code == 0x1F ? QObject::tr("≥%1 °C").arg(celsius) : QObject::tr("%1 °C").arg(celsius);
}

QString temperaturesText(const ErrorLogTemperatures& temperatures) {
  return QObject::tr("SPD %1, TS0 %2, TS1 %3")
      .arg(temperatureText(temperatures.spdHub), temperatureText(temperatures.thermalSensor0), temperatureText(temperatures.thermalSensor1));
}

// Byte n+18 (Table 174), 0 if not logged.
QString refreshText(const ErrorLogRefresh& refresh) {
  return QObject::tr("MR4 rate code %1, %2%3%4")
      .arg(refresh.minimumRefreshRate)
      .arg(refresh.fineGranularityRefresh ? QObject::tr("tRFC2") : QObject::tr("tRFC1"))
      .arg(refresh.wideTemperatureRange ? QObject::tr(", wide range") : "")
      .arg(refresh.temperatureUpdateFlag ? QObject::tr(", TUF") : "");
}

}  // namespace

ErrorLogTab::ErrorLogTab(QWidget* parent) : QWidget(parent), summary(new QLabel), table(new QTableWidget) {
  auto* layout = new QVBoxLayout(this);
  summary->setWordWrap(true);
  layout->addWidget(summary);
  const QStringList headers{tr("Offset"),    tr("Logged at"),    tr("Errors"), tr("CPU / controller / DIMM"), tr("Ranks A / B"), tr("Address"), tr("Devices A"),
                            tr("Devices B"), tr("Temperatures"), tr("Refresh")};
  table->setColumnCount(headers.size());
  table->setHorizontalHeaderLabels(headers);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->verticalHeader()->setVisible(false);
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  layout->addWidget(table);
}

void ErrorLogTab::setSPDSource(formhelpers::SPDSource source) {
  spd = std::move(source);
}

void ErrorLogTab::reload() {
  table->setRowCount(0);
  const DDR5SPD* open = spd ? spd() : nullptr;
  if (open == nullptr) {
    summary->clear();
    return;
  }
  const std::vector<ErrorLog> logs = open->getErrorLogs();
  summary->setText(logs.empty() ? tr("No BIOS error logs in bytes 640-1023.")
                                : tr("%n BIOS error log(s) in bytes 640-1023, which XMP and EXPO also use. Shown as logged; they can't be edited here.", "",
                                     static_cast<int>(logs.size())));
  for (const ErrorLog& log : logs) {
    addRow(log);
  }
}

void ErrorLogTab::addRow(const ErrorLog& log) {
  const DRAMErrorLocation& location = log.location;
  const QStringList        cells{hexOffset(log.offset),
                          timestampText(log.timestamp),
                          errorsText(log),
                          QString("%1 / %2 / %3").arg(location.cpu).arg(location.memoryController).arg(location.dimm),
                          QString("%1 / %2").arg(ranksText(location.ranksA), ranksText(location.ranksB)),
                          addressText(location),
                          devicesText(location.devicesA),
                          devicesText(location.devicesB),
                          temperaturesText(log.temperatures),
                          refreshText(log.refresh)};
  const int                row = table->rowCount();
  table->insertRow(row);
  for (int column = 0; column < cells.size(); column++) {
    table->setItem(row, column, new QTableWidgetItem(cells[column]));
  }
}
