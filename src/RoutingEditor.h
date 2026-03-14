#ifndef ROUTINGEDITOR_H
#define ROUTINGEDITOR_H

#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

class RoutingEditor : public QDialog
{
    Q_OBJECT

public:
    struct RoutingRule {
        QString id;
        QString name;
        QString type; // "domain", "ip", "port", "protocol"
        QString pattern;
        QString action; // "direct", "proxy", "block"
        bool enabled;
        int priority;

        QJsonObject toJson() const;
        static RoutingRule fromJson(const QJsonObject &obj);
    };

    explicit RoutingEditor(QWidget *parent = nullptr);
    ~RoutingEditor();

    QList<RoutingRule> getRules() const;
    void setRules(const QList<RoutingRule> &rules);

signals:
    void rulesChanged(const QList<RoutingRule> &rules);

private slots:
    void onAddRule();
    void onEditRule();
    void onDeleteRule();
    void onMoveUp();
    void onMoveDown();
    void onRuleDoubleClicked(int row, int column);
    void onAccept();
    void onReject();

private:
    void setupUI();
    void updateTable();
    void showRuleDialog(RoutingRule *rule = nullptr, int editIndex = -1);
    void saveRules();
    void loadRules();

    QTableWidget *rulesTable;
    QPushButton *addBtn;
    QPushButton *editBtn;
    QPushButton *deleteBtn;
    QPushButton *upBtn;
    QPushButton *downBtn;
    QPushButton *okBtn;
    QPushButton *cancelBtn;

    QList<RoutingRule> rules;
    QString configPath;
};

#endif // ROUTINGEDITOR_H