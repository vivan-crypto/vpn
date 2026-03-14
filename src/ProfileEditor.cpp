#include "ProfileEditor.h"
#include "Profile.h"

#include <QRegularExpression>
#include <QMessageBox>
#include <QUrl>

ProfileEditor::ProfileEditor(QWidget *parent)
    : QDialog(parent), editMode(false), selectedColor(Qt::blue)
{
    setWindowTitle("Profile Editor");
    setModal(true);
    resize(500, 600);

    setupUI();
}

ProfileEditor::~ProfileEditor()
{
}

void ProfileEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Basic settings
    QGroupBox *basicGroup = new QGroupBox("Basic Settings");
    QFormLayout *basicLayout = new QFormLayout(basicGroup);

    nameEdit = new QLineEdit();
    basicLayout->addRow("Name:", nameEdit);

    urlEdit = new QLineEdit();
    urlEdit->setPlaceholderText("vless://... or vmess://... or ss://...");
    basicLayout->addRow("URL:", urlEdit);

    protocolCombo = new QComboBox();
    protocolCombo->addItem("VLESS", "vless");
    protocolCombo->addItem("VMess", "vmess");
    protocolCombo->addItem("Hysteria2", "hysteria2");
    protocolCombo->addItem("Shadowsocks", "ss");
    protocolCombo->addItem("Trojan", "trojan");
    protocolCombo->addItem("SOCKS5", "socks5");
    protocolCombo->addItem("HTTP", "http");
    connect(protocolCombo, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, &ProfileEditor::onProtocolChanged);
    basicLayout->addRow("Protocol:", protocolCombo);

    groupEdit = new QLineEdit();
    groupEdit->setPlaceholderText("Default");
    basicLayout->addRow("Group:", groupEdit);

    // Color selection
    QHBoxLayout *colorLayout = new QHBoxLayout();
    colorCombo = new QComboBox();
    colorCombo->addItem("Blue", QColor(Qt::blue));
    colorCombo->addItem("Green", QColor(Qt::green));
    colorCombo->addItem("Red", QColor(Qt::red));
    colorCombo->addItem("Yellow", QColor(Qt::yellow));
    colorCombo->addItem("Purple", QColor(128, 0, 128));
    colorCombo->addItem("Orange", QColor(255, 165, 0));
    colorCombo->addItem("Custom...", QColor(Qt::black));

    colorButton = new QPushButton("Choose Color");
    colorButton->setFixedWidth(100);
    connect(colorButton, &QPushButton::clicked, this, &ProfileEditor::onColorButtonClicked);

    colorLayout->addWidget(colorCombo);
    colorLayout->addWidget(colorButton);
    basicLayout->addRow("Color:", colorLayout);

    mainLayout->addWidget(basicGroup);

    // Advanced settings
    QGroupBox *advancedGroup = new QGroupBox("Advanced Settings");
    QFormLayout *advancedLayout = new QFormLayout(advancedGroup);

    serverEdit = new QLineEdit();
    serverEdit->setPlaceholderText("server.example.com");
    advancedLayout->addRow("Server:", serverEdit);

    portEdit = new QLineEdit();
    portEdit->setPlaceholderText("443");
    portEdit->setValidator(new QIntValidator(1, 65535, this));
    advancedLayout->addRow("Port:", portEdit);

    uuidEdit = new QLineEdit();
    uuidEdit->setPlaceholderText("uuid or password");
    advancedLayout->addRow("UUID/Password:", uuidEdit);

    QLabel *configLabel = new QLabel("Raw Config (JSON):");
    configEdit = new QTextEdit();
    configEdit->setPlaceholderText("{\"server\": \"...\", \"server_port\": 443, ...}");
    configEdit->setMaximumHeight(150);
    advancedLayout->addRow(configLabel, configEdit);

    mainLayout->addWidget(advancedGroup);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    okBtn = new QPushButton("OK");
    okBtn->setDefault(true);
    cancelBtn = new QPushButton("Cancel");

    connect(okBtn, &QPushButton::clicked, this, &ProfileEditor::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &ProfileEditor::onReject);

    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(okBtn);

    mainLayout->addLayout(buttonLayout);

    // Apply dark theme
    setStyleSheet(
        "QDialog { background-color: #212B2B; color: #E0E0E0; }"
        "QGroupBox { font-weight: bold; border: 1px solid #404854; border-radius: 5px; margin-top: 1ex; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px 0 5px; }"
        "QLineEdit { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QTextEdit { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox::drop-down { border: none; }"
        "QPushButton { background-color: #2A8E2D; color: white; border: none; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background-color: #35A835; }"
        "QPushButton:pressed { background-color: #1F6920; }"
        "QLabel { color: #E0E0E0; }"
    );
}

void ProfileEditor::setProfile(const Profile &profile)
{
    nameEdit->setText(profile.getName());
    urlEdit->setText(profile.getUrl());

    // Set protocol
    QString protocol = Profile::protocolName(profile.getProtocol());
    int protocolIndex = protocolCombo->findData(protocol.toLower());
    if (protocolIndex >= 0) {
        protocolCombo->setCurrentIndex(protocolIndex);
    }

    groupEdit->setText(profile.getGroup());
    selectedColor = profile.getColor();

    // Try to find color in combo
    for (int i = 0; i < colorCombo->count(); ++i) {
        if (colorCombo->itemData(i).value<QColor>() == selectedColor) {
            colorCombo->setCurrentIndex(i);
            break;
        }
    }

    // Parse URL for advanced fields
    QUrl url(profile.getUrl());
    if (url.isValid()) {
        serverEdit->setText(url.host());
        portEdit->setText(QString::number(url.port(443)));
    }

    // For now, leave config empty - would need parsing logic
    configEdit->clear();
}

Profile ProfileEditor::getProfile() const
{
    Profile profile;

    profile.setName(nameEdit->text().trimmed());
    profile.setUrl(urlEdit->text().trimmed());
    profile.setGroup(groupEdit->text().trimmed().isEmpty() ? "Default" : groupEdit->text().trimmed());
    profile.setColor(selectedColor);

    // Set protocol
    QString protocolStr = protocolCombo->currentData().toString();
    Profile::Protocol protocol = Profile::Unknown;
    if (protocolStr == "vless") protocol = Profile::VLESS;
    else if (protocolStr == "vmess") protocol = Profile::VMess;
    else if (protocolStr == "hysteria2") protocol = Profile::Hysteria2;
    else if (protocolStr == "ss") protocol = Profile::Shadowsocks;
    else if (protocolStr == "trojan") protocol = Profile::Trojan;
    else if (protocolStr == "socks5") protocol = Profile::SOCKS5;
    else if (protocolStr == "http") protocol = Profile::HTTP;

    profile.setProtocol(protocol);

    return profile;
}

void ProfileEditor::onAccept()
{
    // Basic validation
    if (nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Error", "Profile name cannot be empty");
        return;
    }

    if (urlEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Error", "Profile URL cannot be empty");
        return;
    }

    // Basic URL validation
    QString url = urlEdit->text().trimmed();
    if (!url.startsWith("vless://") && !url.startsWith("vmess://") &&
        !url.startsWith("hysteria2://") && !url.startsWith("ss://") &&
        !url.startsWith("trojan://") && !url.startsWith("socks5://") &&
        !url.startsWith("http://") && !url.startsWith("https://")) {
        QMessageBox::warning(this, "Error", "Invalid URL format. Must start with protocol://");
        return;
    }

    accept();
}

void ProfileEditor::onReject()
{
    reject();
}

void ProfileEditor::onColorButtonClicked()
{
    QColor color = QColorDialog::getColor(selectedColor, this, "Choose Profile Color");
    if (color.isValid()) {
        selectedColor = color;
        colorCombo->setCurrentIndex(colorCombo->count() - 1); // Custom
    }
}

void ProfileEditor::onProtocolChanged(const QString &protocol)
{
    updateUIForProtocol(protocol.toLower());
}

void ProfileEditor::updateUIForProtocol(const QString &protocol)
{
    // Could adjust UI based on protocol requirements
    // For example, different fields for different protocols
    Q_UNUSED(protocol)
}