#ifndef IMPORTDIALOG_H
#define IMPORTDIALOG_H

#include <QDialog>
#include <QTabWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QComboBox>
#include <QProgressBar>
#include <QListWidget>

class ImportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ImportDialog(QWidget *parent = nullptr);
    ~ImportDialog();

signals:
    void importProfiles(const QStringList &urls, const QString &group);

private slots:
    void onImportFromURL();
    void onImportFromClipboard();
    void onImportFromFile();
    void onBrowseFile();
    void onAccept();
    void onReject();

private:
    void setupUI();
    void validateAndImport(const QStringList &urls, const QString &group);

    // Tabs
    QTabWidget *tabWidget;

    // URL Import Tab
    QWidget *urlTab;
    QLineEdit *urlEdit;
    QComboBox *urlGroupCombo;

    // Clipboard Import Tab
    QWidget *clipboardTab;
    QTextEdit *clipboardEdit;
    QComboBox *clipboardGroupCombo;

    // File Import Tab
    QWidget *fileTab;
    QLineEdit *filePathEdit;
    QPushButton *browseFileBtn;
    QComboBox *fileGroupCombo;

    // Preview
    QListWidget *previewList;
    QLabel *previewLabel;

    // Buttons
    QPushButton *importBtn;
    QPushButton *cancelBtn;

    // Progress
    QProgressBar *progressBar;
};

#endif // IMPORTDIALOG_H