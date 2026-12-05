// input: Applied MPasteSettings retention policy and explicit user edits.
// output: Shared retention draft, owner-bound shortening confirmation and checked saves.
// pos: QWidget content shared by Widgets settings and the Quick retention dialog.
// update: Keep widget/README.md and translations/README.md in sync.
#pragma once

#include <QWidget>
#include <QPointer>

class QComboBox;
class QLabel;
class QMessageBox;
class QPushButton;
class QSpinBox;

class HistoryRetentionSettingsWidget final : public QWidget {
    Q_OBJECT
public:
    explicit HistoryRetentionSettingsWidget(QWidget *parent = nullptr);
    void beginSession();
    void activateSettingsWindow();

protected:
    void hideEvent(QHideEvent *event) override;

private:
    void refreshAppliedPolicy();
    void saveDraft();
    void persistDraft(int value, int unit);
    QSpinBox *value_;
    QComboBox *unit_;
    QPushButton *save_;
    QLabel *status_;
    QPointer<QMessageBox> confirmation_;
    bool dirty_ = false;
};
