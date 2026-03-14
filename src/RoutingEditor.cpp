#include "RoutingEditor.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QUuid>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>

RoutingEditor::RoutingEditor(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Routing Rules Editor");
    setModal(true);
    resize(800, 600);

    configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/routing_rules.json";

    setupUI();
    loadRules();
    updateTable();
}

RoutingEditor::~RoutingEditor()
{
}

void RoutingEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    // Rules table
    rulesTable = new QTableWidget();
    rulesTable->setColumnCount(5);
    rulesTable->setHorizontalHeaderLabels({"Enabled", "Name", "Type", "Pattern", "Action"});
    rulesTable->horizontalHeader()->setStretchLastSection(true);
    rulesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    rulesTable->setAlternatingRowColors(true);
    rulesTable->setSortingEnabled(true);

    connect(rulesTable, &QTableWidget::cellDoubleClicked, this, &RoutingEditor::onRuleDoubleClicked);

    mainLayout->addWidget(rulesTable);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();

    addBtn = new QPushButton("Add Rule");
    editBtn = new QPushButton("Edit Rule");
    deleteBtn = new QPushButton("Delete Rule");

    upBtn = new QPushButton("Move Up");
    downBtn = new QPushButton("Move Down");

    connect(addBtn, &QPushButton::clicked, this, &RoutingEditor::onAddRule);
    connect(editBtn, &QPushButton::clicked, this, &RoutingEditor::onEditRule);
    connect(deleteBtn, &QPushButton::clicked, this, &RoutingEditor::onDeleteRule);
    connect(upBtn, &QPushButton::clicked, this, &RoutingEditor::onMoveUp);
    connect(downBtn, &QPushButton::clicked, this, &RoutingEditor::onMoveDown);

    buttonLayout->addWidget(addBtn);
    buttonLayout->addWidget(editBtn);
    buttonLayout->addWidget(deleteBtn);
    buttonLayout->addStretch();
    buttonLayout->addWidget(upBtn);
    buttonLayout->addWidget(downBtn);

    mainLayout->addLayout(buttonLayout);

    // Dialog buttons
    QHBoxLayout *dialogButtonLayout = new QHBoxLayout();
    dialogButtonLayout->addStretch();

    okBtn = new QPushButton("OK");
    okBtn->setDefault(true);
    cancelBtn = new QPushButton("Cancel");

    connect(okBtn, &QPushButton::clicked, this, &RoutingEditor::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &RoutingEditor::onReject);

    dialogButtonLayout->addWidget(cancelBtn);
    dialogButtonLayout->addWidget(okBtn);

    mainLayout->addLayout(dialogButtonLayout);

    // Apply dark theme
    setStyleSheet(
        "QDialog { background-color: #212B2B; color: #E0E0E0; }"
        "QTableWidget { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; gridline-color: #404854; }"
        "QTableWidget::item { padding: 5px; }"
        "QTableWidget::item:selected { background-color: #2A8E2D; }"
        "QHeaderView::section { background-color: #1F2B35; color: #E0E0E0; padding: 5px; border: 1px solid #404854; }"
        "QPushButton { background-color: #2A8E2D; color: white; border: none; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background-color: #35A835; }"
        "QPushButton:pressed { background-color: #1F6920; }"
        "QPushButton:disabled { background-color: #404854; color: #808080; }"
        "QLabel { color: #E0E0E0; }"
    );
}

QList<RoutingEditor::RoutingRule> RoutingEditor::getRules() const
{
    return rules;
}

void RoutingEditor::setRules(const QList<RoutingRule> &rules)
{
    this->rules = rules;
    updateTable();
}

void RoutingEditor::onAddRule()
{
    showRuleDialog();
}

void RoutingEditor::onEditRule()
{
    int row = rulesTable->currentRow();
    if (row >= 0 && row < rules.size()) {
        showRuleDialog(&rules[row], row);
    }
}

void RoutingEditor::onDeleteRule()
{
    int row = rulesTable->currentRow();
    if (row >= 0 && row < rules.size()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Delete Rule",
            "Are you sure you want to delete this routing rule?",
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            rules.removeAt(row);
            updateTable();
        }
    }
}

void RoutingEditor::onMoveUp()
{
    int row = rulesTable->currentRow();
    if (row > 0) {
        rules.swapItemsAt(row, row - 1);
        updateTable();
        rulesTable->selectRow(row - 1);
    }
}

void RoutingEditor::onMoveDown()
{
    int row = rulesTable->currentRow();
    if (row >= 0 && row < rules.size() - 1) {
        rules.swapItemsAt(row, row + 1);
        updateTable();
        rulesTable->selectRow(row + 1);
    }
}

void RoutingEditor::onRuleDoubleClicked(int row, int column)
{
    Q_UNUSED(column)
    if (row >= 0 && row < rules.size()) {
        showRuleDialog(&rules[row], row);
    }
}

void RoutingEditor::showRuleDialog(RoutingRule *rule, int editIndex)
{
    QDialog dialog(this);
    dialog.setWindowTitle(editIndex >= 0 ? "Edit Routing Rule" : "Add Routing Rule");
    dialog.setModal(true);
    dialog.resize(400, 300);

    QFormLayout *formLayout = new QFormLayout(&dialog);

    QLineEdit *nameEdit = new QLineEdit();
    QComboBox *typeCombo = new QComboBox();
    typeCombo->addItem("Domain", "domain");
    typeCombo->addItem("IP Address", "ip");
    typeCombo->addItem("Port", "port");
    typeCombo->addItem("Protocol", "protocol");

    QLineEdit *patternEdit = new QLineEdit();
    QComboBox *actionCombo = new QComboBox();
    actionCombo->addItem("Direct", "direct");
    actionCombo->addItem("Proxy", "proxy");
    actionCombo->addItem("Block", "block");

    QCheckBox *enabledCheck = new QCheckBox("Enabled");
    enabledCheck->setChecked(true);

    formLayout->addRow("Name:", nameEdit);
    formLayout->addRow("Type:", typeCombo);
    formLayout->addRow("Pattern:", patternEdit);
    formLayout->addRow("Action:", actionCombo);
    formLayout->addRow("", enabledCheck);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    formLayout->addRow(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    // Fill with existing data if editing
    if (rule) {
        nameEdit->setText(rule->name);
        int typeIndex = typeCombo->findData(rule->type);
        if (typeIndex >= 0) typeCombo->setCurrentIndex(typeIndex);
        patternEdit->setText(rule->pattern);
        int actionIndex = actionCombo->findData(rule->action);
        if (actionIndex >= 0) actionCombo->setCurrentIndex(actionIndex);
        enabledCheck->setChecked(rule->enabled);
    }

    if (dialog.exec() == QDialog::Accepted) {
        RoutingRule newRule;
        if (rule) {
            newRule = *rule;
        } else {
            newRule.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            newRule.priority = rules.size();
        }

        newRule.name = nameEdit->text().trimmed();
        newRule.type = typeCombo->currentData().toString();
        newRule.pattern = patternEdit->text().trimmed();
        newRule.action = actionCombo->currentData().toString();
        newRule.enabled = enabledCheck->isChecked();

        if (newRule.name.isEmpty() || newRule.pattern.isEmpty()) {
            QMessageBox::warning(this, "Error", "Name and pattern cannot be empty");
            return;
        }

        if (editIndex >= 0) {
            rules[editIndex] = newRule;
        } else {
            rules.append(newRule);
        }

        updateTable();
    }
}

void RoutingEditor::updateTable()
{
    rulesTable->setRowCount(rules.size());

    for (int i = 0; i < rules.size(); ++i) {
        const RoutingRule &rule = rules[i];

        // Enabled checkbox
        QTableWidgetItem *enabledItem = new QTableWidgetItem();
        enabledItem->setCheckState(rule.enabled ? Qt::Checked : Qt::Unchecked);
        rulesTable->setItem(i, 0, enabledItem);

        // Name
        rulesTable->setItem(i, 1, new QTableWidgetItem(rule.name));

        // Type
        QString typeDisplay;
        if (rule.type == "domain") typeDisplay = "Domain";
        else if (rule.type == "ip") typeDisplay = "IP";
        else if (rule.type == "port") typeDisplay = "Port";
        else if (rule.type == "protocol") typeDisplay = "Protocol";
        rulesTable->setItem(i, 2, new QTableWidgetItem(typeDisplay));

        // Pattern
        rulesTable->setItem(i, 3, new QTableWidgetItem(rule.pattern));

        // Action
        QString actionDisplay;
        if (rule.action == "direct") actionDisplay = "Direct";
        else if (rule.action == "proxy") actionDisplay = "Proxy";
        else if (rule.action == "block") actionDisplay = "Block";
        rulesTable->setItem(i, 4, new QTableWidgetItem(actionDisplay));
    }

    rulesTable->resizeColumnsToContents();
}

void RoutingEditor::onAccept()
{
    saveRules();
    emit rulesChanged(rules);
    accept();
}

void RoutingEditor::onReject()
{
    reject();
}

void RoutingEditor::saveRules()
{
    QJsonArray array;
    for (const auto &rule : rules) {
        array.append(rule.toJson());
    }

    QJsonDocument doc(array);
    QFile file(configPath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    }
}

void RoutingEditor::loadRules()
{
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isNull() && doc.isArray()) {
        QJsonArray array = doc.array();
        for (const QJsonValue &value : array) {
            if (value.isObject()) {
                RoutingRule rule = RoutingRule::fromJson(value.toObject());
                if (!rule.id.isEmpty()) {
                    rules.append(rule);
                }
            }
        }
    }
}

QJsonObject RoutingEditor::RoutingRule::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["name"] = name;
    obj["type"] = type;
    obj["pattern"] = pattern;
    obj["action"] = action;
    obj["enabled"] = enabled;
    obj["priority"] = priority;
    return obj;
}

RoutingEditor::RoutingRule RoutingEditor::RoutingRule::fromJson(const QJsonObject &obj)
{
    RoutingRule rule;
    rule.id = obj["id"].toString();
    rule.name = obj["name"].toString();
    rule.type = obj["type"].toString();
    rule.pattern = obj["pattern"].toString();
    rule.action = obj["action"].toString();
    rule.enabled = obj["enabled"].toBool(true);
    rule.priority = obj["priority"].toInt(0);
    return rule;
}