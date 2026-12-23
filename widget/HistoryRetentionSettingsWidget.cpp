// input: MPasteSettings calendar cutoff, validation and checked persistence.
// output: Embedded and standalone retention layouts with explicit saves and owner-bound confirmation.
// pos: Shared modeless retention content for both application hosts.
// update: Keep widget/README.md and translations/README.md in sync.
#include "HistoryRetentionSettingsWidget.h"
#include "utils/MPasteSettings.h"

#include <QComboBox>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

HistoryRetentionSettingsWidget::HistoryRetentionSettingsWidget(QWidget *parent, LayoutMode mode) : QWidget(parent) {
    setObjectName(QStringLiteral("historyRetentionSettings"));
    const bool standalone = mode == LayoutMode::Standalone;
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *row = new QHBoxLayout;
    auto *label = new QLabel(tr("Retention period"), this);
    if (standalone) {
        layout->setSpacing(10);
        row->setSpacing(10);
        layout->addWidget(label);
    } else {
        row->addWidget(label);
    }
    value_ = new QSpinBox(this);
    value_->setObjectName(QStringLiteral("historyRetentionValue"));
    value_->setRange(1, 9999);
    value_->setMinimumHeight(36);
    value_->setAccessibleName(tr("Retention value"));
    label->setBuddy(value_);
    row->addWidget(value_, standalone ? 1 : 0);
    unit_ = new QComboBox(this);
    unit_->setObjectName(QStringLiteral("historyRetentionUnit"));
    unit_->setMinimumHeight(36);
    unit_->setAccessibleName(tr("Retention unit"));
    unit_->addItem(tr("Days"), MPasteSettings::RetentionDays);
    unit_->addItem(tr("Weeks"), MPasteSettings::RetentionWeeks);
    unit_->addItem(tr("Calendar months"), MPasteSettings::RetentionMonths);
    unit_->addItem(tr("Calendar years"), MPasteSettings::RetentionYears);
    unit_->addItem(tr("Forever"), MPasteSettings::RetentionForever);
    row->addWidget(unit_, standalone ? 2 : 1);
    save_ = new QPushButton(tr("Save"), this);
    save_->setObjectName(QStringLiteral("historyRetentionSave"));
    save_->setAutoDefault(false);
    if (!standalone) row->addWidget(save_);
    layout->addLayout(row);
    auto *notice = new QLabel(tr("Saved changes apply when the next new history item is captured. Pinned items are protected. Cleanup can wait while history is loading or being saved."), this);
    notice->setObjectName(QStringLiteral("historyRetentionNotice"));
    notice->setTextFormat(Qt::PlainText);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("historyRetentionStatus"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    if (standalone) {
        auto *footer = new QHBoxLayout;
        footer->addWidget(status_, 1);
        footer->addWidget(save_);
        layout->addLayout(footer);
        layout->addStretch();
    } else {
        layout->addWidget(status_);
    }
    connect(value_, &QSpinBox::valueChanged, this, [this] {
        dirty_ = true;
        status_->clear();
    });
    connect(unit_, &QComboBox::currentIndexChanged, this, [this] {
        dirty_ = true;
        value_->setEnabled(unit_->currentData().toInt() != MPasteSettings::RetentionForever);
        status_->clear();
    });
    connect(save_, &QPushButton::clicked, this, &HistoryRetentionSettingsWidget::saveDraft);
    connect(MPasteSettings::getInst(), &MPasteSettings::historyRetentionConfigurationChanged,
            this, [this] { if (!dirty_ && !confirmation_) refreshAppliedPolicy(); });
    beginSession();
}

void HistoryRetentionSettingsWidget::beginSession() {
    if (confirmation_) confirmation_->reject();
    dirty_ = false;
    refreshAppliedPolicy();
}

void HistoryRetentionSettingsWidget::refreshAppliedPolicy() {
    auto *settings = MPasteSettings::getInst();
    const QSignalBlocker valueBlock(value_);
    const QSignalBlocker unitBlock(unit_);
    value_->setValue(settings->getHistoryRetentionValue());
    unit_->setCurrentIndex(unit_->findData(static_cast<int>(settings->getHistoryRetentionUnit())));
    value_->setEnabled(settings->getHistoryRetentionUnit() != MPasteSettings::RetentionForever);
    status_->setText(settings->getHistoryRetentionConfigurationError());
}

void HistoryRetentionSettingsWidget::saveDraft() {
    if (confirmation_) {
        activateSettingsWindow();
        return;
    }
    value_->interpretText();
    const int value = value_->value();
    const auto unit = static_cast<MPasteSettings::HistoryRetentionUnit>(unit_->currentData().toInt());
    auto *settings = MPasteSettings::getInst();
    const int oldValue = settings->getHistoryRetentionValue();
    const auto oldUnit = settings->getHistoryRetentionUnit();
    const QDateTime reference = QDateTime::currentDateTime();
    QString error;
    if (!MPasteSettings::validateHistoryRetention(value, unit, reference, &error)
        || !MPasteSettings::validateHistoryRetention(oldValue, oldUnit, reference, &error)) {
        status_->setText(error);
        return;
    }
    if (!MPasteSettings::historyRetentionShortens(oldValue, oldUnit, value, unit, reference)) {
        persistDraft(value, unit);
        return;
    }
    auto *confirmation = new QMessageBox(QMessageBox::Warning, tr("Shorten history retention?"),
        tr("Older unpinned history may be removed when the next new history item is captured. Cleanup can wait while history is loading or being saved. Save this shorter retention period?"),
        QMessageBox::Save | QMessageBox::Cancel, window());
    confirmation->setObjectName(QStringLiteral("historyRetentionConfirmation"));
    confirmation->setDefaultButton(QMessageBox::Cancel);
    confirmation->setWindowModality(Qt::WindowModal);
    confirmation->setAttribute(Qt::WA_DeleteOnClose);
    confirmation_ = confirmation;
    value_->setEnabled(false);
    unit_->setEnabled(false);
    save_->setEnabled(false);
    connect(confirmation, &QDialog::finished, this, [this, value, unit, oldValue, oldUnit](int result) {
        confirmation_.clear();
        unit_->setEnabled(true);
        value_->setEnabled(unit_->currentData().toInt() != MPasteSettings::RetentionForever);
        save_->setEnabled(true);
        if (result != QMessageBox::Save) return;
        auto *current = MPasteSettings::getInst();
        if (current->getHistoryRetentionValue() != oldValue || current->getHistoryRetentionUnit() != oldUnit) {
            saveDraft();
            return;
        }
        persistDraft(value, unit);
    });
    confirmation->open();
}

void HistoryRetentionSettingsWidget::persistDraft(int value, int unit) {
    QString error;
    if (!MPasteSettings::getInst()->configureHistoryRetention(value,
            static_cast<MPasteSettings::HistoryRetentionUnit>(unit), &error)) {
        status_->setText(error);
        return;
    }
    dirty_ = false;
    refreshAppliedPolicy();
    status_->setText(tr("Retention policy saved. It applies when the next new history item is captured."));
}

void HistoryRetentionSettingsWidget::activateSettingsWindow() {
    QWidget *target = confirmation_ ? static_cast<QWidget *>(confirmation_.data()) : window();
    target->show();
    target->raise();
    target->activateWindow();
}

void HistoryRetentionSettingsWidget::hideEvent(QHideEvent *event) {
    if (!event->spontaneous() && confirmation_) confirmation_->reject();
    QWidget::hideEvent(event);
}
