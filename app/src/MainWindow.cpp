#include "MainWindow.h"
#include "TreemapWidget.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <utility>

namespace {

QString formatSize(quint64 bytes) {
    const double value = static_cast<double>(bytes);
    if (bytes >= 1024ULL * 1024ULL * 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0 * 1024.0 * 1024.0), 'f', 2) + " TB";
    if (bytes >= 1024ULL * 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0 * 1024.0), 'f', 2) + " GB";
    if (bytes >= 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0), 'f', 1) + " MB";
    if (bytes >= 1024ULL)
        return QString::number(value / 1024.0, 'f', 1) + " KB";
    return QString::number(bytes) + " B";
}

QWidget *makeStatCard(const QString &caption, QLabel **valueLabel) {
    auto *card = new QWidget;
    card->setObjectName("statCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(5);
    auto *captionLabel = new QLabel(caption.toUpper());
    captionLabel->setObjectName("mutedLabel");
    *valueLabel = new QLabel("—");
    (*valueLabel)->setObjectName("statValue");
    layout->addWidget(captionLabel);
    layout->addWidget(*valueLabel);
    return card;
}

QTableWidget *makeTable(QWidget *parent, const QStringList &headers) {
    auto *table = new QTableWidget(parent);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setShowGrid(false);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    if (headers.size() > 1)
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->setAlternatingRowColors(false);
    return table;
}

QString categoryName(const QString &id) {
    if (id == "node_modules") return "Node dependencies";
    if (id == "maven_cache") return "Maven cache";
    if (id == "gradle_cache") return "Gradle cache";
    if (id == "cargo_cache") return "Cargo cache";
    if (id == "build_cache") return "Build outputs";
    if (id == "package_cache") return "Package caches";
    if (id == "docker") return "Docker data";
    if (id == "shader_cache") return "Game shader caches";
    return "Other files";
}

}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("SpaceLens");
    resize(1420, 900);
    setMinimumSize(1040, 700);

    auto *central = new QWidget(this);
    central->setObjectName("windowRoot");
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(30, 24, 30, 22);
    root->setSpacing(18);

    auto *header = new QHBoxLayout;
    auto *brandColumn = new QVBoxLayout;
    auto *brand = new QLabel("SpaceLens");
    brand->setObjectName("brandTitle");
    auto *subtitle = new QLabel("Understand what is taking up your space.");
    subtitle->setObjectName("mutedLabel");
    brandColumn->addWidget(brand);
    brandColumn->addWidget(subtitle);
    header->addLayout(brandColumn);
    header->addStretch();
    auto *engineTag = new QLabel("RUST ENGINE  ·  C++ / QT UI");
    engineTag->setObjectName("engineTag");
    header->addWidget(engineTag, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto *pathCard = new QWidget;
    pathCard->setObjectName("surfaceCard");
    auto *pathLayout = new QHBoxLayout(pathCard);
    pathLayout->setContentsMargins(12, 10, 12, 10);
    pathLayout->setSpacing(10);
    pathEdit_ = new QLineEdit(QDir::homePath());
    pathEdit_->setPlaceholderText("Select a folder or drive to scan");
    pathEdit_->setClearButtonEnabled(true);
    auto *browseButton = new QPushButton("Browse");
    browseButton->setObjectName("secondaryButton");
    scanButton_ = new QPushButton("Scan folder");
    scanButton_->setObjectName("primaryButton");
    duplicateButton_ = new QPushButton("Scan + duplicates");
    duplicateButton_->setObjectName("secondaryButton");
    pathLayout->addWidget(pathEdit_, 1);
    pathLayout->addWidget(browseButton);
    pathLayout->addWidget(scanButton_);
    pathLayout->addWidget(duplicateButton_);
    root->addWidget(pathCard);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    stats->addWidget(makeStatCard("Scanned size", &sizeValue_));
    stats->addWidget(makeStatCard("Files", &filesValue_));
    stats->addWidget(makeStatCard("Directories", &foldersValue_));
    stats->addWidget(makeStatCard("Scan time", &timeValue_));
    root->addLayout(stats);

    auto *mainSplitter = new QSplitter(Qt::Horizontal);
    mainSplitter->setChildrenCollapsible(false);

    auto *leftPanel = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(12);
    auto *mapHeader = new QHBoxLayout;
    auto *mapTitle = new QLabel("SPACE MAP");
    mapTitle->setObjectName("sectionTitle");
    auto *mapHint = new QLabel("Largest folders in the selected location");
    mapHint->setObjectName("mutedLabel");
    mapHeader->addWidget(mapTitle);
    mapHeader->addStretch();
    mapHeader->addWidget(mapHint);
    leftLayout->addLayout(mapHeader);
    auto *mapCard = new QWidget;
    mapCard->setObjectName("surfaceCard");
    auto *mapCardLayout = new QVBoxLayout(mapCard);
    mapCardLayout->setContentsMargins(10, 10, 10, 10);
    treemap_ = new TreemapWidget;
    mapCardLayout->addWidget(treemap_);
    leftLayout->addWidget(mapCard, 1);

    auto *filterCard = new QWidget;
    filterCard->setObjectName("surfaceCard");
    auto *filterLayout = new QVBoxLayout(filterCard);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(9);
    auto *filterTitle = new QLabel("SMART FILTERS");
    filterTitle->setObjectName("sectionTitle");
    filterSummary_ = new QLabel("Find development and game-related storage after a scan.");
    filterSummary_->setObjectName("mutedLabel");
    filterBox_ = new QComboBox;
    filterBox_->addItem("All large files", "all");
    filterLayout->addWidget(filterTitle);
    filterLayout->addWidget(filterSummary_);
    filterLayout->addWidget(filterBox_);
    leftLayout->addWidget(filterCard);

    auto *rightPanel = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);
    auto *rightTitle = new QLabel("FILES & DUPLICATES");
    rightTitle->setObjectName("sectionTitle");
    rightLayout->addWidget(rightTitle);
    tabs_ = new QTabWidget;
    filesTable_ = makeTable(tabs_, {"SIZE", "FILE"});
    duplicatesTable_ = makeTable(tabs_, {"GROUP", "FILE"});
    tabs_->addTab(filesTable_, "Largest files");
    tabs_->addTab(duplicatesTable_, "Duplicates");
    rightLayout->addWidget(tabs_, 1);
    auto *tableHint = new QLabel("Double-click a row to open its containing folder.");
    tableHint->setObjectName("mutedLabel");
    rightLayout->addWidget(tableHint);

    mainSplitter->addWidget(leftPanel);
    mainSplitter->addWidget(rightPanel);
    mainSplitter->setStretchFactor(0, 6);
    mainSplitter->setStretchFactor(1, 5);
    mainSplitter->setSizes({760, 570});
    root->addWidget(mainSplitter, 1);

    auto *footer = new QHBoxLayout;
    progress_ = new QProgressBar;
    progress_->setRange(0, 0);
    progress_->setMaximumHeight(7);
    progress_->hide();
    statusLabel_ = new QLabel("Ready. Select a folder to start.");
    statusLabel_->setObjectName("mutedLabel");
    footer->addWidget(statusLabel_, 1);
    footer->addWidget(progress_, 0);
    root->addLayout(footer);

    setCentralWidget(central);
    statusBar()->hide();

    process_ = new QProcess(this);
    connect(browseButton, &QPushButton::clicked, this, [this] { chooseFolder(); });
    connect(scanButton_, &QPushButton::clicked, this, [this] { startScan(false); });
    connect(duplicateButton_, &QPushButton::clicked, this, [this] { startScan(true); });
    connect(process_, &QProcess::readyReadStandardOutput, this, [this] { readOutput(); });
    connect(process_, &QProcess::readyReadStandardError, this, [this] {
        const QByteArray error = process_->readAllStandardError();
        if (!error.trimmed().isEmpty())
            statusLabel_->setText(QString::fromLocal8Bit(error).trimmed());
    });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            setBusy(false);
            showError("The Rust scan engine could not be started. Build the project first or check the engine path.");
        }
    });
    connect(process_, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus) {
        readOutput();
        setBusy(false);
        if (exitCode != 0 && result_.isEmpty() && !errorReceived_)
            statusLabel_->setText("Scan stopped with an error.");
    });
    connect(filterBox_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { updateFileTable(); });
    connect(filesTable_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { openSelectedPath(filesTable_, row); });
    connect(duplicatesTable_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { openSelectedPath(duplicatesTable_, row); });

    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    if (!defaultPath.isEmpty())
        pathEdit_->setText(defaultPath);
}

QString MainWindow::enginePath() const {
#ifdef Q_OS_WIN
    return QDir(QCoreApplication::applicationDirPath()).filePath("space-engine.exe");
#else
    return QDir(QCoreApplication::applicationDirPath()).filePath("space-engine");
#endif
}

void MainWindow::chooseFolder() {
    const QString selected = QFileDialog::getExistingDirectory(this, "Choose a folder", pathEdit_->text());
    if (!selected.isEmpty())
        pathEdit_->setText(QDir::toNativeSeparators(selected));
}

void MainWindow::startScan(bool withDuplicates) {
    const QString path = QDir::cleanPath(pathEdit_->text().trimmed());
    if (path.isEmpty() || !QFileInfo(path).isDir()) {
        showError("Choose an existing directory before scanning.");
        return;
    }
    if (process_->state() != QProcess::NotRunning)
        process_->kill();

    result_ = {};
    outputBuffer_.clear();
    errorReceived_ = false;
    scanWithDuplicates_ = withDuplicates;
    filesTable_->setRowCount(0);
    duplicatesTable_->setRowCount(0);
    treemap_->setItems({});
    statusLabel_->setText(withDuplicates ? "Scanning files and preparing duplicate checks…" : "Scanning directory tree…");
    setBusy(true);

    QStringList arguments;
    arguments << "--path" << path;
    if (withDuplicates)
        arguments << "--duplicates";
    process_->start(enginePath(), arguments);
}

void MainWindow::readOutput() {
    outputBuffer_.append(process_->readAllStandardOutput());
    while (true) {
        const qsizetype newline = outputBuffer_.indexOf('\n');
        if (newline < 0)
            break;
        const QByteArray line = outputBuffer_.left(newline).trimmed();
        outputBuffer_.remove(0, newline + 1);
        if (!line.isEmpty())
            handleLine(line);
    }
}

void MainWindow::handleLine(const QByteArray &line) {
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return;
    const QJsonObject object = document.object();
    const QString type = object.value("type").toString();
    if (type == "progress") {
        if (object.value("phase").toString() == "hash") {
            statusLabel_->setText(QString("Checking duplicate candidates · %1 / %2")
                                      .arg(object.value("files").toVariant().toULongLong())
                                      .arg(object.value("total").toVariant().toULongLong()));
        } else {
            statusLabel_->setText(QString("Scanned %1 files · %2 seconds")
                                      .arg(object.value("files").toVariant().toULongLong())
                                      .arg(object.value("elapsed_ms").toVariant().toULongLong() / 1000.0, 0, 'f', 1));
        }
    } else if (type == "result") {
        showResult(object);
    } else if (type == "error") {
        errorReceived_ = true;
        showError(object.value("message").toString("Unknown scan error"));
    }
}

void MainWindow::showResult(const QJsonObject &result) {
    result_ = result;
    sizeValue_->setText(formatSize(result.value("bytes").toVariant().toULongLong()));
    filesValue_->setText(QLocale().toString(result.value("files").toVariant().toULongLong()));
    foldersValue_->setText(QLocale().toString(result.value("directories").toVariant().toULongLong()));
    const double seconds = result.value("elapsed_ms").toVariant().toULongLong() / 1000.0;
    timeValue_->setText(QString::number(seconds, 'f', 1) + " s");

    QVector<SpaceItem> items;
    const QJsonArray topDirectories = result.value("top_directories").toArray();
    for (const QJsonValue &value : topDirectories) {
        const QJsonObject object = value.toObject();
        items.push_back({object.value("name").toString(), object.value("path").toString(), object.value("size").toVariant().toULongLong()});
    }
    treemap_->setItems(std::move(items));

    const QString selected = filterBox_->currentData().toString();
    filterBox_->blockSignals(true);
    filterBox_->clear();
    filterBox_->addItem("All large files", "all");
    const QJsonArray categories = result.value("categories").toArray();
    for (const QJsonValue &value : categories) {
        const QJsonObject category = value.toObject();
        const QString id = category.value("id").toString();
        const quint64 bytes = category.value("bytes").toVariant().toULongLong();
        const quint64 files = category.value("files").toVariant().toULongLong();
        if (id == "other" || bytes == 0)
            continue;
        filterBox_->addItem(QString("%1  ·  %2  ·  %3 files").arg(categoryName(id), formatSize(bytes)).arg(files), id);
    }
    const int previous = filterBox_->findData(selected);
    filterBox_->setCurrentIndex(previous >= 0 ? previous : 0);
    filterBox_->blockSignals(false);
    filterSummary_->setText(QString("%1 smart groups found in this scan.").arg(filterBox_->count() - 1));
    updateFileTable();
    updateDuplicateTable();

    const quint64 skipped = result.value("skipped").toVariant().toULongLong();
    QString status = QString("Scan complete · %1 files · %2 folders").arg(QLocale().toString(result.value("files").toVariant().toULongLong()),
                                                                         QLocale().toString(result.value("directories").toVariant().toULongLong()));
    if (skipped > 0)
        status += QString(" · %1 entries could not be read").arg(QLocale().toString(skipped));
    statusLabel_->setText(status);
    tabs_->setCurrentIndex(scanWithDuplicates_ ? 1 : 0);
}

void MainWindow::updateFileTable() {
    filesTable_->setRowCount(0);
    if (result_.isEmpty())
        return;

    const QString selected = filterBox_->currentData().toString();
    QJsonArray files;
    if (selected == "all") {
        files = result_.value("top_files").toArray();
    } else {
        const QJsonArray categories = result_.value("categories").toArray();
        for (const QJsonValue &value : categories) {
            const QJsonObject category = value.toObject();
            if (category.value("id").toString() == selected) {
                files = category.value("examples").toArray();
                break;
            }
        }
    }

    filesTable_->setRowCount(files.size());
    for (int row = 0; row < files.size(); ++row) {
        const QJsonObject file = files.at(row).toObject();
        auto *sizeItem = new QTableWidgetItem(formatSize(file.value("size").toVariant().toULongLong()));
        sizeItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        sizeItem->setForeground(QColor("#AFA5F3"));
        auto *pathItem = new QTableWidgetItem(file.value("path").toString());
        pathItem->setToolTip(file.value("path").toString());
        pathItem->setData(Qt::UserRole, file.value("path").toString());
        filesTable_->setItem(row, 0, sizeItem);
        filesTable_->setItem(row, 1, pathItem);
    }
}

void MainWindow::updateDuplicateTable() {
    duplicatesTable_->setRowCount(0);
    if (result_.isEmpty())
        return;
    const QJsonArray groups = result_.value("duplicate_groups").toArray();
    int totalRows = 0;
    for (const QJsonValue &value : groups)
        totalRows += value.toObject().value("files").toArray().size();
    duplicatesTable_->setRowCount(totalRows);
    int row = 0;
    int groupNumber = 1;
    for (const QJsonValue &value : groups) {
        const QJsonObject group = value.toObject();
        const QJsonArray paths = group.value("files").toArray();
        for (int index = 0; index < paths.size(); ++index) {
            auto *groupItem = new QTableWidgetItem(index == 0
                ? QString("#%1 · %2").arg(groupNumber).arg(formatSize(group.value("size").toVariant().toULongLong()))
                : QString());
            auto *pathItem = new QTableWidgetItem(paths.at(index).toString());
            pathItem->setToolTip(paths.at(index).toString());
            pathItem->setData(Qt::UserRole, paths.at(index).toString());
            duplicatesTable_->setItem(row, 0, groupItem);
            duplicatesTable_->setItem(row, 1, pathItem);
            ++row;
        }
        ++groupNumber;
    }
    if (groups.isEmpty()) {
        duplicatesTable_->setRowCount(1);
        auto *empty = new QTableWidgetItem(scanWithDuplicates_ ? "No duplicate groups found" : "Run Scan + duplicates to compare file contents");
        empty->setForeground(QColor("#7C8498"));
        duplicatesTable_->setItem(0, 0, empty);
        duplicatesTable_->setSpan(0, 0, 1, 2);
    }
}

void MainWindow::openSelectedPath(QTableWidget *table, int row) {
    QTableWidgetItem *item = table->item(row, 1);
    if (!item)
        return;
    const QString path = item->data(Qt::UserRole).toString();
    const QFileInfo info(path);
    const QString folder = info.isDir() ? path : info.absolutePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void MainWindow::showError(const QString &message) {
    statusLabel_->setText(message);
    QMessageBox::warning(this, "SpaceLens", message);
}

void MainWindow::setBusy(bool busy) {
    scanButton_->setEnabled(!busy);
    duplicateButton_->setEnabled(!busy);
    progress_->setVisible(busy);
    if (!busy)
        progress_->setRange(0, 1);
    else
        progress_->setRange(0, 0);
}
