// input: Applied MPasteSettings retention policy and explicit user edits.
// output: Embedded and standalone layouts sharing one draft, confirmation and checked save path.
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
    enum class LayoutMode { Embedded, Standalone };
    explicit HistoryRetentionSettingsWidget(QWidget *parent = nullptr, LayoutMode mode = LayoutMode::Embedded);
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
