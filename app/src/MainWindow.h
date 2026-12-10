#pragma once

#include <QMainWindow>
#include <QJsonObject>
#include <QProcess>
#include <QByteArray>
#include <QVector>
#include <QString>

class QLabel;
class QLineEdit;
class QPushButton;
class QProgressBar;
class QComboBox;
class QTableWidget;
class QTabWidget;
class TreemapWidget;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void chooseFolder();
    void startScan(bool withDuplicates);
    void readOutput();
    void handleLine(const QByteArray &line);
    void showResult(const QJsonObject &result);
    void showError(const QString &message);
    void setBusy(bool busy);
    void updateFileTable();
    void updateDuplicateTable();
    void openSelectedPath(QTableWidget *table, int row);
    QString enginePath() const;

    QLineEdit *pathEdit_ = nullptr;
    QPushButton *scanButton_ = nullptr;
    QPushButton *duplicateButton_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *sizeValue_ = nullptr;
    QLabel *filesValue_ = nullptr;
    QLabel *foldersValue_ = nullptr;
    QLabel *timeValue_ = nullptr;
    QLabel *filterSummary_ = nullptr;
    QComboBox *filterBox_ = nullptr;
    QTableWidget *filesTable_ = nullptr;
    QTableWidget *duplicatesTable_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    TreemapWidget *treemap_ = nullptr;
    QProcess *process_ = nullptr;
    QByteArray outputBuffer_;
    QJsonObject result_;
    bool scanWithDuplicates_ = false;
    bool errorReceived_ = false;
};
