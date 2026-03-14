#ifndef PROFILEEDITOR_H
#define PROFILEEDITOR_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QColorDialog>
#include <QGroupBox>

class Profile;

class ProfileEditor : public QDialog
{
    Q_OBJECT

public:
    explicit ProfileEditor(QWidget *parent = nullptr);
    ~ProfileEditor();

    void setProfile(const Profile &profile);
    Profile getProfile() const;

    void setEditMode(bool edit) { editMode = edit; }
    bool isEditMode() const { return editMode; }

private slots:
    void onAccept();
    void onReject();
    void onColorButtonClicked();
    void onProtocolChanged(const QString &protocol);

private:
    void setupUI();
    void updateUIForProtocol(const QString &protocol);

    // UI components
    QLineEdit *nameEdit;
    QLineEdit *urlEdit;
    QComboBox *protocolCombo;
    QLineEdit *groupEdit;
    QComboBox *colorCombo;
    QPushButton *colorButton;
    QColor selectedColor;

    // Advanced settings
    QLineEdit *serverEdit;
    QLineEdit *portEdit;
    QLineEdit *uuidEdit;
    QTextEdit *configEdit;

    QPushButton *okBtn;
    QPushButton *cancelBtn;

    bool editMode;
};

#endif // PROFILEEDITOR_H