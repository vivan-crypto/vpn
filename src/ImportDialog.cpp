#include "ImportDialog.h"

#include <QFileDialog>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>
#include <QRegularExpression>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonArray>
#include "Logger.h"

ImportDialog::ImportDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Import Profiles");
    setModal(true);
    resize(600, 500);

    setupUI();

    // Connect buttons
    connect(importBtn, &QPushButton::clicked, this, &ImportDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &ImportDialog::onReject);
    connect(browseFileBtn, &QPushButton::clicked, this, &ImportDialog::onBrowseFile);
}

ImportDialog::~ImportDialog()
{
}

void ImportDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    // Tab widget
    tabWidget = new QTabWidget();
    mainLayout->addWidget(tabWidget);

    // URL Import Tab
    urlTab = new QWidget();
    QVBoxLayout *urlLayout = new QVBoxLayout(urlTab);

    QLabel *urlLabel = new QLabel("Enter proxy URL (vless://, vmess://, etc.):");
    urlEdit = new QLineEdit();
    urlEdit->setPlaceholderText("vless://... or vmess://... or ss://...");

    QHBoxLayout *urlGroupLayout = new QHBoxLayout();
    QLabel *urlGroupLabel = new QLabel("Group:");
    urlGroupCombo = new QComboBox();
    urlGroupCombo->addItem("Default");
    urlGroupCombo->addItem("Imported");
    urlGroupCombo->setEditable(true);

    urlGroupLayout->addWidget(urlGroupLabel);
    urlGroupLayout->addWidget(urlGroupCombo);
    urlGroupLayout->addStretch();

    urlLayout->addWidget(urlLabel);
    urlLayout->addWidget(urlEdit);
    urlLayout->addLayout(urlGroupLayout);
    urlLayout->addStretch();

    tabWidget->addTab(urlTab, "From URL");

    // Clipboard Import Tab
    clipboardTab = new QWidget();
    QVBoxLayout *clipboardLayout = new QVBoxLayout(clipboardTab);

    QLabel *clipboardLabel = new QLabel("Paste proxy URLs (one per line):");
    clipboardEdit = new QTextEdit();
    clipboardEdit->setPlaceholderText("vless://...\nvmess://...\nss://...");

    QHBoxLayout *clipboardGroupLayout = new QHBoxLayout();
    QLabel *clipboardGroupLabel = new QLabel("Group:");
    clipboardGroupCombo = new QComboBox();
    clipboardGroupCombo->addItem("Default");
    clipboardGroupCombo->addItem("Imported");
    clipboardGroupCombo->setEditable(true);

    clipboardGroupLayout->addWidget(clipboardGroupLabel);
    clipboardGroupLayout->addWidget(clipboardGroupCombo);
    clipboardGroupLayout->addStretch();

    QPushButton *pasteBtn = new QPushButton("Paste from Clipboard");
    connect(pasteBtn, &QPushButton::clicked, this, &ImportDialog::onImportFromClipboard);

    clipboardLayout->addWidget(clipboardLabel);
    clipboardLayout->addWidget(clipboardEdit);
    clipboardLayout->addLayout(clipboardGroupLayout);
    clipboardLayout->addWidget(pasteBtn);
    clipboardLayout->addStretch();

    tabWidget->addTab(clipboardTab, "From Clipboard");

    // File Import Tab
    fileTab = new QWidget();
    QVBoxLayout *fileLayout = new QVBoxLayout(fileTab);

    QLabel *fileLabel = new QLabel("Select file containing proxy URLs:");
    QHBoxLayout *filePathLayout = new QHBoxLayout();
    filePathEdit = new QLineEdit();
    filePathEdit->setPlaceholderText("Select a .txt or .json file");
    browseFileBtn = new QPushButton("Browse...");

    filePathLayout->addWidget(filePathEdit);
    filePathLayout->addWidget(browseFileBtn);

    QHBoxLayout *fileGroupLayout = new QHBoxLayout();
    QLabel *fileGroupLabel = new QLabel("Group:");
    fileGroupCombo = new QComboBox();
    fileGroupCombo->addItem("Default");
    fileGroupCombo->addItem("Imported");
    fileGroupCombo->setEditable(true);

    fileGroupLayout->addWidget(fileGroupLabel);
    fileGroupLayout->addWidget(fileGroupCombo);
    fileGroupLayout->addStretch();

    fileLayout->addWidget(fileLabel);
    fileLayout->addLayout(filePathLayout);
    fileLayout->addLayout(fileGroupLayout);
    fileLayout->addStretch();

    tabWidget->addTab(fileTab, "From File");

    // Preview section
    QGroupBox *previewGroup = new QGroupBox("Preview");
    QVBoxLayout *previewLayout = new QVBoxLayout(previewGroup);

    previewLabel = new QLabel("No profiles to preview");
    previewList = new QListWidget();
    previewList->setMaximumHeight(150);

    previewLayout->addWidget(previewLabel);
    previewLayout->addWidget(previewList);

    mainLayout->addWidget(previewGroup);

    // Progress bar
    progressBar = new QProgressBar();
    progressBar->setVisible(false);
    mainLayout->addWidget(progressBar);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    cancelBtn = new QPushButton("Cancel");
    importBtn = new QPushButton("Import");
    importBtn->setDefault(true);

    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(importBtn);

    mainLayout->addLayout(buttonLayout);

    // Apply dark theme
    setStyleSheet(
        "QDialog { background-color: #212B2B; color: #E0E0E0; }"
        "QTabWidget::pane { border: none; background-color: #212B2B; }"
        "QTabBar::tab { background-color: #1F2B35; color: #A0A0A0; padding: 8px 16px; }"
        "QTabBar::tab:selected { background-color: #2A8E2D; color: white; }"
        "QGroupBox { font-weight: bold; border: 1px solid #404854; border-radius: 5px; margin-top: 1ex; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px 0 5px; }"
        "QLineEdit { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QTextEdit { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox::drop-down { border: none; }"
        "QListWidget { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; border-radius: 4px; }"
        "QPushButton { background-color: #2A8E2D; color: white; border: none; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background-color: #35A835; }"
        "QPushButton:pressed { background-color: #1F6920; }"
        "QLabel { color: #E0E0E0; }"
        "QProgressBar { border: 1px solid #404854; border-radius: 4px; text-align: center; }"
        "QProgressBar::chunk { background-color: #2A8E2D; }"
    );
}

void ImportDialog::onImportFromClipboard()
{
    QClipboard *clipboard = QApplication::clipboard();
    QString text = clipboard->text();
    clipboardEdit->setPlainText(text);
}

void ImportDialog::onBrowseFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Select File",
                                                   "",
                                                   "Text files (*.txt);;JSON files (*.json);;All files (*.*)");

    if (!fileName.isEmpty()) {
        filePathEdit->setText(fileName);
    }
}

void ImportDialog::onAccept()
{
    QStringList urls;
    QString group;

    // Get data based on current tab
    int currentTab = tabWidget->currentIndex();

    if (currentTab == 0) { // URL tab
        QString url = urlEdit->text().trimmed();
        if (url.isEmpty()) {
            QMessageBox::warning(this, "Error", "Please enter a URL");
            return;
        }
        urls << url;
        group = urlGroupCombo->currentText();

    } else if (currentTab == 1) { // Clipboard tab
        QString text = clipboardEdit->toPlainText().trimmed();
        if (text.isEmpty()) {
            QMessageBox::warning(this, "Error", "Please paste URLs");
            return;
        }
        urls = text.split('\n', Qt::SkipEmptyParts);
        group = clipboardGroupCombo->currentText();

    } else if (currentTab == 2) { // File tab
        QString filePath = filePathEdit->text().trimmed();
        if (filePath.isEmpty()) {
            QMessageBox::warning(this, "Error", "Please select a file");
            return;
        }

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::critical(this, "Error", "Cannot open file: " + file.errorString());
            return;
        }

        QString content = file.readAll();
        file.close();

        // Try to parse as JSON first
        QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8());
        if (!jsonDoc.isNull() && jsonDoc.isArray()) {
            QJsonArray array = jsonDoc.array();
            for (const QJsonValue &value : array) {
                if (value.isString()) {
                    urls << value.toString();
                }
            }
        } else {
            // Treat as plain text with one URL per line
            urls = content.split('\n', Qt::SkipEmptyParts);
        }

        group = fileGroupCombo->currentText();
    }

    // Validate URLs
    QStringList validUrls;
    for (const QString &url : urls) {
        QString trimmed = url.trimmed();
        if (!trimmed.isEmpty()) {
            // Basic validation - check if it looks like a proxy URL
            if (trimmed.startsWith("vless://") ||
                trimmed.startsWith("vmess://") ||
                trimmed.startsWith("hysteria2://") ||
                trimmed.startsWith("ss://") ||
                trimmed.startsWith("trojan://") ||
                trimmed.startsWith("socks5://") ||
                trimmed.startsWith("http://") ||
                trimmed.startsWith("https://")) {
                validUrls << trimmed;
            }
        }
    }

    if (validUrls.isEmpty()) {
        QMessageBox::warning(this, "Error", "No valid proxy URLs found");
        return;
    }

    // Update preview
    previewList->clear();
    previewLabel->setText(QString("Found %1 valid profiles:").arg(validUrls.size()));
    for (int i = 0; i < qMin(validUrls.size(), 10); ++i) {
        previewList->addItem(validUrls[i]);
    }
    if (validUrls.size() > 10) {
        previewList->addItem(QString("... and %1 more").arg(validUrls.size() - 10));
    }

    // Show confirmation
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Import",
        QString("Import %1 profiles to group '%2'?").arg(validUrls.size()).arg(group),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        emit importProfiles(validUrls, group);
        accept();
    }
}

void ImportDialog::onReject()
{
    reject();
}

void ImportDialog::onImportFromURL()
{
    // Get URL and group, then import
    QString url = urlEdit->text().trimmed();
    if (url.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please enter a profile URL");
        return;
    }
    
    QString group = urlGroupCombo->currentText();
    validateAndImport(QStringList(url), group);
}

void ImportDialog::onImportFromFile()
{
    // File import logic (already implemented in onAccept)
    QString group = "Imported";  // Default group
    QStringList fileUrls;
    // In real implementation, parse file first
    validateAndImport(fileUrls, group);
}

void ImportDialog::validateAndImport(const QStringList &urls, const QString &group)
{
    QStringList validUrls;
    
    // Filter invalid URLs
    for (const QString &url : urls) {
        if (!url.trimmed().isEmpty()) {
            validUrls.append(url);
        }
    }
    
    if (validUrls.isEmpty()) {
        QMessageBox::warning(this, "Error", "No valid URLs to import");
        return;
    }

    // Ask for confirmation
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Confirm Import",
        QString("Import %1 profiles to group '%2'?").arg(validUrls.size()).arg(group),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        emit importProfiles(validUrls, group);
        accept();
    }
}