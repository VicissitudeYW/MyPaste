// input: LocalWritingService configuration API and explicit file-picker choices.
// output: Saved writing/related preferences with validation feedback and bounded-processing notice.
// pos: Shared modeless local writing settings dialog, opened only on user action.
// update: Keep widget/README.md and translations/README.md in sync.
#include "LocalWritingSettingsDialog.h"

#include "app/LocalWritingService.h"
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

LocalWritingSettingsDialog::LocalWritingSettingsDialog(LocalWritingService *service, QWidget *parent)
    : QDialog(parent), service_(service) {
    setObjectName(QStringLiteral("localWritingSettingsDialog"));
    setWindowTitle(tr("Local writing"));
    resize(640, 370);
    auto *layout = new QVBoxLayout(this);
    enabled_ = new QCheckBox(tr("Enable local writing"), this);
    enabled_->setObjectName(QStringLiteral("localWritingEnabled"));
    layout->addWidget(enabled_);
    relatedEnabled_ = new QCheckBox(tr("Enable local related-item lookup"), this);
    relatedEnabled_->setObjectName(QStringLiteral("localRelatedItemsEnabled"));
    layout->addWidget(relatedEnabled_);
    auto *notice = new QLabel(tr("Local writing processes the selected text on this computer. Related-item lookup also processes eligible recent excerpts from the current board. Unknown or excluded sources are skipped. Choose a local llama.cpp server executable and a GGUF model to enable either feature."), this);
    notice->setObjectName(QStringLiteral("localWritingPrivacyNotice"));
    notice->setTextFormat(Qt::PlainText);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto *form = new QFormLayout;
    enginePath_ = new QLineEdit(this);
    enginePath_->setObjectName(QStringLiteral("localWritingEnginePath"));
    enginePath_->setClearButtonEnabled(true);
    auto *engineRow = new QHBoxLayout;
    engineRow->addWidget(enginePath_, 1);
    auto *engineBrowse = new QPushButton(tr("Browse…"), this);
    engineBrowse->setObjectName(QStringLiteral("localWritingBrowseEngine"));
    engineBrowse->setAccessibleName(tr("Choose local engine"));
    engineRow->addWidget(engineBrowse);
    auto *engineLabel = new QLabel(tr("Engine executable"), this);
    engineLabel->setBuddy(enginePath_);
    form->addRow(engineLabel, engineRow);

    modelPath_ = new QLineEdit(this);
    modelPath_->setObjectName(QStringLiteral("localWritingModelPath"));
    modelPath_->setClearButtonEnabled(true);
    auto *modelRow = new QHBoxLayout;
    modelRow->addWidget(modelPath_, 1);
    auto *modelBrowse = new QPushButton(tr("Browse…"), this);
    modelBrowse->setObjectName(QStringLiteral("localWritingBrowseModel"));
    modelBrowse->setAccessibleName(tr("Choose GGUF model"));
    modelRow->addWidget(modelBrowse);
    auto *modelLabel = new QLabel(tr("GGUF model"), this);
    modelLabel->setBuddy(modelPath_);
    form->addRow(modelLabel, modelRow);
    layout->addLayout(form);

    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("localWritingSettingsStatus"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    layout->addWidget(status_);
    layout->addStretch();
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Apply)->setObjectName(QStringLiteral("localWritingApply"));
    buttons->button(QDialogButtonBox::Close)->setObjectName(QStringLiteral("localWritingClose"));
    layout->addWidget(buttons);
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked,
            this, &LocalWritingSettingsDialog::applyConfiguration);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(engineBrowse, &QPushButton::clicked, this, [this] { browsePath(enginePath_, false); });
    connect(modelBrowse, &QPushButton::clicked, this, [this] { browsePath(modelPath_, true); });
    if (service_) {
        connect(service_, &LocalWritingService::configurationChanged,
                this, &LocalWritingSettingsDialog::refreshConfiguration);
        connect(service_, &QObject::destroyed, this, &QDialog::reject);
    }
    refreshConfiguration();
}

void LocalWritingSettingsDialog::showFor(LocalWritingService *service, QWidget *parent) {
    if (!service) return;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        auto *existing = qobject_cast<LocalWritingSettingsDialog *>(widget);
        if (existing && existing->service_ == service) {
            existing->show();
            existing->raise();
            existing->activateWindow();
            return;
        }
    }
    auto *dialog = new LocalWritingSettingsDialog(service, parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void LocalWritingSettingsDialog::refreshConfiguration() {
    const QSignalBlocker block(enabled_);
    const QSignalBlocker relatedBlock(relatedEnabled_);
    enabled_->setChecked(service_ && service_->isEnabled());
    enabled_->setEnabled(bool(service_));
    relatedEnabled_->setChecked(service_ && service_->isRelatedEnabled());
    relatedEnabled_->setEnabled(bool(service_));
    enginePath_->setText(service_ ? service_->enginePath() : QString());
    modelPath_->setText(service_ ? service_->modelPath() : QString());
    if (!service_) {
        status_->setText(tr("Service unavailable"));
        return;
    }
    const QString writingStatus = service_->isEnabled()
        ? tr("Local writing is enabled") : tr("Local writing is disabled");
    const QString relatedStatus = service_->isRelatedEnabled()
        ? tr("Related-item lookup is enabled") : tr("Related-item lookup is disabled");
    status_->setText(writingStatus + QLatin1Char('\n') + relatedStatus);
}

void LocalWritingSettingsDialog::applyConfiguration() {
    if (!service_) return;
    QString error;
    if (!service_->configure(enabled_->isChecked(), relatedEnabled_->isChecked(),
                             enginePath_->text(), modelPath_->text(), &error)) {
        status_->setText(error);
        return;
    }
    refreshConfiguration();
    status_->setText(tr("Settings saved"));
}

void LocalWritingSettingsDialog::browsePath(QLineEdit *field, bool model) {
    const QString title = model ? tr("Choose GGUF model") : tr("Choose local engine");
    QString filter = tr("All files (*)");
#ifdef Q_OS_WIN
    if (!model) filter = tr("Executable files (*.exe);;All files (*)");
#endif
    if (model) filter = tr("GGUF models (*.gguf);;All files (*)");
    QFileDialog dialog(this, title, field->text(), filter);
    dialog.setObjectName(model ? QStringLiteral("localWritingModelFileDialog")
                               : QStringLiteral("localWritingEngineFileDialog"));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    if (dialog.exec() == QDialog::Accepted && !dialog.selectedFiles().isEmpty())
        field->setText(dialog.selectedFiles().first());
}
